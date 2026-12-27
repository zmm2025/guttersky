#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

// Run both ways from the winding ramp to the garden. The entire
// crossing must stay on foot, even over the exposed backs of the shades.
static constexpr V route[]={
    {-1.84f,50.73f,37.97f},{-5.23f,0,37.97f},{-9.54f,0,36.996f},
    {-14.04f,0,35.303f},{-23.942f,0,34.52f},{-23.875f,0,27.56f},{-24.39f,0,18.736f},
    {-24.987f,0,14.581f},{-22.121f,0,14.611f},{-22.355f,0,28.925f},
    {-25.491f,0,28.931f},{-25.342f,0,-25.999f},{-21.161f,0,-25.98f},
    {-21.16f,0,-14.768f},{-24.994f,0,-14.753f},{-24.924f,0,30.27f},
    {-23.89f,0,44.33f},{-22.69f,0,61.075f},{-1.752f,0,61.075f},{-1.743f,50.728f,71.284f}
};
static constexpr V walk[]={
    {-24.644f,58.135f,-11.36f},{-24.65f,0,-25.875f},{-17.882f,0,-25.874f},
    {-17.986f,0,-15.36f},{-24.846f,0,-15.32f},{-24.867f,64.162f,13.17f}
};
static constexpr V canopy[]={
    {-24.427f,54.492f,60.744f},{-24.468f,0,74.365f},{-21.954f,0,74.332f},{-21.97f,0,59.442f},{-23.97f,0,44.134f},{-24.849f,76.14f,30.61f}
};
struct MillPath {std::span<const V> path;int flights;};
int crossMill(Game& g,u64 seed,MillPath lane,bool reverse,float early,float& slow){
    std::vector<V> p(lane.path.begin(),lane.path.end());
    if(reverse)std::reverse(p.begin(),p.end());
    auto dir=norm(reject(p[1]-p[0],Y));
    g.restart(seed,{CZ,p[0],dir,Y});
    ArcadeRun driver;
    int flights=0;
    bool onStairs=false;
    FlightPace pace;
    for(int k=0;k<4950;k++){
        auto in=driver.follow(g,CZ,p,early);
        g.step(in);g.events.sounds.clear();
        const auto& r=g.r;
        V here=Fold::frame(CZ,g.city.origin).point(r.p);
        if(driver.done){
            if(flights!=lane.flights||fabsf(here.y-p.back().y)>.48f||
               len(reject(here-p.back(),Y))>1.4f)return 1;
            return 0;
        }
        if(r.groundKind==Kind::Stair&&!onStairs)flights++;
        onStairs=r.groundKind==Kind::Stair;
        if(k<=60)continue;
        measurePace(slow,k*tick,r.speed());
        if(!r.grounded||!pace.holds(r,k*tick,11.76f)||r.speed()>12.03f||g.resetFlash>0){
            printf("Interrupted lane %zu back %d turn %.2f at %.2f %.2f %.2f speed %.3f\n",
                p.size(),reverse,early,here.x,here.y,here.z,r.speed());
            return 1;
        }
    }
    return 1;
}

// Vary just the kick, then all the controls together, then the time
// of the carrier. Count actual support, including the lip of the roof.
int transfers(Game& g,u64 seed){
    g.restart(seed);SilkRun run;
    g.haulTime=SilkRun::begin;g.depart(10);
    constexpr int from[]={122,1415+SilkRun::climb,2042},leap[]={168,1474+SilkRun::climb,2246};
    int failed=0;
    for(int n=0;n<3;n++){
        while(g.time<(from[n]+SilkRun::approach-.5)*tick){
            g.step(run.input(g));g.events.sounds.clear();
        }
        int last=n==2?2474:leap[n]+207;
        Runner hold=g.r;double time=g.time,origin=g.haulTime;
        for(int test=0;test<3;test++){
            int wins=0,first=99,end=-99;
            for(int shift=-32;shift<=32;shift+=2){
                g.r=hold;g.time=time;g.haulTime=origin;
                SilkRun probe=run;
                if(test==2)g.haulTime+=shift*tick;
                int stand=0;
                for(int t=from[n];t<last;t++){
                    double clock=g.time;
                    if(test==1)g.time-=shift*tick;
                    auto in=probe.input(g);g.time=clock;
                    if(test==0)in.jump=t==leap[n]+shift;
                    g.step(in);g.events.sounds.clear();
                    auto& r=g.r;
                    bool on=n==0?r.carrier&&r.supportVelocity.y<0:n==1?r.carrier&&r.supportVelocity.y>0:
                        !r.carrier&&fabsf(r.p.y-Loom::ridge)<.036f&&r.grounded;
                    if(t>=leap[n]+50&&on)stand++;
                }
                if(stand>=15){
                    first=std::min(first,shift);end=shift;wins++;
                }else if(!shift)failed++;
            }
            printf("transfer %d test %d, %d/33 held, earliest %+d latest %+d\n",n,test,wins,first,end);
            if(wins<(test==2?20:9)||first>=0||end<=0)failed++;
        }
        g.r=hold;g.time=time;g.haulTime=origin;
    }
    return failed;
}
int main(){
    Game g;int runs=0,failed=0;
    float slow=100;
    const MillPath lanes[]={{route,3},{walk,1},{canopy,1}};
    for(int k=0;k<3;k++){
        u64 seed=k?u64(16257+6129*k):homeSeed;
        for(auto lane:lanes)for(bool back:{false,true})for(float early:{1.87f,2.04f,2.26f,2.43f,2.62f}){
            failed+=crossMill(g,seed,lane,back,early,slow);
            runs++;
        }
    }
    failed+=transfers(g,homeSeed);
    printf("%d crossings, min %.3f, %d failures\n",runs,slow,failed);
    return failed!=0;
}
