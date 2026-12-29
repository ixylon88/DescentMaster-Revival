// External data-free observer for the boss lifecycle/continuation evidence pin.
// Public DescentCore interfaces; controller boundary tests use local values,
// live fixtures use ordinary flight inputs and fresh in-memory restores.
#include "core/flight_simulation.h"
#include "core/flight_checkpoint.h"
#include "collision_fixtures.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace descent::math;
using namespace descent::physics;
using namespace descent::gameplay;

using U32=std::uint32_t;
constexpr unsigned boss_slot=2;
void require(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
constexpr std::uint64_t elapsed(unsigned tick) { return (std::uint64_t(tick)*1000000000+59)/60; }
constexpr Fixed time(unsigned tick) { return Fixed(std::uint64_t(tick)*one/60); }
auto motion(const FlightState& s) {
    return std::tie(s.position,s.velocity,s.rotational_velocity,s.orientation,s.turnroll,s.segment);
}
auto awareness(const RobotAwareness& a) {
    return std::tie(a.intent,a.path.segments,a.path.points,a.path.count,a.path.index,a.path.direction,
        a.path.submode,a.pursuit,a.goal_side,a.visibility,a.previous_visibility,a.since_check,a.memory,
        a.alert,a.last_seen,a.skip,a.pursuing,a.danger_shot,a.next_fire,a.gun,a.rapid,a.stimulus);
}
auto joints(const RobotJoints& j) { return std::tie(j.angles,j.goals,j.rates,j.goal,j.current); }
auto impact(const LaserImpact& i) {
    return std::tie(i.position,i.age,i.size,i.segment,i.clip,i.slot,i.velocity,i.drag,i.move_time,
        i.attached_to,i.pilot_hit_station,i.destroyed_robot);
}
auto bolt(const LaserBolt& b) {
    return std::tie(b.position,b.velocity,b.orientation,b.life,b.radius,b.segment,b.level,b.weapon,
        b.damage_multiplier,b.slot,b.goal,b.tracking,b.age,b.bouncing,b.last_hit,b.shields,
        b.owner_robot,b.pilot_distance,b.silent,b.stuck_segment,b.stuck_side,b.pilot_shot);
}
auto piece(const DebrisPiece& p) {
    return std::tie(p.position,p.radius,p.segment,p.index,p.velocity,p.orientation,p.left,p.robot_slot);
}
template<class V,class F> bool same_list(const V& a,const V& b,F key) {
    return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
        [&](const auto& x,const auto& y){return key(x)==key(y);});
}
bool same_morph(const RobotMorph* a,const RobotMorph* b) {
    if(!a || !b) return a==b;
    if(a->radius!=b->radius || a->cloaked!=b->cloaked || a->parts.size()!=b->parts.size()) return false;
    for(unsigned i=0;i<a->parts.size();++i) {
        const auto& x=a->parts[i]; const auto& y=b->parts[i];
        if(x.phase!=y.phase || x.parent!=y.parent || !same_list(x.points,y.points,[](const auto& p){
            return std::tie(p.position,p.target,p.velocity,p.remaining);
        })) return false;
    }
    return true;
}
struct Events final : MatcenObserver,BossObserver {
    std::vector<std::array<int,3>> log;
    void OnMatcenActivated(std::size_t s) noexcept override {log.push_back({0,int(s),-1});}
    void OnMatcenGrid(std::size_t s) noexcept override {log.push_back({1,int(s),-1});}
    void OnMatcenBlocked(std::size_t s) noexcept override {log.push_back({2,int(s),-1});}
    void OnMatcenCreated(std::size_t s,int id) noexcept override {log.push_back({3,int(s),id});}
    void OnMatcensReset() noexcept override {log.clear();}
    void OnBossTeleport(std::size_t s,int room) noexcept override {log.push_back({4,int(s),room});}
    void OnBossShot(std::size_t s) noexcept override {log.push_back({5,int(s),-1});}
    void OnBossDeathFlash(std::size_t s) noexcept override {log.push_back({6,int(s),-1});}
    void OnGateAttempt(std::size_t s) noexcept override {log.push_back({7,int(s),-1});}
    void OnGateCreated(std::size_t s,int id) noexcept override {log.push_back({8,int(s),id});}
    void OnBossesReset() noexcept override {log.clear();}
};
std::shared_ptr<RobotMorph> model() {
    auto m=std::make_shared<RobotMorph>();
    m->radius=one; m->parts.resize(2);
    m->parts[0].points={{{2*one,0,0}},{{-2*one,0,0}},{{0,0,0}}};
    m->parts[1].parent=0; m->parts[1].points={{{0,one,0}},{{0,0,0}}};
    m->Prepare(); return m;
}
unsigned draw(U32& state) {
    // Explicit 64-bit calculation and truncation, independent of engine helper.
    state=static_cast<U32>(std::uint64_t(state)*1103515245+12345);
    return (state/65536)%32768;
}

