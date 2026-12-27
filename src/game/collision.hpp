#pragma once
#include "fold.hpp"
#include <span>

namespace gs {

enum class Kind : u8 {
    Concrete, Plate, Grate, Wall, Gate, Vault, Hull, Pipe, Carrier, Signal, Floor,
    Road, Bend, Tank, Housing, Workshop, Parapet, Vent, Curb, Rail, Hatch, Stair, Duct, Support, Load, Counter, Lamp, Store, Awning, Cabin, Power, Shopfront, Poster, Girder, Masonry, Glazing, Cornice, Atrium, Bar,
    Cladding, Trunk, Garden, Channel, Cask
};
struct Solid {
    V c, r; // Oriented box centre and half extents.
    Basis b;
    Kind kind=Kind::Concrete;
    unsigned key=0;
    V speed{}, bound{},angular{};
    enum class Form:u8 { Box,Face,Cylinder } form=Form::Box;
    Solid(V p,V size,Basis frame={},Kind k=Kind::Concrete,unsigned id=0)
        : c(p), r(size*.5f), b(frame), kind(k), key(id) {
        bound=abs3(b.x)*r.x + abs3(b.y)*r.y + abs3(b.z)*r.z;
    }
    static Solid face(V a,V d,V e,Kind kind,unsigned key){
        V center=(a+d+e)/3.f;
        Solid s(center,zero,{a-center,d-center,e-center},kind,key);
        for(int i=0;i<3;i++){
            V v=abs3(s.b.axis(i));
            s.bound={std::max(s.bound.x,v.x),std::max(s.bound.y,v.y),std::max(s.bound.z,v.z)};
        }
        s.r=s.bound;
        s.form=Form::Face;
        return s;
    }
    static Solid cylinder(V a,V d,float radius,Kind kind,unsigned key=0){
        Solid s((a+d)*.5f,{radius*2,radius*2,len(d-a)},Basis::along(d-a),kind,key);
        s.form=Form::Cylinder;
        return s;
    }
    V point(V q) const{return c+b*q;}
    Solid placed(Frame3 frame)const{
        Solid t=*this;
        t.c=frame.point(c);
        t.b=frame.b*b;
        t.bound=abs3(frame.b.x)*bound.x+abs3(frame.b.y)*bound.y+abs3(frame.b.z)*bound.z;
        t.speed=frame.b*speed;
        t.angular=frame.b*angular;
        if(stairs())t.localUp=frame.b*localUp;
        return t;
    }
    V localUp=Y;
    V velocityAt(V q)const{return speed+cross(angular,q-c);}
    V turnWith(V dir,float dt)const{
        if(len2(angular)<1.e-10f)return dir;
        float rate=len(angular);
        return rotate(dir,angular/rate,rate*dt);
    }
    // Speed is the change in the centre over this tick. A planted point
    // must orbit that centre as well, especially through a long turn.
    V carry(V q,float dt)const{
        V travel=speed*dt;
        if(len2(angular)<1.e-10f)return q+travel;
        return c+turnWith(q-c+travel,dt);
    }
    bool stairs()const{return kind==Kind::Stair&&(key&(1u<<25));}
    int risers()const{return std::max(1,int(key&255u));}
    V treadAt(V p)const{
        if(!stairs())return p;
        float t=sat((dot(p-c,b.z)+r.z)/(2*r.z));
        float unit=dot(b.z,localUp)*2*r.z/risers();
        return p+localUp*(unit*(std::min(risers()-1,int(t*risers()))+1.f-t*risers()));
    }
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

inline V nearest(V p,V a,V b,V c){
    V ab=b-a,ac=c-a,ap=p-a;
    float u=dot(ap,ab),v=dot(ap,ac);
    if(u<=0&&v<=0)return a;
    V bp=p-b;
    float w=dot(bp,ab),x=dot(bp,ac);
    if(w>=0&&x<=w)return b;
    float z=u*x-w*v;
    if(z<=0&&u>=0&&w<=0)return lerp(a,b,u/std::max(1.e-9f,u-w));
    V cp=p-c;
    float y=dot(cp,ab),t=dot(cp,ac);
    if(t>=0&&y<=t)return c;
    float j=y*v-u*t;
    if(j<=0&&v>=0&&t<=0)return lerp(a,c,v/std::max(1.e-9f,v-t));
    float k=w*t-y*x;
    if(k<=0&&x>=w&&y>=t)return lerp(b,c,(x-w)/std::max(1.e-9f,x-w+y-t));
    return a+(ab*j+ac*z)/std::max(1.e-10f,k+j+z);
}
inline std::pair<V,V> closestEdges(V a,V b,V c,V d){
    V u=b-a,v=d-c,w=a-c;
    float x=std::max(len2(u),.0000001f),y=std::max(len2(v),.0000001f);
    float uv=dot(u,v),uw=dot(u,w),vw=dot(v,w);
    float det=x*y-uv*uv;
    float i=det>1.e-9f?sat((uv*vw-uw*y)/det):0.f;
    float j=sat((vw+i*uv)/y);
    i=sat((j*uv-uw)/x);
    return {a+u*i,c+v*j};
}
inline Contact faceContact(V center,V axis,float span,float radius,const Solid& s,float margin){
    V a=s.b.x,b=s.b.y,c=s.b.z,m=center-s.c;
    V n=norm(cross(b-a,c-a));
    if(dot(n,m-a)<0)n=-n;
    float sep=dot(m-a,n)-fabsf(dot(axis,n))*span;
    if(sep>=radius+margin)return {};
    V lower=m-axis*span,upper=m+axis*span;
    V point=lower,q=nearest(point,a,b,c);
    float best=len2(point-q);
    auto update=[&](V x,V y){
        float d=len2(x-y);
        if(d<best){best=d;point=x;q=y;}
    };
    update(upper,nearest(upper,a,b,c));
    float rate=dot(axis,n);
    if(fabsf(rate)>1.e-6f){
        float t=dot(a-m,n)/rate;
        if(fabsf(t)<span){
            V p=m+axis*t;
            update(p,nearest(p,a,b,c));
        }
    }
    for(int k=0;k<3;k++){
        auto [first,second]=closestEdges(lower,upper,s.b.axis(k),s.b.axis((k+1)%3));
        update(first,second);
    }
    if(best>=sq(radius+margin))return {};
    float d=sqrtf(best);
    if(d<.00006f)return {n,s.c+q,radius-sep,&s};
    return {(point-q)/d,s.c+q,radius-d,&s};
}
inline V capped(V p,V r){
    V v=limit({p.x,p.y,0},r.x);v.z=std::clamp(p.z,-r.z,r.z);return v;
}
// Minimize squared distance from the capsule axis to the box. In the box's frame
// the derivative is continuous and piecewise linear, even at an oblique corner.
inline Contact collide(V feet,V up,float h,float radius,const Solid& s,float extra=0){
    V center=feet+up*(.5f*h);
    if(!s.near(center,h*.5f+extra))return {};
    float a=std::max(0.f,.5f*h-radius);
    if(s.form==Solid::Form::Face)return faceContact(center,up,a,radius,s,extra);
    V c=s.b.local(center-s.c), axis=s.b.local(up);
    bool drum=s.form==Solid::Form::Cylinder;
    V broad=abs3(c)-abs3(axis)*a-s.r;
    float reach=radius+extra;
    if(broad.x>=reach||broad.y>=reach||broad.z>=reach)return {};
    float t=0;
    if(fabsf(axis.y)>.9999999f)t=std::clamp(-c.y*axis.y,-a,a);
    else if(fabsf(axis.x)>.9999999f)t=std::clamp(-c.x*axis.x,-a,a);
    else if(fabsf(axis.z)>.9999999f)t=std::clamp(-c.z*axis.z,-a,a);
    else{
        auto derivative=[&](float q){V p=c+axis*q;return dot(p-(drum?capped(p,s.r):clamp3(p,s.r)),axis);};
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
    V p=c+axis*t, q=drum?capped(p,s.r):clamp3(p,s.r), delta=p-q;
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
        if(s.form==Solid::Form::Face){
            V a=s.b.x,ab=s.b.y-a,ac=s.b.z-a;
            V h=cross(dir,ac);float det=dot(ab,h);
            if(fabsf(det)<1.e-8f)continue;
            V ap=origin-s.c-a;
            float u=dot(ap,h)/det;
            if(u<-.00001f||u>1.00001f)continue;
            V k=cross(ap,ab);
            float v=dot(dir,k)/det,t=dot(ac,k)/det;
            if(v<-.00001f||u+v>1.00001f||t<0||t>=best.t)continue;
            best={origin+dir*t,norm(cross(ab,ac))*sign(det),t,&s};
            continue;
        }
        V p=s.b.local(origin-s.c), v=s.b.local(dir);
        if(s.form==Solid::Form::Cylinder){
            float a=sq(v.x)+sq(v.y),b=p.x*v.x+p.y*v.y,c=sq(p.x)+sq(p.y)-sq(s.r.x);
            float det=b*b-a*c;
            if(det>=0.f&&a>1.e-7f){
                float t=(-b-sqrtf(det))/a;
                V hit=p+v*t;
                if(t>=0&&t<best.t&&fabsf(hit.z)<=s.r.z)
                    best={origin+dir*t,s.b*norm(V{hit.x,hit.y,0}),t,&s};
            }
            if(fabsf(v.z)>1.e-7f){
                float t=(-sign(v.z)*s.r.z-p.z)/v.z;
                V hit=p+v*t;
                if(t>=0.f&&t<best.t&&sq(hit.x)+sq(hit.y)<=sq(s.r.x))
                    best={origin+dir*t,-sign(v.z)*s.b.z,t,&s};
            }
            continue;
        }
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

// Fit a hand or a shoe to the finite face under a known contact.
// Slide towards the post, leaving room for the pad where possible.
// Probe it again so a corner, round column or hole cannot supply a
// fictitious contact on the plane extending beyond the object.
inline RayHit fitPad(const RayHit& face,V aim,float margin){
    if(!face)return {};
    const Solid& s=*face.hit;
    V n=face.normal;
    V at=aim+n*dot(face.point-aim,n);
    if(s.form==Solid::Form::Box){
        for(int k=0;k<3;k++){
            V side=s.b.axis(k);
            if(fabsf(dot(side,n))>.99f)continue;
            float half=component(s.r,k);
            float safe=half-std::min(half*.47f,margin);
            float reach=dot(at-s.c,side);
            at+=side*(std::clamp(reach,-safe,safe)-reach);
        }
    }else if(s.form==Solid::Form::Cylinder){
        float cap=dot(n,s.b.z);
        if(fabsf(cap)>.99f)
            at=s.c+s.b.z*(s.r.z*cap)+limit(reject(at-s.c,s.b.z),s.r.x*.65f);
        else{
            V side=norm(cross(n,s.b.z));
            float h=std::max(0.f,s.r.z-margin);
            float d=std::clamp(dot(at-s.c,side),-.316f*s.r.x,.316f*s.r.x);
            at=s.c+s.b.z*std::clamp(dot(at-s.c,s.b.z),-h,h)+n*s.r.x+side*d;
        }
    }
    return ray(at+n*.103f,-n,.25f,Scene(&s,1));
}

inline bool clear(V p,V up,float h,float radius,Scene scene,float tolerance=.003f){
    for(const auto& solid:scene)if(collide(p,up,h,radius,solid).depth>tolerance)return false;
    return true;
}

} // namespace gs
