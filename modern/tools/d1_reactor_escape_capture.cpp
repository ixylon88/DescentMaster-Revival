// Controlled native observer: invented geometry, no original resources.
// Real projectile damage, full countdown, derived-state and terminal probes.
#include "collision_fixtures.h"
#include "continuation_fixture.h"
#include "core/d1_bonus.h"
#include "core/flight_checkpoint.h"
#include "core/flight_simulation.h"
#include "laser_fixtures.h"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>

namespace {
using namespace descent;
using namespace gameplay;
using namespace physics;
using namespace math;
struct Lane { const char* name; unsigned difficulty; bool boss,wreck,secret; unsigned lives; };
constexpr Lane lanes[]={{"d0",0,false,true,false,3},{"d1",1,false,true,false,3},
    {"d2",2,false,true,false,3},{"d3",3,false,true,false,3},{"d4",4,false,true,false,3},
    {"last_life",4,false,false,false,1},{"boss",4,true,false,false,3},{"secret",4,false,false,true,3}};
void Check(bool ok,const char* why) { if(!ok) throw std::runtime_error(why); }
void Vec(std::ostream& s,const FixedVector& v) { s<<'['<<v[0]<<','<<v[1]<<','<<v[2]<<']'; }
void Matrix(std::ostream& s,const FixedMatrix& m) {
    s<<'['; for(unsigned i=0;i<3;++i) { if(i) s<<','; Vec(s,m[i]); } s<<']';
}
void Audio(std::ostream& s,const ReactorCountdown::Audio& a) {
    s<<'['<<a.voice<<','<<a.sirens<<','<<(a.detonated?"true":"false")<<']';
}
std::shared_ptr<D1Collision> Mine() {
    collision_fixture::Corridor c(3);
    for(unsigned i=0;i<2;++i) c.segments[i].walls[4]=c.segments[i+1].walls[5]=true;
    return c.Build();
}
std::shared_ptr<D1Doors> Doors(const D1Collision& m) {
    DoorDefinition front{{{{0,4,8,1},{1,5,8,1}}},one,6};
    DoorDefinition back{{{{1,4,8,1},{2,5,8,1}}},2*one,8};
    front.open_sound=15; back.open_sound=16;
    return std::make_shared<D1Doors>(std::vector<DoorDefinition>{front,back},m);
}
std::shared_ptr<D1Triggers> Triggers(Lane l,const D1Collision& m) {
    const auto flag=l.secret?D1TriggerFlag::SecretExit:D1TriggerFlag::Exit;
    return std::make_shared<D1Triggers>(std::vector<TriggerDefinition>{{static_cast<std::uint16_t>(static_cast<unsigned>(flag)|16),one,{}}},
        std::vector<TriggerWall>{{0,4,1,0,D1WallType::Door},{1,5,0,-1,D1WallType::Door},
                                 {1,4,3,-1,D1WallType::Door},{2,5,2,-1,D1WallType::Door}},
        m,std::vector<TriggerLink>{{2,5},{0,4}},0);
}
PlayerResources Entry(Lane l) { PlayerResources p; p.lives=static_cast<std::uint8_t>(l.lives); return p; }
auto Lasers() { auto d=laser_fixture::Definitions(); d[0].strength.fill(125*one); return d; }
struct Observer:ReactorObserver {
    unsigned hits=0,flashes=0,rumble=0;
    void OnReactorVolley(int,unsigned) noexcept override {}
    void OnBlockedVolley(unsigned) noexcept override {}
    void OnReactorHit() noexcept override { ++hits; }
    void OnWreckFlash(bool s) noexcept override { ++flashes; if(s) ++rumble; }
    void OnReactorReset() noexcept override { Clear(); }
    void Clear() noexcept { hits=flashes=rumble=0; }
};
struct DoorsObserver:DoorActionObserver {
    unsigned opened=0;
    void OnDoorOpening() noexcept override { ++opened; }
    void OnDoorsReset() noexcept override { opened=0; }
};
struct Run {
    Lane lane;
    std::shared_ptr<D1Collision> mine=Mine();
    std::shared_ptr<D1Doors> doors=Doors(*mine);
    std::shared_ptr<D1Triggers> triggers;
    std::shared_ptr<D1Pickups> pilot;
    std::shared_ptr<D1Laser> gun;
    FlightSimulation flight;
    std::shared_ptr<Observer> event=std::make_shared<Observer>();
    std::shared_ptr<DoorsObserver> opening=std::make_shared<DoorsObserver>();
    explicit Run(Lane l):lane(l),triggers(Triggers(l,*mine)),
        pilot(std::make_shared<D1Pickups>(std::vector<PickupDefinition>{},Entry(l),l.difficulty)),
        gun(std::make_shared<D1Laser>(Lasers(),laser_fixture::Guns(),mine,pilot,doors,l.difficulty)),
        flight(FlightState{},{4*one,one/16,12*one,one/4,0},mine,one,false,doors,{},triggers,{},pilot,gun) {
        if(l.boss) {
            HomingRobot boss;
            boss.position={0,0,14*one}; boss.segment=0; boss.radius=3*one;
            boss.strength=125*one; boss.score_value=5000; boss.death_clip=3; boss.death_time=one/2; boss.mass=4096*one;
            boss.type_id=5; boss.boss=1; boss.behavior=RobotBehavior::Normal;
            RobotSkill skill; skill.turn_time=one; skill.field_of_view=-one; boss.skills.fill(skill);
            HomingTargets level(3); level[2]=boss;
            gun->BindRobots(std::move(level),{}); gun->SetRobotFire(false);
        } else gun->BindReactor({{0,0,14*one},3*one,0,true},1,l.wreck);
        gun->SetReactorObserver(event); doors->SetObserver(opening);
    }
    void Tick(unsigned t, bool fire=true) {
        event->Clear(); opening->opened=0;
        FlightAxes axes; axes.fire=fire && (t==1 || (!lane.boss && t==31));
        flight.Advance(axes,16'666'667);
        Check(flight.Ticks()==t,"lost tick");
    }
    std::vector<std::tuple<int,Fixed,Fixed>> Cues() {
        std::vector<std::tuple<int,Fixed,Fixed>> a;
        triggers->PlayCountdown([&](int id,Fixed vol){a.emplace_back(id,vol,-1);},
                                [&](int id,Fixed vol){a.emplace_back(id,vol,-2);});
        gun->PlayReactorSounds([&](int id,Fixed left,Fixed right){a.emplace_back(id,left,right);});
        if(lane.boss) gun->PlayBossDeathSounds(2,[&](int id,Fixed left,Fixed right){a.emplace_back(id,left,right);});
        return a;
    }
    std::string Core() const {
        const auto& c=triggers->Reactor(); const auto& p=pilot->Player();
        std::ostringstream s;
        s<<'['<<(c.destroyed?"true":"false")<<','<<c.timer<<','<<c.seconds<<','<<c.white
         <<','<<c.flash_size<<','<<c.random<<','; Audio(s,c.audio);
        s<<','<<static_cast<int>(flight.Exit())<<','<<static_cast<int>(flight.Death().Stage())
         <<','<<p.score<<','<<p.total_kills<<','<<static_cast<unsigned>(p.lives)<<','<<p.energy<<','<<p.shields
         <<','<<(p.dead?"true":"false")<<','<<(p.ghost?"true":"false")<<','<<(p.endlevel?"true":"false")<<','<<p.hostages_on_board+0<<',';
        if(const auto& r=gun->Reactor();r) s<<'['<<r->shields<<','<<r->random<<','<<(r->body.active?"true":"false")<<','<<(r->fire.hit?"true":"false")<<']';
        else s<<"null";
        s<<']'; return s.str();
    }
    std::string State(bool capture) const {
        const auto& m=flight.State(); std::ostringstream s;
        s<<"{\"tick\":"<<flight.Ticks()<<",\"time\":"<<flight.GameTime()<<",\"core\":"<<Core()
         <<",\"ship\":["<<m.segment<<','; Vec(s,m.position); s<<','; Vec(s,m.velocity); s<<','; Matrix(s,m.orientation);
        s<<','; Vec(s,m.rotational_velocity); s<<','<<m.turnroll<<"],\"exit_motion\":"; Vec(s,flight.ExitMotion());
        s<<",\"doors\":[";
        for(unsigned i=0;i<2;++i) {
            if(i) s<<',';
            const auto& d=doors->Status(i);
            s<<'['<<static_cast<int>(d.phase[0])<<','<<static_cast<int>(d.phase[1])<<','<<d.time<<','<<d.frame<<','<<d.front
             <<','<<static_cast<unsigned>(d.flags[0])<<','<<static_cast<unsigned>(d.flags[1])<<']';
        }
        s<<"],\"active\":"<<doors->ActiveCount()<<",\"trigger\":["<<triggers->State(0).flags<<','<<triggers->State(0).time
         <<"],\"effects\":[";
        bool comma=false;
        for(const auto& e:gun->Impacts()) {
            if(comma) s<<',';
            comma=true;
            s<<'['<<e.slot<<','<<e.age<<','<<e.size<<','<<e.segment<<','<<e.clip<<','<<e.attached_to<<','; Vec(s,e.position); s<<']';
        }
        s<<"],\"bolts\":"<<gun->Bolts().size()<<",\"boss\":";
        if(lane.boss) {
            const auto& b=gun->Bosses().at(2).cycle;
            s<<'['<<b.death.elapsed<<','<<b.death.random<<','<<(gun->RobotVisible(2)?"true":"false")<<']';
        } else s<<"null";
        if(capture) {
            const auto f=flight.CaptureCheckpoint(); const auto& c=*f.triggers->countdown;
            s<<",\"remainder\":"<<f.remainder<<",\"delivered\":"; Audio(s,c.delivered);
            s<<",\"reactor_pending\":";
            if(f.launcher.reactor) {
                const auto& a=f.launcher.reactor->audio;
                s<<'['<<a.launches<<','<<(a.hit?"true":"false")<<','<<(a.death?"true":"false")<<','<<(a.rumble?"true":"false")
                 <<','<<a.left<<','<<a.right<<','<<a.shot_left<<','<<a.shot_right<<']';
            } else s<<"null";
            s<<",\"door_order\":[";
            for(unsigned i=0;i<f.doors->active.size();++i) { if(i) s<<','; s<<f.doors->active[i]; }
            s<<"]";
        }
        s<<'}'; return s.str();
    }
    void ClearDoorSounds(){doors->ClearSounds();}
};
std::string CueJson(const std::vector<std::tuple<int,Fixed,Fixed>>& a) {
    std::ostringstream s; s<<'[';
    for(unsigned i=0;i<a.size();++i) {
        if(i) s<<',';
        const auto [id,l,r]=a[i]; s<<'['<<id<<','<<l<<','<<r<<']';
    }
    s<<']'; return s.str();
}
void Equal(Run& a,Run& b,bool at_cut=false) {
    if(a.State(at_cut)!=b.State(at_cut))
        throw std::runtime_error(std::string(a.lane.name)+" state mismatch tick "+std::to_string(a.flight.Ticks()));
    continuation_fixture::CompareProjectiles(*a.gun,*b.gun,Check);
    Check(a.event->hits==b.event->hits && a.event->flashes==b.event->flashes &&
          a.event->rumble==b.event->rumble && a.opening->opened==b.opening->opened,"events differ");
}
std::unique_ptr<Run> Fresh(Run& a,const char* phase) {
    auto b=std::make_unique<Run>(a.lane);
    auto saved=a.flight.CaptureCheckpoint(); b->flight.RestoreCheckpoint(saved);
    Check(a.State(true)==b->State(true),"fresh cut differs");
    Check(!b->opening->opened && !b->event->hits && !b->event->flashes,"restore replayed events");
    const auto cues=a.Cues(); Check(cues==b->Cues() && a.Cues().empty() && b->Cues().empty(),"pending cue mismatch/replay");
    const auto measured=a.State(true); Check(measured==b->State(true),"post-drain");
    std::cout<<"{\"lane\":\""<<a.lane.name<<"\",\"phase\":\""<<phase<<"\",\"state\":"<<measured
             <<",\"cues\":"<<CueJson(cues)<<"}\n";
    return b;
}
void Reject(Run& a) {
    const auto good=a.flight.CaptureCheckpoint();
    const auto test=[&](const char* label,auto change) {
        Run fresh(a.lane); auto bad=good; change(bad);
        bool rejected=false;
        try { fresh.flight.RestoreCheckpoint(bad); } catch(const std::invalid_argument&) { rejected=true; }
        Check(rejected && fresh.flight.Ticks()==0 && !fresh.triggers->Reactor().destroyed && !fresh.opening->opened,"invalid checkpoint admitted or published");
        fresh.flight.RestoreCheckpoint(good);
        Check(a.State(true)==fresh.State(true),"valid retry");
        std::cout<<"{\"reject\":\""<<label<<"\"}\n";
    };
    test("fractional_timer",[](auto& f){++f.triggers->countdown->timer;});
    test("before_minus_one",[](auto& f){f.triggers->countdown->timer=-2;});
    test("future_timer",[](auto& f){f.triggers->countdown->timer=54*one;});
    test("wrong_room",[](auto& f){f.triggers->countdown->room=1;});
    test("reordered_links",[](auto& f){std::reverse(f.triggers->countdown->links.begin(),f.triggers->countdown->links.end());});
    test("impossible_siren",[](auto& f){f.triggers->countdown->delivered.sirens+=100;});
    test("impossible_voice",[](auto& f){f.triggers->countdown->delivered.voice=999;});
    test("intact_with_timer",[](auto& f){f.launcher.reactor->shields=0;});
    test("missing_clock",[](auto& f){f.triggers->countdown.reset();});
    test("wrong_wreck",[](auto& f){f.launcher.reactor->wreck=false;});
}
// Deliberately non-flight-derived, otherwise validated boundary pose.
// Both fresh candidates share exactly the same edited input. No claim
// that the normal stationary flight naturally reached this position.
void EscapeProbe(Run& a,const char* phase) {
    auto f=a.flight.CaptureCheckpoint(); f.ship.position={0,0,20*one-one/64};
    f.ship.velocity={0,0,24*one}; f.ship.orientation=identity; f.ship.rotational_velocity={}; f.ship.turnroll=0;
    Run b(a.lane),c(a.lane); b.flight.RestoreCheckpoint(f); c.flight.RestoreCheckpoint(f);
    Equal(b,c,true);
    const auto before=b.State(true); const auto t=static_cast<unsigned>(b.flight.Ticks()+1);
    b.Tick(t,false); c.Tick(t,false); Equal(b,c);
    Check(b.flight.Exit()==(a.lane.secret?MineExit::Secret:MineExit::Normal),"boundary pose did not cross exit");
    Check(b.triggers->Reactor().timer==f.triggers->countdown->timer,"exit advanced countdown");
    bool refused=false;
    try { (void)b.flight.CaptureCheckpoint(); } catch(const std::invalid_argument&) { refused=true; }
    Check(refused,"terminal exit captured");
    std::cout<<"{\"escape\":\""<<phase<<"\",\"lane\":\""<<a.lane.name<<"\",\"before\":"<<before
             <<",\"after\":"<<b.State(false)<<"}\n";
}
void Explore(Lane l) {
    Run a(l);
    std::unique_ptr<Run> peer;
    unsigned birth=0,detonation=0,terminal=0,flashes=0;
    const auto limit=(50-5*static_cast<int>(l.difficulty))*one;
    for(unsigned t=1;t<=4000;++t) {
        const auto previous=a.triggers->Reactor();
        a.Tick(t); if(peer){peer->Tick(t); Equal(a,*peer);}
        const auto& clock=a.triggers->Reactor();
        if(clock.destroyed && !previous.destroyed) birth=t;
        if(clock.audio.detonated && !previous.audio.detonated) detonation=t;
        flashes+=a.event->flashes;
        const bool finished=a.flight.Finished();
        const auto next_dt=FlightSimulation::TimeAt(t+1)-FlightSimulation::TimeAt(t);
        const bool last_live=clock.audio.detonated && !finished &&
            (clock.timer+next_dt-limit)*16/one>64;
        const bool edge=clock.audio.voice!=previous.audio.voice || clock.audio.sirens!=previous.audio.sirens || clock.audio.detonated!=previous.audio.detonated;
        const bool cut=!finished && (t==1 || t==12 || t==31 || t==42 || (l.boss && (t==212 || t==372)) ||
            t==birth || (birth && (t==birth+1 || t==birth+29 || t==birth+60 || t==birth+120 ||
            t==birth+300 || t==birth+301 || t==birth+360)) ||
            (edge && (clock.audio.voice!=previous.audio.voice || clock.audio.sirens<=2 || clock.audio.detonated!=previous.audio.detonated)) ||
            (detonation && (t==detonation+1 || t==detonation+60 || (clock.white==64 && previous.white!=64) || last_live)));
        const auto q=a.Cues();
        if(peer) { Check(q==peer->Cues(),"paired cue"); Check(peer->Cues().empty(),"cue repeated"); }
        Check(a.Cues().empty(),"cue repeated");
        std::cout<<"{\"lane\":\""<<l.name<<"\",\"step\":"<<t<<",\"core\":"<<a.Core()
                 <<",\"events\":["<<a.event->hits<<','<<a.event->flashes<<','<<a.event->rumble<<','<<a.opening->opened
                 <<"],\"cues\":"<<CueJson(q)<<"}\n";
        // Separate pending probes use precisely the same lane and input,
        // but fresh replay to preserve a not-yet-consumed cursor.
        if(cut) peer=Fresh(a,"cut");
        if(std::string(l.name)=="d4" && t==birth+120) Reject(a);
        if(detonation && (std::string(l.name)=="d4" || l.secret) &&
           (t==detonation || last_live)) EscapeProbe(a,t==detonation?"detonated":"last-live");
        a.ClearDoorSounds(); if(peer) peer->ClearDoorSounds();
        if(finished) {
            terminal=t; bool refused=false;
            try { (void)a.flight.CaptureCheckpoint(); } catch(const std::invalid_argument&) { refused=true; }
            Check(refused,"terminal checkpoint accepted");
            const auto state=a.State(false);
            a.flight.Advance({},100'000'000); Check(a.State(false)==state,"terminal tick repeated");
            std::cout<<"{\"terminal\":\""<<l.name<<"\",\"birth\":"<<birth<<",\"detonation\":"<<detonation
                     <<",\"finish\":"<<terminal<<",\"flashes\":"<<flashes<<",\"state\":"<<state<<"}\n";
            break;
        }
    }
    Check(birth && detonation && terminal && a.triggers->Reactor().timer>=limit && a.triggers->Reactor().white>64,"missing terminal boundary");
}
void Pending(Lane l) {
    Run a(l); unsigned seen=0;
    for(unsigned t=1;t<4000;++t) {
        auto old=a.triggers->Reactor(); a.Tick(t);
        const auto& c=a.triggers->Reactor();
        const bool birth=c.destroyed&&!old.destroyed, siren=c.audio.sirens>old.audio.sirens,
                   warning=c.audio.voice==113&&old.audio.voice!=113, blast=c.audio.detonated&&!old.audio.detonated;
        if(birth || (siren && !seen) || warning || blast) {
            const auto before=a.State(true); auto peer=Fresh(a,"pending");
            std::cout<<"{\"pending\":\""<<(birth?"destruction":blast?"detonation":warning?"warning":"siren")
                     <<"\",\"before\":"<<before<<",\"after\":"<<peer->State(true)<<"}\n";
            if(siren) ++seen;
        } else a.Cues();
        a.ClearDoorSounds();
        if(blast) break;
    }
}
void PristineRngAudit() {
    Run a(lanes[4]); a.Tick(1); a.Cues();
    auto f=a.flight.CaptureCheckpoint(); Check(f.launcher.reactor->wreck_random==1,"pristine RNG");
    Run b(lanes[4]); f.launcher.reactor->wreck_random=2;
    b.flight.RestoreCheckpoint(f);
    std::cout<<"{\"audit\":\"pristine-wreck-rng\",\"source\":"<<a.State(true)<<",\"restored\":"<<b.State(true)<<"}\n";
    bool different=false;
    for(unsigned t=2;t<=240;++t) {
        a.Tick(t); b.Tick(t);
        if(a.event->flashes!=b.event->flashes || a.event->rumble!=b.event->rumble) {
            std::cout<<"{\"audit\":\"first-wreck-event-divergence\",\"tick\":"<<t<<",\"events\":["
                     <<a.event->flashes<<','<<b.event->flashes<<','<<a.event->rumble<<','<<b.event->rumble
                     <<"],\"source\":"<<a.State(true)<<",\"restored\":"<<b.State(true)<<"}\n";
            different=true; break;
        }
        a.Cues(); b.Cues();
    }
    Check(different,"invalid seed did not discriminate");
    Run no_wreck(lanes[5]); for(unsigned t=1;t<=42;++t) { no_wreck.Tick(t); no_wreck.Cues(); }
    const auto intact_seed=no_wreck.flight.CaptureCheckpoint();
    Check(intact_seed.launcher.reactor->shields<0 && intact_seed.launcher.reactor->wreck_random==1 &&
          !intact_seed.launcher.reactor->wreck,"no wreck seed");
    auto impossible=intact_seed; impossible.launcher.reactor->wreck_random=2;
    Run admitted(lanes[5]); admitted.flight.RestoreCheckpoint(impossible);
    std::cout<<"{\"audit\":\"absent-wreck-rng\",\"source\":"<<no_wreck.State(true)
             <<",\"restored\":"<<admitted.State(true)<<"}\n";
}
}
int main() {
    try {
        for(const auto& l:lanes) Explore(l);
        Pending(lanes[4]); PristineRngAudit();
        std::cout<<"{\"status\":\"PASS\"}\n";
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n'; return 1;}
}
