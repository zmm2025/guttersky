#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

int main(){
    // Three unscripted surfaces across both terraces, including water.
    // Move using the regular controller and only use the projected field
    // for steering. A level error, dropped step or lost input is a failure.
    int steps=0,fail=0;
    for(i64 q:{0,1}){
        auto w=Weir::plan(q,0,homeSeed);
        Wetland marsh(w,homeSeed);
        for(float x:{-55.f,11.f,66.f})for(int rev:{0,1}){
            Game g;g.restart(homeSeed);
            auto &r=g.r;
            const unsigned max=150*120;
            float high=-2,low=10,tilt=0,minimum=33;
            int air=0,bad=0;
            Frame3 start=marsh.place(rev?w.length()-5.f:5.f,x,.11f);
            g.city.origin=rev?w.crown():w.foot;
            start=Fold::frame(g.city.origin,w.foot)*start;
            r.p=start.p;
            r.forward=start.b.z*(rev?1.f:-1.f);
            r.up=r.floorN=start.b.y;
            g.city.refresh(r.p,true);
            for(unsigned i=0;i<max;++i){
                auto into=Fold::frame(w.foot,g.city.origin);
                auto before=w.project(into.point(r.p));
                auto next=marsh.place(std::clamp(before.distance+(rev?-4.8f:4.8f),0.f,w.length()),x);
                V look=into.local(next.p)-r.p;
                g.step(steer(r,look,look-r.up*.5f));steps++;
                Frame3 frame=Fold::frame(w.foot,g.city.origin);
                auto where=w.project(frame.point(r.p));
                float error=where.lift-marsh.grade(where.distance,x);
                low=std::min(low,error);high=std::max(high,error);
                auto n=w.surface(where.distance).b.y;
                tilt=std::max(tilt,len(frame.b*r.up-n));
                measurePace(minimum,i*tick,r.speed());
                if(!r.grounded&&i>1)air++;
                if((rev&&where.distance<5.)||(!rev&&where.distance>w.length()-5.))break;
                if(i+1==max||g.resetFlash>0||(i>120&&r.speed()<6.f)||fabsf(where.side-marsh.lateral(where.distance,x))>4.21f||fabsf(error)>2.25f){
                    printf("At step %u, x %.3f d %.4f h %.4f  pos %.3f %.3f %.3f, %.2f m/s\n",i,where.side,where.distance,where.lift,r.p.x,r.p.y,r.p.z,r.speed());
                    bad++;break;
                }
            }
            printf("Line %.1f %s %.2f s, planted %.5f to %.5f, tilt %.5f air %d, min %.3f\n",x,rev?"down":"up",g.clock,low,high,tilt,air,minimum);
            fail+=bad||air>1||minimum<10.5f;
        }
    }
    printf("%d steps, %d failed crossings\n",steps,fail);
    return fail;
}
