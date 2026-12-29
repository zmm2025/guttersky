#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

struct Circuit {
    Cell base=-CZ;
    int corner=1,air=0;
    float pace=30,fast=0;
    bool run(Game& game,std::span<const V> goals,float early=2.33f){
        Runner& r=game.r;
        r=Runner{};corner=1;air=0;pace=30;fast=0;
        game.city.origin=base;
        r.p=goals[0]+Y*.002f;r.forward=norm(reject(goals[1]-goals[0],Y));
        game.city.refresh(r.p,true);
        FlightPace check;
        ArcadeRun run;
        for(int j=0;j<int(goals.size())*720;j++){
            Input in=run.follow(game,base,goals,early);
            corner=run.corner;
            if(run.done)return true;
            game.step(in);
            game.events.sounds.clear();
            if(j>98){
                measurePace(pace,j*tick,r.speed());
                if(!check.holds(r,j*tick,11.79f))return false;
                fast=std::max(fast,r.speed());
                air+=!r.grounded;
                if(r.speed()<.47f||r.p.y<-94.f)return false;
            }
        }
        return false;
    }
};
bool pallet(){
    auto page=City::build(CZ,homeSeed);
    if(page.bales.size()!=1)return false;
    auto& lift=page.bales.front();
    // No button or trigger. The unloaded car and the car with a rider
    // reach the same level at every point in the cycle.
    Game ride;
    ride.haulTime=2*lift.leg()-lift.phase+.134;
    ride.restart(homeSeed,{CZ,lift.lower+Y*.005f,Z});
    for(int i=0;i<int((2*lift.leg()+.51f)/tick);++i){
        ride.step({});
        V p=Fold::frame(CZ,ride.city.origin).point(ride.r.p);
        if(ride.r.carrier!=lift.id||len2(p-lift.top(ride.haulTime))>sq(.012f))return false;
    }
    return true;
}
int main(){
    Game g;g.restart(homeSeed);auto& r=g.r;
    int failures=0,passed=0;Circuit c;
    auto run=[&](const char* name,std::span<const V> path){
        for(float ahead:{2.19f,2.41f,2.65f}){
            bool arrive=c.run(g,path,ahead);
            V p=Fold::frame(c.base,g.city.origin).point(r.p);
            bool good=arrive&&fabsf(p.y-path.back().y)<.13f&&c.fast<12.01f&&c.air==0;
            if(good){passed++;continue;}
            printf("%s %.2f  turn%d  at %.3f %.3f %.3f v%.3f..%.3f air%d %s\n",name,ahead,c.corner,p.x,p.y,p.z,c.pace,c.fast,c.air,good?"ok":"FAIL");failures+=!good;
        }
    };
    const auto &rotary=ArcadeRun::rotary;
    c.base=CZ;
    auto check=[&](const char* name,std::span<const V> course){
        run(name,course);
        std::vector<V> rev(course.rbegin(),course.rend());run(name,rev);
    };
    check("rotary",rotary);
    V buying[]={{4.46f,1.8f,-45.f},{4.46f,1.8f,-34.1f},{.65f,1.8f,-20.f},{-21.47f,1.8f,-20.f},
        {-21.47f,21.815f,31.62f},{20.9f,31.82f,31.62f},{20.9f,31.82f,-57.39f}};
    check("west",buying);
    V tram[]={{4.46f,1.8f,-45.f},{4.46f,1.8f,-34.1f},{.65f,1.8f,-20.f},{19.79f,1.8f,-20.f},
        {19.79f,-16,30.81f},{15.6f,-16,30.81f},{15.6f,-16,1.48f},{36,-16,1.48f}};
    check("east",tram);
    V lower[]={{9.6f,6.64f,24.f},{9.6f,6.64f,43.816f},{-.98f,6.64f,43.816f},{-.98f,6.64f,48.66f},
        {-2.26f,5.6f,54.61f},{-9.18f,-1.99f,65.7f},{-11.65f,-3.13f,70.84f},
        {-13.47f,-3.13f,74.3f},{-13.47f,-16,107.731f},{-1.74f,-16,107.731f},{-1.74f,-16,112.31f}};
    check("lower",lower);

    constexpr float u=Loom::supply,d=Loom::well,p=Loom::pump;
    V supply[]={{-16.68f,u,11.46f},{-16.68f,u,-5.32f},{-11.34f,u,-5.32f},
        {-4.19f,u,-3.89f},{2.68f,u,-.468f},{6.43f,u,0},{40,u,0},{40,u,80},{5.116f,u,80}};
    check("supply",supply);
    V feed[]={{-10.97f,u,-4.77f},{-4.19f,u,-3.89f},{2.68f,u,-.468f},{9.287f,u,0},
        {9.287f,-16,31.063f},{15.671f,-16,31.063f}};
    check("dock",feed);
    V dye[]={{-19.81f,-87.947f,2.f},{-19.81f,-77.763f,-25.21f},{-24.638f,-77.763f,-25.21f},
        {-24.638f,d,4.931f},{-19.821f,d,4.931f},{-19.821f,p,86.14f},{-8.68f,p,86.14f}};
    check("pipe",dye);
    V library[]={{-15.957f,Loom::library,3.73f},{-15.957f,Loom::library,12.42f},{-13.87f,Loom::library,16.19f},
        {-12.8f,46.1f,23.23f},{-4.21f,49.36f,31.88f},{-1.74f,Loom::crown,39.98f},{-1.74f,Loom::crown,72.66f}};
    check("clerestory",library);
    V tops[]={{12.27f,Loom::loft,43.3f},{12.27f,Loom::crown,99.4f},{-1.f,Loom::crown,99.4f}};
    check("planting",tops);
    V mill[]={{-17.412f,-46.757f,3.28f},{-17.412f,-46.757f,-8.41f},
        {20.1f,-46.757f,-8.41f},{20.1f,-46.757f,29.25f}};
    check("boil",mill);
    g.restart(homeSeed);g.city.origin=CZ;
    auto chain=g.city.get(CZ).spindles.at(0);
    g.haulTime=0;
    g.r=Runner{};g.r.p=chain.deck(0,0)+Y*.002f;
    g.city.refresh(g.r.p,true);
    float drift=0;
    float minimum=1,high=-200.f,low=200.f;
    int slips=0,hits=0;
    for(int j=0;j<int(chain.length()/chain.pace/tick)+5;j++){
        g.step({});g.events.sounds.clear();
        V p=chain.deck(g.haulTime,0);
        high=std::max(high,p.y);low=std::min(low,p.y);
        minimum=std::min(minimum,g.garden.loom);
        float delta=len(p-g.r.p);
        if((delta>.093f||g.r.carrier!=chain.id||!g.r.grounded)&&slips++<4)
            printf("lost carrier t%.3f, at %.3f %.3f %.3f bolt %.3f %.3f %.3f\n",g.haulTime,g.r.p.x,g.r.p.y,g.r.p.z,p.x,p.y,p.z);
        drift=std::max(drift,delta);
        if(j%11!=0)continue;
        for(float u:{-1.98f,0.f,1.98f})for(float v:{-1.23f,0.f,1.23f}){
            V q=p+X*u+Z*v;
            for(size_t k=0;k<g.city.staticNear;k++){
                auto &o=g.city.near[k];
                auto touch=collide(q,Y,height,radius,o);
                if(touch.depth>.014f&&hits++<5)printf("blocked %.2f %.2f %.2f by %d at %.2f %.2f %.2f\n",q.x,q.y,q.z,int(o.kind),o.c.x,o.c.y,o.c.z);
            }
        }
    }
    printf("Spindle drift %.6f, height %.2f to %.2f, chain sound %.2f, %d slips, %d contacts\n",drift,low,high,minimum,slips,hits);
    if(drift>.012f||minimum<.9f||slips||hits)failures++;
    for(float turn:{42.f,49.7f,55.f,61.7f})for(int k=0;k<2;k++){
        g.restart(homeSeed);g.city.origin=CZ+CZ;
        g.r=Runner{};g.r.p={-18.8f,Loom::pump+.002f,5.658f};g.r.forward=X;
        g.city.refresh(g.r.p,true);
        float high=-1000;int land=0,boost=0,loss=0;float vent=1;
        for(int j=0;j<2100;j++){
            Input input{};
            if(g.r.p.x<-4.1f&&g.r.p.y<-69.f)input.advance=1;
            if(g.r.boost>0)boost++;
            if(g.r.p.y>turn){
               input.sideways=k?1:-1;
            }
            if(g.r.boost>0&&g.r.p.y<-10){
                loss+=g.city.halls.empty();
                vent=std::min(vent,g.ventilation);
            }
            g.step(input);g.events.sounds.clear();
            high=std::max(high,g.r.p.y);
            if(boost&&g.r.grounded){
                land=j;break;
            }
        }
        printf("air %d steer%.1f: %.2f y -> %.2f %.2f %.2f boost%d land%d ventilation%.3f\n",k,turn,high,g.r.p.x,g.r.p.y,g.r.p.z,boost,land,vent);
        if(!land||fabsf(g.r.p.y-Loom::crown)>.12f||loss||vent<.44f||high<55.f||boost<700)failures++;
    }
    int trips=0;
    for(float z:{2.16f,4.21f})for(int k=-4;k<=5;k++){
        g.restart(homeSeed);g.city.origin=CZ;
        float early=.845f+k*.067f;
        g.haulTime=(Loom::street-chain.deck(0,0).y)/chain.pace-early;
        r=Runner{};r.p={-17.219f,Loom::street+.002f,z};r.forward=X;
        g.city.refresh(r.p,true);
        int boarded=0,docked=0,exit=0;
        for(int j=0;j<2022;j++){
            Input in{};
            if(j<180&&r.p.x<-10.934f)in.advance=1;
            if(r.carrier==chain.id)boarded++;
            if(j>180&&r.p.y<Loom::street-3.f)break;
            if(j>180&&!boarded)break;
            if(!exit&&r.p.y>Loom::library-1.6f){exit=j;r.forward=-X;}
            if(exit){
                in.advance=1;
                if(r.grounded&&r.p.x<-15.67f&&fabsf(r.p.y-Loom::library)<.052f){docked=j;break;}
            }
            g.step(in);g.events.sounds.clear();
        }
        if(docked&&boarded>1280)trips++;
        else printf("time %.3f z%.2f caught %d exit %d -> %.2f %.2f %.2f\n",early,z,boarded,exit,r.p.x,r.p.y,r.p.z);
    }
    printf("%d complete transfers\n",trips);
    if(trips!=20)failures++;
    if(!pallet()){printf("Lost the receiving pallet\n");failures++;}
    printf("%d sprint runs passed, %d failed checks\n",passed,failures);
    return failures>0;
}
