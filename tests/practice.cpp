#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
int main(){
    int count=0;
    constexpr int trials=64;
    for(int k=0;k<trials;k++){
        Game g;
        g.restart(k?hash64(k)%100000:homeSeed);
        bool wall=false,ceiling=false,soft=false,exit=false;
        for(int i=0;i<1470;i++){
            Runner& r=g.r;
            auto in=inversion(g);
            g.step(in);
            if(k==0&&!(i%72))
                printf("%4d  p %6.2f %6.2f %6.2f   u %2.1f %2.1f %.2f  %s\n",i,r.p.x,r.p.y,r.p.z,r.up.x,r.up.y,r.speed(),label(r.action));
            wall|=r.grounded&&r.up.x>.98f;
            ceiling|=r.grounded&&r.up.y<-.98f;
            soft|=r.floating;
            exit|=ceiling&&r.grounded&&r.up.y>.99f&&!r.gravity.live;
            if(g.finished)break;
        }
        if(wall&&ceiling&&exit&&soft&&g.valid&&g.finished)count++;
        else if(k<3)printf("seed %llu wall%d ceiling%d soft%d exit%d valid%d finish%d xyz %.1f %.1f %.1f\n",
            g.city.seed,wall,ceiling,soft,exit,g.valid,g.finished,g.r.p.x,g.r.p.y,g.r.p.z);
    }
    printf("Full left route %d/%d\n",count,trials);
    int ascents=0;
    for(int k=0;k<trials;k++){
        Game g;
        g.restart(k?hash64(k)%100000:homeSeed);
        float top=span.y+hubOffset(CY,g.city.seed).y;
        bool stream=false;
        for(int i=0;i<1060;++i){
            g.step(shaftRun(g));
            auto &r=g.r;
            if(k==0&&i%84==0)printf("shaft %d %.2f %.2f %.2f  %.2f m/s\n",i,r.p.x,r.p.y,r.p.z,r.v.y);
            stream|=r.boost>0.f;
            if(stream&&r.grounded&&fabsf(r.p.y-top)<.26f&&g.valid){ascents++;break;}
        }
    }
    printf("Air shaft %d/%d\n",ascents,trials);
    int stairs=0;
    for(int k=0;k<trials;k++){
        Game g;
        g.restart(k?hash64(k)%100000:homeSeed);
        float low=100.f;
        bool upper=false;
        for(int j=0;j<1200&&!g.finished;++j){
            g.step(pumpRun(g));
            if(g.r.p.z<-19.f&&g.r.p.z>-25.2f)low=std::min(low,g.r.speed());
            upper|=g.r.p.y>6.5f&&g.r.grounded;
        }
        stairs+=g.finished&&g.valid&&low>9.8f&&low<99.f&&upper;
    }
    printf("Settling tank %d/%d\n",stairs,trials);
    return count==trials&&ascents==trials&&stairs==trials?0:1;
}
