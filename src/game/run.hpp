#pragma once
#include "runner.hpp"
#include <string>
namespace gs {
struct Options {
    float fov=71.f,sensitivity=.105f,motion=.84f;
    float volume=.77f,music=.65f,effects=.81f,ink=1.f;
    int quality=2,limit=144;
    bool hud=true,debug=false,invert=false,autoRun=true;
};
struct Anchor {
    Cell cell{};
    V at{0,.015f,3.5f},dir=-Z,up=Y;
};
struct Game {
    City city;
    Runner r;
    Events events;
    Anchor safe;
    Cell checkpoint{};
    float clock=0,resetFlash=0,signal=0,delta=0;
    double time=0,firstTime=0,best=0,haulTime=0;
    float machinery=0,enginePan=0,ventilation=0,fanPan=0;
    int ward=0,visits=0;
    float chamber=0,sense=0;
    bool running=false,finished=false,valid=true,trial=false;
    Frame3 reference()const{return Fold::frame({},city.origin);}
    V finish()const{return Fold::frame(city.origin,Cell{0,0,-9}).point({36,-14.f,0});}
    void race(){
        trial=!trial;
        reset(true);
    }
    void restart(u64 seed){
        double pb=city.seed==seed?best:0;
        city.reset(seed);
        safe=Anchor{};r=Runner{};r.p=safe.at;checkpoint={};clock=0;signal=0;
        time=0;firstTime=0;chamber=0;machinery=enginePan=0;sense=0;visits=0;ward=0;running=false;finished=false;valid=true;best=pb;
        city.refresh(r.p,true);
        city.moving(r.p,haulTime,haulTime);
    }
    void reset(bool full=false){
        if(full){restart(city.seed);}
        else{
            if(!finished)valid=false;
            city.origin=safe.cell;double path=r.path;float peak=r.best;
            r=Runner{};r.p=safe.at;r.forward=safe.dir;r.up=safe.up;r.floorN=safe.up;r.path=path;r.best=peak;
            city.refresh(r.p,true);
            city.moving(r.p,haulTime,haulTime);
        }
        resetFlash=1;events.emit(Cue::Reset);
    }
    void step(Input input){
        V before=r.p;
        if(!running&&(input.jump||input.advance!=0||input.sideways!=0))running=true;
        clock+=tick;resetFlash=std::max(0.f,resetFlash-tick*3.4f);signal=std::max(0.f,signal-tick);
        if(running)time+=tick;
        city.refresh(before);
        double last=haulTime;haulTime+=tick;
        city.moving(before,haulTime,last);
        listenToFreight(last);
        r.tick(city.near,city.fields,input,events,tick,Fold::normal(city.origin,r.p));
        Cell cell=Fold::nearest(city.origin,r.p);
        if(cell!=city.origin){
            Frame3 convert=Fold::frame(cell,city.origin);
            r.rebase(convert);
            city.origin=cell;
            city.refresh(r.p,true);
            city.moving(r.p,haulTime,last);
        }
        V worldUp=Fold::normal(cell,r.p);
        ward=district(cell,city.seed);
        r.gravity.mix=damp(r.gravity.mix,sat(.5f-.5f*dot(reference().b*worldUp,Y)),2.1f,tick);
        if(trial&&!finished&&cell==Cell{0,0,-9}&&fabsf(r.p.z)<2.5f&&r.p.x>23.f&&r.p.x<50.f&&r.p.y>-21.f&&r.p.y<5.f){
            finished=true;firstTime=time;delta=best>0?float(time-best):0.f;
            if(valid&&(best<=0||time<best))best=time;
            events.emit(Cue::Finish);signal=4.5f;
        }
        if(r.grounded&&r.speed()>=1.f&&r.h>1.55f&&r.reach.left<=0&&!r.slide&&r.roll<=0){
            if(r.groundKind!=Kind::Rail&&r.groundKind!=Kind::Gate&&r.groundKind!=Kind::Carrier&&r.groundKind!=Kind::Vault){
                V test=r.p+r.forward*1.3f;
                auto solid=ray(test+r.up*.51f,-r.up,1.04f,city.near);
                if(solid&&dot(solid.normal,r.up)>.8f&&clear(r.p+r.up*.056f,r.up,height,radius,city.near)){
                    if(checkpoint!=cell){visits++;checkpoint=cell;}
                    safe={cell,r.p+r.up*.045f,r.forward,r.up};
                }
            }
        }
        sense-=tick;
        if(sense<=0){
            sense=.104f;chamber=0;
            V head=r.p+r.up*std::min(1.5f,r.h-.12f);
            for(V axis:{Y,-Y,X,-X,Z,-Z}){
                auto ear=ray(head,axis,16,city.targets);
                if(ear)chamber+=ease(16,1,ear.t)*.29f;
            }
            chamber=sat(chamber-.16f);
        }
        if(r.dropMeter>31.f&&!input.duck)reset();
        if(r.dropMeter>180.f)reset();
    }
    void listenToFreight(double last){
        machinery=0;ventilation=0;fanPan=0;
        for(const Field& fan:city.fields)if(!fan.type){
            V source=fan.at-r.p;
            float dist=len(source);
            float gain=ease(24.f,2.6f,dist);
            if(gain>ventilation){ventilation=gain;fanPan=dot(r.right(),norm(source));}
        }
        for(auto &drone:city.scouts){
            if(!drone.activeAt(last)&&drone.activeAt(haulTime)){
                V source=drone.pose.point(drone.at(haulTime).p)-r.p;
                float gain=ease(28.f,2.f,len(source));
                if(gain>.02f)events.emit(Cue::Pass,gain*.55f,dot(r.right(),norm(source)));
            }
        }
        for(const auto& path:city.freight){
            V source=path.pose.point(path.at(haulTime)-Y*6)-r.p;
            float distance=len(source);
            if(distance>72.f)continue;
            float near=ease(72.f,3.f,distance);
            float pan=dot(r.right(),norm(source));
            if(near>machinery){machinery=near;enginePan=pan;}
            bool wasCoupled=path.working(last)>.86f,nowCoupled=path.working(haulTime)>.86f;
            if(wasCoupled!=nowCoupled){
                V connection=source+path.pose.b*V{8.f,2.1f,0};
                events.emit(nowCoupled?Cue::Couple:Cue::Vent,ease(64.f,3.f,len(connection)),dot(r.right(),norm(connection)));
            }
            // Opposing tripods touch down together. Sound the far pair once.
            for(float side:{1.f,-1.f}){
                auto foot=path.foot(haulTime,0,side);
                bool down=path.foot(last,0,side).planted;
                if(foot.planted!=down){
                    V impact=path.pose.point(foot.p)-r.p;
                    events.emit(foot.planted?Cue::Stride:Cue::Servo,near*.89f,dot(r.right(),norm(impact))*.91f);
                }
            }
        }
    }
};
inline Input rehearsal(const Game &g){
    // Leave the roof across the parapet into the municipal baths.
    Input in;
    auto &r=g.r;
    in.advance=1;
    if(g.city.origin==Cell{}){
        float z=-r.p.z;
        in.jump=z>8.84f&&z<10.9f&&r.grounded;
        in.jumpDown=z>6.55f&&z<13.f;
        float x=2.f*ease(13.f,29.f,z);
        in.sideways=std::clamp(.34f*(x-r.p.x),-.26f,.26f);
    }
    float pitch=lerp(.19f,-.28f,ease(0,10,-r.p.z));
    if(g.city.origin.z<0)pitch=.05f;
    in.lookY=(r.pitch-pitch)*.063f;
    return in;
}
} // namespace gs
