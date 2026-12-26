#include "game/city.hpp"
#include <cstdio>

using namespace gs;

int main(){
    int lanes=0, checks=0, failures=0;
    // Walk the swept centreline in the fully assembled neighbourhood.
    // This includes railings from independent perpendicular crossings,
    // spiral steps and the buildings at both ends in the actual gravity.
    for(u64 seed:{homeSeed,u64(19),u64(87),u64(876543)}){
        City city;
        city.reset(seed);
        for(int z=2;z>=(seed==homeSeed?-42:-19);--z)for(int x=-3;x<=7;++x){
            if(z< -19&&(z!= -42||x!=7))continue;
            Cell id{x,0,z};
            city.origin=id;
            city.sampled={1.e9f,0,0};
            auto& parcel=city.get(id);
            for(const Road& road:parcel.roads){
                if((road.marks&(Main|Branch))!=(Main|Branch))continue;
                ++lanes;
                for(size_t i=0;i+1<road.points.size();++i){
                    const auto& a=road.points[i];
                    const auto& b=road.points[i+1];
                    V p=(a.p+b.p)*.5f;
                    V up=norm(a.b.y+b.b.y);
                    city.refresh(p);++checks;
                    for(auto& piece:city.near){
                        auto h=collide(p+up*.18f,up,1.675f,.325f,piece);
                        if(!h||h.depth<.02f)continue;
                        if(failures<12)printf("Seed %llu lot %d %d, segment %d at %.2f %.2f %.2f hit %d\n",
                            (unsigned long long)seed,x,z,int(i),p.x,p.y,p.z,int(piece.kind));
                        ++failures;break;
                    }
                }
            }
        }
    }
    printf("%d crossings, %d capsule positions, %d obstructed\n",lanes,checks,failures);
    return lanes>=435&&checks>14000&&!failures?0:1;
}
