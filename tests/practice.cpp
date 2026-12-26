#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
int main(){
    int count=0;
    constexpr int trials=400;
    for(int k=0;k<trials;k++){
        Game g;
        g.restart(k?hash64(k)%100000:homeSeed);
        bool wall=false,ceiling=false,soft=false,loft=false;
        for(int i=0;i<1280;i++){
            Runner& r=g.r;
            auto in=inversion(g);
            g.step(in);
            if(k==0&&(in.flip||in.restore||in.jump||!(i%36)))
                printf("%4d  p %6.2f %6.2f %6.2f   u %2.1f %2.1f %2.1f   %.2f  %s %s\n",i,r.p.x,r.p.y,r.p.z,r.up.x,r.up.y,r.up.z,r.gravity.range,label(r.action),in.flip?"BIND":in.restore?"UP":"");
            wall|=r.grounded&&r.up.x>.98f;
            ceiling|=r.grounded&&r.up.y<-.98f;
            soft|=r.roll>0;
            loft|=r.floating&&r.v.y>6&&r.jumpAge<.2f;
            if(g.finished)break;
        }
        if(wall&&ceiling&&soft&&loft&&g.valid&&g.finished)count++;
        else printf("seed %llu wall%d ceiling%d soft%d loft%d valid%d finish%d xyz %.1f %.1f %.1f\n",
            g.city.seed,wall,ceiling,soft,loft,g.valid,g.finished,g.r.p.x,g.r.p.y,g.r.p.z);
    }
    printf("Full left route %d/%d\n",count,trials);
    return count==trials?0:1;
}
