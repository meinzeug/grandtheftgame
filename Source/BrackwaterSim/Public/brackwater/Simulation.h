#pragma once
#include "brackwater/WorldData.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#ifndef BRACKWATERSIM_API
#define BRACKWATERSIM_API
#endif

// Shared authoritative rules: Godot GDExtension and the development test client.
// Coordinates: metres, XY ground plane, radians; Godot maps (x,y) to (x,0,-y).
namespace bw {
constexpr double pi = 3.14159265358979323846;
constexpr double fixed_dt = 1.0 / 60.0;
struct Vec2 {
    double x = 0, y = 0;
    Vec2 operator+(Vec2 b) const { return {x+b.x,y+b.y}; }
    Vec2 operator-(Vec2 b) const { return {x-b.x,y-b.y}; }
    Vec2 operator*(double s) const { return {x*s,y*s}; }
    Vec2& operator+=(Vec2 b) { x+=b.x; y+=b.y; return *this; }
};
inline double dot(Vec2 a, Vec2 b) { return a.x*b.x+a.y*b.y; }
inline double length(Vec2 a) { return std::sqrt(dot(a,a)); }
inline Vec2 normalized(Vec2 a) { double l=length(a); return l>1e-9 ? a*(1/l) : Vec2{}; }
inline Vec2 direction(double yaw) { return {std::cos(yaw),std::sin(yaw)}; }
inline Vec2 point(std::array<double,2> p) { return {p[0],p[1]}; }
enum class Mission { Meet, Collect, Escape, Deliver, Complete, Failed };
enum class Activity { Walk, Pause, Flee, Calling, Recover, Down };
enum class SearchState { Clear, Pursuit, Searching };
struct Input {
    double forward=0, right=0, yaw=pi/2;
    bool sprint=false, brake=false, interact=false, fire=false, melee=false, restart=false;
};
struct Player {
    Vec2 position=point(data::start);
    double yaw=pi/2, health=100, stamina=100;
    int vehicle=-1, money=120, ammo=12;
};
struct Citizen {
    std::uint32_t id=0;
    Vec2 position, home, observed_crime;
    Activity activity=Activity::Walk;
    double fear=0, report_timer=0, memory=0, route=0, update_debt=0, yaw=0;
    bool reported=false;
    int archetype=0;
};
struct Vehicle {
    Vec2 position;
    double yaw=0, speed=0, route=0;
    int lane=0;
    bool parked=false, owned=false;
};
struct Officer { Vec2 position, target; double yaw=0; Vec2 waypoint; bool has_waypoint=false; };
struct Wanted {
    SearchState state=SearchState::Clear;
    double heat=0, unseen=0;
    Vec2 last_known;
    int level() const { return heat > 65 ? 3 : heat > 30 ? 2 : heat > 0 ? 1 : 0; }
};
struct Cell { int x=0,y=0; bool operator==(const Cell&) const = default; };
class BRACKWATERSIM_API Simulation {
public:
    explicit Simulation(std::uint32_t seed=data::seed);
    void advance(double seconds, const Input& input);
    void tick(const Input& input);
    void reset();
    void report_crime(Vec2 where, double severity, bool broadcast=false);
    bool blocked(Vec2 p, double radius=0.4) const;
    bool line_of_sight(Vec2 a, Vec2 b) const;
    bool load(const std::string& filename);
    bool save(const std::string& filename) const;
    Vec2 objective() const;
    const char* objective_text() const;
    const char* mission_text() const;
    const char* prompt() const;
    Player player;
    Wanted wanted;
    Mission mission=Mission::Meet;
    std::vector<Citizen> citizens;
    std::vector<Vehicle> vehicles;
    std::array<Officer,3> police{};
    std::vector<Cell> active_cells;
    double time=0, hour=18.4, rain=0.25, mission_timer=0, shot_flash=0;
    std::uint64_t ticks=0;
    int shots_fired=0, reports=0;
    Vec2 shot_end;
    std::string notification="Nila wartet am Kiosk. Geh zum tuerkisen Signal.";
    double notification_timer=8;
private:
    std::uint32_t seed_;
    double accumulator_=0, shot_cooldown_=0, hit_cooldown_=0, depot_call_=0;
    Input pending_{};
    void move(Vec2& p, Vec2 delta, double radius);
    void update_player(const Input& input);
    void update_population();
    void update_traffic();
    void update_police();
    void update_streaming();
    void interact();
    void attack(bool firearm);
    void notify(const std::string& text);
};
}
