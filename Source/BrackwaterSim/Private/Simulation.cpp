#include "brackwater/Simulation.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <queue>

namespace bw {
namespace {
constexpr double loop_length=1280;
// Counterclockwise two-lane ring. Route distance is persistent, independent of rendering.
Vec2 ring(double distance, int lane, double* yaw=nullptr) {
    distance=std::fmod(distance+loop_length,loop_length);
    const double inset=lane==0 ? -4.0 : 4.0;
    const int side=static_cast<int>(distance/320);
    const double t=std::fmod(distance,320);
    if(yaw) *yaw=side*pi/2;
    switch(side) {
    case 0: return {-160+t,-160+inset};
    case 1: return {160-inset,-160+t};
    case 2: return {160-t,160-inset};
    default: return {-160+inset,160-t};
    }
}
Vec2 sidewalk(const Citizen& c) {
    const double d=std::fmod(c.route,240), t=std::fmod(d,60);
    switch(static_cast<int>(d/60)) {
    case 0: return c.home+Vec2{t,0};
    case 1: return c.home+Vec2{60,t};
    case 2: return c.home+Vec2{60-t,60};
    default: return c.home+Vec2{0,60-t};
    }
}
bool finite(Vec2 p) { return std::isfinite(p.x)&&std::isfinite(p.y); }
// Slab intersection: occluders count only between endpoints.
bool segment_box(Vec2 a,Vec2 b,const data::Building& box) {
    double low=0,high=1;
    const double origins[]{a.x,a.y}, deltas[]{b.x-a.x,b.y-a.y};
    const double mins[]{box.x-box.sx/2,box.y-box.sy/2}, maxs[]{box.x+box.sx/2,box.y+box.sy/2};
    for(int axis=0;axis<2;++axis) {
        if(std::abs(deltas[axis])<1e-9) {
            if(origins[axis]<mins[axis]||origins[axis]>maxs[axis]) return false;
        } else {
            double t0=(mins[axis]-origins[axis])/deltas[axis],t1=(maxs[axis]-origins[axis])/deltas[axis];
            if(t0>t1) std::swap(t0,t1);
            low=std::max(low,t0); high=std::min(high,t1);
            if(low>high) return false;
        }
    }
    return high>0.001&&low<0.999;
}

Vec2 route_step(const Simulation& sim,Vec2 from,Vec2 to) {
    // A* over a 4 m occupancy grid. A waypoint remains active until reached.
    // Layout is immutable in M0, so navigation occupancy is shared and built once.
    constexpr int width=113,count=width*width;
    auto position=[](int index) { return Vec2{(index%width)*4.0-224,(index/width)*4.0-224}; };
    static const auto open=[&]() {
        std::array<bool,count> cells{};
        for(int i=0;i<count;++i) cells[i]=!sim.blocked(position(i),0.6);
        return cells;
    }();
    auto nearest=[&](Vec2 p) {
        int cx=std::clamp(static_cast<int>(std::round((p.x+224)/4)),0,width-1);
        int cy=std::clamp(static_cast<int>(std::round((p.y+224)/4)),0,width-1);
        int best=-1;double distance=1e9;
        for(int x=std::max(0,cx-2);x<=std::min(width-1,cx+2);++x) for(int y=std::max(0,cy-2);y<=std::min(width-1,cy+2);++y) {
            int index=y*width+x;double d=length(position(index)-p);
            if(open[index]&&d<distance&&sim.line_of_sight(p,position(index))) { best=index;distance=d; }
        }
        return best;
    };
    int start=nearest(from),end=nearest(to);
    if(start<0||end<0) return from;
    if(length(position(start)-from)>0.8) return position(start);
    if(start==end) return to;
    std::array<int,count> previous,cost;
    previous.fill(-1);cost.fill(std::numeric_limits<int>::max());
    auto heuristic=[&](int index) { return std::abs(index%width-end%width)+std::abs(index/width-end/width); };
    using Entry=std::pair<int,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> queue;
    cost[start]=0;queue.emplace(heuristic(start),start);
    while(!queue.empty()) {
        auto [priority,index]=queue.top();queue.pop();
        if(index==end) break;
        if(priority!=cost[index]+heuristic(index)) continue;
        int x=index%width,y=index/width;
        for(auto [dx,dy]:{std::pair{1,0},std::pair{-1,0},std::pair{0,1},std::pair{0,-1}}) {
            if(x+dx<0||x+dx>=width||y+dy<0||y+dy>=width) continue;
            int next=(y+dy)*width+x+dx;
            if(!open[next]||cost[next]<=cost[index]+1) continue;
            // Thin obstacles between nodes must remain impassable.
            if(!sim.line_of_sight(position(index),position(next))) continue;
            cost[next]=cost[index]+1;previous[next]=index;
            queue.emplace(cost[next]+heuristic(next),next);
        }
    }
    if(previous[end]<0) return from;
    int next=end;
    while(previous[next]!=start) next=previous[next];
    return position(next);
}
}

Simulation::Simulation(std::uint32_t seed):seed_(seed) { reset(); }
void Simulation::reset() {
    player=Player{}; wanted=Wanted{}; mission=Mission::Meet;
    time=0; hour=18.4; rain=0.25; ticks=0; mission_timer=0; shots_fired=0; reports=0;
    accumulator_=shot_cooldown_=hit_cooldown_=depot_call_=shot_flash=0;
    pending_=Input{};
    citizens.clear(); vehicles.clear(); active_cells.clear();
    std::mt19937 rng(seed_);
    for(int i=0;i<data::population;++i) {
        Citizen c;
        c.id=static_cast<std::uint32_t>(i+1);
        c.home={-150.0+(i%4)*80,-150.0+((i/4)%4)*80};
        c.route=static_cast<double>(rng()%24000)/100;
        c.archetype=i%4;
        c.position=sidewalk(c);
        citizens.push_back(c);
    }
    // Accessible legal loaner, pointed towards the east depot.
    vehicles.push_back({{-7,-178},pi/2,0,0,0,true,true});
    for(int i=0;i<data::traffic;++i) {
        Vehicle v; v.route=loop_length*(i/(double)data::traffic); v.lane=i%2;
        v.position=ring(v.route,v.lane,&v.yaw); v.speed=7;
        vehicles.push_back(v);
    }
    police={Officer{{160,80},{160,160},0,{},false},Officer{{0,160},{-160,160},0,{},false},Officer{{-160,-80},{-160,-160},0,{},false}};
    notification="Nila wartet am Kiosk. Geh zum tuerkisen Signal."; notification_timer=8;
    update_streaming();
}

bool Simulation::blocked(Vec2 p,double radius) const {
    if(!finite(p)||std::abs(p.x)>data::extent-radius||std::abs(p.y)>data::extent-radius) return true;
    for(const auto& b:data::buildings) {
        const double dx=std::max(std::abs(p.x-b.x)-b.sx/2,0.0);
        const double dy=std::max(std::abs(p.y-b.y)-b.sy/2,0.0);
        if(dx*dx+dy*dy<radius*radius) return true;
    }
    return false;
}
bool Simulation::line_of_sight(Vec2 a,Vec2 b) const {
    if(!finite(a)||!finite(b)) return false;
    for(const auto& box:data::buildings) if(segment_box(a,b,box)) return false;
    return true;
}
void Simulation::move(Vec2& p,Vec2 delta,double radius) {
    // Substeps prevent tunnelling through walls at maximum vehicle speed.
    const int count=std::max(1,static_cast<int>(std::ceil(length(delta)/0.35)));
    delta=delta*(1.0/count);
    for(int i=0;i<count;++i) {
        if(!blocked(p+Vec2{delta.x,0},radius)) p.x+=delta.x;
        if(!blocked(p+Vec2{0,delta.y},radius)) p.y+=delta.y;
    }
}
void Simulation::advance(double seconds,const Input& input) {
    if(!std::isfinite(seconds)||seconds<0) return;
    // Preserve one-shot input when a rendered frame contains no simulation step.
    pending_.interact|=input.interact; pending_.fire|=input.fire;
    pending_.melee|=input.melee; pending_.restart|=input.restart;
    accumulator_+=std::min(seconds,0.25);
    while(accumulator_+1e-10>=fixed_dt) {
        Input tick_input=input;
        tick_input.interact=pending_.interact; tick_input.fire=pending_.fire;
        tick_input.melee=pending_.melee; tick_input.restart=pending_.restart;
        pending_=Input{};
        accumulator_=std::max(0.0,accumulator_-fixed_dt);
        tick(tick_input);
    }
}
void Simulation::tick(const Input& input) {
    if(input.restart) { reset(); return; }
    if(mission==Mission::Failed) return;
    ++ticks; time+=fixed_dt; hour=std::fmod(18.4+time/120,24);
    rain=0.35+0.3*std::sin(time/90);
    notification_timer=std::max(0.0,notification_timer-fixed_dt);
    shot_flash=std::max(0.0,shot_flash-fixed_dt);
    shot_cooldown_=std::max(0.0,shot_cooldown_-fixed_dt);
    hit_cooldown_=std::max(0.0,hit_cooldown_-fixed_dt);
    update_player(input);
    update_traffic();
    update_population();
    if(depot_call_>0) {
        depot_call_-=fixed_dt;
        if(depot_call_<=0) report_crime(point(data::pickup),50,true);
    }
    update_police();
    if(mission==Mission::Escape && wanted.level()==0 && depot_call_<=0) {
        mission=Mission::Deliver;
        notify("Nila: Funk ist sauber. Ivo wartet an der Druckerei im Nordwesten.");
    }
    if(mission==Mission::Collect||mission==Mission::Escape||mission==Mission::Deliver) mission_timer+=fixed_dt;
    if(player.health<=0) { player.health=0; mission=Mission::Failed; notify("Abgefangen. R: neuer Versuch ab Morrow Quay."); }
    if(ticks%15==0) update_streaming();
}
void Simulation::update_player(const Input& in) {
    const double forward=std::isfinite(in.forward)?std::clamp(in.forward,-1.0,1.0):0;
    const double right=std::isfinite(in.right)?std::clamp(in.right,-1.0,1.0):0;
    if(player.vehicle>=0) {
        auto& v=vehicles[static_cast<std::size_t>(player.vehicle)];
        v.speed+=forward*9*fixed_dt;
        v.speed*=std::max(0.0,1-(in.brake?5.0:0.45)*fixed_dt);
        v.speed=std::clamp(v.speed,-8.0,29.0);
        v.yaw-=right*1.4*std::clamp(v.speed/8.0,-1.0,1.0)*fixed_dt;
        Vec2 old=v.position;
        move(v.position,direction(v.yaw)*(v.speed*fixed_dt),1.35);
        for(const auto& other:vehicles) if(&other!=&v&&length(other.position-v.position)<3.2&&length(other.position-v.position)<length(other.position-old)) {
            v.position=old;v.speed*=-0.1;break;
        }
        if(length(v.position-old)<std::abs(v.speed)*fixed_dt*0.4&&std::abs(v.speed)>4) {
            player.health-=std::abs(v.speed)*0.3; v.speed*=-0.15;
        }
        player.position=v.position; player.yaw=v.yaw;
    } else {
        if(std::isfinite(in.yaw)) player.yaw=in.yaw;
        Vec2 vector=direction(player.yaw)*forward+direction(player.yaw-pi/2)*right;
        if(length(vector)>1) vector=normalized(vector);
        bool sprint=in.sprint&&player.stamina>1&&length(vector)>0;
        player.stamina=std::clamp(player.stamina+(sprint?-18.0:12.0)*fixed_dt,0.0,100.0);
        Vec2 old=player.position;
        move(player.position,vector*((sprint?7.5:4.2)*fixed_dt),0.4);
        for(const auto& vehicle:vehicles) {
            Vec2 delta=player.position-vehicle.position;
            const Vec2 axis=direction(vehicle.yaw);
            if(std::abs(dot(delta,axis))<2.6&&std::abs(delta.x*axis.y-delta.y*axis.x)<1.3) { player.position=old;break; }
        }
    }
    if(in.interact) interact();
    if(in.fire) attack(true);
    if(in.melee) attack(false);
}
void Simulation::notify(const std::string& text) { notification=text; notification_timer=7; }
void Simulation::interact() {
    if(player.vehicle>=0) {
        auto& v=vehicles[static_cast<std::size_t>(player.vehicle)];
        if(std::abs(v.speed)>2) { notify("Erst anhalten, dann aussteigen."); return; }
        for(double side:{1.0,-1.0}) {
            Vec2 exit=v.position+direction(v.yaw+pi/2)*(2.5*side);
            bool occupied=false;
            for(const auto& other:vehicles) if(&other!=&v&&length(other.position-exit)<2.5) occupied=true;
            if(!blocked(exit)&&!occupied) { player.position=exit; player.vehicle=-1; v.parked=true; v.speed=0; return; }
        }
        notify("Tueren blockiert. Fahrzeug umsetzen."); return;
    }
    if(mission==Mission::Meet&&length(player.position-point(data::contact))<4) {
        mission=Mission::Collect;
        notify("Nila: Hol das Pumpenprotokoll am Ostdepot. Der Sable-Kombi ist deiner."); return;
    }
    if(mission==Mission::Collect&&length(player.position-point(data::pickup))<4) {
        mission=Mission::Escape; depot_call_=3;
        notify("Protokoll gesichert. Aster meldet den Zugriff. Verschwinde aus der Sichtlinie!"); return;
    }
    if(mission==Mission::Deliver&&length(player.position-point(data::handoff))<4) {
        if(wanted.level()>0) { notify("Ivo: Du wirst verfolgt. Schuettle sie ab."); return; }
        mission=Mission::Complete; player.money+=data::reward;
        notify("Ivo: Das beweist die Sabotage. Toter Kanal abgeschlossen. +650 Ordan-Mark."); return;
    }
    for(std::size_t i=0;i<vehicles.size();++i) {
        auto& v=vehicles[i];
        if(length(v.position-player.position)<4&&std::abs(v.speed)<2.5) {
            player.vehicle=static_cast<int>(i); player.position=v.position; v.parked=true;
            if(!v.owned) { report_crime(v.position,24); v.owned=true; notify("Fahrzeug entwendet. Zeugen koennen dich melden."); }
            else notify("Sable Kestrel / W S Gas und Rueckwaerts / A D Lenken / Leertaste Bremse");
            return;
        }
    }
}
void Simulation::attack(bool firearm) {
    if(player.vehicle>=0||shot_cooldown_>0) return;
    if(firearm&&player.ammo<=0) { notify("Magazin leer. Q: Nahkampf. Munition wird nicht automatisch erneuert."); return; }
    shot_cooldown_=firearm?0.3:0.65;
    if(firearm) { --player.ammo; ++shots_fired; shot_flash=0.12; }
    const Vec2 facing=direction(player.yaw);
    const double range=firearm?65:2.4;
    shot_end=player.position+facing*range;
    // Clip the visual trace against the same collision used by damage and witnesses.
    for(double d=0.5;d<=range;d+=0.5) if(blocked(player.position+facing*d,0.05)) { shot_end=player.position+facing*d; break; }
    Citizen* closest=nullptr; double best=range;
    for(auto& c:citizens) {
        Vec2 delta=c.position-player.position;
        const double along=dot(delta,facing), lateral=std::abs(delta.x*facing.y-delta.y*facing.x);
        if(c.activity!=Activity::Down&&along>0&&along<best&&lateral<(firearm?0.6:1.2)&&line_of_sight(player.position,c.position)) {
            best=along; closest=&c;
        }
    }
    if(closest) { closest->activity=Activity::Down; closest->memory=90; shot_end=closest->position; }
    report_crime(player.position,firearm?35:20);
}
void Simulation::report_crime(Vec2 where,double severity,bool broadcast) {
    if(!finite(where)||!std::isfinite(severity)||severity<=0) return;
    severity=std::clamp(severity,1.0,100.0);
    if(broadcast) {
        wanted.heat=std::min(100.0,wanted.heat+severity); wanted.last_known=where;
        wanted.state=SearchState::Searching; wanted.unseen=0; ++reports;
    }
    for(auto& c:citizens) {
        if(c.activity==Activity::Down||length(c.position-where)>45||!line_of_sight(c.position,where)) continue;
        c.fear=1; c.memory=90; c.observed_crime=where;
        if(c.archetype==0&&!c.reported) { c.activity=Activity::Calling; c.report_timer=2.5; }
        else c.activity=Activity::Flee;
    }
    if(!broadcast) for(const auto& officer:police) {
        if(length(officer.position-where)<60&&line_of_sight(officer.position,where)) {
            report_crime(where,severity,true); break;
        }
    }
}
void Simulation::update_population() {
    for(auto& c:citizens) {
        c.update_debt+=fixed_dt;
        const double interval=length(c.position-player.position)<65 ? 1.0/30 : 0.2;
        if(c.update_debt+1e-9<interval) continue;
        const double dt=c.update_debt; c.update_debt=0;
        c.memory=std::max(0.0,c.memory-dt);
        c.fear=std::max(0.0,c.fear-dt*0.055);
        if(c.activity==Activity::Down) {
            if(c.memory<=0) { c.activity=Activity::Recover; c.fear=0.3; }
            continue;
        }
        if(c.activity==Activity::Calling) {
            c.report_timer-=dt;
            if(c.report_timer<=0) {
                c.reported=true; c.activity=Activity::Flee;
                wanted.heat=std::min(100.0,wanted.heat+18); wanted.last_known=c.observed_crime;
                wanted.state=SearchState::Searching; wanted.unseen=0; ++reports;
                notify("Ein Zeuge hat eine Beschreibung durchgegeben.");
            }
        } else if(c.fear>0.2) {
            c.activity=Activity::Flee;
            Vec2 away=normalized(c.position-player.position);
            move(c.position,away*(3.6*dt),0.32); c.yaw=std::atan2(away.y,away.x);
        } else {
            if(c.memory<=0) c.reported=false;
            // Deterministic individual pause schedule. No re-roll on cell activation.
            bool pause=std::fmod(time+c.id*7.1,35+c.archetype*5)<3;
            c.activity=pause?Activity::Pause:Activity::Walk;
            Vec2 goal=sidewalk(c), delta=goal-c.position;
            if(length(delta)<0.5&&!pause) c.route+=dt*(1.0+c.archetype*0.17);
            if(!pause) {
                delta=sidewalk(c)-c.position;
                move(c.position,normalized(delta)*std::min(length(delta),dt*1.65),0.32);
                c.yaw=std::atan2(delta.y,delta.x);
            }
        }
        if(player.vehicle>=0&&hit_cooldown_<=0) {
            auto& v=vehicles[static_cast<std::size_t>(player.vehicle)];
            if(std::abs(v.speed)>5&&length(c.position-player.position)<1.7) {
                c.activity=Activity::Down; c.memory=90; hit_cooldown_=0.5;
                report_crime(player.position,35); v.speed*=0.6;
            }
        }
    }
}
void Simulation::update_traffic() {
    // Snapshot decisions avoid vector-order dependent following behaviour.
    std::vector<double> desired(vehicles.size(),9.0);
    for(std::size_t i=1;i<vehicles.size();++i) {
        const auto& v=vehicles[i]; if(v.parked) continue;
        const Vec2 forward=direction(v.yaw);
        for(std::size_t j=0;j<vehicles.size();++j) if(j!=i) {
            Vec2 delta=vehicles[j].position-v.position;
            if(dot(delta,forward)>0&&dot(delta,forward)<10&&std::abs(delta.x*forward.y-delta.y*forward.x)<2.7) desired[i]=0;
        }
        Vec2 delta=player.position-v.position;
        if(dot(delta,forward)>0&&dot(delta,forward)<10&&std::abs(delta.x*forward.y-delta.y*forward.x)<2.5) desired[i]=0;
        const double segment=std::fmod(v.route,320);
        const bool red=(static_cast<int>(time/9)%2)!=(static_cast<int>(v.route/320)%2);
        if(red&&segment>300&&segment<312) desired[i]=0;
    }
    for(std::size_t i=1;i<vehicles.size();++i) {
        auto& v=vehicles[i]; if(v.parked) continue;
        v.speed+=std::clamp(desired[i]-v.speed,-18*fixed_dt,3*fixed_dt);
        v.route=std::fmod(v.route+std::max(0.0,v.speed)*fixed_dt,loop_length);
        v.position=ring(v.route,v.lane,&v.yaw);
        if(length(v.position-player.position)<2&&hit_cooldown_<=0&&v.speed>2) {
            player.health-=player.vehicle>=0?4:12; hit_cooldown_=1; v.speed=0;
            if(player.vehicle>=0) vehicles[static_cast<std::size_t>(player.vehicle)].speed*=0.3;
            else move(player.position,normalized(player.position-v.position)*1.5,0.4);
        }
    }
}
void Simulation::update_police() {
    bool seen=false;
    for(auto& officer:police) {
        const double dist=length(officer.position-player.position);
        bool visible=dist<65&&line_of_sight(officer.position,player.position);
        if(wanted.heat>0&&visible) {
            seen=true; wanted.last_known=player.position; officer.target=player.position;
            if(dist<3&&hit_cooldown_<=0) { player.health-=12; hit_cooldown_=0.8; }
        } else if(wanted.heat>0) officer.target=wanted.last_known;
        else {
            const double route=std::fmod(time*2+(&officer-&police[0])*426,1280.0);
            officer.target=ring(route,0);
        }
        Vec2 goal=officer.target;
        if(!line_of_sight(officer.position,goal)) {
            if(!officer.has_waypoint||length(officer.position-officer.waypoint)<0.4) {
                officer.waypoint=route_step(*this,officer.position,goal);officer.has_waypoint=true;
            }
            goal=officer.waypoint;
        } else officer.has_waypoint=false;
        Vec2 delta=goal-officer.position;
        move(officer.position,normalized(delta)*std::min(length(delta),fixed_dt*(wanted.heat>0?5.2:2)),0.4);
        officer.yaw=std::atan2(delta.y,delta.x);
    }
    if(wanted.heat<=0) { wanted.state=SearchState::Clear; return; }
    if(seen) { wanted.state=SearchState::Pursuit; wanted.unseen=0; }
    else {
        wanted.state=SearchState::Searching; wanted.unseen+=fixed_dt;
        if(wanted.unseen>8) wanted.heat=std::max(0.0,wanted.heat-3.5*fixed_dt);
        if(wanted.heat<=0) { wanted.state=SearchState::Clear; notify("Suche eingestellt. Bleib unauffaellig."); }
    }
}
void Simulation::update_streaming() {
    active_cells.clear();
    const int cx=static_cast<int>(std::floor(player.position.x/80)),cy=static_cast<int>(std::floor(player.position.y/80));
    for(int x=cx-1;x<=cx+1;++x) for(int y=cy-1;y<=cy+1;++y) active_cells.push_back({x,y});
}
Vec2 Simulation::objective() const {
    switch(mission) {
    case Mission::Meet: return point(data::contact);
    case Mission::Collect: return point(data::pickup);
    default: return point(data::handoff);
    }
}
const char* Simulation::objective_text() const {
    switch(mission) {
    case Mission::Meet: return "Sprich mit Nila am Hafenkiosk";
    case Mission::Collect: return "Sichere das Protokoll am Ostdepot";
    case Mission::Escape: return "Entkomme der Suche. Nutze Seitenstrassen.";
    case Mission::Deliver: return "Bring das Protokoll zu Ivos Druckerei";
    case Mission::Complete: return "Auftrag erledigt. Morrow Quay steht dir offen.";
    case Mission::Failed: return "Abgefangen. R startet einen neuen Versuch.";
    }
    return "";
}
const char* Simulation::mission_text() const { return mission==Mission::Complete?"TOTER KANAL / ABGESCHLOSSEN":"TOTER KANAL"; }
const char* Simulation::prompt() const {
    if(mission==Mission::Failed) return "R  NEUER VERSUCH";
    if(player.vehicle>=0) return "E  AUSSTEIGEN (IM STAND)";
    if(length(player.position-objective())<4 && mission!=Mission::Escape&&mission!=Mission::Complete) return "E  INTERAGIEREN";
    for(const auto& v:vehicles) if(length(v.position-player.position)<4&&std::abs(v.speed)<2.5) return "E  EINSTEIGEN";
    return "";
}
bool Simulation::save(const std::string& filename) const {
    // Story checkpoint, deliberately only at rest without active evidence/search.
    if(wanted.level()>0||player.vehicle>=0||mission==Mission::Escape||mission==Mission::Failed) return false;
    for(const auto& citizen:citizens) if(citizen.activity==Activity::Calling) return false;
    const std::string temporary=filename+".tmp";
    std::ofstream out(temporary,std::ios::trunc);
    if(!out) return false;
    out<<"BRACKWATER_CHECKPOINT 1\n"<<std::setprecision(17)<<seed_<<' '<<static_cast<int>(mission)<<' '
       <<player.position.x<<' '<<player.position.y<<' '<<player.yaw<<' '<<player.health<<' '<<player.money<<' '<<player.ammo<<' '<<time<<'\n';
    out.close();
    if(!out) { std::remove(temporary.c_str()); return false; }
    if(std::rename(temporary.c_str(),filename.c_str())!=0) { std::remove(temporary.c_str()); return false; }
    return true;
}
bool Simulation::load(const std::string& filename) {
    std::ifstream in(filename);
    std::string magic; int version=0,stage=0; std::uint32_t seed=0; Player p; double saved_time=0;
    if(!(in>>magic>>version>>seed>>stage>>p.position.x>>p.position.y>>p.yaw>>p.health>>p.money>>p.ammo>>saved_time)) return false;
    in>>std::ws;
    if(!in.eof()||magic!="BRACKWATER_CHECKPOINT"||version!=1||seed!=seed_||stage<0||stage>4||stage==2||blocked(p.position)||
       !std::isfinite(p.yaw)||std::abs(p.yaw)>1e6||!std::isfinite(p.health)||p.health<=0||p.health>100||
       p.money<0||p.money>1000000||p.ammo<0||p.ammo>12||!std::isfinite(saved_time)||saved_time<0||saved_time>1e8) return false;
    reset(); player=p; mission=static_cast<Mission>(stage); time=saved_time;
    hour=std::fmod(18.4+time/120,24); update_streaming(); notify("Checkpoint geladen. Stadtbevoelkerung neu initialisiert."); return true;
}
}
