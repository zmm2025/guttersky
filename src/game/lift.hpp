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
    // Time since the doors opened at the selected floor. A late arrival
    // waits for a full return, even when the deck is still within reach.
    float age(double clock,bool upper)const{
        float duration=leg();
        float t=float(fmod(clock+phase+(upper?duration:0.f),2.*duration));
        return t<0?t+2*duration:t;
    }
    float passage(double clock,bool upper)const{
        float t=age(clock,upper),duration=leg();
        return (t<stop-.87f?duration:3*duration)-t+.86f;
    }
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

// Two travelling ropes carry a loaded pallet between the salt-glazed
// packing bench below the walk and the delivery sill above. Neither
// clock nor load responds to a passenger.
struct BaleLift {
    V lower;
    float rise;
    double phase;
    u32 id;
    bool cloth;
    static constexpr V load{1.503f,.584f,2.696f};
    static constexpr float dwell=2.504f;
    float leg()const{return dwell+1.39f+rise*.3175f;}
    float age(double time)const{
        double span=2.*leg();
        double t=fmod(time+phase,span);
        return float(t<0?t+span:t);
    }
    bool still(double t)const{
        float u=age(t),l=leg();
        return (u<l?u:u-l)<dwell;
    }
    float travel(double t)const{
        float u=age(t),l=leg();
        return rise*(u<l?ease(dwell,l,u):ease(2*l,l+dwell,u));
    }
    V top(double time)const{return lower+Y*travel(time);}
    Solid boundary()const{
        return {lower+Y*((rise-load.y)*.5f),load+Y*rise,{},Kind::Carrier,id};
    }
    template<class Emit>void parts(double t,double last,Emit emit)const{
        V p=top(t);
        Solid pallet(p-Y*(.5f*load.y),load,{},Kind::Carrier,id);
        if(t>last)pallet.speed=(p-top(last))/float(t-last);
        emit(pallet);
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

// A battery cart shuttles trays between four shop bays. The side loader
// extends into the open stall during the stop. Both decks carry weight.
struct Porter {
    V floor;
    float bank;
    float delay;
    u32 id;
    unsigned cargo;
    static constexpr float wait=2.178f,shortRun=2.372f,crossing=5.294f;
    static constexpr float period=6*wait+4*shortRun+2*crossing;
    static constexpr float outer=15.3455f,inner=9.1525f;
    static constexpr V size{1.837f,1.494f,2.614f},tray{1.174f,.472f,1.969f};
    struct State {V base;float arm,duty;bool handing;int bay;};
    State at(double time)const{
        float t=float(fmod(time+delay,period));
        if(t<0)t+=period;
        static constexpr float stop[]={-outer,-inner,inner,outer,inner,-inner,-outer};
        for(int i=0;;i++){
            float across=i==1||i==4?crossing:shortRun;
            if(i<5&&t>=wait+across){t-=wait+across;continue;}
            float duty=sat(t/wait);
            float arm=ease(.091f,.422f,duty)*ease(.926f,.59f,duty);
            float progress=smooth(sat((t-wait)/across));
            return {floor+Z*lerp(stop[i],stop[i+1],progress),arm,duty,duty>=.401f&&duty<.625f,i};
        }
    }
    V load(const State& s)const{return s.base+Y*1.972f+X*(bank*1.942f*s.arm);}
    template<class Emit>void parts(double time,double last,Emit emit)const{
        auto s=at(time),prev=at(last);
        float rate=time>last?1.f/float(time-last):0.f;
        Solid car(s.base+Y*.883f,size,{},Kind::Carrier,id);
        car.speed=(s.base-prev.base)*rate;
        emit(car);
        Solid bin(load(s),tray,{},Kind::Carrier,id^1u);
        bin.speed=(bin.c-load(prev))*rate;
        emit(bin);
    }
};

// A drop hammer closes behind a grille. The exposed ballast on the
// adjacent guideway travels the other way and has a usable upper face.
struct DropForge {
    V base;
    Basis facing;
    double offset;
    u32 id;
    static constexpr double period=4.;
    static constexpr float travel=3.516f,die=1.614f;
    static constexpr float foot=-4.111f,reach=1.294f,low=.557f,lift=6.425f;
    static constexpr V load{2.373f,.411f,2.514f};
    V at(float u,float v,float d)const{return base+facing*V{u,v,d};}
    double cycle(double time)const{return (time+offset)/period;}
    float phase(double time)const{
        double n=cycle(time);return float((n-floor(n))*period);
    }
    bool strikes(double time,double last)const{return floor(cycle(time))>floor(cycle(last));}
    float stroke(double time)const{
        float t=phase(time);
        // Winch up slowly with a pause at full extension. The working
        // stroke is a fall under load, with short hydraulic braking.
        float down=sat((t-2.984f)/1.016f);
        float fall=down<.82f?sq(down)/.82f:1.f-sq(1.f-down)/.18f;
        return ease(.617f,2.38f,t)*(1.f-fall);
    }
    V platform(double time)const{return at(foot,low+lift*(1.f-stroke(time)),reach);}
    template<class Emit>void parts(double time,double last,Emit emit)const{
        float hz=time>last?1.f/float(time-last):0.f;
        V deck=platform(time);
        Solid weight(deck-Y*(load.y*.5f),load,facing,Kind::Carrier,id);
        weight.speed=(deck-platform(last))*hz;
        emit(weight);
    }
};

// A motor-driven noria fills a high aqueduct. Each grated basket hangs
// from one trunnion. Its load stays level as the axle turns. The outside
// edge of the dipper meets the water on the same beat in every inlet.
struct Noria {
    V axle;
    float radius;
    int bank,drive;
    u32 id;
    static constexpr int buckets=10,links=3*buckets;
    static constexpr double turn=12.,beat=turn/buckets;
    static constexpr V tray{3.743f,.818f,3.286f};
    static constexpr float pivot=14.174f,reach=2.282f,offset=.162f,water=-.151f;
    V side()const{return X*bank;}
    float contact()const{return acosf(1.f-(tray.y-offset+water)/radius);}
    float angle(double clock,int k)const{
        return tau*(float(fmod(clock,turn)/turn)+float(k)/buckets)-contact();
    }
    V radial(float a)const{return Z*(drive*sinf(a))-Y*cosf(a);}
    V seat(double clock,int k)const{return axle+radial(angle(clock,k))*radius-side()*reach;}
    V foot(double clock,int k)const{return seat(clock,k)+Y*(.5f*tray.y);}
    bool scoop(double clock,double last)const{return floor(clock/beat)>floor(last/beat);}
    template<class Emit>void parts(double clock,double last,Emit emit)const{
        float hz=clock>last?1.f/float(clock-last):0.f;
        for(int i=0;i<buckets;++i){
            V p=seat(clock,i);
            Solid step(p,tray,{},Kind::Carrier,id+i);
            step.speed=(p-seat(last,i))*hz;
            emit(step);
        }
        V spin=-X*(drive*tau/float(turn));
        auto rotor=[&](V p,V size,V n,int key){
            Solid arm(p,size,{X,n,cross(X,n)},Kind::Carrier,id+key);
            arm.angular=spin;
            arm.speed=cross(spin,p-axle);
            emit(arm);
        };
        for(int i=0;i<links;++i){
            float a=angle(clock,0)+tau*(i+.5f)/links;
            V n=radial(a);
            rotor(axle+n*(radius*cosf(pi/links)),{.51f,.509f,2*radius*sinf(pi/links)},n,16+i);
            if(i%3==0){
                V spoke=radial(a-pi/links);
                rotor(axle+spoke*(radius*.5f),{.446f,radius,.369f},spoke,48+i/3);
            }
        }
    }
};
} // namespace gs
