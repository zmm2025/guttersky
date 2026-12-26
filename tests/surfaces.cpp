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
    for(int i=0;i<1024;i++){
        Cell c=i<4?Cell{}:Cell{i/24,0,i%53-29};
        city.origin=c;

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

    }
    printf("City drop tests %d, missed %d\n",clearRays,miss);
    test(clearRays>200&&miss==0,"No tunnelling on clear drops onto actual generated city roofs");
    // Overhead streets still attract a runner who walks off a ledge.
    // Their frame has the opposite orientation to the starting district.
    Cell overhead{0,0,-22};
    city.reset(homeSeed,overhead);
    Runner r;r.p={38,-6,0};r.grounded=false;
    V worldDown=Fold::frame({},overhead).b*(-Fold::normal(overhead,r.p));
    for(int j=0;j<168&&!r.grounded;j++){
        city.refresh(r.p);
        r.tick(city.near,city.fields,{},ev,tick,Fold::normal(overhead,r.p));
    }
    test(worldDown.y>.999f&&r.grounded&&fabsf(r.p.y+16.f)<.01f,"A runner who falls over an inverted street lands on its pavement");
    return failures;
}