constexpr unsigned difficulty=4,prefix=6;
constexpr Fixed cloak=7*one,third=cloak/3,pause=10*one,jump_interval=8*one;
constexpr Fixed gate_interval=3*one,death_duration=6*one,voice_threshold=death_duration-0x2ae14;

auto cycle_key(const BossCycle& c) {
    return std::tie(c.time,c.start,c.end,c.last_teleport,c.cloaked,c.hit,c.random,c.gate.last,
        c.gate.random,c.gate.signal,c.death.elapsed,c.death.random);
}
void cycle_matrix() {
    auto w=collision_fixture::Corridor(5).Build();
    unsigned cases=0,jumps=0;
    for(bool cloaked:{false,true}) for(bool hit:{false,true}) for(bool fired:{false,true})
        for(bool dying:{false,true}) for(Fixed age:{third-1,third,third+1,cloak-third-1,cloak-third,
            cloak-third+1,cloak-1,cloak,cloak+1,cloak+pause-1,cloak+pause,cloak+pause+1})
            for(Fixed since:{jump_interval-1,jump_interval,jump_interval+1}) {
        RobotBoss boss(*w,1,one,nullptr,true);
        require(boss.rooms==std::vector<int>({1,2,0,3,1,4}),"boss room ordering");
        auto& c=boss.cycle;
        constexpr Timestamp start=32*one,dt=1;
        const Timestamp now=start+age;
        c.time=now-dt;c.start=start;c.end=start+cloak;c.cloaked=cloaked;c.hit=hit;
        c.last_teleport=now-since;c.random=1;
        c.gate.last=19*one;c.gate.random=7;c.gate.signal=BossGate::Signal::Restart;
        if(dying)c.death.elapsed=one;
        if(fired) c.Fired();
        auto last=now-since-(fired?4*one:0);
        require(c.last_teleport==last,"fired credit");
        FlightState body;body.segment=1;body.position=w->Center(1);
        body.velocity={one,0,0};body.rotational_velocity={0,one/2,0};
        auto old=body;
        Fixed next=one;
        const FixedVector player{0,0,-12*one};
        bool expected_jump=false,expected_hit=hit,expected_cloak=cloaked;
        Timestamp expected_start=start,expected_end=start+cloak;
        U32 expected_random=1;int expected_room=1;
        if(!dying) {
            if(!cloaked && (hit || age>cloak+pause)) {
                expected_hit=false;expected_cloak=true;expected_start=now;expected_end=now+cloak;
            } else if(cloaked) {
                expected_jump=age>third && cloak-age>third && now-last>jump_interval;
                if(expected_jump) {
                    const std::array<int,6> rooms{1,2,0,3,1,4};
                    expected_room=rooms[draw(expected_random)*rooms.size()/32768];
                    last=now;
                } else if(hit) {expected_hit=false;last-=2*one;}
                if(age>cloak)expected_cloak=false;
            }
        }
        require(boss.Advance(dt,*w,body,player,next)==expected_jump,"strict teleport return");
        require(c.time==now && c.start==expected_start && c.end==expected_end && c.cloaked==expected_cloak &&
            c.hit==expected_hit && c.last_teleport==last && c.random==expected_random,"cycle oracle");
        require(c.gate.last==19*one && c.gate.random==7 && c.gate.signal==BossGate::Signal::Restart &&
            c.death.elapsed==(dying?one:-1),"independent gate/death fields");
        if(expected_jump) {
            ++jumps;
            require(body.segment==expected_room && body.position==w->Center(expected_room) &&
                body.orientation==DirectionMatrix(Subtract(player,body.position)) && !next &&
                body.velocity==old.velocity && body.rotational_velocity==old.rotational_velocity,"jump placement/fire clock");
        } else require(motion(body)==motion(old) && next==one,"non-jump mutation");
        ++cases;
    }
    std::cout<<"cycle matrix "<<cases<<" jumps "<<jumps<<"\n";
}
void death_matrix() {
    auto w=collision_fixture::Corridor(1).Build();
    unsigned cases=0;
    for(unsigned hz:{30u,60u,120u}) {
        BossDeath d;d.elapsed=0;FlightState body;body.segment=0;body.position=w->Center(0);
        U32 rng=1;Fixed old=0;unsigned voice=0,end=0,early=0,late=0,early_sound=0,late_sound=0;
        for(unsigned n=1;n<=6*hz+2;++n) {
            const Fixed t=Fixed(std::uint64_t(n)*one/hz);
            const Fixed dt=t-old;
            const auto prior=d.elapsed;
            const bool finished=prior>death_duration;
            const bool crossing=prior<=voice_threshold && t>voice_threshold;
            bool flash=false,sound=false;
            Fixed size=0;
            if(!finished && !crossing) {
                const bool playing=prior>voice_threshold;
                if(draw(rng)<unsigned(dt*(playing?16:8))) {
                    flash=true;const auto scale=((playing?one:one/2)+Fixed(draw(rng)))*8;
                    for(unsigned i=0;i<3;++i)draw(rng);
                    size=Multiply(scale,one+Fixed(draw(rng))*4);
                    sound=draw(rng)<8192; // valid contained point reaches the sound decision
                    if(playing){++late;late_sound+=sound;}else{++early;early_sound+=sound;}
                }
            }
            const auto actual=d.Advance(dt,body,one,*w);
            require(bool(actual)==flash && d.random==rng && d.elapsed==(finished?prior:t),"death RNG/time oracle");
            require(body.rotational_velocity==FixedVector{d.elapsed/9,d.elapsed/5,d.elapsed/7},"death rotation oracle");
            if(actual)require(actual->radius==size && actual->sound==sound && actual->segment==0 && w->Contains(actual->position,0),"flash size/room");
            if(!finished && crossing)voice=n;
            if(!finished && d.Finished())end=n;
            require(d.SoundStarted()==(d.elapsed>voice_threshold) && d.Finished()==(d.elapsed>death_duration),"death thresholds");
            old=t;++cases;
        }
        require(end==6*hz+1 && voice>0,"strict terminal clock");
        std::cout<<"death matrix "<<hz<<"Hz voice "<<voice<<" terminal "<<end<<" early "<<early<<" late "<<late<<" early sound sample "<<early_sound<<" late sound sample "<<late_sound<<" rng "<<rng<<"\n";
    }
    std::cout<<"death matrix steps "<<cases<<"\n";
}

