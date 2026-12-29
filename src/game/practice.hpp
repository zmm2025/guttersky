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
    if(p.z>32.8f)return steer(r,V{-.85f,0.f,30.6f}-p,V{.01f,.026f,-1.f});
    if(p.z>16.6f&&!r.carrier){
        bool depart=s<1.73f||p.z<25.9f||!r.grounded;
        V goal=depart?V{-2.f,0.f,17.f}:V{-2.f,0.f,30.4f};
        float hold=sat((len(reject(goal-p,Y))-.18f)*.56f);
        Input in=steer(r,goal-p,V{.1f,-.21f,-1.f},depart?1.f:hold);
        in.jump=depart&&p.z<26.318f&&r.grounded;
        return in;
    }
    if(p.z>-18.85f){
        V aim=h.at(game.haulTime)+V{-1.86f,0,-4.39f}-p;
        float glance=ease(6,12,s)*ease(25,21,s);
        if(s>28.14f)aim=V{-2.08f,0,-29.14f}-p;
        return steer(r,aim,{.05f+1.56f*glance,-.11f-.32f*glance,-1},sat((len(reject(aim,Y))-.28f)*.48f));
    }
    Input in=steer(r,V{-2.f,0,-30.26f}-p,V{.03f,-.15f,-1},sat((-28.13f-p.z)*-.55f));
    in.jump=r.carrier&&p.z<=-18.85f;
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
    // Begin the rehearsal earlier in the service cycle. The train
    // follows its normal timetable all the way through the descent.
    g.haulTime=Tramway::period-1.52;
    g.r.p={31.23f,.404f,-24.72f};
    g.r.forward=Z;g.r.pitch=-.38f;
    g.city.refresh(g.r.p,true);g.city.moving(g.r.p,g.haulTime,g.haulTime);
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

// Release forward at full stride, push off again and release in the
// air. Keep the same inputs in each camera for side-by-side inspection.
struct Footwork {
    static Anchor start(){return {{0,0,-5},{31.8f,-15.989f,26.4f},-Z,Y};}
    // Brake onto one heel, jump from rest, then steer the push
    // forward as the second shoe comes under the hips.
    Input gather(const Game& g) const{
        int k=int(round(g.clock/tick));
        Input in;
        in.advance=(k>=54&&k<345)||(k>=460&&k<668);
        in.duck=k>=289&&k<371;
        in.jump=k==441;
        float look=ease(232,359,float(k))*ease(544,416,float(k));
        in.lookY=(g.r.pitch+.186f+.698f*look)*.098f;
        return in;
    }
    Input input(const Game& g,bool glide=false) const{
        int k=int(round(g.clock/tick));
        Input in{};
        if(glide){
            // One full slide and a second one interrupted by a jump.
            // The track is clear on both sides for inspecting the hands.
            in.advance=k>=54&&k<595;
            in.duck=(k>=181&&k<307)||(k>=429&&k<491);
            in.jump=k==491;
            in.lookY=(g.r.pitch+.179f+.136f*ease(107,199,float(k))*ease(406,305,float(k)))*.091f;
            return in;
        }
        in.advance=(k>=54&&k<291)||(k>=411&&k<606)||(k>=773&&k<888);
        in.jump=k==554;
        float pitch=-.149f-.197f*ease(244,326,float(k))*ease(438,338,float(k))
                            -.178f*ease(586,632,float(k))*ease(756,699,float(k));
        in.lookY=(g.r.pitch-pitch)*.091f;
        return in;
    }
};

// From the balcony above Heat Exchange. Step off, sight the lower
// roof, roll across it and leave on the first running stride.
struct RoofDrop {
    static Anchor start(){return {{},{-12.17f,4.324f,.87f},X,Y};}
    Input input(const Game& g)const{
        Input in;
        auto& r=g.r;
        int k=int(round(g.clock/tick));
        in.advance=k>=65&&k<371;
        in.duck=(!r.grounded&&r.airTime>.161f)||(r.roll>0&&r.rollAge()<.063f);
        float sight=ease(106,217,float(k))*ease(316,243,float(k));
        in.lookY=(r.pitch+.116f+.354f*sight)*.094f;
        return in;
    }
};

