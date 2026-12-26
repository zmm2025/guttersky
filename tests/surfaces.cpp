#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int failures=0;
void test(bool ok,const char* why){
    printf("%s %s\n",ok?"PASS":"FAIL",why);
    failures+=!ok;
}
int main(){
    Events ev;
    Rng rng{1371};
    bool same=true;
    int tries=0,landings=0;
    float lowest=0;
    for(int i=0;i<8000;i++){
        Basis b=Basis{}.turn(Y,rng.range(-pi,pi)).turn(Z,rng.range(-.44f,.44f));
        V p={rng.range(-21,21),rng.range(-5,5),rng.range(-19,19)};
        float w=rng.range(1.3f,5.1f);
        float t=rng.range(.045f,.56f);
        std::vector<Solid> solid;
        switch(i%4){
        case 0: solid.emplace_back(p-b.y*t*.5f,V{w,t,9},b,Kind::Awning);break;
        case 1: solid.push_back(Solid::cylinder(p-b.y*t,p,w*.5f,Kind::Tank));break;
        case 2: solid.push_back(Solid::cylinder(p-b.y*t-b.z*2.7f,p-b.y*t+b.z*2.7f,t,Kind::Pipe));break;
        case 3:{
            V a=p-b.x*w-b.z*w,d=p+b.x*w-b.z*w,c=p+b.x*w+b.z*w,h=p-b.x*w+b.z*w;
            solid.push_back(Solid::face(a,h,c,Kind::Road,0));
            solid.push_back(Solid::face(a,c,d,Kind::Road,0));
            break;
        }
        }
        auto hit=ray(p+b.y*1.4f,-b.y,3,solid);
        same&=hit&&len(hit.point-p)<.00084f&&dot(hit.normal,b.y)>.999f;
        Runner r;
        r.p=p+Y*rng.range(.51f,3.87f);
        r.v=-Y*rng.range(32,52);r.grounded=false;r.coyote=0;
        r.h=(i%3)?height:crouched;
        tries++;
        for(int j=0;j<22;j++){
            r.tick(solid,{},Input{.duck=r.h<height},ev);
            lowest=std::min(lowest,dot(r.p-p,b.y));
            if(r.grounded){landings++;break;}
        }
    }
    printf("Drop contacts %d/%d lowest normal %.5f\n",landings,tries,lowest);
    test(same,"Ray and contact use the same thin planes, inclined roofs, pipes and drums");
    test(landings==tries&&lowest>-.055f,"Fast drops land on thin solids at 120 Hz");

    City city;
    int clearRays=0,miss=0;
    for(int i=0;i<256;i++){
        Cell c=i<4?Cell{}:Cell{i/32,(i%5)-2,i/16-6};
        city.origin=c;
        auto &h=city.get(c);
        // Drop onto a sampled upper surface, then repeat from a new address.
        for(int n=0;n<13;n++){
            V p={rng.range(-18,48),rng.range(-6,21),rng.range(-67,3)};
            city.refresh(p,true);
            auto floor=ray(p,-Y,4.f,city.near);
            if(!floor||dot(floor.normal,Y)<.934f||floor.t<.17f)continue;
            if(!clear(p,Y,height,radius,city.near)||!clear(floor.point+Y*.081f,Y,height,radius,city.near))continue;
            Runner r;
            r.p=p;r.v=-Y*52.f;r.grounded=false;r.coyote=0;
            ++clearRays;
            for(int j=0;j<14&&!r.grounded;j++)r.tick(city.near,{},Input{},ev);
            if(!r.grounded||r.p.y<floor.point.y-.11f){
                if(miss<4)printf("miss kind %d at %.3f %.3f %.3f drop %.2f\n",int(floor.hit->kind),p.x,p.y,p.z,r.p.y-floor.point.y);
                miss++;
            }
        }
        (void)h;
    }
    printf("City drop tests %d, missed %d\n",clearRays,miss);
    test(clearRays>70&&miss==0,"No tunnelling on clear drops onto actual generated city roofs");
    // A runner who leaves the upper part of the coil needs to right themself
    // without a velocity impulse or a discontinuous camera rotation.
    Braid guide{{},-Z,58.f,0,4.65f,2.8f,tau,121};
    auto track=Road::helix(guide);
    auto f=guide.section(29);
    std::vector<Solid> segment;
    track.pieces(f.p,8.2f,[&](Solid item){segment.push_back(item);});
    Runner r;r.p=f.p+f.b.y*.027f;r.up=f.b.y;r.floorN=r.up;r.forward=f.b.z;
    float worst=1;
    bool attached=false;
    for(int i=0;i<215;i++){
        V old=r.up;
        r.tick(segment,{},Input{.sideways=1},ev,tick,std::span(&guide,1));
        attached|=r.gravity.live;
        worst=std::min(worst,dot(old,r.up));
    }
    printf("Exit %.5f, maximum change %.2f degrees per step\n",r.up.y,acosf(worst)/rad);
    test(attached&&!r.gravity.live&&r.up.y>.999f&&worst>.998f,"Recover to vertical after stepping off a ceiling");
    return failures;
}