enum class Scene { Ordinary, Super, VisibleDeath, CloakedDeath, TerminalDeath, OrdinaryDeath, FarVisible, FarCloaked, Coincident, OrdinaryCoincident };
bool gated(Scene s) {return s!=Scene::Ordinary && s!=Scene::OrdinaryDeath && s!=Scene::OrdinaryCoincident;}
bool dying(Scene s) {return s==Scene::VisibleDeath || s==Scene::CloakedDeath || s==Scene::TerminalDeath || s==Scene::OrdinaryDeath;}
bool far(Scene s) {return s==Scene::FarVisible || s==Scene::FarCloaked;}
bool firing(Scene s) {return s==Scene::Ordinary || s==Scene::Super || s==Scene::Coincident || s==Scene::OrdinaryCoincident;}
struct Run {
    Scene scene;
    std::shared_ptr<D1Collision> world;
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<Events> events=std::make_shared<Events>();
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    static FlightState start(Scene s) {
        FlightState pilot;
        pilot.position={0,0,far(s)?0:28*one};pilot.segment=far(s)?0:1;
        return pilot;
    }
    static auto pickups(Scene s) {
        std::vector<PickupDefinition> placed;
        DropTypes types{};
        if(s==Scene::FarCloaked) {
            placed={{{start(s).position,one,0},cloak_pickup}};
            types[cloak_pickup]={one,one/4,3,71};
        }
        return std::make_shared<D1Pickups>(std::move(placed),PlayerResources{},difficulty,types);
    }
    static auto launcher(Scene s,const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition shot;shot.wait=one/8;shot.energy=one;shot.radius=one/4;shot.length=one;
        shot.lifetime=one/2;shot.speed.fill(240*one);shot.strength.fill(one);shot.flash_sound=83;
        std::array<LaserDefinition,4> levels;levels.fill(shot);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,difficulty);
        HomingRobot t;t.segment=0;t.position=w->Center(0);t.radius=one;t.strength=100*one;t.mass=4096*one;
        t.death_time=one/2;t.death_clip=3;t.hit_clip=-1;t.movable=false;t.factory_model=model();t.score_value=123;
        t.sounds.explosion=11;
        HomingTargets child(gated(s)?23:0),level(prefix);
        for(unsigned id=0;id<child.size();++id){t.type_id=id;child[id]=t;}
        t.type_id=21;t.boss=gated(s)?2:1;t.movable=true;t.behavior=RobotBehavior::Normal;
        t.segment=far(s)?20:1;t.position=w->Center(t.segment);
        t.orientation=DirectionMatrix(Subtract(start(s).position,t.position));
        t.strength=dying(s)?(s==Scene::CloakedDeath?2*one:0):100*one;
        RobotSkill skill;skill.turn_time=one;skill.field_of_view=-one;skill.firing_wait=firing(s)?3*one:0;
        skill.burst=1;t.skills.fill(skill);
        RobotWeapons weapons;
        if(firing(s)){
            auto guns=std::make_shared<RobotGuns>();guns->count=1;guns->weapon=13;guns->points[0]={0,0,2*one};t.guns=guns;
            RobotWeapon weapon{shot,6,one/2};
            auto& d=weapon.projectile;d.length=0;d.speed.fill(72*one);d.lifetime=one/16;
            d.mass=one/32;d.flash_sound=77;
            weapons.emplace(13,weapon);
        }
        level[boss_slot]=t;
        gun->BindRobots(std::move(level),std::move(weapons),std::move(child));
        gun->SetRobotControls({true,firing(s),nullptr});return gun;
    }
    Run(Scene s):scene(s),world(collision_fixture::Corridor(far(s)?22:12).Build()),
        items(pickups(s)),triggers(dying(s) && gated(s)?std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{},
            std::vector<TriggerWall>{},*world,std::vector<TriggerLink>{},1):nullptr),
        gun(launcher(s,world,items)),flight(start(s),{3*one,one/16,6*one,one/4,0},world,one,false,
            nullptr,nullptr,triggers,nullptr,items,gun) {
        events->log.reserve(128);gun->SetBossObserver(events);
    }
    void tick(unsigned n) {
        FlightAxes axes{};
        if(scene==Scene::Coincident || scene==Scene::OrdinaryCoincident)axes.fire=n==37 || n==67 || n==177;
        else if(firing(scene))axes.fire=n==1 || n==31 || n==140;
        else if(scene==Scene::CloakedDeath)axes.fire=n==1 || n==31;
        else if(scene==Scene::TerminalDeath)axes.fire=n==179;
        else if(dying(scene))axes.fire=n==1;
        events->log.clear();
        flight.Advance(axes,elapsed(n)-elapsed(n-1));
        require(flight.Ticks()==n && !flight.Death().Active() && !flight.Finished(),"unexpected flight transition");
    }
    const BossCycle& cycle()const{return gun->Bosses().at(boss_slot).cycle;}
    unsigned count(int kind)const{return std::count_if(events->log.begin(),events->log.end(),[&](const auto& e){
        return e[0]==kind && e[1]==int(boss_slot);});}
    unsigned live_helpers()const {
        unsigned n=0;for(unsigned i=prefix;i<gun->RobotSlots();++i)n+=gun->RobotVisible(i);return n;
    }
};
auto drain(Run& r) {
    using Cue=std::tuple<int,int,FixedVector,Fixed,Fixed,int>;
    std::vector<Cue> cues;
    for(const auto& s:r.gun->TakeCombatSounds(r.flight.State()))cues.emplace_back(s.id,s.segment,s.position,s.left,s.right,int(s.cue));
    if(auto g=r.gun->TakeGateSound(boss_slot))cues.emplace_back(-100,-1,FixedVector{},g->left,g->right,-1);
    r.gun->PlayBossDeathSounds(boss_slot,[&](int sound,Fixed left,Fixed right){
        cues.emplace_back(sound,-1,FixedVector{},left,right,-1);
    });
    require(!r.gun->TakeGateSound(boss_slot),"gate cue replay");
    r.gun->PlayBossDeathSounds(boss_slot,[](int,Fixed,Fixed){throw std::runtime_error("death cue replay");});
    return cues;
}
void compare(const Run& a,const Run& b,bool event=true) {
    const auto& x=*a.gun;const auto& y=*b.gun;
    require(a.flight.Ticks()==b.flight.Ticks() && a.flight.GameTime()==b.flight.GameTime() &&
        motion(a.flight.State())==motion(b.flight.State()) && a.items->Player().energy==b.items->Player().energy &&
        a.items->Player().shields==b.items->Player().shields && a.items->Player().flags==b.items->Player().flags &&
        a.items->Player().score==b.items->Player().score && a.items->Player().total_kills==b.items->Player().total_kills &&
        x.RobotSlots()==y.RobotSlots() && x.RobotKills()==y.RobotKills(),"pilot/slot state");
    require(cycle_key(a.cycle())==cycle_key(b.cycle()) && x.Bosses().at(boss_slot).rooms==y.Bosses().at(boss_slot).rooms &&
        x.Bosses().at(boss_slot).gate_rooms==y.Bosses().at(boss_slot).gate_rooms,"boss state");
    require(!event || a.events->log==b.events->log,"event order");
    require(same_list(x.Bolts(),y.Bolts(),bolt) && same_list(x.Impacts(),y.Impacts(),impact) &&
        same_list(x.RobotDebris(),y.RobotDebris(),piece),"effects");
    for(unsigned i=0;i<x.RobotSlots();++i) {
        require(x.RobotVisible(i)==y.RobotVisible(i),"hull visibility");
        if(i<prefix && i!=boss_slot)continue;
        const auto& u=x.RobotTarget(i);const auto& v=y.RobotTarget(i);
        require(std::tie(u.type_id,u.cloaked,u.radius,u.behavior)==std::tie(v.type_id,v.cloaked,v.radius,v.behavior) &&
            x.RobotExploding(i)==y.RobotExploding(i) && x.RobotShields(i)==y.RobotShields(i) &&
            same_morph(x.Morph(i),y.Morph(i)),"robot state");
        if(x.RobotVisible(i))require(motion(x.RobotMotion(i))==motion(y.RobotMotion(i)) &&
            awareness(x.Awareness(i))==awareness(y.Awareness(i)) && joints(x.Joints(i))==joints(y.Joints(i)),"robot AI/motion");
    }
    if(a.triggers) {
        const auto& p=a.triggers->Reactor();const auto& q=b.triggers->Reactor();
        require(std::tie(p.destroyed,p.timer,p.seconds,p.white,p.random)==
            std::tie(q.destroyed,q.timer,q.seconds,q.white,q.random),"reactor countdown");
    }
}
void excluded(Run& r) {
    bool rejected=false;
    try{(void)r.gun->CaptureLauncher();}
    catch(const std::invalid_argument& e) {
        require(std::string(e.what())=="Unsupported boss gate or death sequence.","wrong launcher refusal");
        rejected=true;
    }
    require(rejected,"unexpectedly admitted launcher phase");
    try{(void)r.flight.CaptureCheckpoint();}
    catch(const std::invalid_argument& e) {
        require(std::string(e.what())==(r.triggers?"Unsupported flight checkpoint owners.":
            "Unsupported boss gate or death sequence."),"wrong flight refusal");return;
    }
    throw std::runtime_error("unexpectedly admitted boss phase");
}
unsigned live(Scene s) {
    Run a(s);
    auto b=std::make_unique<Run>(s);
    const unsigned last=dying(s)?650u:1000u;
    unsigned restores=0,exclusions=0,shots=0,jumps=0,attempts=0,births=0,death_births=0,flashes=0,
        kill=0,voice=0,terminal=0,breakup=0,removed=0,cloak_start=0,first_jump=0,first_gate=0,death_attempts=0;
    for(unsigned n=1;n<=last;++n){
        const auto before=a.cycle();
        const auto shield=a.gun->RobotShields(boss_slot);
        const auto old_slots=a.gun->RobotSlots();const auto alive=a.live_helpers();
        const auto pilot_range=QuickMagnitude(Subtract(a.flight.State().position,a.gun->RobotMotion(boss_slot).position));
        a.tick(n);b->tick(n);compare(a,*b);
        const auto& c=a.cycle();const auto dt=time(n)-time(n-1);
        const auto ns=a.count(5),nj=a.count(4),na=a.count(7),nb=a.count(8);
        shots+=ns;jumps+=nj;attempts+=na;births+=nb;flashes+=a.count(6);
        if(na && !first_gate)first_gate=n;
        if(nj&&!first_jump)first_jump=n;
        if(before.death.Started()){death_attempts+=na;death_births+=nb;}
        require(ns<=1 && nj<=1 && na<=1 && nb<=na && a.gun->RobotSlots()==old_slots+nb,"event/append count");
        if(s==Scene::CloakedDeath && n==4)require(a.gun->RobotShields(boss_slot)==0 && !c.death.Started() && c.hit,
            "zero shield with contact flag");
        if((s==Scene::Coincident || s==Scene::OrdinaryCoincident) && n==181) {
            const auto expected=gated(s)?std::vector<std::array<int,3>>{{4,2,5},{7,2,-1},{8,2,6},{5,2,-1}}:
                std::vector<std::array<int,3>>{{4,2,5},{5,2,-1}};
            require(nj==1 && ns==1 && na==unsigned(gated(s)) && nb==na && before.hit && c.hit &&
                c.random!=before.random && c.last_teleport==c.time-4*one && a.events->log==expected,
                "coincident jump/gate/shot and pending hit ordering");
        }
        if((s==Scene::Coincident || s==Scene::OrdinaryCoincident) && n==182)require(before.hit && !c.hit && c.last_teleport==before.last_teleport-2*one,
            "pending hit not consumed on next tick");
        if(!before.death.Started() && c.death.Started()) {
            require(!kill && shield>=0 && a.gun->RobotShields(boss_slot)<0 && !c.death.elapsed,"kill boundary");
            kill=n;
        }
        if(!before.cloaked&&c.cloaked){if(!cloak_start)cloak_start=n;std::cout<<"scene "<<int(s)<<" cloak "<<n<<"\n";}
        if(nj)std::cout<<"scene "<<int(s)<<" jump "<<n<<" room "<<a.gun->RobotMotion(boss_slot).segment<<" shots "<<ns<<" gate "<<na<<" prior-hit "<<before.hit<<" pending-hit "<<c.hit<<"\n";
        if(na)std::cout<<"scene "<<int(s)<<" gate "<<n<<" created "<<nb<<" dying "<<before.death.Started()<<"\n";
        if(before.death.Started() && !before.death.Finished()){
            require(c.death.elapsed==before.death.elapsed+dt && c.start==before.start && c.end==before.end &&
                c.cloaked==before.cloaked && c.random==before.random && !nj,"dying no cloak or teleport");
            const bool crossing=c.death.SoundStarted()&&!before.death.SoundStarted();
            U32 rng=before.death.random;bool flash=false;
            if(!crossing && draw(rng)<unsigned(dt*(before.death.SoundStarted()?16:8))) {
                flash=true;for(unsigned i=0;i<6;++i)draw(rng);
            }
            require(c.death.random==rng && a.count(6)==unsigned(flash),"live death RNG/flash");
            if(crossing)voice=n;
            if(c.death.Finished()){
                terminal=n;require(!na&&!ns && c.time==before.time,"terminal no AI/gate");
                if(s==Scene::TerminalDeath)require(n==543 && time(n)-before.gate.last>gate_interval &&
                    before.time-before.gate.last==gate_interval && c.gate.signal==BossGate::Signal::Unchanged,
                    "terminal coincidence not isolated");
            }
        } else if(before.death.Finished())require(c.death.elapsed==before.death.elapsed&&!na&&!ns&&!nj && c.time==before.time,"post-terminal stop");
        if(!c.death.Finished())require(c.time==time(n),"active AI clock");
        if(!far(s) && gated(s) && !c.death.Finished())
            require(na==unsigned(c.time-before.gate.last>gate_interval),"near gate due independent of death and cloak");
        if(!gated(s))require(!na && c.gate.random==1 && !c.gate.last,"ordinary boss not a gate owner");
        U32 expected=before.gate.random;
        if(na) {
            const unsigned draws=alive>2*difficulty+3?2:4;
            for(unsigned k=0;k<draws;++k)draw(expected);
            require(c.gate.last==(nb?c.time:c.time-3*gate_interval/4),"gate consequence");
        } else require(c.gate.last==before.gate.last,"gate clock changed without attempt");
        require(c.gate.random==expected,"gate RNG consequence");
        if(far(s) && s==Scene::FarCloaked && a.gun->CloakSearch().Active() && pilot_range>=600*one)
            require(!na,"cloaked distant pilot permitted gate");
        if(nj && s==Scene::FarCloaked)require(!na,"far gate used post-jump range");
        if(kill && a.gun->RobotExploding(boss_slot)&&!breakup)breakup=n;
        if(kill && !a.gun->RobotVisible(boss_slot)&&!removed)removed=n;
        if(a.triggers)require(a.triggers->Reactor().destroyed==bool(terminal),"reactor terminal handoff");
        auto kills=a.gun->TakeRobotKills(),other=b->gun->TakeRobotKills();
        auto kill_key=[](const RobotKill& k){return std::tie(k.slot,k.cause,k.source_robot,k.credited,k.points,k.score,k.extra_lives);};
        require(same_list(kills,other,kill_key),"kill report");
        if(!kills.empty())require(kill==n && kills.size()==1 && kills[0].slot==int(boss_slot) && kills[0].credited &&
            kills[0].points==123,"unexpected kill");
        const auto cues=drain(a),cues_b=drain(*b);
        require(cues==cues_b,"sound order/stereo");
        const auto count_cue=[&](int id){return std::count_if(cues.begin(),cues.end(),[&](auto& x){
            return std::get<0>(x)==id && std::get<5>(x)==-1;});};
        require(count_cue(BossDeath::dying_sound)==int(voice==n) &&
            count_cue(BossDeath::explosion_sound)==int(terminal==n) && count_cue(-100)==int(nb),"gate/death cues");
        require(drain(a).empty() && drain(*b).empty(),"replayed consumed cues");
        if(s==Scene::Ordinary || s==Scene::OrdinaryCoincident || (s==Scene::OrdinaryDeath && !kill)) {
            const auto saved=b->flight.CaptureCheckpoint();
            const auto& record=saved.launcher.bosses;
            require(record.size()==1 && record[0].slot==boss_slot && record[0].kind==1 &&
                record[0].time==c.time && record[0].start==c.start && record[0].last_teleport==c.last_teleport &&
                record[0].random==c.random && record[0].hit==c.hit,"checkpoint boss record");
            auto fresh=std::make_unique<Run>(s);
            if(s==Scene::OrdinaryCoincident && n==181){
                for(unsigned variant=0;variant<4;++variant){
                    auto bad=saved;auto& m=bad.launcher.bosses.front();
                    if(variant==0)++m.slot;
                    if(variant==1)m.kind=2;
                    if(variant==2)m.start=m.time+1;
                    if(variant==3)m.last_teleport=m.time+1;
                    bool rejected=false;
                    try{fresh->flight.RestoreCheckpoint(bad);}
                    catch(const std::invalid_argument&){rejected=true;}
                    require(rejected && fresh->flight.Ticks()==0 && cycle_key(fresh->cycle())==cycle_key(BossCycle{}),
                        "malformed boss partially restored");
                }
            }
            fresh->flight.RestoreCheckpoint(saved);compare(a,*fresh,false);
            require(fresh->events->log.empty()&&drain(*fresh).empty(),"restore replay");
            b=std::move(fresh);++restores;
        } else if(n==1 || kill==n || voice==n || terminal==n || breakup==n || removed==n || (na&&attempts==1) || (nj&&jumps==1)) {
            excluded(a);compare(a,*b);++exclusions;
        }
    }
    if(s==Scene::FarVisible)require(first_gate==181 && first_jump==742,"far visible gate");
    if(s==Scene::FarCloaked)require(first_gate==743 && first_jump==742,"pre-teleport gate snapshot");
    if(s==Scene::Coincident || s==Scene::OrdinaryCoincident)require(first_jump==181 && first_gate==(gated(s)?181u:0u) && jumps==2,"coincidence run");
    if(dying(s)) {
        require(kill && voice && terminal && breakup && removed,"missing death phases");
        require(time(voice)-time(kill)>voice_threshold && time(voice-1)-time(kill)<=voice_threshold &&
            time(terminal)-time(kill)>death_duration && time(terminal-1)-time(kill)<=death_duration &&
            time(breakup)-time(terminal-1)>=one/4 && time(breakup-1)-time(terminal-1)<one/4 &&
            time(removed)-time(breakup)>=one/4 && time(removed-1)-time(breakup)<one/4,"death phase boundaries");
        require(kill && voice && terminal && breakup && removed && a.gun->RobotKills()==1 &&
            a.items->Player().score==123 && !jumps,"death lifecycle not reached");
        if(gated(s))require(death_births>0,"no dying helper creation");
        if(s==Scene::CloakedDeath)require(cloak_start && cloak_start<kill && a.cycle().cloaked,"cloaked death not reached");
        if(s==Scene::VisibleDeath || s==Scene::OrdinaryDeath)require(!cloak_start,"visible death became cloaked");
    }
    if(firing(s))require(shots && jumps && cloak_start,"live combat not reached");
    if(far(s))require(first_gate&&first_jump,"far branches not reached");
    std::cout<<"scene "<<int(s)<<" ticks "<<last<<" restored "<<restores<<" excluded "<<exclusions
        <<" shots "<<shots<<" jumps "<<jumps<<" attempts "<<attempts<<" births "<<births<<" dying attempts "<<death_attempts
        <<" dying births "<<death_births<<" flashes "<<flashes<<" kill "<<kill<<" voice "<<voice<<" terminal "<<terminal
        <<" breakup "<<breakup<<" removed "<<removed<<" first cloak "<<cloak_start<<" first jump "<<first_jump
        <<" first gate "<<first_gate<<" gate last "<<a.cycle().gate.last<<" gate rng "<<a.cycle().gate.random<<"\n";
    a.flight.Reset();b->flight.Reset();compare(a,*b);
    require(!a.flight.Ticks() && cycle_key(a.cycle())==cycle_key(BossCycle{}) &&
        !a.gun->RobotTarget(boss_slot).cloaked && a.gun->RobotSlots()==prefix &&
        drain(a).empty() && drain(*b).empty(),"fresh scope retains boss state");
    return last;
}
}
int main()try{
    cycle_matrix();death_matrix();unsigned total=0;
    for(Scene s:{Scene::Ordinary,Scene::Super,Scene::VisibleDeath,Scene::CloakedDeath,Scene::TerminalDeath,
                 Scene::OrdinaryDeath,Scene::FarVisible,Scene::FarCloaked,Scene::Coincident,Scene::OrdinaryCoincident})total+=live(s);
    std::cout<<"completed tick comparisons "<<total<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
