#pragma once
#include "blocks.hpp"

namespace gs {

// A clear return path and two accessible pieces of equipment are required.
// The survey includes the reach of the wings and the runner's headroom.
struct Inspection {
    static bool permitted(const Chunk& ch,const Scout& drone){
        V middle=drone.middle();
        float radius=len(drone.to-drone.from)*.5f+5.2f;
        float sweep=drone.size*1.658f+.318f;
        auto clear=[&](const Solid& s){
            if(!s.near(middle,radius))return true;
            V dir=norm(drone.to-drone.from);
            if(!collide(drone.from+Y*3.62f-dir*3.25f,dir,len(drone.to-drone.from)+6.5f,4.17f,s))return true;
            for(int i=0;i<64;i++){
                float a=tau*i/64.f;
                V p=drone.site(sinf(a),cosf(a));
                if(collide(p-Y*(sweep+.1f),Y,sweep*2+.2f,sweep,s))return false;
            }
            return true;
        };
        for(auto& s:ch.shapes)if(!clear(s))return false;
        for(auto& s:ch.fittings)if(!clear(s))return false;
        for(auto& lift:ch.lifts){
            Solid shaft(lift.foot+Y*(lift.rise*.5f+1.65f)+lift.face.z*.86f,
                        {4.52f,lift.rise+13.13f,6.79f},lift.face);
            if(!clear(shaft))return false;
        }
        if(ch.activeFreight&&!clear(Solid({0,ch.route.rise-5.f,0},{24.f,14.23f,50.55f})))return false;
        for(auto& chain:ch.sorters)if(!clear(chain.boundary()))return false;
        for(auto& chain:ch.spindles)if(!clear(chain.boundary()))return false;
        for(auto& bale:ch.bales)if(!clear(bale.boundary()))return false;
        bool ok=true;
        for(auto& r:ch.roads)if(r.near(middle,radius)){
            r.pieces(middle,radius,[&](const Solid& s){if(ok&&!clear(s))ok=false;});
            if(!ok)return false;
        }
        return true;
    }
    static void assign(Chunk& ch,u64 seed){
        if(ch.id!=Cell{}&&ch.id!=-CZ&&hashCell(ch.id,seed+7121)%7>=3)return;
        if(!ch.cutters.empty()||!ch.wheels.empty()||!ch.porters.empty()||!ch.presses.empty())return;
        std::array<V,19> points{};
        int count=0;
        for(auto& s:ch.shapes){
            if(s.kind!=Kind::Vent&&s.kind!=Kind::Load&&s.kind!=Kind::Counter&&s.kind!=Kind::Tank)continue;
            V top=s.c+Y*s.bound.y;
            if(std::min(s.bound.x,s.bound.z)<.464f||fabsf(top.x)>28.68f||
               fabsf(top.z)>30.14f||top.y< -14.48f||top.y>75.f)continue;
            if(s.form==Solid::Form::Cylinder&&fabsf(s.b.z.y)<.999f)continue;
            if(s.form==Solid::Form::Box&&fabsf(s.b.y.y)<.999f)continue;
            if(s.kind==Kind::Vent&&(s.key&Lift))continue;
            points[count++]=top;
            if(count==int(points.size()))break;
        }
        if(count<2)return;
        int tested=0;
        for(int i=0;i<count;i++)for(int j=i+1;j<count;j++){
            V a=points[i],b=points[j],d=b-a;
            float gap=len(reject(d,Y));
            if(gap<5.3f||gap>23.92f||fabsf(d.y)>std::min(6.3f,.52f*gap))continue;
            if(++tested>9)return;
            auto drone=makeScout(a,b,ch.id,seed);
            if(permitted(ch,drone)){ch.inspector=drone;return;}
        }
    }
};
} // namespace gs
