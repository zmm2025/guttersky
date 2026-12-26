#pragma once
#include "runner.hpp"
#include <string>
namespace gs {
struct Options {
    float fov=71.f,sensitivity=.105f,motion=.84f;
    float volume=.77f,music=.65f,effects=.81f,ink=1.f;
    int quality=2,limit=144;
    bool hints=true,debug=false,invert=false;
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
    float machinery=0,enginePan=0;
    int ward=0,visits=0;
    float chamber=0,sense=0;
    bool running=false,finished=false,valid=true;
    void restart(u64 seed){
        double pb=city.seed==seed?best:0;
        city.reset(seed);
        safe=Anchor{};r=Runner{};r.p=safe.at;checkpoint={};clock=0;signal=0;
        time=0;firstTime=0;chamber=0;machinery=enginePan=0;haulTime=0;sense=0;visits=0;ward=0;running=false;finished=false;valid=true;best=pb;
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
        if(!running&&(input.flip||input.jump||input.advance!=0||input.sideways!=0))running=true;
        clock+=tick;resetFlash=std::max(0.f,resetFlash-tick*3.4f);signal=std::max(0.f,signal-tick);
        if(running)time+=tick;
        city.refresh(before);
        double last=haulTime;haulTime+=tick;
        city.moving(before,haulTime,last);
        listenToFreight(last);
        r.tick(city.near,city.fields,input,events,tick,city.targets);
        if(len2(r.p)>sq(245.f)){
            Cell shift=sector(r.p);r.shift(offset(shift));city.origin=city.origin+shift;
            city.refresh(r.p,true);
            city.moving(r.p,haulTime,last);
        }
        Cell cell=city.origin+sector(r.p);
        ward=district(cell,city.seed);
        V loc=hubLocal(cell,city.origin,city.seed);
        V away=r.p-loc;
        if(!finished&&cell== -CZ&&fabsf(away.x)<8.f&&fabsf(away.y)<4.f&&fabsf(away.z)<7.25f){
            finished=true;firstTime=time;delta=best>0?float(time-best):0.f;
            if(valid&&(best<=0||time<best))best=time;
            events.emit(Cue::Finish);signal=4.5f;
        }
        if(r.grounded&&dot(r.up,Y)>.99f&&cell!=checkpoint&&len2(away)<sq(6.3f)&&fabsf(away.y)<1.6f){
            checkpoint=cell;visits++;safe={cell,hubOffset(cell,city.seed)+Y*.1f,r.forward};
            if(signal<=0){signal=1.84f;events.emit(Cue::Check);}
        }else if(r.grounded&&r.speed()>=1.f&&r.h>1.55f&&r.reach.left<=0&&!r.slide && r.roll<=0){
            if(r.groundKind!=Kind::Gate&&r.groundKind!=Kind::Carrier&&r.groundKind!=Kind::Vault){
                V test=r.p+r.forward*1.3f;
                auto solid=ray(test+r.up*.51f,-r.up,1.04f,city.near);
                if(solid&&dot(solid.normal,r.up)>.8f&&clear(r.p+r.up*.056f,r.up,height,radius,city.near))
                    safe={city.origin,r.p+r.up*.045f,r.forward,r.up};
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
        machinery=0;
        for(auto &drone:city.scouts){
            if(!drone.activeAt(last)&&drone.activeAt(haulTime)){
                V source=drone.at(haulTime,r.p).p-r.p;
                float gain=ease(28.f,2.f,len(source));
                if(gain>.02f)events.emit(Cue::Pass,gain*.55f,dot(r.right(),norm(source)));
            }
        }
        for(const Hauler& path:city.freight){
            V source=path.at(haulTime)-r.p-Y*6;
            float distance=len(source);
            if(distance>72.f)continue;
            float near=ease(72.f,3.f,distance);
            float pan=dot(r.right(),norm(source));
            if(near>machinery){machinery=near;enginePan=pan;}
            // Opposing tripods touch down together. Sound the far pair once.
            for(float side:{1.f,-1.f}){
                auto foot=path.foot(haulTime,0,side);
                bool down=path.foot(last,0,side).planted;
                if(foot.planted!=down){
                    V impact=foot.p-r.p;
                    events.emit(foot.planted?Cue::Stride:Cue::Servo,near*.89f,dot(r.right(),norm(impact))*.91f);
                }
            }
        }
    }
    const char *hint()const{
        Cell here=city.origin+sector(r.p);
        V at=r.p+offset(city.origin);
        if(r.gravity.left>0)return "";
        if(r.carrier&&r.grounded&&r.up.y>.99f)return "Freight walker    /    Jump to carry its speed";
        if(r.gravity.denied>0)return "Aim at a wall or ceiling within 19 m";
        if(r.wall)return "SPACE    Kick off      Q    Bind";
        if(dot(r.up,Y)<.99f){
            if(r.gravity.range>0&&dot(r.gravity.surface,Y)<.5f)return "Q    Bind again       E    Return upright";
            return "E    Return upright";
        }
        if(r.floating&&dot(r.v,r.up)<-10)return "Hold C or CTRL    Roll on landing";
        if(r.floating)return r.grounded?"SPACE    Long jump":"Glide through the field";
        if(!finished&&at.x<-7.f&&at.x>-17.5f&&at.z>-14&&at.z<4)
            return r.gravity.range>0?"Q or RMB    Bind to wall":"Aim at the cyan band";
        if(!finished&&at.x>9.f&&at.z<-1.f&&at.z>-67&&here.y==0&&r.grounded)
            return "Board the walker from a yellow dock";
        if(r.gravity.range>0&&r.gravity.range<17.f&&(finished||fabsf(at.x)>3.6f||r.pitch>.36f))return "Q    Bind to surface";
        if(r.dropMeter>6)return "R    Recover      Hold C    Drop a level";
        for(auto &f:city.fields){
            float y=r.p.y-f.at.y;
            if(f.type==0&&len2(reject(r.p-f.at,Y))<sq(f.radius)&&fabsf(y)<1.6f)return "SPACE    Ride the updraft";
        }
        if(!finished&&here.y==0&&here.x==0&&fabsf(at.x)<5&&at.z<9.f){
            float pos=-at.z;
            if(pos<4.f)return "W A S D    Run     /     Left for gravity practice";
            if(pos<18.8f)return r.grounded?"SPACE    Jump the gap":"SPACE    Air step";
            if(pos<23.2f)return "Keep running to vault";
            if(pos<34.5f)return "Hold C or CTRL    Slide under";
            if(pos<40.f)return "Jump toward the left wall";
            if(pos<53.f)return "SPACE    Air step";
            if(pos<72.f)return "Pass the marked crossing";
        }
        if(visits<2&&finished&&signal<1.f&&time-firstTime<15)return "Explore freely      T    Retry the crossing";
        if(!r.grounded&&r.airStep&&r.airTime>.44f)return "SPACE    Air step";
        return "";
    }
};
inline Input rehearsal(const Game &g){
    Input input{};
    float z=-g.r.p.z;
    input.advance=z<76.3f?1.f:0.f;
    input.jump=(z>12.3f&&z<13&&g.r.grounded)||(z>38&&z<39&&g.r.grounded)||
               (g.r.wall&&z>49&&z<51);
    input.jumpDown=input.jump;
    input.duck=z>29&&z<35.5f;
    input.sideways=z>35.7f&&z<42?-.25f:z>49&&z<55?-.27f:0;
    float aim= z<34?-.154f:z<53?-.091f:z<65?-.21f:-.055f;
    input.lookY=(g.r.pitch-aim)*.06f;
    return input;
}
} // namespace gs
