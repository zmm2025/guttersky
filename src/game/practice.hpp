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

// A reproducible run for testing the transfer off a scheduled post car.
// Positions here are sight lines and input goals only. The runner has no
// privileged movement or placement after the initial spawn.
inline void atPost(Game &g){
    g.haulTime=1.77;
    g.r.p={1.04f,1.804f,22.36f};
    g.r.forward=X;g.r.pitch=-.105f;
    g.city.refresh(g.r.p,true);
    g.city.moving(g.r.p,g.haulTime,g.haulTime);
}
struct DeliveryRun {
    int stage=0;
    Input input(Game& g){
        auto& r=g.r;
        V p=Fold::frame({},g.city.origin).point(r.p);
        V goal={13.04f,1.8f,22.38f},aim=X;
        float run=1.f;
        float t=g.clock;
        if(stage==0){
            // Coast the last metre as the doors close.
            if(p.x>11.24f||t>1.67f)stage++;
            aim={1,-.247f,-.033f};
        }
        if(stage==1){
            run=0;
            float turn=ease(1.6f,5.55f,t);
            float out=ease(7.f,8.88f,t);
            float yaw=lerp(-2.49f*turn,.615f,out);
            V chest={cosf(yaw),-.18f+.36f*sinf((t-2.1f)*1.05f),sinf(yaw)};
            aim=chest;
            if(p.y>=31.76f&&t>8.73f)stage=2;
        }
        if(stage>=2&&stage<=5){
            V goals[]={{16.05f,31.82f,22.3f},{16.21f,31.82f,24.84f},
                {29.04f,31.82f,24.92f},{29.15f,31.82f,14.52f}};
            if(len2(reject(goals[stage-2]-p,Y))<sq(stage==2?.52f:1.05f))stage++;
            if(stage<6){
                goal=goals[stage-2];
                aim=norm(reject(goal-p,Y))+V{0,-.235f,0};
                run=stage==2?.49f:stage==3?.53f:.76f;
            }
        }
        if(stage>=6){
            auto& ch=g.city.get({});
            auto& bridge=*std::find_if(ch.roads.begin(),ch.roads.end(),[](auto& a){
                return a.points.front().p.y>31.f&&a.points.front().p.x>29.f;
            });
            int n=int(bridge.points.size());
            int k=0;
            while(k<n-1&&bridge.points[k].p.x<p.x+2.f)k++;
            goal=bridge.points[k].p;
            aim=norm(reject(bridge.points[std::min(k+2,n-1)].p-p,Y),X)-Y*.09f;
            if(p.x>=bridge.points[n-1].p.x-2.f){run=0;stage=7;aim={.21f,.47f,-1.f};}
        }
        return steer(r,goal-p,aim,run);
    }
};


inline void atFactory(Game& g){
    g.haulTime=0;
    g.r.p={31.23f,.404f,-24.72f};
    g.r.forward=Z;g.r.pitch=-.38f;
    g.city.refresh(g.r.p,true);g.city.moving(g.r.p,0,0);
}
struct StopRun {
    int phase=0;
    bool jumped=false;
    float departure=34.33f;
    Input input(Game& g){
        Runner& r=g.r;
        if(phase==0&&r.p.z>-3.04f)phase++;
        if(phase==1&&r.p.x>departure)phase++;
        if(phase==2&&(r.p.x>37.69f||r.p.x<0))phase++;
        if(phase==3&&r.carrier)phase++;
        if(phase==0){
            float turn=ease(-8.f,-2.73f,r.p.z);
            return steer(r,V{31.31f,r.p.y,-1.72f}-r.p,{.84f*turn,-.52f+.42f*turn,1.f-.59f*turn},1.f);
        }
        if(phase==1||phase==2){
            V goal={40.22f,-12.62f,10.86f};
            V look=lerp(V{.94f,-.22f,.59f},V{.88f,-.35f,-.45f},ease(31.f,37.f,r.p.x));
            auto in=steer(r,goal-r.p,look,.96f);
            if(phase==2&&r.grounded&&!jumped)jumped=in.jump=true;
            return in;
        }
        float t=g.clock;
        V aim=norm(V{.51f*sinf(t*.44f)+ease(5.5f,3.01f,t)*.48f,.015f+.29f*sinf(t*.559f),-1.f});
        return steer(r,-Z,aim,0);
    }
};

struct RoofRun {
    bool jumped=false;
    static V approach(bool plant){return norm(plant?X+Z*.143f:-X-Z*.435f);}
    Input input(Game& game,bool plant){
        Runner& r=game.r;
        V dir=approach(plant);
        float x=plant?r.p.x:-r.p.x;
        V look=dir;
        if(plant){
            look.y=.15f+.57f*ease(6.2f,12.3f,x)-.98f*ease(12.4f,17.7f,x);
            look.z-=.68f*ease(17.f,24.f,x);
        }else{
            look.y=.204f+.191f*ease(1.f,4.f,x)-.636f*ease(4.51f,7.8f,x);
            look.z+=.25f*ease(6.9f,11.f,x);
        }
        Input in=steer(r,dir,look,ease(plant?26.3f:9.13f,plant?22.2f:6.23f,x));
        if(!jumped&&x>(plant?7.04f:3.36f)&&r.grounded)jumped=in.jump=true;
        in.jumpDown=jumped&&x<(plant?15.28f:8.2f);
        return in;
    }
};

} // namespace gs
