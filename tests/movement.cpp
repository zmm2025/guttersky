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
    Runner r;Events ev;City c;
    Input input{};input.advance=1;
    bool vault=false,slide=false,wall=false,kick=false;
    for(int i=0;i<1100;i++){
        c.refresh(r.p);
        float z=-r.p.z;
        input.jump=(z>12.3f&&z<13&&r.grounded)||(z>38&&z<39&&r.grounded)||
                   (!kick&&r.wall&&z>49);
        input.jumpDown=input.jump;
        input.duck=z>29&&z<35.5f;
        input.sideways=z>35.7f&&z<42?-.25f:z>49&&z<55?-.27f:0;
        if(input.jump&&r.wall)kick=true;
        auto last=r.action;
        r.tick(c.near,c.fields,input,ev);
        if(i%48==0||last!=r.action){
            printf("[%3d] %6.2f %6.2f %6.2f  | %5.2f %5.2f %s\n",i,r.p.x,r.p.y,r.p.z,r.speed(),r.v.y,label(r.action));
        }
        vault|=r.action==Action::Vault;slide|=r.slide;wall|=r.wall;
        if(z>72)break;
    }
    check(r.p.z<-71&&fabsf(r.p.y)<2,"Reach first hub");
    check(vault,"Vault"); check(slide,"Slide"); check(wall,"Wall contact");check(kick,"Wall kick");
    std::vector<Solid> floor{{{0,-.5f,0},{100,1,100}}};
    r=Runner{};
    for(int i=0;i<130;i++)r.tick(floor,{},Input{.advance=1},ev);
    check(r.speed()>11.5f&&r.speed()<12.1f,"Run speed");
    float initial=r.p.z;int flight=0;
    do{r.tick(floor,{},Input{.advance=1,.jump=flight==0},ev);flight++;}while(!r.grounded&&flight<200);
    std::printf("normal jump %d ticks %.3f m\n",flight,initial-r.p.z);
    check(flight>82&&flight<95&&initial-r.p.z>8,"Jump arc");
    float before=r.speed();
    r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    float speed=r.speed();
    check(fabsf(speed-before)<.05f,"No instant slide boost");
    for(int i=0;i<27;i++)r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    speed=r.speed();
    r.tick(floor,{},Input{.advance=1,.jump=true,.duck=true},ev);
    check(fabsf(r.speed()-speed)<.1f&&r.v.y>7,"Slide jump carries speed");
    float launch=r.speed();
    for(int i=0;i<28;i++)r.tick(floor,{},Input{.advance=1},ev);
    check(r.speed()>launch+.32f&&r.speed()<launch+.82f,"Clean slide jump accelerates progressively");
    float beforeY=r.v.y;
    r.tick(floor,{},Input{.advance=1,.jump=true},ev);
    check(r.v.y<beforeY,"No jump without contact");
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
    return errors!=0;
}
