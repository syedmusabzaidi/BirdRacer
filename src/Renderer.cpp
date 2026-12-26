// Bird Racer by Syed Musab | MIT License
#include "Renderer.hpp"
#include "Roster.hpp"
#include "Climate.hpp"
#include "Plumage.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <string_view>

namespace {
constexpr Vector3 up{0,1,0};

// Desktop uses GLSL 330. GLSL 100/300 ES is only needed for web builds.
constexpr auto vertex = R"glsl(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 world;
out vec3 normal;
out vec2 uv;
out vec4 tint;
void main() {
    world = (matModel * vec4(vertexPosition, 1.0)).xyz;
    normal = mat3(matNormal) * vertexNormal;
    uv = vertexTexCoord;
    tint = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)glsl";

constexpr auto skyFS = R"glsl(#version 330
in vec3 world;
in vec2 uv;
in vec4 tint;
uniform vec3 viewPos;
uniform float seconds;
uniform float ice;
uniform int route;
uniform vec3 skyTop, mist, sunlight, lakeColor;
uniform float fogAmount;
out vec4 finalColor;
float hash(vec2 p) {
    vec3 q=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float grainAt(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float cloud(vec2 p) {
    return grainAt(p)*.52+grainAt(p*2.13)*.27+grainAt(p*4.35)*.14+grainAt(p*9.1)*.07;
}
void main() {
    vec2 p=vec2((uv.x-.5)*viewPos.z,uv.y-.6)+viewPos.xy;
    float y=clamp(p.y*2.,0.,1.);
    float t=seconds*.04;
    float d=length(p-vec2(ice>.5 ? -.23 : .25,ice>.5 ? .276 : .24));
    vec3 c;
    if(ice>.5) {
        c=mix(mist,skyTop,sqrt(y));
        c+=smoothstep(.997,1.,hash(floor(p*360.)))*.74*(1.-smoothstep(.12,.5,length(fract(p*360.)-.5)));
        for(int i=0;i<2;i++){
            float x=p.x*6.+float(i)*3.+t;
            float h=p.y-.13-.09*sin(x)-.06*sin(x*1.9+t)-.045*grainAt(vec2(x*3.,t));
            float w=smoothstep(-.058,.035,h)*exp(-max(0.,h)*7.);
            float rib=.48+.29*grainAt(vec2(x*21.+h,t))+.07*sin(x*79.+h*17.+t*6.);
            c+=mix(vec3(.01,.76,.53),vec3(.06,.27,.55),smoothstep(.02,.26,h))*w*rib;
        }
        c+=vec3(.49,.73,1.)*.56*exp(-d*10.);
        c=mix(c,vec3(.94,.99,1.)-.1*cloud(p*92.),1.-smoothstep(.044,.046,d));
    } else {
        c=mix(mist,skyTop,sqrt(y));
        vec2 q=vec2(p.x,1.)*3./(.3+y)+t;
        float n=cloud(q);
        vec3 cloudColor=mix(mist*.78,vec3(1.),smoothstep(.38,.76,n));
        if(route==7) cloudColor=mix(vec3(.16,.07,.16),vec3(.49,.13,.09),n);
        c=mix(c,cloudColor,.62*smoothstep(.42,.65,n));
        float radius=route==9 ? .084 : route==8 ? .063 : .034;
        vec3 sun=route==8 ? vec3(1.,.39,.44) : vec3(1.,.85,.47);
        c+=sun*(.39*exp(-d*6.)+.56*exp(-d*36.));
        c=mix(c,sun+.13,1.-smoothstep(radius-.002,radius+.002,d));
    }
    finalColor=vec4(c,1.);
}
)glsl";

constexpr auto waterFS = R"glsl(#version 330
uniform sampler2D mirrorMap;
uniform float reflectOn;
in vec3 world;
in vec2 uv;
in vec4 tint;
uniform vec3 viewPos;
uniform float seconds;
uniform float ice;
uniform int route;
uniform vec3 skyTop, mist, sunlight, lakeColor;
uniform float fogAmount;
out vec4 finalColor;
float hash(vec2 p) {
    vec3 q=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float grainAt(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float cloud(vec2 p) {
    return grainAt(p)*.52+grainAt(p*2.13)*.27+grainAt(p*4.35)*.14+grainAt(p*9.1)*.07;
}
void main() {
    vec3 v=normalize(viewPos-world);
    vec2 q=world.xz*vec2(2.4,8.);
    float detail=1.-smoothstep(.35,2.,length(fwidth(q)));
    if (route==7) {
        vec2 p=world.xz*.28+vec2(0.,seconds*.29);
        float n=cloud(p+grainAt(p*.5+seconds*.3));
        float crack=1.-smoothstep(.0,.063+min(.06,fwidth(n)),abs(n-.49));
        vec3 lava=mix(vec3(.19,.025,.028),vec3(1.,.19,.008),smoothstep(.28,.56,n));
        lava+=vec3(1.,.57,.06)*crack;
        finalColor=vec4(mix(lava,mist,smoothstep(60.,195.,length(viewPos-world))),1.);
        return;
    }
    if (reflectOn < .5) {
        float ripple = grainAt(q + seconds*.94);
        float horizon = pow(1.-abs(v.y),3.);
        vec3 lake=lakeColor;
        vec3 light=mist;
        finalColor = vec4(mix(lake,light,horizon)+.11*(ripple-.5)*detail,1.);
        return;
    }
    float n=grainAt(q+seconds*.94)+.55*grainAt(q*2.2-seconds);
    n=mix(.775,n,detail);
    float rip=(n-.77)*.19;
    float sky=clamp(.18+pow(1.-abs(v.y),3.)+rip,0.,1.);
    float a=abs(uv.x-.5)*2.;
    float shelf=smoothstep(.54,1.,a+.08*grainAt(q*.09));
    vec3 bed=mix(vec3(.012,.24,.24),vec3(.016,.075,.145),ice);
    vec3 haze=mix(vec3(.72,.89,1.),vec3(.22,.43,.63),ice);
    vec3 c=mix(bed,haze,sky*(1.-.77*shelf));
    c+=shelf*shelf*vec3(.22,.67,.54)*(1.-ice);
    float x=v.x+.20+rip;
    float s=exp(-x*x*19.)*(.36+.64*sky);
    c+=s*mix(vec3(.52,.59,.63),vec3(.04,.43,.31),ice)*(.4+n);
    c+=vec3(1.,.95,.78)*exp(-x*x*330.)*smoothstep(.64,1.26,n);
    c+=.045*(n-.6)+.022*cloud(q*.14);
    c*=1.-.38*smoothstep(.19,.74,a+2.*rip);
    c+=ice*vec3(.015,.052,.045)*sin(9.*v.x+v.y*8.+rip*3.+seconds*.15);
    vec2 screen=gl_FragCoord.xy/vec2(1280.,720.);
    vec2 wave=vec2(rip*.037,rip*.105)*(1.-.7*sky);
    vec3 reflected=texture(mirrorMap,clamp(vec2(screen.x,1.-screen.y)+wave,.001,.999)).rgb;
    vec3 base=lakeColor*.80;
    vec3 glass=mix(base,reflected,clamp(.32+.47*sky+.10*ice,.26,.87));
    glass+=shelf*shelf*vec3(.19,.51,.43)*(1.-ice);
    glass+=vec3(1.,.96,.83)*exp(-x*x*82.)*smoothstep(.82,1.39,n)*(.8-.46*ice);
    glass+=.045*(n-.65);
    finalColor=vec4(mix(c,glass,reflectOn),1.);
}
)glsl";

constexpr auto terrainFS = R"glsl(#version 330
in vec3 world;
in vec2 uv;
in vec4 tint;
uniform vec3 viewPos;
uniform float seconds;
uniform float ice;
uniform int route;
uniform vec3 skyTop, mist, sunlight, lakeColor;
uniform float fogAmount;
out vec4 finalColor;
float hash(vec2 p) {
    vec3 q=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float grainAt(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float cloud(vec2 p) {
    return grainAt(p)*.52+grainAt(p*2.13)*.27+grainAt(p*4.35)*.14+grainAt(p*9.1)*.07;
}
void main(){
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    vec2 p=vec2(world.x+world.z,world.y+.24*world.z);
    float footprint=length(fwidth(p));
    float grain=mix(cloud(p*.51),.5,smoothstep(.4,2.,footprint));
    grain+=.24*mix(grainAt(p*9.),.5,smoothstep(.04,.24,footprint));
    float sun=max(0.,dot(n,normalize(vec3(-.6,.78,.26))));
    vec3 c=tint.rgb*(.57+.61*sun+.43*(grain-.56));
    c+=vec3(.09,.13,.23)*ice*(1.-sun);
    c*=.78+.22*smoothstep(0.,4.,world.y);
    float dist=length(viewPos-world);
    c*=sunlight;
    if(route==7) {
        c+=vec3(.68,.09,.008)*exp(-max(0.,world.y)*.31);
        if(tint.r>.91 && tint.g<.4) c=tint.rgb*(1.3+.25*sin(world.y*2.+seconds*6.));
    }
    float fog=1.-exp(-dist*dist*fogAmount*.86);
    finalColor=vec4(mix(c,mist,min(.94,fog)),1.);
}
)glsl";

constexpr auto glowFS = R"glsl(#version 330
in vec2 uv;
in vec4 tint;
uniform float seconds;
uniform vec4 colDiffuse;
uniform sampler2D texture0;
out vec4 finalColor;
void main() {
    vec2 p = (uv*2.0-1.0)*1.28;
    float r = length(p);
    float d = abs(r-1.0);
    float width=max(.013,fwidth(r));
    float a = .21*exp(-d*24.) + .95*exp(-d/width)*sqrt(.013/width);
    if (tint.a < .5) {
        float diamond=abs(p.x)+abs(p.y)*.8;
        a=(.5+.25*sin(seconds*5.))*exp(-diamond*2.)+.85*exp(-abs(diamond-.63)*26.);
    } else if (tint.a < .8) {
        a=.38*exp(-r*r*2.8)*(1.-smoothstep(.8,1.25,r));
    } else if (tint.b > 0.995) {
        float facing = sqrt(max(0.0,1.0-r*r));
        a = (0.045 + pow(1.0-facing,2.1))*(1.0-smoothstep(0.98,1.02,r));
        a += 0.32*exp(-d*22.0);
    } else if (tint.r > .97 && tint.g < .8) {
        float scan = 0.5+0.5*sin(p.y*124.0-seconds*10.0);
        float arrow = abs(fract((p.y+abs(p.x)*0.66)*2.0-seconds*1.3)-0.5);
        float mask = (1.0-smoothstep(0.06,0.09,arrow))*(1.0-smoothstep(0.32,0.46,abs(p.x)));
        a += (0.035+0.095*scan+0.52*mask)*(1.0-smoothstep(0.88,1.0,r));
    } else {
        a *= 0.79+0.21*sin(seconds*5.0+p.y*6.0);
    }
    finalColor = vec4(tint.rgb*a,1.0)*colDiffuse*texture(texture0,uv);
}
)glsl";

void quad(Vector3 a, Vector3 b, Vector3 c, Vector3 d, Color color) {
    rlBegin(RL_QUADS);
    rlColor4ub(color.r,color.g,color.b,color.a);
    rlNormal3f(0,1,0);
    rlTexCoord2f(0,0); rlVertex3f(a.x,a.y,a.z);
    rlTexCoord2f(1,0); rlVertex3f(b.x,b.y,b.z);
    rlTexCoord2f(1,1); rlVertex3f(c.x,c.y,c.z);
    rlTexCoord2f(0,1); rlVertex3f(d.x,d.y,d.z);
    rlEnd();
}

void sheet(Vector3 p, Vector3 right, Vector3 vertical, float size, Color color) {
    Vector3 x = Vector3Scale(right,size*1.28f);
    Vector3 y = Vector3Scale(vertical,size*1.28f);
    Vector3 a = Vector3Subtract(p,x), b = Vector3Add(p,x);
    quad(Vector3Subtract(a,y),Vector3Subtract(b,y),Vector3Add(b,y),Vector3Add(a,y),color);
}

float variation(int seed) {
    unsigned x=static_cast<unsigned>(seed)*2654435761u;
    x=(x^(x>>16))*2246822519u;
    return (x&65535u)/65535.f;
}

void rock(Vector3 p, float radius, float height, int seed, bool ice, bool snow) {
    Vector3 row[10]{};
    float lean=variation(seed)*.48f-.24f;
    bool round=height<15;
    for(int j=0;j<=5;++j) {
        constexpr float widths[]{1,1,.87f,.68f,.42f,0};
        float f=j*.2f;
        Vector3 first{}, prior{},old{};
        for(int k=0;k<=10;++k) {
            int i=k%10;
            float r=radius*(round ? std::sqrt(1.f-f*f) : widths[j])*(.78f+.32f*variation(seed+i*39+j));
            float a=i*PI*.2f;
            Vector3 v{p.x+r*std::cos(a)+radius*f*lean,
                      p.y+height*(f+.14f*(variation(seed+i+j*8)-.5f)*widths[j]),
                      p.z+r*.91f*std::sin(a)};
            if(k==0) first=row[0];
            Vector3 low=k==10 ? first : row[i];
            if(j && k) {
                Color c=ice ? Color{62,99,169,255} : Color{146,149,148,255};
                if(snow && j>=4) c=ice ? Color{146,198,255,255} : Color{233,245,252,255};
                quad(old,low,v,prior,plumage::shade(c,.85f+.28f*variation(seed+k+j*13)));
            }
            row[i]=prior=v;
            old=low;
        }
    }
}

void pine(Vector3 p,float h,float radius,int seed,bool ice,bool close) {
    DrawCylinderEx(p,{p.x,p.y+h*.7f,p.z},h*.019f,h*.009f,5,{79,57,41,255});
    int layers=close ? 11 : 5;
    Color green=plumage::shade(seed%5==1 ? Color{111,144,35,255}:Color{47,82,38,255},.65f+.77f*variation(seed));
    for(int i=0;i<layers;++i) {
        float u=float(i)/layers;
        float r=radius*(1-.84f*u)*(.87f+.28f*variation(seed+i));
        Vector3 base{p.x,p.y+h*(.18f+u*.71f),p.z};
        Vector3 tip{p.x,base.y+h*(close?.22f:.29f),p.z};
        Color c=ice ? Color{46,81,107,255} : plumage::shade(green,.69f+u*.6f);
        int n=close ? 16 : 6;
        auto branch=[&](int k){
            k%=n;
            float a=k*2*PI/n+i*.87f;
            float f=k%2 ? .27f : .76f+.64f*variation(seed+k+i);
            return Vector3{p.x+std::cos(a)*r*f,base.y+(1-f)*r*.64f+.23f*r*variation(seed+k*i),p.z+std::sin(a)*r*f};
        };
        Vector3 a=branch(0);
        for(int k=1;k<=n;++k) {
            Vector3 b=branch(k);
            quad(a,b,tip,tip,c);
            if(close && k%2 && i<6) {
                auto elbow=Vector3Lerp(a,tip,.28f);
                auto end=Vector3Lerp(a,tip,.08f);
                end.y+=r*.49f;
                auto left=a,right=a;
                left.x-=r*.21f;
                right.x+=r*.21f;
                left.z+=r*.17f;
                right.z-=r*.17f;
                Color tuft=ice ? Color{171,201,255,255} : plumage::shade(c,1.24f);
                quad(left,elbow,right,end,tuft);
            }
            if(ice) {
                auto x=Vector3Lerp(a,tip,.18f),y=Vector3Lerp(b,tip,.18f);
                x.y+=.26f;y.y+=.26f;
                quad(x,y,tip,tip,{174,210,255,255});
            }
            a=b;
        }
    }
}

// Local coordinates follow the river bank, including around bends.
void chalet(Sample s,float side,int seed) {
    auto p=[&](float x,float y,float z) {
        auto v=Vector3Add(s.offset(side*(26+x),0),Vector3Scale(s.tangent,z));
        v.y=y;
        return v;
    };
    auto wall=[&](float x,float y,float z,float w,float h,Color c){
        quad(p(x,y,z),p(x,y+h,z),p(x,y+h,z+w),p(x,y,z+w),c);
    };
    Color wood=plumage::shade({152,76,43,255},.7f+.44f*variation(seed));
    Color edge{56,35,33,255}, tile{91,49,41,255}, plaster{229,210,167,255};
    for(float x:{-5.f,5.f}) {
        wall(x,0,-8,16,4,plaster);
        wall(x,4,-8,16,5,wood);
        for(int j=0;j<13;++j) wall(x*1.002f,4+j*.38f,-8,16,.045f,edge);
    }
    for(float z:{-8.f,8.f}) {
        quad(p(-5,0,z),p(5,0,z),p(5,9,z),p(-5,9,z),wood);
        quad(p(-5,9,z),p(5,9,z),p(0,13,z),p(0,13,z),wood);
    }
    for(float x:{-6.f,6.f}) {
        quad(p(x,8.7f,-9),p(x,8.7f,9),p(0,13.4f,9),p(0,13.4f,-9),tile);
        wall(x,8.35f,-9,18,.35f,edge);
        for(int j=-9;j<=9;++j)
            DrawCylinderEx(p(x,8.73f,j),p(0,13.43f,j),.07f,.07f,4,edge);
    }
    for(int j=-6;j<=6;j+=3) {
        for(int k:{2,6}) {
            wall(-5.1f,k-.3f,j-1,2,2,edge);
            for(float x:{-.74f,.08f})wall(-5.14f,k,j+x,.66f,1.4f,{255,195,94,255});
        }
        DrawCylinderEx(p(-6,4,j),p(-6,5,j),.1f,.1f,5,wood);
        DrawCylinderEx(p(-8,-1,j),p(-8,1.5f,j),.17f,.17f,5,edge);
    }
    wall(-6,4.9f,-7,14,.17f,wood);
    for(float x:{-6.f,-8.f}){
        float y=x==-6?4:1;
        quad(p(x,y,-8),p(-4,y,-8),p(-4,y,8),p(x,y,8),wood);
        wall(x,y-.25f,-8,16,.25f,edge);
    }
    DrawCube(p(2,12,4),1.4f,5,1.4f,edge);
}

void balloon(Vector3 v,int seed) {
    Color stripe[]{ {221,45,33,255},{242,149,15,255},{39,96,204,255} };
    auto at=[&](int i,int j){
        float a=i*PI/16, b=j*PI/12;
        float r=6.1f*std::sin(b)*(.75f+.25f*std::cos(b))*(i%2?1.05f:1);
        return Vector3{v.x+r*std::cos(a),v.y+6.4f*std::cos(b),v.z+r*std::sin(a)};
    };
    for(int i=0;i<32;++i) {
        for(int j=0;j<11;++j)
            quad(at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1),i%8<4?stripe[seed%3]:RAYWHITE);
        if(i%8==0) DrawCylinderEx(at(i,11),{v.x,v.y-8,v.z},.048f,.048f,4,BROWN);
    }
    DrawCube({v.x,v.y-8.3f,v.z},1.8f,1.4f,1.8f,BROWN);
}

void iceArch(Sample a, Sample b, int index) {
    auto vertex=[](Sample s,int row,int k){
        float angle=k*PI/16;
        float r=1+.12f*variation(71*row+k);
        auto v=s.offset(25*r*std::cos(angle),0);
        v.y=9+23*r*std::sin(angle);
        return v;
    };
    for(int k=0;k<16;++k) {
        auto x=vertex(a,index,k),y=vertex(b,index+1,k);
        auto z=vertex(b,index+1,k+1),w=vertex(a,index,k+1);
        float f=variation(index*87+k);
        quad(x,y,z,z,plumage::shade({48,108,184,255},.56f+f*.7f));
        quad(x,z,w,w,plumage::shade({44,102,177,255},1.2f-f*.64f));
        if(f>.69f && k>=3 && k<=13)
            DrawCylinderEx(x,{x.x,x.y-2.8f*f,x.z},.65f,.04f,5,{101,188,239,255});
    }
}

void palm(Vector3 p,float height,int seed) {
    Vector3 top{p.x+height*.11f,p.y+height,p.z};
    DrawCylinderEx(p,top,.66f,.32f,7,{112,70,40,255});
    for(int i=0;i<10;++i) {
        float a=i*2.4f+seed*.01f;
        float size=height*(.27f+.17f*variation(seed+i));
        Vector3 dir{std::cos(a),0,std::sin(a)};
        Vector3 mid=Vector3Add(top,Vector3Scale(dir,size*.48f));
        mid.y+=size*.19f;
        Vector3 tip=Vector3Add(top,Vector3Scale(dir,size));
        tip.y-=size*(i%2 ? .32f : .08f);
        auto edge=Vector3Scale(Vector3CrossProduct(dir,up),size*.17f);
        Color leaf=i%2 ? Color{33,148,82,255} : Color{119,193,58,255};
        quad(top,Vector3Add(mid,edge),tip,mid,leaf);
        quad(top,mid,tip,Vector3Subtract(mid,edge),plumage::shade(leaf,.72f));
    }
}

void blossom(Vector3 p,float h,int seed) {
    Color bark{71,38,56,255};
    Vector3 trunk{p.x,p.y+h*.54f,p.z};
    DrawCylinderEx(p,trunk,.82f,.51f,7,bark);
    for (int i=0;i<5;i++) {
        float a=i*2.4f+seed;
        float reach=i==0 ? 0 : h*.26f;
        Vector3 branch{p.x+reach*std::cos(a),p.y+h*(i==0 ? 1 : .74f),p.z+reach*std::sin(a)};
        DrawCylinderEx(trunk,branch,.38f,.15f,5,bark);
        Color c=i%2 ? Color{255,142,181,255} : Color{255,200,214,255};
        DrawSphereEx(branch,h*.25f,3,7,c);
    }
}

void spire(Vector3 p,float h,float r,int route) {
    if (route==Track::Antarctica) {
        Vector3 tip{p.x+r*.46f,p.y+h,p.z+r*.2f};
        DrawCylinderEx(p,tip,r,r*.43f,6,{78,193,243,255});
        DrawCylinderEx(Vector3Lerp(p,tip,.82f),tip,r*.55f,r*.47f,6,{216,252,255,255});
    } else if (route==Track::Lava) {
        DrawCylinderEx(p,{p.x,p.y+h,p.z},r,r*.78f,6,{57,47,65,255});
        DrawCylinderEx({p.x,p.y+h*.83f,p.z},{p.x,p.y+h*.88f,p.z},r*.84f,r*.84f,6,{255,65,4,255});
    } else {
        DrawCylinderEx(p,{p.x,p.y+h,p.z},r,r*.69f,4,{208,130,69,255});
        DrawCylinderEx({p.x,p.y+h,p.z},{p.x,p.y+h+r,p.z},r*.7f,0,4,GOLD);
    }
}

void shrine(const Sample& s,float side) {
    auto at=[&](float x,float y) {
        auto v=s.offset(side*(x+6),0);
        v.y=y;
        return v;
    };
    Color red{207,35,30,255};
    for (float x : {22.f,32.f})
        DrawCylinderEx(at(x,0),at(x,17),.76f,.61f,8,red);
    DrawCylinderEx(at(20,13),at(34,13),.52f,.52f,6,red);
    DrawCylinderEx(at(18,16),at(36,16),.91f,.91f,6,red);
    DrawCylinderEx(at(17,17),at(37,17),.75f,.75f,6,{42,29,51,255});
}

void coast(const Track& track,Sample a,Sample b,int i,float side,float gap,float t,bool simple) {
    int id=track.id();
    int seed=i*37+(side>0 ? 11 : 0);
    float h=variation(seed);
    auto at=[&](Sample s,float x,float y) {
        auto p=s.offset(side*(x+6),0);
        p.y=y;
        return p;
    };
    auto pos=[&](float x,float y) {return at(a,x,y);};
    constexpr Color ground[]{{68,128,46,255},{199,235,255,255},{63,47,61,255},
                              {113,134,75,255},{248,175,90,255}};
    Color c=ground[id-Track::Jungle];
    float hill=id==Track::Dunes ? 10 : 21;
    quad(pos(19,-1),at(b,19,-1),at(b,26,2),pos(26,2),c);
    quad(pos(26,2),at(b,26,2),at(b,96,hill),pos(96,hill),c);
    if (gap>260) return;
    if (id==Track::Jungle) {
        if (i%4==0) rock(pos(60,-5),24,45+h*29,seed,false,false);
        if (i%13==4) {
            auto top=pos(44,37), bottom=pos(21,0);
            for (int j=-3;j<=3;++j) {
                auto offset=Vector3Scale(a.tangent,j*1.04f);
                DrawCylinderEx(Vector3Add(top,offset),Vector3Add(bottom,offset),.85f,1.12f,5,
                               j%2 ? Color{121,233,245,255} : Color{219,255,254,255});
            }
        } else {
            auto canopy=pos(35,15+h*12);
            DrawSphereEx(canopy,10,simple ? 4 : 6,simple ? 7 : 10,{22,99,48,255});
            if (gap<155) palm(pos(23+3*h,0),11+h*12,seed);
        }
    } else if (id==Track::Antarctica) {
        if (i%4==0) rock(pos(67,-8),30,51+52*h,seed,true,true);
        if (i%2==0) spire(pos(34+9*h,-4),19+36*h,11,id);
        if (i%3==1) rock(pos(17+h*2,-1),3+3*h,2+4*h,seed,true,true);
    } else if (id==Track::Lava) {
        if (i%11==0) {
            auto base=pos(81,0), summit=pos(81,56+h*26);
            DrawCylinderEx(base,summit,48,9,9,{49,31,49,255});
            for (int j=-2;j<=2;++j) {
                auto end=Vector3Add(pos(32,1),Vector3Scale(a.tangent,j*9.f));
                DrawCylinderEx(pos(72,summit.y),end,1.25f,2.4f,5,{255,68,4,255});
            }
        }
        spire(pos(28+6*h,-2),9+25*h,5.5f,id);
        if (!simple && gap<110) {
            float f=std::fmod(t*.35f+h,1.f);
            DrawSphereEx(pos(12+5*h,25*f),.17f,3,5,ORANGE);
        }
    } else if (id==Track::Sakura) {
        if (i%9==0) rock(pos(98,-9),54,65+45*h,seed,false,true);
        if ((i+(side>0 ? 0 : 9))%19==6) shrine(a,side);
        else if (i%2==0) blossom(pos(26+6*h,1),8+11*h,seed);
        if (!simple && gap<120) {
            float f=std::fmod(h+t*.09f,1.f);
            DrawSphereEx(pos(12+7*std::sin(t+h*15),18*(1-f)),.16f,3,4,PINK);
        }
    } else {
        if (i%9==0) DrawCylinderEx(pos(85,-4),pos(85,52+44*h),58,0,4,{255,185,81,255});
        if (i%5==0) spire(pos(26,0),14+13*h,2.4f,id);
        else if (i%4==1) palm(pos(26+h*3,0),11+8*h,seed);
        if (i%3==0) DrawSphereEx(pos(48,-4),15+7*h,4,9,c);
    }
}

void banks(const Track& track,float distance,float t,bool mirror=false,bool split=false,bool high=false) {
    bool ice=track.night(), village=track.id()==Track::Village;
    bool ridge=track.id()==Track::Ridge, cave=track.id()==Track::Cavern;
    int start=std::max(0,int(distance/6)-5);
    int stop=std::min(int(track.length()/6)+1,start+(mirror?35:split?52:71));
    Sample a=track.sample(start*6.f);
    for(int i=start;i<stop;++i) {
        Sample b=track.sample((i+1)*6.f);
        float gap=i*6-distance;
        bool tunnel=cave && (i%83>=13 && i%83<=35);
        if(tunnel || (track.id()==Track::Aurora && i%131>=72 && i%131<75))
            iceArch(a,b,i);
        for(float side:{-1.f,1.f}) {
            if (!mirror && i%4==0 && gap<155) {
                auto p=a.offset(side*Track::width,0);
                p.y=.1f;
                Color light=track.id()==Track::Lava ? GOLD : ice ? SKYBLUE : Color{105,244,211,255};
                DrawCylinderEx(p,{p.x,1.6f,p.z},.19f,.14f,6,DARKGRAY);
                DrawCylinderEx({p.x,1.6f,p.z},{p.x,2.3f,p.z},.2f,.2f,6,light);
            }
            if (track.id()>=Track::Jungle) {
                coast(track,a,b,i,side,gap,t,mirror || split);
                continue;
            }
            int seed=i*101+(side>0?17:0)+track.id()*1101;
            auto edge=[&](Sample s,float x,float y){
                auto v=s.offset(side*(x+6),0);
                v.y=y;
                return v;
            };
            auto pos=[&](float x,float y){return edge(a,x,y);};
            float h=variation(seed);
            Color ground=ice ? Color{144,194,252,255} : Color{194,191,163,255};
            quad(pos(19,-1),edge(b,19,-1),edge(b,26,2),pos(26,2),ground);
            quad(pos(26,2),edge(b,26,2),edge(b,92,20),pos(92,20),ice?ground:Color{84,111,53,255});
            if(!mirror && i%7==0)
                rock(pos(111,-4),62,(ridge?116:ice?55:44)+56*h,seed,ice,true);
            if(gap>285) continue;
            if((ice || ridge) && i%3==0)
                rock(pos(41+5*h,-5),18+2*h,(tunnel?44:ridge?48:14)+(ridge?56:ice?26:20)*variation(seed+4),seed,ice,ridge);
            if(gap>215) continue;
            int block=(i+(side<0?16:0))%36;
            bool town=village && block<16;
            if(town && (block==4 || block==8 || block==12)) chalet(a,side,seed);
            if(!town && i%2==0)
                rock(pos(19+h*3,-1),2+4*h,1.7f+2.8f*h,seed,ice,ice);
            if(ice && i%3==0)
                rock(pos(11+5*h,-1),2+3*h,1.5f+1.7f*h,seed+6,true,true);
            if(!tunnel && (!ice || (i%11<3 && h>.21f))) {
                int trees = mirror || split ? 2 : (gap < 115 ? (high ? 8 : 6) : 3);
                for(int j=0;j<trees;++j) {
                    float x=23+j*4+variation(seed+j)*3;
                    if(town && x<35) continue;
                    Vector3 v=pos(x,(x-22)*.25f);
                    v.z+=4*variation(seed+j+29);
                    float height=(ridge?9:village?10:ice?11:16)+(ridge?6:11)*variation(seed+j+1);
                    pine(v,height,2.5f+2*h,seed+j,ice,!mirror && gap<(split ? 48 : 102) && j<3);
                }
            }
            if(!ice && side>0 && i%(ridge?23:49)==17)
                balloon(pos(15,(ridge?39:25)+4*h+1.2f*std::sin(t+i)),i/5);
            if(ridge && side<0 && i%40==28)
                balloon(pos(13,41+2*std::sin(t+i)),i);
        }
        a=b;
    }
}

void river(const Track& track, float distance, Color color) {
    int start = std::max(0,static_cast<int>(distance/8)-5);
    int stop = std::min(static_cast<int>(track.length()/8)+1,start+47);
    auto edge = [](Sample s,float sign) {
        Vector3 p = s.offset(sign*(Track::width+1),0);
        p.y = 0;
        return p;
    };
    if (distance>track.length()-300) {
        // The finish orbit takes the camera outside the river strip.
        auto end=track.sample(track.length());
        auto corner=[&](float x,float z) {
            auto v=Vector3Add(end.position,Vector3Add(Vector3Scale(end.right,x),Vector3Scale(end.tangent,z)));
            v.y=-.15f;
            return v;
        };
        quad(corner(-400,-130),corner(400,-130),corner(400,400),corner(-400,400),color);
    }
    Sample a = track.sample(start*8.0f);
    if (start == 0) a.position = Vector3Subtract(a.position,Vector3Scale(a.tangent,32));
    for (int i=start; i<stop; ++i) {
        Sample b = track.sample((i+1)*8.0f);
        if ((i+1)*8 >= track.length())
            b.position = Vector3Add(b.position,Vector3Scale(b.tangent,110));
        quad(edge(a,-1),edge(a,1),edge(b,1),edge(b,-1),color);
        a = b;
    }
}

// Follows the renderer clock, so item animation stops with the game.
float animClock=0;

// Each powerup has its own silhouette, so it reads without relying on colour.
void pickup(Vector3 p,Vector3 right,Powerup item,Color c,float t) {
    auto at=[&](float x,float y){auto v=Vector3Add(p,Vector3Scale(right,x)); v.y+=y; return v;};
    auto bar=[&](float x,float y,float x2,float y2,float w,Color k){
        DrawCylinderEx(at(x,y),at(x2,y2),w,w,7,k); DrawSphereEx(at(x2,y2),w,5,7,k);};
    auto loop=[&](float rx,float ry,int n,float turn,float w,Color k){
        for(int i=0;i<n;++i){float a=turn+i*2*PI/n,b=a+2*PI/n;
            bar(rx*std::cos(a),ry*std::sin(a),rx*std::cos(b),ry*std::sin(b),w,k);}};
    switch(item) {
    case Powerup::Shield:   // hexagon badge with a cross
        loop(1.7f,1.7f,6,PI/2,.2f,c);
        bar(0,-.9f,0,.9f,.24f,WHITE); bar(-.7f,.2f,.7f,.2f,.24f,WHITE); break;
    case Powerup::Boost:    // stacked arrows
        for(float y : {-1.2f,-.2f,.8f}) {
            float k=std::fmod(t+y,1.f)<.5f ? .34f : .24f;
            bar(-1.2f,y,0,y+.9f,k,c); bar(1.2f,y,0,y+.9f,k,c);
        } break;
    case Powerup::Dirt:     // lumpy mud clump
        DrawSphereEx(p,.95f,7,9,c);
        for(int i=0;i<6;++i){float a=i*PI/3+t*.3f;
            DrawSphereEx(at(1.2f*std::cos(a),1.1f*std::sin(a)),i%2?.42f:.62f,6,8,{112,70,42,255});} break;
    case Powerup::Teleport: // twin spinning portal
        loop(1.8f*std::fabs(std::cos(t*.7f))+.15f,1.8f,14,0,.13f,c);
        loop(1.8f,1.8f*std::fabs(std::sin(t*.7f))+.15f,14,0,.13f,WHITE);
        DrawSphereEx(p,.45f,7,9,c); break;
    case Powerup::Magnet:   // horseshoe with white tips
        for(int i=0;i<8;++i){float a=PI+i*PI/8,b=a+PI/8;
            bar(1.15f*std::cos(a),1.15f*std::sin(a),1.15f*std::cos(b),1.15f*std::sin(b),.38f,c);}
        for(float x : {-1.15f,1.15f}){bar(x,0,x,.9f,.38f,c); bar(x,1.f,x,1.55f,.4f,WHITE);} break;
    case Powerup::Pulse: {  // core with expanding shockwaves
        DrawSphereEx(p,.55f,8,10,WHITE);
        for(float o : {0.f,.5f}){float g=std::fmod(t*.35f+o,1.f);
            loop(.7f+1.3f*g,.7f+1.3f*g,14,0,.18f*(1-g)+.05f,c);} break; }
    case Powerup::None: break;
    }
}
void scenery(const Track& track, const Feature& obj, bool close) {
    Sample s = track.sample(obj.distance);
    Vector3 p = s.offset(obj.side,obj.height);
    bool ice = track.night();
    if (obj.kind==Kind::Obstacle) {
        int id=track.id();
        Color wood=id==Track::Jungle ? Color{103,57,31,255} : Color{91,51,32,255};
        if (id==Track::Forest || id==Track::Jungle) {
            auto end=[&](float x){return s.offset(obj.side+x,0);};
            DrawCylinderEx(end(-4),end(4),1.2f,1.2f,12,wood);
            for (float sign : {-1.f,1.f}) {
                DrawCylinderEx(end(sign*4),end(sign*4.06f),1,1,12,BEIGE);
                DrawCylinderEx(end(sign*2),end(sign*2.5f),1.24f,1.24f,12,DARKGREEN);
            }
        } else {
            Vector3 base{p.x,-1,p.z},top{p.x,p.y+4,p.z};
            if (id==Track::Village || id==Track::Sakura) {
                DrawCylinderEx(base,top,2,2,10,id==Track::Village ? wood : MAROON);
                DrawCylinderEx(top,{p.x,top.y+1,p.z},2.4f,.4f,6,id==Track::Village ? WHITE : DARKPURPLE);
                DrawCylinderEx(p,{p.x,p.y+.6f,p.z},2.1f,2.1f,10,GOLD);
            } else {
                bool cold=id==Track::Antarctica || id==Track::Aurora || id==Track::Cavern;
                Color c=cold ? SKYBLUE : id==Track::Dunes ? ORANGE : DARKGRAY;
                DrawCylinderEx(base,top,2.5f,1.8f,id==Track::Lava ? 6 : 8,c);
                Color cap=cold ? WHITE : id==Track::Lava ? RED : BEIGE;
                DrawCylinderEx(top,{p.x,top.y+(cold ? 1.2f : .3f),p.z},1.85f,cold ? .2f : 1.6f,7,cap);
                if (id==Track::Lava || id==Track::Aurora)
                    DrawCylinderEx(p,{p.x,p.y+.38f,p.z},2.32f,2.32f,8,cold ? GREEN : ORANGE);
            }
        }
    } else if (track.id()>=Track::Jungle && (obj.kind==Kind::Tree || obj.kind==Kind::Rock)) {
        Vector3 base{p.x,-1,p.z};
        float h=obj.kind==Kind::Tree ? 22.f : 13.f;
        if (track.id()==Track::Jungle && h>20) palm(base,h,int(obj.distance));
        else if (track.id()==Track::Sakura && h>20) blossom(base,h*.85f,int(obj.distance));
        else if (track.id()==Track::Jungle || track.id()==Track::Sakura)
            rock(base,obj.radius+1,h,int(obj.distance),false,false);
        else spire(base,h,obj.radius,track.id());
    } else if (obj.kind == Kind::Tree) {
        pine({p.x,0,p.z},21,obj.radius,int(obj.distance),ice,close);
        rock({p.x,-1,p.z},3,2.4f,int(obj.distance),ice,ice);
    } else if (obj.kind == Kind::Rock) {
        rock({p.x,-1,p.z},obj.radius+1,13,int(obj.distance),ice,ice);
    } else if (obj.kind == Kind::Finish) {
        for (float sign : {-1.0f,1.0f}) {
            Vector3 base = s.offset(sign*obj.radius,0);
            base.y = 0;
            DrawCylinderEx(base,{base.x,43,base.z},1,1,8,GOLD);
        }
        for (int i=-13; i<=13; ++i) {
            Vector3 tile = s.offset(i*2.0f,0);
            tile.y = 43;
            DrawCube(tile,2.1f,2,2,i%2 ? BLACK : WHITE);
            tile.y=.16f;
            for (int j : {-1,1}) {
                Vector3 edge=Vector3Add(tile,Vector3Scale(s.tangent,j*1.6f));
                Vector3 left=Vector3Scale(s.right,1.01f);
                quad(Vector3Subtract(tile,left),Vector3Add(tile,left),Vector3Add(edge,left),
                     Vector3Subtract(edge,left),(i%2==0)==(j>0) ? BLACK : WHITE);
            }
        }
    } else if (obj.kind == Kind::Pickup) {
        float t=animClock*3+obj.distance;
        p.y+=.34f*std::sin(t);
        pickup(p,s.right,obj.item,obj.color,t);
    }
}
void spring(Vector3& point, Vector3& velocity, Vector3 goal, float k, float dt) {
    Vector3 force = Vector3Scale(Vector3Subtract(goal, point), k * k);
    Vector3 damping = Vector3Scale(velocity, 2 * k);
    velocity = Vector3Add(velocity, Vector3Scale(Vector3Subtract(force, damping), dt));
    point = Vector3Add(point, Vector3Scale(velocity, dt));
}

// Jewelled ring: coloured band, ivory inner trim and slowly orbiting crystals.
void hoop(Vector3 center, Vector3 right, float radius, Color color, int segments) {
    auto point=[&](float a,float d){
        auto v=Vector3Add(center,Vector3Scale(right,d*std::cos(a)));
        v.y+=d*std::sin(a);
        return v;
    };
    float step=2*PI/segments, turn=animClock*.6f;
    for (int i=0;i<segments;++i) {
        float a=i*step, b=a+step;
        DrawCylinderEx(point(a,radius),point(b,radius),.2f,.2f,7,color);
        DrawCylinderEx(point(a,radius-.32f),point(b,radius-.32f),.06f,.06f,5,{255,250,225,255});
    }
    for (int i=0;i<8;++i) {
        float a=turn+i*PI/4, size=i%2 ? .5f : .85f;
        auto mid=point(a,radius+.25f);
        DrawCylinderEx(mid,point(a,radius+.25f+size),.27f,0,4,color);
        DrawCylinderEx(mid,point(a,radius-.1f),.27f,0,4,WHITE);
    }
}

plumage::Frame frame(const Sample& s, Pose pose, float phase) {
    Vector3 center = s.offset(pose.side, pose.height);
    Vector3 forward = Vector3RotateByAxisAngle(s.tangent, up, -pose.yaw * DEG2RAD);
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, up));
    forward = Vector3RotateByAxisAngle(forward, right, pose.pitch * DEG2RAD);
    right = Vector3RotateByAxisAngle(right, forward, (pose.bank + pose.spin) * DEG2RAD);
    return {center,right,Vector3CrossProduct(right,forward),forward,phase};
}

