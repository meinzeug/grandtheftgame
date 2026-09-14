// Small, disposable visualization adapter for the production simulation module.
// No SDL or OpenGL types leak into game rules or the Unreal runtime.
#include "brackwater/Simulation.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <GL/gl.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
struct Color { float r,g,b,a=1; };
constexpr Color ink{0.035f,0.065f,0.075f},teal{0.20f,0.91f,0.76f},paper{0.89f,0.91f,0.85f},amber{1,0.66f,0.32f};
void color(Color c) { glColor4f(c.r,c.g,c.b,c.a); }
void box(double x,double y,double z,double sx,double sy,double sz,Color c) {
    color(c); glPushMatrix(); glTranslated(x,y,z); glScaled(sx/2,sy/2,sz/2);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1); glVertex3f(-1,-1,1); glVertex3f(1,-1,1); glVertex3f(1,1,1); glVertex3f(-1,1,1);
    glNormal3f(0,0,-1); glVertex3f(-1,1,-1); glVertex3f(1,1,-1); glVertex3f(1,-1,-1); glVertex3f(-1,-1,-1);
    glNormal3f(0,-1,0); glVertex3f(-1,-1,-1); glVertex3f(1,-1,-1); glVertex3f(1,-1,1); glVertex3f(-1,-1,1);
    glNormal3f(0,1,0); glVertex3f(1,1,-1); glVertex3f(-1,1,-1); glVertex3f(-1,1,1); glVertex3f(1,1,1);
    glNormal3f(-1,0,0); glVertex3f(-1,1,-1); glVertex3f(-1,-1,-1); glVertex3f(-1,-1,1); glVertex3f(-1,1,1);
    glNormal3f(1,0,0); glVertex3f(1,-1,-1); glVertex3f(1,1,-1); glVertex3f(1,1,1); glVertex3f(1,-1,1);
    glEnd(); glPopMatrix();
}
void line(double x,double y,double z,double a,double b,double c,Color tint,float width=1) {
    glLineWidth(width); color(tint); glBegin(GL_LINES); glVertex3d(x,y,z); glVertex3d(a,b,c); glEnd();
}
void rect(float x,float y,float w,float h,Color c) {
    color(c); glBegin(GL_QUADS); glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
}
void circle(double x,double y,double z,double radius,Color c) {
    color(c); glBegin(GL_LINE_LOOP);
    for(int i=0;i<48;++i) { double a=i*bw::pi/24; glVertex3d(x+std::cos(a)*radius,y+std::sin(a)*radius,z); }
    glEnd();
}
struct V3 { double x,y,z; V3 operator-(V3 o) const { return {x-o.x,y-o.y,z-o.z}; } };
V3 norm(V3 v) { double l=std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); return {v.x/l,v.y/l,v.z/l}; }
V3 cross(V3 a,V3 b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
void camera(V3 eye,V3 target) {
    V3 f=norm(target-eye),s=norm(cross(f,{0,0,1})),u=cross(s,f);
    double matrix[]{s.x,u.x,-f.x,0,s.y,u.y,-f.y,0,s.z,u.z,-f.z,0,0,0,0,1};
    glMultMatrixd(matrix); glTranslated(-eye.x,-eye.y,-eye.z);
}
class Text {
    std::map<int,TTF_Font*> fonts;
    struct Texture { GLuint id; int width,height; };
    std::map<std::pair<int,std::string>,Texture> cache;
public:
    Text() {
        if(TTF_Init()!=0) throw std::runtime_error(TTF_GetError());
        const char* custom=std::getenv("BW_FONT");
        const std::string path=custom?custom:"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
        for(int size:{14,18,23,36,64}) {
            fonts[size]=TTF_OpenFont(path.c_str(),size);
            if(!fonts[size]) throw std::runtime_error("Font unavailable; set BW_FONT to a TTF font: "+path);
        }
    }
    ~Text() { clear(); for(auto [size,font]:fonts) { (void)size; TTF_CloseFont(font); } TTF_Quit(); }
    void clear() { for(const auto& [key,t]:cache) { (void)key; glDeleteTextures(1,&t.id); } cache.clear(); }
    void draw(const std::string& str,float x,float y,int size=18,Color tint=paper) {
        if(str.empty()) return;
        const auto key=std::make_pair(size,str);
        if(!cache.contains(key)) {
            if(cache.size()>180) clear();
            SDL_Surface* surface=TTF_RenderUTF8_Blended(fonts.at(size),str.c_str(),{255,255,255,255});
            if(!surface) return;
            SDL_Surface* rgba=SDL_ConvertSurfaceFormat(surface,SDL_PIXELFORMAT_ABGR8888,0); SDL_FreeSurface(surface);
            if(!rgba) return;
            Texture t{0,rgba->w,rgba->h}; glGenTextures(1,&t.id); glBindTexture(GL_TEXTURE_2D,t.id);
            glPixelStorei(GL_UNPACK_ALIGNMENT,4);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,t.width,t.height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba->pixels);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR); glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            SDL_FreeSurface(rgba); cache[key]=t;
        }
        const Texture& t=cache.at(key); glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,t.id); color(tint);
        glBegin(GL_QUADS); glTexCoord2f(0,0);glVertex2f(x,y);glTexCoord2f(1,0);glVertex2f(x+t.width,y);
        glTexCoord2f(1,1);glVertex2f(x+t.width,y+t.height);glTexCoord2f(0,1);glVertex2f(x,y+t.height);glEnd();
        glDisable(GL_TEXTURE_2D);
    }
};
void building(const bw::data::Building& b,bool detail) {
    Color wall{static_cast<float>(b.r),static_cast<float>(b.g),static_cast<float>(b.b)};
    box(b.x,b.y,b.height/2,b.sx,b.sy,b.height,wall);
    box(b.x,b.y,b.height+0.18,b.sx+0.6,b.sy+0.6,0.35,{0.21f,0.26f,0.27f});
    if(!detail) return;
    box(b.x,b.y,0.25,b.sx+1.5,b.sy+1.5,0.5,{0.47f,0.47f,0.43f});
    for(double z=3.5;z<b.height-1;z+=3.4) {
        box(b.x,b.y,z-1.1,b.sx+0.12,b.sy+0.12,0.15,{0.24f,0.30f,0.30f});
        for(double x=-b.sx/2+2;x<b.sx/2-1;x+=3) for(double side:{-1.0,1.0}) {
            int index=static_cast<int>(x+z+b.x+b.y);
            Color glass=index%3==0 ? Color{0.86f,0.67f,0.38f} : Color{0.13f,0.25f,0.29f};
            box(b.x+x,b.y+side*(b.sy/2+0.05),z,1.35,0.1,1.7,glass);
        }
        for(double y=-b.sy/2+2;y<b.sy/2-1;y+=3) for(double side:{-1.0,1.0})
            box(b.x+side*(b.sx/2+0.05),b.y+y,z,0.1,1.35,1.7,{0.16f,0.28f,0.29f});
    }
    box(b.x,b.y-b.sy/2-0.1,1.2,2,0.2,2.4,{0.11f,0.18f,0.19f});
    box(b.x,b.y-b.sy/2-0.7,2.7,b.sx-3,1.5,0.25,{0.16f,0.40f,0.38f});
    box(b.x+3,b.y+2,b.height+0.8,3,2,1.2,{0.41f,0.45f,0.44f});
    box(b.x-4,b.y,b.height+1.5,1.2,1.2,3,{0.31f,0.32f,0.31f});
}
void human(bw::Vec2 pos,double yaw,double phase,Color jacket,bool down=false) {
    glPushMatrix(); glTranslated(pos.x,pos.y,0); glRotated(yaw*180/bw::pi,0,0,1);
    if(down) { glTranslated(0,0,0.3); glRotated(90,0,1,0); }
    const double sway=std::sin(phase)*0.20;
    box(0,0,1.18,0.40,0.57,0.66,jacket);
    box(0,0,1.73,0.34,0.34,0.38,{0.58f,0.42f,0.30f});
    box(-0.02,0,1.94,0.37,0.37,0.08,{0.10f,0.15f,0.16f});
    for(double sign:{-1.0,1.0}) {
        box(sign*sway,sign*0.17,0.48,0.24,0.22,0.83,{0.12f,0.17f,0.20f});
        box(sign*sway+0.05,sign*0.17,0.08,0.43,0.23,0.15,{0.08f,0.10f,0.11f});
        box(-sign*sway,sign*0.40,1.12,0.21,0.20,0.63,jacket);
    }
    glPopMatrix();
}
void car(const bw::Vehicle& v,int index) {
    glPushMatrix(); glTranslated(v.position.x,v.position.y,0); glRotated(v.yaw*180/bw::pi,0,0,1);
    const Color paints[]{{0.78f,0.52f,0.25f},{0.25f,0.36f,0.40f},{0.50f,0.23f,0.20f},{0.69f,0.68f,0.60f},{0.19f,0.40f,0.37f}};
    Color paint=paints[index%5];
    box(0,0,0.65,4.7,1.9,0.85,paint); box(-0.3,0,1.32,2.8,1.70,0.72,paint);
    box(1.13,0,1.37,0.05,1.47,0.48,{0.19f,0.32f,0.36f});
    for(double side:{-1.0,1.0}) {
        box(-0.15,side*0.86,1.40,2.15,0.03,0.42,{0.14f,0.27f,0.31f});
        box(-0.2,side*0.90,1.4,0.10,0.1,0.55,paint);
        box(2.36,side*0.64,0.77,0.07,0.4,0.25,{1,0.87f,0.57f});
        box(-2.36,side*0.64,0.77,0.07,0.38,0.25,{0.86f,0.18f,0.12f});
        for(double axle:{-1.45,1.45}) {
            box(axle,side*0.94,0.4,0.77,0.28,0.77,{0.065f,0.08f,0.08f});
            box(axle,side*1.09,0.4,0.43,0.03,0.43,{0.45f,0.48f,0.45f});
        }
    }
    box(2.39,0,0.48,0.08,1.65,0.17,{0.16f,0.21f,0.21f});
    glPopMatrix();
}
class WorldView {
    std::map<std::pair<int,int>,GLuint> chunks;
public:
    ~WorldView() { for(auto [key,list]:chunks) { (void)key; glDeleteLists(list,1); } }
    void sync(const bw::Simulation& sim) {
        for(auto it=chunks.begin();it!=chunks.end();) {
            bool wanted=false; for(auto c:sim.active_cells) if(c.x==it->first.first&&c.y==it->first.second) wanted=true;
            if(!wanted) { glDeleteLists(it->second,1); it=chunks.erase(it); } else ++it;
        }
        for(auto cell:sim.active_cells) {
            auto key=std::make_pair(cell.x,cell.y); if(chunks.contains(key)) continue;
            GLuint list=glGenLists(1); glNewList(list,GL_COMPILE);
            for(const auto& b:bw::data::buildings) if(static_cast<int>(std::floor(b.x/80))==cell.x&&static_cast<int>(std::floor(b.y/80))==cell.y) building(b,true);
            glEndList(); chunks[key]=list;
        }
    }
    void draw(const bw::Simulation& sim) {
        sync(sim);
        box(0,0,-0.5,450,450,1,{0.21f,0.25f,0.25f});
        box(0,-350,-1.1,1400,250,0.5,{0.12f,0.31f,0.34f});
        for(int x=-2;x<=2;++x) {
            box(x*80,0,0.015,21,450,0.02,{0.10f,0.15f,0.17f});
            box(0,x*80,0.016,450,21,0.02,{0.10f,0.15f,0.17f});
            for(int y=-210;y<220;y+=14) {
                box(x*80,y,0.035,0.16,5,0.02,{0.70f,0.65f,0.42f});
                box(y,x*80,0.035,5,0.16,0.02,{0.70f,0.65f,0.42f});
            }
            for(int y=-2;y<2;++y) {
                box(x*80+12,y*80+40,2.8,0.16,0.16,5.6,{0.29f,0.35f,0.33f});
                box(x*80+10.8,y*80+40,5.6,2.6,0.45,0.15,{0.92f,0.73f,0.43f});
                box(x*80+14,y*80+48,0.4,0.7,0.7,0.8,{0.12f,0.30f,0.28f});
            }
        }
        for(int gx=-2;gx<2;++gx) for(int gy=-2;gy<2;++gy) {
            box(gx*80+40,gy*80+40,0.10,58,58,0.20,{0.38f,0.41f,0.38f});
            for(int mark=0;mark<5;++mark) {
                box(gx*80+mark*2-4,gy*80+14,0.045,1,6,0.03,{0.7f,0.73f,0.67f});
            }
        }
        for(auto [key,list]:chunks) { (void)key; glCallList(list); }
        for(const auto& b:bw::data::buildings) if(!chunks.contains({static_cast<int>(std::floor(b.x/80)),static_cast<int>(std::floor(b.y/80))})) building(b,false);
        // Quay: flood wall, gantries, storage, bollards, tide strips.
        for(int x=-210;x<220;x+=12) {
            box(x,-221,0.8,0.7,0.7,1.6,{0.45f,0.38f,0.26f});
            box(x,-217,0.10,5,0.3,0.05,amber);
        }
        box(0,-226,-0.5,450,3,3,{0.36f,0.40f,0.38f});
        for(int i=0;i<3;++i) {
            double x=80+i*45;
            box(x,-209,13,1,1,26,{0.66f,0.34f,0.18f}); box(x,-219,25,1,28,1,{0.71f,0.38f,0.20f});
            line(x,-232,25,x,-232,8,{0.25f,0.29f,0.27f},2);
            box(x+8,-202,1.5,12,2.5,3,{0.25f,0.40f,0.37f});
        }
        // Nila's kiosk, depot terminal, printshop frontage establish mission landmarks.
        box(-23,-175,1.3,3,4,2.6,{0.20f,0.42f,0.39f}); box(-23,-175,2.8,4.2,5.2,0.3,amber);
        box(179,12,1.0,1,1.6,2,{0.12f,0.29f,0.30f});
        box(-184,175,2.1,5,8,4.2,{0.57f,0.46f,0.34f});
        human(bw::point(bw::data::contact)+bw::Vec2{-1,0},0,0,{0.71f,0.43f,0.28f});
        human(bw::point(bw::data::handoff)+bw::Vec2{-1,0},0,0,{0.41f,0.54f,0.43f});
        for(std::size_t i=0;i<sim.vehicles.size();++i) car(sim.vehicles[i],static_cast<int>(i));
        const Color coats[]{{0.59f,0.42f,0.29f},{0.32f,0.45f,0.46f},{0.58f,0.60f,0.53f},{0.43f,0.30f,0.34f}};
        for(const auto& c:sim.citizens) if(bw::length(c.position-sim.player.position)<120) {
            human(c.position,c.yaw,c.activity==bw::Activity::Walk||c.activity==bw::Activity::Flee?sim.time*7+c.id:0,
                  coats[c.archetype],c.activity==bw::Activity::Down);
            if(c.activity==bw::Activity::Calling) box(c.position.x,c.position.y,2.3,0.15,0.15,0.3,amber);
        }
        for(const auto& p:sim.police) {
            human(p.position,p.yaw,sim.time*8,{0.13f,0.23f,0.35f});
            if(sim.wanted.level()>0) box(p.position.x,p.position.y,2.3,0.18,0.18,0.18,{0.95f,0.25f,0.20f});
        }
        if(sim.player.vehicle<0) human(sim.player.position,sim.player.yaw,sim.time*8,{0.17f,0.57f,0.51f});
        glDisable(GL_LIGHTING);
        if(sim.mission!=bw::Mission::Complete&&sim.mission!=bw::Mission::Failed) {
            auto p=sim.objective(); double pulse=1+0.15*std::sin(sim.time*3);
            circle(p.x,p.y,0.3,2*pulse,teal); circle(p.x,p.y,0.31,2.3*pulse,teal);
            line(p.x,p.y,0.3,p.x,p.y,7,{0.2f,0.95f,0.76f,0.6f},2);
            box(p.x,p.y,6+std::sin(sim.time*2)*0.3,0.55,0.55,0.55,teal);
        }
        if(sim.shot_flash>0) line(sim.player.position.x,sim.player.position.y,1.4,sim.shot_end.x,sim.shot_end.y,1.1,amber,2);
        for(int i=0;i<150*sim.rain;++i) {
            double x=sim.player.position.x+std::sin(i*17.31)*22;
            double y=sim.player.position.y+std::cos(i*9.21)*22;
            double z=std::fmod(i*0.77+1000-sim.time*12,16);
            line(x,y,z,x-0.17,y,z-0.7,{0.71f,0.80f,0.79f,0.22f});
        }
        glEnable(GL_LIGHTING);
    }
};
class Audio {
    SDL_AudioDeviceID device=0;
    double phase=0;
    std::uint32_t noise=12345;
public:
    Audio() {
        SDL_AudioSpec spec{}; spec.freq=22050; spec.format=AUDIO_F32SYS;spec.channels=1;spec.samples=1024;
        device=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
        if(device) SDL_PauseAudioDevice(device,0);
        else std::cerr<<"Audio unavailable: "<<SDL_GetError()<<'\n';
    }
    ~Audio() { if(device) SDL_CloseAudioDevice(device); }
    void update(const bw::Simulation& sim,bool muted) {
        if(!device||SDL_GetQueuedAudioSize(device)>8192) return;
        std::array<float,2048> samples{};
        double speed=sim.player.vehicle>=0?std::abs(sim.vehicles[static_cast<std::size_t>(sim.player.vehicle)].speed):0;
        for(auto& sample:samples) {
            phase+=1.0/22050;
            noise=noise*1664525u+1013904223u;
            double wind=(static_cast<double>(noise)/4294967295.0-0.5)*0.018;
            double engine=sim.player.vehicle>=0?0.035*std::sin(phase*(55+speed*6)*2*bw::pi):0;
            double siren=sim.wanted.level()>0?0.025*std::sin(phase*2*bw::pi*(550+160*std::sin(phase*3))):0;
            sample=muted?0:static_cast<float>(wind+engine+siren+0.008*std::sin(phase*2*bw::pi*73.4));
        }
        SDL_QueueAudio(device,samples.data(),static_cast<Uint32>(samples.size()*sizeof(float)));
    }
};
void hud(Text& text,const bw::Simulation& sim,int w,int h,bool title,bool paused,bool debug,double fps) {
    glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,w,h,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    const float sx=w/1280.f,sy=h/720.f; glScalef(sx,sy,1);
    rect(0,0,1280,95,{0.025f,0.055f,0.06f,0.88f});rect(30,28,4,43,teal);
    text.draw("BRACKWATER",47,20,36);text.draw("VEYRA   /   MORROW QUAY",50,65,14,teal);
    const int minutes=static_cast<int>(sim.hour*60); char clock[20]; std::snprintf(clock,sizeof(clock),"%02d:%02d",minutes/60,minutes%60);
    text.draw(clock,925,27,23);text.draw("GEZEITEN +2.4 M",1020,33,14,amber);
    text.draw(sim.wanted.state==bw::SearchState::Pursuit?"SICHTKONTAKT":sim.wanted.level()>0?"GEBIETSSUCHE":"KEINE FAHNDUNG",920,65,14,sim.wanted.level()>0?amber:teal);
    for(int i=0;i<3;++i) rect(1200+i*14,35,8,19,i<sim.wanted.level()?amber:Color{0.20f,0.27f,0.28f});
    rect(30,116,590,87,{0.025f,0.055f,0.06f,0.89f});text.draw(sim.mission_text(),48,128,14,teal);
    text.draw(sim.objective_text(),48,154,18);text.draw(std::to_string(static_cast<int>(bw::length(sim.objective()-sim.player.position)))+" m",535,127,14,amber);
    // North-up chart of the complete district, with the actual persistent actor states.
    rect(30,476,204,204,{0.025f,0.055f,0.06f,0.91f});
    auto map=[](bw::Vec2 p) { return bw::Vec2{132+p.x*0.40,578-p.y*0.40}; };
    for(int i=-2;i<=2;++i) { rect(131+i*32,488,2,180,{0.25f,0.34f,0.34f});rect(42,577+i*32,180,2,{0.25f,0.34f,0.34f}); }
    for(const auto& b:bw::data::buildings) { auto p=map({b.x,b.y}); rect(p.x-b.sx*0.2,p.y-b.sy*0.2,b.sx*0.4,b.sy*0.4,{0.40f,0.44f,0.40f}); }
    for(const auto& v:sim.vehicles) { auto p=map(v.position);rect(p.x-1,p.y-1,2,2,amber); }
    for(const auto& officer:sim.police) { auto p=map(officer.position);rect(p.x-2,p.y-2,4,4,{0.5f,0.65f,1}); }
    auto goal=map(sim.objective());rect(goal.x-3,goal.y-3,6,6,teal);
    auto p=map(sim.player.position);rect(p.x-3,p.y-3,6,6,paper);text.draw("N",219,479,14,teal);
    rect(252,615,295,65,{0.025f,0.055f,0.06f,0.9f});
    text.draw(std::to_string(sim.player.money)+" OM",267,625,18,amber);
    text.draw(std::to_string(sim.player.ammo)+" / 12",450,627,14,paper);
    rect(267,657,120,5,{0.23f,0.26f,0.26f});rect(267,657,sim.player.health*1.2,5,teal);
    rect(405,657,120,5,{0.23f,0.26f,0.26f});rect(405,657,sim.player.stamina*1.2,5,amber);
    if(sim.player.vehicle>=0) {
        int kmh=static_cast<int>(std::abs(sim.vehicles[static_cast<std::size_t>(sim.player.vehicle)].speed)*3.6);
        text.draw(std::to_string(kmh),1100,563,64);text.draw("KM/H   SABLE KESTREL",1030,640,14,teal);
    }
    if(sim.notification_timer>0) { rect(250,530,1000,54,{0.025f,0.055f,0.06f,0.90f});text.draw(sim.notification,268,547,14,paper); }
    if(*sim.prompt()) { rect(450,459,380,40,{0.025f,0.055f,0.06f,0.90f});text.draw(sim.prompt(),470,469,18,teal); }
    text.draw("WASD bewegen / fahren    Maus Kamera    E Aktion    Shift Sprint    Q Nahkampf    LMB Schuss    Esc Pause",251,692,14);
    if(sim.player.vehicle<0) { rect(637,358,6,2,paper);rect(639,356,2,6,paper); }
    if(debug) text.draw("DEV  " +std::to_string(static_cast<int>(fps))+" fps  |  144 residents  |  9 cells  |  F5 save  F9 load  M audio",40,219,14,amber);
    if(title||paused) {
        rect(0,0,1280,720,{0.018f,0.045f,0.05f,0.86f});rect(92,104,52,5,teal);
        text.draw("EINE STADT UNTER DRUCK",93,134,18,teal);
        text.draw("BRACKWATER",86,178,64);
        text.draw(title?"TOTER KANAL":"PAUSE",94,287,23,amber);
        text.draw("Die Pumpen fallen aus. Die Profite steigen.",94,334,23);
        text.draw("Als Kurierin Mara Venn bringst du ein gestohlenes Wartungsprotokoll",94,385,18);
        text.draw("durch Morrow Quay. Nila wartet am Kiosk. Der gelbe Kombi ist dein Leihwagen.",94,415,18);
        text.draw("Sichtlinien, Zeugen und dein Fluchtweg entscheiden, wer dich findet.",94,445,18);
        rect(94,520,355,53,teal);text.draw(title?"ENTER   SCHICHT BEGINNEN":"ENTER   WEITERSPIELEN",115,535,18,ink);
        text.draw("F5 / F9 Checkpoint    M Ton    F3 Diagnose    R Neustart    F10 Beenden",94,610,14);
        text.draw("ENTWICKLUNGSFASSUNG 0.1  /  SIMULATIONSCLIENT  /  KEINE UNREAL-GRAFIK",94,657,14,{0.52f,0.64f,0.64f});
    }
}
bool screenshot(const std::string& path,int w,int h) {
    std::vector<unsigned char> pixels(static_cast<std::size_t>(w)*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream out(path,std::ios::binary);out<<"P6\n"<<w<<' '<<h<<"\n255\n";
    for(int y=h-1;y>=0;--y) out.write(reinterpret_cast<const char*>(pixels.data()+static_cast<std::size_t>(y)*w*3),w*3);
    return static_cast<bool>(out);
}
}
int main(int argc,char** argv) {
    int frames=0; bool smoke=false; std::string capture;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        if(arg=="--smoke") smoke=true;
        else if(arg=="--frames"&&i+1<argc) frames=std::stoi(argv[++i]);
        else if(arg=="--screenshot"&&i+1<argc) capture=argv[++i];
        else { std::cerr<<"Usage: brackwater_dev [--smoke] [--frames N] [--screenshot file.ppm]\n";return 2; }
    }
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)!=0) { std::cerr<<SDL_GetError()<<'\n';return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
    SDL_Window* window=SDL_CreateWindow("BRACKWATER | Morrow Quay - Development Client",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
    if(!window) { std::cerr<<SDL_GetError()<<'\n';SDL_Quit();return 1; }
    SDL_GLContext context=SDL_GL_CreateContext(window);
    if(!context) { std::cerr<<SDL_GetError()<<'\n';SDL_DestroyWindow(window);SDL_Quit();return 1; }
    SDL_GL_SetSwapInterval(1);
    std::cout<<"Renderer: "<<glGetString(GL_RENDERER)<<"\n";
    int result=0;
    try {
        Text text; WorldView view; Audio audio; bw::Simulation sim;
        bool running=true,title=!smoke,paused=false,debug=false,muted=smoke;
        double yaw=bw::pi/2,pitch=0.25,fps=60;int frame=0;
        auto last=std::chrono::steady_clock::now();
        char* pref=SDL_GetPrefPath("Brackwater","Development");
        if(!pref) throw std::runtime_error("Could not create checkpoint directory");
        std::string savepath=std::string(pref)+"checkpoint.sav";SDL_free(pref);
        glEnable(GL_DEPTH_TEST);glEnable(GL_NORMALIZE);glEnable(GL_COLOR_MATERIAL);glEnable(GL_LIGHT0);
        glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
        while(running) {
            bw::Input input;SDL_Event event;
            while(SDL_PollEvent(&event)) {
                if(event.type==SDL_QUIT) running=false;
                if(event.type==SDL_KEYDOWN&&!event.key.repeat) {
                    auto key=event.key.keysym.sym;
                    if(key==SDLK_F10) running=false;
                    if(key==SDLK_RETURN) { title=false;paused=false;SDL_SetRelativeMouseMode(SDL_TRUE); }
                    if(key==SDLK_ESCAPE&&!title) { paused=!paused;SDL_SetRelativeMouseMode(paused?SDL_FALSE:SDL_TRUE); }
                    if(key==SDLK_F3) debug=!debug;
                    if(key==SDLK_m) muted=!muted;
                    if(!title&&!paused) {
                        if(key==SDLK_e) input.interact=true;
                        if(key==SDLK_q) input.melee=true;
                        if(key==SDLK_r) { input.restart=true; yaw=bw::pi/2; }
                        if(key==SDLK_F5) { sim.notification=sim.save(savepath)?"Checkpoint gespeichert.":"Checkpoint nur zu Fuss und ohne aktive Suche moeglich.";sim.notification_timer=5; }
                        if(key==SDLK_F9) { sim.notification=sim.load(savepath)?"Checkpoint geladen.":"Kein gueltiger Checkpoint vorhanden.";sim.notification_timer=5;yaw=sim.player.yaw; }
                    }
                }
                if(event.type==SDL_MOUSEMOTION&&!title&&!paused) {
                    yaw-=event.motion.xrel*0.003;pitch=std::clamp(pitch+event.motion.yrel*0.003,0.08,0.9);
                }
                if(event.type==SDL_MOUSEBUTTONDOWN&&event.button.button==SDL_BUTTON_LEFT&&!title&&!paused) input.fire=true;
                if(event.type==SDL_WINDOWEVENT&&event.window.event==SDL_WINDOWEVENT_FOCUS_LOST&&!smoke) { paused=true;SDL_SetRelativeMouseMode(SDL_FALSE); }
            }
            auto now=std::chrono::steady_clock::now();double dt=std::chrono::duration<double>(now-last).count();last=now;
            fps=fps*0.95+0.05/std::max(dt,0.001);
            const Uint8* keys=SDL_GetKeyboardState(nullptr);
            input.forward=keys[SDL_SCANCODE_W]-keys[SDL_SCANCODE_S];input.right=keys[SDL_SCANCODE_D]-keys[SDL_SCANCODE_A];
            input.sprint=keys[SDL_SCANCODE_LSHIFT];input.brake=keys[SDL_SCANCODE_SPACE];input.yaw=yaw;
            if(smoke) { input.forward=0.5;input.yaw=bw::pi/2;dt=bw::fixed_dt; }
            if(!title&&!paused) sim.advance(dt,input);
            audio.update(sim,muted||paused||title);
            int w,h;SDL_GL_GetDrawableSize(window,&w,&h);h=std::max(h,1);glViewport(0,0,w,h);
            const float daylight=static_cast<float>(std::clamp(std::sin((sim.hour-6)*bw::pi/12),0.0,1.0));
            GLfloat fog[]{0.24f+daylight*0.15f,0.32f+daylight*0.10f,0.34f+daylight*0.08f,1};
            glClearColor(fog[0],fog[1],fog[2],1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glEnable(GL_FOG);glFogfv(GL_FOG_COLOR,fog);glFogi(GL_FOG_MODE,GL_EXP2);glFogf(GL_FOG_DENSITY,0.0045f);
            glMatrixMode(GL_PROJECTION);glLoadIdentity();double near=0.1,top=near*std::tan(58*bw::pi/360);glFrustum(-top*w/h,top*w/h,-top,top,near,800);
            glMatrixMode(GL_MODELVIEW);glLoadIdentity();
            double viewyaw=sim.player.vehicle>=0?sim.player.yaw:yaw;
            auto dir=bw::direction(viewyaw);double distance=sim.player.vehicle>=0?10:6;
            auto p=sim.player.position; bw::Vec2 eye=p-dir*distance;
            // Retract camera before geometry; prevents a wall filling the entire viewport.
            for(double d=0.4;d<distance;d+=0.3) if(sim.blocked(p-dir*d,0.3)) { distance=std::max(0.3,d-0.4);eye=p-dir*distance;break; }
            camera({eye.x,eye.y,1.8+distance*std::sin(pitch)},{p.x+dir.x*3,p.y+dir.y*3,1.25});
            GLfloat sun[]{-0.6f,-0.4f,0.7f,0},diffuse[]{0.85f,0.73f,0.56f,1},ambient[]{0.40f,0.45f,0.46f,1};
            glLightfv(GL_LIGHT0,GL_POSITION,sun);glLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
            view.draw(sim);hud(text,sim,w,h,title,paused,debug,fps);
            GLenum error=glGetError();if(error!=GL_NO_ERROR) throw std::runtime_error("OpenGL error "+std::to_string(error));
            ++frame;
            if(frames>0&&frame>=frames) {
                if(!capture.empty()&&!screenshot(capture,w,h)) throw std::runtime_error("Screenshot write failed");
                running=false;
            }
            SDL_GL_SwapWindow(window);
            if(!smoke) SDL_Delay(1);
        }
        std::cout<<"Client closed cleanly; frames="<<frame<<", ticks="<<sim.ticks<<", citizens="<<sim.citizens.size()<<"\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n';result=1; }
    SDL_GL_DeleteContext(context);SDL_DestroyWindow(window);SDL_Quit();return result;
}
