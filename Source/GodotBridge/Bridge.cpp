#include "brackwater/Simulation.h"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace godot {
class BrackwaterSimulation : public RefCounted {
    GDCLASS(BrackwaterSimulation, RefCounted)
    bw::Simulation sim;
    static Vector3 position(bw::Vec2 p) { return Vector3(p.x,0,-p.y); }
protected:
    static void _bind_methods() {
        ClassDB::bind_method(D_METHOD("advance", "seconds", "input"), &BrackwaterSimulation::advance);
        ClassDB::bind_method(D_METHOD("get_state"), &BrackwaterSimulation::get_state);
        ClassDB::bind_method(D_METHOD("get_population"), &BrackwaterSimulation::get_population);
        ClassDB::bind_method(D_METHOD("get_vehicles"), &BrackwaterSimulation::get_vehicles);
        ClassDB::bind_method(D_METHOD("get_police"), &BrackwaterSimulation::get_police);
        ClassDB::bind_method(D_METHOD("reset"), &BrackwaterSimulation::reset);
        ClassDB::bind_method(D_METHOD("blocked", "point", "radius"), &BrackwaterSimulation::blocked);
        ClassDB::bind_method(D_METHOD("save_checkpoint", "path"), &BrackwaterSimulation::save_checkpoint);
        ClassDB::bind_method(D_METHOD("load_checkpoint", "path"), &BrackwaterSimulation::load_checkpoint);
    }
public:
    void advance(double seconds,const Dictionary& input) {
        bw::Input command;
        command.forward=input.get("forward",0.0);command.right=input.get("right",0.0);
        command.yaw=input.get("yaw",bw::pi/2);command.sprint=input.get("sprint",false);
        command.brake=input.get("brake",false);command.interact=input.get("interact",false);
        command.fire=input.get("fire",false);command.melee=input.get("melee",false);
        sim.advance(seconds,command);
    }
    Dictionary get_state() const {
        Dictionary s;
        s["position"]=position(sim.player.position);s["yaw"]=sim.player.yaw;
        s["health"]=sim.player.health;s["stamina"]=sim.player.stamina;
        s["vehicle"]=sim.player.vehicle;s["money"]=sim.player.money;s["ammo"]=sim.player.ammo;
        s["speed"]=sim.player.vehicle>=0?sim.vehicles[static_cast<std::size_t>(sim.player.vehicle)].speed:0;
        s["mission"]=static_cast<int>(sim.mission);s["objective"]=position(sim.objective());
        s["objective_text"]=sim.objective_text();s["mission_text"]=sim.mission_text();s["prompt"]=sim.prompt();
        s["notification"]=String(sim.notification.c_str());s["notification_timer"]=sim.notification_timer;
        s["heat"]=sim.wanted.heat;s["wanted"]=sim.wanted.level();s["search"]=static_cast<int>(sim.wanted.state);
        s["last_known"]=position(sim.wanted.last_known);s["reports"]=sim.reports;
        s["time"]=sim.time;s["hour"]=sim.hour;s["rain"]=sim.rain;s["ticks"]=static_cast<int64_t>(sim.ticks);
        s["shot_flash"]=sim.shot_flash;s["shot_end"]=position(sim.shot_end);
        return s;
    }
    PackedFloat32Array get_population() const {
        PackedFloat32Array data;data.resize(static_cast<int64_t>(sim.citizens.size()*7));int64_t i=0;
        for(const auto& c:sim.citizens) {
            data[i++]=c.position.x;data[i++]=-c.position.y;data[i++]=c.yaw;
            data[i++]=static_cast<float>(c.activity);data[i++]=c.archetype;data[i++]=c.fear;data[i++]=c.id;
        }
        return data;
    }
    PackedFloat32Array get_vehicles() const {
        PackedFloat32Array data;data.resize(static_cast<int64_t>(sim.vehicles.size()*4));int64_t i=0;
        for(const auto& v:sim.vehicles) { data[i++]=v.position.x;data[i++]=-v.position.y;data[i++]=v.yaw;data[i++]=v.speed; }
        return data;
    }
    PackedFloat32Array get_police() const {
        PackedFloat32Array data;data.resize(9);int64_t i=0;
        for(const auto& p:sim.police) { data[i++]=p.position.x;data[i++]=-p.position.y;data[i++]=p.yaw; }
        return data;
    }
    void reset() { sim.reset(); }
    bool blocked(Vector3 p,double radius) const { return sim.blocked({p.x,-p.z},radius); }
    bool save_checkpoint(const String& path) const { return sim.save(path.utf8().get_data()); }
    bool load_checkpoint(const String& path) { return sim.load(path.utf8().get_data()); }
};
void initialize_brackwater(ModuleInitializationLevel level) {
    if(level==MODULE_INITIALIZATION_LEVEL_SCENE) ClassDB::register_class<BrackwaterSimulation>();
}
void uninitialize_brackwater(ModuleInitializationLevel) {}
}
extern "C" {
GDExtensionBool GDE_EXPORT brackwater_library_init(GDExtensionInterfaceGetProcAddress get_proc_address,GDExtensionClassLibraryPtr library,GDExtensionInitialization* initialization) {
    godot::GDExtensionBinding::InitObject init(get_proc_address,library,initialization);
    init.register_initializer(godot::initialize_brackwater);init.register_terminator(godot::uninitialize_brackwater);
    init.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);
    return init.init();
}
}
