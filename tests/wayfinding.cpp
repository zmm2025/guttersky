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
    for(int i=0;i<18000&&!trial.done;i++){
        auto input=trial.input(g,p,lead);
        if(trial.cursor!=old)idle=0;
        if(++idle>1320||g.resetFlash>0)break;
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
}
int main(){
    int failures=0;
    Game g;g.restart(homeSeed);
    Guide guide;
    auto check=[&](bool ok,const char *what){printf("%s %s\n",ok?"PASS":"FAIL",what);failures+=!ok;};
    bool wall=pickBank(g,guide);
    check(wall,"Pick the green river from the live spawn lens and run the whole fold");
    check(wall&&detour(g,guide),"Reroute after a cell change and clear at the destination");
    check(rail(g,guide),"Highlight the actual railing picked from the spawn roof");
    check(directory(g,guide),"Choose a destination without moving the runner");
    check(controls(g,guide),"Hold to cancel an active request, tap for arrival");
    check(schedule(),"Board, wait and step out follow the car's clock");
    check(signalTiming(),"The rail crossing follows the timetable, including a train at rest");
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