Vector3 wing(const Sample& s, Pose pose, float sign, float phase, float span) {
    auto model=frame(s,pose,phase);
    model.span=span;
    return model.wing(sign,1,0);
}

void marker(const Track& track, const Feature* f, Camera3D view, Color color, float mid) {
    if (!f) return;
    Vector3 pos = track.sample(f->distance).offset(f->side, f->height);
    Vector3 delta = Vector3Subtract(pos, view.position);
    Vector3 forward = Vector3Normalize(Vector3Subtract(view.target, view.position));
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, view.up));
    Vector3 vertical = Vector3CrossProduct(right, forward);
    float depth = Vector3DotProduct(delta, forward);
    float x = Vector3DotProduct(delta, right);
    float y = -Vector3DotProduct(delta, vertical);
    if (depth <= 0 && std::hypot(x,y) < 0.001f) y = -1;
    float edge = std::max(std::abs(x) / (mid-50), std::abs(y) / 270);
    float scale = 360 / (std::max(0.001f, depth) * std::tan(view.fovy * DEG2RAD / 2));
    bool outside = depth <= 0 || edge * scale > 1;
    if (outside) scale = 1 / std::max(edge, 0.000001f);
    Vector2 tip{mid + x * scale, 360 + y * scale};
    bool gate = f->kind == Kind::Gate;
    if (!outside && (!gate || depth>120)) return;
    if (!outside) tip.y += 25;
    if (tip.x < 375) tip.y = std::max(tip.y, 170.0f);
    if (tip.x > 970) tip.y = std::max(tip.y, 135.0f);
    if (std::abs(tip.x - mid) < 180) tip.y = std::clamp(tip.y, 95.0f, 605.0f);
    float angle = outside ? std::atan2(y,x) : (gate ? -PI / 2 : PI / 2);
    for (float sign : {-1.0f, 1.0f}) {
        float a = angle + sign * 0.65f;
        Vector2 tail{tip.x - 16 * std::cos(a), tip.y - 16 * std::sin(a)};
        DrawLineEx(tip, tail, 7, BLACK);
        DrawLineEx(tip, tail, 4, color);
    }
}

