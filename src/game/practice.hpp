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

// Turn through the atrium and take four flights to the upper garden.
struct GardenRun {
    int stage=0;
    static constexpr V stop[]={
        {-1.85f,0,-9.58f},{-12.32f,0,-10.f},{-19.24f,0,-11.13f},{-32.856f,0,-11.13f},
        {-32.856f,3.9675f,-22.85f},{-18.14f,7.935f,-22.85f},
        {-18.14f,11.9025f,-11.31f},{-30.22f,15.87f,-11.31f}
    };
    Input input(Game &game){
        Runner& r=game.r;
        constexpr int n=int(std::size(stop));
        if(stage>=n){
            auto stopInput=steer(r,-X,X*.33f-Z-Y*.814f,0);
            stopInput.lookX=std::clamp(stopInput.lookX,-.0185f,.0185f);
            return stopInput;
        }
        int i=stage;
        V delta=stop[i]-r.p;
        V heading=norm(reject(stop[i]-(i?stop[i-1]:V{0,0,3.5f}),Y));
        float remain=dot(delta,heading);
        if(remain<(i==n-1?1.54f:.76f))stage++;
        V along=i+1<n?norm(reject(stop[i+1]-stop[i],Y)):-X;
        V off=reject(reject(delta,Y),heading);
        auto aim=[&](float reach){
            float dist=std::clamp(remain,0.f,reach);
            return off+dist*heading+(reach-dist)*along;
        };
        float up=ease(-27.75f,-31.25f,r.p.x)*ease(0.f,2.1f,-r.p.z-10.44f);
        if(i>3)up=ease(15.69f,14.32f,r.p.y);
        return steer(r,aim(2.71f),norm(aim(4.77f))+Y*(up*.263f-.135f));
    }
};

// Start on the dispatch roof and walk out through the kitchen using
// ordinary movement input. All three lines reach the same river mouth.
struct SpillRun {
    enum Path {Stairs,Water,Orchard};
    int stage=0;
    bool finished=false;
    float distance=0;
    Input input(Game &game,Path path=Stairs){
        const auto& r=game.r;
        Frame3 world=Fold::frame({},game.city.origin);
        V foot=world.point(r.p);
        auto weir=Weir::plan(0,0,game.city.seed);
        Wetland marsh(weir,game.city.seed);
        if(finished)return steer(r,r.forward,-r.up*.29f+r.forward,0);
        if(foot.x<=-120.02f){
            auto here=weir.project(foot);
            distance=here.distance;
            if(distance>weir.length()-4.5f)finished=true;
            auto goal=[&](float look){
                float s=std::min(distance+look,weir.length());
                return world.local(marsh.place(s,-55.f).p)-r.p;
            };
            return steer(r,goal(4.8f),norm(goal(14.39f))+r.up*.062f);
        }
        float z=path==Stairs?-6.32f:path==Water?4.885f:-17.42f;
        V marks[]={
            {-1.85f,0,-9.58f},{-12.32f,0,-10.f},{-19.39f,0,-11.13f},
            {-21.323f,0,-9.79f},{-21.74f,0,-6.37f},{-38.71f,0,-6.32f},
            path==Orchard?V{-48.659f,0,-7.62f}:V{-43.48f,0,path==Water?-4.77f:z},
            {path==Orchard?-49.56f:-51.94f,0,z},{-103.93f,0,z},
            {-110.13f,0,path==Water?3.53f:-5.27f},{-116.34f,0,1.f},{-124.112f,0,1.f}
        };
        int i=stage;
        int last=int(std::size(marks))-1;
        V start=i?marks[i-1]:V{0,0,3.5f};
        V head=norm(marks[i]-start);
        V next=i<last?norm(marks[i+1]-marks[i]):-X;
        V diff=reject(marks[i]-foot,Y);
        float remain=dot(diff,head);
        if(i<last&&remain<.78f)++stage;
        auto follow=[&](float reach){
            float slide=std::clamp(remain,0.f,reach);
            return world.b.local(reject(diff,head)+head*slide+next*(reach-slide));
        };
        float fall=ease(-44.f,-55.f,foot.x)*ease(-109.f,-98.f,foot.x);
        V aim=norm(follow(4.71f))-r.up*(.109f+.218f*fall);
        return steer(r,follow(2.76f),aim);
    }
};