// Starting on the upper shelf at the loom, jump toward the wall, keep
// running alongside it, then kick back to the floor on the opposite bank.
struct WallPass {
    static Anchor start(){
        return {CZ,{-25.611f,58.184f,-14.813f},norm(-X*.31f+Z),Y};
    }
    Input input(const Game& game,int runUp=54)const{
        int k=int(round(game.time/tick))-runUp;
        V aim=start().dir;
        aim.y=.12f-.49f*ease(63.f,128.f,float(k))+.31f*ease(159.f,232.f,float(k));
        auto in=steer(game.r,start().dir,aim,ease(336.f,290.f,float(k)));
        in.jump=k==58||k==157;
        return in;
    }
};


// Jump beside one of the paired work lights on the Salt Cut landing.
// Lead the exit with the head, then let go before the bay edge.
struct CornerRun {
    static constexpr V lamp={-2.875f,-5.6f,7.86f};
    static Anchor start(){
        return {stops[4].cell,lamp-X*.689f+Z*16.88f+Y*.012f,-Z,Y};
    }
    bool jumped=false,caught=false;
    Input input(Game& g){
        auto& r=g.r;
        float z=r.p.z-lamp.z;
        if(r.grip.active)caught=true;
        bool out=caught&&!r.grip.active;
        float corner=out?1.f:(caught?.961f+.067f*ease(.0f,.12f,r.grip.age):.961f*ease(6.63f,-.951f,z));
        float a=.5f*pi*corner;
        V aim={sinf(a),-.112f-.193f*sinf(pi*corner),-cosf(a)};
        auto in=steer(r,out?X:-Z,aim,out?ease(9.377f,5.311f,r.p.x-lamp.x):caught?0.f:1.f);
        if(!jumped&&z<5.17f){in.jump=true;jumped=true;}
        in.jumpDown=jumped&&!out;
        return in;
    }
};

// The pitch of the steps changes from market to market. The rail and
// eye both follow the real slope, including the sideways push off.
struct RailRun {
    static constexpr float split=-9.15f;
    static Anchor start(){return {stops[1].cell,{-37.364f,14.735f,19.188f},X,Y};}
    bool jumped=false;
    Input input(Game& g){
        auto& r=g.r;
        float x=r.p.x;
        float look=ease(split-6.11f,split+1.73f,x)*-.86f;
        float tilt=ease(-37.f,-31.f,x)*ease(split+2.51f,split-2.37f,x);
        V dir={cosf(look),0,sinf(look)};
        V gaze=dir-Y*(.217f+.519f*tilt+.28f*ease(-25.f,-19.f,x)*ease(split-2,split-7,x));
        auto in=steer(r,dir,gaze,ease(9.5f,.83f,x));
        in.duck=x> -32.5f&&!jumped;
        if(r.seat.active&&x>split&&!jumped){in.jump=true;jumped=true;}
        return in;
    }
};

// From the train canopy over the falling span, then right at the
// fourth-floor landing and down through the apartment stairwell.
struct WashlineRun {
    static Anchor start(){return {Siphon::aqueduct,{-39.27f,Borough::street+.02f,Siphon::wash-2.311f},X,Y};}
    Input input(const Game& game)const{
        auto& r=game.r;
        auto f=Fold::frame(Siphon::aqueduct,game.city.origin);
        V p=f.point(r.p);
        float line=Siphon::wash-2.311f+4.875f*ease(-8.75f,7.651f,p.x);
        float arc=ease(-10.12f,-3.87f,p.x)*ease(7.43f,1.87f,p.x);
        V dir=norm(X+Z*std::clamp((line-p.z)*.429f+.361f*arc,-.502f,.583f));
        float valve=ease(-25.f,-15.39f,p.x)*ease(-7.f,-11.f,p.x);
        float slide=ease(-3.2f,6.67f,p.x)*ease(14.f,9.75f,p.x);
        float turn=ease(22.f,39.f,p.x);
        V gaze=norm(X+Z*(arc*.48f-turn*.756f)-Y*(.093f+valve*.386f+slide*.23f-turn*.306f));
        auto in=steer(r,f.b.local(dir),f.b.local(gaze),ease(43.f,38.f,p.x));
        in.duck=p.x>6.421f&&p.x<12.8f;
        return in;
    }
};

