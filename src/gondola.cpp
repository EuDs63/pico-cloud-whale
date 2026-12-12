#include "workshop.h"
namespace {
constexpr V axle{0,-.31f,-.692f};
constexpr V lanternPos{.746f,.099f,-1.005f};
constexpr V dialPos{.202f,-.232f,-.66f};
constexpr V tilt{0,.36627f,.9305f};
constexpr V dialUp{0,.9305f,-.36627f};
V side(V p,float d){return {p.x*d,p.y,p.z};}
void dial(Workshop& b,V p,float r){
    b.rod(p-tilt*.048f,p,r*1.11f,black,Paint,36);
    b.ring(p,X,dialUp,r,.007f,bronze);
    b.ring(p+tilt*.006f,X,dialUp,r-.004f,.002f,gilt);
    b.rod(p,p+tilt*.005f,r-.006f,bone,Flat,36);
    b.ring(p+tilt*.006f,X,dialUp,r*.55f,.00065f,bronze,Metal,36,4);
    b.jewel(p+tilt*.01f,.007f,gilt);
    for(int i=-15;i<=15;++i){
        V axis=round(dialUp,X,i*tau/40);
        bool major=i%5==0;
        b.beam(p+tilt*.006f+axis*(r*.727f),axis*(major?.0087f:.0045f),cross(axis,tilt)*.00122f,tilt*.0009f,
            abs(i)>11?tile:black);
    }
}
void needle(Workshop& b,V p,float a){
    V d=round(dialUp,X,a);
    b.tube(p+tilt*.011f-d*.015f,p+tilt*.011f+d*.055f,.004f,.001f,tile,Flat,6);
    b.jewel(p+tilt*.015f,.0042f,bronze);
}
}
void gondola(Batch& mesh){
    Workshop b{mesh};
    // Lapstrake shell, alternating oak floorboards, suspended canopy.
    for(int i=-9;i<=9;++i){
        V p{i*.121f,-1.f,.414f};
        b.box(p,{.0599f,.033f,1.86f},mahogany*(.56f+.31f*hash(i+88)),Wood);
        for(float z:{-1.f,0.f,1.f})b.jewel(p+V{0,.033f,z},.009f,bronze,Metal,6);
    }
    b.box({0,-.64f,-1.272f},{1.14f,.321f,.062f},darkWood,Wood);
    b.box({0,-.64f,2.15f},{1.14f,.321f,.047f},darkWood,Wood);
    for(float z:{-1.206f,2.115f}){
        b.rod({-1.13f,-.316f,z},{1.13f,-.316f,z},.035f,bronze);
        b.rod({-1.13f,-.356f,z},{1.13f,-.356f,z},.008f,gilt);
    }
    for(float d:{-1.f,1.f}){
        float x=1.06f*d;
        b.box({x,-.638f,.414f},{.066f,.34f,1.68f},darkWood,Wood);
        b.rod({x,-.284f,-1.24f},{x,-.284f,2.12f},.042f,bronze);
        b.rod({x,-.247f,-1.24f},{x,-.247f,2.12f},.012f,gilt);
        for(float z:{-1.185f,.1f,1.19f,2.09f}){
            V a{x,-.898f,z};
            b.rod(a,a+up*1.375f,.042f,mahogany,Wood);
            for(float h:{.5f,.566f,.65f,1.21f,1.306f})b.rod(a+up*h,a+up*(h+.042f),.052f,bronze);
            b.tube(a+up*1.375f,a+up*3.8f+X*d*.84f,.021f,.034f,darkWood,Wood);
        }
        // Recessed window braces, tension cables, lamp.
        V p=side(lanternPos,d);
        V a{.795f*d,-.314f,-1.19f},u{.953f*d,.514f,-1.17f};
        b.tube(a,u,.032f,.022f,bronze,Metal,14);
        b.tube(a-X*(.041f*d),u-X*(.041f*d),.009f,.006f,gilt,Metal,8);
        for(float h:{0.f,.07f,.19f,.794f,.938f})
            b.rod(mix(a,u,h),mix(a,u,h+.024f),.039f,gilt);
        b.rod(p+up*.134f,p+up*.334f,.007f,bronze);
        b.rod(p+up*.334f,u,.015f,bronze);
        b.lantern(p,.065f);
        for(float z:{-1.11f,1.1f}){
            b.rod({x,-.261f,z},{d*1.93f,2.41f,z-.67f},.014f,darkWood);
            b.rod({x,-.261f,z},{d*1.4f,2.18f,z+.68f},.009f,bronze);
        }
        // Leather passenger benches.
        b.box({.877f*d,-.605f,1.013f},{.178f,.09f,.877f},mahogany,Paint);
        b.box({.877f*d,-.8f,1.013f},{.162f,.115f,.81f},enamel,Paint);
        for(int k=0;k<12;k++) b.ball({.967f*d,-.337f,.21f+k*.147f},{.069f,.192f,.075f},mahogany,Paint);
    }
    for(float z:{-1.18f,.1f,1.2f,2.1f}){
        b.ring({0,.111f,z},X,up,1.126f,.033f,bronze,Metal,40,8,tau*.5f);
        b.ring({0,.111f,z},X,up,1.078f,.009f,gilt,Metal,40,6,tau*.5f);
    }
    for(int k=0;k<38;k++){
        float a=(k+.5f)*tau/76;
        V d=round(X,up,a);
        V p=d*1.169f+V{0,.111f,.46f};
        b.beam(p,cross(d,Z)*.049f,d*.018f,Z*1.67f,k%2?darkWood:mahogany*.58f,Wood);
    }
    b.lantern({0,.83f,.53f},.112f);
    b.rod({0,1.04f,.53f},{0,1.27f,.53f},.02f,bronze);
    // Console. Dark enamel fascia set into a cherrywood frame.
    b.box({0,-.592f,-.855f},{.6f,.403f,.153f},darkWood,Wood);
    b.beam(axle-tilt*.075f,X*.544f,dialUp*.155f,tilt*.058f,mahogany,Wood);
    b.beam(axle-tilt*.003f,X*.532f,dialUp*.144f,tilt*.013f,enamel,Paint);
    for(float h:{-.152f,.15f}){
        V p=axle+dialUp*h;
        b.rod(p-X*.544f,p+X*.544f,.011f,bronze);
        b.rod(p-X*.544f+up*.011f,p+X*.544f+up*.011f,.003f,gilt);
        for(int i=-7;i<=7;++i)b.jewel(p+tilt*.012f+X*(.072f*i),.005f,gilt,Metal,6);
    }
    // Raised destination cartouche and three illuminated stamps.
    V name{0,-.132f,-.748f};
    b.box(name,{.162f,.046f,.023f},bronze,Metal);
    b.box(name+Z*.023f,{.155f,.041f,.002f},enamel*.55f,Paint);
    for(float d:{-1.f,1.f}){
        for(int k=0;k<3;k++)b.box(name+V{d*(.228f-.013f*k),.008f-.013f*k,.009f},{.071f-.013f*k,.0036f,.004f},gilt,Metal);
        b.jewel(name+V{d*.145f,0,.024f},.008f,gilt);
        dial(b,side(dialPos,d),.072f);
        // Executive armrests and wood capping around the lever well.
        V q{d*.321f,-.435f,-.408f};
        b.box(q,{.118f,.143f,.169f},darkWood,Wood);
        b.box(q+up*.141f,{.124f,.014f,.175f},bronze,Metal);
        b.box(q+up*.151f,{.117f,.008f,.167f},enamel,Paint);
        for(float x:{-.098f,.098f})for(float z:{-.153f,.153f})b.jewel(q+V{x,.16f,z},.006f,gilt);
        for(int i=0;i<5;++i){
            float h=.066f+.034f*i;
            V v{d*(.369f+i*.032f),-.477f,-.664f};
            b.rod(v,v+up*h,.01f,bronze);
            b.tube(v+up*h,v+up*h+Z*.067f,.01f,.009f,gilt,Metal);
        }
    }
    b.tube(wheel-Z*.253f,wheel,.065f,.033f,bronze,Metal,28);
    b.tube(lever-up*.09f,lever-up*.062f,.056f,.037f,black,Paint,24);
    for(V q:{modeKnob,nextKnob}){
        b.tube(q-up*.114f,q-up*.087f,.042f,.024f,bronze,Metal,20);
        b.rod(q-up*.09f,q-up*.018f,.015f,mahogany,Wood);
        b.tube(q-up*.031f,q-up*.013f,.022f,.034f,gilt,Metal,20);
    }
    // Hanging brass compass.
    b.rod({0,.875f,-1.138f},{0,1.238f,-1.138f},.009f,bronze);
    b.ring({0,.8f,-1.138f},X,up,.118f,.009f,gilt);
    b.rod({0,.8f,-1.152f},{0,.8f,-1.138f},.114f,enamel,Paint,40);
    for(int i=0;i<16;i++){
        V p{0,.8f,-1.137f};
        V d=radial(tau*i/16);
        V e=cross(d,Z)*.009f;
        mesh.face(p-e,p+e,p+d*(i%4?.066f:.099f),i%2?bronze:bone,Metal);
    }
}

