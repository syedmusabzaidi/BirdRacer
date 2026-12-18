// Bird Racer by Syed Musab | MIT License
#pragma once

#include "Config.hpp"
#include <raymath.h>
#include <rlgl.h>
#include <cmath>
#include <algorithm>

namespace plumage {
inline Color shade(Color c, float f) {
    auto scale = [f](unsigned char v) { return static_cast<unsigned char>(std::clamp(v*f,0.f,255.f)); };
    return {scale(c.r),scale(c.g),scale(c.b),255};
}

struct Frame {
    Vector3 origin, right, vertical, forward;
    float phase;
    float span = 1;

    Vector3 point(float x, float y, float z) const {
        return Vector3Add(origin,Vector3Add(Vector3Scale(right,x),
            Vector3Add(Vector3Scale(vertical,y),Vector3Scale(forward,z))));
    }

    Vector3 wing(float sign, float u, float v) const {
        float edge = .26f + .26f*std::sin(PI*u) - .51f*u*u;
        float chord = .92f*(1-u*u*.96f)+.13f*std::sin(PI*u);
        float lift = .24f*std::sin(PI*u) + .35f*u*u*std::sin(phase) - .12f*v;
        return point(sign*(.12f+1.92f*span*u+.18f*v*std::sin(PI*u)),lift,edge-v*chord);
    }

    void draw(Color body, Color wings, Color scarf, float head=.30f, float bill=.34f, Species species=Species::Neutral, bool high=false) const {
        auto face = [body](Vector3 a,Vector3 b,Vector3 c,Color color) {
            rlColor4ub(color.r,color.g,color.b,body.a);
            rlVertex3f(a.x,a.y,a.z);
            rlVertex3f(b.x,b.y,b.z);
            rlVertex3f(c.x,c.y,c.z);
        };
        auto oval = [&](Vector3 center, float x,float y,float z,Color color) {
            int rows=high ? 12 : 9;
            int slices=high ? 24 : 16;
            Vector3 last[25]{};
            for (int i=0;i<=rows;++i) {
                float a = PI*(float(i)/rows-.5f);
                Vector3 prev{},old{};
                for(int j=0;j<=slices;++j) {
                    float b = j*2*PI/slices;
                    float nx=std::cos(a)*std::cos(b), ny=std::sin(a), nz=std::cos(a)*std::sin(b);
                    Vector3 p=Vector3Add(center,Vector3Subtract(point(nx*x,ny*y,nz*z),origin));
                    Color c=shade(color,.78f+.28f*ny-.16f*nx-.07f*nz);
                    if(i && j) {
                        face(prev,p,last[j],c);
                        face(prev,last[j],old,c);
                    }
                    old=last[j];
                    last[j]=prev=p;
                }
            }
        };
        rlDrawRenderBatchActive();
        rlDisableBackfaceCulling();
        rlBegin(RL_TRIANGLES);
        for (float sign : {-1.f,1.f}) {
            for (int i=0;i<24;++i) {
                float u=i/24.f, end=(i+1)/24.f;
                for (int j=0;j<3;++j) {
                    float v=j*.29f, back=j==2 ? 1.f : v+.35f;
                    auto a=wing(sign,u,v), b=wing(sign,end,v);
                    auto c=wing(sign,u,back), d=wing(sign,end,back);
                    auto tip=wing(sign,(u+end)*.5f,back+.09f);
                    auto ridge=Vector3Add(wing(sign,(u+end)*.5f,v+.04f),Vector3Scale(vertical,.025f));
                    Color base=shade(j==0 ? body : wings,(1.05f-.18f*u)*(i%4==0?.87f:1.f));
                    face(a,b,ridge,base);
                    face(a,ridge,c,shade(base,.81f));
                    face(ridge,tip,c,shade(base,.92f));
                    face(ridge,b,d,base);
                    face(ridge,d,tip,shade(base,1.19f));
                }
            }
        }
        for(int i=-6;i<=6;++i) {
            float x=i*.057f, z=-1.23f+x*x*1.26f;
            auto root=point(x*.28f,-.06f,-.28f);
            auto tip=point(x,-.16f,z-.045f);
            auto mid=point(x*.86f,-.085f,z+.13f);
            for(float sign:{-1.f,1.f}) {
                auto edge=point(x+sign*.052f,-.14f,z+.035f);
                Color c=shade(wings,sign>0?1.1f:.79f);
                face(root,mid,edge,c);
                face(edge,mid,tip,shade(body,.9f));
            }
        }
        oval(origin,.265f,.26f,.69f,body);
        for(int i=-3;i<=3;++i)
            oval(point(i*.051f,.207f-.011f*i*i,-.23f),.038f,.04f,.32f,shade(wings,1.15f));
        oval(point(0,.18f,.46f),head,head,head,body);
        oval(point(0,.15f,.29f),head+.035f,.265f,.12f,scarf);
        oval(point(0,.18f,.46f),head+.012f,.089f,head+.013f,scarf);
        for(float side:{-1.f,1.f}) {
            auto eye=point(side*head*.58f,.20f,.46f+head*.80f);
            oval(eye,.073f,.076f,.055f,GOLD);
            oval(Vector3Add(eye,Vector3Scale(forward,.035f)),.049f,.056f,.045f,BLACK);
            oval(Vector3Add(eye,Vector3Scale(forward,.077f)),.014f,.014f,.012f,WHITE);
            Vector3 a=point(.16f,.18f,.23f), b=a;
            for (int i=1;i<=14;++i) {
                float f=i/14.f;
                float y=.18f+f*(.17f+.1f*std::sin(phase*1.5f-f*8)+.07f*side);
                float x=.16f+f*(.47f+side*.055f+.09f*std::cos(phase-f*4));
                float z=.23f-f*(1.12f+side*.13f);
                auto c=point(x-.065f,y,z),d=point(x+.065f,y+.055f,z);
                face(a,b,c,scarf);
                face(b,c,d,shade(scarf,1.14f));
                a=c;b=d;
            }
        }
        if (species==Species::Phoenix) {
            for (int i=-2; i<=2; ++i) {
                float x=i*.12f;
                face(point(x-.09f,0,-.65f),point(x+.09f,0,-.65f),
                     point(x*2,.16f*std::sin(phase+i),-2.1f+std::abs(x)*2),i%2 ? ORANGE : GOLD);
            }
        }
        if (species==Species::Pelican)
            oval(point(0,.035f,.46f+head+bill*.36f),.135f,.14f,bill*.48f,ORANGE);
        rlEnd();
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
        Color beak=ORANGE;
        beak.a=body.a;
        DrawCylinderEx(point(0,.12f,.46f+head*.78f),point(0,.065f,.46f+head+bill),.105f,.008f,8,beak);
    }
};
}