struct TideRun {
    static constexpr int stop=19;
    bool off=false;
    Input input(const Game& game){
        auto& r=game.r;
        auto f=Fold::frame(stops[stop].cell,game.city.origin);
        V p=f.point(r.p);
        float x=p.x;
        float line=lerp(-1.54f,.693f,ease(22.f,39.f,x));
        V dir=norm(X+Z*std::clamp((line-p.z)*.287f,-.33f,.31f));
        float steps=ease(-6.f,9.f,x)*ease(23.f,15.f,x);
        float train=ease(23.f,34.f,x)*ease(54.f,39.f,x);
        float slide=ease(48.f,59.f,x)*ease(85.f,72.f,x);
        V gaze=norm(dir+Z*(train*1.82f)-Y*(.044f-steps*.293f+train*1.11f+slide*.501f));
        auto in=steer(r,f.b.local(dir),f.b.local(gaze),ease(111.f,105.f,x));
        if(x>55.37f&&!off)in.duck=true;
        if(x>71.64f&&r.seat.active&&!off){in.jump=true;off=true;}
        return in;
    }
};

struct MarqueeRun {
    static constexpr Cell roof{-2,0,-9};
    static Anchor start(){return {roof,{-3.821f,12.288f,3.987f},norm(-Z-X*.366f),Y};}
    static constexpr float bend=-.7f;
    bool away=false;
    Input input(const Game& game){
        auto& r=game.r;
        auto frame=Fold::frame(roof,game.city.origin);
        V p=frame.point(r.p);
        float bank=ease(-44.f,-59.f,p.z);
        V dir=norm(-Z-X*.36f);
        if(r.seat.active)dir=norm(frame.b*r.seat.axis+X*(.056f+.18f*bank));
        V gaze=r.seat.active?norm(dir-Y*.194f):dir-Y*.346f;
        float run=1.f;
        if(away){
            const auto court=Land::at(roof-CZ,game.city.seed);
            auto to=Fold::frame(roof,roof-CZ);
            Basis faces=to.b*Basis{}.turn(Y,court.angle);
            V q=faces.local(p-to.point(court.front));
            V target=q.z>14.2f?V{.5f,13.52f,12.26f}:
                     q.x<bend?V{1.314f,13.52f,12.162f}:V{1.244f,13.f,q.z-3.21f};
            if(q.x>=bend)target.x-=std::clamp((q.x-1.244f)*2.27f,-1.77f,1.77f);
            if(q.z<12.9f&&q.x<-1.28f&&r.grounded&&r.speed()>10.45f)run=0.f;
            if(q.z<-12.69f)run=0;
            dir=norm(faces*reject(target-q,Y),-faces.z);
            float corner=ease(17.f,11.7f,q.z);
            float steps=ease(-4.3f,.96f,q.x);
            gaze=norm(lerp(lerp(-faces.z,faces.x,corner),-faces.z,steps)-Y*(.267f+.243f*steps));
        }
        auto in=steer(r,frame.b.local(dir),frame.b.local(gaze),run);
        if(!away&&p.z< -4.1f)in.duck=true;
        if(r.seat.active&&p.z< -65.5f&&!away){in.jump=true;away=true;}
        return in;
    }
};

