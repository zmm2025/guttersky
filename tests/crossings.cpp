#include "game/runner.hpp"
#include <cstdio>

using namespace gs;

// Enter from above. A downhill seat follows the curve past each post,
// including where the adjacent lot has a different gravitational frame.
static int slides(){
    City city;
    city.reset(homeSeed);
    int starts=0,runs=0,errors=0;
    float longest=0;
    for(int z=-9;z<=-3;++z)for(int x=-2;x<=2;++x){
        Cell id{x,0,z};
        city.origin=id;
        auto& parcel=city.get(id);
        for(const auto& s:parcel.shapes){
            if(s.kind!=Kind::Rail||!Footbridge::fixture(s)||s.key&(Under|Pylon)||s.r.z<1.04f)continue;
            float grade=dot(s.b.z,Weir::read(id,s.c,homeSeed).axes.y);
            if(fabsf(grade)<.144f||fabsf(grade)>.679f)continue;
            V down=s.b.z*sign(-grade);
            V point=s.c-down*(s.r.z-.361f)+s.b.y*s.r.y;
            Runner r;
            r.up=Weir::read(id,point,homeSeed).axes.y;
            r.p=point+r.up*.136f;
            r.forward=norm(reject(down,r.up));
            r.v=down*8.1f-r.up*3.02f;r.grounded=false;
            city.refresh(r.p,true);
            // A crossing can pass below another landing.
            if(!clear(r.p,r.up,height,radius,city.near))continue;
            Events events;
            Input input{};input.duck=true;
            if(!r.rideRail(city.near,input,events,tick)){++errors;continue;}
            ++starts;
            V joint=r.seat.top;
            float length=0;
            int joins=0;
            for(int i=0;i<1120&&r.seat.active;++i){
                V p=r.p;
                city.refresh(p);
                r.up=Weir::read(id,p,homeSeed).axes.y;
                bool mounted=r.seat.age>=r.seat.duration;
                r.rideRail(city.near,input,events,tick);
                if(len2(r.seat.top-joint)>1.f){joint=r.seat.top;++joins;}
                float d=len(r.p-p);
                if(mounted&&d>.183f)++errors;
                length+=d;
            }
            runs+=joins>=4;
            if(r.seat.active)++errors;
            longest=std::max(longest,length);
        }
    }
    printf("Curved rails, %d starts, %d over four joints, %.1f m longest, %d errors\n",starts,runs,longest,errors);
    return starts<30||runs<20||longest<21.f||errors;
}

int main(){
    int lanes=0, checks=0, failures=slides();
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
                // Both top rails must cover the whole crossing. Each
                // section's little overlap is buried in the shared post.
                Cell side=road.points.back().p.x>40.f?CX:-CZ;
                V up=Fold::frame(id,id+side).b.y;
                float rail=road.marks&Steam?1.052f:road.marks&Shop?.917f:.988f;
                for(float k:{-1.f,1.f}){
                    for(size_t j=0;j<road.points.size();++j){
                        V p=road.points[j].point(k*(road.half-.157f),0);
                        V y=norm(lerp(Y,up,float(j)/(road.points.size()-1)));
                        V target=p+y*rail;
                        bool found=false;
                        for(const auto& s:parcel.shapes){
                            if(s.kind!=Kind::Rail||s.key!=road.marks||!s.near(target,.48f))continue;
                            V q=s.b.local(target-s.c);
                            if(len2(q-Z*std::clamp(q.z,-s.r.z,s.r.z))<sq(.462f)){found=true;break;}
                        }
                        if(!found){
                            if(failures<10)printf("Rail gap in %d %d, %.2f %.2f %.2f\n",x,z,target.x,target.y,target.z);
                            ++failures;break;
                        }
                    }
                }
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
