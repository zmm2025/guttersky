#pragma once
#include "footpath.hpp"
namespace gs::routes {
struct Plot {
    Atlas& atlas;
    Path course;
    int visited=0;
    explicit Plot(Atlas& world):atlas(world){}
    struct Bank {
        Weir wall;
        Frame3 base;
        Weir::Position focus;
        int direction=0;
        bool same(Bank b)const{return direction&&b.direction&&wall.foot==b.wall.foot;}
    };
    Bank bank(V p){
        Bank out{};
        Weir::nearby(atlas.origin,p,0,atlas.seed,[&](Weir w,Frame3 f){
            auto at=w.project(f.local(p));
            if(at.weight<.363f||at.lift>57.f)return;
            out={w,f,at,at.distance>w.length()*.5f?-1:1};
        });
        return out;
    }
    void append(Step to){
        auto& steps=course.steps;
        if(!steps.empty()){
            float distance=len(steps.back().p-to.p);
            if(distance<.077f)return;
            course.length+=distance;
        }
        steps.push_back(to);
    }
    bool reach(V start,Pin pin,int budget){
        Search search(atlas);
        Path local=search.find(start,pin,budget);
        visited+=search.visited;
        // A turn in mid-jump can be far harder than the two individual
        // strides. Compare it with a connected route around the corner.
        bool blind=false;
        auto& v=local.steps;
        auto tangent=[&](size_t k){return norm(reject(v[k].p-v[k-1].p,v[k].up));};
        for(size_t k=1;k<v.size()&&local.arrived;k++){
            if(v[k].move==Move::Walk||v[k].move==Move::Lift)continue;
            if((k>=2&&dot(tangent(k),tangent(k-1))<.29f)||
               (k+1<v.size()&&dot(tangent(k),tangent(k+1))<.27f)){
                blind=true;break;
            }
        }
        if(blind&&!atlas.stopped()){
            Search stairs(atlas,true);
            Path other=stairs.find(start,pin,std::min(budget,14500));
            visited+=stairs.visited;
            if(other.arrived&&other.length<local.length*1.19f+11.f)local=std::move(other);
        }
        for(auto s:local.steps)append(s);
        return local.arrived;
    }
    // There are two walking banks on the long water districts. Follow
    // the actual meanders and sample the exact triangulated riverbed.
    bool river(V& start,Bank entry,float from,float until,int budget){
        auto w=entry.wall;
        Wetland wet(w,atlas.seed);
        float side=-55.f;
        auto point=[&](float d){return entry.base*wet.place(d,side);};
        auto join=point(from);
        if(len2(join.p-start)>sq(1.29f)){
            if(!reach(start,Pin{join.p,join.b.y,{},true,join.p},budget))return false;
        }
        int n=std::max(1,int(ceilf(fabsf(until-from)/1.484f)));
        Search test{atlas};
        for(int i=0;i<=n&&!atlas.stopped();i++){
            auto p=point(lerp(from,until,float(i)/n));
            auto hit=test.drop(p.p,p.b.y,1.37f,2.38f);
            if(!test.standing(hit,p.b.y)){
                int j=std::min(i+6,n);
                auto out=point(lerp(from,until,float(j)/n));
                if(!reach(course.steps.empty()?start:course.steps.back().p,{out.p,out.b.y,{},true,out.p},1000))return false;
                i=j;continue;
            }
            append({hit.point,p.b.y,Move::Walk,{},{},0,hit.hit->kind});
        }
        if(course.steps.empty())return false;
        start=course.steps.back().p;
        return true;
    }
    Path find(V from,Pin pin,int budget=42500){
        course={atlas.origin,pin,{},atlas.generation};
        if(!pin.valid)return {};
        Bank a=bank(from),b=bank(pin.p);
        auto exit=[](const Bank& d,V p){
            auto bottom=d.base*d.wall.surface(14,-55);
            auto top=d.base*d.wall.surface(d.wall.length()-14,-55);
            return len2(p-top.p)<len2(p-bottom.p)?d.wall.length()-14.f:14.f;
        };
        bool linked=true;
        if(a.same(b)){
            if(fabsf(a.focus.distance-b.focus.distance)>141.f)
                linked=river(from,a,a.focus.distance,b.focus.distance,budget);
        }else{
            if(a.direction)linked=river(from,a,a.focus.distance,exit(a,pin.p),budget);
            if(linked&&b.direction)linked=river(from,b,exit(b,from),b.focus.distance,budget);
        }
        if(linked&&!atlas.stopped())course.arrived=reach(from,pin,budget);
        if(!course.steps.empty()&&course.arrived){
            auto& last=course.steps.back();
            course.pin.p=last.p;course.pin.up=last.up;
        }
        return std::move(course);
    }
};
} // namespace gs::routes
