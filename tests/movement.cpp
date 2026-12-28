#include <cstdio>
#include <cstdlib>
#include "game/runner.hpp"
using namespace gs;
static int errors=0;
void check(bool ok,const char* what){
    std::printf("%-40s %s\n",what,ok?"ok":"FAIL");
    if(!ok)errors++;
}
int main(){
    Runner r;Events ev;
    std::vector<Solid> floor{{{0,-.5f,0},{100,1,100}}};
    r=Runner{};
    bool buildup=true;
    for(int i=0;i<216;i++){
        float last=r.speed();
        r.tick(floor,{},Input{.advance=1},ev);
        float speed=r.speed();
        if(i==23)buildup&=speed>1.8f&&speed<2.9f;
        if(i==59)buildup&=speed>4.4f&&speed<6.2f;
        if(i==119)buildup&=speed>8.f&&speed<10.f;
        buildup&=speed>=last-.001f&&speed-last<.123f;
    }
    check(buildup,"Accelerate over the opening strides");
    check(r.speed()>11.5f&&r.speed()<12.1f,"Run speed");
    float initial=r.p.z;int flight=0;
    do{r.tick(floor,{},Input{.advance=1,.jump=flight==0},ev);flight++;}while(!r.grounded&&flight<200);
    std::printf("normal jump %d ticks %.3f m\n",flight,initial-r.p.z);
    check(flight>82&&flight<95&&initial-r.p.z>8,"Jump arc");
    float before=r.speed();
    r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    float speed=r.speed();
    check(fabsf(speed-before)<.05f,"No instant slide boost");
    Runner entry=r;
    for(int i=0;i<27;i++)r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    speed=r.speed();
    r.tick(floor,{},Input{.advance=1,.jump=true,.duck=true},ev);
    bool loaded=false,carry=true;
    int wait=0;
    while(r.grounded&&wait<29){
        auto& foot=r.soles[r.slideLead>0];
        loaded|=foot.fixed&&foot.weight>.72f;
        carry&=fabsf(r.speed()-speed)<.1f;
        r.tick(floor,{},Input{.advance=1},ev);
        wait++;
    }
    check(wait>0&&wait<29&&loaded&&r.takeoff.sole.fixed&&r.kickOff==r.slideLead,
          "Shallow slide pushes through the front foot");
    check(carry&&fabsf(r.speed()-speed)<.1f&&r.v.y>7,"Slide jump carries speed");
    check(r.speed()>10.f,"Slide leaves momentum to carry into a jump");
    float launch=r.speed();
    for(int i=0;i<28;i++)r.tick(floor,{},Input{.advance=1},ev);
    check(r.speed()>launch+.32f&&r.speed()<launch+.82f,"Clean slide jump accelerates progressively");
    float beforeY=r.v.y;
    r.tick(floor,{},Input{.advance=1,.jump=true},ev);
    check(r.v.y<beforeY,"No jump without contact");
    r=entry;
    for(int i=1;i<63;i++)r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    speed=r.speed();
    r.tick(floor,{},Input{.advance=1,.jump=true,.duck=true},ev);
    loaded=false;
    wait=0;
    while(r.grounded&&wait<29){
        auto& foot=r.soles[r.slideLead<0];
        loaded|=foot.fixed&&foot.weight>.72f;
        r.tick(floor,{},Input{.advance=1},ev);
        wait++;
    }
    check(wait>0&&wait<29&&loaded&&r.takeoff.sole.fixed&&r.kickOff==-r.slideLead&&
          fabsf(r.speed()-speed)<.1f&&r.v.y>7,"Deep slide pushes through the folded foot");
    bool noBurst=true,noClimb=true;
    for(float speed:{4.6f,5.8f,8.45f,11.f,13.8f,16.5f})
        for(float vy:{-7.f,-3.5f,0.f,2.5f})
            for(float angle:{-.12f,0.f,.135f}){
                std::vector<Solid> wall{{{-1.f,1.f,0},{1.f,7,120},Basis{}.turn(Z,angle),Kind::Wall}};
                r=Runner{};r.p={0,.2f,4.f};r.v=-Z*speed+Y*vy;r.grounded=false;r.coyote=0;
                r.tick(wall,{},Input{.advance=1},ev);
                noBurst&=r.wall&&fabsf(r.speed()-speed)<.17f;
                noClimb&=r.v.y<=(vy<=0?.001f:vy);
                for(int t=0;t<49;t++){
                    float last=r.v.y;
                    r.tick(wall,{},Input{.advance=1},ev);
                    if(last<=0)noClimb&=r.v.y<=.001f;
                }
            }
    std::vector<Solid> lane{{{-1.f,1.f,0},{1.f,7,120},Basis{}.turn(Z,.1f),Kind::Wall}};
    r=Runner{};r.p={0,.2f,4.f};r.v=-Z*11.f;r.grounded=false;r.coyote=0;
    for(int i=0;i<33;i++)r.tick(lane,{},Input{.advance=1},ev);
    check(r.wall,"Stay in contact with a slanted wall");
    r.tick(lane,{},Input{.advance=1,.jump=true},ev);
    check(!r.wall&&r.v.y>7.f&&r.v.x>3,"Kick away from a wall");
    check(noBurst,"Transfer entry without a minimum speed");
    check(noClimb,"No upward wall impulse at 72 combinations");
    std::vector<Solid> hurdle=floor;
    hurdle.emplace_back(V{0,.495f,0},V{5,.99f,.53f},Basis{},Kind::Vault);
    bool windows=true,timed=false,coast=true;
    for(int i=0;i<=30;i++){
        r=Runner{};r.p={0,.001f,4.f};r.v=-Z*11.9f;
        for(int j=0;j<100;j++){
            float speed=r.speed();
            r.tick(hurdle,{},Input{.advance=1,.jump=j==i,.jumpDown=j==i},ev);
            if(r.link==Runner::Link::Vault)timed=true;
            if(r.speed()>speed+.12f)coast=false;
        }
        windows&=r.p.z<-4.f;
    }
    check(windows,"Clear a rail across a quarter-second input window");
    check(timed&&coast,"Timed vault earns a controlled push");
    std::vector<Solid> dock{{{0,-.5f,4},{14,1,8}},{{0,.451f,.22f},{4,.902f,.184f},Basis{},Kind::Rail}};
    auto plant=[&](Scene scene,bool request){
        r=Runner{};r.p={0,.001f,1.49f};r.v=-Z*11.9f;
        return r.startReach(-Z,scene,request,ev);
    };
    check(plant(hurdle,false)&&!plant(dock,false)&&plant(dock,true),
          "Guard rails above drops wait for jump input");
    // Keep the part of a diagonal stride that can run along a wall.
    auto edge=floor;
    edge.emplace_back(V{.5f,3,0},V{1,6,40},Basis{},Kind::Girder);
    for(float side:{-1.f,1.f}){
        r=Runner{};r.p={-radius-.001f,0,0};
        for(int i=0;i<144;i++)r.tick(edge,{},Input{.sideways=.81f,.advance=.585f*side},ev);
        check(r.p.x<-.3f&&-side*r.p.z>4.2f&&r.speed()<8.92f,"Slide a shoulder along a girder without sticking");
    }
    r=Runner{};r.p={-radius-.001f,0,0};
    for(int i=0;i<144;i++)r.tick(edge,{},Input{.sideways=1},ev);
    check(fabsf(r.p.z)<.01f&&r.p.x<-.3f,"No sideways drift when pressing straight at a wall");
    return errors!=0;
}
