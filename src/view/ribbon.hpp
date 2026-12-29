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
        // Use distance along the floor to taper the paint at the shoes.
        // Eye height changes by a metre on a slide and in the replay camera.
        auto line=[&](V p,V up,V direction,Move move){
            V axis=norm(cross(direction,up),active?norm(before.side):X);
            float distance=len(p-eye);
            float gap=len(reject(p-g.r.p,up));
            float width=(.044f+.0024f*distance)*ease(.86f,1.78f,gap)*ease(68.f,47.f,distance);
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
        // Stay on the paving through the folds. The survey points follow
        // the gravity field, which can differ from the road's plane.
        auto pavement=[&](V p,V up,V along,Move move,bool stair=false){
            float distance=len(p-g.r.p);
            float offset=.012f+.023f*ease(12.f,61.f,distance);
            if(distance<8.5f){
                auto hit=ray(p+up*.293f,-up,.582f,g.city.near);
                if(hit&&dot(hit.normal,up)>.79f){
                    float weight=ease(8.5f,6.6f,distance);
                    p=lerp(p,hit.point,weight);
                    up=norm(lerp(up,hit.normal,weight),up);
                }
            }
            if(stair)offset+=.025f;
            line(p+up*offset,up,along,move);
        };
        // Both sides of a corner use the same trim length. The two
        // halves of the quadratic therefore share a position and tangent.
        auto trim=[](V a,V b){return std::min({.94f,len(a)*.49f,len(b)*.49f});};
        auto knot=[&](int i){
            V p=local.point(path[i].p);
            if(i>0&&i+1<n&&path[i].move==Move::Walk&&path[i+1].move==Move::Walk){
                V a=p-local.point(path[i-1].p),b=local.point(path[i+1].p)-p;
                // Remove the little backtrack when a diagonal search
                // meets the straight approach to a wall or station.
                float bend=ease(-.06f,-.74f,dot(norm(a),norm(b)));
                p+=limit((b-a)*(.37f*bend),.651f);
            }
            return p;
        };
        int start=std::max(0,guide.first-2);
        for(int i=1;i<=start;i++)total+=len(path[i].p-path[i-1].p);
        for(int i=start;i+1<n&&i<start+97;i++){
            auto &a=path[i],&b=path[i+1];
            V p=knot(i),q=knot(i+1),y=local.b*a.up;
            V next=i+2>=n||path[i+2].move==Move::Ride?q-p:knot(i+2)-q;
            auto move=b.move;
            V dest=local.b*b.up;
            V forward=norm(reject(q-p,y),norm(reject(next,y),Z));
            if(move==Move::Wind){
                active=false;
                V start=local.point(b.edge);
                if(len2(start-eye)>sq(68.f))continue;
                V span=q-start;
                V toward=norm(reject(span,y));
                float height=dot(span,y);
                for(int j=0;j<=33;++j){
                    float t=j/33.f;
                    // Draw the crest above the headrail. The first
                    // part rises in the core before bending to the sill.
                    constexpr float bow=15.75f;
                    V tangent=norm(y*(height+bow*(1-2*t))+reject(span,y)*(2*t));
                    V plane=norm(cross(cross(toward,y),tangent));
                    V v=start+y*(height*t+bow*t*(1-t))+reject(span,y)*(t*t);
                    line(v+y*.034f,plane,tangent,move);
                }
                active=false;
                continue;
            }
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
                if(move==Move::Rail){
                    center+=side*(.5f*b.width);
                    V normal=norm(reject(y,side));
                    contact[3*count]={center.x,center.y,center.z,.5f*b.width+.036f};
                    contact[3*count+1]={side.x,side.y,side.z,.057f};
                    contact[3*count+2]={normal.x,normal.y,normal.z,.071f};
                    ++count;
                }else if(move==Move::Wall){
                    // Run the painted chevrons along the masonry itself.
                    // The runner passes half a shoulder away from that face.
                    contact[3*count]={center.x,center.y,center.z,-.371f};
                    contact[3*count+1]={y.x,y.y,y.z,.064f};
                    contact[3*count+2]={forward.x,forward.y,forward.z,b.width};
                    ++count;
                }else if(move==Move::Ascent){
                    // Let the directory, lettering and raised stops receive
                    // the same paint. A separate strip floats over the board.
                    float h=dot(center-p,dest)*.5f;
                    center-=dest*h;
                    contact[3*count]={center.x,center.y,center.z,-.423f};
                    contact[3*count+1]={side.x,side.y,side.z,.073f};
                    contact[3*count+2]={dest.x,dest.y,dest.z,h};
                    ++count;
                }else{
                    if(move==Move::Lift){
                        if(auto wait=guide.lift(g))center=wait.deck;
                        side=norm(cross(side,y),Z);
                    }
                    contact[3*count]={center.x,center.y,center.z,b.width};
                    contact[3*count+1]={side.x,side.y,side.z,move==Move::Jump||move==Move::Drop?.346f:move==Move::Lift?1.662f:move==Move::Slide||move==Move::Vault?.756f:.524f};
                    contact[3*count+2]={y.x,y.y,y.z,move==Move::Lift?.674f:move==Move::Vault?.592f:.364f};
                    ++count;
                }
            }
            if(len2(p-eye)>sq(71.f)||move==Move::Lift||move==Move::Wall||move==Move::Rail){
                active=false;continue;
            }
            if(move==Move::Ascent){
                V lip=local.point(b.edge);
                float height=dot(lip-p,dest);
                V toe=lip-dest*height;
                V wall=norm(q-lip,forward);
                auto foot=ray(toe-wall*.031f+dest*.36f,-dest,.75f,g.city.targets);
                if(foot&&dot(foot.normal,dest)>.79f)toe=foot.point;
                for(int j=active?1:0;j<=6;j++)pavement(lerp(p,toe,j/6.f),dest,wall,move);
                active=false;
                total+=height;
                p=lip;y=dest;
                forward=wall;
                move=Move::Walk;
            }
            V prev=i==0||b.move==Move::Ascent?q-p:p-(a.move==Move::Ascent?local.point(a.edge):knot(i-1));
            float distance=len(q-p);
            float in=i&&(a.move==Move::Walk||a.move==Move::Ascent)&&b.move!=Move::Ascent?trim(prev,q-p):0;
            float out=i+2<n&&path[i+2].move==Move::Walk?trim(q-p,next):0;
            bool turning=move==Move::Walk&&((in>0&&dot(norm(prev),forward)<.95f)||(out>0&&dot(norm(next),forward)<.95f));
            int steps=std::max(turning?14:3,int(ceilf(distance/.317f)));
            for(int j=active?1:0;j<=steps;j++){
                float t=float(j)/steps;
                V up=norm(lerp(y,dest,t),y);
                V point=lerp(p,q,t);
                V direction=norm(lerp(forward,norm(reject(next,dest),forward),.5f*ease(.55f,1.f,t)),forward);
                if(move==Move::Walk||move==Move::Slide){
                    direction=norm(q-p,forward);
                    if(move==Move::Walk){
                        float start=t*distance,end=(1.f-t)*distance;
                        if(start<in){
                            V change=direction-norm(prev,direction);
                            float f=.5f*(1.f-start/in);
                            point+=change*(in*f*f);
                            direction-=change*f;
                        }else if(end<out){
                            V change=norm(next,direction)-direction;
                            float f=.5f*(1.f-end/out);
                            point+=change*(out*f*f);
                            direction+=change*f;
                        }
                    }
                    pavement(point,up,direction,move,a.material==Kind::Stair||b.material==Kind::Stair);
                    continue;
                }else if(move==Move::Drop&&b.runOff>0){
                    V lip=local.point(b.edge);
                    float level=dot(p-q,up);
                    float remaining=dot(q-lip,forward);
                    float phase=sat(dot(point-lip,forward)/std::max(.01f,remaining));
                    point+=up*(level*(t-phase*phase));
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
                line(point+up*.016f,up,direction,move);
            }
        }
    }
};
} // namespace gs
