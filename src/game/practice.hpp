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
// Deterministic controls for replaying the left route through the physics and
// presentation paths, including the ordinary targeting and binding tests.
inline Input inversion(const Game& g){
    const Runner& r=g.r;
    V p=r.p+offset(g.city.origin);
    float n=-p.z;
    if(n<22&&r.up.y>.98f){
        V aim=lerp(V{-1,-.21f,-.26f},V{-.62f,.105f,-1},ease(3,12,-p.x));
        V guide=p.x>-10.6f?V{-14.2f,.1f,.22f}:V{-14.6f,.1f,-6.15f};
        Input in=steer(r,guide-p,aim);
        in.flip=n>3.f&&r.gravity.range>0;
        return in;
    }
    if(r.up.x>.9f){
        V path=V{0,6.38f,-17.f}-p;
        V gaze=lerp(V{-.12f,.35f,-1.f},V{.03f,.68f,-1.f},ease(10,15,n));
        Input in=steer(r,path,gaze);
        in.flip=r.grounded&&n>14.25f&&r.gravity.range>0;
        return in;
    }
    if(r.up.y<-.9f){
        Input in=steer(r,V{-13.64f,0,-27.f}-p-Z*std::max(0.f,n-21.f),V{.12f,.21f,-1.f});
        in.restore=n>29.8f;
        return in;
    }
    V goal=n<37?V{-13.7f,0,-42}:n<48?V{-12,0,-51}:n<63?V{-7,0,-71}:V{-2,0,-78};
    V look=lerp(V{.05f,-.35f,-1},V{.38f,-.165f,-1},ease(36,58,n));
    Input in=steer(r,goal-p,look,n<76?1.f:0.f);
    in.jump=n>40&&n<43&&r.grounded;
    in.duck=n>35.f&&n<39.35f;
    return in;
}
} // namespace gs