Sample flightSample(const Track& track, const Pose& p) {
    Sample s = track.sample(p.distance);
    float extra = p.distance - track.length();
    if (extra > 0) {
        float angle = std::max(0.0f, extra - 25) / 18;
        s.position = s.offset(18 * (1 - std::cos(angle)), 0);
        s.position = Vector3Add(s.position, Vector3Scale(s.tangent,
            std::min(extra, 25.0f) + 18 * std::sin(angle)));
        s.tangent = Vector3RotateByAxisAngle(s.tangent, up, -angle);
        s.right = Vector3Normalize(Vector3CrossProduct(s.tangent, up));
    }
    return s;
}

void opponent(const Track& track, const Field::Entry& r, float alpha, float phase, bool active) {
    Pose p = r.bird->pose(alpha);
    Sample s = flightSample(track,p);
    if (p.distance <= track.length()) {
        for (float sign : {-1.0f, 1.0f}) {
            Vector3 a = s.offset(p.side + sign, p.height);
            for (int i = 1; i <= 6; ++i) {
                float d = config::slipstream.maxGap * i / 6;
                if (p.distance < d) break;
                float spread = 1 + (config::slipstream.radius - 1) * i / 6;
                Vector3 b = track.sample(p.distance - d).offset(p.side + sign * spread, p.height);
                Color c = active ? SKYBLUE : r.color;
                c.a = static_cast<unsigned char>((active ? 190 : 57) * (7 - i) / 6);
                DrawCylinderEx(a, b, active ? 0.07f : 0.024f, 0.018f, 5, c);
                a = b;
            }
        }
    }
    auto model=frame(s,p,phase);
    model.right=Vector3Scale(model.right,.72f);
    model.vertical=Vector3Scale(model.vertical,.72f);
    model.forward=Vector3Scale(model.forward,.72f);
    for (const auto& b : birds) {
        if (b.stats.species != r.bird->species) continue;
        model.span=b.span;
        model.draw(b.body,b.wings,b.scarf,b.head,b.beak,b.stats.species);
        return;
    }
    model.draw(r.color,plumage::shade(r.color,.59f),WHITE);
}
}

