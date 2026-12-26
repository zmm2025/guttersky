#pragma once
#include "collision.hpp"

namespace gs {

// A lift is a counterweighted delivery cage. Its clock does not depend on
// who is riding it. Stations are measured at the roof of the cage.
struct LiftCar {
    V foot{};
    Basis face{};
    float rise=31.f;
    float phase=0;
    u32 id=0;
    static constexpr float stop=3.85f;
    static constexpr float speed=5.45f;
    static constexpr float ramp=1.16f;
    static constexpr float width=3.58f, depth=4.34f, h=3.62f;
    float leg()const{return stop+rise/speed+ramp;}
    float travel(double clock)const{
        float end=leg();
        float t=float(fmod(clock+phase,2.*end));
        if(t<0)t+=2*end;
        // Dwell at each landing, then ramp up to a constant cable speed.
        bool returning=t>=end;
        if(returning)t-=end;
        float ride=end-stop;
        float d=std::max(0.f,t-stop);
        float pos=d<ramp?speed*.5f*d*d/ramp:d>ride-ramp?
            rise-speed*.5f*sq(ride-d)/ramp:speed*(d-.5f*ramp);
        return returning?rise-pos:pos;
    }
    V at(double time)const{return foot+face.y*travel(time);}
    V ballast(double time)const{return foot+face.y*(rise-travel(time)-2.44f)+face.z*3.17f;}
    bool still(double clock)const{
        float t=float(fmod(clock+phase,leg()));
        return (t<0?t+leg():t)<stop;
    }
    template<class Emit> void parts(double time,double last,Emit emit)const{
        float dt=float(time-last);
        V p=at(time);
        Solid car(p-face.y*(h*.5f),{width,h,depth},face,Kind::Carrier,id);
        car.speed=dt>0?(p-at(last))/dt:zero;
        emit(car);
        Solid weight(ballast(time),{2.44f,4.21f,.89f},face,Kind::Carrier,id^2u);
        weight.speed=-car.speed;
        emit(weight);
    }
};

// Trays hang from pivots on two parallel chains. The decks stay
// level over the sprockets. Equal spacing is measured along the chain,
// so the two straight runs and the two semicircles meet at cable speed.
template<bool rolls>struct Paternoster {
    V axle;
    float rise;
    u32 id;
    static constexpr int slots=rolls?20:12;
    static constexpr V tray=rolls?V{6.276f,3.56f,3.628f}:V{2.744f,1.36f,2.16f};
    static constexpr float radius=rolls?4.127f:2.036f,pace=rolls?4.51f:3.68f,gauge=rolls?3.328f:1.812f;
    float length()const{return 2*rise+tau*radius;}
    float distance(double t,int i=0)const{
        double len=length();
        double d=fmod(t*pace+len*(double(i)/slots),len);
        return float(d<0?d+len:d);
    }
    V center(double t,int i)const{
        float d=distance(t,i);
        if(d<rise)return axle+Y*d-Z*radius;
        d-=rise;
        if(d<pi*radius)return axle+Y*(rise+radius*sinf(d/radius))-Z*(radius*cosf(d/radius));
        d-=pi*radius;
        if(d<rise)return axle+Y*(rise-d)+Z*radius;
        d-=rise;
        return axle-Y*(radius*sinf(d/radius))+Z*(radius*cosf(d/radius));
    }
    V deck(double t,int i)const{return center(t,i)+Y*(tray.y*.5f);}
    float angle(double t)const{return float(fmod(t*double(pace)/double(radius),double(tau)));}
    Solid boundary()const{
        return Solid(axle+Y*(rise*.5f),{std::max(2*gauge+.41f,tray.x),rise+2*radius+tray.y,2*radius+tray.z},{},Kind::Carrier);
    }
    template<class Emit> void parts(double t,double last,Emit emit)const{
        float dt=float(t-last);
        for(int i=0;i<slots;i++){
            V p=center(t,i);
            Solid bin(p,tray,{},Kind::Carrier,id+u32(i));
            if(dt>0)bin.speed=(p-center(last,i))/dt;
            emit(bin);
        }
    }
};
using ParcelHoist=Paternoster<false>;
using WarpHoist=Paternoster<true>;
} // namespace gs
