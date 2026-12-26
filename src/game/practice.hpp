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
// Follow the public access ramp, leave the stick centred through the drum,
// then cross the unloading yard. No camera or velocity overrides.
inline Input inversion(const Game& g){
    const Runner& r=g.r;
    V p=r.p+offset(g.city.origin);
    float n=-p.z;
    if(n<9.f){
        V path=p.x>-10.f?V{-15.2f,0,1.f}:V{-15.1f,0,-6.6f};
        if(n>3.8f)path={-15.f,0,-10.4f};
        V gaze=norm(lerp(V{-1.f,-.14f,-.46f},V{0.f,-.13f,-1.f},ease(5.f,14.f,-p.x)));
        return steer(r,path-p,gaze);
    }
    if(n<67.f){
        const Basis &frame=r.gravity.frame;
        if(!r.gravity.live)return steer(r,V{-15.f,0,-16.f}-p,V{0,-.17f,-1});
        return steer(r,frame.z,frame.z-frame.y*.162f);
    }
    V goal=n<79?V{-14.6f,0,-82.1f}:V{-.1f,0,-83.36f};
    V gaze=norm(lerp(V{.45f,-.13f,-1},V{1,-.16f,-.15f},ease(67,76,n)));
    return steer(r,goal-p,gaze,p.x<-1.8f?1.f:0.f);
}
inline Input pumpRun(const Game& game){
    auto &r=game.r;
    V p=r.p;
    float n=-p.z;
    V target;
    if(n<10.35f)target={5.87f,0,-11.24f};
    else if(n<21.5f)target={6.77f,0,-23.6f};
    else if(n<35.1f)target={6.52f,0,-38.23f};
    else if(n<39.5f)target={5.99f,0,-40.57f};
    else if(n<51.77f){
        float t=atan2f(9.32f-p.x,46.43f+p.z)+.395f;
        target=V{9.32f-6.79f*sinf(t),0,-46.43f+6.79f*cosf(t)};
    }else if(n<56.36f)target={7.48f,0,-58.78f};
    else if(n<62.f)target={4.49f,0,-63.78f};
    else target={1.27f,0,-77.9f};
    V dir=reject(target-p,Y);
    Input in=steer(r,dir,dir-Y*(.185f*len(dir)),n<76?1.f:0.f);
    in.jump=n>10.45f&&n<12.7f&&r.grounded;
    in.jumpDown=n>7.24f&&n<17.23f;
    return in;
}
inline Input shaftRun(const Game& g){
    auto &r=g.r;
    V p=r.p+offset(g.city.origin);
    float top=span.y+hubOffset(CY,g.city.seed).y;
    V target=p.y>top-.88f?V{3.31f,0,4.7f}:V{13.48f,0,8.41f};
    V direction=reject(target-p,Y);
    float strength=sat((len(direction)-.49f)*.54f);
    if(!r.grounded&&p.y<top-.88f)strength=0;
    V face=lerp(V{1,-.21f,.37f},V{.03f,.48f,-1.f},ease(0.f,12.f,p.y));
    face=lerp(face,V{-.94f,-.42f,-.36f},ease(top-13.f,top+2.f,p.y));
    auto in=steer(r,direction,face,strength);
    in.jump=r.grounded&&p.y<1&&p.x>11.92f;
    return in;
}
inline Input freightRun(const Game& g){
    auto &r=g.r;V p=r.p;
    auto load=hauler({},g.city.seed);
    float n=-p.z;
    if(p.x<4.8f&&n<4)
        return steer(r,V{6,0,-2.f}-p,{1.f,-.15f,-.47f});
    if(p.x<20.75f&&n<10){
        V gaze=lerp(V{1,.18f,-.26f},V{.42f,-.11f,-1},ease(14,21,p.x));
        return steer(r,V{24.1f,0,-5.9f}-p,gaze);
    }
    // A boarding decision observes the hauler. Its schedule is never reset
    // or held up by a runner, even in a scripted capture.
    float arrival=load.advance(g.haulTime+.62);
    if(n<16.5f&&!r.carrier){
        bool departing=arrival<2.65f||n>9.f||!r.grounded;
        V goal=departing?V{23.6f,0,-18}:V{23.6f,0,-4.75f};
        Input in=steer(r,goal-p,V{.066f,-.19f,-1},departing?1:sat(len(reject(goal-p,Y))*.46f));
        in.jump=departing&&n>7.f&&r.grounded;
        return in;
    }
    if(n<54.7f){
        V at=load.at(g.haulTime);
        V q=at+V{-1.88f,0,-4.57f}-p;
        float peek=ease(6.f,14.f,arrival)*ease(23.f,18.f,arrival);
        V look={-.09f-1.4f*peek,-.14f-.37f*peek,-1.f};
        if(arrival>27.f)q=V{23.68f,0,-64}-p;
        return steer(r,q,look,sat((len(reject(q,Y))-.36f)*.42f));
    }
    if(n<64.35f){
        Input in=steer(r,V{24.1f,0,-66.f}-p,V{-.17f,-.29f,-1.f});
        in.jump=r.carrier&&n>55.1f;
        return in;
    }
    V target=(p.x>18.5f?V{16.f,0,-65.93f}:p.x>12.5f?V{10.87f,0,-71.f}:V{4.86f,0,-75.98f})-p;
    return steer(r,target,V{-.87f,-.32f,-.5f},p.x>4.8f?1.f:0.f);
}
} // namespace gs
