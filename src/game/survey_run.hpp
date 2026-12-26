#pragma once
#include "game/route.hpp"
#include "game/practice.hpp"
namespace gs {
// A repeatable inspection take. It chooses a sightline once, then has
// exactly the same controls and generated line as the player.
struct SurveyRun {
    int cursor=0,used=-1;
    bool done=false;
    Input input(const Game& g,const routes::Path& p,float lead=2.f){
        using routes::Move;
        auto& walk=p.steps;
        if(walk.size()<2||done)return {};
        const auto& r=g.r;
        auto f=Fold::frame(p.origin,g.city.origin);
        auto pos=f.point(r.p);
        auto up=f.b*r.up;
        int m=int(walk.size())-1;
        float best=1.e8f;
        int active=cursor;
        for(int k=cursor;k<=std::min(cursor+7,m);k++){
            float gap=len2(walk[k].p-pos);
            if(gap<best){best=gap;active=k;}
        }
        cursor=active;
        done=len(pos-walk.back().p)<1.74f;
        auto at=[&](float d){
            int k=cursor;
            V t=walk[k].p;
            if(k==m)return t;
            V dir=norm(walk[k+1].p-t);
            d+=dot(pos-t,dir);
            while(k<m){
                V delta=walk[k+1].p-t;
                if(d<len(delta))return t+norm(delta)*d;
                d-=len(delta);
                t=walk[++k].p;
            }
            return t;
        };
        V go=at(lead)-pos,look=at(5.14f)-pos;
        auto in=steer(r,f.b.local(go),f.b.local(look-up*.694f));
        for(int k=cursor+1;k<=std::min(m,cursor+4);k++){
            auto& s=walk[k];if(s.move==Move::Walk)continue;
            float remaining=len(reject(walk[k-1].p-pos,up));
            if(remaining<.818f&&k!=used&&r.grounded){
                in.jump=s.move!=Move::Drop||len(reject(walk[k-1].p-s.p,up))>5.61f;
                used=k;
            }
            if(s.move==Move::Mantle)in.jumpDown=true;
            break;
        }
        return in;
    }
};
} // namespace gs
