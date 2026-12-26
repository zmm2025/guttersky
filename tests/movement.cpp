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
    r.tick(floor,{},Input{.advance=1,.duck=true},ev);
    float speed=r.speed();
    r.tick(floor,{},Input{.advance=1,.jump=true,.duck=true},ev);
    check(speed>13&&r.speed()>=speed&&r.v.y>7,"Slide jump carries speed");
    return errors!=0;
}
