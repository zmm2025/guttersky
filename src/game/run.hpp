#pragma once
#include "runner.hpp"
#include <string>
namespace gs {
struct Options {
    static constexpr int count=11;
    float fov=71.f,sensitivity=.105f,motion=.84f;
    float volume=.77f,music=.65f,effects=.81f,ink=1.f;
    int quality=2,limit=144;
    bool hud=true,debug=false,invert=false,autoRun=true,fullRoll=true;
};
struct Anchor {
    Cell cell{};
    V at{0,.015f,3.5f},dir=-Z,up=Y;
};
// All starting points are addresses in the current seed. Browsing one
// must never move the runner, reset a trial, or change a machine's phase.
struct Departure {
    const char *name,*note;
    Cell cell;
    V foot,heading;
    float pitch;
    V lookout,aim;
    bool orchard=false;
    int trade=-1;
    Quarter::Trade quarter=Quarter::Other;
    enum Bank { Orchard, Works, Rope } bank=Orchard;
    // Resolve the door and heading against the same lot the player
    // will enter. A different seed may put this shop on a different hill.
    Anchor door(u64 seed)const{
        auto find=[&](Cell id,Anchor& start){
            if(Quarter::trade(id,seed)!=quarter)return false;
            Fabric f(id,seed);
            if(!f.tradeQuarter()||Concourse::plan(id,seed)||Cradle::foundation(id,seed)||
               SaltCut::measure(id,seed)||Loom::ward(id))return false;
            Quarter q(f);
            auto parcel=f.make(false);
            start={id,parcel.hub+Y*.018f,q.dir(norm(heading))};
            return true;
        };
        Anchor place;
        if(find(cell,place))return place;
        for(int r=1;r<=19;r++)for(int i=-r;i<r;i++){
            for(Cell d:{Cell{i,0,-r},Cell{r,0,i},Cell{-i,0,r},Cell{-r,0,-i}})
                if(find(cell+d,place))return place;
        }
        return {};
    }

    // Use a real station within this world. Search successive rings of
    // junctions instead of changing the seed or reserving extra lots.
    Concourse locate(u64 seed)const{
        auto preferred=Concourse::plan(cell,seed);
        if(preferred&&preferred.trade==trade)return preferred;
        for(int n=1;n<=12;n++)for(int i=-n;i<n;i++){
            for(Cell id:{Cell{5*i,0,-4*n},Cell{5*n,0,4*i},Cell{-5*i,0,4*n},Cell{-5*n,0,-4*i}}){
                auto site=Concourse::plan(id,seed);
                if(site&&site.trade==trade)return site;
            }
        }
        return {};
    }
    const char* title(u64 seed)const{
        if(trade<0)return name;
        auto c=locate(seed);
        return c?c.name():"Heat Exchange";
    }

