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
} // namespace gs
