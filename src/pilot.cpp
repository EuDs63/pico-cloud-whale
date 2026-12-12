#include "scene.h"
V Scene::whalebody()const{
    // Drift out of the approach path when close to a tower.
    float d=range(port);
    float rise=ashore?1.f:1.f-ease((d-22)/20);
    V p=inFront(12*sinf(time*.077f)+1,2.95f+rise*6+1.54f*sinf(.24f*time),15+5*sinf(.11f*time+.7f));
    for(V site:ports)if(unlocked||site.y>-20){
        float clear=1-ease((horizontal(p-lateral(course())*7-site)-12)/18);
        p.y+=clear*std::max(0.f,site.y+22-p.y);
    }
    return p;
}
namespace {
float drive(float d){
    return std::copysign(ease((fabsf(d)-.018f)/.14f),d);
}
Handle nearest(V p){
    if((p-modeKnob).len()<.053f)return Cruise;
    if((p-nextKnob).len()<.053f)return Route;
    if((p-lever).len()<.114f)return Elevation;
    return Rudder;
}
void transition(Scene& s){
    s.changing=true;
    s.phase=0;
    s.speed=s.lift=s.steer=0;
    s.event=3;
}
}
void step(Scene& s,float dt,V head,V facing){
    s.head=head;s.facing=facing;
    if(dt<=0){
        for(auto& g:s.grips)g={};
        s.hold=0;s.latch=false;
        return;
    }
    dt=std::min(dt,.05f);
    if(!s.ready){
        V f{facing.x,0,facing.z};
        if(f.len()<.2f)return;
        s.origin=head;s.forward=unit(f);s.right=cross(s.forward,up);
        s.ready=true;
        for(auto& g:s.grips)g={};
    }
    s.time+=dt;s.since+=dt;s.event=0;
    s.prop+=dt*(.7f+s.speed*1.38f);
    s.night=ease(.43f-.83f*cosf((s.time-12)*tau/172));
    s.night=std::max(s.night,ease((-s.camera().y-8)/12));
    s.haze=ease((sinf((s.time-23)*tau/114)-.73f)*4.f);
    s.pulse=std::max(0.f,s.pulse-dt);
    int count=0;
    for(int i=0;i<2;++i){
        auto& h=s.hands[i];auto& g=s.grips[i];
        if(!h.active){g={};continue;}
        V a=h.joints[5],b=h.joints[10];
        g.tip=s.toCabin((a+b)*.5f);
        g.hover=nearest(g.tip);
        bool pinch=(a-b).len()<(g.pinched?.049f:.025f);
        if(pinch&&!g.pinched){
            g.anchor=g.tip;g.held=g.hover;
            if(!count&&!s.grips[1-i].pinched)s.startAuto=s.automatic;
        }
        if(!pinch)g.held=Free;
        g.pinched=pinch;count+=pinch;
    }
    if(!s.unlocked&&(s.ship.y<-12||s.visited==7)){
        s.unlocked=true;
        if(s.ship.y<-12)s.port=3;
        s.event=2;
    }
    int near=-1;
    for(int k=0;k<(s.unlocked?4:3);++k)if(s.range(k)<25)near=k;
    float move=0,yaw=0,lift=0;
    if(count==0)s.latch=false;
    if(count!=2)s.hold=0;
    if(count==2&&!s.changing){
        s.hold+=dt;
        for(auto& g:s.grips)g.held=Both;
        if(s.hold>.48f&&!s.latch){
            s.latch=true;s.event=1;s.since=0;
            if(s.ashore)transition(s);
            else if(near>=0&&!s.startAuto){s.port=near;transition(s);}
            else s.automatic=!s.startAuto;
        }
    }else if(!s.ashore&&!s.changing&&!s.latch){
        for(auto& g:s.grips)if(g.pinched){
            if(g.held==Cruise||g.held==Route){
                if(g.held==Cruise)s.automatic=!s.automatic;
                else {s.port=(s.port+1)%(s.unlocked?4:3);s.automatic=true;}
                s.latch=true;s.since=0;s.event=1;
            }else if(g.held!=Both){
                if(s.automatic){s.event=4;s.since=0;}
                s.automatic=false;
                V d=g.tip-g.anchor;
                lift=drive(d.y)*2.65f;
                if(g.held==Rudder){
                    yaw=drive(d.x)*.30f;
                    move=std::clamp(2.35f+drive(-d.z)*3.15f,0.f,5.5f);
                }
            }
        }
    }
    if(s.changing){
        float old=s.phase;
        s.phase+=dt/1.7f;
        s.fade=ease((.5f-fabsf(.5f-s.phase))*2.5f);
        if(old<.5f&&s.phase>=.5f){
            s.ashore=!s.ashore;
            s.moored=0;
            s.since=0;
            s.latch=count>0;
            if(s.ashore){
                s.visited|=1<<s.port;
                s.departYaw=bearing(ports[(s.port+1)%((s.unlocked||s.visited==7)?4:3)]-ports[s.port]);
            }else{
                s.yaw=s.departYaw;
                s.ship=ports[s.port]+heading(s.yaw)*21+up*5;
                s.port=(s.port+1)%(s.unlocked?4:3);
                s.automatic=true;
            }
        }
        if(s.phase>=1){s.changing=false;s.fade=0;}
    }else if(s.ashore){
        s.moored+=dt;
        if(s.moored>14.f)transition(s);
    }else{
        if(s.automatic){
            V goal=ports[s.port]-s.ship;
            float r=horizontal(goal);
            float course=bearing(goal);
            // Pick a tangent before intersecting another island's safety radius.
            for(int k=0;k<4;++k)if(k!=s.port){
                V d=ports[k]-s.ship;
                float ahead=dot(d,heading(course)),side=dot(d,lateral(course));
                if(ahead>0&&ahead<r&&fabsf(side)<20.5f)
                    course=bearing(d)-copysignf(asinf(std::min(1.f,20.5f/s.range(k))),side);
            }
            float diff=delta(course,s.yaw);
            yaw=std::clamp(diff*.65f,-.178f,.178f);
            move=(1-ease((fabsf(diff)-.18f)/1.15f))*std::min(4.1f,std::max(.0f,(r-19)*.40f));
            lift=std::clamp((goal.y+4)*.23f,-1.6f,1.6f);
            if(s.time<3.f)move=yaw=lift=0;
            if(r<21&&fabsf(goal.y+4)<2&&fabsf(diff)<.18f)transition(s);
        }
        if(!s.automatic&&near>=0)move=std::min(move,1.45f);
        s.speed+=(move-s.speed)*dt*(move>0?1.3f:3.35f);
        s.steer+=(yaw-s.steer)*dt*3.f;s.lift+=(lift-s.lift)*dt*2.f;
        s.yaw=delta(s.yaw+s.steer*dt,0);
        s.ship=s.ship+(heading(s.yaw)*s.speed+up*s.lift)*dt;
        for(V q:ports){
            V d=s.ship-q;d.y=0;
            if(d.len()<18)s.ship=s.ship+(d.len()>.0001f?unit(d):X)*(18-d.len());
        }
        V offset=s.ship-V{25,0,-55};offset.y=0;
        s.returning=offset.len()>185.f;
        if(offset.len()>190)s.ship=s.ship-unit(offset)*(offset.len()-190);
        s.ship.y=std::clamp(s.ship.y,-31.f,37.f);
    }
    s.caption=s.automatic?(s.time<8?1:s.time<14?3:s.time<19?4:s.range(s.port)<28?5:s.port==3?26:18+s.port):
        (s.returning?22:near>=0?21:count?2:6);
    if(!s.unlocked&&s.time>38&&s.time<46&&s.automatic)s.caption=27;
    if(s.automatic&&s.port==3&&s.ship.y<-5&&s.ship.y>-19)s.caption=31;
    if(s.ashore)s.caption=s.moored<4?(s.port==3?24:8+s.port):
        s.visited==15&&s.moored<9?23:s.visited==7&&s.moored<9?25:7;
    if(s.event)s.pulse=1;
    if(!s.event&&s.haze>.64f&&fmodf(s.time*1.41f-2.46f,tau)<dt*1.41f)s.event=5;
    V w=s.whalebody()-s.camera();
    V g=unit(V{facing.x,0,facing.z});
    V m=lateral(s.course())*dot(g,s.right)+heading(s.course())*dot(g,s.forward);
    mixFlight(s.speed/5.5f,dot(unit(w),cross(m,up)),sat((26-w.len())*.07f),s.night,s.event);
}
