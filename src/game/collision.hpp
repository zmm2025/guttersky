#pragma once
#include "math.hpp"
#include <span>

namespace gs {

enum class Kind : u8 {
    Concrete, Plate, Grate, Wall, Gate, Vault, Hull, Pipe, Carrier, Signal, Floor
};
struct Solid {
    V c, r; // Oriented box centre and half extents.
    Basis b;
    Kind kind=Kind::Concrete;
    unsigned key=0;
    V speed{}, bound{};
    Solid(V p,V size,Basis frame={},Kind k=Kind::Concrete,unsigned id=0)
        : c(p), r(size*.5f), b(frame), kind(k), key(id) {
        bound=abs3(b.x)*r.x + abs3(b.y)*r.y + abs3(b.z)*r.z;
    }
    V point(V q) const{return c+b*q;}
    bool near(V p,float margin) const{
        V d=abs3(p-c)-bound;
        return d.x<margin && d.y<margin && d.z<margin;
    }
};
using Scene=std::span<const Solid>;
struct Contact {
    V n{}, point{};
    float depth=0;
    const Solid* hit=nullptr;
    explicit operator bool() const{return hit!=nullptr;}
};

// Minimize squared distance from the capsule axis to the box. In the box's frame
// the derivative is continuous and piecewise linear, even at an oblique corner.
inline Contact collide(V feet,V up,float h,float radius,const Solid& s,float extra=0){
    V center=feet+up*(.5f*h);
    if(!s.near(center,h*.5f+extra))return {};
    V c=s.b.local(center-s.c), axis=s.b.local(up);
    float a=std::max(0.f,.5f*h-radius);
    V broad=abs3(c)-abs3(axis)*a-s.r;
    float reach=radius+extra;
    if(broad.x>=reach||broad.y>=reach||broad.z>=reach)return {};
    float t=0;
    if(fabsf(axis.y)>.9999999f)t=std::clamp(-c.y*axis.y,-a,a);
    else if(fabsf(axis.x)>.9999999f)t=std::clamp(-c.x*axis.x,-a,a);
    else if(fabsf(axis.z)>.9999999f)t=std::clamp(-c.z*axis.z,-a,a);
    else{
        auto derivative=[&](float q){V p=c+axis*q;return dot(p-clamp3(p,s.r),axis);};
        if(derivative(-a)>=0)t=-a;
        else if(derivative(a)<=0)t=a;
        else{
            float lo=-a,hi=a;
            for(int i=0;i<12;i++){
                float m=(lo+hi)*.5f;
                if(derivative(m)<0)lo=m;else hi=m;
            }
            t=(hi+lo)*.5f;
        }
    }
    V p=c+axis*t, q=clamp3(p,s.r), delta=p-q;
    float d2=len2(delta);
    if(d2>=reach*reach)return {};
    if(d2>.00000001f){
        float d=sqrtf(d2);
        return {s.b*(delta/d),s.point(q),radius-d,&s};
    }
    // A discontinuous move such as a reset can place the centre line inside.
    V pen=s.r+abs3(axis)*a-abs3(c);
    int i=(pen.x<pen.y && pen.x<pen.z)?0:(pen.y<pen.z?1:2);
    V n=s.b.axis(i)*sign(component(c,i));
    return {n,s.point(q),component(pen,i)+radius,&s};
}

struct RayHit {
    V point{},normal{};
    float t{};
    const Solid *hit=nullptr;
    explicit operator bool() const{return hit!=nullptr;}
};
inline RayHit ray(V origin,V dir,float distance,Scene scene,const Solid* ignore=nullptr){
    RayHit best{{},{},distance};
    for(const Solid& s:scene){
        if(&s==ignore || !s.near(origin,best.t+.001f))continue;
        V p=s.b.local(origin-s.c), v=s.b.local(dir);
        float t0=-1.e8f,t1=best.t;
        V normal{};
        for(int i=0;i<3;i++){
            float u=component(p,i), w=component(v,i), r=component(s.r,i);
            if(fabsf(w)<1.e-6f){
                if(fabsf(u)>r){t1=-1.e9f;break;}
                continue;
            }
            float a=(-sign(w)*r-u)/w,b=(sign(w)*r-u)/w;
            if(a>t0){t0=a;normal=s.b.axis(i)*(-sign(w));}
            t1=std::min(t1,b);
            if(t1<t0)break;
        }
        if(t1>=t0 && t0>=0 && t0<best.t)best={origin+dir*t0,normal,t0,&s};
    }
    return best;
}

inline bool clear(V p,V up,float h,float radius,Scene scene,float tolerance=.003f){
    for(const auto& solid:scene)if(collide(p,up,h,radius,solid).depth>tolerance)return false;
    return true;
}

} // namespace gs