Renderer::Effect::Effect(const char* fragment) {
    shader = LoadShaderFromMemory(vertex,fragment);
    if (!shader.id || shader.id == rlGetShaderIdDefault()) {
        if (shader.locs && shader.locs != rlGetShaderLocsDefault()) MemFree(shader.locs);
        shader = {};
        return;
    }
    route = GetShaderLocation(shader,"route");
    mist = GetShaderLocation(shader,"mist");
    sunlight = GetShaderLocation(shader,"sunlight");
    skyTop = GetShaderLocation(shader,"skyTop");
    lakeColor = GetShaderLocation(shader,"lakeColor");
    fogAmount = GetShaderLocation(shader,"fogAmount");
    reflectOn = GetShaderLocation(shader,"reflectOn");
    mirrorMap = GetShaderLocation(shader,"mirrorMap");
    clock = GetShaderLocation(shader,"seconds");
    night = GetShaderLocation(shader,"ice");
    eyePos = GetShaderLocation(shader,"viewPos");
    for (const char* name : {"matModel","matNormal"}) {
        int loc = GetShaderLocation(shader,name);
        if (loc >= 0) SetShaderValueMatrix(shader,loc,MatrixIdentity());
    }
    const float white[]{1,1,1,1};
    SetShaderValue(shader,GetShaderLocation(shader,"colDiffuse"),white,SHADER_UNIFORM_VEC4);
}

