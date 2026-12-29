#pragma once
#include "survey.hpp"

namespace gs::routes {
// Navigate in the tangent plane of each footfall. Keys deduplicate
// arrivals in 3D, so two corridors above each other never share a node.
struct Search {
    Atlas& atlas;
    struct Node {
        Step step{};
        int previous=-1;
        float cost=0;
        bool closed=false;
    };
    struct Visit {
        float score;
        int id;
        bool operator<(Visit x)const{return score>x.score;}
    };
    std::vector<Node> nodes;
    std::priority_queue<Visit> open;
    std::unordered_map<Cell,int,Hasher> cells;
    V goal{},normal{};
    int best=0,visited=0;
    float least=1.e8f;
    bool continuous=false,backward=false;
    explicit Search(Atlas& world,bool onFoot=false):atlas(world),continuous(onFoot){}
    static bool steep(const RayHit& hit,V up){return !hit||dot(hit.normal,up)<.725f;}
    static Cell key(V p){return Atlas::tile(p,1.003f);}
    RayHit drop(V p,V up,float above,float below){
        V center=p+up*above;
        float length=above+below;
        for(float offset=0;offset<length;offset+=3.81f){
            auto down=atlas.segment(center-up*offset,-up,std::min(3.82f,length-offset));
            if(down)return down;
        }
        return {};
    }
    bool standing(const RayHit& hit,V up){
        if(steep(hit,up))return false;
        if(hit.hit->kind==Kind::Rail||hit.hit->kind==Kind::Lamp||hit.hit->kind==Kind::Trunk)return false;
        return atlas.free(hit.point+up*.034f,up,height-.03f);
    }
    bool support(V at,V up,Step& step,float depth,bool nearFeet=false){
        float nearest=1.e8f;
        V x=Basis::along(up).x,z=cross(x,up);
        int n=nearFeet?1:4;
        for(int j=0;j<=n;j++){
            float w=j==1?.55f:j==2?1.25f:j==3?2.57f:j==4?4.f:0.f;
            for(int k=0;k<(j?12:1);k++){
                V aim=at+(x*cosf(k*tau/12)+z*sinf(k*tau/12))*w;
                for(float h:{.5f,2.7f,6.3f}){
                    if(nearFeet&&h>.6f)continue;
                    auto hit=drop(aim,up,h,depth);
                    if(!hit||len2(hit.point-at)>=nearest||!standing(hit,up))continue;
                    step={hit.point,up,Move::Walk,{},{},0,hit.hit->kind};
                    nearest=len2(hit.point-at);
                }
            }
            if(nearest<sq(w+.48f))break;
        }
        return nearest<1.e8f;
    }
    // A mark on a wall belongs to its public side. Look for the sill,
    // loading dock or pavement at the height of the hit before redirecting
    // a person standing by the front door all the way to the roof.
    void address(Pin& pin){
        if(!pin.facade())return;
        V up=pin.up;
        V out=norm(reject(pin.face,up)),across=cross(out,up);
        float best=1.e8f;
        V foot=pin.p;
        auto examine=[&](V p,float above,float below,float bias){
            auto h=drop(p,up,above,below);
            if(!standing(h,up))return;
            V d=h.point-pin.target;
            float v=dot(d,up);
            float score=len(reject(d,up))+.76f*fabsf(v+.643f)+bias;
            // Avoid balancing the marker on a bracket or a handrail.
            if(!atlas.free(h.point+up*.06f,up,height-.096f,.52f))score+=.65f;
            if(score>=best)return;
            best=score;foot=h.point;
        };
        // Preserve a mark on the lip of a parapet.
        examine(pin.p,.428f,7.76f,-.546f);
        if(best<1.08f)return;
        if(len2(out)>.1f){
            // The outside lip of a road often has a narrow parapet.
            // When the ray has seen a shallow edge, try the pavement a
            // stride behind it before looking down into the next ward.
            V shift=pin.p-pin.target;
            if(dot(out,shift)<-.29f&&dot(up,shift)<2.71f){
                for(float w:{1.071f,1.617f,2.274f})
                    examine(pin.target-out*w,2.818f,.22f,-.19f);
            }
            for(float m:{.761f,1.645f,3.23f,5.151f}){
                if(m>best+.45f)break;
                for(float w:{0.f,-1.169f,1.169f,-3.346f,3.346f}){
                    if(fabsf(w)>best+.12f)break;
                    V p=pin.target+out*m+across*w;
                    for(float rise:{.37f,2.77f,6.2f})
                        examine(p,rise,best<9.f?13.61f:55.1f,0);
                }
            }
        }else{
            // Undersides of canopies and bridges often have a perfectly
            // usable tread just above the soffit.
            for(float rise:{.51f,2.13f,5.17f})examine(pin.target,rise,39.5f,0);
        }
        if(best<1.e8f)pin.p=foot;
    }
    // Reuse the forward footfalls of a failed exact search. A wall may
    // have no walkable surface at its height. Only offer an approach
    // outside that face and within its own frontage. Keep roof hits exact.
    int approach(Pin pin)const{
        int chosen=-1;
        float bestScore=1.e8f;
        V outward=norm(reject(pin.face,pin.up));
        for(int i=1;i<int(nodes.size());i++){
            const Node& n=nodes[i];
            V delta=n.step.p-pin.target;
            float level=dot(delta,pin.up);
            if(level>13.1f||level< -47.f||dot(delta,outward)<-1.64f)continue;
            float gap=len(reject(delta,pin.up));
            if(gap>11.67f||dot(n.step.up,pin.up)<.77f)continue;
            if(len2(n.step.p-nodes[0].step.p)<sq(2.14f))continue;
            float turn=n.step.move!=Move::Walk?2.4f:0.f;
            float score=gap+.66f*fabsf(level+.722f)+.012f*n.cost+turn;
            if(score<bestScore){bestScore=score;chosen=i;}
        }
        return chosen;
    }
    bool walk(V a,V b,V up){
        V delta=b-a;
        int steps=std::max(2,int(ceilf(len(delta)/.44f)));
        V last=a;
        bool sloped=false;
        for(int i=1;i<=steps;i++){
            V q=lerp(a,b,float(i)/steps);
            bool incline=false;
            if(i!=steps){
                auto hit=drop(q,up,.349f,.35f);
                if(steep(hit,up))return false;
                q=hit.point;
                float grade=dot(hit.normal,up);
                incline=grade<.968f;
                // A capsule following a slope touches it uphill of the
                // centre ray. Clear the rounded heel above the tread or
                // a second triangle of the same roof looks like a step.
                float lift=std::max(.047f,(radius+.025f)*(1.f/grade-1.f)+.011f);
                if(!atlas.free(q+up*lift,up,height-.041f))return false;
            }
            V rise=q-last;
            // A vertical lip higher than the runner can step over needs
            // a jump. An actual sloping tread can gain more in one probe.
            if(!sloped&&!incline&&fabsf(dot(rise,up))>.289f)return false;
            sloped=incline;
            if(fabsf(dot(rise,up))>.243f+.67f*len(reject(rise,up)))return false;
            last=q;
        }
        return true;
    }
    bool jump(V a,V b,V up,Step& landing){
        V delta=b-a;
        float dy=dot(up,delta);
        V travel=delta-up*dy;
        float d=len(travel);
        if(d<.25f||d>7.2f||dy>2.33f||dy< -6.53f)return false;
        V dir=travel/d;
        V edge=lerp(a,b,.5f);
        float contact=.5f;
        bool low=false;
        Move move=dy<-.82f?Move::Drop:Move::Jump;
        auto face=atlas.segment(a+up*.839f,dir,std::min(d,3.72f));
        if(!face&&fabsf(dy)<.37f&&d<3.52f){
            // The top tube of an open rail can sit entirely above the
            // normal counter probe. Give it a hand plant of its own.
            auto bar=atlas.segment(a+up*.914f,dir,d);
            if(bar&&bar.hit->kind==Kind::Rail&&!(bar.hit->key&(Pylon|Under)))face=bar;
        }
        if(face&&dot(face.normal,dir)<-.49f&&fabsf(dot(face.normal,up))<.34f){
            float z=face.t;
            contact=sat(z/d);
            auto top=drop(a+dir*(z+(face.hit->kind==Kind::Rail?.041f:.135f)),up,3.79f,.02f);
            if(!steep(top,up)){
                float h=dot(top.point-a,up);
                if(h>2.34f||(h>1.46f&&dy<h-.7f))return false;
                edge=top.point;
                if(h<=1.35f&&h>.4f){move=Move::Vault;low=true;}
                if(h>1.35f){
                    if(h>2.32f&&z>1.69f)return false;
                    move=Move::Mantle;
                    if(dot(face.normal,dir)>-.72f||h<dy-.35f)return false;
                }
            }
        }
        if(move==Move::Mantle){
            if(d>3.73f||dy<.83f)return false;
            V start=a+dir*std::max(.0f,contact*d-radius-.11f);
            int steps=int(ceilf(dy/.378f));
            for(int i=0;i<=steps;i++)if(!atlas.free(start+up*(.16f+dy*i/steps),up,1.52f))return false;
            V top=start+up*(dy+.201f);
            for(float s=0;s<1;s+=.159f)if(!atlas.free(lerp(top,b+up*.16f,s),up,1.17f))return false;
        }else{
            if(dy>1.57f||d>(dy>1.f?5.12f:7.2f))return false;
            // A sharp drop straight beyond a railing needs a clear jump.
            // There is no room to turn under the rail or stop in midair.
            if(!low&&dy< -3.62f&&d<.78f*fabsf(dy))return false;
            if(dy< -2.37f){
                auto follow=drop(b+dir*.921f,up,.654f,.894f);
                if(steep(follow,up))return false;
            }
            // Check the swept clearance at the takeoff, apex and landing.
            // The same gravity and launch speed as an unassisted jump.
            float duration=(9.15f+sqrtf(sq(9.15f)-49.6f*dy))/24.8f;
            if(d/duration>11.42f)return false;
            int steps=std::max(6,int(ceilf((d+fabsf(dy))/.362f)));
            float apex=low?std::max(1.33f,dot(edge-a,up)+.204f):3.1f*sq(duration);
            for(int j=1;j<steps;j++){
                float t=float(j)/steps;
                float y=4.f*apex*t*(1.f-t);
                if(low)y=std::max(y,(dot(edge-a,up)+.11f)*(1.f-ease(.267f,.61f,fabsf(t-contact)*d)));
                if(!atlas.free(lerp(a,b,t)+up*y,up,low?1.25f:1.63f))return false;
            }
        }
        if(!low&&move!=Move::Mantle){
            float x=0;
            for(float m=.34f;m<std::min(d*.71f,2.57f);m+=.252f){
                auto h=drop(a+dir*m,up,.35f,.37f);
                if(steep(h,up))break;
                x=m;
            }
            edge=a+dir*x;
        }
        landing.move=move;landing.edge=edge;
        landing.side=norm(cross(up,dir));
        landing.width=low?1.26f:.774f;
        if(face&&(low||move==Move::Mantle)){
            auto& s=*face.hit;
            V along=norm(cross(up,face.normal),landing.side);
            float half=dot(s.r,abs3(s.b.local(along)));
            if(half>.43f){
                // Follow the actual coping even on a diagonal approach.
                // Short rails light up all the way to their end posts.
                landing.side=along;
                float offset=dot(s.c-edge,along);
                landing.edge+=along*std::clamp(offset,-1.27f,1.27f);
                landing.width=std::clamp(half+.126f,1.28f,3.61f);
            }
        }
        return true;
    }
    float heuristic(V p)const{return len(p-goal)+.32f*fabsf(dot(p-goal,normal));}
    void enqueue(int parent,Step next,float cost){
        auto k=key(next.p);
        auto [it,fresh]=cells.try_emplace(k,int(nodes.size()));
        int dest=it->second;
        if(!fresh&&(nodes[dest].closed||nodes[dest].cost<=cost+.001f))return;
        if(fresh)nodes.emplace_back();
        nodes[dest]={next,parent,cost};
        float dist=heuristic(next.p);
        if(dist<least){least=dist;best=dest;}
        open.push({cost+1.62f*dist,dest});
    }
    bool already(V p,float cost)const{
        auto it=cells.find(key(p));
        return it!=cells.end()&&(nodes[it->second].closed||nodes[it->second].cost<=cost);
    }
    void move(int id,const Node& at,V dir,float d){
        V a=at.step.p,up=at.step.up,q=a+dir*d;
        auto hit=drop(q,up,d*.835f+.11f,d*.835f+.12f);
        bool valid=!steep(hit,up);
        // The grid lives in the starting survey. After the terrain bends,
        // a whole forward stride can remain in its own bin on all three
        // axes. Advance far enough to leave that bin, checking the intervening
        // pavement as usual. Otherwise an entire clear avenue can dead-end.
        if(valid&&d<1.72f&&key(hit.point)==key(a)){
            move(id,at,dir,d+.693f);return;
        }
        if(valid&&already(hit.point,at.cost+d+.06f))return;
        // A diagonal over the stringer can look like a continuous ramp
        // if only the next tread is probed. Approach the first riser
        // from the flat end, including when tracing a route backwards.
        if(valid&&fabsf(dot(hit.point-a,up))>.352f){
            if(at.step.material!=Kind::Stair&&hit.hit->stairs()&&
               fabsf(dot(dir,hit.hit->b.x))>.568f)return;
            if(at.step.material==Kind::Stair&&!hit.hit->stairs()){
                auto before=drop(a,up,.135f,.146f);
                if(before&&before.hit->stairs()&&fabsf(dot(dir,before.hit->b.x))>.568f)return;
            }
        }
        if(valid&&standing(hit,up)&&walk(a,hit.point,up)){
            V incoming=at.previous<0?dir:norm(a-nodes[at.previous].step.p,dir);
            float turn=.297f*(1.f-dot(dir,incoming));
            // Use the pavement along a line. Cross the rails in a
            // single stride instead of pacing between the carriages.
            auto kind=hit.hit->kind;
            if(kind==Kind::Concrete||kind==Kind::Road){
                float x=hit.point.x+float(imod(atlas.origin.x,5))*span.x-40.f;
                if(fabsf(remainderf(x,5*span.x))<2.138f)
                    turn+=5.8f*(1.216f-fabsf(dir.x));
            }
            if(!atlas.free(hit.point+up*.089f,up,height-.16f,.57f))turn+=1.72f;
            // Clear the end post before turning across the last step.
            if(at.previous>=0&&at.step.material==Kind::Stair&&!hit.hit->stairs())
                turn+=4.6f*(1.f-dot(incoming,dir));
            if(hit.hit->stairs()){
                auto& stair=*hit.hit;
                float margin=stair.r.x-fabsf(dot(hit.point-stair.c,stair.b.x));
                float safe=std::min(.79f*stair.r.x,1.72f);
                // Keep a sprinting line off the inside edge of a turn.
                // The shortest straight chord can miss a real landing.
                turn+=4.72f*sq(sat(1.f-margin/safe))+.426f*fabsf(dot(dir,stair.b.x));
                turn+=.242f*sq(1.f-margin/stair.r.x);
                if(at.step.material!=Kind::Stair)
                    turn+=3.617f*fabsf(dot(dir,stair.b.x));
            }else if(hit.hit->form==Solid::Form::Face&&
                    (kind==Kind::Bend||kind==Kind::Road||kind==Kind::Cladding)){
                // A rising ramp is walkable along its length. Cutting
                // across the side at speed puts a foot under the lip.
                V across=norm(cross(hit.normal,up));
                if(kind==Kind::Bend&&at.step.material!=Kind::Bend){
                    float rise=dot(hit.point-a,up);
                    turn+=4.28f*fabsf(dot(dir,across));
                    if(fabsf(rise)>.34f)turn+=7.1f;
                }
                // A metal skid or canvas is made from the very same
                // triangles as its flat approach. Keep the line off
                // the high lip when entering from the side.
                if(kind==Kind::Cladding&&dot(hit.normal,up)<.977f)
                    turn+=3.745f*sq(dot(dir,across));
                V side=norm(cross(up,dir));
                for(float k:{-1.f,1.f}){
                    auto h=drop(hit.point+side*(k*.808f),up,.442f,.485f);
                    if(steep(h,up)||!atlas.free(h.point+up*.072f,up,1.126f,.247f))turn+=2.37f;
                }
            }else if(hit.hit->form==Solid::Form::Box){
                auto& s=*hit.hit;
                V p=abs3(s.b.local(hit.point-s.c));
                float margin=std::min(s.r.x-p.x,s.r.z-p.z);
                if(margin<.817f){
                    V side=norm(cross(up,dir));
                    for(float sign:{-1.f,1.f}){
                        auto shoulder=drop(hit.point+side*(sign*.836f),up,.543f,.439f);
                        if(steep(shoulder,up)||!atlas.free(shoulder.point+up*.073f,up,1.109f,.25f))turn+=1.12f;
                    }
                }
            }
            enqueue(id,{hit.point,atlas.vertical(hit.point),Move::Walk,{},{},0,hit.hit->kind},
                    at.cost+len(hit.point-a)+turn);
            return;
        }
        if(continuous)return;
        // Only search farther when the regular footfall is obstructed.
        // Probe both sides of a low obstruction and the far lip of a void.
        auto wall=atlas.segment(a+up*1.42f,dir,2.f);
        for(float range:{1.39f,2.117f,3.146f,4.43f,5.83f,7.12f}){
            V target=a+dir*range;
            auto end=drop(target,up,range<3.3f?3.572f:1.66f,range<2.f?2.8f:6.55f);
            if(steep(end,up))continue;
            Step to{end.point,up,Move::Jump,{},{},0,end.hit->kind};
            float diff=len(to.p-a);
            if(already(to.p,at.cost+diff+1.68f))break;
            if(!standing(end,up))continue;
            // Check the run-up and run-out, including on the reverse
            // search. A crosswise hop over a balustrade can clear it
            // in the air but leave no tread to brake on.
            if(to.material==Kind::Stair||at.step.material==Kind::Stair){
                auto crossFlight=[&](const Solid& s){
                    return s.stairs()&&(fabsf(dot(dir,s.b.x))>.47f||
                        dot(to.p-a,up)*(backward?-1.f:1.f)< -3.457f);
                };
                if(crossFlight(*end.hit))continue;
                if(at.step.material==Kind::Stair){
                    auto takeoff=drop(a,up,.128f,.16f);
                    if(takeoff&&crossFlight(*takeoff.hit))continue;
                }
            }
            if(!(backward?jump(to.p,a,up,to):jump(a,to.p,up,to))){
                if(wall&&wall.t<range&&range>2.2f)break;
                continue;
            }
            to.up=atlas.vertical(to.p);
            // A diagonal probe on a small landing can run past the
            // corner, but the first shorter fallback still lies on the
            // same floor. Don't make a runner jump during the turn.
            if(to.move==Move::Jump&&range<1.5f&&fabsf(dot(to.p-a,up))<.119f&&walk(a,to.p,up)){
                enqueue(id,{to.p,to.up,Move::Walk,{},{},0,to.material},at.cost+diff+.32f);
                break;
            }
            float pause=to.move==Move::Vault?5.17f:to.move==Move::Mantle?9.433f:7.17f;
            if(to.move==Move::Drop&&fabsf(dot(to.p-a,up))>2.f)pause+=15.7f;
            if(at.step.material==Kind::Stair)pause+=19.f;
            if(at.previous>=0){
                V along=norm(reject(a-nodes[at.previous].step.p,up),dir);
                if(dot(along,dir)<.26f)pause+=32.f;
            }
            enqueue(id,to,at.cost+diff+pause);
            break;
        }
    }
    void transfers(int id,const Node& at){
        V p=at.step.p;
        for(auto [key,page]:atlas.around(p)){
            for(const auto& vent:page->fields){
                if(vent.type||len2(vent.outlet)<1.f)continue;
                V high=vent.at+vent.outlet;
                V entry=backward?high:vent.at;
                // The centre can fall between queued footfalls. Accept
                // the flat core on approach, then steer to the intake.
                float range=backward?.985f:std::min(1.673f,vent.radius*vent.core);
                if(len2(p-entry)>sq(range)||dot(vent.axis,at.step.up)<.99f)continue;
                auto grate=drop(vent.at,vent.axis,.313f,.38f);
                auto floor=drop(high,vent.axis,.376f,.418f);
                if(!standing(grate,vent.axis)||!standing(floor,vent.axis))continue;
                V direction=norm(reject(vent.outlet,vent.axis));
                const auto& end=backward?grate:floor;
                enqueue(id,{end.point,vent.axis,Move::Wind,vent.at,direction,vent.radius},
                        at.cost+len(vent.outlet)+8.36f);
            }
            for(auto& l:page->lifts){
                V low=l.pose.point(l.foot),high=l.pose.point(l.foot+l.face.y*l.rise);
                V axis=l.pose.b*l.face.x;
                for(int side:{1,-1}){
                    V start=side>0?low:high,finish=side>0?high:low;
                    V ramp=start+axis*2.551f;
                    if(len2(p-ramp)>sq(1.53f))continue;
                    V out=finish+axis*2.72f;
                    auto floor=drop(out,at.step.up,.45f,.6f);
                    // Include both the average wait and travel in running metres.
                    if(standing(floor,at.step.up))
                        enqueue(id,{floor.point,atlas.vertical(out),Move::Lift,backward?finish:start,axis,1.65f},
                            at.cost+124.f+l.rise*1.8f);
                }
            }
        }
    }
    // Search backwards as well when a direct approach stalls under an
    // overhanging floor. In the second tree each action is tested in
    // the direction the runner will take it, including drops and lifts.
    int expand(){
        while(!open.empty()&&nodes[open.top().id].closed)open.pop();
        if(open.empty())return -1;
        int id=open.top().id;open.pop();
        nodes[id].closed=true;
        visited++;
        auto at=nodes[id];
        V y=at.step.up;
        V x=fabsf(y.x)>.69f?norm(cross(y,Z)):norm(reject(X,y));
        V z=cross(x,y);
        for(int side:{1,-1}){
            move(id,at,x*side,1.043f);move(id,at,z*side,1.043f);
            for(int k:{1,-1})move(id,at,(x*side+z*k)*.70710678f,1.475f);
        }
        if(!continuous)transfers(id,at);
        return id;
    }
    int join(const Step& here){
        if(nodes.empty())return -1;
        if(len2(nodes.front().step.p-here.p)<sq(1.48f)&&walk(here.p,nodes.front().step.p,here.up))return 0;
        auto k=key(here.p);
        for(auto side:{Cell{},CX,-CX,CZ,-CZ,CY,-CY}){
            auto it=cells.find(k+side);
            if(it==cells.end())continue;
            auto& step=nodes[it->second].step;
            if(len2(step.p-here.p)<sq(1.58f)&&walk(here.p,step.p,here.up))return it->second;
        }
        return -1;
    }
    Path find(V from,Pin pin,int limit=12000){
        Path path;path.pin=pin;path.origin=atlas.origin;path.generation=atlas.generation;
        Step first,end;
        if(!pin.valid||!support(from,atlas.vertical(from),first,9.f,true))return path;
        bool anchor=support(pin.p,pin.up,end,29.f);
        if(!anchor){
            if(continuous||!pin.facade())return path;
            end={pin.p,pin.up};
            limit=std::min(limit,7200);
        }
        goal=end.p;normal=atlas.vertical(goal);path.pin.p=goal;path.pin.up=normal;
        enqueue(-1,first,0);
        Search other(atlas,continuous);
        other.goal=first.p;other.normal=first.up;
        other.backward=true;
        if(anchor)other.enqueue(-1,end,0);
        int last=-1;
        int direct=std::min(3750,limit/2);
        while(visited+other.visited<limit&&!atlas.stopped()){
            bool reverse=(open.empty()||visited>direct+other.visited)&&!other.open.empty();
            Search& a=reverse?other:*this;
            Search& b=reverse?*this:other;
            int i=a.expand();
            if(i<0){
                if(open.empty()&&other.open.empty())break;
                continue;
            }
            int j=b.join(a.nodes[i].step);
            if(j<0){
                // Once the isolated top has been mapped from its far
                // side, another lap around the same frontage adds no exit.
                if(pin.facade()&&other.open.empty()&&visited>4900&&least<18.f)break;
                continue;
            }
            best=reverse?j:i;last=reverse?i:j;
            path.arrived=true;
            break;
        }
        visited+=other.visited;
        if(!path.arrived&&!continuous&&pin.facade()&&!atlas.stopped()){
            int stop=approach(pin);
            if(stop>=0){
                best=stop;
                path.arrived=true;
                path.pin.p=nodes[best].step.p;
                path.pin.up=nodes[best].step.up;
            }
        }
        auto& steps=path.steps;
        for(int i=best;i>=0;i=nodes[i].previous)steps.push_back(nodes[i].step);
        std::reverse(steps.begin(),steps.end());
        if(last>=0){
            auto at=other.nodes[last].step;
            if(len2(steps.back().p-at.p)>.018f){
                at.move=Move::Walk;steps.push_back(at);
            }
            while(other.nodes[last].previous>=0){
                auto take=other.nodes[last].step;
                last=other.nodes[last].previous;
                auto to=other.nodes[last].step;
                take.p=to.p;take.up=to.up;take.material=to.material;
                steps.push_back(take);
            }
        }
        for(size_t i=1;i<steps.size();i++)path.length+=len(steps[i].p-steps[i-1].p);
        return path;
    }
};
} // namespace gs::routes
