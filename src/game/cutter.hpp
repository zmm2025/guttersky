#pragma once
#include "collision.hpp"

namespace gs {

// The cutting head traverses the same rail twice per pass. The deck and
// drum belong to one carriage. Its clock keeps running outside the room.
struct Cutter {
    V pivot{};
    Basis rail{};
    u32 id=0;
    float delay=0;
    static constexpr double period=20.4;
    static constexpr float width=6.12f,length=7.38f;
    float phase(double time)const{
        double t=fmod(time+delay,period);
        return float((t<0?t+period:t)/period);
    }
    float traverse(double time)const{return -14.18f*cosf(tau*phase(time));}
    V at(double time)const{return pivot+rail.z*traverse(time);}
    float bite(double time)const{return sq(sinf(phase(time)*tau));}
    V tool(double time)const{return at(time)+rail.x*(6.285f+1.043f*bite(time))-Y*1.657f;}
    template<class Emit>void parts(double time,double last,Emit emit)const{
        V base=at(time),head=tool(time);
        float dt=float(time-last);
        V rate=dt>0?(base-at(last))/dt:zero;
        auto hull=[&](V at,V size,u32 index){
            Solid part(at,size,rail,Kind::Carrier,id+index);
            part.speed=rate;
            emit(part);
        };
        hull(base-Y*1.536f,{width,3.072f,length},0);
        hull(base+rail.x*2.161f+Y*.562f,{1.782f,1.124f,4.152f},1);
        hull(base+rail.x*4.33f-Y*1.61f,{2.76f,1.87f,3.14f},2);
        Solid drum=Solid::cylinder(head-rail.z*2.54f,head+rail.z*2.54f,2.288f,Kind::Carrier,id+3);
        drum.speed=dt>0?(head-tool(last))/dt:zero;
        emit(drum);
    }
};
} // namespace gs
