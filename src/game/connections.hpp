#pragma once
#include "footbridge.hpp"
namespace gs {

// Survey real roof edges and landings on both sides before shaping a crossing.
// A branch stops on the outside of an occupied room, even on an oblique lot.
struct Crossing {
    struct Seat {
        V p,out;
        float width,score;
    };
    struct Span {
        Seat from,to;
        float rank,width;
    };
    struct Edge {
        std::vector<Seat> seats;
        std::vector<Solid> obstacles;
    };
    static bool floor(Kind kind){
        switch(kind){
            case Kind::Housing:case Kind::Workshop:case Kind::Store:
            case Kind::Plate:case Kind::Floor:case Kind::Concrete:
            case Kind::Grate:case Kind::Cornice:case Kind::Cabin:
            case Kind::Cladding:case Kind::Masonry:return true;
            default:return false;
        }
    }
    static Edge measure(const Chunk& parcel,Frame3 at,V toward,float height,float side,bool homes){
        Edge edge;
        auto &seats=edge.seats;
        auto &pieces=edge.obstacles;
        V crossway=cross(toward,Y);
        // A high crossing needs room for its lower chords too. Protect
        // the passage underneath, including the approach to each flight.
        if(auto& well=parcel.entrance;well){
            V allowance={.641f,3.72f,.826f};
            V half=well.radius+allowance;
            pieces.emplace_back(at.point(well.xz+Y*2.319f),half*2,at.b,Kind::Support);
            // A receiving girder can clear the roof and still pass
            // through a runner walking around its parapet.
            for(auto& route:well.branches)for(size_t i=1;i<route.size();i++){
                V a=route[i-1],d=route[i]-a;
                if(a.y>48.f||d.y!=0||len2(d)<sq(.5f))continue;
                pieces.emplace_back(at.point(a+d*.5f+Y*2.87f),
                    V{1.88f,5.73f,len(d)+1.17f},at.b*Basis::along(d),Kind::Support);
            }
            for(auto& path:{&well.up,&well.down}){
                if(path->size()<2)continue;
                V end=path->back(),start=(*path)[path->size()-2];
                V beam=end-start;
                pieces.emplace_back(at.point((end+start)*.5f+Y*2.116f),
                    V{4.097f,6.633f,len(beam)+.62f},at.b*Basis::along(beam),Kind::Support);
            }
        }
        for(auto &s:parcel.shapes){
            float extent=dot(toward,s.c)+dot(abs3(toward),s.bound);
            if(extent<-7.f||s.c.y+s.bound.y< -34.f||s.c.y-s.bound.y>48.f)continue;
            pieces.push_back(s.placed(at));
            if(s.form!=Solid::Form::Box||!floor(s.kind)||dot(s.b.y,Y)<.987f)continue;
            if(s.kind==Kind::Concrete&&(s.key&Avenue))continue;
            for(int k:{0,2}){
                V n=s.b.axis(k)*sign(dot(s.b.axis(k),toward));
                if(dot(n,toward)<.64f)continue;
                float rim=k==0?s.r.x:s.r.z,half=k==0?s.r.z:s.r.x;
                if(rim<.41f||half<1.14f)continue;
                V cap=s.c+n*rim+s.b.y*s.r.y;
                if(cap.y< -30.f||cap.y>42.f)continue;
                V tangent=cross(Y,n);
                float seek=(side-dot(cap,crossway))/dot(tangent,crossway);
                float reach=std::max(0.f,half-2.18f);
                for(float lane:{std::clamp(seek,-reach,reach),-reach*.82f,reach*.82f}){
                    V q=cap+tangent*lane;
                    float front=dot(q,toward),offset=dot(q,crossway);
                    // Reserve a sector for the other edges of the same
                    // lot even when their cells have yet to stream in.
                    if(front<2.5f||front>38.3f||fabsf(offset)>std::min(31.3f,front-1.82f))continue;
                    float span=std::min(12.f,2.f*(half-fabsf(lane))-.22f);
                    if(span<1.92f)continue;
                    // The start overlaps the slab just enough to hide its nosing.
                    V p=q-n*.21f+Y*.049f;
                    float grade=fabsf(p.y-height);
                    float score=.79f*fabsf(offset-side)+.76f*grade+7.7f*(1.f-dot(n,toward))
                        -.38f*front-.48f*std::min(8.6f,span);
                    if(homes&&s.kind==Kind::Plate)score-=3.9f;
                    V from=at.point(p);
                    bool same=false;
                    for(auto &seat:seats)if(len2(seat.p-from)<sq(.71f)){same=true;break;}
                    if(!same)seats.push_back({from,at.b*n,span,score});
                    if(reach<.7f)break;
                }
            }
        }
        // Tank crowns can act as broad abutments. A branch never enters a riser.
        for(auto &s:parcel.shapes)if(s.form==Solid::Form::Cylinder&&s.kind==Kind::Tank&&s.r.x>6.f&&dot(s.b.z,Y)>.99f){
            V q=s.c+Y*s.r.z+toward*(s.r.x-1.17f)+Y*.055f;
            if(q.y>-26.f&&q.y<34.f&&fabsf(dot(crossway,q))<dot(q,toward)-1.82f)seats.push_back({at.point(q),at.b*toward,std::min(s.r.x*.7f,6.7f),
                fabsf(q.y-height)+fabsf(dot(crossway,q)-side)-3.f});
        }
        // A spiral stair or a second overpass can cross the survey line
        // even when the roof itself is free. Include their real triangles.
        for(const auto& road:parcel.roads){
            if(road.center.y+road.extent.y< -34.f||road.center.y-road.extent.y>48.f)continue;
            for(int i=0;i+1<int(road.points.size());++i){
                V start=road.points[i].p,end=road.points[i+1].p;
                if(std::max(dot(start,toward),dot(end,toward))+road.half+road.thick< -4.f)continue;
                road.walls(i,[&](V a,V b,V c,V d,int){
                    V p=at.point(a),q=at.point(b),r=at.point(c),s=at.point(d);
                    pieces.push_back(Solid::face(p,q,r,road.kind,road.marks));
                    pieces.push_back(Solid::face(r,s,p,road.kind,road.marks));
                });
            }
        }
        for(auto &lift:parcel.lifts){
            // Reserve the whole sweep, independent of the car's timetable.
            Solid shaft(lift.foot+Y*(lift.rise*.5f+.94f),{4.15f,lift.rise+4.f,5.24f},lift.face,Kind::Carrier);
            pieces.push_back(shaft.placed(at));
        }
        for(auto &chain:parcel.sorters)pieces.push_back(chain.boundary().placed(at));
        for(auto &chain:parcel.spindles)pieces.push_back(chain.boundary().placed(at));
        for(auto &bale:parcel.bales)pieces.push_back(bale.boundary().placed(at));
        std::stable_sort(seats.begin(),seats.end(),[](const Seat& a,const Seat& b){return a.score<b.score;});
        if(seats.size()>20)seats.resize(20);
        return edge;
    }