Renderer::Effect::~Effect() {
    if (shader.id) UnloadShader(shader);
}

void Renderer::Effect::begin(float seconds, const Track& track, Vector3 eye) const {
    if (!shader.id) return;
    BeginShaderMode(shader);
    float value = track.night() ? 1.0f : 0.0f;
    int id=track.id();
    const auto& c=climates[id];
    auto set=[&](int loc, const void* data, int type) {
        if (loc>=0) SetShaderValue(shader,loc,data,type);
    };
    set(route,&id,SHADER_UNIFORM_INT);
    set(mist,&c.mist,SHADER_UNIFORM_VEC3);
    set(sunlight,&c.light,SHADER_UNIFORM_VEC3);
    set(skyTop,&c.sky,SHADER_UNIFORM_VEC3);
    set(lakeColor,&c.water,SHADER_UNIFORM_VEC3);
    set(fogAmount,&c.fog,SHADER_UNIFORM_FLOAT);
    if (clock >= 0) SetShaderValue(shader,clock,&seconds,SHADER_UNIFORM_FLOAT);
    if (night >= 0) SetShaderValue(shader,night,&value,SHADER_UNIFORM_FLOAT);
    if (eyePos >= 0) SetShaderValue(shader,eyePos,&eye,SHADER_UNIFORM_VEC3);
    rlSetTexture(rlGetTextureIdDefault());
}

