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
            // Find the mouths of the detour. A ramp can start just before
            // the ideal run-up and a bend can carry on past the opening.
            // Prefer a straight line over an extra metre of approach.
            int mouth=-1;
            float best=1.e6f;
            for(int j=0;j<26;j++,index+=sign){
                if(index<copied||index>=int(steps.size()))break;
                const auto& step=steps[index];
                V q=step.p-f.p;
                float level=fabsf(dot(q,up)),offset=fabsf(dot(q,side)),gap=sign*dot(q,dir);
                if(step.move!=Move::Walk||step.material==Kind::Stair||level>.187f||
                   offset>7.483f||gap>15.417f)break;
                if(gap<6.72f)continue;
                bool opening=bay.passage==Shortcut::Gap;
                if(!bay.platform){
                    if(gap<(opening?7.27f:7.8f)||offset>(opening?4.19f:3.34f))continue;
                    float cost=offset+.234f*fabsf(gap-10.25f)+level*5.2f;
                    if(cost<best){mouth=index;best=cost;}
                    continue;
                }
                bool corner=false;
                if(gap>7.46f&&index>0&&index+1<int(steps.size())){
                    V delta=steps[index+sign].p-step.p;
                    corner=fabsf(dot(delta,dir))<.19f*len(delta)&&fabsf(dot(delta,side))>.18f;
                }
                bool end=!index||index+1==int(steps.size());
                if((gap>10.2f||corner||end)&&offset<(end?3.716f:2.754f))return true;
            }
            if(mouth<0)return false;
            index=mouth;
            return true;
        };
        if(!flank(l,-1)||!flank(r,1))return false;
        float width=.5f*bay.width;
        float bias=dot((steps[l].p+steps[r].p)*.5f-f.p,side);
        float margin=std::max(0.f,width-.776f);
        V foot=f.p+side*std::clamp(bias,-margin,margin);
        bool gap=bay.passage==Shortcut::Gap,under=bay.passage==Shortcut::Shutter;
        float lip=.5f*bay.depth;
        V in=foot-dir*(gap?lip+.918f:3.656f);
        V away=foot+dir*(gap?5.47f:4.289f);
        // An almost parallel path can be in a different corridor. Never
        // connect across rails, through a shopfront or over a drop.
        float before=len(in-steps[l].p),after=len(away-steps[r].p);
        float old=0;
        for(int k=l+1;k<=r;k++)old+=len(steps[k].p-steps[k-1].p);
        if(before+after+len(in-away)>old+.624f||
           !clear(steps[l].p,in,up)||!clear(away,steps[r].p,up))return false;
        float reach=lip+.527f;
        if(!clear(in,foot-dir*reach,up)||!clear(away,foot+dir*reach,up))return false;
        Step exit{away,up,Move::Walk,f.p+up*bay.lip,side,width,steps[r].material};
        if(gap){
            // Keep a running approach and allow the whole jump to clear
            // the loading well, even if a turn hugs the public footbridge.
            if(lip>2.94f||before<3.06f||after<1.42f||
               dot(dir,norm(in-steps[l].p))<.839f||dot(dir,norm(steps[r].p-away))<.622f)return false;
            for(int k=0;k<=16;k++){
                float t=float(k)/16;
                V p=lerp(in,away,t)+up*(.074f+4*t*(1.f-t)*1.366f);
                if(!atlas.free(p,up,height,.438f))return false;
            }
            exit.move=Move::Jump;
            exit.edge=f.p-dir*lip;
        }else{
            for(int k=-5;k<=5;k++){
                V p=foot+dir*(reach*k/5.f);
                if(under){
                    if(!atlas.free(p+up*.04f,up,crouched+.075f,.373f))return false;
                    auto support=atlas.segment(p+up*.081f,-up,.169f);
                    if(!support||dot(support.normal,up)<.96f)return false;
                }else if(!atlas.free(p+up*(bay.lip+.062f),up,1.379f,.355f))return false;
            }
            auto touch=atlas.segment(foot+up*(under?.581f:1.361f),under?up:-up,1.213f);
            if(!touch||fabsf(dot(touch.point-foot,up)-bay.lip)>.073f)return false;
            exit.move=under?Move::Slide:Move::Vault;
            exit.material=under?Kind::Gate:Kind::Vault;
        }
        copyTo(l);
        Step start{in,up,Move::Walk,{},{},0,steps[l].material};
        approach(start);
        append(exit);
        approach(steps[r]);
        copied=r+1;
        return true;
    }
    bool descend(int i,const StairRail& rail){
        // Only replace a complete downhill flight. Someone going across
        // the bridge, up the stairs, or turning off at a landing keeps
        // the original walking line.
        const auto& line=rail.crown;
        const auto& steps=path.steps;
        // The staircase has one local vertical, even where the
        // street's gravity is easing towards the next district.
        V up=norm(line.front()-rail.foot);
        if(dot(steps[i].up,up)<.962f)return false;
        V into=norm(reject(line[1]-line[0],up));
        V out=norm(reject(line.back()-line[line.size()-2],up));
        V gap=rail.foot-steps[i].p;
        if(len2(gap)>sq(1.913f)||fabsf(dot(gap,up))>.18f||
           dot(gap,into)>1.319f||dot(gap,into)<-.69f)return false;
        int l=i,r=i;
        // A narrow switchback gives the rider a shorter straight run.
        // Only shorten the entry on a steep, continuous downhill rail.
        bool steep=dot(line.front()-line.back(),up)>.38f*len(line.front()-line.back());
        for(;l>=copied;--l){
            V approach=rail.foot-steps[l].p;
            if(steps[l].move!=Move::Walk||fabsf(dot(approach,up))>.175f)return false;
            if(dot(approach,into)>(steep?2.748f:4.62f)||
               (l==0&&copied==0&&dot(approach,into)>3.24f))break;
        }
        if(l<copied||dot(norm(rail.foot-steps[l].p),into)<.927f)return false;
        for(;r<int(steps.size());r++){
            const Step& step=steps[r];
            if(step.move!=Move::Walk||r-i>56)return false;
            V delta=step.p-rail.street;
            if(len2(delta)<sq(2.58f)&&fabsf(dot(delta,up))<.18f&&
               dot(delta,out)>=-.198f&&step.material!=Kind::Stair)break;
        }
        if(r+2>=int(steps.size())||dot(steps[r+2].p-rail.street,out)<-.62f)return false;
        V enter=rail.foot-into*(steep?2.423f:3.186f);
        if(!clear(steps[l].p,enter,up)||!clear(enter,rail.foot-into*.587f,up))return false;
        for(size_t j=1;j<line.size();++j){
            V from=line[j-1],to=line[j];
            int n=std::max(1,int(ceilf(len(to-from)/.738f)));
            for(int k=0;k<n;k++){
                V p=lerp(from,to,float(k)/n);
                if(!atlas.free(p+up*.139f,up,crouched+.165f,.399f))return false;
            }
        }
        copyTo(l);
        approach({enter,up,Move::Walk,{},{},0,steps[l].material});
        for(size_t j=1;j<line.size();++j){
            V span=line[j]-line[j-1];
            append({line[j],up,Move::Rail,line[j-1],norm(span),len(span),Kind::Rail});
        }
        append(steps[r]);
        copied=r+1;
        return true;
    }
    void landings(Path& line){
        // A search point marks the first standable patch, sometimes
        // only a toe's width from the ledge. Look for room to absorb
        // the drop and step out, with the whole arc still clear.
        for(size_t i=1;i+1<line.steps.size()&&!atlas.stopped();i++){
            auto& spot=line.steps[i];
            const auto& from=line.steps[i-1];
            const auto& next=line.steps[i+1];
            if(spot.move!=Move::Drop||next.move!=Move::Walk||
               spot.material==Kind::Stair||next.material==Kind::Stair)continue;
            V up=spot.up,depart=next.p-spot.p;
            if(dot(from.p-spot.p,up)<1.43f||fabsf(dot(depart,up))>.112f||len2(depart)<sq(.77f))continue;
            V ahead=norm(reject(spot.p-from.p,up)),side=cross(ahead,up);
            auto room=[&](V p){
                if(!atlas.free(p+up*.032f,up,height,.395f))return false;
                for(int j=0;j<8;j++){
                    V sample=p+(ahead*cosf(j*pi*.25f)+side*sinf(j*pi*.25f))*.589f;
                    auto foot=atlas.segment(sample+up*.166f,-up,.323f);
                    if(!foot||dot(foot.normal,up)<.939f)return false;
                }
                return true;
            };
            if(room(spot.p))continue;
            Search sweep(atlas);
            for(V d:{depart*.67f,ahead*.546f}){
                V target=spot.p+d;
                if(len2(d)>sq(1.12f)||!room(target)||!clear(target,next.p,up))continue;
                Step test=spot;
                if(!sweep.jump(from.p,target,up,test)||test.move!=Move::Drop)continue;
                line.length+=len(from.p-target)+len(next.p-target)-len(from.p-spot.p)-len(depart);
                test.p=target;spot=test;
                break;
            }
        }
    }
    void exits(Path& line){
        for(size_t i=1;i<line.steps.size();i++){
            auto& step=line.steps[i];
            if(step.move!=Move::Drop)continue;
            auto& prev=line.steps[i-1];
            V up=prev.up;
            float heightLoss=dot(prev.p-step.p,up);
            if(prev.move!=Move::Walk||heightLoss<1.43f||dot(up,step.up)<.997f)continue;
            V span=reject(step.p-prev.p,up);
            float range=len(span);
            V dir=norm(span);
            // Find the last supported footprint. The falling arc starts
            // here, not where the search took its last stride.
            float floor=0;
            for(float s=.08f;s<range;s+=.08f){
                auto hit=atlas.segment(prev.p+dir*s+up*.114f,-up,.239f);
                if(!hit||dot(hit.normal,up)<.954f)break;
                floor=s;
            }
            float pace=(range-floor-.123f)/sqrtf(heightLoss/12.4f);
            if(pace<3.7f||pace>9.72f)continue;
            V lip=prev.p+dir*floor;
            if(!clear(prev.p,lip,up))continue;
            bool open=true;
            // Check the continuous lower arc against protruding beams,
            // rails and the lip of the receiving floor.
            for(int j=0;j<=28&&open;j++){
                float t=j/28.f;
                V foot=lerp(lip,step.p,t)+up*(heightLoss*t*(1-t)+.057f);
                open=atlas.free(foot,up,height,.392f);
            }
            if(open){
                step.runOff=pace;
                step.edge=lip;
            }
        }
    }
    void refine(Path& result){
        int end=int(path.steps.size());
        if(!path.arrived)return;
        landings(result);
        exits(result);
        if(end<5)return;
        for(int i=1;i<end&&!atlas.stopped();i++){
            auto& step=path.steps[i];
            if(step.move!=Move::Walk||step.material==Kind::Stair)continue;
            for(auto& [id,parcel]:atlas.around(step.p)){
                bool used=false;
                for(auto& rail:parcel->handrails)if(descend(i,rail)){used=true;break;}
                if(!used)for(auto& cut:parcel->shortcuts)if(crossAt(i,cut)){used=true;break;}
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