// The line through the indoor blocks doubles as a reproducible sprint test.
// Only forward input, mouse motion and the initial rooftop vault are used.
struct MillRun {
    bool jumped=false,arrived=false,turning=false;
    static constexpr V start={-25.714f,Loom::pump+.002f,5.658f};
    static constexpr V dock={-17.219f,Loom::street+.002f,2.138f};
    static constexpr double boardTime=(Loom::street-Loom::winding.y-WarpHoist::tray.y*.5f)/WarpHoist::pace-.64;
    bool aboard=false,exit=false;
    Input ride(const Game& g){
        const auto& r=g.r;
        float h=r.p.y;
        if(r.carrier&&r.p.x>-11.17f)aboard=true;
        if(!aboard){
            auto in=steer(r,X,V{1.f,-.28f,.211f},r.p.x>-10.931f?0.f:1.f);
            return in;
        }
        if(h>Loom::library-1.6f)exit=true;
        if(exit){
            float beta=ease(-12.13f,-15.623f,r.p.x);
            V gaze=norm(lerp(V{-.948f,-.181f,.291f},V{.147f,-.117f,1.f},beta));
            if(r.p.x>-15.59f&&r.p.z<4.33f)return steer(r,-X,gaze);
            V aim=V{-15.98f,0,11.47f}-r.p;
            float bend=ease(3.31f,10.f,r.p.z);
            return steer(r,aim,norm(V{.192f+bend*.612f,-.09f,.93f}),ease(11.37f,8.97f,r.p.z));
        }
        float angle=.218f+.961f*ease(-14.f,0.f,h)-1.732f*ease(4.f,19.f,h)-2.86f*ease(24.f,42.f,h);
        float look=-.272f+.6f*ease(-16.f,-6.f,h)-.52f*ease(3.f,17.f,h)+.619f*ease(19.f,33.f,h)-.612f*ease(36.f,43.f,h);
        return steer(r,X,V{cosf(angle),look,sinf(angle)},0);
    }
    Input air(const Game& g){
        const Runner& r=g.r;
        if(r.p.x<-4.1f&&r.p.y<-65.f){
            float lean=ease(-14.f,-5.f,r.p.x);
            auto in=steer(r,X,V{1.f,lean*.66f-.083f,-.187f});
            if(!jumped&&r.p.x>-9.047f){in.jump=true;jumped=true;}
            in.jumpDown=jumped&&r.p.x<-7.68f;
            return in;
        }
        if(!arrived&&r.p.y>55.f)turning=true;
        if(turning&&r.grounded)arrived=true;
        float spin=ease(-71.f,11.f,r.p.y)*1.61f-.189f;
        float tilt=.566f-ease(-39.f,7.f,r.p.y)*.396f-ease(18.f,59.f,r.p.y)*.627f;
        V gaze={cosf(spin),tilt,sinf(spin)};
        if(turning){
            gaze=norm(V{1.71f-Loom::drum.x,Loom::crown+1.03f-r.p.y,23.38f-r.p.z});
            gaze=lerp(gaze,norm(V{1,-.107f,-.56f}),ease(11.f,21.71f,r.p.z));
        }
        if(arrived)return steer(r,X,V{.22f,-.628f,-1.f},0);
        return steer(r,Z,gaze,turning?ease(22.63f,16.f,r.p.z):0.f);
    }
};

