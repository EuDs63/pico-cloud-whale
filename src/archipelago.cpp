#include "workshop.h"
namespace {
constexpr V basalt{.225f,.159f,.218f},granite{.41f,.33f,.344f},stucco{.894f,.686f,.46f},
    scarlet{.76f,.208f,.118f},lemon{1,.594f,.144f},ivy{.265f,.47f,.231f};
constexpr V accent[]={scarlet,enamel,{.414f,.244f,.475f}};
constexpr V foliage[]={lemon,leaf,{.91f,.324f,.388f}};
void mesa(Workshop& b,V p,float r,int seed,int n){
    // Irregular basalt columns with strata at the grass line and long suspended roots.
    auto h=[seed](unsigned i){return hash(i+33*seed);};
    b.tube(p-up*r*1.59f,p-up*.24f,.05f,.91f*r,basalt,Flat,n);
    b.tube(p-up*.25f,p,.922f*r,.91f*r,ivy,Flat,n);
    for(int j=0;j<n;++j){
        V d=lateral(j*tau/n);
        V v=p+d*((.74f+.16f*h(j))*r);
        float w=r*(.11f+.19f*h(j+38));
        float y=r*(.52f+.91f*h(j+18));
        float top=r*(h(j+47)-.58f)*.087f;
        V m=v+up*top;
        V stone=mix(basalt,granite,h(j+27));
        b.tube(m-up*y-d*w*1.4f,m-up*y*.24f,.002f,w,stone*.76f,Flat,5);
        b.tube(m-up*y*.245f,m-up*.22f,w,w*.88f,stone,Flat,5);
        b.tube(m-up*.26f,m,w*.9f,w*.84f,mix(ivy,leaf,h(j+59)),Flat,6);
        if(j%3==0)b.tube(v-up*y+d*1.1f,v-up*(y+.17f*r),.061f*r,.03f,stone,Flat,5);
        if(j%5==0){
            V end=m+d*w*.83f;
            b.tube(end-up*(r*2.08f),end,.04f*r,.066f*r,{.402f,.842f,.932f},Waterfall,6);
        }
    }
}
void cottage(Workshop& b,V o,float h,float a,V roof){
    V x=lateral(a),z=heading(a);
    b.beam(o+up*h*.5f,x*.74f,up*h*.5f,z*.68f,stucco);
    b.beam(o+up*h,x*.79f,up*.088f,z*.72f,mahogany,Wood);
    b.tube(o+up*h,o+up*(h+1.29f),1.31f,.12f,roof,Flat,4);
    b.rod(o+up*(h+1.26f),o+up*(h+1.65f),.064f,bronze,Metal,5);
    for(float side:{-.344f,.344f}){
        for(int k=0;k<4;k++){
            V d=(k%2?x:z)*(k<2?1.f:-1.f);
            V r=k%2?z:x;
            for(float y=h-.513f;y>.25f;y-=1.28f){
                V p=o+d*(k%2?.755f:.696f)+r*side+up*y;
                b.slab(p,r*.183f,up*.289f,d,mahogany,Wood);
                b.slab(p+d*.014f,r*.126f,up*.219f,d,lamp,Light);
            }
        }
    }
}
void pine(Workshop& b,V p,float h,V tint){
    b.rod(p,p+up*h*.59f,.053f,darkWood,Wood,5);
    for(int i=0;i<3;++i)b.tube(p+up*(.16f+.198f*i)*h,p+up*(.672f+.174f*i)*h,
        (.236f-.032f*i)*h,0,tint*(.738f+.184f*i),Flat,7);
}
void balloon(Workshop& b,V p,float r,V tint){
    // Alternating silk gores and a wicker gondola.
    for(int j=0;j<12;j++){
        unsigned off=b.b.start();
        for(int i=0;i<=9;++i){
            float a=(i/9.f-.5f)*tau*.5f;
            for(int k=0;k<=2;++k){
                V v=lateral((j+.5f*k)*tau/12);
                V pos=p+up*(1.27f*sinf(a)*r)+v*(r*cosf(a)*(1+.19f*sinf(a))*(k==1?1.01f:.97f));
                b.b.data.push_back({pos,unit(v*cosf(a)+up*sinf(a)),j%2?tint:bone,Flat,0,0,1});
            }
        }
        b.b.grid(off,2,9);
    }
    b.tube(p-up*(1.75f*r),p-up*(1.53f*r),r*.19f,r*.227f,mahogany,Wood,8);
    b.jewel(p-up*1.28f*r,r*.155f,lamp,Light,6);
    for(int i=0;i<4;i++){
        V d=lateral(i*tau/4);
        b.rod(p+d*(.39f*r)-up*r,p+d*(.192f*r)-up*(1.54f*r),r*.012f,bronze,Metal,4);
    }
}
void tower(Workshop& b,V p,int type){
    V trim=accent[type];
    for(int i=0;i<6;i++){
        V a=p+up*(i*1.5f);
        b.tube(a,a+up*1.5f,2.21f-.116f*i,2.094f-.116f*i,i%2?trim:bone,Paint,20);
        for(int j=0;j<4;j++){
            V d=lateral(j*tau/4);
            V v=a+up*.83f+d*(2.142f-.116f*i);
            b.beam(v,cross(d,up)*.16f,up*.338f,d*.039f,enamel);
            b.beam(v+d*.045f,cross(d,up)*.115f,up*.24f,d*.021f,lamp,Light);
        }
    }
    V base=p+up*9;
    b.tube(base,base+up*.44f,1.54f,3.05f,bronze,Metal,32);
    b.rod(base+up*.44f,base+up*.56f,3.05f,mahogany,Wood,32);
    V deck=base+up*.56f;
    // Open lantern room, with the viewer inside the very same structure on docking.
    for(int i=0;i<28;++i){
        V d=lateral(tau*i/28);
        V a=deck+d*2.92f;
        b.rod(a,a+up*.99f,.03f,bronze,Metal,6);
        b.jewel(a+up*1.01f,.057f,gilt,Metal,6);
        if(i%7==0)b.lantern(a+up*1.29f,.129f);
        if(i%4==0){
            V q=deck+d*2.68f;
            b.rod(q,q+up*2.78f,.077f,trim,Paint,10);
            b.tube(q+up*2.3f,q+up*2.8f,.081f,.22f,bronze,Metal,8);
            b.tube(q,q+up*.43f,.18f,.081f,gilt,Metal,8);
            b.rod(q-up*.15f,base-up*.89f+d*1.55f,.082f,bronze,Metal,7);
        }
    }
    for(float h:{.21f,.51f,.99f})b.ring(deck+up*h,X,Z,2.92f,.032f,gilt,Metal,32,5);
    for(float r:{.42f,.58f,1.67f,1.81f,2.41f})b.ring(deck+up*.004f,X,Z,r,.014f,bronze,Metal,32,4);
    for(int i=0;i<16;++i){
        V d=lateral(i*tau/16);
        V l=cross(d,up)*.107f;
        V v=deck+d*.62f+up*.011f;
        b.b.face(v-l,v+l,v+d*(i%2?.64f:1.02f),i%2?bone:gilt,Metal);
    }
    b.rod(deck+up*2.76f,deck+up*2.97f,3.03f,mahogany,Wood,32);
    V lampBase=deck+up*2.97f;
    b.tube(lampBase,lampBase+up*.58f,3.01f,1.27f,trim,Paint,32);
    b.lantern(lampBase+up*1.81f,1.12f);
    V top=lampBase+up*3.72f;
    b.tube(top,top+up*(type==2?3.62f:1.88f),1.41f,.014f,trim,Paint,24);
    b.ring(top,X,Z,1.43f,.091f,gilt,Metal,24,4);
    b.rod(top,top+up*4.5f,.044f,bronze,Metal,6);
    b.b.face(top+up*4.52f,top+up*3.73f,top+up*4.09f+X*2.13f,scarlet);
}
}
void islands(Batch& mesh){
    Workshop b{mesh};
    for(int k=0;k<3;++k){
        V p=ports[k];
        mesa(b,p,11.25f,k+5,24);
        tower(b,p,k);
        for(int i=0;i<24;++i){
            float a=tau*i/24+.35f*k;
            V d=lateral(a);
            V q=p+d*(5.8f+hash(i+14)*3.32f);
            if(i%4==0||(k==2&&i%4==1)){
                cottage(b,q,1.74f+hash(i+19*k)*(k==2?4.46f:1.42f),a-tau*.25f,accent[k]);
            }else pine(b,q,1.34f+hash(i+k+16)*3.52f,i%3==0?leaf:foliage[k]);
        }
        // Three characteristic silhouettes: harbour windmill, cedar grove, clock.
        V mill=p+V{5,0,3};
        if(k!=1){
            float h=k?7.38f:5.13f;
            b.tube(mill,mill+up*h,1.18f,.86f,stucco,Flat,12);
            b.tube(mill+up*h,mill+up*(h+2.62f),1.22f,0,accent[k],Flat,12);
            if(k==2){
                for(float d:{-1.f,1.f}){
                    V a=mill+up*(h-1.42f)+X*d;
                    b.rod(a-X*.08f*d,a,.74f,lamp,Light,20);
                    b.ring(a,Z,up,.75f,.067f,bronze,Metal,20,4);
                    b.rod(a,a+up*.55f,.04f,black,Flat,5);
                    b.rod(a,a+Z*.35f,.041f,black,Flat,5);
                }
            }
        }
        mesh.bound(p,30);
    }
    for(int k=0;k<19;++k){
        V p=V{25,0,-55}+lateral(tau*k/19)*(232+hash(k+94)*37)+up*(-9+43*hash(k+15));
        float r=6.2f+hash(k+859)*12;
        mesa(b,p,r,k+11,9);
        for(int i=0;i<5;i++){
            V q=p+lateral(i*tau/5)*r*.53f;
            if(i%2)cottage(b,q,hash(i+k+91)*10+4,i,accent[k%3]);
            else pine(b,q,9+5*hash(i+k+70),foliage[k%3]);
        }
        mesh.bound(p,42);
    }
    // Cumulus build vertically in sunlit banks over the horizon. The centres
    // remain fixed in world space so the domes pass behind nearby landmarks.
    for(int k=0;k<28;++k){
        float a=k*tau/28;
        V c=V{25,-14,-55}+lateral(a)*(294+32*hash(k+499));
        float h=8+hash(k+81)*26;
        for(int i=-4;i<=4;i++){
            float r=(1.f-.14f*abs(i))*h*(.56f+hash(k*9+i+781)*.68f);
            V p=c+lateral(a+tau/4)*(i*11.f)+lateral(a)*(17*hash(k+i*7+352)-10)+up*r*.16f;
            b.ball(p,{r*1.44f,r,r*1.49f},bone,Cloud,8,5);
        }
        mesh.bound(c,97);
    }
    for(int k=0;k<14;++k){
        V p=V{28,0,-55}+lateral(tau*k/14)*(113+hash(k+49)*63)+up*(48+hash(k+106)*23);
        balloon(b,p,3.2f+2.31f*hash(k+16),accent[k%3]);
        mesh.bound(p,14);
    }
}
void weather(Batch& mesh,Batch& motes,const Scene& s){
    Workshop b{mesh};
    for(V p:ports){
        if(p.y<-25&&!s.unlocked)continue;
        V v=p+up*14.34f;
        V d=unit(s.camera()-v);
        float beam=.5f+.5f*std::max(0.f,dot(lateral(.68f*s.time),d));
        motes.glow(v+d*1.45f,10.f*beam,lamp,.98f*beam);
        for(int j=0;j<4;j++)motes.glow(p+up*10.85f+lateral(j*tau/4)*2.92f+d*.19f,1.38f,lamp,.64f);
    }
    V hub=ports[0]+V{5,4.36f,4.2f};
    for(int i=0;i<4;++i){
        V d=radial(.37f*s.time+i*tau/4);
        V e=cross(d,Z);
        b.rod(hub,hub+d*3.41f,.064f,mahogany,Wood,6);
        b.beam(hub+d*2.24f+e*.29f,d*1.12f,e*.28f,Z*.031f,bone);
    }
    b.jewel(hub,.24f,gilt);
    // Fine rain slants past the bridge. The brief glow behind the bank
    // precedes the rolling thunder, which arrives on a separate audio cue.
    if(s.haze>.02f){
        V breeze=lateral(s.course());
        for(int k=0;k<int(s.haze*360);k++){
            float v=fmodf(19.f*hash(k+1853)+s.time*(5.f+hash(k+889)*3.f),12.f);
            V a=s.inFront(17.f*hash(k+877)-8.5f+v*.133f,6-v,1.72f+hash(k+758)*8);
            mesh.face(a-breeze*.0038f,a+breeze*.0038f,a-up*.155f+breeze*.028f,{.668f,.723f,.827f},Light);
        }
        float flash=s.haze*powf(std::max(.0f,sinf(s.time*1.41f)),27.f);
        if(flash>.08f){
            V q=s.inFront(-31,36,82);
            motes.glow(q,93.f,{.53f,.594f,1},.52f*flash);
            for(int k=0;k<18;++k){
                V a=q+breeze*(4.1f*hash(k+85)-1.76f)-up*1.76f;
                mesh.face(q-breeze*.083f,q+breeze*.083f,a,{.773f,.784f,1},Light);
                q=a;
            }
        }
    }
    // Sparrows in the updraft and drifting flecks of pollen.
    for(int j=0;j<18;j++){
        V p=s.inFront(31*sinf(.115f*s.time+j*.12f),3+1.6f*sinf(j*1.5f+s.time*.46f),24+12*hash(j));
        for(float e:{-1.f,1.f}){
            V wing=p+X*.44f*e+up*(.22f*sinf(4.27f*s.time+j));
            mesh.face(p+Z*.12f,p-Z*.12f,wing,basalt);
        }
    }
    for(int j=0;j<216;j++){
        float t=hash(j+69)*tau+s.time*.07f;
        V p=s.camera()+V{sinf(t)*13,hash(j+665)*10-5+.25f*sinf(t*11),cosf(t)*14}*(.26f+hash(j+132));
        motes.glow(p,.023f+hash(j+64)*.065f,lamp,.64f,1);
    }
}
void moonport(Batch& mesh){
    Workshop b{mesh};
    V p=ports[3];
    mesa(b,p,12.12f,221,24);
    tower(b,p,1);
    // The submerged observatory. Nested brass orbits encircle its lamp room.
    V halo=p+up*12.4f;
    for(int i=0;i<3;i++){
        V axis=lateral(i*tau/3+.46f);
        b.ring(halo,axis,up,5.14f+i*.68f,.083f,gilt,Metal,48,5);
        for(int k=0;k<10;k++){
            V orb=halo+round(axis,up,tau*k/10)*(5.14f+i*.68f);
            b.jewel(orb,.154f,i%2?jade:lamp,Light,6);
        }
    }
    for(int k=0;k<18;++k){
        float a=tau*k/18;
        V base=p+lateral(a)*9.34f;
        float h=2.73f+hash(k+66)*4.13f;
        cottage(b,base,h,a-tau*.25f,enamel);
        V roof=base+up*(h+1.38f);
        b.jewel(roof,.262f,jade,Light,7);
        if(k%2==0)b.tube(base+heading(a)*1.09f,base+heading(a)*1.09f+up*(h+2.441f),.364f,0,bronze,Metal,7);
    }
}