struct WashRun {
    static Anchor start(u64 seed){
        return {stops[11].anchor(seed).cell,{8.445f,6.21f,-4.427f},-Z,Y};
    }
    Input input(const Game& g)const{
        const auto& r=g.r;
        float along=ease(-10.064f,-8.57f,r.p.z);
        auto in=steer(r,-Z,-Z+X*(.117f+.187f*along)+Y*.117f,along);
        in.walk=r.p.z< -7.35f;
        return in;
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
            look.y=.204f+.191f*ease(1.f,4.f,x)-.118f*ease(4.51f,6.8f,x);
            if(r.reach.high)look.y-=.531f*ease(.123f,.489f,r.reach.phase());
            look.z+=.25f*ease(6.9f,11.f,x);
        }
        Input in=steer(r,dir,look,ease(plant?26.3f:9.13f,plant?22.2f:6.23f,x));
        if(!jumped&&x>(plant?7.69f:4.24f)&&r.grounded)jumped=in.jump=true;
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
    static constexpr double boardTime=(Loom::street-Loom::winding.y-WarpHoist::tray.y*.5f)/WarpHoist::pace-.86;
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
        {0,0,-76.5f},{.65f,1.8f,-53.682f},{4.451f,1.8f,-44.09f},
        {4.451f,1.8f,-34.138f},{.65f,1.8f,-15.73f},{1.1f,2.01f,-7.28f},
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
        int i=int(std::round(game.clock/tick))-251;
        float t=i*tick;
        if(t>6.097f)return follow(game,basin,race,2.038f);
        float gaze=.713f-.96f*ease(-2.391f,-.295f,t)-.19f*ease(.46f,.967f,t);
        float angle=1.43f*ease(.35f,1.727f,t)+1.811f*ease(1.618f,4.443f,t);
        gaze+=.686f*ease(.681f,2.12f,t)-.611f*ease(2.22f,3.91f,t)+.565f*ease(3.917f,5.86f,t);
        gaze-=.793f*ease(4.04f,4.978f,t)*ease(5.847f,5.057f,t);
        V look={-cosf(angle)*cosf(gaze),sinf(gaze),sinf(angle)*cosf(gaze)};
        Input in=steer(r,-X,look,(i>=0&&i<104)?1.f:0.f);
        if(i>115&&i<154)in=steer(r,X,look);
        in.jump=i==86;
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

// From the apartment hoist, enter the shaft on foot through the air court.
struct CourtRun {
    ArcadeRun run;
    std::vector<V> course;
    float arrival=2.28f;
    bool start(Game& g,u64 seed){
        auto c=Cradle::plan(0,0,seed);
        auto east=City::build(CX,seed);
        if(east.lifts.empty()||east.roads.empty())return false;
        const auto &lift=east.lifts.front();
        auto &road=east.roads.front();
        V axis=lift.face.x,car=lift.foot+Y*lift.rise;
        V first=road.points.front().p;
        course={car,car+axis*4.07f,first-axis*29,first};
        for(size_t j=2;j<road.points.size();j+=3)course.push_back(road.points[j].p);
        course.push_back(road.points.back().p);
        course.insert(course.end(),{{68,c.terrace,15.41f},{146.5f,c.terrace,16.1f},{160,c.terrace,16.1f},
            {160,c.floor,c.datum+62.66f},{142,c.floor,c.datum+62.66f},{141,c.floor,c.datum+22.8f}});
        g.haulTime=11*lift.leg()-lift.phase-arrival+.121f;
        g.restart(seed,{CX,lift.at(g.haulTime)+Y*.023f,axis});
        return true;
    }
    Input input(const Game& g){
        if(g.clock<arrival){
            V front=course[1]-course[0];
            return steer(g.r,front,norm(front)-Y*(.412f*ease(arrival,0,g.clock)),0);
        }
        if(run.done)return steer(g.r,-Z,V{.06f,.625f,-1},0);
        return run.follow(g,CX,course,2.534f);
    }
};

// This route is performed entirely with player inputs. The clock of
// the nearest Lamplighter is set once, before the run starts.
struct LighterRun {
    static constexpr float climb=1.44f;
    static constexpr double depart=.666-climb;
    static constexpr Cell foot{3,0,0};
    static constexpr int stop=9;
    bool launched=false,aboard=false;
    Input input(const Game& g){
        const Runner& r=g.r;
        auto from=Fold::frame(g.city.origin,foot);
        V p=from.local(r.p);
        auto c=Cradle::plan(0,0,g.city.seed);
        Lamplighter m{c};
        float t=g.clock;
        if(!aboard){
            const float line=c.datum-7.184f;
            V dir=p.x<6.188f?V{1,0,std::clamp((line-p.z)*.211f,-.67f,.67f)}:V{1,0,-1.21f};
            t-=climb;
            float shoulder=ease(2.37f,3.71f,t),fall=ease(3.122f,4.12f,t);
            float rise=ease(1.22f,2.142f,t)*ease(3.147f,2.36f,t);
            V aim={1,.112f+rise*.227f-.276f*shoulder-.21f*fall,-.224f-.813f*shoulder};
            auto in=steer(r,dir,aim);
            if(!launched&&p.x>6.188f&&line-p.z>1.948f&&r.grounded){in.jump=true;launched=true;}
            if(!launched||!r.grounded||r.carrier!=m.token(0))return in;
            aboard=true;
        }
        t-=climb;
        auto f=from*m.deck(g.haulTime,0);
        float glance=ease(6.611f,8.771f,t)*ease(14.037f,10.886f,t);
        float head=ease(4.117f,5.627f,t);
        float pitch=lerp(-.554f,.207f,head)-.078f*glance+.065f*sinf(t*1.132f);
        float over=ease(13.681f,16.134f,t)*ease(20.45f,17.24f,t);
        V aim=f.b*V{-.928f*(1-head)+1.237f*glance+1.788f*over,pitch+over*.64f,-1.f};
        return steer(r,-f.b.z,aim,0);
    }
};

// The second take uses the same boarding manoeuvre. From the receiving
// dock onward the only guide is the actual surveyed centre of the bridge.
struct GlassRun {
    LighterRun ride;
    bool off=false,landed=false,done=false;
    int leg=1;
    std::vector<V> walk;
    float leave=16.91f+LighterRun::climb;
    Input input(Game& g){
        auto& r=g.r;
        auto shaft=Cradle::plan(0,0,g.city.seed);
        auto id=shaft.tile(4);
        Frame3 f=placement(g.city.origin,id,g.city.seed);
        float z=.5f*shaft.bay()-4.143f;
        V q=f.local(r.p);
        if(!ride.aboard||g.clock<leave){
            auto in=ride.input(g);
            float t=g.clock-LighterRun::climb;
            if(t>14.52f){
                V gaze={1,-.223f,-.371f};
                V aim=lerp(r.facing(),f.b*gaze,ease(14.52f,16.34f,t));
                return steer(r,f.b.x,aim,0);
            }
            return in;
        }
        if(!landed){
            V dir{1,0,.133f};
            V gaze{1,-.223f,-.371f};
            if(!r.carrier&&off){
                landed=r.grounded;
                dir=q.z>z?V{1,0,std::clamp((z-q.z)*.252f+.586f,-.62f,.66f)}:V{.73f,0,.61f};
                gaze={1,-.168f,std::clamp((z-q.z)*.128f,-.38f,.439f)};
            }
            if(!landed){
                auto in=steer(r,f.b*dir,f.b*gaze);
                auto a=Fold::frame(g.city.origin,shaft.foot)*Lamplighter{shaft}.deck(g.haulTime,0);
                if(!off&&a.local(r.p).x>3.586f&&r.carrier){in.jump=true;off=true;}
                return in;
            }
            walk={{-4,0,z},{45.03f,0,z}};
            const auto &curve=g.city.get(id).roads.front().points;
            walk.push_back({45.03f,0,curve.back().p.z});
            for(auto it=curve.rbegin();it!=curve.rend();++it)walk.push_back(it->p);
            walk.push_back({-45.03f,0,curve.front().p.z});
            walk.push_back({-45.03f,0,12.784f});
        }
        auto along=[&](int i){return norm(reject(walk[i]-walk[i-1],Y));};
        V delta=reject(walk[leg]-q,Y);
        V d=along(leg);
        float rest=dot(d,delta);
        bool last=leg+1==int(walk.size());
        if(last&&rest<1.947f)done=true;
        if(done)return steer(r,f.b.x,f.b*V{1,.18f,.144f},0);
        V next=last?d:along(leg+1);
        float anticipate=leg==1?3.76f:2.38f;
        V dir=reject(delta,d)+d*std::clamp(rest,.02f,anticipate)+next*std::max(anticipate-rest,0.f);
        if(leg==1&&q.x<26.45f)dir={1,0,std::clamp((z-q.z)*.44f,-.8f,.8f)};
        V gaze=norm(dir)+Y*std::clamp(dot(r.v,r.up)*.043f-.051f,-.242f,.252f);
        if(rest<.762f&&!last)leg++;
        return steer(r,f.b*dir,f.b*gaze);
    }
};

// Push off the sloping print, cross a passing roll and take the cart
// road back up to the clerks. Only the starting time selects a carrier.
struct SilkRun {
    // Include the run-up in the shot. Keep machine phases independent
    // of the rest of the route and of contact with the runner.
    static constexpr int approach=59;
    static constexpr double begin=1.187-approach*tick;
    static constexpr int climb=126;
    static constexpr int kick=168;
    static constexpr float turn=.934f;
    int stage=0;
    bool aboard=false;
    static constexpr V course[]={
        {-10,0,10.998f},{-15.693f,0,10.998f},{-15.693f,0,15.41f},{-13.87f,0,18.375f},
        {-13.03f,0,22.138f},{-10.511f,0,25.655f},{-5.074f,0,29.154f},{-2.503f,0,31.887f},
        {-1.757f,0,34.42f},{-1.832f,0,37.97f},{-5.23f,0,37.97f},{-9.54f,0,36.996f},
        {-14.04f,0,35.303f},{-23.942f,0,34.52f},{-23.875f,0,27.56f},{-24.39f,0,18.736f},
        {-24.987f,0,14.581f},{-21.819f,0,14.611f},{-21.88f,0,28.925f},
        {-24.62f,0,28.931f},{-24.711f,0,-14.288f}
    };
    Input input(const Game& g){
        auto& r=g.r;int k=int(round(g.time/tick))-approach;
        if(!stage){
            V along=norm(Loom::byPlate);
            V leave={sinf(turn),0,-cosf(turn)};
            float arc=ease(kick-11.f,kick+12.f,float(k));
            V dir=lerp(along,leave,arc);
            V aim=lerp(along-X*.12f,leave,ease(kick-38.f,kick+24.f,float(k)));
            float pitch=.186f*ease(0.f,63.f,float(k))-.541f*ease(68.f,137.f,float(k));
            aim.y=pitch;
            if(r.carrier)aboard=true;
            if(k>kick+69){
                float look=ease(kick+69.f,kick+101.f,float(k));
                aim=lerp(aim,V{-1,-.64f,-.265f},look);
                if(aboard){
                    V v=norm(reject(r.v,Y));
                    float steerAngle=atan2f(-v.z,-v.x);
                    dir=rotate(v,Y,std::clamp(steerAngle,-.196f,.196f));
                    if(dot(dir,-X)>.981f)stage=1;
                }
            }
            auto in=steer(r,dir,aim);
            in.jump=k==78||k==kick;
            return in;
        }
        V p=Fold::frame(CZ,g.city.origin).point(r.p);
        // Allow the two ascents an extra second. Use it out of the
        // look around on the carrier, before leaving at the same stop.
        if(stage==int(std::size(course))-1&&k>=1330+climb){
            k-=int(roundf(climb*ease(2093.f,1650.f+climb,float(k))));
            if(k<1650){
                V along=norm(-Z-X*.381f);
                V leave={sinf(1.292f),0,-cosf(1.292f)};
                V dir=lerp(along,leave,ease(1469.f,1492.f,float(k)));
                V aim=lerp(-Z+X*.116f,leave,ease(1442.f,1504.f,float(k)));
                aim.y=.034f-.488f*ease(1413.f,1495.f,float(k))-.378f*ease(1523.f,1637.f,float(k));
                auto in=steer(r,dir,aim);
                in.jump=k==1364||k==1474;
                return in;
            }
            if(k>=2414){
                float u=ease(Loom::rimZ,80+Loom::outlet,p.z);
                float x=lerp(Loom::tableX,Loom::drainX,u);
                float z=80+Loom::bridgeZ;
                float enter=ease(54.207f,61.854f,p.z);
                V dir=norm(V{std::clamp(.394f*(x-p.x)+.106f*u, -.55f,.55f),0,1});
                V target=norm(V{1,0,std::clamp(.373f*(z-p.z),-1.f,1.f)});
                V garden=norm(V{std::clamp((Loom::drum.x-p.x)*.362f,-1.f,1.f),0,1});
                if(p.x< -17)dir=norm(lerp(dir,target,enter));
                else dir=norm(lerp(target,garden,ease(-5.61f,-.98f,p.x)));
                float pitch=-.094f-.651f*ease(23.f,36.f,p.z)+.724f*ease(48.f,57.6f,p.z);
                V aim=dir+Y*pitch;
                if(p.x> -5.f)aim.y-=.384f*ease(63.f,73.f,p.z);
                auto in=steer(r,dir,aim,p.x> -6.f?ease(71.7f,69.4f,p.z):1.f);
                in.duck=p.z>36.253f&&p.z<46.544f;
                return in;
            }
            float t=float(k);
            float a=ease(1653.f,1931.f,t)*2.773f+1.292f;
            V dir={-cosf(.256f),0,sinf(.256f)};
            V look={sinf(a),-.832f-.219f*ease(1662.f,1780.f,t)+1.027f*ease(1850.f,2042.f,t),-cosf(a)};
            look=lerp(look,dir,ease(1931.f,2093.f,t));
            look.y+=.247f*ease(2117.f,2226.f,t)-.673f*ease(2246.f,2348.f,t);
            if(k>2354){
                V want=norm(V{std::clamp((-25.774f-p.x)*.397f,-.55f,.55f),0,1});
                V v=norm(reject(r.v,Y),-X);
                float angle=atan2f(dot(cross(v,want),Y),dot(v,want));
                dir=rotate(v,Y,std::clamp(angle,-.6f,.6f));
                look=lerp(look,V{.06f,-.11f,1},ease(2355.f,2409.f,t));
            }
            auto in=steer(r,dir,look,k>=2147?1.f:0.f);
            in.jump=k==2246;
            return in;
        }
        bool last=stage+1==int(std::size(course));
        auto tangent=[&](int i){return norm(course[i]-course[i-1]);};
        V d=tangent(stage);
        V delta=reject(course[stage]-p,Y);
        float left=dot(d,delta);
        if(last&&left<1.4f)return steer(r,d,V{1,-.071f,-.423f},0);
        V next=last?d:tangent(stage+1);
        float early=stage==1?1.83f:(stage==16||stage==17)?1.885f:2.323f;
        V dir=reject(delta,d)+d*std::clamp(left,.03f,early)+next*std::max(early-left,0.f);
        V look=norm(dir)+Y*std::clamp(dot(r.v,Y)*.045f-.074f,-.293f,.304f);
        if(left<.687f&&!last)stage++;
        return steer(r,dir,look);
    }
};

// Board as a running passenger. The stop clock and the fixed rails are
// never adjusted by this take, including during acceleration and braking.
struct CableRun {
    static constexpr double begin=68.;
    int stage=0;
    Input input(const Game& g){
        const Runner& r=g.r;
        auto trip=Siphon::trip(g.haulTime,1);
        auto car=Siphon::pose(g.city.origin,trip.distance,1);
        V aim=car.b*V{0,-.083f,-1};
        if(stage==0){
            if(trip.from==1&&trip.age>.482)stage=1;
            V look=lerp(V{.078f,.045f,-1.f},norm(car.p-r.p+Y*.298f),ease(.316f,1.94f,g.clock));
            return steer(r,-Z,look,0);
        }
        if(stage==1){
            V target=car.point({.51f,0,-.74f})-r.p;
            V go=reject(target,r.up);
            float gap=len(go);
            if(gap<1.642f&&r.carrier)stage=2;
            V look=lerp(norm(go)-Y*.31f,aim,ease(9.6f,1.5f,gap));
            return steer(r,go,look,ease(.96f,4.47f,gap));
        }
        if(stage==2){
            if(trip.from==-1&&trip.age>2.39)stage=3;
            float t=g.clock;
            auto glance=[&](float a,float b,float c,float d){
                return ease(a,b,t)*ease(d,c,t);
            };
            float early=glance(4.28f,6.48f,7.18f,9.99f);
            float valley=glance(12.63f,15.53f,16.73f,19.04f);
            float passing=glance(21.18f,23.61f,23.99f,26.64f);
            float arrival=glance(28.12f,30.05f,30.26f,33.14f);
            float tower=glance(33.24f,36.32f,37.14f,39.22f);
            float look=-1.09f*tower+1.071f*valley-1.726f*passing-.657f*early+.591f*arrival;
            float up=.035f+early*.133f-.303f*valley-.087f*passing+.081f*arrival+.254f*tower;
            aim=car.b*V{sinf(look),up,-cosf(look)};
            aim=lerp(aim,car.b*V{1,-.255f,.331f},ease(37.397f,39.539f,t));
            return steer(r,-Z,aim,0);
        }
        auto f=Fold::frame(g.city.origin,Siphon::tail);
        auto p=f.local(r.p);
        constexpr V course[]={{6.88f,Siphon::deck,0},{13.891f,Siphon::deck,1.664f},
            {13.47f,Siphon::deck,28.112f},{34.98f,Borough::street,28.367f},
            {56.79f,Borough::street,28.381f}};
        int i=stage-2;
        if(i>=int(std::size(course)))return {};
        V delta=course[i]-p;
        V tangent=norm(reject(course[i]-course[i-1],Y));
        float left=dot(delta,tangent);
        if(i==4&&left<2.114f)return steer(r,X,V{1,.15f,-.814f},0);
        V next=i==4?tangent:norm(reject(course[i+1]-course[i],Y));
        auto path=[&](float ahead){
            V across=reject(reject(delta,Y),tangent);
            return norm(across+tangent*std::clamp(left,0.f,ahead)+next*std::max(0.f,ahead-left));
        };
        float slope=-.168f-.38f*ease(9.34f,16.68f,p.x)*ease(38.f,31.f,p.x);
        Input move=steer(r,f.b*path(2.58f),f.b*(path(5.648f)+Y*slope));
        if(left<.693f)++stage;
        return move;
    }
};
} // namespace gs
