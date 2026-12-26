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
    float progress(double sec)const{
        float n=float(fmod((sec+delay)/tempo,2.));
        if(n<0.f)n+=2;
        return n>1.f?2.f-n:n;
    }
    float advance(double sec)const{
        return ease(.054f,.926f,progress(sec))*31.f;
    }
    float working(double sec)const{
        float s=progress(sec);
        return std::max(ease(.105f,.023f,s),ease(.89f,.986f,s));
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
        float center=(j-.5f*(legs-1))*6.27f;
        float travel=(floorf(part)+swing-stagger)*stride;
        V p=local(side*rail(),bed+height,-20.f+center-travel);
        return {p,q,swing==0||swing==1};
    }
    struct Linkage {V hip,knee,ankle;};
    Linkage linkage(double sec,int j,float side)const{
        V ankle=foot(sec,j,side).p+Y*.65f;
        float lane=(j-.5f*(legs-1))/(legs-1);
        V socket=at(sec)+X*(side*width()*.78f)-Y*(4.28f+.29f*sinf(j*1.48f))+Z*(lane*length()*1.55f);
        float L=sqrtf(sq((rise-bed-4.6f)*.5f)+sq(4.5f)+2.3f);
        V knee=hinge(socket,ankle,X*side+Z*(lane*.52f),L*.91f,L*1.12f);
        return {socket,knee,ankle};
    }
    V connector(double sec)const{
        float s=progress(sec);
        return local(9.56f,rise-3.98f,s<.5f?-20.f:-51.f);
    }
    float charge(double sec)const{
        double phase=fmod((sec+delay)/tempo,2.);
        if(phase<0)phase+=2.;
        if(phase>1.96)return ease(1.96f,2.038f,float(phase));
        if(phase<.04)return ease(-.04f,.038f,float(phase));
        return ease(1.046f,.958f,float(phase));
    }
    template<class F> void joints(double t,double prev,F emit)const{
        float rate=t>prev?1.f/float(t-prev):0;
        int k=0;
        for(float side:{-1.f,1.f})for(int j=0;j<legs;j++){
            auto leg=linkage(t,j,side),was=linkage(prev,j,side);
            auto arm=[&](V a,V b,V u,V v,float radius){
                auto item=Solid::cylinder(a,b,radius,Kind::Carrier,u32(hash64(key+200+(++k)))|1u);
                item.speed=(item.c-(u+v)*.5f)*rate;
                item.angular=cross(norm(v-u),norm(b-a))*rate;
                emit(item);
            };
            arm(leg.hip,leg.knee,was.hip,was.knee,.902f);
            arm(leg.knee,leg.ankle,was.knee,was.ankle,.654f);
            auto pad=Solid(leg.ankle-Y*.218f,{2.4f,.87f,3.08f},{},Kind::Carrier,u32(hash64(key+200+(++k)))|1u);
            pad.speed=(leg.ankle-was.ankle)*rate;emit(pad);
        }
        V station=connector(t);
        float extension=working(t);
        if(extension>.006f){
            V inner=at(t)+V{width()+.17f,-3.98f,0};
            V plug=lerp(station,inner,extension);
            auto hose=Solid::cylinder(plug,station,.893f,Kind::Carrier,u32(hash64(key+999))|1u);
            V prevPlug=lerp(station,at(prev)+V{width()+.17f,-3.98f,0},working(prev));
            hose.speed=(plug-prevPlug)*(.5f*rate);
            emit(hose);
        }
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
    float delay=r.range(0.f,tempo*2);
    float h=main?6.15f:r.range(2.8f,9.4f);
    return {shift,key,tempo,delay,h,main?1.1f:r.range(.72f,1.18f),main?-17.f:r.range(-21.f,-12.8f),main?4:r.integer(3,4)};
}
struct Scout {
    V from;
    u64 key;
    float size,phase;
    struct Pose {V p,dir;float tilt,scan;};
    Pose at(double time)const{
        float t=float(fmod(time*.67+phase,tau*2.));
        float swing=t*1.5f;
        float scan=ease(.23f,.88f,cosf(t));
        float dip=.6f+.4f*sinf(t*4.5f);
        V center=from+V{3.57f*sinf(swing),3.76f+.54f*sinf(t*2)+dip*.18f,2.6f*cosf(swing)};
        center.y-=scan*.72f;
        V gaze=norm(V{cosf(swing),-.061f,-sinf(swing)});
        V reading=norm(V{.37f*cosf(t*3),-1.f,.57f*sinf(t*2)});
        return {center,norm(lerp(gaze,reading,scan),gaze),.21f*sinf(swing)*cosf(.5f*t),scan};
    }
    template<class F> void parts(double t,double prev,F emit)const{
        Pose pose=at(t),was=at(prev);
        float rate=t>prev?1.f/float(t-prev):0;
        V velocity=(pose.p-was.p)*rate;
        Basis frame=Basis::along(pose.dir).turn(pose.dir,pose.tilt);
        V center=pose.p+frame.y*(.13f*size);
        Solid body(center,V{.86f,.77f,1.04f}*size,frame,Kind::Carrier,u32(key)|1u);
        body.speed=velocity;
        body.angular=cross(was.dir,pose.dir)*rate;
        emit(body);
        for(float side:{-1.f,1.f}){
            V offset=frame.x*(side*.92f*size)-frame.z*(.12f*size);
            Solid wing(center+offset,V{.67f,.35f,1.01f}*size,frame,Kind::Carrier,
                u32(hash64(key+(side>0?1:2)))|1u);
            wing.speed=velocity+cross(body.angular,offset);wing.angular=body.angular;
            emit(wing);
        }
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
