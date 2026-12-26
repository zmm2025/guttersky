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
    TransitSound transit{};
    GardenSound garden{};
    bool running=false,finished=false,valid=true,trial=false;
    Frame3 reference()const{return Fold::frame({},city.origin);}
    V finish()const{return Fold::frame(city.origin,Cell{0,0,-9}).point({40,-12.6f,0});}
    static bool crossesMeter(Cell cell,V p){
        if(cell.z!=-9||cell.x<0||cell.x>1)return false;
        V local=Fold::frame({0,0,-9},cell).point(p);
        return fabsf(local.z)<1.36f&&fabsf(local.x-40.f)<5.13f&&local.y>-17.f&&local.y< -7.f;
    }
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
        auto beforeStep=Weir::read(city.origin,r.p,city.seed);
        listenToGarden(beforeStep.affinity);
        r.tick(city.near,city.fields,input,events,tick,beforeStep.axes.y);
        auto afterStep=Weir::read(city.origin,r.p,city.seed);
        Cell cell=afterStep.cell;
        V worldUp=afterStep.axes.y;
        if(cell!=city.origin){
            Frame3 convert=Fold::frame(cell,city.origin);
            r.rebase(convert);
            worldUp=convert.b*worldUp;
            city.origin=cell;
            city.refresh(r.p,true);
            city.moving(r.p,haulTime,last);
        }
        ward=afterStep.affinity>.91f?(afterStep.distance<.33f?2:afterStep.distance<.74f?3:5):district(cell,city.seed);
        r.gravity.mix=damp(r.gravity.mix,sat(.5f-.5f*dot(reference().b*worldUp,Y)),2.1f,tick);
        if(trial&&!finished&&crossesMeter(cell,r.p)){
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
            for(const auto& space:city.halls){
                float weight=space.amount(space.pose.local(head));
                chamber=std::max(chamber,space.resonance*weight);
            }
        }
        if(r.dropMeter>31.f&&!input.duck)reset();
        if(r.dropMeter>180.f)reset();
    }
    void listenToGarden(float affinity){
        garden={};
        V right=r.right();
        float canopy=0;
        for(const Solid& s:city.targets){
            bool stream=s.kind==Kind::Channel;
            if(!stream&&s.kind!=Kind::Trunk&&s.kind!=Kind::Garden)continue;
            V d=s.c-r.p-r.up*1.42f;
            if(stream&&s.form!=Solid::Form::Face){
                // The near bank may be many metres from the pool centre.
                V local=s.b.local(-d);
                d+=s.b*(s.form==Solid::Form::Box?clamp3(local,s.r):capped(local,s.r));
            }
            float dist2=len2(d);
            if(dist2>sq(32.f))continue;
            float dist=sqrtf(dist2);
            float pan=dot(right,norm(d));
            if(stream){
                float gain=ease(18.f,1.48f,dist)*((s.key&Steam)?1.f:.71f);
                if(gain>garden.water){garden.water=gain;garden.waterPan=pan;}
            }else{
                float gain=ease(19.f,2.9f,dist)*(s.kind==Kind::Trunk?.84f:.39f);
                canopy+=gain;
                if(gain>garden.leaves){garden.leaves=gain;garden.leafPan=pan;}
            }
        }
        for(const auto& cutter:city.cutters){
            V ear=r.p+r.up*1.43f;
            V delta=cutter.pose.point(cutter.tool(haulTime))-ear;
            float level=ease(48.f,3.3f,len(delta))*(.475f+.525f*cutter.bite(haulTime));
            if(level>garden.cutter){
                garden.cutter=level;
                garden.toolPan=dot(norm(delta),right);
                garden.toolPhase=cutter.phase(haulTime);
            }
        }
        for(const auto& room:city.halls){
            if(room.mill){
                V ear=room.pose.local(r.p+r.up*1.51f);
                V d=room.half-abs3(ear-room.center);
                float proximity=ease(-14.f,5.76f,std::min({d.x,d.y,d.z}));
                garden.silk=std::max(garden.silk,proximity);
                garden.stroke=Loom::cycle(haulTime,30);
                garden.phrase=Loom::cycle(haulTime,248);
                V q=ear-room.outlet;
                V delta=room.pose.b*(Loom::winding+Y*std::clamp(q.y-Loom::winding.y,0.f,Loom::travel)-q);
                float level=ease(46.f,4.f,len(delta))*(.25f+.75f*proximity);
                if(level>garden.loom){
                    garden.loom=level;
                    garden.loomPan=dot(right,norm(delta))*ease(.35f,4.17f,len(delta));
                }
            }
            if(room.quarry){
                // Let the music carry the runner out of the mine and across
                // its roof. Only the acoustic reflections stop at the hatch.
                V q=room.pose.local(r.p)-room.center;
                V d=room.half-abs3(q);
                float high=ease(0,room.half.y,q.y);
                float end=std::min({d.x,d.y+13.f,d.z});
                float presence=ease(-9.6f,3.2f,end);
                garden.salt=std::max(garden.salt,presence);
                garden.ridge=std::max(garden.ridge,presence*high);
            }
            if(room.radius<=0)continue;
            V ear=r.p+r.up*1.46f;
            V mouth=room.outlet;
            V q=room.pose.local(ear);
            V foot=mouth;
            foot.y=room.center.y-room.half.y+.39f;
            V closest={mouth.x,std::clamp(q.y,foot.y,mouth.y),mouth.z};
            V horizontal=reject(q-closest,Y);
            V direction=norm(horizontal);
            V source=room.pose.point(closest+direction*room.radius)-ear;
            float open=ease(mouth.y-5.f,mouth.y+5.7f,q.y);
            float splash=ease(32.f,1.51f,len(source))*(1.f-.73f*open);
            float lower=ease(23.3f,1.68f,len(foot-q));
            splash=std::max(splash*.783f,lower);
            if(splash>garden.spray){
                garden.spray=splash;
                // The middle of the column is surrounded by water.
                garden.sprayPan=dot(right,norm(source))*ease(room.radius,room.radius+2.2f,len(horizontal));
            }
            float threshold=room.amount(q)*ease(48.f,25.f,len(horizontal));
            garden.reservoir=std::max(garden.reservoir,std::max(threshold,.94f*splash));
        }
        // Let an isolated trough make a little sound without changing
        // the whole score. An orchard, an open bath or the weir can.
        garden.growth=sat(std::max(affinity,.76f*garden.water+ease(1.1f,5.76f,canopy)));
    }
    void listenToFreight(double last){
        machinery=0;ventilation=0;fanPan=0;
        transit={};
        for(const auto &car:city.cars){
            V source=car.frame.point({0,1.4f,0})-r.p-r.up*1.3f;
            float dist=len(source),gain=ease(78.f,4.6f,dist);
            float pan=dot(r.right(),norm(source));
            bool was=Tramway::trip(last,car.line,city.seed).stopped;
            if(was!=car.stopped&&gain>.02f&&car.n==1)
                events.emit(car.stopped?Cue::Brake:Cue::Depart,gain,pan);
            float motion=std::min(1.f,car.velocity*.063f);
            float level=gain*(.051f+.949f*motion);
            if(level>transit.train){
                float approach=dot(car.delta-r.supportVelocity,norm(source));
                transit.train=level;
                transit.trainPan=pan;
                transit.pitch=std::clamp(.66f+motion*.41f-approach*.0032f,.61f,1.15f);
            }
        }
        if(!city.origin.y&&std::abs(city.origin.x)<=1&&std::abs(city.origin.z)<=1){
            auto frame=reference();
            V head=frame.point(r.p+r.up*1.437f);
            V d=head-PrintHouse::platen;
            V nearest={std::clamp(d.x,-3.82f,3.82f),std::clamp(d.y,1.23f,9.14f),0};
            V offset=frame.b.local(nearest-d);
            float above=ease(-4.2f,1.f,d.y);
            transit.press=ease(21.46f,1.855f,len(offset))*(.21f+.79f*above);
            transit.pressPan=dot(r.right(),offset)/std::max(3.62f,len(offset));
            transit.phase=PrintHouse::phase(haulTime);
            transit.sorting=.847f*transit.press;
        }
        for(const auto& mail:city.sorters){
            V head=r.p+r.up*std::min(1.5f,r.h-.12f);
            V local=mail.pose.local(head)-mail.axle;
            float y=std::clamp(local.y,0.f,mail.rise);
            V toChain=mail.pose.b*(V{0,y,0}-local);
            float range=len(toChain);
            float gain=ease(22.46f,2.34f,range);
            transit.sorting=std::max(transit.sorting,ease(26.61f,8.4f,range));
            if(gain<=0)continue;
            if(gain>transit.mail){
                transit.mail=gain;
                transit.mailPan=dot(r.right(),toChain)/std::max(range,2.94f);
            }
            // Opposing trays pass the centres of the two end wheels at
            // the same time. Hear the closer wheel at the actual handoff.
            auto notch=[&](double t){
                double travel=t*mail.pace-mail.rise-.5*pi*mail.radius;
                return std::floor(travel*mail.slots/mail.length());
            };
            if(notch(last)!=notch(haulTime)){
                V source=mail.pose.b*(Y*(local.y>mail.rise*.5f?mail.rise:0.f)-local);
                float click=ease(19.8f,1.82f,len(source));
                if(click>.016f)events.emit(Cue::Tray,click,dot(r.right(),norm(source)));
            }
        }
        for(auto &car:city.lifts){
            V pos=car.pose.point(car.at(haulTime))-r.p;
            float dist=len(pos);
            float gain=ease(37.f,1.54f,dist);
            float pan=dot(r.right(),norm(pos-r.up*1.4f));
            bool rest=car.still(haulTime);
            if(gain>.015f&&rest!=car.still(last))events.emit(rest?Cue::Arrival:Cue::Departure,gain,pan);
            if(!rest&&gain>transit.lift){
                transit.lift=gain;transit.liftPan=pan;
            }
        }
        for(const Field& fan:city.fields){
            V source=fan.at-r.p;
            float dist=len(source);
            float gain=ease(24.f,2.6f,dist)*(fan.type?.62f:1.f);
            if(fan.silk){
                // The roar follows the column. Keep the rotor loudest at the grille.
                V jet=source+fan.axis*std::clamp(-dot(source,fan.axis),0.f,fan.height);
                float rush=.675f*ease(26.f,fan.radius*.675f,len(jet));
                if(rush>gain){gain=rush;source=jet;}
            }
            if(gain>ventilation){ventilation=gain;fanPan=dot(r.right(),source)/std::max(len(source),1.361f);}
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
        in.jumpDown=in.jump;
        float x=2.f*ease(13.f,29.f,z);
        in.sideways=std::clamp(.34f*(x-r.p.x),-.26f,.26f);
    }
    float pitch=lerp(.19f,-.28f,ease(0,10,-r.p.z));
    if(g.city.origin.z<0)pitch=.05f;
    in.lookY=(r.pitch-pitch)*.063f;
    return in;
}
} // namespace gs