void Renderer::Effect::end() const {
    if (shader.id) {
        rlSetTexture(0);
        EndShaderMode();
    }
}

Renderer::Renderer() : water(waterFS), sky(skyFS), terrain(terrainFS), glow(glowFS) {
}

Renderer::~Renderer() {
    releaseReflection();
}

void Renderer::releaseReflection() {
    if (reflection.id) UnloadRenderTexture(reflection);
    reflection={};
    triedMirror=false;
}

void Renderer::burst(const Track& track, const Bird& bird) {
    std::string_view event = bird.event;
    bool gate = event == "Checkpoint!" || event == "Ultimate Boost!";
    bool clipped = event == "CLIPPED!";
    if (!gate && !clipped && event != "RING BOOST" && event != "2x Boost" && event != "3x Boost") return;
    if (gate) launch = 1.45f;
    auto p = bird.current;
    Sample s = track.sample(p.distance);
    int amount = gate ? 92 : clipped ? 22 : 56;
    Color c = gate ? GetColor(config::colors.boost) : clipped ? ORANGE : GOLD;
    for (int i=0; i<amount && count<static_cast<int>(sparks.size()); ++i) {
        float a = i*2.39996f;
        float life = .36f + .035f*(i%11);
        Vector3 v = Vector3Scale(s.right,std::cos(a));
        v.y = std::sin(a);
        Vector3 pos = Vector3Add(s.offset(p.side,p.height),Vector3Scale(v,.8f));
        v = Vector3Add(Vector3Scale(v,3.0f+i%9),Vector3Scale(s.tangent,bird.speed*(.6f+.045f*(i%9))));
        sparks[count++] = {pos,v,life,life,i%4 ? c : WHITE};
    }
}

void Renderer::effects(const Bird& bird, const Sample& s, Pose pose, Camera3D view) const {
    Vector3 side = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(view.target,view.position),view.up));
    const int n = static_cast<int>(history.size());
    for (int j=0; j<2; ++j) {
        Vector3 a = wing(s,pose,j ? 1.0f : -1.0f,phase,span);
        for (int i=1; i<samples; ++i) {
            Vector3 b = history[(head+n-1-i)%n].tips[j];
            float f = 1 - i/static_cast<float>(n);
            Vector3 w = Vector3Scale(side,.096f*f);
            Color c = bird.fast() || launch>0 ? Color{194,255,93,255} : Color{25,205,255,255};
            quad(Vector3Subtract(a,w),Vector3Add(a,w),Vector3Add(b,w),Vector3Subtract(b,w),
                 Fade(c,f*f*(bird.fast() ? .96f : .57f)));
            a = b;
        }
    }
    for (int i=0; i<count; ++i) {
        const auto& p = sparks[i];
        float f = p.life/p.duration;
        sheet(p.pos,side,view.up,.085f*f,Fade(p.color,f));
    }
}

