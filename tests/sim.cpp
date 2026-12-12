#include "../src/scene.h"
#define FLIGHT_TEST
#include "../src/audio.cpp"
#include <cassert>
#include <cstdio>
void tick(Scene& s,float sec,int rate=90){
    for(int j=0;j<int(sec*rate+.5f);j++)step(s,1.f/rate,{},front);
}
void grip(Scene& s,int i,V pos,float gap=.012f){
    Hand& hand=s.hands[i];hand.active=true;
    hand.joints[5]=s.anchor(pos)-X*gap*.5f;hand.joints[10]=s.anchor(pos)+X*gap*.5f;
}
void release(Scene& s){
    for(auto& h:s.hands)h.active=false;
    tick(s,.11f);
}
int main(){
    for(int hz:{60,72,90,120}){
        Scene s;
        int docks=0;
        for(int j=0;j<300*hz;++j){
            bool prior=s.ashore;
            step(s,1.f/hz,{},front);
            assert(std::isfinite(s.ship.len()));
            assert(fabsf(s.steer)<.179f);
            assert(s.speed<=4.10001f);
            assert(s.fade>=0&&s.fade<=1);
            for(int k=0;k<3;k++)assert(s.range(k)>17.994f);
            if(s.ashore&&!prior){
                assert(s.port==docks%4);
                ++docks;
                assert(s.fade>.999f);
            }
        }
        assert(s.visited==15&&docks>=5);
        printf("PASS %d Hz, %d automatic moorings in 300 s\n",hz,docks);
    }
    Scene s;
    tick(s,6);
    grip(s,1,wheel);
    tick(s,.1f);
    assert(!s.automatic);
    grip(s,1,wheel+V{.16f,.13f,-.17f});
    tick(s,3);
    assert(s.speed>5&&s.steer>.29f&&s.lift>2);
    grip(s,1,wheel,.039f);
    tick(s,.02f);
    assert(s.grips[1].pinched);
    release(s);
    tick(s,2);
    assert(s.speed<.02f&&fabsf(s.lift)<.1f);
    grip(s,0,lever);
    tick(s,.2f);
    grip(s,0,lever-up*.17f);
    tick(s,3);
    assert(s.speed<.001f&&s.lift<-2);
    release(s);
    grip(s,0,modeKnob);
    tick(s,1.2f);
    assert(s.automatic);
    release(s);
    grip(s,1,nextKnob);
    tick(s,1.2f);
    assert(s.port==1);
    release(s);
    grip(s,0,lever);grip(s,1,wheel);
    tick(s,2);
    assert(!s.automatic);
    release(s);
    grip(s,0,lever);grip(s,1,wheel);
    tick(s,2);
    assert(s.automatic);
    release(s);
    printf("PASS helm, climb, release brake, detent, cruise, route, dual hold\n");
    s=Scene{};
    s.automatic=false;
    s.ship=ports[2]+V{0,4,20};
    tick(s,.1f);
    grip(s,0,lever);grip(s,1,wheel);
    tick(s,2.4f);
    assert(s.ashore&&s.port==2&&s.visited==4);
    release(s);
    grip(s,0,lever);grip(s,1,wheel);
    tick(s,2.4f);
    assert(!s.ashore&&s.port==0&&s.automatic);
    release(s);
    s.ready=false;
    step(s,.01f,{1,1,3},X);
    assert((s.anchor(front)-V{2,1,3}).len()<.001f);
    grip(s,0,lever);
    step(s,.01f,{1,1,3},X);
    assert(s.grips[0].held==Elevation);
    auto paused=s.time;
    step(s,0,{},front);
    assert(s.time==paused&&!s.grips[0].pinched);
    printf("PASS hand docking and departure, recenter, pause\n");
    s=Scene{};
    tick(s,.2f);
    grip(s,0,lever);tick(s,.22f);
    grip(s,0,lever-up*.22f);tick(s,6.f);
    assert(s.unlocked&&s.port==3);
    release(s);grip(s,1,modeKnob);tick(s,.15f);release(s);
    tick(s,90);
    assert(s.visited&8);
    printf("PASS manual descent, hidden route and mooring\n");
    for(int i=0;i<150;i++){
        Scene h;
        h.ship={hash(i+66)*215-80,hash(i+240)*56-19,hash(i+181)*216-162};
        h.yaw=hash(i+25)*tau;
        h.port=i%3;
        tick(h,140,60);
        if(!h.visited)printf("FAIL auto-return, case %d, %.1f, %.1f\n",i,h.ship.x,h.ship.z);
        assert(h.visited);
    }
    printf("PASS auto-return from 150 deterministic poses\n");
    float buf[512];
    double e=0,stereo=0;
    float peak=0;
    for(int i=0;i<10*rate/256;i++){
        mixFlight(.8f,sinf(i*.003f),.82f,.71f,i%256==0?i/256%5+1:0);
        mixer.render(buf,256);
        for(float a:buf){assert(std::isfinite(a));e+=a*a;peak=std::max(peak,fabsf(a));}
        for(int j=0;j<512;j+=2)stereo+=fabsf(buf[j]-buf[j+1]);
    }
    assert(e>5&&peak<.65f&&stereo>1);
    printf("PASS 48 kHz stereo, RMS %.4f peak %.4f\n",sqrt(e/(2*rate*10)),peak);
}
