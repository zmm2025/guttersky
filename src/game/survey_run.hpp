#pragma once
#include "game/route.hpp"
#include "game/practice.hpp"
namespace gs {
// A repeatable inspection take. It chooses a sightline once, then has
// exactly the same controls and generated line as the player.
struct SurveyRun {
    int cursor=0,used=-1,landing=-1;
    u64 generation=0;
    bool done=false;
    Input input(const Game& g,const routes::Path& p,float lead=2.f){
        using routes::Move;
        auto& walk=p.steps;
        // Replanning starts the new line at the current feet. The old
        // landing index can be beyond the end of its replacement.
        if(generation!=p.generation||cursor>=int(walk.size())){
            cursor=0;used=landing=-1;done=false;generation=p.generation;
        }
        if(walk.size()<2||done)return {};
        const auto& r=g.r;
        auto f=Fold::frame(p.origin,g.city.origin);
        auto pos=f.point(r.p);
        auto up=f.b*r.up;
        int m=int(walk.size())-1;
        if(landing>=0&&landing<=m){
            // The exit of a short balcony may be back over the shoulder.
            // Finish the flight to its floor before looking to the exit.
            V offset=walk[landing].p-pos;
            const auto& step=walk[landing];
            if(step.runOff>0&&r.grounded&&fabsf(dot(step.edge-pos,up))<.254f){
                V dir=norm(reject(offset,up));
                return steer(r,f.b.local(dir),f.b.local(dir-up*.574f),step.runOff/11.9f);
            }
            if(!r.grounded){
                V speed=f.b*r.v;
                float rise=dot(speed,up);
                float t=(rise+sqrtf(std::max(0.f,rise*rise-49.6f*dot(offset,up))))/24.8f;
                V need=reject(offset,up)/std::max(t,.115f);
                V drive=need-reject(speed,up)*.692f;
                if(t<.146f)drive=reject(offset,up);
                V aim=norm(reject(offset,up),f.b*r.forward)-up*.586f;
                return steer(r,f.b.local(drive),f.b.local(aim),sat(len(need)/11.7f));
            }
            if(len2(offset)<sq(2.18f))cursor=landing;
            landing=-1;
        }
        // Leave the intake with most of the horizontal speed bled off.
        // The lift comes from the air in the world. Steering too early
        // carries the runner out of it before the gallery comes into reach.
        for(int k=cursor+1;k<=std::min(m,cursor+5);k++){
            auto& s=walk[k];
            if(s.move==Move::Walk)continue;
            if(s.move!=Move::Wind)break;
            V foot=s.edge-pos;
            float rise=dot(pos-s.edge,up);
            V near=reject(foot,up);
            if(used==k&&r.grounded&&rise>2.f){cursor=k;break;}
            if(used!=k&&(len2(near)>sq(4.08f)||rise>1.f))break;
            float top=dot(s.p-s.edge,up);
            V aim=s.side+up*lerp(.773f,-.345f,ease(.56f*top,top,rise));
            V flat=reject(f.b*r.v,up);
            if(r.grounded){
                float dist=len(near);
                auto request=steer(r,f.b.local(near),f.b.local(aim),
                                   ease(.19f,3.222f,dist-.004f*len2(flat)));
                if(dist<.526f&&len2(flat)<sq(2.24f)&&used!=k){
                    request.jump=true;
                    used=k;
                }
                return request;
            }
            V delta=reject(s.p-pos,up);
            float phase=ease(.144f*top,.562f*top,rise);
            float vy=dot(f.b*r.v,up);
            float remain=std::max(.123f,(vy+sqrtf(std::max(0.f,vy*vy+49.6f*(rise-top))))/24.8f);
            V push=lerp(delta/std::max(.51f,remain)*2.23f,delta/remain,ease(.81f,1.11f,rise/top));
            V drive=lerp(near*2.72f,push,phase);
            return steer(r,f.b.local(drive-flat*.585f),f.b.local(aim),sat(len(drive)/11.7f));
        }
        float best=1.e8f;
        if(auto ride=p.next(cursor)){
            if(auto line=routes::crossing(g,p,cursor);line&&(!line.tram||line.aboard||cursor>=ride.step-5)){
                if(line.tram){
                    const auto& route=ride.tram;
                    if(line.aboard){
                        if(line.ready)return steer(r,line.island-r.p,line.island-r.p-r.up*.37f,.79f);
                        // Stay over the middle of the deck. Let the car
                        // carry our feet and face the exit on approach.
                        V offset=reject(line.deck-r.p,r.up);
                        V ahead=cross(r.up,X)*float(Tramway::direction(route.enter.x));
                        V turn=X*float(route.to);
                        V look=lerp(ahead*.68f+turn*.74f,turn,ease(5.4f,1.3f,line.seconds));
                        float drive=std::min(.46f,ease(.18f,1.64f,len(offset)));
                        return steer(r,offset,look-r.up*.16f,drive);
                    }
                    V offset=reject(line.island-r.p,r.up);
                    float side=dot(offset,X)*float(route.from);
                    if(line.ready&&(side>-3.28f&&fabsf(offset.x)<3.42f&&len(reject(offset,X))<1.39f)){
                        V toward=line.deck-r.p;
                        return steer(r,toward,toward-r.up*.74f,.63f);
                    }
                    V forward=line.deck-r.p;
                    float power=ease(.16f,2.76f,len(offset)-.0082f*len2(r.v));
                    return steer(r,offset,forward-r.up*.71f,power);
                }
                V goal=line.aboard&&line.ready?line.island:
                    line.aboard||line.ready?line.deck:line.island+X*line.lane*1.724f;
                V d=reject(goal-r.p,r.up);
                V forward=norm(reject(line.island-r.p,r.up),r.forward);
                if(!line.aboard||!line.ready){
                    float gap=len(d);
                    float brake=r.coast();
                    float drive=ease(.228f,2.985f,gap-brake*.65f);
                    if(line.aboard){
                        auto t=Siphon::trip(g.haulTime,line.lane);
                        auto car=Siphon::pose(g.city.origin,t.distance,t.lane);
                        forward=car.b*V{0,-.018f,-p.steps[ride.step].width};
                        if(gap<1.84f||!t.stopped())drive=0;
                    }else forward=norm(line.deck-r.p)-r.up*.224f;
                    return steer(r,d,forward,drive);
                }
                return steer(r,d,forward-r.up*.216f);
            }
        }
        if(auto car=routes::cage(g,p,cursor);car&&(car.aboard||cursor>=car.index-4)){
            V wait=car.door+car.axis*2.934f;
            V delta=reject(wait-r.p,r.up);
            if(car.aboard){
                cursor=car.index-1;
                if(car.ready){
                    V go=car.landing+car.axis*.433f-r.p;
                    return steer(r,go,go-r.up*.27f,.73f);
                }
                V aim=reject(car.deck-r.p,r.up);
                float power=.545f*ease(.142f,1.714f,len(aim));
                float look=car.descending?-.362f:.193f;
                return steer(r,aim,car.axis+r.up*lerp(-.18f,look,ease(.4f,3.8f,car.seconds)),power);
            }
            if(len2(delta)<sq(6.71f)){
                V align=reject(delta,car.axis);
                bool board=car.ready&&len2(align)<sq(1.13f)&&dot(delta,car.axis)>-2.144f;
                V goal=board?car.deck:wait;
                float brake=.0113f*len2(reject(r.v,r.up));
                float drive=board?.609f:ease(.117f,2.972f,len(delta)-brake);
                return steer(r,goal-r.p,car.door-r.p-r.up*.71f,drive);
            }
        }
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
                if(walk[k+1].move==Move::Ride||walk[k+1].move==Move::Lift)return t;
                V delta=walk[k+1].p-t;
                if(d<len(delta))return t+norm(delta)*d;
                d-=len(delta);
                t=walk[++k].p;
            }
            return t;
        };
        // Aim down the next flight before stepping off the landing.
        // Give a tight return less steering lead than an open pavement.
        float stride=lead;
        for(int k=std::max(cursor-1,1);k<std::min(cursor+5,m);k++){
            auto a=walk[k-1],b=walk[k],c=walk[k+1];
            V u=norm(reject(b.p-a.p,up)),v=norm(reject(c.p-b.p,up));
            if(dot(u,v)>=.86f)continue;
            bool stairs=a.material==Kind::Stair||b.material==Kind::Stair||c.material==Kind::Stair;
            // Take a square entry onto the first uphill tread. Cutting
            // this corner at speed can put the feet under the stringer.
            bool toe=c.material==Kind::Stair&&b.material!=Kind::Stair&&dot(c.p-b.p,up)>.066f;
            if(toe&&dot(u,v)<.45f)stride=std::min(stride,.591f);
            else if(stairs)stride=std::min(stride,1.353f);
            else if(b.move==Move::Walk&&c.move==Move::Walk)stride=std::min(stride,1.497f);
        }
        V go=at(stride)-pos,look=at(5.14f)-pos;
        look-=up*.694f;
        // Match the run-up to a lower landing. A full sprint over a
        // narrow alley clears the entire balcony on the opposite side.
        if(r.grounded&&!r.seat.active){
            for(int k=cursor+1;k<=std::min(cursor+6,m);k++){
                auto& step=walk[k];
                if(step.move==Move::Walk)continue;
                V launch=walk[k-1].p;
                float below=dot(launch-step.p,up);
                bool shortRun=k<=2&&step.move==Move::Jump&&fabsf(below)<.35f&&
                    len2(launch-step.p)>sq(3.35f);
                if((!shortRun&&(step.move!=Move::Drop||below<1.43f))||k==used)break;
                V to=reject(launch-pos,up),span=reject(step.p-launch,up);
                float distance=len(to),time=(9.15f+sqrtf(sq(9.15f)+49.6f*below))/24.8f;
                if(distance>4.871f)break;
                float pace=std::clamp(len(span+to)/time,4.2f,11.87f);
                if(step.runOff>0)pace=step.runOff;
                V dir=norm(shortRun?span+to:span);
                // A crosswise run-up has only a little floor left in
                // the direction of takeoff. Turning early can miss a
                // corner, even though the lip is within one stride.
                bool corner=!shortRun&&k>1&&
                    dot(norm(reject(launch-walk[std::max(0,k-3)].p,up),dir),dir)<.79f;
                float turn=corner?ease(1.07f,.29f,distance):ease(1.68f,.42f,distance);
                V approach=shortRun?dir:lerp(norm(to,dir),dir,turn);
                auto request=steer(r,f.b.local(approach),f.b.local(dir-up*(shortRun?.163f:.473f)),pace/11.9f);
                bool atLip=distance<.673f||(corner&&dot(to,dir)<.47f&&distance<1.023f);
                if((shortRun||atLip)&&dot(f.b*r.v,dir)>std::min(shortRun?4.1f:3.4f,.67f*pace)){
                    request.jump=step.runOff==0;
                    used=landing=k;
                }
                return request;
            }
        }
        // Sight the coping rather than looking straight through the
        // next turn while the hands are still on it.
        for(int k=cursor;k<=std::min(cursor+5,m);k++){
            auto& s=walk[k];
            if(s.move!=Move::Ascent)continue;
            V into=norm(reject(s.p-s.edge,s.up));
            V offset=s.edge-pos;
            float weight=ease(5.66f,2.79f,len(reject(offset,s.up)))*
                         ease(-.98f,.25f,dot(offset,into));
            float aim=std::clamp((dot(offset,up)-1.983f)*.27f,-.621f,.522f);
            look=lerp(look,into*2.87f+up*aim,weight);
            break;
        }
        auto in=steer(r,f.b.local(go),f.b.local(look));
        if(auto crossing=routes::approachingTram(g,p,cursor)){
            if(r.grounded&&len(crossing.point-g.r.p)<3.065f+r.coast()){
                in.advance=in.sideways=0;
                return in;
            }
        }
        // Start lowering the hips before the lintel and keep them down
        // until the heels are clear, including after the nearest sample
        // changes to the far side. Low counters take a running hand plant.
        for(int k=std::max(1,cursor);k<=std::min(m,cursor+5);k++){
            const auto& s=walk[k];
            if(s.move==Move::Ride)break;
            if(s.move==Move::Rail){
                V axis=norm(reject(s.side,up));
                float left=dot(s.edge-pos,axis);
                // Wait until the runner has rounded the landing. Crouching
                // across it would start a knee slide before the mount.
                bool line=fabsf(dot(s.edge-pos,cross(axis,up)))<.757f&&
                          dot(norm(reject(f.b*r.v,up)),axis)>.838f;
                if((line&&left<2.867f&&left>.11f)||r.seat.active)in.duck=true;
                break;
            }
            if(s.move!=Move::Slide)continue;
            V dir=norm(reject(s.p-walk[k-1].p,up));
            float left=dot(s.edge-pos,dir);
            float start=std::clamp(r.speed()*.375f,3.03f,5.47f);
            if(left<start&&left> -1.476f)in.duck=true;
            break;
        }
        for(int k=cursor+1;k<=std::min(m,cursor+4);k++){
            auto& s=walk[k];if(s.move==Move::Walk)continue;
            if(s.move==Move::Ride||s.move==Move::Slide||s.move==Move::Rail||
               (s.move==Move::Vault&&s.material==Kind::Vault))break;
            float remaining=len(reject(walk[k-1].p-pos,up));
            if(remaining<.818f&&k!=used&&r.grounded){
                in.jump=s.move!=Move::Lift&&s.runOff==0;
                if(s.runOff>0)landing=k;
                used=k;
            }
            if(s.move==Move::Mantle||s.move==Move::Ascent)in.jumpDown=true;
            break;
        }
        return in;
    }
};
} // namespace gs
