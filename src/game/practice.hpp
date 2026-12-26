#pragma once
#include "run.hpp"
namespace gs {
inline Input steer(const Runner& r,V desired,V aim,float strength=1.f){
    V along=norm(reject(desired,r.up),r.forward);
    V gaze=norm(aim,r.forward);
    float yaw=atan2f(dot(gaze,r.right()),dot(gaze,r.forward));
    float tilt=asinf(std::clamp(dot(gaze,r.up),-.998f,.998f));
    Input input{};
    input.lookX=std::clamp(yaw*.086f,-.036f,.036f);
    input.lookY=std::clamp((r.pitch-tilt)*.074f,-.028f,.028f);
    V dir=rotate(along,r.up,input.lookX);
    input.advance=dot(dir,r.forward)*strength;
    input.sideways=dot(dir,r.right())*strength;
    return input;
}
// Observation-only playtest inputs. A change in the independent work
// schedule changes when a runner approaches the loading dock.
inline bool delivered(const Game& g){
    return g.city.origin==-CZ&&g.r.grounded&&!g.r.carrier&&g.r.p.z<-26.f&&g.r.p.y> -1.5f;
}
inline Input freightRun(const Game& game){
    const Runner& r=game.r;
    if(game.city.origin==Cell{}){
        auto in=rehearsal(game);
        in.jumpDown=in.jump;
        if(r.p.z< -32.f)in.sideways=std::clamp(.36f*(1.6f+.198f*(r.p.z+32.f)-r.p.x),-.37f,.37f);
        return in;
    }
    V p=r.p;
    Hauler h=Borough::worker(-CZ,game.city.seed);
    float s=h.advance(game.haulTime+.55);
    if(p.z>16.6f&&!r.carrier){
        bool depart=s<2.61f||p.z<25.9f||!r.grounded;
        V goal=depart?V{-2.f,0.f,17.f}:V{-2.f,0.f,28.44f};
        float hold=sat((len(reject(goal-p,Y))-.18f)*.56f);
        Input in=steer(r,goal-p,V{.1f,-.21f,-1.f},depart?1.f:hold);
        in.jump=depart&&p.z<27.25f&&r.grounded;
        return in;
    }
    if(p.z>-17.62f){
        V aim=h.at(game.haulTime)+V{-1.86f,0,-4.39f}-p;
        float glance=ease(6,12,s)*ease(25,21,s);
        if(s>26.9f)aim=V{-2.08f,0,-29.14f}-p;
        return steer(r,aim,{.05f+1.56f*glance,-.11f-.32f*glance,-1},sat((len(reject(aim,Y))-.28f)*.48f));
    }
    Input in=steer(r,V{-2.f,0,-30.26f}-p,V{.03f,-.15f,-1},sat((-28.13f-p.z)*-.55f));
    in.jump=r.carrier&&p.z<-17.65f;
    return in;
}
} // namespace gs
