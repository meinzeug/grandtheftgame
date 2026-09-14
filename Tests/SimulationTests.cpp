#include "brackwater/Simulation.h"
#include <filesystem>
#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
int checks=0;
void check(bool condition,const char* message) { ++checks; if(!condition) throw std::runtime_error(message); }
void step(bw::Simulation& sim,double seconds,const bw::Input& input={}) {
    for(int i=0;i<static_cast<int>(seconds/bw::fixed_dt+0.5);++i) sim.tick(input);
}
void empty(bw::Simulation& sim) {
    sim.citizens.clear(); sim.vehicles.resize(1);
    for(auto& officer:sim.police) officer.position={-220,-220};
}
void walk_to(bw::Simulation& sim,bw::Vec2 target) {
    for(int i=0;i<10000&&bw::length(sim.player.position-target)>0.15;++i) {
        const auto delta=target-sim.player.position;
        bw::Input input; input.forward=1; input.yaw=std::atan2(delta.y,delta.x); input.sprint=true;
        sim.tick(input);
    }
    check(bw::length(sim.player.position-target)<0.2,"mission path must be traversable without teleportation");
}
}
int main() {
    const auto checkpoint=std::filesystem::temp_directory_path()/("brackwater-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".sav");
    try {
        bw::Simulation a,b;
        check(a.citizens.size()==144,"population budget");
        for(std::size_t i=0;i<a.citizens.size();++i) {
            check(bw::length(a.citizens[i].position-b.citizens[i].position)<1e-9,"seed reproducibility");
            check(!a.blocked(a.citizens[i].position,0.3),"citizen spawn collision");
        }
        check(a.blocked({-135,-134}),"building must be solid");
        check(!a.line_of_sight({-152,-134},{-118,-134}),"walls must occlude witnesses and weapons");
        check(a.line_of_sight({-160,-180},{-160,180}),"road visibility");
        bw::Input move; move.forward=1; move.yaw=0;
        empty(a); empty(b);
        for(int i=0;i<120;++i) a.advance(1.0/120,move);
        for(int i=0;i<30;++i) b.advance(1.0/30,move);
        check(a.ticks==60&&b.ticks==60,"fixed timestep frame rates");
        check(bw::length(a.player.position-b.player.position)<1e-8,"frame independent movement");
        a.advance(std::numeric_limits<double>::quiet_NaN(),move);
        check(a.ticks==60,"invalid dt ignored");
        a.reset(); empty(a); a.player.position=bw::point(bw::data::contact);
        bw::Input use; use.interact=true;
        a.advance(1.0/240,use); a.advance(1.0/240,{}); a.advance(1.0/120,{});
        check(a.mission==bw::Mission::Collect,"interaction survives zero-tick render frames");
        a.reset(); empty(a); a.player.position={-154,-134}; step(a,10,move);
        check(a.player.position.x<-144.3,"no tunnelling through buildings");
        a.reset(); empty(a); a.player.position={-9,-178}; a.tick(use);
        check(a.player.vehicle==0,"enter loan vehicle");
        const auto before=a.player.position;
        move.yaw=bw::pi/2; step(a,2,move);
        check(bw::length(a.player.position-before)>8,"vehicle accelerates");
        a.tick(use); check(a.player.vehicle==0,"cannot exit at speed");
        bw::Input brake; brake.brake=true; step(a,2,brake); a.tick(use);
        check(a.player.vehicle==-1,"exit safely when stopped");
        a.reset(); empty(a); a.report_crime({0,0},30);
        check(a.wanted.level()==0,"unseen crime cannot magically alert police");
        bw::Citizen witness; witness.id=1; witness.position={0,5}; witness.home={0,5}; witness.archetype=0;
        a.citizens.push_back(witness); a.player.position={0,0};
        a.report_crime({0,0},20); check(a.wanted.level()==0,"witness reporting delay");
        check(!a.save(checkpoint.string()),"pending witness report prevents checkpoint exploit");
        a.player.position={0,-20};
        step(a,3); check(a.reports==1&&a.wanted.level()>0,"witness call dispatches police");
        check(bw::length(a.wanted.last_known)<0.01,"witness reports observed location, not invisible player location");
        const double memory=a.citizens[0].memory;
        a.player.position={220,220}; step(a,0.5);
        check(a.citizens[0].memory<memory&&a.citizens[0].reported,"distant cell keeps citizen memory");
        step(a,45); check(a.wanted.level()==0,"search expires without sighting");
        a.reset(); empty(a); a.player.position={0,0}; a.police[0].position={0,8}; a.report_crime({0,0},30);
        step(a,0.1); check(a.wanted.state==bw::SearchState::Pursuit,"police direct observation");
        a.reset(); empty(a); a.player.position={-115,-134};a.police[0].position={-153,-134};
        a.report_crime(a.player.position,100,true);
        step(a,12);
        check(bw::length(a.police[0].position-a.player.position)<15,"police navigate around occluding building");
        a.reset(); empty(a); a.player.position={0,0}; witness.position={0,5}; witness.activity=bw::Activity::Walk;
        a.citizens.push_back(witness); bw::Input fire; fire.fire=true; fire.yaw=bw::pi/2; a.tick(fire);
        check(a.player.ammo==11&&a.citizens[0].activity==bw::Activity::Down,"combat hit and ammo");
        a.tick(fire); check(a.player.ammo==11,"weapon fire cooldown");
        a.reset(); empty(a); a.player.position={-155,-134}; witness.position={-115,-134}; witness.activity=bw::Activity::Walk;
        a.citizens.push_back(witness); fire.yaw=0; a.tick(fire);
        check(a.citizens[0].activity!=bw::Activity::Down,"wall prevents hitscan damage");
        // Full objective route uses movement and interactions, with population disabled
        // only to keep the narrative acceptance independent from random traffic injury.
        a.reset(); empty(a); walk_to(a,bw::point(bw::data::contact)); a.tick(use);
        check(a.mission==bw::Mission::Collect,"mission starts at contact");
        walk_to(a,{175,-175}); walk_to(a,bw::point(bw::data::pickup)); a.tick(use);
        check(a.mission==bw::Mission::Escape,"mission picks up evidence");
        walk_to(a,{205,12}); walk_to(a,{205,205}); walk_to(a,{-178,205});
        step(a,30); check(a.mission==bw::Mission::Deliver,"mission waits for search to end");
        walk_to(a,bw::point(bw::data::handoff)); a.tick(use);
        check(a.mission==bw::Mission::Complete&&a.player.money==770,"mission payout");
        a.tick(use); check(a.player.money==770,"mission reward is idempotent");
        check(a.save(checkpoint.string()),"checkpoint write");
        b.reset(); check(b.load(checkpoint.string()),"checkpoint read");
        check(b.mission==bw::Mission::Complete&&b.player.money==770,"checkpoint retains progression");
        std::ofstream(checkpoint)<<"BRACKWATER_CHECKPOINT 1\n7319 9 0 0 0 100 2 12 0\n";
        check(!b.load(checkpoint.string())&&b.player.money==770,"invalid save cannot mutate state");
        std::filesystem::remove(checkpoint);
        b.report_crime(b.player.position,50,true);
        check(!b.save(checkpoint.string()),"cannot save during pursuit");
        a.reset(); empty(a); a.player.health=1; a.police[0].position=a.player.position; a.report_crime(a.player.position,10,true); step(a,0.1);
        check(a.mission==bw::Mission::Failed,"arrest/incapacitation failure state");
        bw::Input restart; restart.restart=true; a.tick(restart); check(a.mission==bw::Mission::Meet&&a.player.health==100,"restart restores playable state");
        // Full population soak covers moving traffic, schedules, numeric stability and IDs.
        a.reset(); step(a,120);
        for(const auto& c:a.citizens) check(std::isfinite(c.position.x)&&!a.blocked(c.position,0.25),"population soak collision");
        for(const auto& v:a.vehicles) check(std::isfinite(v.position.x)&&!a.blocked(v.position,1),"traffic soak collision");
        check(a.active_cells.size()==9,"bounded cell residency");
        // Integrated playthrough: no teleports, population/traffic/police stay enabled.
        a.reset();walk_to(a,bw::point(bw::data::contact));a.tick(use);
        walk_to(a,{-18,-190});walk_to(a,{175,-190});walk_to(a,bw::point(bw::data::pickup));a.tick(use);
        walk_to(a,{210,12});walk_to(a,{210,210});walk_to(a,{-178,210});
        step(a,35);walk_to(a,bw::point(bw::data::handoff));a.tick(use);
        check(a.mission==bw::Mission::Complete&&a.player.health>0,"integrated populated city mission can be completed");
        check(a.reports>0,"integrated mission exercised real dispatch");
        std::cout<<"PASS: "<<checks<<" checks, isolated and populated mission routes, 120 s population soak\n";
        return 0;
    } catch(const std::exception& e) { std::filesystem::remove(checkpoint); std::cerr<<"FAIL after "<<checks<<" checks: "<<e.what()<<'\n'; return 1; }
}
