#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
int main(){
    bool good=true;
    int timed=0;
    for(float x:{-6.f,-4.03f,-.04f,0.f,1.62f,4.75f,6.f}){
        Game g;
        g.restart(homeSeed);
        g.trial=true;
        auto id=Cell{x>0?1:0,0,-9};
        g.city.origin=id;
        g.r.p={x>0?x-40:x+40,-15.999f,4.5f};
        g.city.refresh(g.r.p,true);
        g.haulTime=0;
        for(int j=0;j<144;j++)g.step(Input{.advance=1});
        good&=g.finished==(fabsf(x)<5.f);
        timed+=g.finished;
        if(g.finished)good&=g.best>0&&g.best==g.firstTime;
    }
    printf("%d timed entries, both sides; two outside approaches ignored\n",timed);
    Game g;
    g.restart(homeSeed);g.trial=true;
    StopRun run;atFactory(g);
    for(int k=0;k<120*85&&!g.finished;k++)g.step(run.input(g));
    printf("Arrival cell %lld/%lld, valid %d time %.3f s, at %.2f %.2f %.2f\n",
           (long long)g.city.origin.x,(long long)g.city.origin.z,g.valid,g.firstTime,g.r.p.x,g.r.p.y,g.r.p.z);
    good&=g.finished&&g.valid&&g.firstTime>46&&g.firstTime<80;
    g.restart(homeSeed);
    Cell plenum{0,0,-2};
    const auto ch=g.city.get(plenum);
    g.city.origin=plenum;
    g.r.p=ch.hub+Y*.096f;
    g.city.refresh(g.r.p,true);
    for(int n=0;n<100;n++)g.step({});
    float y=g.r.p.y,apex=y;
    good&=g.r.floating&&g.r.grounded;
    for(int n=0;n<248;n++){
        g.step(Input{.jump=n==0});
        apex=std::max(apex,g.r.p.y);
    }
    printf("Jump in a working relief hall %.2f m, landed %d\n",apex-y,g.r.grounded);
    good&=apex-y>3.61f&&apex-y<4.1f&&g.r.grounded;
    return !good;
}