void Renderer::reset(const Track& track, const Bird& bird) {
    velocity = aimVelocity = {};
    count = head = samples = 0;
    launch = phase = 0;
    update(track, bird, 0);
    previous = camera;
}

void Renderer::update(const Track& track, const Bird& bird, float dt) {
    previous = camera;
    const auto& c = config::camera;
    const Pose& p = bird.current;
    Sample s = flightSample(track,p);
    Vector3 center = s.offset(p.side, p.height);
    Vector3 ahead = p.distance>track.length() ? flightSample(track,{p.distance+22}).tangent :
                      track.sample(p.distance+22).tangent;
    float turn = std::min(1.0f, Vector3Distance(ahead, s.tangent) * 3);
    float fast = std::clamp((bird.speed - 32) / 30, 0.0f, 1.0f);
    float distance = c.distance + 1.55f + .55f * fast - .38f * turn;
    Vector3 goal = Vector3Subtract(center, Vector3Scale(s.tangent, distance));
    goal.y += c.height;
    Vector3 target = Vector3Add(center, Vector3Scale(Vector3Lerp(s.tangent, ahead, 0.3f), c.lookAhead));
    target.y += p.pitch * 0.04f;
    target = Vector3Add(target, Vector3Scale(s.right, p.yaw * 0.04f));
    float fov = baseFov + fast * (c.boostFov - c.fov);
    if (bird.fast()) fov += 7;
    if (scenic) {
        goal = Vector3Add(center, Vector3Scale(s.tangent, -6.8f));
        goal = Vector3Add(goal, Vector3Scale(s.right, 2.4f));
        goal.y += 1.65f;
        target = Vector3Add(center, Vector3Scale(s.tangent, 6.f));
        target = Vector3Subtract(target, Vector3Scale(s.right, 8.8f));
        target.y -= 1.25f;
        fov = 49;
    }
    if (dt == 0) {
        camera = {goal, target, up, fov, CAMERA_PERSPECTIVE};
    } else {
        Vector3 travel = Vector3Scale(s.tangent, bird.speed * dt);
        camera.position = Vector3Add(camera.position, travel);
        camera.target = Vector3Add(camera.target, travel);
        spring(camera.position, velocity, goal, c.followRate * 1.6f, dt);
        spring(camera.target, aimVelocity, target, c.followRate * 2.4f, dt);
        camera.fovy += (fov - camera.fovy) * c.followRate * dt;
    }
    camera.up = Vector3RotateByAxisAngle(up, s.tangent, p.bank * c.bankFraction * DEG2RAD);
    phase += dt * 10;
    launch = std::max(0.0f,launch-dt);
    for (int i=0; i<count;) {
        Spark& spark = sparks[i];
        spark.life -= dt;
        if (spark.life <= 0) {
            sparks[i] = sparks[--count];
            continue;
        }
        spark.velocity.y -= 9.8f*dt;
        spark.pos = Vector3Add(spark.pos,Vector3Scale(spark.velocity,dt));
        ++i;
    }
    for (int i=0; i<2; ++i) history[head].tips[i] = wing(s,p,i ? 1.0f : -1.0f,phase,span);
    head = (head+1)%static_cast<int>(history.size());
    samples = std::min(samples+1,static_cast<int>(history.size()));
}

void Renderer::shot(const Track& track, Pose pose, Camera3D view, float time) {
    Bird bird;
    bird.current=pose;
    previous=camera=view;
    phase=time*10;
    samples=count=0;
    draw(track,bird,1,nullptr);
}