void instruments(Batch& mesh,Batch& motes,const Scene& s){
    Workshop b{mesh};
    float turn=s.steer*3.8f+tau/16;
    auto active=[&](Handle h){
        for(auto& g:s.grips)if(g.hover==h||g.held==h)return true;
        return false;
    };
    for(float d:{-1.f,1.f}){
        V p=side(lanternPos,d);
        motes.glow(p+Z*.076f,.68f,lamp,.39f);
        needle(b,side(dialPos,d),d<0?-2.35f+4.7f*(s.ship.y+31)/68:-2.35f+4.7f*s.speed/5.5f);
        // Wing-mounted feathered propellers.
        V ctr{1.9f*d,-.3f,-1.45f};
        b.rod({d,-.415f,-1.2f},ctr,.064f,enamel,Paint);
        b.rod(ctr,ctr+Z*.18f,.07f,bronze);
        b.jewel(ctr+Z*.203f,.093f,gilt);
        for(int i=0;i<3;++i){
            V a=radial(i*tau/3+s.prop*d);
            b.beam(ctr+Z*.17f+a*.306f,a*.253f,cross(a,Z)*.038f+Z*.023f,Z*.018f,mahogany,Wood);
            b.jewel(ctr+Z*.174f+a*.57f,.038f,bronze);
        }
    }
    // Eight turned grips, twin rim inlays and concentric boss.
    b.ring(wheel,X,up,.122f,.013f,mahogany,Wood,56,8);
    for(float r:{.116f,.127f})b.ring(wheel+Z*.012f,X,up,r,.002f,gilt,Metal,56,4);
    for(int i=0;i<8;++i){
        V d=radial(i*tau/8-turn);
        auto p=[&](float q){return wheel+d*q;};
        b.tube(p(.036f),p(.117f),.0086f,.0053f,bronze,Metal,8);
        b.tube(p(.103f),p(.137f),.006f,.012f,gilt,Metal,8);
        b.tube(p(.137f),p(.158f),.008f,.012f,mahogany,Wood,10);
        b.jewel(p(.16f),.012f,mahogany,Wood);
        b.jewel(p(.17f),.005f,gilt);
        b.jewel(p(.122f)+Z*.013f,.0045f,bronze,Metal,6);
    }
    b.rod(wheel-Z*.018f,wheel+Z*.021f,.041f,bronze,Metal,24);
    b.rod(wheel+Z*.021f,wheel+Z*.023f,.031f,enamel,Paint,24);
    b.ring(wheel+Z*.023f,X,up,.035f,.0021f,gilt,Metal,24,4);
    // The central pointer always indicates the selected port.
    float heading=delta(bearing(ports[s.port]-s.ship),s.yaw);
    V tip=radial(heading),p=wheel+Z*.025f,e=cross(tip,Z)*.009f;
    mesh.face(p-e,p+e,p+tip*.027f,jade,Light);
    mesh.face(p-e,p+e,p-tip*.021f,bronze,Metal);
    b.jewel(p,.004f,gilt);
    if(active(Rudder))motes.glow(p+Z*.01f,.138f,jade,.32f);
    V lift=lever+V{0,.016f*s.lift,.009f*s.lift};
    b.rod(lever-up*.077f,lift,.009f,gilt);
    b.jewel(lift,.025f,bronze,Metal,16);
    b.ring(lift,X,Z,.025f,.003f,active(Elevation)?jade:gilt,Light,16,4);
    b.jewel(lift+up*.021f,.008f,tile);
    for(V q:{modeKnob,nextKnob}){
        bool mode=q.x==modeKnob.x;
        V ink=mode?s.automatic?jade:tile:lamp;
        bool on=active(mode?Cruise:Route);
        b.tube(q-up*.017f,q,.034f,.029f,bronze,Metal,20);
        b.rod(q,q+up*.003f,.024f,ink,Light,20);
        b.ring(q,X,Z,.028f,.0028f,on?jade:gilt,Metal,20,4);
        motes.glow(q+up*.007f,.096f,ink,on?.5f:.146f);
    }
    for(int i=0;i<(s.unlocked?4:3);i++){
        V v{(i-(s.unlocked?1.5f:1.f))*.027f,-.155f,-.722f};
        bool seen=s.visited&(1<<i);
        b.jewel(v,.005f,i==s.port?lamp:seen?jade:bronze,(seen||i==s.port)?Light:Metal);
        if(i==s.port)motes.glow(v+Z*.007f,.042f,lamp,.64f);
    }
    V compass{0,.8f,-1.132f};
    V d=radial(-s.yaw);
    b.tube(compass-d*.071f,compass+d*.096f,.009f,.001f,tile,Light,7);
    b.jewel(compass,.015f,gilt);
}
