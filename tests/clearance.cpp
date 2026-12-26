#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int main(){
    int errors=0;
    for(int seed=0;seed<22;seed++){
        City c;c.reset(seed?hash64(seed)%100000:homeSeed);
        // Sample the clear run on both shoulders independently of input and
        // steering. Stops a low pedestrian bridge from passing unnoticed.
        for(int j=-99;j<=9;j++){
            c.origin=Cell{0,0,j};
            for(float x:{38.f,42.f})for(float z=-37.f;z<=37.f;z+=.42f){
                V p={x,-15.944f,z};
                c.refresh(p,z< -36.9f);
                bool col=false;
                for(const auto& s:c.near){
                    auto hit=collide(p,Y,height,radius,s);
                    if(hit.depth<.006f||dot(hit.n,Y)>.65f)continue;
                    if(errors<15){
                        auto q=s.c;
                        printf("seed%llu j%d runner%.0f/%.1f hit %d-%u form%d d%.3f at %.1f %.1f %.1f size%.1f %.1f %.1f\n",c.seed,j,x,z,int(s.kind),s.key,int(s.form),hit.depth,q.x,q.y,q.z,s.r.x,s.r.y,s.r.z);
                    }
                    col=true;
                    errors++;break;
                }
                if(col)break;
            }
        }
    }
    printf("Blocked arteries: %d\n",errors);
    return errors!=0;
}
