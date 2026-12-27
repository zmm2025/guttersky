#pragma once
#include "footpath.hpp"
namespace gs::routes {

// The street survey can be followed on foot either way. Once the whole
// trip is known, look for straighter lines through neighbouring bays. A
// parked load or a stair on the approach leaves the public way in place.
struct Shortcuts {
    Atlas& atlas;
    const Path& path;
    Path out;
    int copied=0;
    void append(Step s){
        if(!out.steps.empty())out.length+=len(s.p-out.steps.back().p);
        out.steps.push_back(s);
    }
    void copyTo(int end){
        for(;copied<=end;copied++){
            auto step=path.steps[copied];
            if(step.move==Move::Ride)out.board(step,path.next(copied-1).tram);
            else append(step);
        }
    }
    void approach(Step end){
        auto a=out.steps.back();
        int n=std::max(1,int(ceilf(len(end.p-a.p)/1.074f)));
        for(int i=1;i<n;i++)
            append({lerp(a.p,end.p,float(i)/n),a.up,Move::Walk,{},{},0,a.material});
        append(end);
    }
    bool clear(V from,V to,V up){
        int n=int(ceilf(len(to-from)/.36f));
        for(int i=1;i<=n;i++){
            V p=lerp(from,to,float(i)/n);
            auto foot=atlas.segment(p+up*.174f,-up,.361f);
            if(!foot||dot(foot.normal,up)<.949f||fabsf(foot.t-.174f)>.152f||
               !atlas.free(p+up*.036f,up,height,.393f))return false;
        }
        return true;
    }
    bool crossAt(int i,const Shortcut& bay){
        auto& steps=path.steps;
        auto& f=bay.floor;
        auto [side,up,z]=f.b;
        V a=f.local(steps[i-1].p),b=f.local(steps[i].p);
        if((a.z<0)==(b.z<0)||fabsf(a.y)>.187f||fabsf(a.x)>7.483f||
           dot(up,steps[i].up)<.984f)return false;
        V dir=z*(b.z>a.z?1.f:-1.f);
        int l=i-1,r=i;
        auto flank=[&](int& index,int sign){
            for(int j=0;j<26;j++,index+=sign){
                if(index<copied||index>=int(steps.size()))return false;
                auto& step=steps[index];
                auto q=step.p-f.p;
                if(step.move!=Move::Walk||step.material==Kind::Stair||
                   fabsf(dot(q,up))>.187f||fabsf(dot(q,side))>7.483f)return false;
                // For a stall with a public aisle around the back, test
                // alignment at the two mouths of the detour.
                float gap=sign*dot(q,dir);
                // The straight may end at a landing before the normal
                // approach distance. Stop at the corner while both
                // launches still have a full run-up.
                bool corner=false;
                if(gap>7.46f&&index>0&&index+1<int(steps.size())){
                    V delta=steps[index+sign].p-step.p;
                    corner=fabsf(dot(delta,dir))<.19f*len(delta)&&fabsf(dot(delta,side))>.18f;
                }
                if(gap>10.2f||corner||!index||index+1==int(steps.size())){
                    float offset=fabsf(dot(q,side));
                    if(gap>15.417f)return false;
                    if(offset<2.754f||!index||index+1==int(steps.size()))return gap>6.72f&&offset<3.716f;
                }
            }
            return false;
        };
        if(!flank(l,-1)||!flank(r,1))return false;
        float width=.5f*bay.width;
        float bias=dot((steps[l].p+steps[r].p)*.5f-f.p,side);
        float margin=std::max(0.f,width-.776f);
        V foot=f.p+side*std::clamp(bias,-margin,margin);
        V in=foot-dir*3.656f,away=foot+dir*4.289f;
        // An almost parallel path can be in a different corridor. Never
        // connect across rails, through a shopfront or over a drop.
        float before=len(in-steps[l].p),after=len(away-steps[r].p);
        float old=0;
        for(int k=l+1;k<=r;k++)old+=len(steps[k].p-steps[k-1].p);
        if(before+after+len(in-away)>old+.624f||
           !clear(steps[l].p,in,up)||!clear(away,steps[r].p,up))return false;
        float reach=.5f*bay.depth+.527f;
        if(!clear(in,foot-dir*reach,up)||!clear(away,foot+dir*reach,up))return false;
        for(int k=-5;k<=5;k++){
            V p=foot+dir*(reach*k/5.f);
            if(bay.under){
                if(!atlas.free(p+up*.04f,up,crouched+.075f,.373f))return false;
                auto support=atlas.segment(p+up*.081f,-up,.169f);
                if(!support||dot(support.normal,up)<.96f)return false;
            }else if(!atlas.free(p+up*(bay.lip+.062f),up,1.379f,.355f))return false;
        }
        auto touch=atlas.segment(foot+up*(bay.under?.581f:1.361f),bay.under?up:-up,1.213f);
        if(!touch||fabsf(dot(touch.point-foot,up)-bay.lip)>.073f)return false;
        copyTo(l);
        Step start{in,up,Move::Walk,{},{},0,steps[l].material};
        approach(start);
        V edge=f.p+up*bay.lip;
        append({away,up,bay.under?Move::Slide:Move::Vault,edge,side,width,
                bay.under?Kind::Gate:Kind::Vault});
        approach(steps[r]);
        copied=r+1;
        return true;
    }
    void refine(Path& result){
        int end=int(path.steps.size());
        if(!path.arrived||end<5)return;
        for(int i=1;i<end&&!atlas.stopped();i++){
            auto& step=path.steps[i];
            if(step.move!=Move::Walk||step.material==Kind::Stair)continue;
            for(auto& [id,parcel]:atlas.around(step.p)){
                bool used=false;
                for(auto& cut:parcel->shortcuts)if(crossAt(i,cut)){used=true;break;}
                if(used){i=copied-1;break;}
            }
        }
        if(copied&&!atlas.stopped()){
            copyTo(end-1);
            result.steps=std::move(out.steps);
            result.rides=std::move(out.rides);
            result.length=out.length;
        }
    }
};
} // namespace gs::routes
