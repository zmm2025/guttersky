#include "game/guide.hpp"
#include "game/survey_run.hpp"
#include <cstdio>

using namespace gs;
namespace {
using namespace gs::routes;

bool cycle(){
    auto here=Siphon::pose(Siphon::head,0,1);
    for(int j=0;j<=8400;++j){
        double now=69860.+j/120.;
        auto a=Siphon::trip(now,1),b=Siphon::trip(now,-1);
        if(fabsf(a.distance+b.distance-Siphon::spanLength)>.0001f||
           fabsf(a.rate+b.rate)>.0001f||a.stopped()!=b.stopped())return false;
        Frame3 q=Siphon::pose(Siphon::head,a.distance,1);
        if(len2(q.p-here.p)>sq(.306f)||dot(q.b.y,here.b.y)<.999f)return false;
        if(a.stopped()&&fabsf(a.rate)>.0001f)return false;
        here=q;
    }
    return true;
}
bool ride(int lane,int end,V local,float& worst){
    Game g;
    g.haulTime=lane==end?6.:41.;
    Cell berth=end==1?Siphon::head:Siphon::tail;
    Frame3 start=Siphon::pose(berth,end==1?0:Siphon::spanLength,lane);
    g.restart(homeSeed,{berth,start.point(local+Y*.012f),-Z*end,Y});
    for(int n=0;n<3720;n++){
        g.step({});g.events.sounds.clear();
        auto trip=Siphon::trip(g.haulTime,lane);
        auto pose=Siphon::pose(g.city.origin,trip.distance,lane);
        worst=std::max(worst,len(pose.local(g.r.p)-local));
        if(n>24&&(!Siphon::car(g.r.carrier)||g.resetFlash>0||g.r.speed()>.023f))return false;
    }
    return g.city.origin==(end==1?Siphon::tail:Siphon::head)&&worst<.06f;
}

bool follow(Anchor start,Anchor end,const Path& route,double clock){
    Game g;g.haulTime=clock;
    g.restart(homeSeed,start);
    Guide guide;guide.path=route;
    SurveyRun run;
    bool boarded=false,detached=false,score=false;
    for(int i=0;i<9000;i++){
        auto in=run.input(g,route);
        g.step(in);g.events.sounds.clear();
        guide.update(g,tick);
        if(g.resetFlash>0||guide.busy)return false;
        boarded|=Siphon::car(g.r.carrier);
        detached|=g.city.origin==end.cell&&!g.r.carrier&&g.r.grounded;
        score|=g.transit.crossing>.8f&&g.transit.rope>.7f;
        if(guide.reached&&detached)return boarded&&score&&len(g.r.p-end.at)<2.13f;
        if(run.done)return false;
    }
    return false;
}
bool connect(int stop){
    auto a=stops[stop].anchor(homeSeed);
    auto b=stops[31-stop].anchor(homeSeed);
    Atlas map({a.cell,homeSeed});
    auto f=Fold::frame(a.cell,b.cell);
    V p=f.point(b.at);
    auto path=Plot(map).find(a.at,{p,f.b.y,b.cell,true,p});
    if(!path.arrived||path.transfer<=0||path.steps[path.transfer].move!=Move::Ride)return false;
    for(double t:{.413,6.832,9.887,33.941,42.762,57.75}){
        if(!follow(a,b,path,t))return false;
    }
    return true;
}
bool point(){
    auto a=stops[15].anchor(homeSeed);
    auto b=stops[16].anchor(homeSeed);
    V eye=a.at+Y*1.56f;
    V dir=norm(V{Siphon::gauge,Siphon::deck,.91f}-eye);
    Atlas map({a.cell,homeSeed,a.at,eye,dir,{},0,3.});
    auto pin=map.pick(eye,dir);
    if(!pin.valid||pin.owner!=b.cell)return false;
    auto path=Plot(map).find(a.at,pin);
    if(!path.arrived)return false;
    Game g;g.restart(homeSeed,a);
    g.haulTime=3.;
    auto early=crossing(g,path);
    g.haulTime=9.;
    auto late=crossing(g,path);
    return early.ready&&early.lane==1&&!late.ready&&late.lane==-1&&fabsf(late.seconds-26.f)<.02f;
}
bool returnTrip(){
    auto a=stops[15].anchor(homeSeed);
    // Pick the departure island midway through a trip. It is reached
    // on the next inbound pass. The opposite berth is a through stop.
    Game g;g.restart(homeSeed,a);
    g.haulTime=17.;
    g.r.carrier=Siphon::ticket;
    auto car=Siphon::pose(a.cell,Siphon::trip(g.haulTime,1).distance,1);
    Atlas atlas({a.cell,homeSeed,car.p,{},{},{},0,g.haulTime,g.r.carrier});
    auto path=Plot(atlas).find(car.p,{a.at,Y,a.cell,true,a.at});
    if(!path.arrived||path.transfer<=0)return false;
    for(double clock:{17.,36.1,43.1,67.5,70.1}){
        g.haulTime=clock;
        auto advice=crossing(g,path);
        if(!advice.aboard||advice.ready!=(clock>=70.)||
           std::abs(advice.seconds-std::max(0.,70.-clock))>.011f)return false;
    }
    return true;
}
bool bend(){
    // Across the steepest tangent before Brine the same path must also
    // be available from a differently rotated survey.
    auto a=stops[1].anchor(homeSeed);
    Atlas map({a.cell,homeSeed});
    auto f=Fold::frame(a.cell,Siphon::head+CX);
    V goal=f.point({35.714f,Borough::street,28.2f});
    auto run=Plot(map).find(a.at,{goal,f.b.y,Siphon::head+CX,true,goal});
    return run.arrived&&run.length<353.f;
}
}
int main(){
    int failures=0;
    auto check=[&](bool ok,const char* what){
        failures+=!ok;
        printf("%s %s\n",ok?"PASS":"FAIL",what);
    };
    check(cycle(),"Opposed cable and smooth dock entry at a late clock");
    check(point(),"Mark a real car, then miss it and change platforms");
    check(returnTrip(),"Repin behind a moving car and ride back");
    check(bend(),"Orange Market to the gorge across the survey bend");
    float worst=0;
    for(int lane:{1,-1})for(int end:{1,-1})
        check(ride(lane,end,{lane*2.68f,0,end*7.484f},worst),"Standing near a corner stays on the deck");
    printf("Worst deck drift %.3f m\n",worst);
    check(connect(15),"Board at Brine and leave the car at Springhead");
    check(connect(16),"Board at Springhead and leave the car at Brine");
    return failures!=0;
}