    Anchor anchor(u64 seed)const{
        if(quarter!=Quarter::Other)return door(seed);
        if(cell==Stillhouse::first){
            Fabric city(cell,seed);
            return {cell,foot+Y*Stillhouse(city).stage,norm(heading)};
        }
        if(orchard){
            Weir w=Weir::plan(0,0,seed);
            Wetland wet(w,seed);
            float start=w.shoulder()*.78f;
            auto f=wet.place(start,RiverWard::line,.135f);
            if(bank==Rope){
                for(int j=0;j<Weir::vertical;j++){
                    auto a=Ropewalk::plan(w,seed,Weir::arcs+j);
                    if(a.use!=Ropewalk::Drying)continue;
                    f=a.floor(w,a.mid-13.32f,.038f);
                    break;
                }
            }else if(bank==Works){
                // Start on an actual vertex at the head of the longest
                // group of working yards. Aim along its first ramp.
                int longest=0,count=0,first=0;
                for(int i=0;i<Weir::vertical;i++){
                    count=wet.wards[i]?count+1:0;
                    if(count>longest){first=i+1-count;longest=count;}
                }
                if(longest){
                    auto& yard=wet.wards[first];
                    start=yard.mid-yard.half*.875f;
                    f=wet.place(start,yard.line,.067f);
                    V lip=yard.frame(w).p;
                    f.b.z=norm(reject(f.p-lip,f.b.y),f.b.z);
                    f.b.x=cross(f.b.y,f.b.z);
                }
            }
            auto bank=Weir::read(w.foot,f.p,seed).cell;
            auto at=Fold::frame(bank,w.foot)*f;
            return {bank,at.p,-at.b.z,at.b.y};
        }
        if(trade>=0){
            auto c=locate(seed);
            if(!c)return {};
            V p=foot;
            if(c.trade==Concourse::Foundry)p.z*=c.sign;
            else p.y+=c.deck;
            return {c.centre,p,heading,Y};
        }
        return {cell,foot,norm(heading),Y};
    }
};
inline constexpr Departure stops[]={
    {"Heat Exchange","The original roof above the public baths.",
        {},{0,.015f,3.5f},-Z,-.064f,{.51f,1.869f,3.5f},{-11.537f,12.386f,-39.6f}},
    {"Orange Market","The gallery above a working fruit market.",
        {0,0,-4},{23.414f,3.198f,-21.512f},{.23f,0,1},.138f,{20.44f,5.34f,-21.483f},{29,12.41f,15}},
    {"East Cistern","A waterwheel carries baskets up to the aqueduct.",
        {0,0,4},{37.19f,-15.986f,2.343f},-X,.47f,{36.73f,-14.16f,10.45f},{27.6f,-7.27f,.51f}},
    {"Selvedge","A silk mill stretching from the dye vats to the gardens.",
        CZ,{-17.219f,Loom::street+.014f,2.138f},X,.206f,{.65f,3.44f,-19},{-7,8.4f,11}},
    {"Salt Cut","Open stairs, mineral cliffs and a moving cutter.",
        {0,0,-2},{36.4f,-15.985f,0},-X,.16f,{33.941f,-12.711f,4.787f},{2.117f,2.11f,0}},
    {"Rainwell","A winding climb inside the storm drains.",
        CX-CZ,{-36.46f,-15.985f,0},X,.146f,{-25.67f,-5.11f,22.77f},{-8.186f,13.875f,-1}},
    {"Orchard Wall","The river turns up the face of the old dam.",
        {},{},-Z,.104f,{},{},true},
    {"Spice Bazaar","Run on woven shades above the spice traders.",
        {-5,0,8},{16.742f,.015f,0},Z,.384f,{36.73f,20.43f,3.699f},{9.611f,-.92f,-5.82f},false,Concourse::Spices},
    {"Foundry","Ride the counterweight beside a working drop forge.",
        {5,0,-4},{21.61f,-15.985f,12.249f},-X,.373f,{22.f,-6.512f,6.f},{12.1f,-11.f,11.62f},false,Concourse::Foundry},
    {"The Lantern","Two cities share the walls of one immense chimney.",
        {3,0,0},{-24.84f,55.91f,12.0648f},X,.227f,{-24.84f,57.548f,12.0648f},{74,87,24}},
    {"Sun Loft","Silk patterns hang above the weaving floor.",
        CZ,Loom::atPlate,Loom::byPlate,.034f,{-11.2f,57.884f,34.873f},{-19.72f,55.11f,18.42f}},
    {"Coppersmith Steps","Castings cool in the shops below the stair market.",
        {-2,0,4},{},X,-.074f,{},{},false,-1,Quarter::Steps},
    {"Palm House","The nursery draws warm water from the mill.",
        {-3,0,4},{},{1,0,.588f},-.076f,{},{},false,-1,Quarter::Planting},
    {"Sounding Well","A pressure main climbs out of the settling tanks.",
        {-1,0,3},{},{1,0,-.464f},.078f,{},{},false,-1,Quarter::Water},
    {"Paper Arcade","Follow the morning editions from press to freight car.",
        {-4,0,3},{},X,-.042f,{},{},false,-1,Quarter::News},
    {"Brine Station","Take the Siphon across the gorge to Springhead.",
        Siphon::head,{0,Siphon::deck+.015f,8.26f},-Z,.121f,{-8.071f,2.03f,12.12f},{7.35f,-8.153f,0}},
    {"Springhead","The return cable runs to Brine Station.",
        Siphon::tail,{0,Siphon::deck+.015f,-8.26f},Z,.121f,{-.728f,-4.5f,-7.61f},{-15.62f,.88f,4.88f}},
    {"Eider Slip","Shipwrights mend a ferry under the Lantern.",
        Drydock::slip,{-33.77f,Drydock::deck+.015f,-24.426f},{.774f,0,1},.182f,{-34.762f,-4.719f,-22.636f},{-17.71f,-.63f,2.964f}},
    {"Chandlers","Two spiral ramps serve the old customs canal.",
        {3,0,3},{32.693f,-15.983f,14.476f},{-1,0,-.344f},-.069f,{26.06f,-11.862f,8.636f},{-5.782f,-7.433f,-4.284f}},
    {"Tideglass","Cross above the night post at the head of the river.",
        {0,0,-24},{-26.45f,-15.982f,1.658f},{1,0,-.105f},.109f,{-23.85f,-13.94f,4.954f},{12.f,-7.574f,1.494f}},
    {"Mill Reach","Follow the working river through the floodgates.",
        {},{},-Z,-.038f,{},{},true,-1,Quarter::Other,Departure::Works},
    {"The Ropewalk","Clear the hoist wells above the drying yards.",
        {},{},-Z,.067f,{},{},true,-1,Quarter::Other,Departure::Rope},
    {"The Stillhouse","Cross the sorting gap and climb to the roof gardens.",
        Stillhouse::first,{-19.635f,Stillhouse::street+.017f,1.374f},X,-.076f,
        {-13.617f,1.831f,.971f},{16.118f,1.62f,1.416f}},
    {"Bell Court","Cross the heat pipes to the Stillhouse roof.",
        BellCourt::first,{17.823f,BellCourt::street+2*BellCourt::rise+.017f,18.238f},X,.037f,
        {10.197f,-12.913f,16.335f},{-3.f,-7.644f,0}}
};
constexpr int stopCount=int(std::size(stops));

struct Game {
    City city;
    Runner r;
    Events events;
    Anchor safe;
    Cell checkpoint{};
    float clock=0,resetFlash=0,signal=0,delta=0;
    double time=0,firstTime=0,best=0,haulTime=0;
    double boarded=-100.,lastBrush=-1.;
    bool onCable=false;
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
    void restart(u64 seed,Anchor from={}){
        double pb=city.seed==seed?best:0;
        city.reset(seed,from.cell);
        transit={};garden={};boarded=-100.;lastBrush=-1.;onCable=false;ventilation=fanPan=0;events.sounds.clear();
        safe=from;r=Runner{};r.p=safe.at;r.forward=safe.dir;r.up=r.floorN=safe.up;
        checkpoint=from.cell;clock=resetFlash=signal=0;
        time=0;firstTime=0;chamber=0;machinery=enginePan=0;sense=0;visits=0;ward=0;running=false;finished=false;valid=true;best=pb;
        city.refresh(r.p,true);
        city.moving(r.p,haulTime,haulTime);
    }
    void depart(int stop){
        const auto &place=stops[stop];
        trial=false;
        restart(city.seed,place.anchor(city.seed));
        r.pitch=place.pitch;
        ward=place.orchard?2:district(city.origin,city.seed);
        listenToGarden(place.orchard?1.f:0.f);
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
        if(city.origin==Cell{})listenToWash(last);
        r.tick(city.near,city.fields,input,events,tick,beforeStep.axes.y);
        if(!city.linen.empty()||r.brush>0)rustle();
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
    void rustle(){
        float rate=len(r.v);
        V crown=r.p+r.up*(r.h-.144f);
        float score=0,side=r.sweep,weight=0;
        if(rate>.45f)for(auto& s:city.linen){
            V q=s.pin.local(crown);
            if(fabsf(q.y+s.drop*.5f)>.5f*s.drop+.27f)continue;
            V toward=s.pin.p-crown;
            float reach=dot(toward,r.forward);
            float delta=dot(r.right(),toward);
            float distance=fabsf(delta)-s.width*.5f;
            if(distance>.43f||fabsf(q.z)>2.16f||fabsf(q.x)>s.width*.5f+2.f)continue;
            // A forearm leads a shoulder through the hanging edge.
            if(r.grounded&&!r.slide&&r.h>1.61f&&dot(r.v,r.forward)>.64f&&
               r.reach.left<=0&&!r.grip.active&&fabsf(dot(r.forward,s.pin.b.z))>.358f){
                float lead=ease(std::clamp(rate*.186f+.65f,1.08f,2.13f),.538f,reach);
                float w=lead*ease(-.771f,-.067f,reach)*ease(.411f,.063f,distance);
                float which=delta>0?1.f:-1.f;
                float priority=w*(which==r.sweep?1.48f:1.f)/(1.f+.87f*fabsf(delta));
                if(priority>score){
                    score=priority;side=which;weight=w;
                    r.sweepPast=ease(.852f,-.09f,reach);
                }
            }
            float offset=std::clamp(delta,-.26f,.26f);
            if(haulTime-lastBrush<.218||fabsf(q.z)>.48f)continue;
            if(s.gap2(crown)>=sq(.256f)&&s.gap2(crown-r.up*.261f+r.right()*offset)>=sq(.24f)&&
               s.gap2(crown-r.up*.098f+r.forward*.399f+r.right()*offset)>=sq(.152f))continue;
            events.emit(Cue::Brush,.372f+.553f*ease(.52f,10.f,rate),std::clamp(delta*1.31f,-.81f,.81f));
            lastBrush=haulTime;
        }
        if(r.brush<.057f)r.sweep=side;
        r.brush=approach(r.brush,r.sweep==side?weight:0,tick*(weight>r.brush?13.5f:8.31f));
    }
    void listenToWash(double last){
        using N=NightWash;
        V ear=r.p+r.up*(r.slide?.74f:1.52f);
        V door=ear-V{N::drive.x,N::street+1.45f,N::mid};
        if(fabsf(door.x)>28.f||fabsf(door.z)>11.f||fabsf(door.y)>10.f)return;
        float aisle=ease(9.536f,1.73f,fabsf(door.z))*ease(8.452f,2.77f,fabsf(door.y));
        if(aisle<=.001f)return;
        // Resolve the stereo image from the actual banks. A pair on
        // opposite sides of the aisle mustn't switch ears at the centre.
        float weight=0,pan=0;
        auto& x=N::frontages;
        for(int j=0;j<5;++j)for(int side:{-1,1}){
            if(!N::drum(side<0,j))continue;
            V d=V{std::clamp(ear.x,x[j]+.798f,x[j+1]-.798f),N::street+1.429f,N::mid+side*1.481f}-ear;
            float power=1.f/(2.65f+len2(d));
            weight+=power;
            pan+=dot(r.right(),d)*power/std::max(1.44f,len(d));
        }
        garden.washers=aisle*ease(.0048f,.198f,weight);
        garden.washerPan=pan/weight;
        garden.washerPhase=float(std::fmod(haulTime,N::cycle)/N::cycle);
        for(int end:{0,1}){
            if(!N::clack(last,haulTime,end))continue;
            float sign=end?1.f:-1.f;
            V d=N::drive+V{sign*.5f*N::span,0,sign*N::turnRadius}-ear;
            float gain=aisle*ease(18.7f,4.685f,len(d));
            if(gain>.012f)events.emit(Cue::Hanger,gain,dot(r.right(),norm(d))*.84f);
        }
    }
    void listenToGarden(float affinity){
        garden={};
        V right=r.right();
        // A single piece follows the working bank through all eight plots.
        // Walk across to the orchard or over either lip to leave it behind.
        if(affinity>0)Weir::nearby(city.origin,r.p,0,city.seed,[&](const Weir& w,Frame3 frame){
            auto q=w.project(frame.local(r.p));
            float inside=std::min(q.distance,w.length()-q.distance)-w.shoulder();
            float across=ease(59.f,20.f,fabsf(q.side-RiverWard::line));
            float level=q.weight*across*ease(-49.f,37.f,inside)*ease(73.f,34.f,q.lift);
            garden.locks=std::max(garden.locks,level);
        });
        Cell dock=Drydock::slip-city.origin;
        if(std::abs(dock.x)<4&&std::abs(dock.z)<4){
            auto f=Fold::frame(city.origin,Drydock::slip);
            V q=f.local(r.p+r.up*1.52f);
            // The awning shelters the hull, but sound escapes through
            // the open lock and the alleys behind the sail loft.
            V d=q-(clamp3(q-V{0,1.5f,26.82f},{106.f,26.5f,58.18f})+V{0,1.5f,26.82f});
            garden.dock=ease(38.f,3.f,len(d));
            V hull=clamp3(q+V{14.12f,10.56f,0},{57.29f,7.44f,7.1f})-V{14.12f,10.56f,0};
            V tools=hull-q;
            garden.rigging=ease(54.f,1.6f,len(tools));
            garden.riggingPan=dot(right,f.b*norm(tools));
        }
        float canopy=0;
        for(const Solid& s:city.targets){
            bool stream=s.kind==Kind::Channel||(s.kind==Kind::Pipe&&(s.key&Laundry));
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
        for(const auto& press:city.presses){
            if(!press.strikes(haulTime,haulTime-tick))continue;
            V d=press.pose.point(press.at(0,DropForge::die,0))-r.p-r.up*1.422f;
            float distance=len(d);
            if(distance<52.f)events.emit(Cue::Strike,ease(52.f,1.994f,distance),dot(d,right)/std::max(2.4f,distance));
        }
        for(const auto& wheel:city.wheels){
            V source=wheel.pose.point(wheel.foot(0,0))-r.p-r.up*1.43f;
            float dist=len(source);
            float level=ease(39.62f,2.54f,dist);
            float pan=dot(right,source)/std::max(dist,2.92f);
            if(level>0&&wheel.scoop(haulTime,haulTime-tick))events.emit(Cue::Dip,level,pan);
            level*=.624f;
            if(level>garden.water){garden.water=level;garden.waterPan=pan;}
            V hub=wheel.pose.point(wheel.axle)-r.p-r.up*1.43f;
            float motor=ease(31.81f,4.11f,len(hub));
            if(motor>garden.wheel){
                garden.wheel=motor;
                garden.wheelPan=dot(right,hub)/std::max(3.7f,len(hub));
                constexpr double period=Noria::beat*16;
                garden.wheelPhase=float(fmod(haulTime,period)/period);
            }
        }
        for(const auto& cart:city.porters){
            auto s=cart.at(haulTime),before=cart.at(haulTime-tick);
            V source=cart.pose.point(cart.load(s))-r.p-r.up*1.39f;
            float dist=len(source);
            if(dist>29.f)continue;
            float gain=ease(29.f,1.36f,dist);
            float pan=dot(right,source)/std::max(dist,1.426f);
            if(s.handing&&!before.handing)events.emit(Cue::Delivery,gain,pan);
            float moving=len(cart.load(s)-cart.load(before))/tick;
            float level=gain*ease(.038f,4.373f,moving);
            if(level>garden.porters){garden.porters=level;garden.cartPan=pan;}
        }
        for(const auto& shaft:city.shafts){
            V ear=shaft.pose.local(r.p+r.up*1.61f);
            V cross=shaft.pose.b.local(right);
            float weight=0,balance=0;
            Lamplighter::traffic(shaft,haulTime,ear,84.f,[&](const Lamplighter& lamp,int i,Frame3 seat,float d){
                V source=seat.p-ear-seat.b.y*1.31f;
                float gain=ease(76.f,7.f,d)*(.34f+.66f*ease(33.f,4.f,d));
                if(!gain)return;
                balance+=dot(cross,norm(source))*gain*gain;
                weight+=gain*gain;
                garden.boiler=std::max(garden.boiler,gain);
                if(d>32.f)return;
                // Opposite legs land together. Localize the nearer shoe
                // and play one strike for the pair, on the contact tick.
                for(int l=0;l<2;l++){
                    auto leg=lamp.leg(haulTime,i,l);
                    if(leg.phase>=tick*lamp.speed/lamp.gait())continue;
                    V a=leg.pad.p-ear,b=lamp.leg(haulTime,i,3-l).pad.p-ear;
                    V shoe=len2(a)<len2(b)?a:b;
                    float impulse=ease(29.f,2.3f,len(shoe));
                    if(impulse>.048f)events.emit(Cue::Stamp,impulse,dot(cross,norm(shoe)));
                }
            });
            if(weight>0)garden.boilerPan=balance/weight;
        }
        // Pan toward the closest suspended bolt, including while it
        // rounds the headwheel. The machine has its own world clock.
        for(const auto& spindle:city.spindles){
            V ear=r.p+r.up*1.51f;
            V point=spindle.pose.local(ear);
            if(fabsf(point.x-spindle.axle.x)>20.f||fabsf(point.z-spindle.axle.z)>24.f)continue;
            for(int i=0;i<spindle.slots;i++){
                V delta=spindle.center(haulTime,i)-point;
                float d=len(delta);
                float load=ease(18.f,2.83f,d);
                if(load>garden.sheave){
                    garden.sheave=load;
                    garden.sheavePan=dot(right,norm(spindle.pose.b*delta))*ease(1.2f,4.f,d);
                }
            }
        }
        for(const auto& room:city.halls){
            if(room.bells){
                V ear=room.pose.local(r.p+r.up*1.53f);
                // The chime is a punctual sound from an actual mouth
                // above the court. The music follows the whole square.
                float edge=std::max(fabsf(ear.x)-19.616f,fabsf(ear.z)-20.916f);
                float height=std::max(BellCourt::street-ear.y,ear.y-BellCourt::sounder.y-12.f);
                garden.court=std::max(garden.court,ease(20.f,1.f,std::max(edge,height)));
                if(BellCourt::toll(haulTime,haulTime-tick)){
                    V d=BellCourt::sounder-ear;
                    float level=ease(107.f,9.f,len(d));
                    if(level>.015f)events.emit(Cue::Toll,level,.819f*dot(right,room.pose.b*norm(d)));
                }
            }
            if(room.condensing){
                // The score reaches the roof gardens. Below the fins
                // the four spillways take over as the ear approaches
                // a particular drain. Pan in the listener's local frame.
                V ear=room.pose.local(r.p+r.up*1.49f);
                V gap=room.half-abs3(ear-room.center);
                float blend=ease(-12.51f,3.675f,std::min({gap.x,gap.z,gap.y+7.269f}));
                garden.condensate=std::max(garden.condensate,blend);
                if(blend>.001f){
                    float power=0,pan=0;
                    for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
                        V d=V{i*9.164f,Stillhouse::pit+1.16f,j*12.34f}-ear;
                        d.z-=std::clamp(d.z,-4.936f,4.936f);
                        float level=58.f/(58.f+len2(d));
                        power+=level;
                        pan+=dot(right,room.pose.b*d)*level/std::max(1.483f,len(d));
                    }
                    float wet=std::min(1.f,power)*blend*ease(-4.f,3.4f,gap.y);
                    if(wet>garden.gutter){
                        garden.gutter=wet;
                        garden.gutterPan=pan/power;
                    }
                }
            }
            if(room.settling){
                // Closest of the three valve chambers. Their thuds carry
                // out of both doors and up through the metal galleries.
                V ear=room.pose.local(r.p+r.up*1.51f);
                V source=room.outlet-ear;
                source.z-=std::clamp(source.z,-5.943f,5.943f);
                float gain=ease(42.f,3.54f,len(source))*(.369f+.631f*room.amount(ear));
                if(gain>garden.pump){
                    garden.pump=gain;
                    garden.pumpPan=dot(right,room.pose.b*source)/std::max(2.14f,len(source));
                }
            }
            if(room.lantern){
                V ear=room.pose.local(r.p+r.up*1.54f)-room.center;
                V gap=room.half-abs3(ear);
                float blend=ease(-23.f,1.6f,std::min({gap.x,gap.z,gap.y}));
                garden.draft=std::max(garden.draft,blend);
                garden.arc=ease(13.f,137.f,gap.y);
            }
            if(room.market){
                // Open doors let the trading floor carry across the stairs.
                // The music can still be heard outside the glazed roof.
                V ear=room.pose.local(r.p+r.up*1.52f);
                V gap=room.half-abs3(ear-room.center);
                float doors=std::min(gap.x,gap.z);
                float blend=ease(-16.1f,1.48f,std::min(doors,gap.y+8.16f));
                if(room.market==1+Concourse::Water){
                    garden.sluice=std::max(garden.sluice,blend);
                    garden.rhythm=float(fmod(haulTime,Noria::beat*56)/(Noria::beat*56));
                }
                else if(room.market==1+Concourse::Foundry){
                    garden.forge=std::max(garden.forge,blend);
                    garden.beat=float(fmod(haulTime,60.)/60.);
                }else if(room.market==1+Concourse::Spices)garden.spices=std::max(garden.spices,blend);
                else garden.market=std::max(garden.market,blend);
                float bustle=ease(-3.81f,6.f,std::min(doors,gap.y));
                if(room.market==1+Concourse::Water)bustle*=.36f;
                if(room.market==1+Concourse::Foundry)bustle=0;
                garden.stalls=std::max(garden.stalls,bustle);
            }
            if(room.mill){
                V ear=room.pose.local(r.p+r.up*1.51f);
                V d=room.half-abs3(ear-room.center);
                float proximity=ease(-14.f,5.76f,std::min({d.x,d.y,d.z}));
                garden.silk=std::max(garden.silk,proximity);
                garden.stroke=Loom::cycle(haulTime,30);
                garden.phrase=Loom::cycle(haulTime,248);
                V q=ear-room.outlet;
                V origin={Loom::tableX,Loom::ridge+3.f,Loom::rimZ};
                V end={Loom::drainX,Loom::bale+3.f,80.f+Loom::outlet};
                float f=sat(dot(q-origin,end-origin)/len2(end-origin));
                V cloth=room.pose.b*(lerp(origin,end,f)-q);
                float flutter=ease(23.f,2.16f,len(cloth))*proximity;
                if(flutter>garden.tenter){
                    garden.tenter=flutter;
                    garden.tenterPan=dot(right,norm(cloth))*ease(1.f,6.f,len(cloth));
                }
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
        bool riding=Siphon::car(r.carrier);
        if(riding&&!onCable&&haulTime-boarded>44.)boarded=haulTime;
        onCable=riding;
        // The orchestration begins under the first footfall on deck.
        // Let the phrase resolve as the runner enters the other station.
        float passage=float(haulTime-boarded);
        if(passage>=0&&passage<45.f){
            transit.passage=passage;
            transit.crossing=ease(45.f,39.f,passage);
        }
        Siphon::traffic(city.origin,r.p,haulTime,last,119.f,[&](const Siphon::Coach& car){
            V foot=car.frame.local(r.p);
            V source=car.frame.point({0,-1.88f,std::clamp(foot.z,-6.61f,6.61f)})-r.p-r.up*1.43f;
            float gain=ease(106.f,5.f,len(source));
            if(gain<.001f)return;
            float pan=dot(norm(source),r.right());
            bool idle=car.trip.stopped();
            if(Siphon::trip(last,car.trip.lane).stopped()!=idle)
                events.emit(idle?Cue::Brake:Cue::Depart,(idle?.609f:.773f)*gain,pan);
            float movement=fabsf(car.trip.rate)/float(Siphon::cruise);
            float level=gain*(.064f+.936f*movement);
            if(level>transit.rope){
                float receding=dot(car.delta-r.supportVelocity,norm(source));
                transit.rope=level;transit.ropePan=pan;
                transit.ropePitch=std::clamp(.663f+.392f*movement-receding*.0029f,.61f,1.22f);
            }
        });
        for(const auto &car:city.cars){
            V source=car.frame.point({0,1.4f,0})-r.p-r.up*1.3f;
            float dist=len(source),gain=ease(78.f,4.6f,dist);
            float pan=dot(r.right(),norm(source));
            bool was=Tramway::trip(last,car.line,city.seed).stopped;
            if(was!=car.stopped&&gain>.02f&&car.n==1)
                events.emit(car.stopped?Cue::Brake:Cue::Depart,gain,pan);
            float motion=std::min(1.f,car.velocity/float(Tramway::cruise));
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
        for(const auto& bale:city.bales){
            V source=bale.pose.point(bale.top(haulTime))-r.p-r.up*1.27f;
            float gain=.658f*ease(26.1f,1.36f,len(source));
            if(gain<.007f)continue;
            float pan=dot(r.right(),norm(source));
            bool rest=bale.still(haulTime);
            if(rest!=bale.still(last))events.emit(rest?Cue::Tray:Cue::Departure,gain,pan);
            float motion=ease(0,.017f,fabsf(bale.travel(haulTime)-bale.travel(last)));
            if(motion*gain>transit.lift){
                transit.lift=motion*gain;
                transit.liftPan=pan;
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
        for(const auto& s:city.targets)if(s.kind==Kind::Vent&&s.form==Solid::Form::Box){
            V source=s.c+s.b.y*s.r.y-r.p-r.up*1.22f;
            float gain=.317f*ease(8.36f,.83f,len(source));
            if(gain>ventilation){ventilation=gain;fanPan=dot(r.right(),norm(source));}
        }
        for(const auto& s:city.targets)if(s.kind==Kind::Power&&(s.key&Intake)&&
            s.form==Solid::Form::Cylinder&&s.r.x>1.63f){
            V source=s.c-r.p-r.up*1.414f;
            float gap=std::max(.01f,len(source)-.78f*s.r.x);
            float gain=.643f*ease(23.4f,1.64f,gap);
            if(gain>ventilation){ventilation=gain;fanPan=dot(r.right(),norm(source));}
        }
        for(auto &drone:city.scouts){
            auto pose=drone.at(haulTime);
            V source=drone.pose.point(pose.p)-r.p;
            float gain=ease(21.f,1.77f,len(source));
            if(gain<.002f)continue;
            float pan=dot(r.right(),norm(source));
            float whirr=.336f*gain*(1.f-.64f*pose.scan);
            if(whirr>ventilation){ventilation=whirr;fanPan=pan;}
            if(pose.scan>.73f&&!drone.activeAt(last))events.emit(Cue::Pass,gain*.364f,pan);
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
