#include "scene.h"
#include <GLES3/gl3.h>
#include <cstdio>
#include <exception>

void mixFlight(float,float,float,float,int){}
extern "C" __declspec(dllexport) void frame(float sec,float deg,float aspect,int mode,int index){
    static bool first=true;
    if(first){
        first=false;
        try{initGraphics(nullptr);}
        catch(std::exception& e){printf("error: %s\n",e.what());fflush(stdout);return;}
    }
    Scene s;
    int count=int(sec*90);
    while(count--)step(s,1.f/90,{},front);
    if(mode==1){s.ashore=true;s.port=index;s.departYaw=bearing(ports[(s.port+1)%3]-ports[s.port]);}
    if(mode==2)s.night=1;
    if(mode==3)s.haze=1;
    if(mode==4)s.ship.y=-12;
    float a=deg*tau/360;
    V z=unit(heading(a)*-1+up*(.117f+.01f*index));
    V right=unit(cross(up,z));
    float n=.032f,f=640.f;
    float b=(n+f)/(n-f),d=2*n*f/(n-f);
    V x=right*(1.54f/aspect),y=cross(z,right)*1.54f;
    const float vp[]={x.x,y.x,b*z.x,-z.x,x.y,y.y,b*z.y,-z.y,x.z,y.z,b*z.z,-z.z,0,0,d,0};
    printf("t=%.1f, port %d, pos (%.1f,%.1f,%.1f) yaw %.2f, tower=%d fade=%.2f\n",
        sec,s.port,s.ship.x,s.ship.y,s.ship.z,s.course(),s.ashore,s.fade);
    fflush(stdout);
    prepare(s);
    render(s,vp,{});
}
