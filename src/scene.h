#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
struct V {
 float x=0,y=0,z=0;
 V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 V operator*(float s)const{return {x*s,y*s,z*s};}
 float len()const{return sqrtf(x*x+y*y+z*z);}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V v){return v*(1.f/std::max(.000001f,v.len()));}
inline float sat(float t){return std::clamp(t,0.f,1.f);}
inline float ease(float t){t=sat(t);return t*t*(3-2*t);}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline float hash(unsigned n){n*=0x9e3779b1u;n^=n>>16;n*=0x85ebca6bu;n^=n>>13;return (n>>8)/16777216.f;}
constexpr V up{0,1,0};
constexpr float tau=6.28318530718f;
struct Hand {
    bool active=false;
    V joints[26]{};
    float radii[26]{};
    V palmUp{};
};
constexpr V X{1,0,0},Z{0,0,1},front{0,0,-1};
inline V heading(float a){ return {sinf(a),0,-cosf(a)}; }
inline V lateral(float a){ return {cosf(a),0,sinf(a)}; }
inline float bearing(V d){ return atan2f(d.x,-d.z); }
inline float delta(float a,float b){ return std::remainder(a-b,tau); }
inline float horizontal(V a){return sqrtf(a.x*a.x+a.z*a.z);}
constexpr V ports[]={{-25,-5,-68},{64,5,-132},{83,9,5},{-82,-32,29}};
constexpr V wheel{0,-.269f,-.444f};
constexpr V lever{-.265f,-.191f,-.393f};
constexpr V modeKnob{.253f,-.163f,-.432f};
constexpr V nextKnob{.351f,-.173f,-.438f};
enum Handle { Free, Rudder, Elevation, Cruise, Route, Both };
struct Grip {
    bool pinched=false;
    V anchor{},tip{};
    Handle hover=Free,held=Free;
};
struct Scene {
    Hand hands[2];
    Grip grips[2];
    V head{},facing=front,origin{},right=X,forward=front;
    V ship{};
    float yaw=0,speed=0,lift=0,steer=0,time=0,hold=0,since=0,moored=0;
    float fade=0,departYaw=0,night=0,haze=0,pulse=0;
    int port=0,visited=0,event=0,caption=-1;
    bool ready=false,automatic=true,ashore=false,returning=false;
    bool startAuto=false,latch=false,changing=false,unlocked=false;
    float phase=0,prop=0;
    V whalebody()const;
    V anchor(V p)const{return origin+right*p.x+up*p.y-forward*p.z;}
    V toCabin(V p)const{V d=p-origin;return {dot(d,right),d.y,-dot(d,forward)};}
    V camera()const{return ashore?ports[port]+V{0,11,0}:ship;}
    float course()const{return ashore?departYaw:yaw;}
    V inFront(float x,float y,float z)const{return camera()+lateral(course())*x+up*y+heading(course())*z;}
    float range(int k)const{return horizontal(ship-ports[k]);}
};
void step(Scene&,float,V,V);
void mixFlight(float,float,float,float,int);
void initGraphics(void*);
void prepare(const Scene&);
void render(const Scene&,const float*,V);
void shutdownGraphics();
void drawHands(const Scene&,const float*,V);
void shutdownHands();
