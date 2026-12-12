#pragma once
const char* skyVS=R"(#version 300 es
layout(location=0)in vec3 p;
uniform mat4 vp;
uniform vec3 eye;
out vec3 ray;
void main(){
    gl_Position=vp*vec4(p+eye,1.);
    ray=p;
}
)";
const char* skyFS=R"(#version 300 es
precision highp float;
in vec3 ray;
uniform mat3 world;
uniform vec3 sun;
uniform vec3 camera;
uniform vec4 clockset;
uniform sampler2D atlas;
out vec4 color;
float noise3(vec3 p){
    vec3 i=floor(p),f=fract(p);
    f=f*f*(3.-2.*f);
    vec2 a=i.xz+i.y*vec2(37.,71.)+f.xz+.5;
    vec2 samplePair=textureLod(atlas,a/256.,0.).rg;
    return mix(samplePair.r,samplePair.g,f.y);
}
float weatherMap(vec2 p){
    return textureLod(atlas,p,0.).b;
}
float curtain(vec3 ray,float time,float phase){
    float a=ray.x+ray.z*.72;
    float w=.324+.087*sin(a*4.+time*.084+phase)+.031*cos(a*16.-time*.099);
    float b=ray.y-w-phase*.108;
    float stripe=.61+.16*sin(72.*a)+.22*sin(164.*a-time*.13);
    return stripe*smoothstep(-.031,.031,b)*exp(-max(0.,b)*10.);
}
void main(){
    float t=clockset.x;
    float night=clockset.y;
    float storm=clockset.z;
    vec3 r=normalize(world*ray);
    float glow=length(r-sun);
    float key=exp(-1.61*glow);
    float v=max(0.,r.y);
    vec3 horizon=mix(vec3(1.,.714,.56),vec3(.975,.411,.277),smoothstep(.03,.255,v));
    vec3 sky=mix(horizon,vec3(.291,.262,.534),smoothstep(.15,.523,v));
    sky=mix(sky,vec3(.047,.165,.313),smoothstep(.47,.95,v));
    sky+=key*vec3(.205,.181,.172);
    vec3 dark=mix(vec3(.242,.259,.469),vec3(.014,.027,.105),smoothstep(0.,.58,v));
    if(night>.001){
    vec2 star=r.xz/(.93+r.y*.7)*318.;
    float spark=textureLod(atlas,(floor(star)+.5)/256.,0.).r;
    float points=step(.976,spark)*(1.-smoothstep(0.,.38,length(fract(star)-.5)));
    dark+=points*(.8+.17*sin(t*1.4+314.*spark))*smoothstep(.05,.33,r.y);
    dark+=curtain(r,t,0.)*vec3(.031,.93,.551)+curtain(r,t,1.)*vec3(.36,.21,.84);
    // A meteor shower streams from one radiant.
    for(int k=0;k<3;++k){
        float j=float(k);
        float f=fract(t*.12+j*.335);
        vec2 uv=vec2(atan(r.x,-r.z),r.y);
        uv-=vec2(f*1.37-.69+1.34*(j-1.),.77-.63*f);
        float d=abs(uv.y+uv.x*.46);
        dark+=vec3(.63,.79,1.)*(1.-smoothstep(.0,.004,d))*smoothstep(-.23,0.,uv.x)*step(uv.x,0.)*sin(f*3.14);
    }
    sky=mix(sky,dark,night);
    }
    sky+=mix(vec3(1.,.582,.243),vec3(.316,.4,.554),night)*(exp(-glow*6.)*.84+exp(-glow*21.));
    sky=mix(sky,mix(vec3(1.,.997,.806),vec3(.925,.946,1.),night),1.-smoothstep(.062,.067,glow));
    vec2 high=r.xz*vec2(.093,.163)/max(.09,r.y+.095)+camera.xz*.001+t*vec2(.0007,.0003);
    float wisps=weatherMap(high)*.84+weatherMap(high*3.)*.16;
    vec3 cirrus=mix(vec3(1.,.855,.774),vec3(.516,.508,.797),smoothstep(.15,.6,v));
    cirrus=mix(cirrus,vec3(.158,.205,.394),night);
    sky=mix(sky,cirrus,smoothstep(.44,.83,wisps)*(.54+.5*storm)*(.94-.72*night));
    float lightning=storm*pow(max(0.,sin(t*1.41)),27.)*.28;
    sky=mix(sky,vec3(.222,.274,.434)+lightning,.61*storm);
    // Front-to-back integration through a slowly drifting bed of cumulus.
    // The empty portion above the cloud top is skipped analytically.
    vec3 accumulated=vec3(0.);
    float alpha=0.;
    float altitude=camera.y+26.*smoothstep(8.,21.,-camera.y);
    float start=max(.19,(altitude+2.)/max(.003,-r.y));
    if(start<260.){
        float stride=min(20.,1.38/max(.08,-r.y)+start*.033);
        for(int i=0;i<8;i++){
            float u=float(i);
            float depth=start+stride*u*(.72+.13*u);
            vec3 p=vec3(camera.x,altitude,camera.z)+r*depth;
            vec3 q=(p-vec3(.69*t,0.,.19*t))*.056;
            float density=noise3(q)*.74+noise3(q*2.39)*.26;
            float layer=smoothstep(.437,.642,density)*smoothstep(-.4,7.,-p.y);
            layer=max(layer,smoothstep(13.,27.,-p.y));
            layer*=1.-smoothstep(105.,246.,depth);
            float light=clamp(.91+.031*p.y-1.02*(density-.49)+.25*key,.0,1.);
            vec3 tint=mix(vec3(.417,.274,.455),vec3(1.,.853,.724),light);
            tint+=max(0.,.6-abs(.425-density))*vec3(.281,.131,.116)*key;
            tint=mix(tint,mix(vec3(.039,.049,.132),vec3(.294,.426,.558),light),night);
            tint=mix(tint,tint*.57+vec3(.062,.109,.192)+lightning,storm);
            float a=min(1.,layer*.88)*(1.-alpha);
            accumulated+=tint*a;
            alpha+=a;
        }
    }
    sky=sky*(1.-alpha)+accumulated;
    float veil=1.-smoothstep(.0,7.4,abs(camera.y+13.));
    sky=mix(sky,mix(vec3(.95,.772,.671),vec3(.349,.382,.589),night),.86*veil);
    color=vec4(sky,1.);
}
)";
const char* modelVS=R"(#version 300 es
layout(location=0)in vec3 vertex;
layout(location=1)in vec3 normal;
layout(location=2)in vec3 pigment;
layout(location=3)in vec4 detail;
uniform mat4 vp;
uniform mat3 basis;
uniform vec3 offset;
uniform vec3 eye;
uniform float pointScale;
out vec3 p;
out vec3 n;
out vec3 c;
out vec3 space;
out vec4 item;
void main(){
    vec3 pos=offset+basis*vertex;
    gl_Position=vp*vec4(pos,1.);
    p=pos-eye;
    n=basis*normal;
    c=pigment;
    item=detail;
    space=vertex;
    gl_PointSize=clamp(detail.y*pointScale/max(.05,gl_Position.w),1.,384.);
}
)";
const char* modelFS=R"(#version 300 es
precision mediump float;
in highp vec3 p;
in highp vec3 n;
in highp vec3 c;
in highp vec3 space;
in highp vec4 item;
uniform highp vec3 sun;
uniform highp vec4 clockset;
uniform sampler2D atlas;
out vec4 color;
void main(){
    float night=clockset.y;
    float storm=clockset.z;
    vec3 view=normalize(-p);
    vec3 normal=normalize(n);
    if(dot(normal,view)<0.)normal=-normal;
    float incidence=max(.0,dot(normal,sun));
    float rim=clamp(1.-abs(dot(normal,view)),0.,1.);
    float edge=rim*rim*rim;
    highp float radius=length(p);
    float lift=.5+.5*normal.y;
    float material=item.x;
    vec3 coat=c;
    float shine=.0;
    if(material<.5){
        float x=item.y,a=item.z;
        float pattern=texture(atlas,vec2(x*.13,a*.16)).b;
        float grooves=.5+.5*cos(a*84.+.26*x);
        coat=mix(coat,vec3(.071,.377,.416),pattern*.43);
        coat*=.84+.21*pattern+.23*grooves*smoothstep(.025,.53,-sin(a))*(1.-smoothstep(6.,10.,x));
        float stars=smoothstep(.736,.829,texture(atlas,vec2(x*.32,a*.326)).b);
        coat+=vec3(.67,.814,.55)*stars*step(-.47,sin(a));
        float stripe=1.-smoothstep(.013,.028,abs(sin(a)-.18-.12*sin(.82*x)));
        coat+=stripe*vec3(.91,.631,.219);
        shine=.36;
    }else if(material>1.5&&material<2.5){
        shine=1.;
    }else if(material>2.5&&material<3.5){
        vec2 uv=vec2(space.x+space.z*.26,space.y+space.z*.1);
        float grain=texture(atlas,uv*vec2(.67,5.)).b;
        coat*=.73+.51*grain+.066*sin(368.*uv.y+grain*18.);
        shine=.094;
    }else if(material>4.5&&material<5.5){
        shine=.264;
    }else if(material>6.5){
        float a=sin(space.y*3.+space.x*2.+clockset.x*4.13);
        coat*=.88+.11*a;
    }
    float sunSide=max(0.,dot(-view,sun));
    vec3 ambient=mix(vec3(.375,.33,.409),vec3(.98,.968,.978),lift);
    ambient=mix(ambient,vec3(.169,.237,.397)+lift*.417,night);
    vec3 dayLight=mix(vec3(1.,.793,.557),vec3(.47,.68,.935),night);
    vec3 lit=coat*(ambient+dayLight*(incidence*.56));
    if(shine>0.){
    vec3 refl=reflect(-view,normal);
    float hit=max(0.,dot(sun,refl));
    vec3 reflected=mix(vec3(.06,.051,.063),vec3(.321,.384,.716),smoothstep(-.1,.8,refl.y));
    reflected+=vec3(.846,.774,.652)*(.71*exp(-7.*abs(refl.y-.132))+.32*exp(-32.*abs(refl.y+.331)));
    lit+=shine*(coat*reflected*.83+dayLight*(pow(hit,59.)*1.46+pow(hit,7.)*.19));
    if(material>1.5&&material<2.5){
        float patina=texture(atlas,vec2(space.x+.26*space.z,space.y)*1.77).b;
        lit*=.664+.296*patina;
        lit+=vec3(.34,.29,.21)*pow(abs(refl.y),14.);
        lit+=vec3(.63,.52,.341)*pow(max(0.,dot(refl,normalize(vec3(-.62,.22,.76)))),38.);
        lit+=vec3(.57,.34,.131)*pow(max(0.,dot(refl,normalize(vec3(.65,.32,.76)))),31.);
    }
    }
    lit+=edge*(dayLight*(.095+.24*sunSide)+shine*.24);
    lit+=vec3(.884,.519,.226)*exp(-radius*1.12)*(.042+.098*lift);
    if(material>3.5&&material<4.5)lit=coat*1.139;
    if(material>5.5&&material<6.5){
        float detail=texture(atlas,space.xy*.0094+space.zy*.0052).b;
        float lum=clamp(.426+.206*normal.y+.24*incidence+.14*detail,0.,1.);
        vec3 tint=mix(vec3(.669,.397,.483),vec3(1.,.881,.721),lum);
        tint+=pow(clamp(incidence+.53*edge,0.,1.),3.)*vec3(.117,.108,.087);
        tint=mix(tint,mix(vec3(.103,.116,.244),vec3(.339,.409,.594),lum),night);
        tint=mix(tint,tint*.69+vec3(.039,.089,.151),storm);
        vec3 horizon=mix(vec3(.909,.669,.582),vec3(.236,.261,.429),night);
        tint=mix(horizon,tint,smoothstep(-29.,9.,space.y)*.83+.13);
        color=vec4(tint,1.);
        return;
    }
    vec3 fog=mix(vec3(1.,.731,.598),vec3(.294,.296,.494),night);
    fog=mix(fog,vec3(.334,.379,.527),storm*.78);
    float density=max(.0,radius-6.)*(.0046+.0055*storm);
    density+=max(.0,-space.y-6.-26.*smoothstep(8.,21.,-clockset.w))*.061*smoothstep(3.,16.,radius);
    density+=smoothstep(3.,24.,radius)*(1.-smoothstep(0.,7.4,abs(clockset.w+13.)))*2.7;
    lit=mix(lit,fog,clamp(1.-exp(-density),0.,.967));
    color=vec4(lit,1.);
}
)";
const char* moteFS=R"(#version 300 es
precision highp float;
in vec3 c;
in vec4 item;
out vec4 color;
void main(){
    vec2 x=gl_PointCoord*2.-1.;
    float d=dot(x,x);
    float k=item.x>.5?1.-smoothstep(.0,.82,d):exp(-5.4*d)+.43*exp(-37.*d);
    color=vec4(c*k*item.w,0.);
}
)";
const char* lineVS=R"(#version 300 es
uniform mat4 vp;
uniform vec3 centre,axis,rise;
out vec2 uv;
void main(){
    uv=vec2(gl_VertexID&1,gl_VertexID>>1);
    gl_Position=vp*vec4(centre+axis*(uv.x-.5)+rise*(.5-uv.y),1.);
}
)";
const char* lineFS=R"(#version 300 es
precision highp float;
uniform sampler2D lettering;
uniform vec4 ink;
uniform vec3 settings;
in vec2 uv;
out vec4 color;
void main(){
    float m=texture(lettering,vec2(uv.x,(uv.y+settings.x)/32.)).r;
    vec2 d=abs(uv-.5);
    float shadow=settings.y*(1.-smoothstep(.32,.49,d.y))*(1.-smoothstep(settings.z-.075,settings.z,d.x));
    color=vec4((ink.rgb*m+vec3(.019,.058,.072)*shadow*(1.-m))*ink.a,ink.a*(m+shadow*(1.-m)));
}
)";
