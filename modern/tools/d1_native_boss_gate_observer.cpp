// External data-free observer for the separate boss-gate evidence pin.
// Only public DescentCore interfaces; no engine mutation or save-file encoding.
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

Fixed interval(unsigned d) {return (10-d)*one/2;}
constexpr std::array<unsigned,21> types{0,1,8,9,10,11,12,15,16,18,19,20,22,0,8,11,19,20,8,20,8};
// Corridor adjacency, including the historical duplicate start entry.
const std::vector<int> rooms{1,2,0,3,1,4,5,6,7,8,9,10,11};
std::optional<GateArrival> pick(const D1Collision& w,unsigned d,unsigned alive,U32& rng) {
    auto type=types[draw(rng)*types.size()/32768];
    auto room=rooms[draw(rng)*rooms.size()/32768];
    if(alive>2*d+3) return {};
    auto corner=draw(rng)*8/32768;
    auto fraction=Fixed(draw(rng));
    auto center=w.Center(room);
    return GateArrival{type,room,ScaleAdd(center,Subtract(w.Corner(room,corner),center),fraction)};
}
void clock_matrix() {
    unsigned cases=0,retries=0;
    for(unsigned d=0;d<5;++d) {
        const auto i=interval(d);
        require(BossGate::Interval(d)==i,"interval");
        for(auto base:{std::int64_t(0),std::int64_t(1)<<33})
            for(Fixed e:{0,i/2-1,i/2,i/2+1,i-1,i,i+1})
                for(Fixed range:{600*one-1,600*one,600*one+1}) for(bool visible:{false,true}) {
                    BossGate g;g.last=base;
                    const bool eligible=visible || range<600*one;
                    const bool due=eligible && e>i;
                    require(g.Due(base+e,d,range,visible)==due,"due boundary");
                    const auto signal=!eligible?BossGate::Signal::Unchanged:
                        e>i/2?BossGate::Signal::Restart:BossGate::Signal::Stop;
                    require(g.signal==signal && g.last==(due?base+e-3*i/4:base) && g.random==1,"clock/indicator");
                    ++cases;
                    if(due) {
                        auto successful=g;successful.Created(base+e);
                        require(successful.last==base+e && !successful.Due(base+e+i,d,0,true) &&
                            successful.Due(base+e+i+1,d,0,true),"success retry boundary");
                        require(!g.Due(base+e+i/4,d,0,true) && g.Due(base+e+i/4+1,d,0,true),"failed retry boundary");
                        ++retries;
                    }
                }
    }
    std::cout<<"clock cases "<<cases<<" failed/success retry pairs "<<retries<<"\n";
}
void selection_matrix(const D1Collision& w) {
    unsigned cases=0,rejected=0;
    RobotBoss b(w,1,one,nullptr,true);
    require(b.gate_rooms==rooms,"fixture gate ordering");
    for(unsigned d=0;d<5;++d) for(unsigned alive=0;alive<=2*d+5;++alive) for(U32 seed=1;seed<=16;++seed) {
        U32 expected=seed;b.cycle.gate.random=seed;
        const auto a=pick(w,d,alive,expected), actual=b.PickArrival(w,d,alive);
        require(bool(a)==bool(actual) && b.cycle.gate.random==expected,"selection admission/RNG");
        if(a) {
            require(a->type==actual->type && a->segment==actual->segment && a->position==actual->position,"selection identity");
            require(!actual->Overlaps(a->segment,Add(a->position,{one,0,0}),one) &&
                actual->Overlaps(a->segment,Add(a->position,{one-1,0,0}),one) &&
                !actual->Overlaps(a->segment+1,a->position,one),"strict room overlap");
        } else ++rejected;
        ++cases;
    }
    std::cout<<"selection cases "<<cases<<" cap rejected "<<rejected<<"\n";
}
DropTypes drop_types() {
    DropTypes t{};for(unsigned i:{1u,2u,22u}) t[i]={one/2,one/8,4,-1};return t;
}
void item_matrix(const D1Collision& w) {
    FlightState source;source.segment=0;source.position=w.Center(0);
    for(unsigned id:{1u,2u,12u,13u}) for(bool gated:{false,true}) {
        PlayerResources player; player.flags|=quad_lasers_flag;player.inventory.primary_flags|=2;
        D1Pickups items({},player,2,drop_types());
        U32 seed=1,expected=1;
        const unsigned result=id==12?1:id==13?22:id;
        const bool suppressed=gated && result==1;
        const unsigned count=suppressed?0:1;
        if(id>=12) draw(expected);
        if(!suppressed) for(unsigned n=0;n<(result==22?3u:4u);++n) draw(expected);
        auto batch=items.DropRobotItems({7,static_cast<std::uint8_t>(id),1,0,true},source,w,10,seed,gated);
        require(batch.id==result && batch.requested==count && batch.created==count && seed==expected,"boss contents rule or RNG");
        std::cout<<"item "<<id<<" gated "<<gated<<" result "<<batch.id<<" created "<<count<<" rng "<<seed<<"\n";
    }
}
enum class Mode { Cap, DelayKill, ExplosionKill, Capacity, RobotBlock, PilotBlock, RetainedBudget };
struct Run {
    Mode mode;
    unsigned difficulty,prefix;
    std::shared_ptr<D1Collision> world=collision_fixture::Corridor(12).Build();
    std::shared_ptr<D1Pickups> items;
    std::shared_ptr<Events> events=std::make_shared<Events>();
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    static FlightState start(Mode mode,const D1Collision& w) {
        U32 seed=1;const auto first=pick(w,0,0,seed).value();
        FlightState s; s.position=mode==Mode::PilotBlock?first.position:FixedVector{0,0,15*one};
        if(mode!=Mode::PilotBlock) s.orientation=DirectionMatrix(Subtract(first.position,s.position));
        return s;
    }
    static auto launcher(Mode mode,unsigned d,unsigned prefix,const std::shared_ptr<D1Collision>& w,const std::shared_ptr<D1Pickups>& items) {
        LaserDefinition shot; shot.wait=one/8; shot.energy=one; shot.radius=one/4; shot.length=one;
        shot.lifetime=one/6; shot.speed.fill(240*one); shot.strength.fill(one); shot.flash_sound=83;
        std::array<LaserDefinition,4> levels; levels.fill(shot);
        auto gun=std::make_shared<D1Laser>(levels,std::array<FixedVector,8>{},w,items,nullptr,d);
        HomingRobot t; t.segment=0;t.position=w->Center(0);t.radius=one;t.strength=0;t.mass=4096*one;t.death_time=one/2;t.death_clip=3;
        t.movable=false;t.factory_model=model();t.score_value=123;t.contents={7,1,1,0,true};t.sounds.explosion=11;
        HomingTargets child(23), level(prefix);
        for(unsigned id=0;id<child.size();++id) {t.type_id=id;child[id]=t;}
        t.type_id=21;t.boss=2;t.movable=true;t.behavior=RobotBehavior::Normal;t.segment=1;t.position=w->Center(1);t.strength=100*one;
        RobotSkill skill;skill.turn_time=one;skill.field_of_view=-one;t.skills.fill(skill);level[boss_slot]=t;
        if(mode==Mode::RobotBlock) {
            U32 seed=1;auto a=pick(*w,d,0,seed).value();
            t.boss=0;t.movable=false;t.type_id=3;t.position=a.position;t.segment=a.segment;level[3]=t;
        }
        gun->BindRobots(std::move(level),{},std::move(child));
        gun->SetRobotControls({true,false,nullptr});return gun;
    }
    Run(Mode m,unsigned d):mode(m),difficulty(d),prefix(m==Mode::Capacity?349:m==Mode::RetainedBudget?345:6),
        items(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},PlayerResources{},d,drop_types())),
        gun(launcher(m,d,prefix,world,items)),flight(start(m,*world),{3*one,one/16,6*one,one/4,0},world,one,false,
            nullptr,nullptr,nullptr,nullptr,items,gun) {
        events->log.reserve(128);gun->SetBossObserver(events);
    }
    void tick(unsigned n,bool fire) {
        FlightAxes axes{};axes.fire=fire;
        flight.Advance(axes,elapsed(n)-elapsed(n-1));
        require(flight.Ticks()==n && !flight.Death().Active() && !flight.Finished(),"unexpected flight transition");
    }
    const BossCycle& cycle() const {return gun->Bosses().at(boss_slot).cycle;}
    unsigned alive() const {unsigned n=0;for(unsigned i=prefix;i<gun->RobotSlots();++i)n+=gun->RobotVisible(i);return n;}
};
void compare(const Run& a,const Run& b) {
    const auto& x=*a.gun; const auto& y=*b.gun;
    const auto& p=a.cycle();const auto& q=b.cycle();
    require(std::tie(p.time,p.start,p.end,p.last_teleport,p.random,p.cloaked,p.hit,p.gate.last,p.gate.random,p.gate.signal)==
        std::tie(q.time,q.start,q.end,q.last_teleport,q.random,q.cloaked,q.hit,q.gate.last,q.gate.random,q.gate.signal),"boss state differs");
    require(a.flight.Ticks()==b.flight.Ticks() && a.flight.GameTime()==b.flight.GameTime() &&
        motion(a.flight.State())==motion(b.flight.State()) &&
        a.items->Player().energy==b.items->Player().energy && a.items->Player().shields==b.items->Player().shields &&
        a.items->Player().score==b.items->Player().score && x.RobotSlots()==y.RobotSlots() &&
        x.RobotKills()==y.RobotKills() && a.events->log==b.events->log,"flight, reports or pilot differs");
    require(same_list(x.Bolts(),y.Bolts(),bolt) && same_list(x.Impacts(),y.Impacts(),impact) &&
        same_list(x.RobotDebris(),y.RobotDebris(),piece),"effect differs");
    for(unsigned i=0;i<x.RobotSlots();++i) {
        require(x.RobotVisible(i)==y.RobotVisible(i),"hull visibility differs");
        if(i<a.prefix && i!=boss_slot && !(a.mode==Mode::RobotBlock && i==3)) continue;
        const auto& u=x.RobotTarget(i);const auto& v=y.RobotTarget(i);
        require(std::tie(u.type_id,u.segment,u.position,u.radius,u.orientation,u.cloaked,u.behavior)==
            std::tie(v.type_id,v.segment,v.position,v.radius,v.orientation,v.cloaked,v.behavior) &&
            x.RobotExploding(i)==y.RobotExploding(i) && x.RobotShields(i)==y.RobotShields(i) &&
            same_morph(x.Morph(i),y.Morph(i)),"robot state differs");
        if(x.RobotVisible(i)) require(motion(x.RobotMotion(i))==motion(y.RobotMotion(i)) &&
            awareness(x.Awareness(i))==awareness(y.Awareness(i)) && joints(x.Joints(i))==joints(y.Joints(i)),"live AI/pose differs");
    }
}
auto drain(Run& r) {
    std::vector<std::tuple<int,int,FixedVector,Fixed,Fixed,CombatCue>> cues;
    for(const auto& s:r.gun->TakeCombatSounds(r.flight.State())) cues.emplace_back(s.id,s.segment,s.position,s.left,s.right,s.cue);
    return cues;
}
void excluded(Run& r) {
    try { (void)r.flight.CaptureCheckpoint(); }
    catch(const std::invalid_argument& e) {require(std::string(e.what())=="Unsupported launcher state for flight checkpoint.","wrong exclusion");return;}
    throw std::runtime_error("boss checkpoint unexpectedly admitted");
}
unsigned live(Mode mode,unsigned d) {
    Run a(mode,d),b(mode,d);
    auto& x=*a.gun;auto& y=*b.gun;
    const auto i=interval(d);
    const unsigned cap=2*d+4;
    unsigned attempts=0,successes=0,capfails=0,blocked=0,firstcap=0,fire=0,kill=0,breakup=0,removed=0,
        phase_retry=0,replacement=0,budget_retries=0,captures=0,peak=0,n=0;
    U32 rng=1;std::int64_t last=0;
    const bool retained=mode==Mode::RetainedBudget;
    const bool killing=mode==Mode::DelayKill || mode==Mode::ExplosionKill || retained;
    const bool block=mode==Mode::RobotBlock || mode==Mode::PilotBlock;
    for(n=1;n<=8000;++n) {
        const unsigned alive=a.alive(),slots=x.RobotSlots();
        const auto elapsed=time(n)-last;
        const bool due=elapsed>i;
        const auto signal=elapsed>i/2?BossGate::Signal::Restart:BossGate::Signal::Stop;
        std::optional<GateArrival> arrival;
        bool geometric_block=false;
        if(due) {
            arrival=pick(*a.world,d,alive,rng);
            if(arrival) {
                const bool robot_blocked=!x.CanGateAt(*arrival);
                const bool pilot_blocked=arrival->Overlaps(a.flight.State().segment,a.flight.State().position,2*one);
                geometric_block=robot_blocked || pilot_blocked;
                if(block && !attempts) require(robot_blocked==(mode==Mode::RobotBlock) &&
                    pilot_blocked==(mode==Mode::PilotBlock),"blocker isolation");
            }
        }
        a.events->log.clear();b.events->log.clear();
        a.tick(n,n==fire);b.tick(n,n==fire);
        compare(a,b);
        const auto cue=x.TakeGateSound(boss_slot),other=y.TakeGateSound(boss_slot);
        require(bool(cue)==bool(other) && (!cue || (cue->left==other->left && cue->right==other->right)),"gate sound differs");
        require(!x.TakeGateSound(boss_slot) && !y.TakeGateSound(boss_slot),"gate cue replay");
        const auto event=[&](int kind){return std::count_if(a.events->log.begin(),a.events->log.end(),
            [&](const auto& e){return e[0]==kind && e[1]==int(boss_slot);});};
        require(event(7)==int(due),"attempt tick");
        const bool admitted=event(8)!=0;
        require(event(8)<=1 && bool(cue)==admitted && x.RobotSlots()==slots+unsigned(admitted),"creation/slot/cue");
        if(due) {
            ++attempts;
            if(admitted) {
                ++successes; last=time(n);
                require(arrival && x.RobotTarget(slots).type_id==arrival->type &&
                    x.RobotMotion(slots).segment==arrival->segment && x.RobotMotion(slots).position==arrival->position &&
                    x.RobotVisible(slots) && alive<cap,"new helper identity");
                require(std::count_if(x.Impacts().begin(),x.Impacts().end(),[&](const auto& e){
                    return e.clip==Matcen::clip && e.segment==arrival->segment && e.position==arrival->position &&
                        e.age<=time(n)-time(n-1);})==1,"creation grid");
                if(removed && !replacement) replacement=n;
            } else {
                last=time(n)-3*i/4;
                if(!arrival) {
                    require(alive==cap,"cap rejected below cap");++capfails;
                    if(!firstcap) {
                        firstcap=n;
                        if(killing) fire=n+(mode==Mode::ExplosionKill?51:66);
                    } else if(killing && !phase_retry && n>fire) {
                        require(x.RobotVisible(a.prefix) && x.RobotShields(a.prefix)<0 &&
                            x.RobotExploding(a.prefix)==(mode==Mode::ExplosionKill),"cap retry not in requested death phase");
                        phase_retry=n;
                    }
                } else {
                    ++blocked;
                    if(retained && removed) {
                        require(alive==cap-1 && slots==349 && x.Bolts().empty() && x.RobotDebris().empty(),
                            "retained budget occupancy");
                        if(!geometric_block && !event(4) && x.Impacts().empty()) {
                            ++budget_retries;
                            std::cout<<"retained budget alone at tick "<<n<<" active "<<alive<<" slots "<<slots<<"\n";
                        }
                    } else if(mode!=Mode::Capacity && !geometric_block && !event(4))
                        throw std::runtime_error("unexplained blocked placement");
                }
                require(std::none_of(x.Impacts().begin(),x.Impacts().end(),[&](const auto& e){
                    return e.clip==Matcen::clip && e.age<=time(n)-time(n-1);}),"grid on failed gate");
            }
            if(block && attempts==1) require(!admitted && arrival && geometric_block,"first blocker not effective");
            if(mode==Mode::Capacity) require(!admitted && arrival,"budget failure");
        } else require(!admitted,"unexpected creation");
        const auto& gate=a.cycle().gate;
        require(a.cycle().time==time(n) && gate.last==last && gate.signal==signal && gate.random==rng,"live gate clock/RNG");
        auto k=x.TakeRobotKills(),l=y.TakeRobotKills();
        require(k.size()==l.size(),"kill count differs");
        if(!k.empty()) {
            require(killing && !kill && k.size()==1 && k[0].slot==int(a.prefix) && k[0].credited &&
                k[0].points==123 && l[0].slot==k[0].slot && l[0].score==k[0].score,"unexpected helper kill");
            kill=n;
        }
        require(x.TakeRobotItemDrops().empty() && y.TakeRobotItemDrops().empty(),"unexpected helper item");
        require(x.TakeRobotBirths().empty() && y.TakeRobotBirths().empty(),"unexpected offspring");
        require(drain(a)==drain(b),"combat sounds differ");
        if(kill && !breakup && x.RobotExploding(a.prefix)) breakup=n;
        if(kill && !removed && !x.RobotVisible(a.prefix)) removed=n;
        peak=std::max(peak,a.alive());
        require(peak<=cap,"excess helpers");
        if(n==1 || n==firstcap || n==phase_retry || n==replacement) {excluded(a);++captures;compare(a,b);}
        if((mode==Mode::Cap && capfails>=2) || (killing && replacement) || (retained && budget_retries>=2) ||
            (mode==Mode::Capacity && attempts>=3) || (block && successes)) break;
    }
    require(n<=8000,"live case timeout");
    if(mode==Mode::Cap || killing) require(peak==cap && capfails>=2,"missing saturation");
    if(killing) require(kill && breakup && removed && phase_retry && (retained?budget_retries>=2:replacement!=0) && x.RobotKills()==1 &&
        a.items->Player().score==123 && !x.RobotVisible(a.prefix) &&
        x.RobotSlots()==a.prefix+successes && a.alive()==cap-unsigned(retained),"missing kill/removal/replacement");
    std::cout<<"live mode "<<int(mode)<<" d "<<d<<" ticks "<<n<<" attempts "<<attempts<<" births "<<successes
        <<" cap-fail "<<capfails<<" other-fail "<<blocked<<" peak "<<peak<<" first-cap "<<firstcap
        <<" fire "<<fire<<" kill "<<kill<<" breakup "<<breakup<<" removed "<<removed<<" phase-retry "<<phase_retry
        <<" replacement "<<replacement<<" retained-budget-retries "<<budget_retries<<" rng "<<rng<<" excluded "<<captures<<"\n";
    return n;
}
}
int main() try {
    auto w=collision_fixture::Corridor(12).Build();
    clock_matrix();selection_matrix(*w);item_matrix(*w);
    unsigned total=live(Mode::DelayKill,0);
    total+=live(Mode::ExplosionKill,0);
    for(unsigned d=1;d<5;++d) total+=live(Mode::Cap,d);
    total+=live(Mode::Capacity,2);
    total+=live(Mode::RobotBlock,2);
    total+=live(Mode::PilotBlock,2);
    total+=live(Mode::RetainedBudget,0);
    std::cout<<"completed tick comparisons "<<total<<" (additional exclusion checks separate)\n";
    return 0;
} catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
