#pragma once
#include "fauna.h"
constexpr V bronze{.572f,.341f,.127f},gilt{.933f,.663f,.31f},mahogany{.418f,.176f,.083f},
    darkWood{.192f,.07f,.041f},enamel{.047f,.195f,.20f},leaf{.115f,.34f,.279f},
    black{.035f,.051f,.067f},bone{1,.883f,.649f},lamp{1,.752f,.397f},
    jade{.3f,1,.784f},tile{.733f,.216f,.111f},glass{.069f,.149f,.204f};
enum Finish{Whalebone,Flat,Metal,Wood,Light,Paint,Cloud,Waterfall};
inline V radial(float a){return X*sinf(a)+up*cosf(a);}
inline V round(V x,V y,float a){return x*cosf(a)+y*sinf(a);}
struct Workshop{
    Batch& b;
    void slab(V p,V x,V y,V normal,V color,float finish){
        unsigned k=b.start();
        for(V v:{p-x-y,p+x-y,p-x+y,p+x+y})
            b.data.push_back({v,normal,color,finish,0,0,1});
        b.quad(k,k+1,k+2,k+3);
    }
    void beam(V p,V x,V y,V z,V color,float finish=Flat){
        for(float v:{-1.f,1.f}){
            slab(p+x*v,y,z,unit(x)*v,color,finish);
            slab(p+y*v,x,z,unit(y)*v,color,finish);
            slab(p+z*v,x,y,unit(z)*v,color,finish);
        }
    }
    void box(V p,V size,V color,float finish=Flat){
        beam(p,X*size.x,up*size.y,Z*size.z,color,finish);
    }
    void tube(V a,V d,float r,float q,V c,float mat=Flat,int n=12,bool cap=true){
        V dir=unit(d-a),x=unit(cross(dir,fabsf(dir.y)<.93f?up:Z)),y=cross(dir,x);
        V bias=dir*((r-q)/std::max(.00001f,(d-a).len()));
        unsigned k=b.start();
        for(int i=0;i<=n;i++){
            V v=round(x,y,i*tau/n);
            b.data.push_back({a+v*r,unit(v+bias),c,mat,0,0,1});
            b.data.push_back({d+v*q,unit(v+bias),c,mat,0,1,1});
        }
        b.grid(k,1,n);
        if(cap)for(int e=0;e<2;++e){
            if((e==0?r:q)==0)continue;
            auto off=b.start();
            for(int j=0;j<n;++j)
                b.data.push_back({b.data[k+j*2+e].p,e?dir:dir*-1,c,mat,0,0,1});
            for(unsigned j=1;j+1<unsigned(n);++j)b.ids.insert(b.ids.end(),{off,off+j,off+j+1});
        }
    }
    void rod(V a,V d,float r,V c,float mat=Metal,int n=10){tube(a,d,r,r,c,mat,n);}
    void ball(V p,V dim,V c,float mat=Flat,int n=10,int h=6){
        unsigned start=b.start();
        for(int j=0;j<=h;j++){
            float t=(float(j)/h-.5f)*tau*.5f;
            for(int i=0;i<=n;++i){
                V v=lateral(tau*i/n)*cosf(t)+up*sinf(t);
                V norm=unit({v.x/dim.x,v.y/dim.y,v.z/dim.z});
                b.data.push_back({p+V{v.x*dim.x,v.y*dim.y,v.z*dim.z},norm,c,mat,0,0,1});
            }
        }
        b.grid(start,n,h);
    }
    void jewel(V p,float r,V c,float mat=Metal,int n=10){
        ball(p,{r,r,r},c,mat,n,n/2);
    }
    void ring(V p,V x,V y,float r,float w,V c,float mat=Metal,int n=40,int h=6,float extent=tau){
        unsigned k=b.start();
        V z=cross(x,y);
        for(int i=0;i<=n;++i){
            V d=round(x,y,extent*i/n);
            for(int j=0;j<=h;++j){
                V normal=round(d,z,tau*j/h);
                b.data.push_back({p+d*r+normal*w,normal,c,mat,0,0,1});
            }
        }
        b.grid(k,h,n);
    }
    void lantern(V p,float size){
        auto stem=[&](float h){return p+up*(size*h);};
        tube(stem(-1.5f),stem(-1.18f),size*.63f,size,bronze,Metal);
        tube(stem(-1.18f),stem(-1.05f),size,size,gilt,Metal);
        ball(p,V{.77f,1.28f,.77f}*size,lamp,Light);
        for(int i=0;i<6;i++){
            V d=lateral(i*tau/6)*(.86f*size);
            rod(stem(-1.16f)+d,stem(1.16f)+d,size*.047f,bronze,Metal,5);
        }
        tube(stem(1.13f),stem(1.82f),size*1.24f,.25f*size,bronze,Metal);
        ring(stem(1.15f),X,Z,1.24f*size,.083f*size,gilt,Metal,12,4);
        jewel(stem(1.85f),size*.23f,gilt);
    }
};
void gondola(Batch&);
void instruments(Batch&,Batch&,const Scene&);
void islands(Batch&);
void moonport(Batch&);
void weather(Batch&,Batch&,const Scene&);
