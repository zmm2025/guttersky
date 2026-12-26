#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
bool ride(){
    bool good=true;
    for(int pass=0;pass<3;pass++){
        Game g;
        g.restart(pass==2?12201:homeSeed);
        Cell start{pass==1?5:0,0,0};
        g.city.origin=start;
        g.haulTime=pass==1?Tramway::leg*2.-double(hashCell({start.x,0,0},g.city.seed+501)%5241)*.01:0.;
        auto& r=g.r;
        r.p=Tramway::pose(start,start.x,(pass==1?-1:1)*.5*Tramway::pitch,g.city.seed).point({-.38f,Tramway::apron+.003f,0});
        if(pass==1)r.forward=Z;
        g.city.refresh(r.p,true);
        int crossings=0;
        float slip=0,minimum=1.f,peak=0;
        u32 mark=0;
        for(int k=1;k<=120*Tramway::leg*6+5;k++){
            auto before=g.city.origin;
            V prev=r.p;
            g.step({});
            if(k==1)mark=r.carrier;
            if(!r.grounded||!mark||r.carrier!=mark){
                printf("Ride %d break tick %d cell %lld/%lld pos %.3f %.3f %.3f v %.3f %.3f %.3f mark %u->%u ground %d h%.3f\n",pass,k,(long long)g.city.origin.x,(long long)g.city.origin.z,r.p.x,r.p.y,r.p.z,r.v.x,r.v.y,r.v.z,mark,r.carrier,int(r.groundKind),r.h);
                for(auto& car:g.city.cars)if(car.key==mark)printf("deck %.3f %.3f %.3f\n",car.roof().x,car.roof().y,car.roof().z);
                good=false;break;
            }
            if(before.z!=g.city.origin.z)crossings++;
            for(auto& car:g.city.cars)if(car.key==mark){
                V offset=car.frame.local(r.p)-V{-.38f,Tramway::apron,0};
                slip=std::max(slip,len(offset));minimum=std::min(minimum,dot(car.frame.b.y,r.up));
                if(len(offset)>3.f){
                    printf("slip %.2f after %d ticks on car %d\n",slip,k,car.n);
                    good=false;break;
                }
            }
            auto now=Fold::frame(before,g.city.origin).point(r.p);
            peak=std::max(peak,len(now-prev));
            if(slip>3.f)break;
        }
        printf("Travel %d: %d blocks, peak displacement %.4f m, drift %.4f m, alignment %.4f\n",pass,crossings,peak,slip,minimum);
        good&=slip<.15f&&peak<.24f&&crossings>=24;
    }
    return good;
}

int main(){
    int successes=0;
    for(int i=0;i<16;i++){
        Game g;g.restart(i?hash64(i)%1000000:homeSeed);
        DeliveryRun run;
        atPost(g);
        int airborne=0;
        for(int k=0;k<2280;k++){
            auto in=run.input(g);
            g.step(in);
            auto& r=g.r;
            auto p=Fold::frame({},g.city.origin).point(r.p);
            if(!r.grounded)airborne++;
            if(run.stage==7&&r.grounded&&p.y>31.f&&p.x>56){
                if(!airborne)successes++;
                break;
            }
            if(g.resetFlash>0||p.y<-.1f)break;
        }
        V p=Fold::frame({},g.city.origin).point(g.r.p);
        if(run.stage!=7||airborne)printf("%d reached %d in %.2f sec at %.2f %.2f %.2f, %d in air\n",i,run.stage,g.clock,p.x,p.y,p.z,airborne);
    }
    printf("Upper crossing %d/16\n",successes);
    int caught=0;
    float early=100,late=0;
    for(int i=0;i<15;i++){
        Game g;g.restart(homeSeed);
        StopRun stop;
        stop.departure=33.901f+.134f*i;
        atFactory(g);
        float takeoff=0;
        for(int k=0;k<1020;k++){
            auto in=stop.input(g);
            if(in.jump)takeoff=g.clock;
            g.step(in);
        }
        if(g.r.carrier&&g.r.grounded){
            caught++;
            early=std::min(early,takeoff);late=std::max(late,takeoff);
        }
    }
    printf("Catches %d/15, takeoff range %.3f s\n",caught,late-early);
    return !ride()||successes!=16||caught!=15||late-early<.235f;
}