    static bool open(V p,V up,const Edge& edge){
        for(auto &s:edge.obstacles){
            if(!s.near(p,2.27f))continue;
            auto hit=collide(p+up*.158f,up,1.863f,.384f,s);
            if(hit&&hit.depth>.002f)return false;
        }
        return true;
    }
    static bool admits(const Edge& edge,V normal,const Seat& seat){
        V lateral=norm(cross(normal,seat.out));
        for(float dist:{0.f,1.33f,-1.16f}){
            V p=seat.p+seat.out*dist;
            if(!open(p,normal,edge))return false;
            if(dist!=0)continue;
            for(float side:{1.f,-1.f})if(!open(p+lateral*side*.66f,normal,edge))return false;
        }
        return true;
    }
    static bool admits(const Edge& edge,V up,V start,V end,float half){
        V side=norm(cross(up,end-start));
        V extent=abs3(end-start)*.5f+abs3(side)*half;
        V p=(start+end)*.5f+up*.96f;
        extent+=abs3(up)*1.1f+V{.32f,.32f,.32f};
        for(const auto& s:edge.obstacles){
            V delta=abs3(p-s.c)-s.bound-extent;
            if(std::max({delta.x,delta.y,delta.z})>0)continue;
            // Probe between survey stations too. A thin upright or the
            // corner of a rail can fit wholly between the two end probes.
            int n=std::max(1,int(ceilf(len(end-start)/.364f)));
            for(float k:{0.f,-1.f,1.f}){
                V base=start+side*(half*k)+up*.139f;
                for(int j=0;j<n;++j){
                    auto hit=collide(base+(end-start)*(float(j)/n),up,1.88f,.417f,s);
                    if(hit&&hit.depth>.001f)return false;
                }
            }
        }
        return true;
    }
};

inline void Fabric::link(Cell target){
    Cell id=ch.id;
    if(Drydock::inside(target))return;
    if(home&&target==-CZ)return;
    auto cradle=Cradle::foundation(id,seed);
    auto nextCradle=Cradle::foundation(target,seed);
    if(cradle&&nextCradle&&cradle.foot==nextCradle.foot)return;
    if(id==CX&&nextCradle.first())return;
    if(auto a=Concourse::plan(id,seed)){
        auto b=Concourse::plan(target,seed);
        if(b&&a.centre==b.centre)return;
    }
    if(Loom::ward(id)&&target==id-CZ)return; // Spinning shed and post loft.
    if(id==-CZ&&target==CX-CZ)return; // Three connected floors span this avenue.
    if((id==-CZ||id==CX-CZ)&&target==id-CZ)return; // Upper and lower salt galleries.
    if(target==id+CX&&Land::thoroughfare(id.x)&&SaltCut::measure(id,seed))return;
    Land next=Land::at(target,seed);
    if(next.empty)return;
    // Thin galleries disappear at the last detail level. The foundations
    // and the main street keep an independent, continuous silhouette.
    if(far())return;
    bool east=target.x!=id.x;
    V toward=east?X:-Z;
    bool tram=east&&Land::thoroughfare(id.x);
    const Frame3 other=Fold::frame(id,target);
    Rng plan{hashCell(id,seed+(east?9174:10698))};
    float side=plan.range(-19.f,19.f);
    if(home)side=east?-2.f:2.4f;
    bool occupied=land.place==Place::Habitats||next.place==Place::Habitats;
    bool station=land.place==Place::Switchworks||next.place==Place::Switchworks;
    float clearWidth=station?plan.range(4.8f,8.01f):plan.range(2.86f,6.15f);
    Fabric there(target,seed,level);
    auto parcel=there.make(false);
    using C=Crossing;
    auto a=C::measure(ch,{},toward,neighborhood()?ch.hub.y:land.front.y,side,occupied);
    auto b=C::measure(parcel,other,-toward,there.neighborhood()?parcel.hub.y:next.front.y,-side,occupied);
    bool sharedLane=neighborhood()&&there.neighborhood();
    auto filter=[](C::Edge& list,V up){
        std::erase_if(list.seats,[&](auto& seat){return !C::admits(list,up,seat);});
    };
    filter(a,Y);filter(b,other.b.y);
    std::vector<C::Span> spans;
    for(auto &left:a.seats)for(auto &right:b.seats){
        // The kerbs on adjacent lots are already joined by a street.
        // Choose the next storey for a bridge so its handrails don't
        // fence off the crossroads or run through the paving.
        if(sharedLane&&(left.p.y<street+3.41f||other.local(right.p).y<street+3.41f))continue;
        V offset=right.p-left.p;float length=len(offset);
        V dir=norm(offset);
        float x=dot(offset,toward);
        if(length<4.5f||x<4.f||dot(dir,left.out)<.445f||dot(dir,right.out)>-.445f)continue;
        if(tram&&std::min(left.p.y,right.p.y)<street+7.67f)continue;
        float rise=fabsf(dot(offset,norm(Y+other.b.y,Y)));
        float width=std::min({left.width,right.width,clearWidth,length*.31f});
        if(width<1.9f||rise>.438f*length)continue;
        float score=left.score+right.score+rise*.55f+length*.274f+
            .36f*fabsf(dot(offset,cross(toward,Y)))-1.074f*width;
        spans.push_back({left,right,score,width});
    }
    std::stable_sort(spans.begin(),spans.end(),[](const auto &p,const auto &q){return p.rank<q.rank;});
    int checked=0;
    for(auto &pick:spans){
        if(++checked>24)break;
        V p=pick.from.p,q=pick.to.p;
        float length=len(q-p);
        int parts=std::clamp(int(ceilf(length*.86f)),12,84);
        float run=std::clamp(length*.321f,1.78f,16.1f);
        V c=p+pick.from.out*run,e=q+pick.to.out*run;
        // Each end follows the roof edge it joins. Rotate the crossfall
        // along the span, including when two lots have different gravity.
        float depth=station?1.05f:.69f;
        u64 pattern=hashCell(id,seed+(east?667:891));
        unsigned role=Footbridge::use(land.place,next.place,pattern,length);
        Road lane=Road::curved(p,c,e,q,pick.width,depth,Kind::Bend,Footbridge::spanTag|role|(pattern&1?Reverse:Plain),parts);
        bool good=true;
        // Favour a two-way deck, even when a short span has a narrow
        // bearing. Fall back to the exact seat if the flared rim hits.
        float width=std::max(pick.width,2.49f);
        for(int i=0;i<=parts;++i){
            auto &u=lane.points[i];
            V up=norm(lerp(Y,other.b.y,float(i)/parts));
            u.b=Basis::along(u.b.z,up);
            if(dot(u.b.y,up)<.75f){good=false;break;}
            V v=lane.points[std::min(i+1,parts)].p;
            if(i==parts)v=u.p+u.b.z*.12f;
            auto clear=[&](float span){
                float w=.5f*span-.37f;
                return C::admits(a,up,u.p,v,w)&&C::admits(b,up,u.p,v,w);
            };
            if(clear(width))continue;
            if(width<=pick.width||!clear(pick.width)){good=false;break;}
            width=pick.width;
        }
        if(!good)continue;
        lane.half=.5f*width;
        lane.finish();
        bool overhead=length>12.f&&role!=Steam;
        for(int i=1;overhead&&i+1<parts;++i){
            auto& u=lane.points[i];
            auto& v=lane.points[i+1];
            V up=norm(lerp(Y,other.b.y,float(i)/parts));
            if(len2(p-u.p)<sq(2.9f)||len2(q-v.p)<sq(2.9f))continue;
            V low=u.p+up*2.03f,high=v.p+up*2.03f;
            overhead=C::admits(a,up,low,high,lane.half+.385f)&&C::admits(b,up,low,high,lane.half+.385f);
        }
        Footbridge{*this,lane,other.b.y,role,pattern,length}.build(overhead);
        ch.roads.push_back(std::move(lane));
        return;
    }
}

} // namespace gs
