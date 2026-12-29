#include "game/guide.hpp"
#include "game/survey_run.hpp"
#include "view/camera.hpp"
#include <chrono>
#include <cstdio>

using namespace gs;
namespace {
using namespace gs::routes;
bool settle(Guide& guide,const Game& game){
    auto limit=std::chrono::steady_clock::now()+std::chrono::seconds(30);
    while(guide.busy&&std::chrono::steady_clock::now()<limit){
        guide.update(game,0);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return !guide.busy;
}
bool follow(const Path& p,u64 seed,const char* name,float lead=2.f){
    if(!p.arrived||p.steps.size()<2||!p.pin.valid){
        printf("%s no route, %zu steps\n",name,p.steps.size());return false;
    }
    Game g;
    auto& first=p.steps.front();
    V dir=norm(reject(p.steps[1].p-first.p,first.up));
    g.restart(seed,{p.origin,first.p+first.up*.02f,dir,first.up});
    SurveyRun trial;
    float worst=0;
    int old=0,idle=0,changes=0;
    int bound=18000+int(p.length/(7.f*tick));
    for(int i=0;i<bound&&!trial.done;i++){
        auto input=trial.input(g,p,lead);
        if(trial.cursor!=old||approachingTram(g,p,trial.cursor))idle=0;
        auto next=p.next(trial.cursor);
        int wait=next.tram?int((next.tram.count()+1.25)*Tramway::leg/tick):next?9300:1320;
        if(++idle>wait||g.resetFlash>0)break;
        old=trial.cursor;
        auto before=g.city.origin;
        g.step(input);
        if(before!=g.city.origin)changes++;
        g.events.sounds.clear();
        auto pos=Fold::frame(p.origin,g.city.origin).point(g.r.p);
        worst=std::max(worst,len(pos-p.steps[old].p));
    }
    auto here=Fold::frame(p.origin,g.city.origin).point(g.r.p);
    printf("%s %.1fm %d changes %.2fs %d/%zu last %.2f %.2f %.2f offset %.2f\n",
        name,p.length,changes,g.clock,old,p.steps.size(),here.x,here.y,here.z,worst);
    return trial.done&&len(here-p.pin.p)<2.08f;
}
bool pickBank(Game& g,Guide& guide){
    auto seed=g.city.seed;
    auto w=Weir::plan(0,0,seed);
    V target=Wetland(w,seed).place(584,-55.f).p;
    V gaze=norm(target-(g.r.p+Y*1.665f));
    g.r.forward=norm(reject(gaze,Y));g.r.pitch=asinf(gaze.y);
    Lens eye=eyes(g.r,74,1);
    // Replace an active request. A late answer must not move this pin.
    guide.mark(g,eye.p,-Y);
    guide.mark(g,eye.p,eye.dir);
    guide.button(false,.025f);
    if(!settle(guide,g)||!guide.path.arrived)return false;
    auto& path=guide.path;
    if(std::abs(guide.distance(g.r.p)-path.length)>.151f)return false;
    bool valid=path.pin.owner.y>0&&path.length>500.f&&path.length<950.f&&
        len(path.pin.target-target)<6.f&&dot(Y,path.steps.back().up)<.52f;
    return valid&&follow(path,seed,"Orchard Wall");
}
bool detour(Game& g,Guide& guide){
    auto seed=g.city.seed;
    // The player has descended onto a different street. The first pin
    // should still refer to the same place in the new local coordinate frame.
    auto original=guide.path.pin;
    u64 token=guide.path.generation;
    g.restart(seed,{CX,{-1.f,5.317f,-3.21f},X});
    for(int k=0;k<200&&!guide.busy;k++){g.step({});guide.update(g,tick);}
    if(!guide.busy||!settle(guide,g))return false;
    if(!guide.path.arrived||guide.path.generation<=token||guide.path.origin!=CX)return false;
    auto q=Fold::frame({},CX).point(guide.path.pin.p);
    if(len(q-original.p)>1.28f||len(guide.path.steps.front().p-g.r.p)>.5f)return false;
    auto end=guide.path.steps.back();
    g.r.p=end.p;
    guide.update(g,tick);
    if(guide.reached<=0||!guide.path.steps.empty())return false;
    guide.update(g,1.f);
    return !guide.path.pin.valid;
}
bool rail(Game& g,Guide& guide){
    g.restart(homeSeed);
    V gaze=norm(V{.1f,-1.1f,-30.58f}-(g.r.p+Y*1.665f));
    g.r.forward=norm(reject(gaze,Y));g.r.pitch=asinf(gaze.y);
    Lens eye=eyes(g.r,74,1);
    guide.mark(g,eye.p,eye.dir);
    guide.button(false,.014f);
    if(!settle(guide,g)||!guide.path.arrived)return false;
    bool contact=false;
    for(auto& step:guide.path.steps)if(step.move==Move::Vault)
        contact|=fabsf(step.edge.z+11.49f)<.073f&&fabsf(step.edge.y-.93f)<.08f&&
                 fabsf(step.side.x)>.97f&&step.width>2.5f;
    return contact&&follow(guide.path,homeSeed,"Post office handrail");
}
bool directory(Game& g,Guide& guide){
    g.restart(homeSeed);
    auto start=g.r.p;
    auto door=stops[9].anchor(homeSeed);
    guide.destination(g,door);
    if(!settle(guide,g)||!guide.path.arrived||g.city.origin!=Cell{}||len(g.r.p-start)>.001f)return false;
    V target=Fold::frame(guide.path.origin,door.cell).point(door.at);
    if(len(guide.path.pin.p-target)>.2f||!follow(guide.path,homeSeed,"Through the upper intake"))return false;
    guide.destination(g,stops[0].anchor(homeSeed));
    return guide.reached>0&&!guide.busy;
}
bool controls(Game& g,Guide& guide){
    g.restart(homeSeed);
    auto eye=eyes(g.r,74,1);
    for(int j=0;j<4;j++){
        guide.mark(g,eye.p,j==3?-Y:X);
        guide.button(true,.35f);
        if(!guide.armed)return false;
    }
    guide.button(true,.1f);
    if(guide.busy||guide.armed||guide.path.pin.valid)return false;
    guide.mark(g,eye.p,-Y);
    if(!settle(guide,g))return false;
    guide.update(g,.024f);
    if(guide.reached<=0)return false;
    guide.clear();
    return !guide.reached&&!guide.path.pin.valid;
}
bool nightPost(){
    int rides=0,arrivals=0,retries=0;
    for(int line:{-10,0,5})for(int side:{-1,1})for(double phase:{1.37,4.87,13.23}){
        Cell from{line,0,-4},middle=Tramway::after(from),to=Tramway::after(middle);
        Game game;
        V wait=Tramway::doorstep(from,homeSeed,side);
        game.haulTime=Tramway::period*4-Tramway::offset(line,homeSeed)+phase;
        game.restart(homeSeed,{from,wait+Y*.018f,-X*side});
        Guide guide;
        V target=Tramway::doorstep(to,homeSeed,-side);
        guide.destination(game,{to,target});
        if(!settle(guide,game)||!guide.path.arrived||!guide.path.next().tram||
           guide.path.next().tram.exit!=to||guide.path.next().tram.enter!=from)return false;
        if(std::abs(guide.distance(game.r.p)-2*Tramway::spacing)>.14)return false;
        auto entry=guide.lift(game);
        if(!entry.tram||entry.aboard||entry.ready!=(phase<Tramway::dwell))return false;
        if(phase<Tramway::dwell){
            // Let one go. An archived door position must not tell us
            // to walk out onto an empty track after departure.
            for(int i=0;i<742;i++)game.step({});
            guide.update(game,tick);
            auto missed=guide.lift(game);
            if(!missed.tram||missed.ready||missed.seconds<8) return false;
            retries++;
        }
        SurveyRun trial;
        bool onboard=false,passing=false,exit=false;
        for(int i=0;i<9777&&!guide.reached&&!guide.busy;i++){
            auto msg=guide.lift(game);
            if(msg.aboard){
                if(!msg.tram)return false;
                onboard=true;
                if(game.city.origin.z==middle.z&&!msg.ready)passing=true;
                if(msg.ready){
                    if(game.city.origin.z!=to.z)return false;
                    exit=true;
                }
            }
            game.step(trial.input(game,guide.path));
            game.events.sounds.clear();
            guide.update(game,tick);
            if(game.resetFlash>0)return false;
        }
        rides+=onboard&&passing&&exit;
        if(guide.reached&&!guide.lift(game)&&!game.r.carrier&&
           len(Fold::frame(to,game.city.origin).point(game.r.p)-target)<2.07f)arrivals++;
    }
    printf("Mail tram %d rides, %d exits, %d missed departures\n",rides,arrivals,retries);
    return rides==18&&arrivals==18&&retries==6;
}
bool markTram(){
    Game g;
    V point=Tramway::doorstep({},homeSeed,-1);
    g.haulTime=1.41;
    g.restart(homeSeed,{{},point+Y*.01f,X});
    Atlas map(Request{{},homeSeed,g.r.p,{},{},{},1,g.haulTime});
    V eye=g.r.p+Y*1.64f;
    auto pin=map.pick(eye,norm(X-Y*.442f));
    auto trip=Plot(map).find(g.r.p,pin);
    if(!pin.ticket||!trip.next().tram||trip.next().tram.exit!=Tramway::after({}))return false;
    auto begin=Tramway::pose({},0,-.5*Tramway::pitch,homeSeed);
    g.restart(homeSeed,{{},begin.point({0,Tramway::threshold+.01f,0}),-Z});
    for(int k=0;k<937;k++)g.step({});
    if(!g.r.carrier)return false;
    // Mark while moving. Stay on this car until the chosen exit.
    Guide guide;
    Cell dest{0,0,-8};
    guide.destination(g,{dest,Tramway::doorstep(dest,homeSeed,-1)});
    if(!settle(guide,g))return false;
    auto ride=guide.lift(g);
    return ride.tram&&ride.aboard&&!ride.ready&&ride.seconds>22.f&&guide.path.next().tram.exit==dest;
}
bool signalTiming(){
    for(float start:{0.f,4.f,7.f,10.f,20.f,45.f,51.f}){
        Game g;
        g.haulTime=start;
        g.restart(homeSeed,{{},{32.f,Borough::street+.014f,1.5f},X});
        Path path;
        path.arrived=true;
        for(int x=32;x<=46;x++)path.steps.push_back({{float(x),Borough::street,1.5f},Y});
        // There is a crossing here. A train should never hold runners on
        // the bridge above the very same crossing.
        if(start==0.f&&!approachingTram(g,path,0))return false;
        Path bridge=path;
        for(auto& t:bridge.steps)t.p.y+=8;
        if(approachingTram(g,bridge,0))return false;
        SurveyRun trial;
        for(int i=0;i<1500&&!trial.done;i++){
            g.step(trial.input(g,path));
            g.events.sounds.clear();
            if(g.resetFlash>0||g.r.carrier)return false;
        }
        if(!trial.done)return false;
    }
    return true;
}
bool neighborhoods(){
    for(Cell id:{Cell{-2,0,4},Cell{-3,0,4},Cell{-1,0,3},Cell{-4,0,3}}){
        Atlas map(Request{id});
        auto ward=City::build(id,homeSeed);
        if(!ward.name)return false;
        for(V axis:{X,-X,Z,-Z}){
            V edge=axis*30.216f+Y*Quarter::grade;
            for(bool out:{true,false}){
                V a=out?ward.hub:edge,b=out?edge:ward.hub;
                auto path=Plot(map).find(a,Pin{b,Y,id,true,b},6400);
                if(!follow(path,homeSeed,ward.name))return false;
            }
        }
    }
    return true;
}
bool chandlery(){
    auto dock=stops[17].anchor(homeSeed),street=stops[18].anchor(homeSeed);
    auto furnace=stops[8].anchor(homeSeed);
    auto trip=[&](Anchor from,Anchor to,const char* why,float limit=1700.f){
        Atlas atlas(Request{from.cell,homeSeed});
        V target=Fold::frame(from.cell,to.cell).point(to.at);
        auto path=Plot(atlas).find(from.at,{target,atlas.vertical(target),to.cell,true,target});
        if(path.length>limit||len(path.pin.p-target)>.16f||path.pin.nearby())return false;
        return follow(path,homeSeed,why);
    };
    // The incline, upper landing and sail must join at running speed.
    Anchor canvas={{4,0,3},{-.514f,9.867f,0},Z};
    Anchor stern={{2,0,2},{13.47f,-7.202f,-3.458f},Z};
    return trip(street,canvas,"Dye house to the middle of the sail",188.f)&&
           trip(canvas,street,"Back to the wharf",188.f)&&
           trip(street,stern,"Up to the stern",203.f)&&
           trip(stern,street,"Back through the gangway gate",215.f)&&
           trip(street,dock,"Through customs to the ferry")&&
           trip(dock,street,"From the dock to the canal")&&
           trip(furnace,street,"Along the folded substation apron")&&
           trip(street,furnace,"Return to the Furnaces");
}
bool worksAccess(){
    // Enter and leave from the tram street with ordinary runner input.
    // The lower quay shares an entrance with the elevated depot, but
    // the final flights lead to opposite sides of the street datum.
    Cell works{-2,0,-9},lane{0,0,-9};
    auto yard=City::build(works,homeSeed);
    const auto& gate=yard.entrance;
    if(!gate||gate.down.empty()||len2(gate.up.front()-gate.down.front())>.0001f)return false;
    if(gate.up.back().y<8.f||gate.down.back().y>-42.f)return false;
    auto trip=[](Cell id,V p,Cell other,V q,bool wash,float cap){
        Atlas atlas(Request{id,homeSeed});
        auto f=Fold::frame(id,other);
        V to=f.point(q);
        Path path=Plot(atlas).find(p,{to,f.b.y,other,true,to},16000);
        if(!path.arrived||len(path.pin.p-to)>.79f||path.length>cap)return false;
        if(wash){
            V mid=Fold::frame(id,Siphon::aqueduct).point({0,Borough::street,Siphon::wash});
            bool across=false;
            for(auto& s:path.steps)if(len2(s.p-mid)<sq(Siphon::promenade))across=true;
            if(!across)return false;
        }
        return follow(path,homeSeed,wash?"The Washline":"Cold Springs");
    };
    V tram{37,Borough::street,0};
    for(V dest:{yard.hub,gate.down.back()}){
        if(!trip(lane,tram,works,dest,true,571.f)||!trip(works,dest,lane,tram,true,571.f))return false;
    }
    Cell cold{1,0,-16};
    V depot=City::build(cold+CX,homeSeed).hub;
    tram.x=-37.f;
    return trip(cold,tram,cold+CX,depot,false,254.f)&&trip(cold+CX,depot,cold,tram,false,254.f);
}
bool roofPitch(){
    // Two faces of the same steep fabric. A runner can descend through
    // their shared edge without being told to jump off the roof.
    Atlas atlas(Request{{10,0,-9},homeSeed});
    Search scan(atlas);
    auto a=scan.drop({-31.51f,37.86f,-18.05f},Y,.3f,.3f);
    auto b=scan.drop({-32.90f,36.59f,-18.05f},Y,.3f,.3f);
    return a&&b&&a.hit!=b.hit&&scan.walk(a.point,b.point,Y)&&scan.walk(b.point,a.point,Y);
}
bool quayLanding(){
    // At full speed the inside turn from the ramp can cut across
    // the gap between the market balcony and its approach.
    auto a=stops[3].anchor(homeSeed),b=stops[7].anchor(homeSeed);
    Atlas atlas(Request{a.cell,homeSeed,a.at,{},{},{},1,0});
    V to=Fold::frame(a.cell,b.cell).point(b.at);
    auto path=Plot(atlas).find(a.at,{to,atlas.vertical(to,b.cell),b.cell,true,to});
    return len(path.pin.p-to)<.8f&&follow(path,homeSeed,"Selvedge to the spice quay");
}
bool roofCourts(){
    auto deck=[](V end,Cell id,float limit,Move move){
        Atlas map(Request{id,homeSeed});
        V stop=map.page(id).entrance.upperStop;
        bool climbed=false;
        for(int direction:{-1,1}){
            V start=direction<0?end:stop,to=direction<0?stop:end;
            auto path=Plot(map).find(start,{to,Y,id,true,to});
            if(!path.arrived||path.length>limit||len(path.pin.p-to)>.12f)return false;
            for(auto& step:path.steps){
                if(step.p.y<stop.y-.32f)return false;
                if(step.move==move)climbed=true;
            }
            if(!follow(path,homeSeed,"Upper court"))return false;
        }
        return climbed;
    };
    Cell tea{2,0,-2};
    if(!deck({10.232f,96.449f,-22.258f},tea,79.f,Move::Vault))return false;
    if(!deck({-9.864f,153.909f,8.089f},tea,246.f,Move::Walk))return false;
    // Every branch, including the early landing below a low skyline,
    // should have a tread beneath it and space for a standing runner.
    for(auto [id,seed]:{std::pair{tea,homeSeed},std::pair{Cell{0,0,-15},u64(912702)},
                        std::pair{Cell{-5,0,1},homeSeed},std::pair{Cell{4,0,-13},homeSeed}}){
        Atlas map(Request{id,seed});
        auto& stair=map.page(id).entrance;
        if(stair.branches.size()<3)return false;
        Gallery floors(stair);
        for(auto [from,to]:floors.edges){
            V a=floors.points[from],b=floors.points[to];
            int n=std::max(1,int(ceilf(len(b-a)/.34f)));
            for(int i=0;i<n;i++){
                V p=lerp(a,b,(i+.5f)/n);
                auto floor=map.segment(p+Y*.237f,-Y,.48f);
                if(!floor||fabsf(floor.point.y-p.y)>.112f||
                   !map.free(p+Y*.086f,Y,height-.078f,radius))return false;
            }
        }
    }
    // At the same doors the faster way changes with the cage's position.
    for(bool ready:{false,true}){
        Atlas map(Request{tea,homeSeed,{},{},{},{},1,ready?25.1:0.});
        auto& stair=map.page(tea).entrance;
        V a=stair.lowerStop,b=stair.upperStop;
        auto path=Plot(map).find(a,{b,Y,tea,true,b});
        bool ride=false;
        for(auto& step:path.steps)ride|=step.move==Move::Lift;
        if(!path.arrived||ride!=ready)return false;
    }
    return true;
}
bool upperPorches(){
    int visited=0;
    for(Cell id: {Cell{-2,0,-10},Cell{-6,0,-13},Cell{8,0,-1}}){
        auto lot=City::build(id,homeSeed);
        Atlas atlas(Request{id,homeSeed});
        for(auto& step:lot.shapes){
            if(step.kind!=Kind::Cornice||step.key!=Main)continue;
            V porch=step.c+step.b.y*step.r.y;
            if(fabsf(porch.y-lot.hub.y-13.52f)>.01f)continue;
            for(bool up:{false,true}){
                V start=up?lot.hub:porch,end=up?porch:lot.hub;
                Path path=Plot(atlas).find(start,Pin{end,atlas.vertical(end),id,true,end},9600);
                if(!path.arrived||len(path.pin.p-end)>.74f)return false;
                if(!follow(path,homeSeed,"Wash floor")&&!follow(path,homeSeed,"Wash floor",1.36f))return false;
                ++visited;
            }
        }
    }
    return visited==12;
}
bool oppositeBanks(){
    auto w=Weir::plan(0,0,homeSeed);
    auto high=w.crown();
    auto start=stops[19].anchor(homeSeed);
    if(start.cell!=high||!Tideglass::stop(high,homeSeed)||
       Tramway::clockOffset(high,homeSeed)!=Tramway::clockOffset(high+CX,homeSeed))return false;
    for(auto [n,m]:{std::pair{0,19},std::pair{19,0},std::pair{19,6},std::pair{19,17}}){
        auto a=stops[n].anchor(homeSeed),b=stops[m].anchor(homeSeed);
        Atlas atlas({a.cell,homeSeed,a.at,{},{},{},17,0});
        auto f=Fold::frame(a.cell,b.cell);
        V to=f.point(b.at);
        auto path=Plot(atlas).find(a.at,{to,atlas.vertical(to,b.cell),b.cell,true,to});
        if(!path.arrived||path.generation!=17||len(path.pin.p-to)>.18f||
           dot(path.pin.up,f.b*b.up)<.99f||!follow(path,homeSeed,"Opposite streets"))return false;
        if((m==6&&path.length>1300)||(m==17&&path.length>2100))return false;
    }
    // A street under the rim used to lean into the river here. The
    // runner would miss the corner by metres even on the flat paving.
    Cell road{-2,0,-21};
    V p{-31.51f,-16.f,-34.f};
    if(dot(Weir::read(road,p,homeSeed).axes.y,Y)<.9999f)return false;
    {
        auto face=Wetland(w,homeSeed).place(w.length()*.08f,-55.f,.13f);
        auto id=Weir::read(w.foot,face.p,homeSeed).cell;
        auto f=Fold::frame(id,w.foot)*face;
        auto q=Fold::frame(id,road-CX);
        auto to=q.point({30.08f,-16.f,36.04f});
        Atlas map({id,homeSeed,f.p,{},{},{},17,0});
        auto path=Plot(map).find(f.p,{to,q.b.y,road-CX,true,to,q.b.y});
        if(!follow(path,homeSeed,"Under the orchard"))return false;
    }
    // Pick the copper casing and keep the sightline even though the
    // entrance is inside. Try the doors from both ends of the river.
    for(auto [life,ray]:{std::pair{.08f,4},std::pair{.08f+.841f*5/6,30}}){
        auto face=Wetland(w,homeSeed).place(w.length()*life,-55.f,.13f);
        auto id=Weir::read(w.foot,face.p,homeSeed).cell;
        auto f=Fold::frame(id,w.foot)*face;
        V eye=f.p+f.b.y*1.62f;
        float angle=ray*2.4f;
        V gaze=norm(-f.b.z*cosf(angle)+f.b.x*sinf(angle)+f.b.y*(.271f+.241f*(ray%8)));
        Atlas atlas({id,homeSeed,f.p,eye,gaze,{},12,0});
        auto pin=atlas.pick(eye,gaze);
        if(!pin.valid||pin.owner.y>=0)return false;
        auto path=Plot(atlas).find(f.p,pin);
        auto panel=placement(id,pin.owner,homeSeed);
        auto offset=panel.b.local(path.pin.p-pin.target);
        if(!path.arrived||!path.pin.nearby()||len(path.pin.target-pin.target)>.01f||
            fabsf(offset.x)>20.f||fabsf(offset.z)>10.f||
            dot(panel.b.y,path.pin.up)<.99f||!follow(path,homeSeed,"Inside the casing"))return false;
    }
    return true;
}
bool wallMark(){
    auto a=stops[17].anchor(homeSeed);
    Atlas map(Request{a.cell,homeSeed});
    V eye=a.at+Y*1.62f;
    V wall={-47.36f,2.4f,27.04f};
    auto hit=map.pick(eye,norm(wall-eye));
    if(!hit.valid||!hit.facade()||len(hit.target-wall)>.18f)return false;
    auto path=Plot(map).find(a.at,hit);
    V offset=path.pin.p-hit.target;
    if(!path.pin.fixed||len(path.pin.target-hit.target)>.02f||
       dot(offset,hit.face)<-.2f||len(reject(offset,Y))>3.41f)return false;
    if(path.pin.nearby()!=(len(offset)>2.68f))return false;
    if(!follow(path,homeSeed,"Dock wall to outside gallery"))return false;
    // A request for a particular point in midair cannot silently
    // turn into the same suggested approach.
    V high=a.at+Y*150.f;
    return !Plot(map).find(a.at,Pin{high,Y,a.cell,true,high},256).arrived;
}
bool replaced(){
    Game g;g.restart(homeSeed);
    SurveyRun run;
    run.used=run.cursor=run.landing=81;run.done=true;
    Path p;
    p.steps={{g.r.p,Y},{g.r.p-Z*3,Y},{g.r.p-Z*6,Y}};
    p.generation=2;
    run.input(g,p);
    return run.cursor==0&&run.used<0&&run.landing<0&&!run.done;
}
bool washHouse(){
    using N=NightWash;
    V west={-14.642f,N::west,3.639f},east={14.531f,N::east,-.385f};
    V start={0,0,3.5f},alley={10.612f,N::street,17.47f};
    Atlas world(Request{{},homeSeed,start});
    auto trace=[&](V a,V b){return Plot(world).find(a,{b,Y,{},true,b});};
    for(int i=0;i<2;i++){
        auto top=trace(west,east);
        // The short way threads all four lines. Dropping to the
        // street and coming back up the other stair misses the room.
        if(!top.arrived||top.length>69.f)return false;
        for(auto& s:top.steps)if(s.p.y<N::west-.09f)return false;
        for(float lead:{1.45f,2.f,2.795f})
            if(!follow(top,homeSeed,"drying walk",lead))return false;
        std::swap(west,east);
    }
    for(V target:{east,V{-12.77f,N::west,17.719f}}){
        auto path=trace(start,target);
        if(!follow(path,homeSeed,"balcony"))return false;
    }
    auto lower=trace(start,alley);
    if(!lower.arrived||lower.length>86.f)return false;
    for(float lead:{1.45f,2.f,2.795f}){
        Game g;
        g.restart(homeSeed,{{},start,norm(lower.steps[1].p-start)});
        SurveyRun run;
        int ride=0,entries=0;
        bool vault=false;
        for(int i=0;i<1300&&!run.done;i++){
            bool above=g.r.seat.active;
            g.step(run.input(g,lower,lead));
            auto& r=g.r;
            if(r.seat.active){ride++;entries+=!above;}
            if(r.action==Action::Vault&&r.p.y<N::street+1.75f&&ride>0)vault=true;
            if(g.resetFlash>0||r.wall)return false;
            g.events.sounds.clear();
        }
        if(entries!=1||ride<352||!vault||!run.done||len(g.r.p-alley)>1.87f)return false;
    }
    return true;
}
bool sortingHall(){
    using P=PostHouse;
    V low={18.714f,P::pavement,22.738f},top={26.667f,P::ground,22.185f};
    V front={18.689f,P::letters,9.163f},rear={18.673f,P::letters,17.658f};
    V shelf={18.619f,P::sacks,9.245f},line={11.58f,NightWash::east,17.59f};
    Atlas city(Request{{},homeSeed,low});
    auto pass=[&](V a,V b,float limit,bool gap=false,bool doubleDrop=false){
        auto path=Plot(city).find(a,{b,Y,{},true,b});
        if(!path.arrived||path.steps.size()<2||path.length>limit)return false;
        if(doubleDrop&&std::count_if(path.steps.begin(),path.steps.end(),
            [](const Step& s){return s.move==Move::Drop;})!=2)return false;
        // A pin may be close in plan with a whole flight still left
        // to fall. Carry the last input through to actual foot contact.
        for(float lead:{1.45f,2.f,2.795f}){
            Game g;
            g.restart(homeSeed,{{},a+Y*.02f,norm(reject(path.steps[1].p-a,Y))});
            SurveyRun trial;
            bool jumped=false,planted=false,landedBetween=false;
            int flight=0;
            for(int i=0;i<1800;i++){
                g.step(trial.input(g,path,lead));
                g.events.sounds.clear();
                const auto& r=g.r;
                if(g.resetFlash>0||r.p.y<std::min(a.y,b.y)-.29f)break;
                if(r.grounded&&fabsf(r.p.y-NightWash::east)<.12f&&r.p.x<14.7f)
                    landedBetween=true;
                // A fast running stride clears the gap with a low
                // trajectory. Measure suspension over the opening and
                // require a raised foot at its centre in both directions.
                if(gap&&!r.grounded&&r.p.z>12.43f&&r.p.z<15.49f){
                    flight++;
                    if(fabsf(r.p.z-13.96f)<.39f&&r.p.y>P::letters+.153f)jumped=true;
                }
                if(trial.done&&r.grounded&&fabsf(r.p.y-b.y)<.19f&&len(r.p-b)<2.1f){
                    planted=true;break;
                }
            }
            if(!planted||(gap&&(!jumped||flight<22))||(doubleDrop&&!landedBetween)){
                V p=g.r.p;
                printf("Sorting hall %.2f to %.2f, lead %.2f, last %.2f %.2f %.2f, jump %d\n",
                       a.y,b.y,lead,p.x,p.y,p.z,jumped);
                return false;
            }
        }
        return true;
    };
    return pass(front,rear,11,true)&&pass(rear,front,11,true)&&
           pass(line,front,19,true)&&pass(front,line,19,true)&&pass(line,shelf,19)&&
           pass(front,shelf,19,false,true)&&pass(shelf,front,56)&&pass(low,top,93)&&pass(top,low,93);
}
bool washSound(){
    using N=NightWash;
    Game g;
    g.restart(homeSeed,{{},{1.23f,N::street,16.916f},X});
    g.listenToWash(0);
    auto sound=g.garden;
    if(sound.washers<.68f||sound.washerPan>=0)return false;
    g.r.forward=-X;g.listenToWash(0);
    if(fabsf(sound.washerPan+g.garden.washerPan)>.001f)return false;
    // An empty bracket has no hook to knock against a return wheel.
    // The two ends sound at different places, half a slot apart.
    g.r.p={N::drive.x,N::street,N::mid};g.r.forward=-Z;
    int left=0,right=0;
    double lap=N::circuit/N::speed;
    for(double t=.681;t<lap+.681;t+=tick){
        g.haulTime=t+tick;
        g.listenToWash(t);
        for(auto e:g.events.sounds)if(e.type==Cue::Hanger){
            if(e.pan<-.4f)left++;
            if(e.pan>.4f)right++;
        }
        g.events.sounds.clear();
    }
    g.r.p.y=N::west;g.garden={};g.listenToWash(g.haulTime);
    return left==22&&right==22&&g.garden.washers<.01f;
}
bool receiving(){
    // The street is accessible from beneath the carriage while it's
    // parked at the lower stop, including on the return trip.
    for(int leg=0;leg<4;++leg){
        bool pit=leg<2;
        Cell origin=pit?CZ:Cell{};
        V start=pit?V{Loom::spindleX,Loom::sump,Loom::slot}:V{0,Loom::market,23.f};
        V end=pit?V{3.12f,Loom::street,-43.61f}:V{0,Loom::market,54.f};
        if(leg%2)std::swap(start,end);
        Atlas map(Request{origin,homeSeed,start});
        auto path=Plot(map).find(start,{end,Y,origin,true,end});
        if(!path.arrived||path.length>(pit?26.f:31.34f))return false;
        int count=0;
        for(auto& step:path.steps)if(step.move==Move::Jump)count++;
        if(count!=int(!pit)||!follow(path,homeSeed,"receiving"))return false;
    }
    return true;
}
bool workBays(){
    int sites=0;
    for(Cell id:{Cell{5,0,1},Cell{5,0,0},Cell{5,0,-1},Cell{0,0,-4},Cell{1,0,-4},Cell{},Siphon::aqueduct}){
        auto street=City::build(id,homeSeed);
        for(int level=1;level<=3;level++){
            auto other=City::build(id,homeSeed,level);
            if(other.shortcuts.size()!=street.shortcuts.size())return false;
            for(size_t i=0;i<street.shortcuts.size();i++)
                if(len2(other.shortcuts[i].floor.p-street.shortcuts[i].floor.p)>.001f)return false;
        }
        Atlas map(Request{id,homeSeed});
        for(auto& bay:street.shortcuts){
            sites++;
            for(float side:{-1.f,1.f}){
                auto floor=bay.floor;
                auto dir=floor.b.z*side;
                V center=floor.p;
                if(bay.platform)center.x=id.x==1?-37.369f:37.369f;
                float lead=bay.platform||id==Siphon::aqueduct?12.074f:8.72f;
                V start=center-dir*lead+Y*.012f,finish=center+dir*lead;
                Game g;g.restart(homeSeed,{id,start,dir});
                Guide guide;
                auto& p=guide.path;
                p=Plot(map).find(start,{finish,Y,id,true,finish});
                Move expected=bay.passage==Shortcut::Shutter?Move::Slide:Move::Vault;
                if(!p.arrived||p.length>25.2f||guide.cue(start)!=expected)return false;
                bool action=false,under=false,over=false;
                SurveyRun run;
                for(int i=0;i<600&&!guide.reached&&!guide.busy;i++){
                    g.step(run.input(g,p));
                    guide.update(g,tick);
                    auto& r=g.r;
                    action|=r.action==(bay.passage==Shortcut::Shutter?Action::Slide:Action::Vault);
                    auto at=floor.local(r.p);
                    if(fabsf(at.z)<.164f&&fabsf(at.x)<bay.width*.5f){
                        under|=r.h<bay.lip&&r.slide;
                        over|=at.y>bay.lip-.06f;
                    }
                    if(g.resetFlash>0)return false;
                }
                if(!guide.reached||!action||!(bay.passage==Shortcut::Shutter?under:over))return false;
            }
        }
    }
    return sites>=9;
}
bool interchange(int from,int to,bool tramFirst){
    Game g;g.haulTime=0;
    g.restart(homeSeed,stops[from].anchor(homeSeed));
    Guide guide;
    guide.destination(g,stops[to].anchor(homeSeed));
    if(!settle(guide,g)||!guide.path.arrived||guide.path.rides.size()!=2||
       bool(guide.path.rides[0].tram)!=tramFirst||bool(guide.path.rides[1].tram)==tramFirst)return false;
    SurveyRun play;
    int boarded=0,exits=0,last=0;
    for(int i=0;i<36000&&!guide.reached&&!guide.busy;i++){
        auto cue=guide.lift(g);
        if(cue.aboard&&(cue.cable||cue.tram)){
            auto ride=guide.path.next(guide.first);
            if(!ride||cue.tram!=bool(ride.tram)||cue.cable!=Siphon::car(g.r.carrier))return false;
            if(ride.step!=last){
                if(exits!=boarded)return false;
                boarded++;last=ride.step;
            }
            if(cue.ready)exits=boarded;
        }
        g.step(play.input(g,guide.path));
        g.events.sounds.clear();
        guide.update(g,tick);
        if(g.resetFlash>0)return false;
    }
    return guide.reached>0&&boarded==2&&exits==2;
}
bool millLinks(){
    // Both addresses contain the same junctions in their own frames.
    for(Cell id:{CZ,CZ+CZ}){
        Atlas map(Request{id,homeSeed});
        Gallery gallery(map.page(id).entrance);
        if(gallery.edges.size()<12)return false;
        for(auto [a,b]:gallery.edges){
            V p=gallery.points[a],q=gallery.points[b];
            int count=std::max(2,int(ceilf(len(q-p)/.287f)));
            for(int i=0;i<count;i++){
                V at=lerp(p,q,(i+.5f)/count);
                auto floor=map.segment(at+Y*.219f,-Y,.41f);
                if(!floor||fabsf(at.y-floor.point.y)>.075f||
                   !map.free(at+Y*.083f,Y,height-.075f,radius))return false;
            }
        }
    }
    const Cell rear=CZ+CZ;
    auto run=[](Cell id,V from,Cell address,V to,float limit,bool vault){
        Atlas map(Request{id,homeSeed});
        V p=Fold::frame(id,address).point(to);
        auto path=Plot(map).find(from,{p,Y,address,true,p});
        if(!path.arrived||len(path.pin.p-p)>.37f||path.length>limit)return false;
        bool crossed=false;
        for(auto& s:path.steps){
            if(s.p.y<std::min(from.y,to.y)-.39f||s.move==Move::Lift)return false;
            if(s.move==Move::Vault)crossed=true;
        }
        return vault==crossed&&follow(path,homeSeed,"Mill gallery");
    };
    V shop{-24.42f,31.83f,-22.62f},dial{-39.735f,31.83f,-14.56f};
    V landing{-36.799f,86.851f,14.22f},roof{4.22f,110.475f,25.38f},end{11.73f,105.35f,-38.42f};
    return run(CZ,shop,rear,dial,131.f,true)&&run(rear,dial,CZ,shop,131.f,true)&&
           run(rear,landing,rear,roof,85.f,false)&&run(rear,roof,rear,end,78.f,false);
}
bool millLift(){
    for(bool down:{false,true}){
        V floor{-37.554f,-15.975f,3.514f},high{-36.798f,86.84f,-16.f};
        V from=down?high:floor,to=down?floor:high;
        Cell id=CZ+CZ;
        Game g;
        g.restart(homeSeed,{id,from,down?Z:-Z});
        g.haulTime=down?14.34:43.03;
        Atlas map(Request{id,homeSeed,from,{},{},{},1,g.haulTime});
        Guide guide;
        guide.path=Plot(map).find(from,{to,Y,id,true,to});
        if(!guide.path.arrived)return false;
        SurveyRun travel;
        bool queued=false,boarded=false,leave=false;
        for(int j=0;j<int(49.f/tick)&&!guide.reached&&!guide.busy;j++){
            auto notice=guide.lift(g);
            if(notice){
                if(notice.leaving!=down)return false;
                queued|=!notice.aboard&&notice.seconds>0;
                boarded|=notice.aboard&&g.r.carrier;
                leave|=notice.aboard&&notice.ready;
            }else if(g.r.carrier)return false;
            g.step(travel.input(g,guide.path));
            g.events.sounds.clear();
            guide.update(g,tick);
            if(g.resetFlash>0)return false;
        }
        if(!guide.reached||!queued||!boarded||!leave||g.r.carrier)return false;
    }
    return true;
}
bool coverStep(Cell id,V start,V goal){
    // Begin off the line. On a curved street the shoulder can otherwise
    // make first contact, and the step has to cope with a change of up.
    Game g;
    V up=Weir::read(id,start,homeSeed).axes.y;
    V along=norm(reject(goal-start,up));
    g.restart(homeSeed,{id,start,along,up});
    Atlas map(Request{id,homeSeed,start,{},along});
    const auto& cover=map.page(id).entrance.cover;
    for(const auto& s:map.page(id).pieces)if(s.kind==Kind::Lamp){
        auto d=abs3(s.c-cover.edge);
        if(d.z<.37f&&d.x<2.54f)return false;
    }
    auto path=Plot(map).find(start,{goal,map.vertical(goal,id),id,true,goal});
    if(!path.arrived)return false;
    int walls=0;
    for(auto& s:path.steps)if(s.move==Move::Ascent){
        if(len(s.edge-cover.edge)>.82f||fabsf(dot(s.side,cover.out))>.001f)return false;
        walls++;
    }
    if(walls!=1)return false;
    SurveyRun walk;
    int jumps=0,steps=0,palms=0,landed=0;
    for(int i=0;i<960;i++){
        auto input=g.clock>.91f?walk.input(g,path):Input{};
        jumps+=input.jump;
        g.step(input);
        g.events.sounds.clear();
        auto& r=g.r;
        V shoe=Fold::frame(id,g.city.origin).point(r.p);
        if(g.resetFlash>0||jumps>1)return false;
        steps+=r.scramble.active;
        palms+=r.reach.high&&r.reach.left>0&&r.palms[0].fixed&&r.palms[1].fixed;
        if(r.grounded&&len(shoe-goal)<2.f&&fabsf(shoe.y-goal.y)<.34f){
            if(++landed>=5)return jumps==1&&steps>0&&palms>0;
        }else landed=0;
    }
    return false;
}
bool schedule(){
    Game g;
    g.restart(homeSeed,{CX,{-16.8f,KiteCourt::floor,-.67f},-X});
    auto car=g.city.get(CX).lifts.front();
    Guide guide;
    guide.path.origin=CX;guide.path.arrived=true;
    guide.path.steps={{g.r.p,Y},{g.r.p+Y*car.rise,Y,Move::Lift,car.foot,X,1.6f}};
    g.haulTime=4*car.leg()-car.phase+1;
    auto a=guide.lift(g);
    g.haulTime+=car.leg();
    auto b=guide.lift(g);
    g.r.carrier=car.id;g.r.p=car.at(g.haulTime);
    auto c=guide.lift(g);
    return a.ready&&!a.aboard&&!b.ready&&b.seconds>1&&c.aboard&&c.ready;
}
// Block addresses on a fold can change halfway down the same flight.
// Walk the posted route with real inputs, including both sides of a well,
// the slide shutters and the two ways down from the high street.
bool ropeStreet(u64 seed,const Weir& w,bool reverse,int connection=0){
    auto plank=[&](float s){return Ropewalk::plan(w,seed,Ropewalk::row(w,s)).floor(w,s);};
    auto a=plank(w.shoulder()+3.1f),b=plank(w.length()-w.shoulder()-3.1f);
    if(connection){
        a=plank(547.41f);
        if(connection==1)b=Wetland(w,seed).place(606.f,RiverWard::line);
        else{
            auto lot=Ropewalk::plan(w,seed,Weir::arcs+5);
            if(!lot.span())return false;
            b=w.surface(lot.reach(),-37.51f,lot.low);
        }
    }
    if(reverse)std::swap(a,b);
    Cell at=Weir::read(w.foot,a.p,seed).cell;
    auto here=Fold::frame(at,w.foot);
    auto from=here.point(a.p+a.b.y*.047f),to=here.point(b.p);
    int row=Ropewalk::row(w,w.project(b.p).distance);
    Atlas atlas({at,seed,from,{},{},{},11,0});
    auto path=Plot(atlas).find(from,{to,here.b*b.b.y,w.tile(row,-1),true,to});
    if(!path.arrived||path.steps.size()<2||!path.rides.empty()||len(path.pin.p-to)>1.64f)return false;
    if(!connection){
        auto count=[&](Move which){
            return std::count_if(path.steps.begin(),path.steps.end(),[=](auto& step){return step.move==which;});
        };
        if(count(Move::Vault)!=2||count(Move::Jump)!=2||count(Move::Slide)!=1)return false;
    }
    Game game;
    game.restart(seed,{at,from,norm(reject(path.steps[1].p-from,here.b*a.b.y)),here.b*a.b.y});
    SurveyRun trial;
    Chase camera;
    Lens previous;
    Cell origin=at;
    int leaps=0,vaults=0,slides=0;
    float slow=30.f,worst=0;
    for(int i=0;i<10800&&!trial.done;i++){
        auto input=trial.input(game,path);
        auto& r=game.r;
        bool vault=r.vaultPose>.3f,low=r.slide>.45f;
        game.step(input);game.events.sounds.clear();
        if(game.resetFlash>0)return false;
        if(input.jump)leaps++;
        if(r.slide>.45f&&!low)slides++;
        if(r.vaultPose>.3f&&!vault)vaults++;
        if(i>150)slow=std::min(slow,r.speed());
        if(i%2)continue;
        auto f=Fold::frame(game.city.origin,origin);
        if(camera.valid)camera.before=f.point(camera.before);
        auto lens=camera.view(r,game.city.near,16.f/9.f,71,.84f,2*tick);
        if(!camera.external)return false;
        if(i)worst=std::max(worst,len(lens.p-f.point(previous.p)));
        origin=game.city.origin;
        previous=lens;
    }
    printf("Ropewalk %llu link %d %s jumps %d vaults %d slides %d low %.2f camera %.3f\n",
           (unsigned long long)seed,connection,reverse?"down":"up",leaps,vaults,slides,slow,worst);
    if(!connection&&(leaps<2||vaults!=2||slides!=1))return false;
    return trial.done&&slow>(connection?6.4f:10.f)&&worst<(connection?.78f:.47f)&&
           len2(Fold::frame(at,game.city.origin).point(game.r.p)-to)<sq(2.12f);
}
bool highBanks(){
    for(bool reverse:{false,true}){
        auto w=Weir::plan(0,0,homeSeed);
        for(int i=0;i<=2;i++)if(!ropeStreet(homeSeed,w,reverse,i))return false;
        if(!ropeStreet(34511,Weir::plan(1,-46,34511),reverse))return false;
    }
    return true;
}
bool heatWorks(){
    constexpr Cell foundry=BellCourt::first,gardens=Stillhouse::first;
    constexpr float floor=BellCourt::street;
    V clock{.049f,BellCourt::walk(4)+.02f,-13.174f};
    V high{17.823f,BellCourt::walk(2)+.017f,18.238f};
    V rear{-22.8f,BellCourt::walk(3)+.016f,-18.789f};
    V low{-18.315f,floor+.015f,19.2f};
    Game g;
    g.restart(homeSeed,{foundry,clock,Z});
    g.haulTime=12.947;
    int rings=0;
    for(int i=0;i<32;i++){
        g.events.sounds.clear();
        g.step({});
        for(auto& e:g.events.sounds)if(e.type==Cue::Toll){
            if(e.amount<.63f||!BellCourt::toll(g.haulTime,g.haulTime-tick))return false;
            rings++;
        }
    }
    if(rings!=1||g.garden.court<.82f)return false;
    auto run=[&](u64 seed,Cell a,V start,Cell b,V end,Move use,float limit){
        Atlas atlas({a,seed,start});
        V goal=Fold::frame(a,b).point(end);
        auto path=Plot(atlas).find(start,{goal,atlas.vertical(goal),b,true,goal});
        if(!path.arrived||path.length>limit)return false;
        int n=0;
        for(auto& step:path.steps)n+=step.move==use;
        if(use!=Move::Walk&&n<1)return false;
        if(use==Move::Jump&&n!=1)return false;
        if(len2(start-clock)<.01f){
            int rides=0,scales=0;
            Move last=Move::Walk;
            for(auto& step:path.steps){
                if(step.move==Move::Rail&&last!=step.move)rides++;
                scales+=step.move==Move::Vault;
                last=step.move;
            }
            if(rides!=4||scales!=1)return false;
        }
        return follow(path,seed,"Heat mains");
    };
    for(auto seed:{homeSeed,u64(49627)}){
        Borough lot(gardens,seed);
        V west{-20.455f,Stillhouse(lot).roof+.016f,18.615f};
        if(!run(seed,foundry,high,gardens,west,seed==homeSeed?Move::Jump:Move::Walk,48.f)||
           !run(seed,gardens,west,foundry,high,Move::Jump,48.f))return false;
    }
    return run(homeSeed,foundry,rear,foundry,high,Move::Rail,94.f)&&
           run(homeSeed,foundry,clock,foundry,low,Move::Rail,246.f)&&
           run(homeSeed,foundry,{-32,floor,.719f},foundry,{33.1f,floor,1},Move::Slide,73.f);
}
bool filtration(){
    constexpr Cell plant=Stillhouse::first;
    Fabric district(plant,homeSeed);
    if(!district.stillhouse())return false;
    Stillhouse hall(district);
    constexpr float street=Stillhouse::street;
    float h=street+hall.stage,top=hall.roof+Stillhouse::airwalk;
    float sign=hall.shift%2?-1.f:1.f;
    Atlas atlas({plant,homeSeed,{0,street,0}});
    auto run=[&](V a,V b,Move use,float limit){
        auto path=Plot(atlas).find(a,{b,Y,plant,true,b});
        if(!path.arrived||path.length>limit)return false;
        auto action=std::find_if(path.steps.begin(),path.steps.end(),[&](auto& s){return s.move==use;});
        if(action==path.steps.end())return false;
        if(use==Move::Drop&&!(action->runOff>0))return false;
        for(float lead:{1.45f,2.795f})if(!follow(path,homeSeed,"Stillhouse",lead))return false;
        return true;
    };
    if(!run({0,street,0},{0,Stillhouse::pit,0},Move::Drop,44.f))return false;
    if(!run({39.571f,-16,11.651f},{16.24f,-16,36.091f},Move::Vault,39.f))return false;
    for(float i:{-1.f,1.f}){
        if(!run({-21.127f*i,h,1.42f},{21.127f*i,h,1.42f},Move::Jump,46.f))return false;
        if(!run({-11.78f*i,top,.1f},{11.78f*i,top,.1f},Move::Slide,26.f))return false;
    }
    // The first mark is underneath the bridge. A route via the far
    // stairs arrives too, but misses the much shorter crossing.
    for(V a:{V{0,hall.roof,-.928f*sign},V{-2.54f,hall.roof,14.86f*sign}}){
        if(!run(a,{0,top,1.67f*sign},Move::Wind,23.f))return false;
    }
    return true;
}
bool riverRoute(bool reverse){
    auto w=Weir::plan(0,0,homeSeed);
    Wetland wet(w,homeSeed);
    auto a=wet.place(231.f,RiverWard::line,.042f);
    auto b=wet.place(w.length()-234.f,RiverWard::line);
    if(reverse)std::swap(a,b);
    Cell address=Weir::read(w.foot,a.p,homeSeed).cell;
    auto here=Fold::frame(address,w.foot);
    V from=here.point(a.p),to=here.point(b.p);
    Cell target=reverse?w.tile(3,-1):Weir::read(w.foot,b.p,homeSeed).cell;
    Atlas atlas({address,homeSeed,from,{},{},{},11,0});
    auto path=Plot(atlas).find(from,{to,here.b*b.b.y,target,true,to});
    if(!path.arrived||path.length>w.length()||!path.rides.empty())return false;
    auto count=[&](Move which){
        return std::count_if(path.steps.begin(),path.steps.end(),[=](auto& step){return step.move==which;});
    };
    if(count(Move::Vault)<2||count(Move::Jump)<1||count(Move::Slide)<2||
       count(Move::Rail)!=1||count(Move::Wall)!=1)return false;
    // Traverse with real inputs and watch the replay boom through the
    // two flood doors and around the exit from the wall run.
    Game game;
    game.restart(homeSeed,{address,from,here.b*a.b.z*(reverse?1.f:-1.f),here.b*a.b.y});
    SurveyRun run;
    Chase camera;
    float wall=0,seated=0;
    Lens last;
    Cell base=address;
    for(int i=0;i<14400&&!run.done;i++){
        game.step(run.input(game,path));game.events.sounds.clear();
        if(game.resetFlash>0)return false;
        auto& r=game.r;
        if(r.wall)wall+=tick;
        if(r.seat.active)seated+=tick;
        if(i%2)continue;
        auto frame=Fold::frame(game.city.origin,base);
        if(camera.valid)camera.before=frame.point(camera.before);
        auto lens=camera.view(r,game.city.near,16.f/9.f,71,.84f,2*tick);
        if(!camera.external||(i&&len2(lens.p-frame.point(last.p))>sq(.73f)))return false;
        base=game.city.origin;
        last=lens;
    }
    return run.done&&wall>.63f&&seated>.68f&&len2(Fold::frame(address,game.city.origin).point(game.r.p)-to)<sq(2.12f);
}
}
int main(){
    int failures=0;
    Game g;g.restart(homeSeed);
    Guide guide;
    auto check=[&](bool ok,const char *what){printf("%s %s\n",ok?"PASS":"FAIL",what);failures+=!ok;};
    bool wall=pickBank(g,guide);
    check(wall,"Pick the green river from the live spawn lens and run the whole fold");
    check(wall&&detour(g,guide),"Reroute after a cell change and clear at the destination");
    check(riverRoute(false)&&riverRoute(true),"Run both ways through the working yards with a continuous replay view");
    check(highBanks(),"Clear both hoist wells and keep pace through the span and stair transfers");
    check(rail(g,guide),"Highlight the actual railing picked from the spawn roof");
    check(directory(g,guide),"Choose a destination without moving the runner");
    check(controls(g,guide),"Hold to cancel an active request, tap for arrival");
    check(coverStep({8,0,-7},{-2.36f,-15.75f,40.64f},{-12.69f,-12.56f,34.29f})&&
          coverStep({3,0,-2},{-21.17f,-15.96f,37.28f},{-5.59f,-12.56f,29.6f}),
          "Turn off a curved street, brace both hands and land on the shelter");
    check(schedule(),"Board, wait and step out follow the car's clock");
    check(millLinks(),"Support the fire stair in both blocks and keep upstairs routes above the street");
    check(millLift(),"Wait, board and leave the mill lift in both directions");
    check(nightPost(),"Follow the open van on both line directions, including a missed departure");
    check(workBays(),"Keep the same bay at all distances and pass over or under it both ways");
    check(receiving(),"Jump the receiving well and get out from under the unoccupied load");
    check(washHouse(),"Take the west rail to the linen return and cross both ways upstairs");
    check(sortingHall(),"Land on the sorting gallery, cross the sack well and reach each level");
    check(washSound(),"Localise the drums and sound only loaded hangers at both wheels");
    check(interchange(2,16,true)&&interchange(15,19,false),"Exit both cars in order on tram and cable connections");
    check(markTram(),"Mark a passing carriage and replan from its moving floor");
    check(signalTiming(),"The rail crossing follows the timetable, including a train at rest");
    check(chandlery(),"Both directions at the cloth roof, dock and canal");
    check(replaced(),"A shorter replacement route starts at the current feet");
    check(roofCourts(),"Reach both apartment roofs and time the outside service lift");
    check(filtration(),"Drop to the basins, cross the sorting deck and ride the updraft to the shutter");
    check(heatWorks(),"Reach the gardens by roof, ride down from the bells and slide under the shutter");
    check(upperPorches(),"Climb to both upper galleries and descend to the courtyard");
    check(oppositeBanks(),"Cross the folded city both ways and enter the marked chimney gallery");
    check(wallMark(),"Offer a nearby approach only for a wall hit");
    check(worksAccess(),"Run both ways across the pipe bridge, to the lower quay and through Cold Springs");
    check(roofPitch(),"Walk down the sloped canopy across the panel seam");
    check(quayLanding(),"Hold the turn from the market ramp onto the quay");
    check(neighborhoods(),"Run into and out of four trades from every side");
    Atlas atlas(Request{});
    auto run=[&](const char* name,V from,V to,float lead=2.f){
        Plot plan(atlas);
        Path path=plan.find(from,Pin{to,atlas.vertical(to),{},true,to});
        check(follow(path,homeSeed,name,lead),name);
    };
    V base={0,0,3.5f},top=Loom::atPlate+Z*80;
    run("Kite Court via tram street",{52,-16,1},{79,KiteCourt::floor,-3});
    run("From the baths to the Lantern",base,{240,31.82f,15.341f});
    run("The paper market to the baths",{100,31.82f,17},base);
    run("The post walk",base,{20.67f,31.82f,60.29f});
    run("The new mill stairs",base,top);
    run("Sun Loft to the starting roof",top,base);
    V river={-42.18f,-16.f,81.137f},booth={-22.614f,-16.f,81.137f};
    run("The mill's west doors",river,booth);
    run("From the dock to the quay",booth,river);
    for(auto id:{Cell{-4,0,3},Cell{-1,0,3},Cell{3,0,-4}}){
        auto ward=City::build(id,homeSeed);
        V target=Fold::frame({},id).point(ward.hub);
        run(ward.name,base,target);
    }
    return failures!=0;
}
