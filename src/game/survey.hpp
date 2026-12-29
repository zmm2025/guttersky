#pragma once
#include "run.hpp"
#include <queue>
#include <atomic>

namespace gs::routes {
struct Pin {
    V p{},up=Y;
    Cell owner{};
    bool valid=false;
    V target{},face{};
    bool fixed=false,ticket=false;
    bool facade()const{return len2(face)>.61f&&dot(up,face)<.55f;}
    bool surveyed()const{return len2(face)>.61f;}
    bool nearby()const{return surveyed()&&len2(target-p)>sq(2.68f);}
    Pin local(Frame3 f)const{
        return {f.local(p),f.b.local(up),owner,valid,f.local(target),f.b.local(face),fixed,ticket};
    }
};
struct Request {
    Cell origin{};
    u64 seed=homeSeed;
    V from{},eye{},aim{};
    Pin pin{};
    u64 generation=0;
    double clock=-1;
    u32 aboard=0;
};
enum class Move:u8 { Walk,Jump,Vault,Mantle,Drop,Lift,Wind,Ride,Slide,Ascent,Wall,Rail };
struct Step {
    V p{},up{};
    Move move=Move::Walk; // action on the way to this point
    V edge{},side{};
    float width=0;
    Kind material{};
    // Speed at the sill for a clear run off a ledge. Other drops
    // still require a jump to pass a parapet or a longer opening.
    float runOff=0;
};
struct StreetRide {
    Cell enter{},exit{};
    int from=0,to=0;
    explicit operator bool()const{return to!=0;}
    int count()const{return int((enter.z-exit.z)*Tramway::direction(enter.x)/Tramway::stationInterval);}
    float span()const{return float(count()*Tramway::spacing);}
};
struct Transfer {
    int step=-1;
    StreetRide tram{};
    explicit operator bool()const{return step>0;}
    float length()const{return tram?tram.span():Siphon::spanLength;}
};
struct Path {
    Cell origin{};
    Pin pin{};
    std::vector<Step> steps;
    u64 generation=0;
    bool arrived=false;
    float length=0;
    std::vector<Transfer> rides;
    // The transfer step is the landing on the far side. Never measure
    // or draw the chord through the city between two platforms.
    Transfer next(int cursor=0)const{
        for(auto& ride:rides)if(ride.step>cursor)return ride;
        return {};
    }
    void board(Step exit,StreetRide service={}){
        auto& ride=rides.emplace_back(Transfer{int(steps.size()),service});
        length+=ride.length();
        steps.push_back(exit);
    }
    float extent(int i)const{
        if(steps[i].move==Move::Ride)return next(i-1).length();
        return len(steps[i].p-steps[i-1].p);
    }
};
// The HUD and the inspection runner use the same doors, dwell times
// and deck coordinates. A lift continues on its own clock after a miss.
struct CageStop {
    V door{},deck{},landing{},axis{};
    float seconds=0;
    bool aboard=false,ready=false,descending=false;
    int index=-1;
    explicit operator bool()const{return index>=0;}
};
inline CageStop cage(const Game& g,const Path& path,int cursor){
    auto to=Fold::frame(g.city.origin,path.origin);
    for(int i=std::max(1,cursor);i<int(path.steps.size())&&i<cursor+14;i++){
        const auto& s=path.steps[i];
        if(s.move!=Move::Lift)continue;
        V start=to.point(s.edge),end=to.point(s.p);
        if(len2(g.r.p-start)>sq(14.f)&&!g.r.carrier)continue;
        for(auto& car:g.city.lifts){
            bool down=dot(end-start,car.pose.b*car.face.y)<0;
            V door=car.pose.point(car.foot+car.face.y*(down?car.rise:0.f));
            if(len2(door-start)>.15f)continue;
            V deck=car.pose.point(car.at(g.haulTime));
            bool aboard=car.id==g.r.carrier;
            if(!aboard&&len2(g.r.p-end)<sq(2.17f))return {};
            float t=car.age(g.haulTime,down!=aboard);
            bool still=t<LiftCar::stop-(aboard?.17f:.64f);
            return {door,deck,end,car.pose.b*car.face.x,still?0.f:2*car.leg()-t,aboard,still,down,i};
        }
    }
    return {};
}
// Link a route to a berth, never to the car that happened to be there
// when the mark was placed. The other car may be at the platform by now.
struct Boarding {
    V island{},deck{};
    float seconds=0,remaining=0;
    bool aboard=false,ready=false;
    int lane=0;
    bool tram=false;
    explicit operator bool()const{return lane!=0;}
};
inline Boarding platform(const Game& g,const Path& path,const Transfer& ride){
    const auto& route=ride.tram;
    auto line=route.enter.x;
    const auto& step=path.steps[ride.step];
    auto f=Fold::frame(g.city.origin,path.origin);
    float age=Tramway::age(line,g.haulTime,g.city.seed);
    for(auto& car:g.city.cars)if(g.r.carrier==car.key&&car.line==line){
        Cell last=Tramway::lastStop(g.city.origin,line,g.haulTime,g.city.seed);
        int stops=int((last.z-route.exit.z)*Tramway::direction(line)/Tramway::stationInterval);
        float eta=float(stops*Tramway::leg)-age;
        bool now=stops==0&&age<Tramway::dwell-.387f;
        if(!now&&stops<=0)return {};
        // Use the same axle as the street geometry when measuring the
        // distance left. The chord cuts through buildings on a bend.
        double pace=Tramway::trip(g.haulTime,line,g.city.seed).p*Tramway::direction(line);
        float along=float(Tramway::spacing*(pace/Tramway::spacing-floor(pace/Tramway::spacing)));
        float left=now?0.f:std::max(0.f,float(stops*Tramway::spacing)-along);
        return {f.point(step.p),car.sill(),std::max(0.f,eta),left,true,now,route.to,true};
    }
    V kerb=f.point(step.edge);
    if(g.r.carrier||len2(kerb-g.r.p)>sq(10.74f)||fabsf(kerb.x-g.r.p.x)>6.5f)return {};
    bool ready=age<Tramway::dwell-.87f;
    float wait=ready?0.f:float(Tramway::leg)-age;
    V sill=kerb-X*(3.02f*route.from)+f.b*path.steps[ride.step-1].up*(Tramway::threshold+.088f);
    return {kerb,sill,wait,route.span(),false,ready,route.from,true};
}
inline Boarding crossing(const Game& g,const Path& path,int cursor=0){
    auto ride=path.next(cursor);
    if(!ride||ride.step>=int(path.steps.size())||!path.arrived)return {};
    if(ride.tram)return platform(g,path,ride);
    const auto& step=path.steps[ride.step];
    auto f=Fold::frame(g.city.origin,path.origin);
    V from=f.point(step.edge),to=f.point(step.p);
    int end=step.width>0?1:-1;
    bool aboard=Siphon::car(g.r.carrier);
    if(aboard){
        int lane=Siphon::bank(g.r.carrier);
        auto t=Siphon::trip(g.haulTime,lane);
        bool there=t.from!=end&&t.stopped();
        float arrival=t.from==end?float(Siphon::period-t.age):0;
        auto car=Siphon::pose(g.city.origin,t.distance,lane);
        float left=end==1?Siphon::spanLength-t.distance:t.distance;
        if(!there&&t.from!=end){
            // The rider pinned the near shore after departure, or missed
            // the exit. Stay on this car through its turnaround.
            arrival=float(2.*Siphon::period-t.age);
            left=2.f*Siphon::spanLength-left;
        }
        return {to,car.p,arrival,left,true,there,lane};
    }
    if(len2(g.r.p-from)>sq(11.32f)||fabsf(g.r.p.x-from.x)>8.58f)return {};
    auto t=Siphon::next(g.haulTime,end);
    bool closing=t.stopped()&&t.remaining()<.81;
    if(closing)t=Siphon::trip(g.haulTime,-t.lane);
    bool ready=t.stopped()&&!closing;
    V berth=from+X*(t.lane*Siphon::gauge);
    float eta=ready?0.f:float(Siphon::period-t.age);
    return {from,berth,eta,Siphon::spanLength,false,ready,t.lane};
}
// The route is fixed to masonry. The crossing signal instead reads
// the live timetable so it remains right after a pause or a detour.
struct CrossingSignal {
    V point{};
    int cut=-1;
    explicit operator bool()const{return cut>=0;}
};
inline CrossingSignal approachingTram(const Game& g,const Path& path,int cursor){
    if(g.city.cars.empty()||g.r.carrier||!path.arrived)return {};
    auto f=Fold::frame(g.city.origin,path.origin);
    V from=g.r.p;
    float distance=0;
    auto ride=path.next(cursor);
    for(int i=cursor;i<=cursor+14&&i<int(path.steps.size());i++){
        V q=f.point(path.steps[i].p);
        if(i>cursor)distance+=len(q-from);
        from=q;
        if(distance>13.5f)break;
        if(path.steps[i].move!=Move::Walk)break;
        if(ride.tram&&i==ride.step-1)break;
        for(auto& car:g.city.cars){
            if(fabsf(q.x-car.frame.p.x)>1.73f||fabsf(g.r.p.x-car.frame.p.x)<1.723f)continue;
            float time=len(q-g.r.p)/std::max(6.f,len(g.r.v));
            V local=car.frame.local(q-car.delta*time);
            if(local.y>Tramway::apron-.06f||local.y< -1.7f)continue;
            if(fabsf(local.z)>Tramway::length*.5f+.794f+.33f*car.velocity)continue;
            return {q,i};
        }
    }
    return {};
}
struct Bounds {
    V low{1.e8f,1.e8f,1.e8f},high=-low;
    void grow(V c,V radius){
        V a=c-radius,b=c+radius;
        low={std::min(low.x,a.x),std::min(low.y,a.y),std::min(low.z,a.z)};
        high={std::max(high.x,b.x),std::max(high.y,b.y),std::max(high.z,b.z)};
    }
    bool near(V p,float margin)const{
        return p.x>=low.x-margin&&p.x<=high.x+margin&&
               p.y>=low.y-margin&&p.y<=high.y+margin&&
               p.z>=low.z-margin&&p.z<=high.z+margin;
    }
    static float entry(V o,V v,V lo,V hi,float limit){
        float start=0;
        for(int i=0;i<3;i++){
            float d=component(o,i),k=component(v,i),a=component(lo,i),b=component(hi,i);
            if(fabsf(k)<1.e-7f){if(d<a||d>b)return 1.e8f;continue;}
            float first=(a-d)/k,second=(b-d)/k;
            if(k<0)std::swap(first,second);
            start=std::max(start,first);limit=std::min(limit,second);
            if(start>limit)return 1.e8f;
        }
        return start;
    }
};

// Each page owns its own collision geometry. It never borrows chunks
// from the streaming thread or the player's contact cache.
struct Page {
    struct Node:Bounds {
        int left=0,right=0;
        size_t first=0,last=0;
    };
    std::vector<Node> tree;
    PublicStair entrance;
    std::vector<Shortcut> shortcuts;
    std::vector<StairRail> handrails;
    std::vector<Solid> pieces,motion;
    std::vector<Placed<LiftCar>> lifts;
    std::vector<Field> fields;
    int divide(size_t i,size_t j){
        int id=int(tree.size());tree.emplace_back();
        Bounds centers;
        for(size_t k=i;k<j;k++){
            tree[id].grow(pieces[k].c,pieces[k].bound);
            centers.grow(pieces[k].c,{});
        }
        if(j-i<=6){tree[id].first=i;tree[id].last=j;return id;}
        V span=centers.high-centers.low;
        int axis=span.y>span.x?(span.z>span.y?2:1):(span.z>span.x?2:0);
        size_t mid=(i+j)/2;
        std::nth_element(pieces.begin()+i,pieces.begin()+mid,pieces.begin()+j,
            [=](const auto& a,const auto& b){return component(a.c,axis)<component(b.c,axis);});
        int a=divide(i,mid),b=divide(mid,j);
        tree[id].left=a;tree[id].right=b;
        return id;
    }
    Page(Cell origin,Cell address,u64 seed){
        auto f=placement(origin,address,seed);
        auto page=City::build(address,seed);
        entrance=std::move(page.entrance);
        shortcuts=std::move(page.shortcuts);
        for(auto& cut:shortcuts)cut.floor=f*cut.floor;
        handrails=std::move(page.handrails);
        for(auto& rail:handrails){
            for(V& point:rail.crown)point=f.point(point);
            rail.foot=f.point(rail.foot);
            rail.street=f.point(rail.street);
        }
        pieces.reserve(page.shapes.size()+page.fittings.size()+page.roads.size()*64);
        for(auto& s:page.shapes)pieces.push_back(s.placed(f));
        for(auto& s:page.fittings)pieces.push_back(s.placed(f));
        for(auto& r:page.roads)for(int j=0;j+1<int(r.points.size());j++)r.walls(j,[&](V a,V b,V c,V d,int){
            V p=f.point(a),q=f.point(b),u=f.point(c),v=f.point(d);
            pieces.push_back(Solid::face(p,q,u,r.kind,r.marks));
            pieces.push_back(Solid::face(u,v,p,r.kind,r.marks));
        });
        // Reserve the wheel's swept volume for walking. A pin ray
        // should still pass through the empty space between two trays.
        for(auto& n:page.wheels){
            auto a=n.axle-n.side()*(Noria::reach+.5f*Noria::tray.x);
            auto b=n.axle+n.side()*.262f;
            motion.push_back(Solid::cylinder(f.point(a),f.point(b),n.radius+.761f,Kind::Rail));
        }
        // Allow for an entire delivery cycle on the way to a distant
        // mark. The porter's track is reserved just like the wheel, and
        // only the live car obstructs the sightline when placing the pin.
        for(const auto& cart:page.porters){
            V base=cart.floor+Y*.883f;
            motion.emplace_back(f.point(base),Porter::size+Z*(2*Porter::outer),f.b,Kind::Rail);
        }
        for(const auto& lift:page.bales)motion.push_back(lift.boundary().placed(f));
        for(auto &s:page.lifts)lifts.emplace_back(s,f);
        for(auto s:page.fields){
            s.at=f.point(s.at);s.axis=f.b*s.axis;s.outlet=f.b*s.outlet;
            fields.push_back(s);
        }
        divide(0,pieces.size());
    }
    void gather(V p,float d,std::vector<const Solid*>& bin,int i=0)const{
        const auto& n=tree[i];
        if(!n.near(p,d))return;
        if(n.left){gather(p,d,bin,n.left);gather(p,d,bin,n.right);return;}
        for(size_t j=n.first;j<n.last;j++)if(pieces[j].near(p,d))bin.push_back(&pieces[j]);
    }
    void shoot(V p,V dir,RayHit& hit,int i=0)const{
        const auto& n=tree[i];
        if(Bounds::entry(p,dir,n.low,n.high,hit.t)>hit.t)return;
        if(n.left){shoot(p,dir,hit,n.left);shoot(p,dir,hit,n.right);return;}
        if(auto h=ray(p,dir,hit.t,{pieces.data()+n.first,n.last-n.first}))hit=h;
    }
};

struct Atlas {
    static constexpr float sight=1770.f;
    double clock;
    u32 aboard;
    Cell origin;
    u64 seed;
    const std::atomic<u64>* serial=nullptr;
    u64 generation=0;
    bool stopped()const{return serial&&serial->load(std::memory_order_relaxed)!=generation;}
    using Group=std::vector<std::pair<Cell,const Page*>>;
    std::unordered_map<Cell,Page,Hasher> pages;
    std::unordered_map<Cell,Group,Hasher> groups;
    using Bin=std::vector<const Solid*>;
    std::unordered_map<Cell,Bin,Hasher> bins;
    explicit Atlas(const Request& r,const std::atomic<u64>* s=nullptr):clock(r.clock),aboard(r.aboard),origin(r.origin),seed(r.seed),serial(s),generation(r.generation){}
    static Cell tile(V p,float size){
        return {i64(floorf(p.x/size)),i64(floorf(p.y/size)),i64(floorf(p.z/size))};
    }
    static V center(Cell c,float size){return {(float(c.x)+.5f)*size,(float(c.y)+.5f)*size,(float(c.z)+.5f)*size};}
    V vertical(V p)const{return Weir::read(origin,p,seed).axes.y;}
    // A ray can hit the far side of a fold before the nearer street.
    // Start the gravity lookup in the block that actually caught the ray.
    V vertical(V p,Cell owner)const{
        if(owner.y)return vertical(p);
        auto f=Fold::frame(origin,owner);
        return f.b*Weir::read(owner,f.local(p),seed).axes.y;
    }
    const Page& page(Cell id){return pages.try_emplace(id,origin,id,seed).first->second;}
    const Group& around(V pos){
        auto key=tile(pos,24.f);
        auto [it,newly]=groups.try_emplace(key);
        if(!newly)return it->second;
        auto& group=it->second;
        V p=center(key,24.f);
        auto add=[&](Cell id,Frame3 at){
            auto d=abs3(at.local(p));
            if(d.x>121.f||d.z>156.f||stopped())return;
            auto& slot=page(id);
            if(slot.tree.front().near(p,33.f)||!slot.lifts.empty()||!slot.fields.empty())group.emplace_back(id,&slot);
        };
        auto base=Weir::read(origin,p,seed).cell;
        for(int x=-1;x<=1;x++)for(int z=-2;z<=2;z++){
            auto id=base+Cell{x,0,z};
            add(id,Fold::frame(origin,id));
        }
        Weir::patches(origin,p,33.f,seed,add);
        Cradle::patches(origin,p,33.f,seed,add);
        return group;
    }
    const Bin& nearby(V p){
        auto key=tile(p,3.f);
        auto [it,fresh]=bins.try_emplace(key);
        if(fresh){
            V mid=center(key,3.f);
            for(auto& [id,slot]:around(mid)){
                slot->gather(mid,3.89f,it->second);
                for(auto& obstacle:slot->motion)
                    if(obstacle.near(mid,3.89f))it->second.push_back(&obstacle);
            }
        }
        return it->second;
    }
    RayHit segment(V p,V dir,float t){
        RayHit best{{},{},t};
        auto& shapes=nearby(p+dir*(t*.5f));
        for(auto s:shapes){
            if(!s->near(p+dir*(t*.5f),.5f*t+.002f))continue;
            if(auto h=ray(p,dir,best.t,{s,1}))best=h;
        }
        return best;
    }
    bool free(V p,V up,float clearance=height,float r=radius+.025f){
        V mid=p+up*(clearance*.5f);
        for(auto s:nearby(mid)){
            if(!s->near(mid,clearance*.53f))continue;
            Contact hit=collide(p,up,clearance,r,*s);
            if(hit.depth>.014f&&!(dot(hit.n,up)>.695f&&hit.depth<.168f))return false;
        }
        return true;
    }
    Pin pick(V p,V dir){
        struct Sight {Cell id;float depth;};
        std::vector<Sight> visible;
        auto consider=[&](Cell id,Frame3 frame){
            V d=frame.local(p),v=frame.b.local(dir);
            V scale=id.y==0?V{74,0,118}:V{105,0,108};
            float t=Bounds::entry(d,v,-scale-Y*(id.y?115.f:311.f),scale+Y*(id.y?146.f:227.f),sight);
            if(t<sight)visible.push_back({id,t});
        };
        for(int z=-74;z<=74;z++){
            Cell row=origin+Cell{0,0,z};
            Frame3 f=Fold::frame(origin,row);
            if(len2(f.p-p)>sq(sight+499.f))continue;
            for(int x=-24;x<=24;x++){
                f.p.x=span.x*x;
                consider(row+Cell{x,0,0},f);
            }
        }
        Weir::patches(origin,p,sight,seed,consider);
        Cradle::patches(origin,p,sight,seed,consider);
        std::sort(visible.begin(),visible.end(),[](auto a,auto b){return a.depth<b.depth;});
        RayHit hit{{},{},sight};
        Cell owner{};
        for(auto a:visible){
            if(a.depth>hit.t||stopped())break;
            float before=hit.t;
            page(a.id).shoot(p,dir,hit);
            if(hit.t<before)owner=a.id;
        }
        if(clock>=0){
            Pin ferry{};
            Siphon::traffic(origin,p,clock,clock,hit.t,[&](const Siphon::Coach& coach){
                auto hull=coach.hull();
                if(auto on=ray(p,dir,hit.t,{&hull,1})){
                    hit.t=on.t;
                    Cell next=coach.trip.from>0?Siphon::tail:Siphon::head;
                    auto f=Fold::frame(origin,next);
                    V point=f.point(Siphon::island(-coach.trip.from));
                    ferry={point,f.b.y,next,true,on.point};
                }
            });
            Tramway::traffic(origin,p,clock,clock,seed,std::min(365.f,hit.t),[&](const Tramway::Car& car){
                car.parts([&](Solid hull){
                    auto on=ray(p,dir,hit.t,{&hull,1});
                    if(!on)return;
                    hit.t=on.t;
                    auto here=Fold::nearest(origin,car.frame.p);
                    auto stop=Tramway::lastStop(here,car.line,clock,seed);
                    auto next=Tramway::after(stop);
                    int side=p.x<car.frame.p.x?-1:1;
                    auto f=Fold::frame(origin,next);
                    V goal=f.point(Tramway::doorstep(next,seed,side));
                    ferry={goal,f.b.y,next,true,on.point,{},true,true};
                });
            });
            if(ferry.valid)return ferry;
        }
        if(!hit)return {};
        V up=vertical(hit.point,owner);
        V target=hit.point;
        if(dot(hit.normal,up)<.55f){
            const auto& s=*hit.hit;
            if(s.form==Solid::Form::Box){
                float dy=dot(s.c-target,up);
                for(int k=0;k<3;k++)dy+=fabsf(dot(s.b.axis(k),up))*component(s.r,k);
                if(dy<7.25f)target+=up*(dy+.014f)-hit.normal*.53f;
                else target+=hit.normal*.84f;
            }else target+=hit.normal*.63f;
        }
        return {target,up,owner,true,hit.point,hit.normal};
    }
};
} // namespace gs::routes
