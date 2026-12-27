#include "game/practice.hpp"
#include <cstdio>
using namespace gs;
int failures=0;
void check(bool value,const char* what){
    printf("%s  %s\n",value?"PASS":"FAIL",what);
    failures+=!value;
}
void inspectionRun(){
    int flights=0,steps=0,misses=0;
    for(u64 seed:{homeSeed,u64(19),u64(8337)})for(Cell id:{Cell{},-CZ}){
        City city;
        city.reset(seed,id);
        auto scanner=city.get(id).inspector;
        if(!scanner)continue;
        flights++;
        auto prev=scanner.at(0);
        int drops=0;
        for(int i=1;i<=164;i++){
            double t=scanner.period*i/164.;
            auto pose=scanner.at(t);
            steps++;
            if(dot(pose.dir,prev.dir)<.91f)misses++;
            if(pose.scan>.95f&&prev.scan<=.95f)drops++;
            city.refresh(pose.p);
            for(auto& s:city.near){
                float r=scanner.size*1.493f;
                if(collide(pose.p-Y*r,Y,2*r,r,s))misses++;
            }
            if(pose.scan>.996f){
                V v=pose.look-pose.p;
                auto spot=ray(pose.p,norm(v),len(v)+1.f,city.near);
                if(!spot||len(spot.point-pose.look)>.172f)misses++;
            }
            prev=pose;
        }
        if(drops!=2)misses++;
    }
    printf("%d inspection flights, %d samples, %d misses\n",flights,steps,misses);
    check(flights>=5&&!misses,"Inspection units clear both berths and read two actual roof fixtures");
}
void berthClearance(){
    int samples=0;
    float house=100,gap=100,deck=100,retracted=100;
    bool settled=true;
    for(int i=0;i<192;i++){
        auto path=Borough::worker(i?Cell{i/10,0,i%10}:-CZ,hash64(i)%100000);
        for(int k=0;k<=220;k++){
            double t=path.tempo*k/220.-path.delay;
            V p=path.at(t);
            deck=std::min(deck,25.78f-fabsf(p.z)-path.length());
            for(float side:{1.f,-1.f}){
                V back{};
                for(int j=0;j<path.legs;j++){
                    auto leg=path.linkage(t,j,side);
                    auto pad=path.foot(t,j,side);
                    // Clear the visible end of the rubber shoe and the
                    // knuckle on each hinge, even at full extension.
                    if(j)gap=std::min(gap,pad.p.z-back.z-3.18f);
                    if(!k||k==220){
                        settled&=pad.planted;
                        auto opposite=path.foot(k?-path.delay:path.tempo-path.delay,j,side);
                        settled&=fabsf(fabsf(pad.p.z-opposite.p.z)-31.f)<.001f;
                    }
                    house=std::min(house,25.78f-std::max({fabsf(leg.knee.z)+1.07f,
                        fabsf(pad.p.z)+1.59f,fabsf(leg.hip.z)+1.12f}));
                    for(int sign:{-1,1}){
                        auto valve=Solid::cylinder({Hauler::manifold,path.rise-3.98f,sign*15.5f},
                            {14.57f,path.rise-3.98f,sign*15.5f},2.14f,Kind::Pipe);
                        V delta=valve.b.local(leg.knee-valve.c);
                        retracted=std::min(retracted,len(delta-capped(delta,valve.r))-1.07f);
                    }
                    back=pad.p;
                    samples++;
                }
            }
        }
    }
    printf("%d poses, min berth %.3f, step %.3f, deck %.3f, socket %.3f m\n",
        samples,house,gap,deck,retracted);
    check(house>.61f&&gap>.18f&&deck>.66f&&retracted>.12f&&settled,
        "Both feet and elbow caps clear the berths, pipe collar and next shoe");
}
int main(){
    berthClearance();
    inspectionRun();
    Game g;g.restart(homeSeed);
    g.city.reset(homeSeed,-CZ);
    Hauler load=Borough::worker(-CZ,homeSeed);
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
    check(!r.grounded&&!r.carrier&&len(reject(r.v-speed,r.up))<.12f,"Inherit deck momentum once on takeoff");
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
        City city;city.reset(k==0?homeSeed:hash64(k)%100000,-CZ);
        auto a=Borough::worker(-CZ,city.seed);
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
        trip.haulTime=k*29.5/48.;
        float aboard=0;
        for(int i=0;i<5870&&!delivered(trip)&&trip.valid;i++){
            trip.step(freightRun(trip));
            if(trip.r.carrier)aboard+=tick;
            if(trip.city.origin==Cell{}&&trip.r.p.z< -30.32f)rampMin=std::min(rampMin,trip.r.speed());
        }
        if(delivered(trip)&&trip.valid&&aboard>5)deliveries++;
        else if(k<6)printf("seed %llu stopped near %.1f %.1f %.1f, %.2fs on roof\n",trip.city.seed,trip.r.p.x,trip.r.p.y,trip.r.p.z,aboard);
    }
    printf("%d/48 deliveries, slowest crossing %.2f m/s\n",deliveries,rampMin);
    check(deliveries==48,"Board at the first dock and jump to the far dock");
    check(rampMin>11,"Sustain pace on the market arcade");
    return failures!=0;
}