void Renderer::draw(const Track& track, const Bird& bird, float alpha, const Field* field) {
    bool finished = bird.current.distance >= track.length();
    float rivalAlpha = alpha;
    if (finished) alpha = 1;
    Pose p = bird.pose(alpha);
    Sample s = flightSample(track,p);
    Camera3D view = camera;
    view.position = Vector3Lerp(previous.position, camera.position, alpha);
    view.target = Vector3Lerp(previous.target, camera.target, alpha);
    view.up = Vector3Normalize(Vector3Lerp(previous.up, camera.up, alpha));
    view.fovy = previous.fovy + alpha * (camera.fovy - previous.fovy);
    if (target.texture.width == 640) view.fovy += 11;
    float shake = bird.impact * 0.32f + std::max(0.0f, bird.speed - 38) * 0.002f;
    if (reduced) shake = 0;
    view.position.x += std::sin(phase * 11) * shake;
    view.position.y += std::sin(phase * 17) * shake;
    view.position.y = std::max(view.position.y, 0.6f);
    bool ice = track.night();
    float t = phase*.1f;
    animClock = phase*.1f;
    Vector3 facing=Vector3Normalize(Vector3Subtract(view.target,view.position));
    auto backdrop=[&](float scale) {
    ClearBackground(ice ? DARKBLUE : SKYBLUE);
    if(sky.shader.id) {
        float w=(target.texture.width==640 ? 640 : 1280)*scale;
        sky.begin(t,track,{facing.x*.58f,facing.y+.08f,w/(720*scale)});
        quad({0,720*scale,0},{w,720*scale,0},{w,0,0},{0,0,0},WHITE);
        sky.end();
    } else DrawRectangleGradientV(0,0,1280,430,ice ? DARKBLUE : BLUE,ice ? BLUE : WHITE);
    };
    // Mirror the eye about the water plane, then flip the vertical projection in the water shader.
    bool split = target.texture.width == 640;
    const auto& items = track.features();
    // Finished birds circle near the line while their race distance keeps increasing.
    float distance=std::min(p.distance,track.length());
    auto first = std::lower_bound(items.begin(),items.end(),distance-24,
        [](const Feature& f, float d) { return f.distance < d; });
    bool useMirror = reflections && water.shader.id && !multiplayer && track.id()!=Track::Lava;
    if (useMirror && !triedMirror) {
        triedMirror=true;
        reflection=high ? loadSurface(960,540) : loadSurface(640,360);
        if (high && !reflection.id) reflection=loadSurface(640,360);
        if (reflection.id) SetTextureFilter(reflection.texture,TEXTURE_FILTER_BILINEAR);
    } else if (!useMirror && triedMirror) releaseReflection();
    bool mirror = reflection.id!=0;
    if(mirror) {
        Camera3D reflected=view;
        reflected.position.y*=-1;
        reflected.target.y*=-1;
        reflected.up.x*=-1;
        reflected.up.z*=-1;
        BeginTextureMode(reflection);
        backdrop(reflection.texture.width/1280.f);
        BeginMode3D(reflected);
        rlDisableBackfaceCulling();
        terrain.begin(t,track,reflected.position);
        banks(track,distance,t,true);
        terrain.end();
        for(auto it=first; it!=items.end() && it->distance<=distance+95; ++it) {
            const auto& f=*it;
            if(f.distance<distance || f.kind!=Kind::Ring) continue;
            auto goal=track.sample(f.distance);
            hoop(goal.offset(f.side,f.height),goal.right,f.radius,f.color,24);
        }
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
        EndMode3D();
        EndTextureMode();
    }
    post.aa=aa;
    post.bloomOn=bloom;
    post.begin(split ? 640 : 1280,target);
    backdrop(1);
    BeginMode3D(view);
    rlDisableBackfaceCulling();
    water.begin(t,track,view.position);
    if(water.shader.id) {
        float enabled=mirror ?1.f:0.f;
        SetShaderValue(water.shader,water.reflectOn,&enabled,SHADER_UNIFORM_FLOAT);
        if(mirror) SetShaderValueTexture(water.shader,water.mirrorMap,reflection.texture);
    }
    river(track,distance,water.shader.id ? WHITE : ice ? SKYBLUE : Color{26,142,165,255});
    water.end();
    terrain.begin(t,track,view.position);
    banks(track,distance,t,false,multiplayer,high);
    for(auto it=first; it!=items.end(); ++it) {
        const auto& item=*it;
        if(item.distance>distance+210) break;
        if((!scenic && item.kind==Kind::Obstacle) || item.kind==Kind::Tree || item.kind==Kind::Rock)
            scenery(track,item,item.distance-distance<(multiplayer ? 48 : 96));
    }
    terrain.end();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    const Feature* ring = finished ? nullptr : nextFeature(track,p.distance,Kind::Ring);
    const Feature* gate = finished ? nullptr : nextFeature(track,p.distance,Kind::Gate);
    auto light=[&](const Feature& f) {
        if(f.kind==Kind::Gate) return track.id()==Track::Ridge ? Color{29,218,248,255} : ice ? Color{209,113,247,255} : Color{254,157,24,255};
        return f.color;
    };
    auto last = first;
    for (; last != items.end() && last->distance < distance+302; ++last) {
        float gap = last->distance-distance;
        if (last->kind == Kind::Cliff) continue;
        if (!scenic && last->kind==Kind::Obstacle && gap>0 && gap<185) {
            auto at=track.sample(last->distance);
            float h=track.id()==Track::Forest || track.id()==Track::Jungle ? 2.f : 5.6f;
            for (int k=-3;k<=3;++k) {
                float x=last->side+k*.76f;
                DrawCylinderEx(at.offset(x-.38f,h),at.offset(x+.38f,h),.26f,.26f,6,k%2 ? YELLOW : BLACK);
            }
            DrawSphereEx(at.offset(last->side,h+.94f),.64f,high ? 10 : 6,high ? 16 : 10,RED);
        }
        if (last->kind == Kind::Ring || last->kind == Kind::Gate) {
            Sample goal = track.sample(last->distance);
            int detail = gap < (multiplayer ? 45 : 80) ? (high && !multiplayer ? 80 : 64) : gap < 140 ? 32 : 16;
            hoop(goal.offset(last->side,last->height),goal.right,last->radius,light(*last),detail);
        } else if ((last->kind==Kind::Pickup && gap>0) || last->kind==Kind::Finish) {
            scenery(track,*last,gap<100);
        }
    }
    for (const auto& dirt : track.dirt) {
        if (dirt.distance < p.distance-5 || dirt.distance > p.distance+110) continue;
        auto spot = track.sample(dirt.distance);
        for (int j = 0; j < 9; ++j) {
            float a = j*2.4f + t;
            Vector3 pos = spot.offset(dirt.side+1.8f*std::cos(a),dirt.height+1.4f*std::sin(a));
            DrawSphereEx(pos,.85f,5,8,j%2 ? BROWN : DARKBROWN);
        }
    }
    if (field) {
        int active = field->leader(bird);
        for (int i=0; i<field->count; ++i) {
            const Field::Entry& r = field->racers[i];
            float gap = std::min(track.length(),r.bird->current.distance)-distance;
            if (gap < -4 || gap > 290) continue;
            auto other=r.bird->pose(rivalAlpha);
            if (gap < -.4f && std::abs(other.side-p.side)<1.7f &&
                std::abs(other.height-p.height)<1.6f) continue;
            opponent(track,r,rivalAlpha,phase+i,i==active);
            if (!r.finish && gap>2 && gap<145) {
                auto at=track.sample(other.distance);
                auto tip=at.offset(other.side,other.height+1.5f);
                float size=.6f+gap*.009f;
                for (float sign : {-1.f,1.f}) {
                    auto end=at.offset(other.side+sign*size,other.height+1.5f+size*.7f);
                    DrawCylinderEx(tip,end,size*.17f,size*.24f,6,i<field->bots ? GOLD : SKYBLUE);
                }
            }
        }
    }
    if (ghost && std::abs(ghost->distance-p.distance)<290) {
        auto echo=frame(track.sample(ghost->distance),*ghost,phase);
        echo.span=span;
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        echo.draw(Fade(SKYBLUE,.42f),Fade(BLUE,.45f),Fade(WHITE,.5f),headSize,bill,species);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }
    auto pilot=frame(s,p,phase);
    pilot.span=span;
    pilot.draw(plumage::shade(body,ice?.74f:.94f),
                          plumage::shade(wings,ice?.85f:1.f),scarf,headSize,bill,species,high && !multiplayer);

    BeginBlendMode(BLEND_ADDITIVE);
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    rlSetTexture(rlGetTextureIdDefault());
    effects(bird,s,p,view);
    if (glow.shader.id) {
        glow.begin(t,track,view.position);
        if (field) for (int i=0;i<field->count;++i) {
            auto other=field->racers[i].bird->pose(rivalAlpha);
            float gap=other.distance-distance;
            if (gap<2 || gap>145 || field->racers[i].finish) continue;
            auto at=track.sample(other.distance);
            sheet(at.offset(other.side,other.height),at.right,up,2.8f,Fade(i<field->bots ? GOLD : SKYBLUE,.7f));
        }
        for (auto it=first; it!=last; ++it) {
            if (it->kind != Kind::Ring && it->kind != Kind::Gate && it->kind != Kind::Pickup) continue;
            if (it->distance <= p.distance-(it->kind==Kind::Pickup ? 0.f : 2.f)) continue;
            Sample goal = track.sample(it->distance);
            Vector3 center = goal.offset(it->side,it->height);
            Vector3 right = goal.right;
            Color c = it->kind == Kind::Pickup ? it->color :
                      light(*it);
            if (it->kind==Kind::Pickup) {
                c.a=90;
                center.y+=.34f*std::sin(animClock*3+it->distance);
            }
            sheet(center,right,up,it->radius,c);
        }
        if (bird.protectedNow()) {
            Vector3 right = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(view.target,view.position),view.up));
            sheet(s.offset(p.side,p.height),right,view.up,2.36f,Color{12,139,255,255});
        }
        glow.end();
    } else if (bird.protectedNow()) {
        DrawSphereWires(s.offset(p.side,p.height),2.1f,9,14,SKYBLUE);
    }
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
    EndBlendMode();
    EndMode3D();

    post.finish(target);
    if (ice) DrawRectangle(0,0,1280,720,{57,108,207,16});
    float power = std::max({bird.fast() ? .82f : 0.0f,bird.draft,launch > 0 ? 1.0f : 0.0f});
    power *= std::clamp((bird.speed-22)/35,.18f,1.0f);
    float mid = split ? 320.f : 640.f;
    if (!reduced && power > .01f && !finished) {
        for (int i=0; i<46; ++i) {
            float a = i*2.39996f;
            float x = std::cos(a), y = std::sin(a);
            float edge = 1/std::max(std::abs(x)/mid,std::abs(y)/360);
            float u = std::fmod(t*(1.7f+power)+i*.618f,1.0f);
            float r = edge*(.69f+.34f*u);
            Vector2 start{mid+x*r,360+y*r};
            Vector2 end{start.x+x*92*power,start.y+y*92*power};
            Vector2 mid=Vector2Lerp(start,end,.23f);
            Vector2 w{-y*3*power,x*3*power};
            Color flake=Fade(Color{213,255,49,255},power*std::sin(PI*u));
            DrawTriangle(start,Vector2Add(mid,w),end,flake);
            DrawTriangle(start,end,Vector2Subtract(mid,w),flake);
        }
    }
    if(scenic) return;
    Rectangle labels[config::maxPlayers+config::maxBots]{};
    int used=0;
    if (field) for (int i=0;i<field->count;++i) {
        auto other=field->racers[i].bird->pose(rivalAlpha);
        float gap=other.distance-distance;
        if (gap<2 || gap>145 || field->racers[i].finish) continue;
        auto pos=track.sample(other.distance).offset(other.side,other.height+2.3f);
        if (Vector3DotProduct(Vector3Subtract(pos,view.position),facing)<=0) continue;
        auto pt=GetWorldToScreenEx(pos,view,split ? 640 : 1280,720);
        Rectangle tag{pt.x-26,pt.y-25,52,20};
        if (tag.x<0 || tag.x+52>mid*2 || tag.y<100 || tag.y>565) continue;
        bool clear=true;
        for (int j=0;j<used;++j) if (CheckCollisionRecs(tag,labels[j])) clear=false;
        if (!clear) continue;
        labels[used++]=tag;
        DrawRectangleRounded(tag,.45f,4,Fade(BLACK,.78f));
        auto text=TextFormat("%.0f m",gap);
        DrawText(text,int(pt.x)-MeasureText(text,15)/2,int(tag.y)+2,15,i<field->bots ? GOLD : SKYBLUE);
    }
    auto item=nextFeature(track,p.distance,Kind::Pickup);
    if (item && item->distance-p.distance<39) {
        auto pos=track.sample(item->distance).offset(item->side,item->height);
        pos.y+=.34f*std::sin(animClock*3+item->distance);
        if (Vector3DotProduct(Vector3Subtract(pos,view.position),facing)>0) {
            auto pt=GetWorldToScreenEx(pos,view,split ? 640 : 1280,720);
            DrawCircleV(pt,22,Fade(BLACK,.9f));
            drawItem(item->item,int(pt.x),int(pt.y));
        }
    }
    marker(track,gate,view,ORANGE,mid);
    marker(track,ring,view,Color{212,255,29,255},mid);
}
