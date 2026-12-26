#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int main(){
    int failures=0,rides=0,impacts=0,shafts=0;
    float drift=0;
    auto test=[&](bool ok,const char* label){
        printf("%s  %s\n",ok?"PASS":"FAIL",label);
        failures+=!ok;
    };
    Game g;
    for(int seed=0;seed<45;seed++){
        g.restart(seed?hash64(seed)%100000000:homeSeed);
        for(Cell id:{Cell{},CX}){
            g.city.origin=id;
            auto ch=g.city.get(id);
            if(ch.lifts.empty())continue;
            auto car=ch.lifts.front();++shafts;
            for(int it=0;it<=62;it++){
                V q=car.foot+Y*(car.rise*it/62);
                g.city.refresh(q,it==0);
                for(float k:{-1.f,0.f,1.f})for(float s:{-1.f,0.f,1.f}){
                    V p=q+car.face.x*(1.32f*k)+car.face.z*(1.61f*s);
                    for(const auto& obj:g.city.near){
                        auto c=collide(p,Y,height,radius,obj);
                        if(c.depth>.01f){
                            if(impacts<8){
                                auto z=obj.c;
                                printf("x%lld seed %llu at %.2f %.2f %.2f solid %d %.2f %.2f %.2f\n",static_cast<long long>(id.x),static_cast<unsigned long long>(g.city.seed),p.x,p.y,p.z,int(obj.kind),z.x,z.y,z.z);
                            }
                            ++impacts;
                        }
                    }
                }
            }
            if(seed>3)continue;
            g.haulTime=car.leg()*2.-car.phase;
            g.r=Runner{};g.r.p=car.foot+Y*.001f;
            g.city.refresh(g.r.p,true);
            float error=0;
            int lost=0;
            for(int i=0;i<int(2.f*car.leg()/tick);i++){
                g.step({});
                if(g.city.origin!=id)break;
                error=std::max(error,len(g.r.p-car.at(g.haulTime)));
                lost+=g.r.carrier!=car.id;
                if(error>.5f)break;
            }
            if(error>.005f||lost)printf("drift %.4f lost %d at %.2f %.2f %.2f\n",error,lost,g.r.p.x,g.r.p.y,g.r.p.z);
            drift=std::max(error,drift);
            if(!lost&&error<.005f)rides++;
        }
    }
    printf("%d of 90 shafts, obstructions %d. %d full cycles, max displacement %.4f m\n",shafts,impacts,rides,drift);
    test(shafts==90&&!impacts,"The delivery and apartment lifts have standing room on both decks");
    test(rides==8,"Stay aboard through both accelerations and station dwell");
    g.restart(homeSeed);
    auto car=g.city.get({}).lifts[0];
    g.haulTime=car.stop-.05;
    g.r.p=car.foot;
    g.city.refresh(g.r.p,true);
    for(int k=0;k<270;k++)g.step({});
    float rise=g.r.supportVelocity.y;
    g.step(Input{.jump=true,.jumpDown=true});
    printf("Winch %.3f jump %.3f m/s\n",rise,g.r.v.y);
    test(!g.r.grounded&&rise>4.9f&&fabsf(g.r.v.y-rise-9.5f)<1.12f,"Takeoff inherits cable velocity exactly once");
    return failures;
}
