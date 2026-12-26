#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
int failures=0;
void check(bool value,const char* what){
    printf("%s  %s\n",value?"PASS":"FAIL",what);
    failures+=!value;
}
int main(){
    Game g;g.restart(homeSeed);
    Hauler load=hauler({},homeSeed);
    auto &r=g.r;
    r.p=load.at(0)-X*1.66f+Y*.015f;
    r.grounded=false;
    float error=0,fast=0;
    V planted{};
    bool on=true;
    for(int i=0;i<3777;i++){
        g.step({});
        if(i==45)planted=r.p-load.at(g.haulTime);
        if(i<45)continue;
        on&=r.grounded&&r.carrier==load.token();
        error=std::max(error,len(r.p-(load.at(g.haulTime)+planted)));
        fast=std::max(fast,len(r.supportVelocity));
    }
    printf("drift after 31 s %.6f m, cruise %.2f m/s\n",error,fast);
    check(on&&error<.005f&&fast>3.6f,"Ride through two stops without foot slip");
    for(int i=0;i<1600&&len(r.supportVelocity)<3.4f;i++)g.step({});
    V speed=r.supportVelocity;
    g.step(Input{.jump=true});
    check(!r.grounded&&!r.carrier&&len(reject(r.v-speed,Y))<.12f,"Inherit deck momentum once on takeoff");
    for(int i=0;i<128;i++)g.step({});
    check(r.grounded&&r.carrier&&len(r.v)<.2f,"Reland on moving roof and settle");
    bool noSkating=true;int stamps=0;
    for(int k=0;k<48;k++){
        Hauler a=hauler({k,0,k*2},homeSeed);
        for(int leg=0;leg<a.legs;leg++)for(float s:{-1.f,1.f}){
            auto prev=a.foot(0,leg,s);
            for(int i=1;i<1060;++i){
                auto foot=a.foot(i/24.,leg,s);
                if(prev.planted&&foot.planted)noSkating&=len(foot.p-prev.p)<.001f;
                if(!prev.planted&&foot.planted)stamps++;
                if(foot.planted)noSkating&=fabsf(foot.p.y-a.bed)<.002f;
                prev=foot;
            }
        }
    }
    printf("%d foot strikes checked\n",stamps);
    check(noSkating,"Planted machine feet hold their rail coordinates");
    int blocked=0;int cases=0;
    for(int k=0;k<120;k++){
        City city;city.reset(k==0?homeSeed:hash64(k)%100000);
        auto a=hauler({},city.seed);
        for(int f=0;f<=24;f++){
            auto t=double(a.tempo)*f/24.+.87;
            V center=a.at(t);
            city.refresh(center,true);
            for(float x:{-3.66f,-1.8f,3.8f}){
                for(float z:{-8.f,0.f,8.f}){
                    V p=center+X*x+Z*z;
                    cases++;
                    if(!clear(p,Y,height,radius,city.near)){
                        if(blocked<6)printf("obstruction seed %llu, x %.2f z %.2f\n",city.seed,p.x,p.z);
                        blocked++;
                    }
                }
            }
        }
    }
    printf("%d/%d obstructed roof positions\n",blocked,cases);
    check(!blocked,"First crossing stays clear for an entire ride");
    double schedule=g.haulTime;
    g.reset(true);
    check(g.haulTime==schedule,"A retry leaves the workers on their own schedule");
    int deliveries=0;
    float rampMin=100;
    for(int k=0;k<48;k++){
        Game trip;
        trip.restart(k?hash64(k)%100000:homeSeed);
        float aboard=0;
        for(int i=0;i<5870&&!trip.finished&&trip.valid;i++){
            trip.step(freightRun(trip));
            if(trip.r.carrier)aboard+=tick;
            if(trip.r.p.x>=10&&trip.r.p.x<18.6f&&trip.r.p.z>-7.2f)rampMin=std::min(rampMin,trip.r.speed());
        }
        if(trip.finished&&trip.valid&&aboard>5)deliveries++;
        else if(k<6)printf("seed %llu stopped near %.1f %.1f %.1f, %.2fs on roof\n",trip.city.seed,trip.r.p.x,trip.r.p.y,trip.r.p.z,aboard);
    }
    printf("%d/48 deliveries, worst ramp %.2f m/s\n",deliveries,rampMin);
    check(deliveries==48,"Board at the first dock and jump to the far dock");
    check(rampMin>11,"Sustain pace on the boarding ramp");
    return failures!=0;
}
