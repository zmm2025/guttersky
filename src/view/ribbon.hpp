#pragma once
#include "game/guide.hpp"
#include "geometry.hpp"

namespace gs {

// Carry a single strip over the survey, including across changes of
// gravity. Transfer marks tint the surfaces in the world shader, so
// nothing can flicker against a duplicate of the rail or coping.
struct Ribbon {
    std::array<Vector4,12> contact{};
    int count=0;
    struct Point {V p{},side{},up{};};
    void build(Batch& mesh,const routes::Guide& guide,const Game& g,V eye){
        using routes::Move;
        const auto& path=guide.path.steps;
        int n=int(path.size());
        if(n<2||!guide.path.arrived)return;
        Frame3 local=guide.local(g);
        if(auto s=routes::approachingTram(g,guide.path,guide.first))n=std::min(n,s.cut);
        auto ride=guide.path.next(guide.first);
        if(ride.tram){
            auto signal=routes::crossing(g,guide.path,guide.first);
            if(signal.aboard&&!signal.ready)return;
            // Paint the open car itself while it pulls in. Follow its
            // bogies so that a stopped train never paints its neighbour.
            for(const auto& car:g.city.cars){
                if(!car.open()||car.line!=ride.tram.enter.x)continue;
                bool seated=signal&&signal.aboard;
                V platform=local.point(path[ride.step].edge);
                if(!seated){
                    if(len2(platform-g.r.p)>sq(37.f))break;
                    float ahead=dot(car.frame.p-platform,car.frame.b.z)*Tramway::direction(car.line);
                    if(ahead<-.39f||ahead>42.f)break;
                }
                int side=seated?ride.tram.to:ride.tram.from;
                V mark=car.sill()+car.frame.b.y*1.253f+X*(side*1.19f);
                V axis=car.frame.b.z,up=car.frame.b.y;
                contact[0]={mark.x,mark.y,mark.z,4.314f};
                contact[1]={axis.x,axis.y,axis.z,.452f};
                contact[2]={up.x,up.y,up.z,1.514f};
                count=1;
                break;
            }
        }
        float total=0;
        Point before{};
        bool active=false;
        auto line=[&](V p,V up,V direction,Move move){
            V axis=norm(cross(direction,up),active?norm(before.side):X);
            float distance=len(p-eye);
            float width=(.047f+.00245f*distance)*ease(1.62f,3.24f,distance)*ease(68.f,47.f,distance);
            Point now{p,axis*width,up};
            if(active){
                float d=len(now.p-before.p);
                int ink=move==Move::Walk?84:85;
                float v=fmodf(total,5.08f)/5.08f;
                float u=d/5.08f;
                auto quad=[&](Point a,Point b,float from,float to){
                    auto emit=[&](Point at,int side,float phase){
                        Color col={180,u8(side>0?255:0),u8(.5f+255.f*sat(phase)),u8(ink)};
                        mesh.data.push_back({at.p+at.side*side,at.up,col});
                    };
                    emit(a,-1,from);emit(a,1,from);emit(b,1,to);
                    emit(b,1,to);emit(b,-1,to);emit(a,-1,from);
                };
                if(u+v>1.f){
                    float t=(1.f-v)/u;
                    Point mid{lerp(before.p,now.p,t),lerp(before.side,now.side,t),up};
                    quad(before,mid,v,1.f);quad(mid,now,0,u+v-1.f);
                }else quad(before,now,v,v+u);
                total+=d;
            }
            active=true;before=now;
        };
        int start=std::max(0,guide.first-2);
        for(int i=1;i<=start;i++)total+=len(path[i].p-path[i-1].p);
        for(int i=start;i+1<n&&i<start+97;i++){
            auto &a=path[i],&b=path[i+1];
            V p=local.point(a.p),q=local.point(b.p),y=local.b*a.up;
            V next=i+2>=n||path[i+2].move==Move::Ride?q-p:local.b*(path[i+2].p-b.p);
            auto move=b.move;
            V dest=local.b*b.up;
            V forward=norm(reject(q-p,y),norm(reject(next,y),Z));
            if(move==Move::Ride){
                if(i+1!=ride.step){active=false;continue;}
                active=false;
                if(auto car=routes::crossing(g,guide.path,guide.first);car&&car.ready){
                    V up=car.aboard?dest:y;
                    if(car.tram){
                        V a=car.aboard?car.deck:car.island;
                        V b=car.aboard?car.island:car.deck;
                        for(int k=0;k<=16;k++){
                            float t=k/16.f;
                            V at=lerp(a,b,t);
                            float deck=car.aboard?1-t:t;
                            line(at+up*(.092f+.287f*(ease(.39f,.54f,deck)-deck)),up,norm(b-a),Move::Walk);
                        }
                        active=false;
                        continue;
                    }
                    int side=car.aboard?-car.lane:car.lane;
                    V x=X*side;
                    V v=car.aboard?car.deck:car.island;
                    for(int k=0;k<=22;k++)line(v+x*(Siphon::gauge*k/22.f)+up*.087f,up,x,Move::Walk);
                    if(count<4){
                        V center=v+x*(Siphon::gauge*.5f);
                        contact[3*count]={center.x,center.y,center.z,2.23f};
                        contact[3*count+1]={up.z,0,-up.y,.724f};
                        contact[3*count+2]={up.x,up.y,up.z,.175f};
                        ++count;
                    }
                }
                active=false;continue;
            }
            if(move!=Move::Walk&&count<4&&len2(p-eye)<sq(40.f)){
                V center=local.point(b.edge),side=local.b*b.side;
                if(move==Move::Vault||move==Move::Mantle)center-=y*.246f;
                if(move==Move::Slide)center+=y*.148f;
                if(move==Move::Ascent){
                    // Pick out the shoe plant and the handhold separately.
                    // Keep the directory between them readable.
                    if(count<3){
                        V foot=center-y*2.548f;
                        contact[3*count]={foot.x,foot.y,foot.z,.59f};
                        contact[3*count+1]={side.x,side.y,side.z,.288f};
                        contact[3*count+2]={y.x,y.y,y.z,.288f};
                        count++;
                    }
                    center-=y*.17f;
                }
                if(move==Move::Lift){
                    if(auto wait=guide.lift(g))center=wait.deck;
                    side=norm(cross(side,y),Z);
                }
                contact[3*count]={center.x,center.y,center.z,b.width};
                contact[3*count+1]={side.x,side.y,side.z,move==Move::Jump||move==Move::Drop?.346f:move==Move::Lift?1.662f:move==Move::Slide||move==Move::Vault?.756f:.524f};
                contact[3*count+2]={y.x,y.y,y.z,move==Move::Lift?.674f:move==Move::Vault?.592f:move==Move::Ascent?.291f:.364f};
                count++;
            }
            if(len2(p-eye)>sq(71.f)||move==Move::Lift||move==Move::Wind){
                active=false;continue;
            }
            int steps=std::max(3,int(ceilf(len(q-p)/.317f)));
            for(int j=active?1:0;j<=steps;j++){
                float t=float(j)/steps;
                V up=norm(lerp(y,dest,t),y);
                V point=lerp(p,q,t);
                V direction=norm(lerp(forward,norm(reject(next,dest),forward),.5f*ease(.55f,1.f,t)),forward);
                if(move==Move::Walk){
                    if(a.material==Kind::Stair||b.material==Kind::Stair)point+=up*.172f;
                    if(a.move==Move::Lift&&t<.44f)point+=up*.118f;
                    if(i>0&&a.move==Move::Walk&&t<.46f){
                        V prev=local.b*(path[i].p-path[i-1].p);
                        point+=(q-p-prev)*(.104f*sq(1.f-t/.46f));
                        direction=norm(lerp(norm(prev,forward),forward,.5f+.5f*ease(0.f,.46f,t)),forward);
                    }
                    if(t>.54f&&i+2<n&&path[i+2].move==Move::Walk)
                        point+=(next-(q-p))*(.104f*sq((t-.54f)/.46f));
                }else if(move==Move::Slide){
                    point+=up*(.188f*sq(sinf(pi*t)));
                }else if(move==Move::Ascent){
                    V lip=local.point(b.edge);
                    float climb=dot(lip-p,y);
                    V toe=lip-y*climb;
                    V wall=norm(toe-p,forward);
                    float run=len(toe-p),across=len(q-lip);
                    float along=t*(run+climb+across);
                    if(along<run)point=lerp(p,toe-wall*.052f,along/run);
                    else if(along<run+climb)point=toe-wall*.052f+y*(along-run);
                    else point=lerp(lip-wall*.052f,q,(along-run-climb)/across);
                    direction=wall;
                }else if(move==Move::Vault||move==Move::Mantle){
                    // A highlight can extend toward the centre of the
                    // whole rail. The line crosses it where the runner
                    // actually meets it and never doubles back.
                    V edge=local.point(b.edge),normal=cross(up,local.b*b.side);
                    float d=dot(q-p,normal);
                    float plant=std::clamp(fabsf(d)>.01f?dot(edge-p,normal)/d:.5f,.083f,.917f);
                    float rise=dot(edge-p,up)+.126f;
                    float exit=dot(q-p,up);
                    float arc=t<plant?rise*ease(0,plant,t):
                        lerp(rise,exit,sq((t-plant)/(1.f-plant)));
                    point+=up*(arc-dot(point-p,up));
                }else point+=up*(4.f*t*(1.f-t)*(move==Move::Jump?1.37f:.751f));
                line(point+up*.078f,up,direction,move);
            }
        }
    }
};
} // namespace gs