struct ArcadeRun {
    static constexpr V rotary[]={
        {0,0,-76.5f},{.65f,1.8f,-15.73f},{1.1f,2.01f,-7.28f},
        {5.1f,4.26f,6.1f},{8.92f,6.1f,18.61f},{9.6f,6.64f,25.2f},{9.6f,6.64f,48.66f},
        {10.251f,7.58f,55.3f},{13.62f,12.94f,72.37f},{14.275f,14.22f,82.34f},
        {13.056f,14.28f,88.469f},{9.584f,14.7f,93.66f},{4.389f,15.94f,97.135f},
        {-1.74f,18.0175f,98.355f},{-7.869f,19.45f,97.135f},{-13.065f,21.12f,93.66f},
        {-16.536f,21.53f,88.469f},{-17.755f,21.815f,82.34f},{-18.94f,21.815f,70.9f},
        {-21.47f,21.815f,54.52f},{-21.47f,21.815f,46.382f},{20.9f,31.82f,46.382f},
        {20.9f,31.82f,-53.69f},{20.9f,31.82f,-57.39f}};
    static constexpr V dyeWorks[]={
        {1.5f,-1,40.f},{1.5f,-1,29.82f},{Exchange::west,-1,29.82f},
        {Exchange::west,16.64f,-28.14f},{16.26f,31.82f,-28.14f},
        {16.26f,31.82f,29.518f},{19.23f,31.82f,30.17f},{19.23f,31.82f,80.1f},
        {18.946f,31.82f,102.44f}};
    static constexpr V printWorks[]={
        {0,0,3.5f},GardenRun::stop[0],GardenRun::stop[1],GardenRun::stop[2],
        GardenRun::stop[3],GardenRun::stop[4],{7.72f,15.87f,-22.85f},
        {7.72f,31.82f,8.374f},{18.435f,31.82f,8.374f},{18.435f,31.82f,-19.755f}};
    static constexpr Cell basin={0,0,4};
    static constexpr V race[]={{28.1f,1.67f,-.167f},{33.477f,1.67f,-.167f},{33.477f,1.67f,91.82f}};
    static void atInlet(Game& game){
        game.city.origin=basin;
        game.r.p={37.19f,-15.997f,2.343f};game.r.forward=-X;game.r.pitch=.597f;
        game.city.refresh(game.r.p,true);
    }
    Input waterwheel(const Game& game){
        const Runner& r=game.r;
        int i=int(std::round(game.clock/tick))-288;
        float t=i*tick;
        if(t>6.097f)return follow(game,basin,race,2.038f);
        float gaze=.713f-.96f*ease(-2.391f,-.295f,t)-.19f*ease(.46f,.967f,t);
        float angle=1.43f*ease(.35f,1.727f,t)+1.811f*ease(1.618f,4.443f,t);
        gaze+=.686f*ease(.681f,2.12f,t)-.611f*ease(2.22f,3.91f,t)+.565f*ease(3.917f,5.86f,t);
        gaze-=.793f*ease(4.04f,4.978f,t)*ease(5.847f,5.057f,t);
        V look={-cosf(angle)*cosf(gaze),sinf(gaze),sinf(angle)*cosf(gaze)};
        Input in=steer(r,-X,look,(i>=0&&i<56)?1.f:0.f);
        if(i>68&&i<113)in=steer(r,X,look);
        in.jump=i==39;
        return in;
    }
    // Start at the same landing as the spice market entry. Follow both
    // banks, taking the low awnings over the tramway in each direction.
    static constexpr V canopies[]={
        {16.742f,0,0},{16.742f,0,18.125f},{63.258f,0,18.125f},
        {63.258f,0,-18.125f},{16.742f,0,-18.125f},{16.742f,0,0}};
    static constexpr Cell citrus={0,0,-4};
    static constexpr V bazaar[]={
        {37.86f,-16.f,37.97f},{37.86f,-16.f,21.83f},{21.516f,-16.f,21.83f},
        {21.516f,3.182f,-21.648f},{16.526f,3.182f,-21.648f},{16.526f,3.182f,0},
        {-33.996f,14.72f,0},{-33.996f,14.72f,-17.347f},{-.733f,26.257f,-17.347f},
        {-.733f,26.257f,17.347f},{-33.996f,36.149f,17.347f},{-33.996f,36.149f,-17.347f},
        {-.733f,46.041f,-17.347f},{-.733f,46.041f,-28.837f},{78.78f,46.041f,-28.837f}};
    static constexpr Cell cutting={0,0,-2};
    static constexpr V salt[]={
        {36.4f,-16,0},{-13.684f,-5.6f,0},{-13.684f,4.046f,23.41f},{20.813f,16.68f,23.41f},
        {20.813f,41.36f,-25.114f},{59.187f,41.36f,-25.114f},{59.187f,16.68f,23.41f},
        {93.684f,4.046f,23.41f},{93.684f,-5.6f,0},{43.62f,-16,0}};
    static constexpr V cistern[]={
        {-36.46f,-16,0},{-26.93f,-16,0},{-26.93f,-6.66f,26.26f},
        {25.43f,2.27f,26.26f},{25.43f,16.64f,-25.44f},{-25.4f,16.64f,-25.44f},
        {-25.4f,31.82f,26.24f},{22.41f,53.72f,26.24f}};
    int corner=1;
    bool done=false;
    void atTram(Game& g){
        g.city.origin=CX-CZ;
        g.r.p=cistern[0]+Y*.002f;g.r.forward=X;g.r.pitch=.146f;
        g.city.refresh(g.r.p,true);
    }
    Input follow(const Game& g,Cell cell,std::span<const V> course,float early){
        const auto& r=g.r;
        V here=Fold::frame(cell,g.city.origin).point(r.p);
        V delta=reject(course[corner]-here,Y);
        V d=norm(reject(course[corner]-course[corner-1],Y));
        float rest=dot(delta,d);
        bool last=corner+1==int(course.size());
        if(last&&rest<.62f)done=true;
        if(done)return {};
        V next=last?d:norm(reject(course[corner+1]-course[corner],Y));
        V aim=reject(delta,d)+d*std::clamp(rest,0.f,early)+next*std::max(early-rest,0.f);
        float yaw=atan2f(dot(aim,r.right()),dot(aim,r.forward));
        float pitch=std::clamp(dot(r.v,Y)*.059f-.078f,-.24f,.29f);
        if(rest<.715f&&!last)corner++;
        return Input{.advance=1,.lookX=std::clamp(yaw,-.064f,.064f),.lookY=(r.pitch-pitch)*.051f};
    }
    Input input(const Game& g,bool rainwell){
        if(rainwell)return follow(g,CX-CZ,cistern,2.41f);
        if(corner==1&&g.city.origin==Cell{})return rehearsal(g);
        return follow(g,-CZ,dyeWorks,2.41f);
    }
};

} // namespace gs
