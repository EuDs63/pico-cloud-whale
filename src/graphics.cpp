#include "fauna.h"
#include "light.h"
#include <GLES3/gl3.h>
#include <android/log.h>
#include <stdexcept>
#include <string>
#include "lettering.h"
#include "workshop.h"

namespace {

GLuint link(const char* vs,const char* fs){
    GLuint program=glCreateProgram();
    for(GLenum stage:{GL_VERTEX_SHADER,GL_FRAGMENT_SHADER}){
        GLuint shader=glCreateShader(stage);
        glShaderSource(shader,1,stage==GL_VERTEX_SHADER?&vs:&fs,nullptr);
        glCompileShader(shader);
        GLint ok=0;
        glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char msg[2048]{};
            glGetShaderInfoLog(shader,sizeof(msg),nullptr,msg);
            __android_log_print(ANDROID_LOG_ERROR,"CloudWhale","Shader %s",msg);
            throw std::runtime_error("shader failed");
        }
        glAttachShader(program,shader);
        glDeleteShader(shader);
    }
    glLinkProgram(program);
    GLint ok=0;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok){
        char msg[2048]{};
        glGetProgramInfoLog(program,sizeof(msg),nullptr,msg);
        __android_log_print(ANDROID_LOG_ERROR,"CloudWhale","Link %s",msg);
        throw std::runtime_error("link failed");
    }
    return program;
}
float noise(float x,float y,int n){
    x*=n;y*=n;
    int i=int(floorf(x)),j=int(floorf(y));
    auto get=[&](int a,int b){return hash(((i+a)&(n-1))+((j+b)&(n-1))*97+913);};
    float a=ease(x-i),b=ease(y-j);
    return (get(0,0)*(1-a)+get(1,0)*a)*(1-b)+(get(0,1)*(1-a)+get(1,1)*a)*b;
}
GLuint noiseMap(){
    constexpr int res=256;
    std::vector<unsigned char> map(res*res*4);
    for(int y=0;y<res;++y)for(int x=0;x<res;++x){
        int i=4*(y*res+x);
        float u=float(x)/res,v=float(y)/res;
        map[i]=uint8_t(255*hash(y*256+x));
        map[i+1]=uint8_t(255*hash(((y+71)&255)*256+((x+37)&255)));
        map[i+2]=uint8_t(255*(.58f*noise(u,v,16)+.27f*noise(u,v,32)+.15f*noise(v,u,64)));
        map[i+3]=255;
    }
    GLuint name=0;
    glGenTextures(1,&name);
    glBindTexture(GL_TEXTURE_2D,name);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,res,res,0,GL_RGBA,GL_UNSIGNED_BYTE,map.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    return name;
}
struct Stream : Batch {
    GLuint vao=0,vbo=0,ibo=0;
    void open(){
        glGenVertexArrays(1,&vao);
        glGenBuffers(1,&vbo);
        glGenBuffers(1,&ibo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        for(int i=0;i<4;++i){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==3?4:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
                reinterpret_cast<void*>(i*sizeof(V)));
        }
        glBindVertexArray(0);
    }
    void upload(){
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,data.size()*sizeof(Vertex),data.data(),GL_STREAM_DRAW);
        if(ids.size())glBufferData(GL_ELEMENT_ARRAY_BUFFER,ids.size()*sizeof(unsigned),ids.data(),GL_STREAM_DRAW);
        glBindVertexArray(0);
    }
    void draw()const{
        if(data.empty())return;
        glBindVertexArray(vao);
        if(ids.size())glDrawElements(GL_TRIANGLES,GLsizei(ids.size()),GL_UNSIGNED_INT,nullptr);
        else glDrawArrays(GL_POINTS,0,GLsizei(data.size()));
    }
    // Cull whole islands and cloud banks before vertex processing. Merge
    // adjacent visible index ranges to limit driver overhead.
    void drawCulled(const float* vp,V offset,V right,V back)const{
        glBindVertexArray(vao);
        unsigned start=0,end=0;
        auto flush=[&](){
            if(end>start)glDrawElements(GL_TRIANGLES,GLsizei(end-start),GL_UNSIGNED_INT,
                reinterpret_cast<const void*>(start*sizeof(unsigned)));
        };
        V plane[4];float scale[4],dist[4];
        for(int i=0;i<4;i++){
            int j=i/2;
            float f=i%2?1.f:-1.f;
            plane[i]={vp[3]+f*vp[j],vp[7]+f*vp[j+4],vp[11]+f*vp[j+8]};
            scale[i]=plane[i].len();dist[i]=vp[15]+f*vp[j+12];
        }
        for(auto range:ranges){
            V p=offset+right*range.p.x+up*range.p.y+back*range.p.z;
            bool visible=true;
            for(int i=0;i<4;i++)if(dot(plane[i],p)+dist[i]<-range.r*scale[i])visible=false;
            if(!visible){flush();start=range.end;}
            end=range.end;
        }
        flush();
    }
    void close(){
        glDeleteBuffers(1,&vbo);
        glDeleteBuffers(1,&ibo);
        glDeleteVertexArrays(1,&vao);
        reset();ranges.clear();
    }
} sky,whale,land,secret,cabin,armature,controls,motes,gleam;
Stream* streams[]={&sky,&whale,&land,&secret,&cabin,&armature,&controls,&motes,&gleam};
GLuint backdrop,skin,halo,texture,resolve,letters,font;
struct SkyTarget {
    GLuint buffer=0,map=0;
    int width=0,height=0;
    void open(int w,int h){
        if(buffer && w==width && h==height)return;
        close();
        width=w;height=h;
        glGenTextures(1,&map);
        glBindTexture(GL_TEXTURE_2D,map);
        glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,w,h);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&buffer);
        glBindFramebuffer(GL_FRAMEBUFFER,buffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,map,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("sky framebuffer");
    }
    void close(){
        glDeleteFramebuffers(1,&buffer);glDeleteTextures(1,&map);
        buffer=0;map=0;
    }
} low;
}
namespace {
void vec(GLuint program,const char* name,V p){
    glUniform3f(glGetUniformLocation(program,name),p.x,p.y,p.z);
}
void matrix3(GLuint program,const char* name,V a,V b,V c){
    V m[]={a,b,c};
    glUniformMatrix3fv(glGetUniformLocation(program,name),1,GL_FALSE,&m[0].x);
}
void write(const Scene& s,const float* vp){
    glUseProgram(letters);
    glUniformMatrix4fv(glGetUniformLocation(letters,"vp"),1,GL_FALSE,vp);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D,font);
    auto row=[&](V p,int line,float width,V ink,float alpha,float shade=0.f,float half=.418f,V rise=up){
        vec(letters,"centre",s.anchor(p));
        vec(letters,"axis",s.right*width);
        vec(letters,"rise",(s.forward*(-rise.z)+up*rise.y)*(width*96/1024));
        glUniform4f(glGetUniformLocation(letters,"ink"),ink.x,ink.y,ink.z,alpha);
        glUniform3f(glGetUniformLocation(letters,"settings"),float(line),shade,half);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    };
    if(!s.ashore){
        row({0,-.118f,-.721f},s.port==3?24:8+s.port,.512f,bone,1);
        row(lever+V{0,.078f,.017f},28,.266f,bone,.93f,.83f,.118f);
        for(float d:{-1.f,1.f})row({.202f*d,-.245f,-.621f},d<0?29:30,.242f,black,.96f,0,.4f,{0,.93f,-.366f});
        row(modeKnob+V{0,.029f,.013f},s.automatic?11:s.speed>.5f?13:12,.287f,bone,.98f,.89f,.118f);
        row(nextKnob+V{0,.032f,.014f},16,.287f,bone,.98f,.89f,.118f);
        if(s.time<5.f)row({0,.423f,-1.093f},0,1.25f,bone,ease((5-s.time)*.91f),.915f,.241f);
    }
    if(s.caption>=0){
        bool route=s.caption>=18&&s.caption<=20;
        float a=route?.74f:1.f;
        if(route&&s.time>25&&s.since>5&&s.pulse<.001f)a=0;
        if(a>0)row({0,s.ashore?-.356f:-.069f,-1.13f},s.caption,.732f,bone,a,.874f,route?.244f:.468f);
    }
}
}
void initGraphics(void*){
    backdrop=link(skyVS,skyFS);
    skin=link(modelVS,modelFS);
    halo=link(modelVS,moteFS);
    letters=link(lineVS,lineFS);
    resolve=link(R"(#version 300 es
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    gl_Position=vec4(uv*2.-1.,.5,1.);
}
)",R"(#version 300 es
precision mediump float;
in vec2 uv;
uniform sampler2D background;
uniform float blackout;
out vec4 color;
void main(){
    color=blackout>0.?vec4(.025,.031,.047,blackout):texture(background,uv);
}
)");
    texture=noiseMap();
    std::vector<unsigned char> atlas;
    for(auto v:lettering)atlas.insert(atlas.end(),v>>8,v&255);
    if(atlas.size()!=1024*96*32)throw std::runtime_error("font size");
    glGenTextures(1,&font);
    glBindTexture(GL_TEXTURE_2D,font);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,1024,96*32,0,GL_RED,GL_UNSIGNED_BYTE,atlas.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    for(auto p:streams)p->open();
    for(int i=0;i<8;++i)sky.data.push_back({{i&1?1.f:-1.f,i&2?1.f:-1.f,i&4?1.f:-1.f},{},{},0,0,0,1});
    for(int k=0;k<3;k++){
        int dx=1<<((k+1)%3),dy=1<<((k+2)%3);
        for(int b:{0,1<<k})sky.quad(b,b+dx,b+dy,b+dx+dy);
    }
    islands(land);
    moonport(secret);
    gondola(cabin);
    for(auto p:{&sky,&land,&secret,&cabin})p->upload();
}
void prepare(const Scene& s){
    if(!s.ready)return;
    for(auto p:{&whale,&armature,&controls,&motes,&gleam})p->reset();
    leviathan(s,whale,motes);
    weather(armature,motes,s);
    if(!s.ashore)instruments(controls,gleam,s);
    for(auto p:{&whale,&armature,&controls,&motes,&gleam})p->upload();
}
void render(const Scene& s,const float* vp,V eye){
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    glClearColor(0,0,0,1);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(!s.ready)return;
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,texture);
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT,viewport);
    V sun=unit({.111f,.151f,-1});
    V R=lateral(s.course()),B=heading(s.course())*-1;
    V x=s.right*R.x-s.forward*B.x,z=s.right*R.z-s.forward*B.z;
    auto tracked=[&](V p){return x*p.x+up*p.y+z*p.z;};
    auto clockandpose=[&](GLuint prog){
        glUseProgram(prog);
        glUniformMatrix4fv(glGetUniformLocation(prog,"vp"),1,GL_FALSE,vp);
        vec(prog,"eye",eye);
        glUniform4f(glGetUniformLocation(prog,"clockset"),s.time,s.night,s.haze,s.camera().y);
    };
    auto atmosphere=[&](){
        clockandpose(backdrop);
        vec(backdrop,"sun",sun);
        V d=eye-s.origin;
        vec(backdrop,"camera",s.camera()+V{dot(x,d),d.y,dot(z,d)});
        matrix3(backdrop,"world",{x.x,0,z.x},up,{x.z,0,z.z});
        sky.draw();
    };
    // Clouds are diffuse. Render them at reduced resolution, preserving
    // per-eye projection and full-resolution surfaces and lettering.
    if(viewport[3]>1200){
        GLint original;
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&original);
        low.open(viewport[2]/4,viewport[3]/4);
        glBindFramebuffer(GL_FRAMEBUFFER,low.buffer);
        glBindTexture(GL_TEXTURE_2D,texture);
        glViewport(0,0,low.width,low.height);
        atmosphere();
        glBindFramebuffer(GL_FRAMEBUFFER,original);
        glViewport(viewport[0],viewport[1],viewport[2],viewport[3]);
        glUseProgram(resolve);
        glUniform1f(glGetUniformLocation(resolve,"blackout"),0);
        glBindTexture(GL_TEXTURE_2D,low.map);
        glBindVertexArray(0);
        glDrawArrays(GL_TRIANGLES,0,3);
        glBindTexture(GL_TEXTURE_2D,texture);
    }else atmosphere();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    auto model=[&](GLuint program,bool room,V shift=V{},float scale=1){
        clockandpose(program);
        vec(program,"sun",tracked(sun));
        glUniform1f(glGetUniformLocation(program,"pointScale"),viewport[3]*.638f);
        matrix3(program,"basis",room?s.right:x*scale,up*scale,room?s.forward*-1:z*scale);
        vec(program,"offset",room?s.origin:s.origin+tracked(shift-s.camera()));
    };
    drawHands(s,vp,eye);
    if(!s.ashore){
        model(skin,true);controls.draw();cabin.draw();
    }
    model(skin,false);armature.draw();whale.draw();
    land.drawCulled(vp,s.origin-tracked(s.camera()),x,z);
    if(s.unlocked)secret.draw();
    for(int i=0;i<(s.visited==15?4:2);++i){
        float scale=.51f+hash(i+41)*.37f;
        V p=s.inFront(14+16*sinf(.073f*s.time+i*3.66f),10+i*4+4*cosf(.11f*s.time+i),32+i*7);
        for(V port:ports)if(s.unlocked||port.y>-20){
            float clear=1-ease((horizontal(p-lateral(s.course())*5-port)-16)/16);
            p.y+=clear*std::max(0.f,port.y+23-p.y);
        }
        model(skin,false,p-s.whalebody()*scale,scale);
        whale.draw();
    }
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    model(halo,false);motes.draw();
    if(!s.ashore){model(halo,true);gleam.draw();}
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    write(s,vp);
    if(s.fade>0){
        glDisable(GL_DEPTH_TEST);
        glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(resolve);
        glUniform1f(glGetUniformLocation(resolve,"blackout"),s.fade);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glBindVertexArray(0);
    glUseProgram(0);
}
void shutdownGraphics(){
    for(auto p:streams)p->close();
    low.close();
    for(auto id:{backdrop,skin,halo,resolve,letters})glDeleteProgram(id);
    glDeleteTextures(1,&texture);
    glDeleteTextures(1,&font);
}
