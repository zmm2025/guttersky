#pragma once
#include "collision.hpp"

namespace gs {
// Dry docks reserve the same cut in the city on every floor. Some shafts
// still carry their original ore-haulers, some have long since emptied.
inline bool trench(Cell c,u64 seed){
    if(c.z==0&&c.x==0)return true;
    if(c.z==0&&std::abs(c.x)<=1)return false;
    // Continuous bands of empty space between adjacent rail cuts.
    return !(c.z&1)&&!(c.x&1)&&hashCell({c.x,0,c.z},seed+6101)%2==0;
}
inline bool hasFreight(Cell c,u64 seed){
    return c==Cell{}||(trench(c,seed)&&hashCell(c,seed+7267)%5<=1);
}
struct Hauler {
    V shift{};
    u64 key=0;
    float tempo=13.f,delay=0,rise=6.15f,gauge=1,bed=-17;
    int legs=3;
    u32 token()const{return u32(key)|1u;}
    V local(float x,float y,float z)const{return shift+V{x+25.6f,y,z};}
    float advance(double sec)const{
        float n=float(fmod((sec+delay)/tempo,2.));
        if(n<0.f)n+=2;
        float progress=n>1.f?2.f-n:n;
        return ease(.095f,.905f,progress)*31.f;
    }
    V at(double sec)const{
        float s=advance(sec);
        float settle=.071f*sinf(s*1.54f)+.068f*sinf(float(fmod(sec,8.))*tau/8);
        return local(0,rise+settle,-20.f-s);
    }
    float length()const{return 7.95f*gauge;}
    float width()const{return 4.42f*gauge;}
    float rail()const{return 7.68f*gauge;}
    struct Foot {
        V p;
        float phase;
        bool planted;
    };
    Foot foot(double t,int j,float side)const{
        float steps=7.f;
        float stride=31.f/steps;
        float cycle=advance(t)/stride;
        float stagger=((j+(side>0))%2)*.5f+.061f*j;
        float part=cycle+stagger;
        float q=part-floorf(part);
        float swing=ease(.19f,.51f,q);
        float height=1.93f*4*swing*(1-swing);
        float center=(j-.5f*(legs-1))*(2*length()-1.45f)/(legs-1);
        float travel=(floorf(part)+swing-stagger)*stride;
        V p=local(side*rail(),bed+height,-20.f+center-travel);
        return {p,q,swing==0||swing==1};
    }
    template<class F> void solidParts(double t,double prev,F emit)const{
        const V p=at(t);
        V velocity=t>prev?(p-at(prev))/float(t-prev):zero;
        auto part=[&](V delta,V size){
            Solid piece(p+delta,size,{},Kind::Carrier,token());
            piece.speed=velocity;
            emit(piece);
        };
        part(-Y*.78f,{2*width(),1.56f,2*length()});
        part(-Y*3.83f,{width()*1.64f,4.63f,length()*1.68f});
        // The rear cabin can be vaulted onto, with a clear lane on either side.
        part({1.46f,1.02f,1.96f},{2.51f,2.04f,5.55f});
        part({1.46f,.42f,-1.54f},{2.51f,.84f,1.51f});
        part({-width()-.51f,-2.19f,0},{1.45f,1.07f,2*length()*.76f});
        part({width()+.51f,-2.19f,0},{1.45f,1.07f,2*length()*.76f});
    }
};
inline Hauler hauler(Cell c,u64 seed,V shift={}){
    u64 key=hashCell(c,seed+407);
    Rng r{key};
    bool main=c==Cell{};
    float tempo=main?14.75f:r.range(10.8f,23.8f);
    float delay=main?-.87f:r.range(0.f,tempo*2);
    float h=main?6.15f:r.range(2.8f,9.4f);
    return {shift,key,tempo,delay,h,main?1.1f:r.range(.72f,1.18f),main?-17.f:r.range(-21.f,-12.8f),main?4:r.integer(3,4)};
}
struct Scout {
    V from;
    u64 key;
    float size,phase;
    struct Pose {V p,dir;float tilt,scan;};
    Pose at(double time,V eye)const{
        float t=float(fmod(time*.67+phase,tau*2.));
        float swing=t*1.5f;
        float scan=ease(.23f,.88f,cosf(t));
        float dip=.6f+.4f*sinf(t*4.5f);
        V center=from+V{4.18f*sinf(swing),3.15f+.69f*sinf(t*2)+dip*.18f,2.6f*cosf(swing)};
        center.y-=scan*1.2f;
        V normal=norm(center-eye,Y);
        float dist=len(center-eye);
        float avoidance=ease(3.8f,.3f,dist);
        center+=norm(normal+Y*.9f,Y)*(1.73f*avoidance);
        V gaze=norm(V{cosf(swing),-.061f,-sinf(swing)});
        V study=norm(lerp(gaze,norm(eye-center),ease(16,3,dist)*.94f),gaze);
        return {center,study,.21f*sinf(swing)*cosf(.5f*t),scan};
    }
    bool activeAt(double t)const{
        return cosf(float(fmod(t*.67+phase,tau)))>.875f;
    }
};
inline bool inspected(Cell c,u64 seed){
    return c== -CZ||(c!=Cell{}&&hashCell(c,seed+7121)%7<2);
}
inline Scout makeScout(V hub,Cell c,u64 seed){
    u64 code=hashCell(c,seed+52417);
    Rng r{code};
    return {hub,code,c== -CZ?1.06f:r.range(.46f,1.21f),c== -CZ?1.19f:r.range(0,tau)};
}
} // namespace gs
