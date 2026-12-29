#pragma once
#include "shortcuts.hpp"
#include "gallery.hpp"
#include <optional>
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
    // On a receiving floor both sides of the shaft have stairs. Use
    // the side facing the trip, even when the mark is in the centre bay.
    Cell landing(Cell id,V other)const{
        if(imod(id.x,5)==3&&Cradle::foundation(id,atlas.seed)){
            auto root=Fold::frame(atlas.origin,id);
            id.x+=root.local(other).x<0?-1:1;
        }
        return id;
    }
    static const std::vector<V>& flight(const PublicStair& stair,V p){
        if(!stair.down.empty()&&fabsf(stair.down.back().y-p.y)<fabsf(stair.up.back().y-p.y))
            return stair.down;
        return stair.up;
    }
    // The flight is recorded in the generator's own frame. Trace its
    // actual landings in either direction, including the return at the
    // bottom of a stair when starting part way up.
    bool follow(Atlas& chart,Frame3 f,const std::vector<V>& line,int first,int last){
        int direction=first<last?1:-1;
        for(int k=first;k!=last;k+=direction){
            V a=line[k],b=line[k+direction];
            bool slope=fabsf(a.y-b.y)>.161f;
            int n=std::max(1,int(ceilf(len(a-b)/1.144f)));
            for(int j=1;j<=n;j++){
                V p=lerp(a,b,float(j)/n);
                if(atlas.stopped()||!chart.free(p+Y*.086f,Y,height-.078f,radius))return false;
                append({f.point(p),f.b*chart.vertical(p),Move::Walk,{},{},0,slope?Kind::Stair:Kind::Grate});
            }
        }
        return true;
    }
    static int stopAt(const std::vector<V>& line,V p){
        int stop=int(line.size())-1;
        float dist=std::min(sq(1.61f),len2(p-line.back()));
        for(int k=1;k<int(line.size())-1;k++){
            float d=len2(p-line[k]);
            if(d<dist){dist=d;stop=k;}
        }
        return stop;
    }
    // On a through gallery a marker can lie halfway along a flight,
    // or off one of the landings. Keep the junctions leading there.
    static std::vector<V> stairsTo(const PublicStair& stair,V p,V outside={}){
        if(stair.branches.empty()){
            auto& line=flight(stair,p);
            return {line.begin(),line.begin()+stopAt(line,p)+1};
        }
        auto route=Gallery(stair).between(stair.up.front(),p);
        if(stair.streetDoors.empty())return route;
        auto cost=[&](const std::vector<V>& line){
            if(line.empty())return 1.e12f;
            float d=len(line.front()-outside);
            for(size_t k=1;k<line.size();k++)d+=len(line[k]-line[k-1]);
            return d;
        };
        for(auto door:stair.streetDoors){
            auto other=Gallery(stair).between(door,p);
            if(cost(other)<cost(route))route=std::move(other);
        }
        return route;
    }
    // Compare both doors of a tall building. The fire stair may be
    // much closer to the runner, or the car may have just left.
    struct Service {
        V low{},high{},axis{};
        const Placed<LiftCar>* car=nullptr;
        explicit operator bool()const{return car;}
        V landing(bool upper)const{return (upper?high:low)+axis*2.72f;}
        Step ride(bool down)const{
            return {landing(!down),car->pose.b*car->face.y,Move::Lift,down?high:low,axis,1.65f};
        }
    };
    Service service(Frame3 f,const PublicStair& stair,const std::vector<V>& line){
        int join=stair.cage;
        if(join<0||join>=int(line.size())||len2(line[join]-stair.up[join])>sq(.36f))return {};
        V deck=f.point(line[join]);
        for(auto [id,page]:atlas.around(deck))for(auto& car:page->lifts){
            V base=car.pose.point(car.foot);
            V crown=car.pose.point(car.foot+car.face.y*car.rise);
            Service entry{base,crown,car.pose.b*car.face.x,&car};
            if(len2(entry.landing(true)-deck)<sq(3.11f)&&
               fabsf(dot(f.b.y,base-f.point(line.front())))<.46f)return entry;
        }
        return {};
    }
    bool arrive(V from,V door,int budget){
        auto id=Weir::read(atlas.origin,door,atlas.seed).cell;
        if(len2(door-from)<sq(.5f)){
            append({from,atlas.vertical(from)});
            return true;
        }
        return reach(from,{door,atlas.vertical(door),id,true,door,{},true},budget,false)&&
            !course.steps.empty()&&len2(course.steps.back().p-door)<sq(.78f);
    }
    // Estimate the effort on each flight, including real height gained.
    static float climb(const std::vector<V>& line,int last,bool down){
        float dt=0;
        for(int k=1;k<=last;k++){
            V d=line[k]-line[k-1];
            dt+=len(d)/(fabsf(d.y)<.16f?10.12f:down?7.63f:6.37f);
        }
        return dt;
    }
    // The lift of a residential court is on an outside balcony. Compare
    // both walks, including the approach at either end of the ride. No
    // car is summoned by a marker and either wing can be reached on foot.
    bool across(Atlas& chart,Frame3 f,const PublicStair& stair,const std::vector<V>& line,
                int first,int last){
        auto stairs=[&](){return follow(chart,f,line,first,last);};
        if(stair.upperStop.y<=stair.lowerStop.y||fabsf(line[first].y-line[last].y)<9.f)return stairs();
        bool down=line[first].y>line[last].y;
        auto enter=down?stair.upperStop:stair.lowerStop;
        auto exit=down?stair.lowerStop:stair.upperStop;
        auto near=Gallery(stair).between(line[first],enter);
        auto far=Gallery(stair).between(exit,line[last]);
        if(near.empty()||far.empty()||len2(near.back()-enter)>.01f||len2(far.front()-exit)>.01f)return stairs();
        double now=atlas.clock+duration(course,atlas.clock);
        float approach=climb(near,int(near.size())-1,down);
        float tail=climb(far,int(far.size())-1,down);
        float walk=climb(line,std::max(first,last),down);
        auto& page=atlas.page(chart.origin);
        for(auto& car:page.lifts){
            V low=car.pose.point(car.foot);
            V high=car.pose.point(car.foot+car.face.y*car.rise);
            Service lift{low,high,car.pose.b*car.face.x,&car};
            if(len2(lift.landing(false)-f.point(stair.lowerStop))>.01f||
               len2(lift.landing(true)-f.point(stair.upperStop))>.01f)continue;
            float ride=approach+car.passage(now+approach,down)+tail;
            if(ride+.625f>=walk)return stairs();
            Plot passage(atlas);
            if(!passage.follow(chart,f,near,0,int(near.size())-1))return stairs();
            passage.append(lift.ride(down));
            if(!passage.follow(chart,f,far,0,int(far.size())-1))return stairs();
            for(auto& s:passage.course.steps)append(s);
            return true;
        }
        return stairs();
    }
    // Route from a work floor back to the street. The rest of the
    // journey can use a different stair, possibly in a different chart.
    bool fromStairs(V from,Pin pin,int budget){
        if(budget<1200||atlas.stopped())return false;
        bool close=len2(from-pin.p)<sq(63.f);
        if(close&&fabsf(dot(from-pin.p,pin.up))<8.f)return false;
        auto id=Weir::read(atlas.origin,from,atlas.seed).cell;
        if(id.y)return false;
        id=landing(id,pin.p);
        auto f=Fold::frame(atlas.origin,id);
        V start=f.local(from);
        if(fabsf(start.y-Borough::street)<2.4f||fabsf(start.z)>52.f)return false;
        if(id==district(pin)&&(fabsf(f.local(pin.p).y-Borough::street)>2.4f||
            atlas.page(id).entrance.branches.empty()))return false;
        if(Cradle::foundation(id,atlas.seed)){
            auto q=f.local(pin.p);
            if(q.y>Cradle::terrace-2.f&&fabsf(q.x)<222.f&&fabsf(q.z)<222.f)return false;
        }
        auto& stair=atlas.page(id).entrance;
        if(!stair||(close&&stair.branches.empty()))return false;
        if(!stair.branches.empty()&&fabsf(f.local(pin.p).y-Borough::street)>2.4f){
            auto near=stairsTo(stair,f.local(pin.p));
            if(!near.empty()&&len2(near.back()-f.local(pin.p))<sq(12.f))return false;
        }
        auto line=stairsTo(stair,start,f.local(pin.p));
        if(line.empty())return false;
        int first=int(line.size())-1;
        V end=line[first];
        if(fabsf(end.y-start.y)>5.f||len2(start-end)>sq(stair.branches.empty()?122.f:10.f))return false;
        Atlas chart({id,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
        Plot trip(atlas);
        if(len2(start-end)>sq(.47f)){
            Search local(chart);
            auto access=local.find(start,{end,Y,id,true,end},std::min(budget,7200));
            visited+=local.visited;
            if(!trip.extend(access,f))return false;
        }else trip.append({from,atlas.vertical(from)});
        if(auto lift=service(f,stair,line)){
            Plot car(atlas);
            car.append({f.point(end),f.b.y});
            if(car.follow(chart,f,line,first,stair.cage)){
                car.append({lift.landing(true),f.b.y});
                car.append(lift.ride(true));
                double now=atlas.clock+duration(course,atlas.clock)+trip.course.length/10.7f;
                auto cost=[&](V p){return len(pin.p-p)/10.7f;};
                float ride=duration(car.course,now)+cost(lift.landing(false));
                float walk=climb(line,first,true)+cost(f.point(line.front()));
                if(ride+.625f<walk&&car.reach(lift.landing(false),pin,budget,false)){
                    for(auto& s:trip.course.steps)append(s);
                    for(auto& s:car.course.steps)append(s);
                    visited+=car.visited;return true;
                }
                visited+=car.visited;
            }
        }
        if(!trip.across(chart,f,stair,line,first,0))return false;
        bool ok=trip.reach(f.point(line.front()),pin,budget,false);
        visited+=trip.visited;
        if(!ok)return false;
        for(auto& s:trip.course.steps)append(s);
        return true;
    }
    // From a landing, stay on the upper gallery. Only a short local
    // approach through clear space is allowed onto its nearest flight.
    bool above(Atlas& chart,Frame3 f,const PublicStair& stair,V from,V goal,Path& finish,int budget){
        V foot=f.local(from);
        if(fabsf(foot.y-Borough::street)<1.4f||stair.branches.empty())return false;
        auto link=Gallery(stair).between(foot,goal);
        if(link.size()<2||len2(foot-link.front())>sq(6.37f))return false;
        Plot segment(atlas);
        if(len2(foot-link.front())>sq(.518f)){
            Search search(chart);
            auto enter=search.find(foot,{link.front(),Y,chart.origin,true,link.front()},std::min(3700,budget));
            visited+=search.visited;
            if(!segment.extend(enter,f))return false;
        }else segment.append({from,atlas.vertical(from)});
        if(!segment.across(chart,f,stair,link,0,int(link.size())-1))return false;
        if(finish.arrived&&!segment.extend(finish,f))return false;
        for(auto& s:segment.course.steps)append(s);
        return true;
    }
    // Separate the public street from the final storeys of the journey.
    // Steering round a vertical switchback by distance to the roof alone
    // can spend the whole search on the pavement under the destination.
    bool viaStairs(V from,Pin pin,int budget){
        if(pin.ticket||pin.owner.y||budget<1200||len2(from-pin.p)<sq(33.f))return false;
        auto id=landing(district(pin),from);
        if(id.y)return false;
        auto f=Fold::frame(atlas.origin,id);
        V goal=f.local(pin.p);
        if(fabsf(goal.y-Borough::street)<2.09f||fabsf(goal.x)>124||fabsf(goal.z)>127)return false;
        if(Cradle::foundation(id,atlas.seed)){
            auto q=f.local(from);
            if(q.y>Cradle::terrace-2.f&&fabsf(q.x)<222.f&&fabsf(q.z)<222.f)return false;
        }
        auto& stair=atlas.page(id).entrance;
        if(!stair||atlas.stopped()||(stair.branches.empty()&&fabsf(goal.z)>61.f))return false;
        auto line=stairsTo(stair,goal,f.local(from));
        int last=int(line.size())-1;
        if(last<=0)return false;
        V start=line.front(),end=line[last];
        // The mill's interior has a separate system of stairs. Do not
        // send an indoor journey out to a distant fire escape.
        if(!stair.branches.empty()&&len2(end-goal)>sq(10.f)){
            if(stair.cage>=0||!pin.facade())return false;
            // The blank end wall may be closer to the public door or
            // the basement quay than to a landing in the stairwell.
            line=flight(stair,goal);
            last=int(line.size())-1;
            start=line.front();end=line.back();
        }
        if(stair.branches.empty()&&len2(end-f.local(from))<sq(30.f)&&len2(start-f.local(from))>sq(20.f))return false;
        Atlas chart({id,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
        Path finish;
        if(len2(end-goal)>sq(.45f)&&
           (stair.branches.empty()||!pin.facade()||len2(end-f.local(pin.target))>sq(5.f))){
            Search steps(chart);
            finish=steps.find(end,pin.local(f),std::min(7300,budget));
            visited+=steps.visited;
            if(!finish.arrived||atlas.stopped())return false;
        }
        if(above(chart,f,stair,from,goal,finish,budget))return true;
        Plot road(atlas);
        V door=f.point(start);
        bool ok=stair.branches.empty()?
            road.reach(from,{door,f.b.y,id,true,door,{},true},budget,false)&&
                !road.course.steps.empty()&&len2(road.course.steps.back().p-door)<sq(.78f):
            road.arrive(from,door,budget);
        visited+=road.visited;
        int first=0;
        if(auto lift=service(f,stair,line)){
            Plot car(atlas);
            if(car.arrive(from,lift.landing(false),budget)){
                double now=atlas.clock+duration(course,atlas.clock);
                float walk=duration(road.course,now)+climb(line,stair.cage,false);
                float approach=duration(car.course,now);
                float ride=approach+lift.car->passage(now+approach,false);
                if(!ok||ride+.625f<walk){
                    car.append(lift.ride(false));
                    car.append({f.point(line[stair.cage]),f.b.y});
                    road.course=std::move(car.course);
                    first=stair.cage;
                    ok=true;
                }
            }
            visited+=car.visited;
        }
        if(!ok||!road.across(chart,f,stair,line,first,last))return false;
        if(finish.arrived&&!road.extend(finish,f))return false;
        for(auto& s:road.course.steps)append(s);
        return true;
    }
    // A wall step needs a run perpendicular to the face. A shortest
    // path on the pavement tends to meet the last foothold sideways.
    bool wallStep(V start,Pin pin,int budget){
        if(pin.ticket||pin.owner.y||budget<560||atlas.stopped())return false;
        auto frame=Fold::frame(atlas.origin,pin.owner);
        V goal=frame.local(pin.p);
        if(fabsf(goal.y-(Borough::street+PublicStair::rise))>.212f)return false;
        auto& shelter=atlas.page(pin.owner).entrance.cover;
        V n=shelter.out,side=cross(Y,n),d=goal-shelter.center;
        if(!shelter.half.x||fabsf(d.x)>shelter.half.x||fabsf(d.z)>shelter.half.z)return false;
        auto local=frame.local(start);
        if(fabsf(local.y-goal.y)<.56f&&fabsf(local.x-shelter.center.x)<=shelter.half.x&&
           fabsf(local.z-shelter.center.z)<=shelter.half.z)return false;
        V edge=shelter.edge;
        float line=std::clamp(dot(goal-edge,side),-.808f,.808f);
        edge+=side*line;
        V up=frame.b.y;
        auto at=[&](float gap){
            V base=frame.point(edge+n*gap-Y*PublicStair::rise);
            return atlas.segment(base+up*1.34f,-up,2.55f);
        };
        Plot link(atlas);
        // At a waterside stop the last metre of the normal approach
        // can lie past the outside guard. End the run-up at the rail.
        for(float gap:{5.344f,4.36f,3.727f,2.759f,1.806f,1.408f}){
            auto floor=at(gap);
            if(!floor||dot(floor.normal,up)<.821f||!atlas.free(floor.point+up*.094f,up,height-.06f)){
                if(gap>3.74f&&link.course.steps.empty())continue;
                return false;
            }
            link.append({floor.point,up,Move::Walk,{},{},0,floor.hit->kind});
        }
        auto& approach=link.course.steps;
        V lip=frame.point(edge),out=frame.b*n;
        V push=lip+out*.469f;
        for(int i=0;i<10;i++)if(!atlas.free(push-up*(.344f*i),up,height))return false;
        V top=lip-out*1.236f;
        if(!atlas.free(top+up*.11f,up))return false;
        link.append({top,up,Move::Ascent,lip,frame.b*side,1.052f,Kind::Cladding});
        Search remaining(atlas);
        if(!remaining.walk(top,pin.p,up))return false;
        int count=int(ceilf(len(top-pin.p)/.991f));
        for(int j=1;j<=count;j++)link.append({lerp(top,pin.p,float(j)/count),up,Move::Walk,{},{},0,Kind::Cladding});
        Plot road(atlas);
        bool ok=road.arrive(start,approach.front().p,budget);
        visited+=road.visited;
        if(!ok)return false;
        for(auto& s:road.course.steps)append(s);
        for(auto& s:approach)append(s);
        return true;
    }
    bool reach(V start,Pin pin,int budget,bool depart=true){
        if(len2(start)>sq(362.f)){
            // A local chart keeps both the metre bins and the vertical
            // probes aligned with the street at a distant connection.
            Cell here=Weir::read(atlas.origin,start,atlas.seed).cell;
            auto f=Fold::frame(atlas.origin,here);
            if(here!=atlas.origin&&len2(f.local(start))<sq(203.f)){
                Atlas world({here,atlas.seed,{},{},{},{},atlas.generation,atlas.clock+duration(course,atlas.clock)},atlas.serial);
                Plot segment(world);
                bool good=segment.reach(f.local(start),
                    pin.local(f),budget,depart);
                for(auto s:segment.course.steps){
                    s.p=f.point(s.p);s.up=f.b*s.up;
                    s.edge=f.point(s.edge);s.side=f.b*s.side;
                    append(s);
                }
                visited+=segment.visited;
                return good;
            }
        }
        if(wallStep(start,pin,budget))return true;
        // The Lantern's upper gallery continues into adjoining blocks.
        // Probe that short, level connection before going down to the
        // receiving street and climbing the next building.
        auto fromCell=Weir::read(atlas.origin,start,atlas.seed).cell;
        bool gallery=Cradle::foundation(fromCell,atlas.seed)||Cradle::foundation(district(pin),atlas.seed);
        // The heat mains join the foundry to the gardens at roof
        // height. Try the crossing before descending either stairwell.
        auto endCell=district(pin);
        bool pipes=(fromCell==BellCourt::first&&endCell==Stillhouse::first)||
                   (fromCell==Stillhouse::first&&endCell==BellCourt::first);
        if(pipes&&Fold::frame(atlas.origin,fromCell).local(start).y>Borough::street+5.f&&
           Fold::frame(atlas.origin,endCell).local(pin.p).y>Borough::street+5.f){
            gallery=true;
            // Use the actual switchbacks to change levels, then walk the
            // short link to the gardens. A grid search at this height can
            // see the next landing through the rails on the level below.
            bool leaving=fromCell==BellCourt::first;
            auto f=Fold::frame(atlas.origin,BellCourt::first);
            V gate=f.point(BellCourt::landing);
            float h=f.local(leaving?start:pin.p).y;
            if(budget>=1400&&fabsf(h-BellCourt::landing.y)>7.f){
                Pin door{gate,f.b.y,BellCourt::first,true,gate,{},true};
                Plot stairs(atlas);
                bool ok=stairs.viaStairs(leaving?start:gate,leaving?door:pin,budget);
                visited+=stairs.visited;
                if(ok){
                    Search walk(atlas);
                    auto link=walk.find(leaving?gate:start,leaving?pin:door,budget);
                    visited+=walk.visited;
                    if(link.arrived&&!link.steps.empty()){
                        if(!leaving)extend(link,{});
                        for(auto& step:stairs.course.steps)append(step);
                        if(leaving)extend(link,{});
                        return true;
                    }
                }
            }
        }
        auto publicWay=[&](){return (depart&&fromStairs(start,pin,budget))||viaStairs(start,pin,budget);};
        if(!gallery&&publicWay())return true;
        Search search(atlas);
        bool longHaul=len2(start-pin.p)>sq(142.f)||fabsf(dot(pin.p-start,pin.up))>9.f;
        Path local;
        Cell far=Weir::read(atlas.origin,pin.p,atlas.seed).cell;
        // The first pass over a tall block normally follows its public
        // stairs. Try the duct as well when the pin is on its upper walk.
        if(longHaul&&fromCell==far&&dot(pin.p-start,pin.up)>4.5f){
            for(auto& field:atlas.page(far).fields){
                if(len2(field.outlet)<1.f||len2(field.at+field.outlet-pin.p)>sq(23.f))continue;
                Search ascent(atlas);
                auto via=ascent.find(start,pin,std::min(budget,3800));
                visited+=ascent.visited;
                if(via.arrived)local=std::move(via);
                break;
            }
        }
        // On very long turns, frame the search in the flatter survey.
        // A tangent search from the inclined end can head for the
        // foundation below the street before it finds a usable bank.
        if(longHaul&&len2(start-pin.p)>sq(259.f)&&
           Fold::section(Fold::phase(atlas.origin)).c+.113<Fold::section(Fold::phase(far)).c){
            auto f=Fold::frame(atlas.origin,far);
            Atlas reverse({far,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
            Search back(reverse,true);
            V end=f.local(start);
            local=back.find(f.local(pin.p),Pin{end,reverse.vertical(end),{},true,end},budget);
            visited+=back.visited;
            if(local.arrived){
                std::reverse(local.steps.begin(),local.steps.end());
                for(auto &s:local.steps){s.p=f.point(s.p);s.up=f.b*s.up;}
            }
        }
        if(longHaul&&!local.arrived&&!atlas.stopped()){
            Search first(atlas,true);
            bool inward=dot(pin.p-start,pin.up)<-42.f&&len2(pin.p-start)>sq(608.f);
            if(inward){
                // On a deep bend begin on the concave side. A straight
                // chord from above can keep expanding along a false rim.
                local=first.find(pin.p,Pin{start,atlas.vertical(start),{},true,start},budget);
                if(local.arrived)std::reverse(local.steps.begin(),local.steps.end());
            }else local=first.find(start,pin,budget);
            visited+=first.visited;
            // On stacked landings the top-down probes can miss a narrow
            // return flight and exit the building. Trace the same stairs
            // uphill before sending the runner out to the street.
            if(local.arrived&&!inward&&!atlas.stopped()&&fromCell==far&&
               dot(start-pin.p,pin.up)>9.f&&len2(start-pin.p)<sq(46.f)&&
               local.length>std::max(61.f,3.92f*len(start-pin.p))){
                Search uphill(atlas,true);
                auto stairs=uphill.find(pin.p,{start,atlas.vertical(start),{},true,start},
                                        std::min(budget,6400));
                visited+=uphill.visited;
                if(stairs.arrived&&stairs.length+2.f<local.length){
                    std::reverse(stairs.steps.begin(),stairs.steps.end());
                    local=std::move(stairs);
                }
            }
        }
        if(!local.arrived&&!atlas.stopped()){
            local=search.find(start,pin,budget);
            visited+=search.visited;
        }
        // A turn in mid-jump can be far harder than the two individual
        // strides. Compare it with a connected route around the corner.
        bool blind=false,balancing=false;
        auto& v=local.steps;
        auto tangent=[&](size_t k){return norm(reject(v[k].p-v[k-1].p,v[k].up));};
        int previousJump=-5;
        for(size_t k=1;k<v.size()&&local.arrived;k++){
            if(v[k].move==Move::Drop&&dot(v[k].p-v[k-1].p,v[k].up)< -2.81f){
                blind=true;
                balancing=v[k].material==Kind::Pipe;
                break;
            }
            if(v[k].move==Move::Walk||v[k].move==Move::Lift)continue;
            // A hand plant takes some of the approach speed. A long
            // gap just beyond a low rail is easier as a running jump
            // through the gate beside it.
            if(v[k].move==Move::Vault&&len2(v[k].p-v[k].edge)>sq(3.64f)){
                blind=true;break;
            }
            if(int(k)-previousJump<4){blind=true;break;}
            previousJump=int(k);
            float in=k>=2?dot(tangent(k),tangent(k-1)):1.f;
            float out=k+1<v.size()?dot(tangent(k),tangent(k+1)):1.f;
            // Two searches can meet right at the landing. A short step
            // at the join must not hide a reversal onto the next stair.
            bool returns=k+2<v.size()&&len2(v[k+1].p-v[k].p)<sq(1.24f)&&
                         dot(tangent(k),tangent(k+2))<.23f;
            if(in<.29f||out<.27f||(in<.77f&&out<.77f)||returns){
                blind=true;break;
            }
        }
        if(blind&&!longHaul&&!atlas.stopped()){
            Search stairs(atlas,true);
            Path other=stairs.find(start,pin,std::min(budget,14500));
            visited+=stairs.visited;
            // A narrow cylinder can support a landing, but for a steep
            // descent prefer the stairs if they are close by.
            float spare=balancing?83.f:13.f;
            if(other.arrived&&other.length<local.length*1.306f+spare)local=std::move(other);
        }
        if(gallery&&!local.arrived&&!atlas.stopped()&&publicWay())return true;
        for(auto s:local.steps)append(s);
        return local.arrived;
    }
    // Probe both ramps in the direction of travel. If the receiving
    // floor is blocked, keep the open water route around the yard.
    bool acrossQuay(Bank entry,const Wetland& wet,const RiverWard& yard,float direction){
        auto f=entry.base*yard.frame(entry.wall);
        V up=f.b.y,axis=f.b.z*(-direction*yard.bank);
        bool gate=yard.crossing==RiverWard::Shutter;
        bool gap=yard.crossing==RiverWard::Raceway;
        bool wall=yard.trade==RiverWard::Filter;
        bool rail=yard.trade==RiverWard::Vats;
        float launch=gap?yard.gap+.841f:3.686f;
        float clear=wall?yard.gap+2.377f:gap?5.51f:4.312f;
        Search survey(atlas);
        std::vector<Step> deck;
        auto walk=[&](float a,float b){
            int n=int(ceilf((b-a)/1.12f));
            for(int i=0;i<=n;++i){
                float d=lerp(a,b,float(i)/n);
                float slope=sat((fabsf(d)-yard.apron)/(yard.toe-yard.apron));
                V foot=f.p+axis*d+up*std::max(0.f,lerp(yard.deck,-.21f,slope));
                if(wall)foot+=f.b.x*(yard.runner*ease(20.92f,9.821f,fabsf(d)));
                if(rail)foot+=f.b.x*(yard.railSide*ease(3.238f,8.69f,d)*ease(yard.join,22.f,d));
                if(fabsf(d)>yard.toe){
                    V bed=entry.base.point(wet.place(yard.mid+d*direction,yard.line).p);
                    foot=lerp(foot,bed,ease(yard.toe,yard.join,fabsf(d)));
                }
                auto h=survey.drop(foot,up,1.23f,1.94f);
                if(!survey.standing(h,up))return false;
                deck.push_back({h.point,up,Move::Walk,{},{},0,h.hit->kind});
            }
            return true;
        };
        if(!walk(-yard.join+.81f,-launch))return false;
        size_t contact=deck.size();
        if(!walk(clear,rail?yard.head-3.211f:yard.join-.81f))return false;
        if(rail){
            // Meet the down rail in stride. Its last point is the
            // runout on the far bank, beyond the low end of the ramp.
            size_t on=deck.size();
            if(!walk(yard.tail+2.137f,yard.join-.81f))return false;
            V a=f.p+up*(yard.deck+yard.seat)+f.b.x*yard.railSide+axis*yard.head;
            V span=axis*(yard.tail-yard.head)-up*yard.drop();
            auto lip=atlas.segment(a+span*.184f+up*.27f,-up,.491f);
            if(!lip||lip.hit->kind!=Kind::Rail)return false;
            deck[on]={deck[on].p,up,Move::Rail,a,norm(span),len(span),Kind::Rail};
        }
        auto& exit=deck[contact];
        exit.side=f.b.x;exit.width=2.17f;
        V floor=f.p+up*yard.deck;
        if(wall){
            // Check the entire working face, not just the takeoff and
            // the receiving edge. The shoulder must have continuous
            // purchase above the channel from either direction.
            exit.move=Move::Wall;
            exit.edge=floor+f.b.x*yard.sluice+up*1.71f;
            exit.width=yard.gap;
            for(int i=0;i<=15;i++){
                V q=floor+axis*lerp(-yard.gap,yard.gap,i/15.f)+f.b.x*yard.runner;
                V shoulder=q+up*2.361f;
                auto h=atlas.segment(shoulder,-f.b.x,.597f);
                if(!h||dot(h.normal,f.b.x)<.992f||!atlas.free(q+up*1.751f,up))return false;
            }
        }else if(gap){
            exit.move=Move::Jump;
            exit.edge=floor-axis*yard.gap;
            for(int i=0;i<=10;i++){
                float t=.1f*i;
                V foot=floor+axis*lerp(-launch,clear,t)+up*(.083f+4.f*t*(1.f-t)*1.36f);
                if(!atlas.free(foot,up))return false;
            }
        }else{
            auto touch=atlas.segment(floor+up*(gate?.39f:1.61f),gate?up:-up,1.28f);
            if(!touch||touch.hit->kind!=(gate?Kind::Gate:Kind::Vault))return false;
            exit.move=gate?Move::Slide:Move::Vault;
            exit.edge=touch.point;exit.material=touch.hit->kind;
        }
        for(auto& s:deck)append(s);
        return true;
    }

    // The wet street and the ropewalk share a postal address. Transfer
    // at a real stair or a transverse span, never by dropping a marker
    // through the upper floor onto the path under it.
    struct Arcade {
        Ropewalk block;
        float distance=0;
        bool upper=false;
        explicit operator bool()const{return block.half>0;}
        float stair()const{return block.mid-((block.pattern&1)?12.73f:-12.73f);}
    };
    Arcade arcade(const Bank& bank)const{
        const auto& w=bank.wall;
        auto q=bank.focus;
        if(q.distance<w.shoulder()||q.distance>w.length()-w.shoulder())return {};
        auto a=Ropewalk::plan(w,atlas.seed,Ropewalk::row(w,q.distance));
        if(!a.half)return {};
        float h=a.level(a.mid-q.distance);
        bool across=a.span()&&fabsf(a.reach()-q.distance)<3.07f&&q.side< -25.f&&q.lift>h-2.91f;
        bool high=q.side< -84.f&&q.lift>h-2.03f;
        float d=across?a.reach():q.distance;
        float edge=a.mid-a.cut;
        if(a.opening!=Ropewalk::Clear&&fabsf(d-edge)<4.941f)
            d=edge+sign(d-edge)*5.183f;
        return {a,d,high||across};
    }
    // Follow the actual walkable tops. A short section of the run may
    // be a lamp bridge, steps, or a plank on the grade between houses.
    bool publicLine(V& from,V to,V up){
        Search trace(atlas);
        int n=std::max(1,int(ceilf(len(from-to)/1.127f)));
        for(int j=0;j<=n&&!atlas.stopped();j++){
            V target=lerp(from,to,float(j)/n);
            auto hit=trace.drop(target,up,.719f,.863f);
            if(!trace.standing(hit,up))return false;
            append({hit.point,up,Move::Walk,{},{},0,hit.hit->kind});
        }
        if(atlas.stopped()||course.steps.empty())return false;
        from=course.steps.back().p;
        return true;
    }
    bool ropeFloor(V& from,Bank a,float first,float last){
        const auto& w=a.wall;
        const float direction=sign(last-first);
        float limit=fabsf(last-first);
        V up=(a.base*w.surface(first)).b.y;
        auto point=[&](Ropewalk block,float t){return a.base.point(block.floor(w,t).p);};
        Search trace(atlas);
        int previous=-1;
        Ropewalk lot;
        auto walk=[&](float l,float r){
            int n=std::max(1,int(ceilf((r-l)/1.083f)));
            for(int j=0;j<=n&&!atlas.stopped();j++){
                float t=first+lerp(l,r,float(j)/n)*direction;
                int row=Ropewalk::row(w,t);
                if(previous!=row){previous=row;lot=Ropewalk::plan(w,atlas.seed,row);}
                V target=point(lot,t);
                auto hit=trace.drop(target,up,.564f,.739f);
                if(!trace.standing(hit,up))return false;
                append({hit.point,up,Move::Walk,{},{},0,hit.hit->kind});
            }
            return !atlas.stopped();
        };
        float here=0;
        for(int i=0;i<Weir::vertical;++i){
            int k=direction>0?i:Weir::vertical-1-i;
            auto b=Ropewalk::plan(w,atlas.seed,Weir::arcs+k);
            if(b.opening==Ropewalk::Clear)continue;
            float pos=b.mid-b.cut;
            float along=(pos-first)*direction;
            if(along<0||along>limit)continue;
            bool well=b.opening==Ropewalk::Well,gate=b.opening==Ropewalk::Beam;
            float lead=well?b.hole+.924f:3.912f;
            float after=well?5.43f:4.193f;
            if(along-lead<here||along+after>limit||!walk(here,along-lead))return false;
            auto frame=a.base*b.floor(w,pos);
            V edge=frame.p,axis=frame.b.z*(-direction);
            Kind material=Kind::Cladding;
            if(well){
                for(int j=0;j<=12;j++){
                    float f=j/12.f;
                    V p=frame.p+axis*lerp(-lead,after,f)+up*(.117f+5.431f*f*(1-f));
                    if(!atlas.free(p,up))return false;
                }
                edge-=axis*b.hole;
            }else{
                auto hit=atlas.segment(edge+up*(gate?.32f:1.418f),gate?up:-up,1.216f);
                if(!hit||hit.hit->kind!=(gate?Kind::Gate:Kind::Vault))return false;
                material=hit.hit->kind;
                edge=hit.point;
            }
            auto landing=trace.drop(frame.p+axis*after,up,.479f,.692f);
            if(!trace.standing(landing,up))return false;
            append({landing.point,up,well?Move::Jump:gate?Move::Slide:Move::Vault,
                    edge,frame.b.x,b.halfWidth-.25f,material});
            here=along+after;
        }
        if(!walk(here,limit)||course.steps.empty())return false;
        from=course.steps.back().p;
        return true;
    }
    bool ropeStair(V& from,const Bank& a,Arcade end,bool down){
        auto block=end.block;
        float hand=(block.pattern&1)?1.f:-1.f;
        auto f=a.base*a.wall.surface(block.mid,Ropewalk::walk);
        V pads[]={{0,block.hall,hand*12.73f},{4.518f,block.hall,hand*12.73f},
                  {4.518f,block.hall,hand*10.742f},{4.518f,Ropewalk::base,-hand*11.92f}};
        for(int i=1;i<=3;i++)
            if(!publicLine(from,f.point(pads[down?i:3-i]),f.b.y))return false;
        return true;
    }
    Path highStreet(V from,Pin pin,Bank a,Bank b,int budget){
        auto start=arcade(a),end=arcade(b);
        if(!start||!end||(!start.upper&&!end.upper))return {};
        // Where the river already passes under this address, leave
        // local approaches to the ordinary three-dimensional survey.
        if(start.upper!=end.upper){
            auto& q=start.upper?b.focus:a.focus;
            if(q.side> -28.f||q.lift>10.5f)return {};
        }
        if(!start.upper)start.distance=start.stair();
        if(!end.upper)end.distance=end.stair();
        course={atlas.origin,pin,{},atlas.generation};
        auto landing=[&](Arcade entry){
            auto r=entry.block;
            if(entry.upper)return a.base*r.floor(a.wall,entry.distance);
            return a.base*a.wall.surface(r.mid+((r.pattern&1)?11.92f:-11.92f),
                                         r.walk+4.518f,r.base);
        };
        auto begin=landing(start);
        int local=std::min(budget,6400);
        if(len2(from-begin.p)>.349f){
            if(!reach(from,{begin.p,begin.b.y,{},true,begin.p,{},true},local))return {};
            if(course.steps.empty())return {};
            from=course.steps.back().p;
        }
        if(!start.upper&&!ropeStair(from,a,start,false))return {};
        if(!ropeFloor(from,a,start.distance,end.distance))return {};
        if(!end.upper&&!ropeStair(from,b,end,true))return {};
        if(len2(from-pin.p)>.229f&&!reach(from,pin,local))return {};
        return finish();
    }
    // There are two walking banks on the long water districts. Follow
    // the actual meanders and sample the exact triangulated riverbed.
    bool river(V& start,Bank entry,float from,float until,int budget){
        auto w=entry.wall;
        Wetland wet(w,atlas.seed);
        float side=RiverWard::line;
        auto point=[&](float d){return entry.base*wet.place(d,side);};
        auto join=point(from);
        if(len2(join.p-start)>sq(1.29f)){
            if(!reach(start,Pin{join.p,join.b.y,{},true,join.p},budget))return false;
        }
        int n=std::max(1,int(ceilf(fabsf(until-from)/1.484f)));
        float stride=(until-from)/n;
        Search test{atlas};
        for(int i=0;i<=n&&!atlas.stopped();i++){
            float d=lerp(from,until,float(i)/n);
            if(auto yard=wet.works(d)){
                float dir=sign(stride),ahead=(yard->mid-d)*dir;
                if(ahead<=yard->join&&ahead>yard->join-fabsf(stride)&&
                   (until-yard->mid)*dir>yard->join&&acrossQuay(entry,wet,*yard,dir)){
                    i+=int((ahead+yard->join)/fabsf(stride));
                    continue;
                }
            }
            auto p=point(d);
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
    // Organize a long crossing around the actual entrance floors.
    // The straight-line distance to a room on the far side of a ceiling
    // otherwise draws both searches towards the same patch of concrete.
    Pin entrance(V at,V other){
        Pin out;
        if(len2(at-other)<sq(129.f))return out;
        auto mill=Fold::frame(atlas.origin,CZ);
        V room=mill.local(at);
        if(fabsf(room.x)<33.f&&room.y<76.f&&Loom::inLoft(room)){
            V landing=mill.point({18.684f,Loom::loft,15.56f});
            return {landing,mill.b.y,CZ,true,landing};
        }
        Cradle::nearby(atlas.origin,at,0,atlas.seed,[&](const Cradle& c,Frame3 f){
            auto here=c.project(f.local(at));
            if(here.mix<.58f||c.project(f.local(other)).mix>.58f)return;
            Cell home=here.upper?c.crown():c.foot;
            auto front=Fold::frame(atlas.origin,home);
            V p=front.point({0,c.terrace,15.341f});
            out={p,front.b.y,home,true,p};
        });
        return out;
    }
    Pin outerStair(Pin door,V other){
        if(!door.valid)return {};
        auto c=Cradle::foundation(door.owner,atlas.seed);
        if(!c)return {};
        auto frame=Fold::frame(atlas.origin,door.owner);
        V q=frame.local(other);
        if(fabsf(q.z)<129.f||q.y>c.terrace+15.f)return {};
        float x=q.x<0?-1.f:1.f,z=q.z<0?-1.f:1.f;
        V p=frame.point({x*109.13f,Borough::street,46.f*z});
        return {p,frame.b.y,door.owner,true,p};
    }
    Pin thoroughfare(V start,V other){
        Cell a=Weir::read(atlas.origin,start,atlas.seed).cell;
        auto market=Concourse::plan(a,atlas.seed);
        if(!market)return {};
        Cell b=Weir::read(atlas.origin,other,atlas.seed).cell;
        auto line=market.centre;
        if(std::abs(line.z-b.z)<6||std::abs(line.x-b.x)<2)return {};
        int step=line.z>b.z?-1:1;
        // Follow the busy bank one stop before leaving at a side street.
        V p=Fold::frame(atlas.origin,line).local(other);
        if(fabsf(p.y)>450.f)return {};
        Cell mid=line+Cell{p.x>40,0,3*step};
        auto f=Fold::frame(atlas.origin,mid);
        V crossing=f.point({p.x>40?-37.41f:37.41f,Borough::street,0});
        return {crossing,f.b.y,mid,true,crossing};
    }
    bool enter(V& at,Pin next,int budget){
        if(!next.valid||len2(at-next.p)<1.45f)return true;
        if(!reach(at,next,budget))return false;
        at=course.steps.back().p;
        return true;
    }
    Cell district(Pin pin)const{
        if(!pin.owner.y){
            auto p=abs3(Fold::frame(atlas.origin,pin.owner).local(pin.p));
            if(pin.surveyed()||pin.ticket||(p.x<102.f&&p.y<319.f&&p.z<127.f))return pin.owner;
        }
        return Weir::read(atlas.origin,pin.p,atlas.seed).cell;
    }
    // Only use the express if its approach, actual wait and ride make
    // sense together. A sprint to the next corner should stay a sprint.
    Path express(V from,Pin pin,int budget,float limit=0){
        if(atlas.clock<0||Siphon::car(atlas.aboard))return {};
        auto seed=atlas.seed;
        Cell origin=atlas.origin;
        std::optional<Tramway::Car> seated;
        if(atlas.aboard){
            Tramway::traffic(origin,from,atlas.clock,atlas.clock,seed,21.f,[&](auto car){
                if(car.key==atlas.aboard)seated=car;
            });
        }
        auto a=Weir::read(origin,from,seed).cell;
        auto b=district(pin);
        if(!pin.ticket&&!seated&&(bank(pin.p).direction||bank(from).direction))return {};
        auto stationDistance=[&](Cell c,V p){
            return double(c.z)+double(Fold::frame(origin,c).local(p).z)/span.z;
        };
        double here=stationDistance(a,from),there=stationDistance(b,pin.p);
        if(!seated&&!pin.ticket){
            if(fabs(there-here)<2.72)return {};
            if((Siphon::terminal(a)||Siphon::terminal(b))&&
               ((a.z>=-9&&b.z<=-15)||(a.z<=-15&&b.z>=-9)))return {};
        }
        int sign=there<here?1:-1;
        float direct=hypotf(pin.p.x-from.x,float(there-here)*span.z);
        float best=pin.ticket||seated?1.e8f:limit>0?limit:direct/10.9f+1.82f;
        StreetRide service;
        auto nearest=[](double z){return i64(std::round(z/Tramway::stationInterval))*Tramway::stationInterval;};
        i64 middle=floorDiv((a.x+b.x)/2+2,5)*5;
        if(seated)middle=seated->line;
        else if(pin.ticket)middle=b.x;
        for(i64 line=middle-10;line<=middle+10;line+=5){
            if(seated||pin.ticket){
                if(line!=middle)continue;
            }else if(Tramway::direction(line)!=sign)continue;
            float x=(line-origin.x)*span.x+40.f;
            int dir=Tramway::direction(line);
            int in=from.x<x?-1:1,out=pin.p.x<x?-1:1;
            double offset=Tramway::age(line,atlas.clock,seed);
            for(int i:{0,1,-1})for(int j:{0,1,-1}){
                if((seated&&i)||(pin.ticket&&j))continue;
                Cell enter{line,0,nearest(here)+i*Tramway::stationInterval};
                Cell exit{line,0,nearest(there)+j*Tramway::stationInterval};
                if(seated)enter=Tramway::lastStop(origin,line,atlas.clock,seed);
                if(pin.ticket)exit=b;
                if(seated&&(enter.z-exit.z)*dir<=0)
                    exit=offset<Tramway::dwell-.57?enter:Tramway::after(enter);
                StreetRide ride{enter,exit,in,out};
                if(ride.count()<=0&&(!seated||enter!=exit))continue;
                float approach=hypotf(x+3.02f*in-from.x,float(here-enter.z)*span.z);
                float leave=hypotf(x+3.02f*out-pin.p.x,float(there-exit.z)*span.z);
                float wait=0,walk=0;
                if(!seated){
                    walk=approach/10.2f;
                    float age=Tramway::age(line,atlas.clock+walk,seed);
                    wait=age<Tramway::dwell-.95f?-age:float(Tramway::leg)-age;
                }else wait=-float(offset);
                float cost=walk+leave/10.2f+wait+float(Tramway::leg)*ride.count()+.92f;
                if(cost>=best)continue;
                best=cost;
                service=ride;
            }
        }
        if(!service||atlas.stopped())return {};
        auto platform=[&](Cell c,int side){
            auto frame=Fold::frame(origin,c);
            V kerb=frame.point(Tramway::doorstep(c,seed,side));
            return Pin{kerb,frame.b.y,c,true,kerb,{},true};
        };
        Pin start=platform(service.enter,service.from);
        Pin exit=platform(service.exit,service.to);
        course={origin,pin,{},atlas.generation};
        auto section=[&](V a,Pin b){
            if(len2(a-b.p)<sq(.437f)){append({b.p,b.up});return true;}
            Plot street(atlas);
            auto part=street.walk(a,b,std::min(23500,budget));
            visited+=street.visited;
            if(!part.arrived||part.steps.empty())return false;
            for(auto step:part.steps)append(step);
            return true;
        };
        if(seated)append({from,seated->frame.b.y});
        else if(!section(from,start)||len2(course.steps.back().p-start.p)>sq(.63f))return {};
        course.board({exit.p,exit.up,Move::Ride,start.p,X,float(service.to),Kind::Carrier},service);
        if(std::abs(service.exit.z-origin.z)>7){
            auto f=Fold::frame(origin,service.exit);
            Atlas arrival({service.exit,seed,{},{},{},{},atlas.generation},atlas.serial);
            Plot last(arrival);
            auto exitLeg=last.walk(f.local(exit.p),pin.local(f),std::min(23500,budget));
            visited+=last.visited;
            if(!extend(exitLeg,f))return {};
        }else if(!section(exit.p,pin))return {};
        return finish();
    }
    // Finish a leg in its own survey, then bring every contact and the
    // boarding index back to the player's coordinates. A route can pass
    // through both sides of the same arch in a single request.
    bool extend(const Path& leg,Frame3 f){
        if(!leg.arrived||leg.steps.empty())return false;
        for(int i=0;i<int(leg.steps.size());i++){
            auto s=leg.steps[i];
            s.p=f.point(s.p);s.up=f.b*s.up;
            s.edge=f.point(s.edge);s.side=f.b*s.side;
            if(s.move==Move::Ride)course.board(s,leg.next(i-1).tram);
            else append(s);
        }
        return true;
    }
    Path finish(){
        if(!course.steps.empty()){
            course.arrived=true;
            course.pin.p=course.steps.back().p;
            course.pin.up=course.steps.back().up;
        }
        return std::move(course);
    }
    // A view from a river can see both banks at once. Trying to find
    // either pavement in the other one's gravity field loses the entire
    // street behind the bend. Pick the exit by distance over the ground.
    Path leaveRiver(V from,Pin pin,Bank a,int budget){
        const auto& w=a.wall;
        auto cost=[&](bool top){
            Cell bank=top?w.crown():w.foot;
            V p=Fold::frame(atlas.origin,bank).local(pin.p);
            auto end=w.surface(top?w.length():0,-55);
            float approach=top?w.length()-a.focus.distance:a.focus.distance;
            float along=float(pin.owner.z-bank.z)*span.z;
            float across=p.x-end.p.x;
            return approach+hypotf(across,along);
        };
        bool top=cost(true)<cost(false);
        float until=top?w.length()-6.f:6.f;
        Cell bank=top?w.crown():w.foot;
        auto f=Fold::frame(atlas.origin,bank);
        course={atlas.origin,pin,{},atlas.generation};
        if(!river(from,a,a.focus.distance,until,budget)||atlas.stopped())return {};
        double leave=atlas.clock<0?-1.:atlas.clock+course.length/10.7;
        Atlas world({bank,atlas.seed,{},{},{},{},atlas.generation,leave},atlas.serial);
        Plot line(world);
        auto part=line.street(f.local(from),pin.local(f),budget);
        visited+=line.visited;
        if(!extend(part,f))return {};
        course.pin.fixed=true;
        return finish();
    }
    // Opposing streets can be close as the crow flies and several
    // districts apart on foot. Compare the developed banks on either end
    // of the nearby dam, then plan each street in its own coordinates.
    Path overDam(V from,Pin pin,Cell a,Cell b,int budget,float limit){
        if(std::abs(a.z-b.z)<15||atlas.aboard||atlas.stopped()||pin.owner.y)return {};
        std::optional<Weir> dam;
        bool down=false;
        float best=std::min(limit*10.7f,span.z*float(std::abs(a.z-b.z))+fabsf(from.x-pin.p.x)*.63f+192.f);
        i64 group=floorDiv(a.x+b.x+Weir::stride,2*Weir::stride);
        i64 cycle=floorDiv(a.z+b.z+Fold::repeat,2*Fold::repeat);
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int k:{0,46}){
            auto w=Weir::plan(group+i,(cycle+j)*Fold::repeat-k,atlas.seed);
            bool reverse=b.z>a.z;
            Cell start=reverse?w.crown():w.foot,end=reverse?w.foot:w.crown();
            if(std::abs(a.z-start.z)>13||std::abs(b.z-end.z)>13)continue;
            float x=(w.foot.x-atlas.origin.x)*span.x+w.direction*Weir::berth;
            float cost=w.length()+hypotf(from.x-x,float(a.z-start.z)*span.z)
                     +hypotf(pin.p.x-x,float(b.z-end.z)*span.z);
            if(cost<best){dam=w;best=cost;down=reverse;}
        }
        if(!dam)return {};
        const auto& choice=*dam;
        Cell start=down?choice.crown():choice.foot,end=down?choice.foot:choice.crown();
        Frame3 base=Fold::frame(atlas.origin,choice.foot);
        float near=down?choice.length()-6.f:6.f;
        auto threshold=base*Wetland(choice,atlas.seed).place(near,-55.f);
        course={atlas.origin,pin,{},atlas.generation};
        auto streetLeg=[&](Cell chart,Pin goal){
            auto f=Fold::frame(atlas.origin,chart);
            double time=atlas.clock<0||!course.rides.empty()?-1.:atlas.clock+course.length/10.7;
            Atlas world({chart,atlas.seed,{},{},{},{},atlas.generation,time},atlas.serial);
            Plot line(world);
            Pin door=goal.local(f);
            auto part=!course.rides.empty()?line.walk(f.local(from),door,budget):line.street(f.local(from),door,budget);
            visited+=line.visited;
            if(!extend(part,f))return false;
            from=course.steps.back().p;
            return true;
        };
        if(!streetLeg(start,{threshold.p,threshold.b.y,start,true,threshold.p,{},true}))return {};
        if(!river(from,{choice,base,{},1},near,choice.length()-near,budget))return {};
        if(!streetLeg(end,pin))return {};
        course.pin.fixed=true;
        return finish();
    }
    Path street(V from,Pin pin,int budget){
        if(!pin.fixed){Search(atlas).address(pin);pin.fixed=true;}
        // Halfway up a weir the city switches to the receiving bank's
        // addresses. This isn't a trip between cable stations. Try the
        // continuous river before sending both ends down to the street.
        // A saved starting point uses the street address underneath it,
        // whereas a surface pick names the actual river parcel.
        if(!atlas.aboard&&!pin.ticket&&pin.owner.y>=0&&bank(from).same(bank(pin.p))){
            Plot crossing(atlas);
            auto line=crossing.walk(from,pin,budget);
            visited+=crossing.visited;
            if(line.arrived||atlas.stopped())return line;
        }
        auto train=express(from,pin,budget);
        if(train.arrived||atlas.stopped())return train;
        return connect(from,pin,budget);
    }
    // A fast ride with a long approach or a long final walk can take
    // longer than the path across the weir. Compare actual walking
    // distances, allowing for the platform clock at the end of the approach.
    float seconds(const Path& path)const{
        return path.arrived?duration(path,atlas.clock):1.e10f;
    }
    float duration(const Path& path,double clock)const{
        constexpr float speed=10.7f;
        if(path.rides.empty()&&std::none_of(path.steps.begin(),path.steps.end(),
            [](const Step& s){return s.move==Move::Lift;}))return path.length/speed;
        float elapsed=0;
        for(int i=1;i<int(path.steps.size());++i){
            const Step& step=path.steps[i];
            if(step.move==Move::Lift){
                bool down=dot(step.p-step.edge,step.up)<0;
                float time=path.extent(i)/LiftCar::speed+LiftCar::stop;
                for(auto [id,page]:atlas.around(step.edge))for(auto& car:page->lifts){
                    V p=car.pose.point(car.foot+car.face.y*(down?car.rise:0.f));
                    if(len2(p-step.edge)<.15f)time=car.passage(clock+elapsed,down);
                }
                elapsed+=time;
                continue;
            }
            if(step.move!=Move::Ride){
                elapsed+=path.extent(i)/speed;
                continue;
            }
            auto tram=path.next(i-1).tram;
            if(!tram){
                auto t=Siphon::next(clock+elapsed,path.steps[i].width>0?1:-1);
                bool ready=t.stopped()&&t.remaining()>.81;
                elapsed+=float((ready?Siphon::period:2*Siphon::period)-t.age)+1.f;
                continue;
            }
            float age=Tramway::age(tram.enter.x,clock+elapsed,atlas.seed);
            float wait=age<Tramway::dwell-.95f?-age:float(Tramway::leg)-age;
            elapsed+=wait+float(Tramway::leg)*tram.count()+1.f;
        }
        return elapsed;
    }
    // Approach a marked riverbank from the same side of the fold as
    // the runner, before following the bends to the marked strip.
    Path enterRiver(V from,Pin pin,Cell a,Bank destination,int budget){
        auto& w=destination.wall;
        bool top=std::abs(a.z-w.crown().z)<std::abs(a.z-w.foot.z);
        Cell gate=top?w.crown():w.foot;
        if(std::abs(a.z-gate.z)>6)return {};
        float start=top?w.length()-6.f:6.f;
        float end=destination.focus.distance;
        if(fabsf(start-end)<164.f)return {};
        auto threshold=destination.base*Wetland(w,atlas.seed).place(start,-55.f);
        course={atlas.origin,pin,{},atlas.generation};
        Plot near(atlas);
        auto part=near.street(from,{threshold.p,threshold.b.y,gate,true,threshold.p,{},true},budget);
        visited+=near.visited;
        if(!extend(part,Frame3{}))return {};
        from=course.steps.back().p;
        if(!river(from,destination,start,end,budget)||atlas.stopped()||
           !reach(from,pin,budget))return {};
        course.pin.fixed=true;
        return finish();
    }
    Path chimney(V from,Pin pin,int budget);
    Path find(V from,Pin pin,int budget=42500){
        auto trip=select(from,pin,budget);
        Shortcuts{atlas,trip}.refine(trip);
        return trip;
    }
    Path select(V from,Pin pin,int budget){
        if(!pin.valid)return {};
        if(pin.surveyed()&&!atlas.aboard&&pin.owner.y<0){
            auto inside=chimney(from,pin,budget);
            if(inside.arrived||atlas.stopped())return inside;
        }
        if(pin.surveyed()&&!atlas.aboard&&!pin.owner.y){
            auto a=bank(from);
            if(a.direction&&a.focus.distance>14.f&&a.focus.distance<a.wall.length()-14.f&&
                !bank(pin.p).direction){
                auto line=leaveRiver(from,pin,a,budget);
                if(line.arrived||atlas.stopped())return line;
            }
        }
        auto a=Weir::read(atlas.origin,from,atlas.seed).cell;
        auto b=district(pin);
        bool free=!atlas.aboard&&!pin.ticket&&!pin.owner.y;
        if(free&&std::abs(a.z-b.z)>=15){
            auto end=bank(pin.p);
            if(end.direction&&!bank(from).direction){
                auto cross=enterRiver(from,pin,a,end,budget);
                if(cross.arrived||atlas.stopped())return cross;
            }
        }
        auto line=street(from,pin,budget);
        if(!free||atlas.stopped()||std::abs(a.z-b.z)<15||
           (line.arrived&&(bank(from).direction||bank(pin.p).direction)))return line;
        float limit=seconds(line);
        auto pass=overDam(from,pin,a,b,budget,limit);
        if(pass.arrived&&seconds(pass)<limit)return pass;
        return line;
    }
    Path connect(V from,Pin pin,int budget){
        Cell a=Weir::read(atlas.origin,from,atlas.seed).cell;
        Cell b=Weir::read(atlas.origin,pin.p,atlas.seed).cell;
        int end=0;
        bool aboard=Siphon::car(atlas.aboard);
        // Take the cable where the extra travel to both termini still
        // saves time over running around the inlet. Keep riverside and
        // cross-town requests on foot when they are already closer.
        auto roadSide=[](Cell c){
            return c.z>=-9?1:c.z<=-15?-1:0;
        };
        if(roadSide(a)*roadSide(b)<0&&std::abs(a.x)+std::abs(b.x)<=9){
            int side=roadSide(a);
            if(Siphon::terminal(a)||Siphon::terminal(b)||
               (std::abs(a.z-b.z)>=9&&std::abs(a.x+b.x+2)<=4))
                end=side;
        }
        if(aboard){
            // Set the desired exit, even when the car is travelling away
            // from it or standing there. The signal follows the schedule.
            end=b.z*2>Siphon::head.z+Siphon::tail.z?-1:1;
        }
        if(!end&&!Siphon::terminal(a)&&!Siphon::terminal(b))return walk(from,pin,budget);
        course={atlas.origin,pin,{},atlas.generation};
        // A long approach is split where the stair bridge actually joins
        // the tram street. Each leg still uses the physical foot survey.
        auto door=[&](Cell c,V p){
            auto f=Fold::frame(atlas.origin,c);
            V q=f.point(p);
            return Pin{q,f.b.y,c,true,q};
        };
        auto road=[&](Cell c){return door(c+CX,{35.718f,Borough::street,28.163f});};
        auto section=[&](Pin destination){
            if(len2(from-destination.p)<sq(.88f)){
                append({destination.p,destination.up});
                from=destination.p;
                return true;
            }
            Plot segment(atlas);
            auto part=segment.walk(from,destination,budget);
            visited+=segment.visited;
            // Time the foot of the stairs and the last street after
            // the cable separately. On a long approach a local tram
            // can also beat running to the other end of the arcade.
            if(atlas.clock>=0&&!atlas.stopped()&&part.arrived&&part.length>248.f){
                double at=atlas.clock+duration(course,atlas.clock);
                Atlas district({atlas.origin,atlas.seed,from,{},{},{},atlas.generation,at},atlas.serial);
                Plot onward(district);
                float cost=duration(part,at);
                auto service=onward.express(from,destination,budget,cost);
                visited+=onward.visited;
                if(service.arrived&&duration(service,at)+.8f<cost)part=std::move(service);
            }
            if(!extend(part,{})||course.steps.empty())return false;
            from=course.steps.back().p;
            return true;
        };
        auto approach=[&](Cell c,Cell other){
            if(c==other||other==c+CX)return true;
            bool outward=other==b;
            // Beyond the north end of the loft, the porters use the middle
            // of the market. Join the tram side before the first unloading
            // bay. It also gives the chimney stairs a level landing.
            bool high=c==Siphon::head&&other.z>=-1&&
                entrance(outward?pin.p:from,road(c).p).valid;
            auto north=door({0,0,-3},{35.56f,Borough::street,13.f});
            return (outward||!high||section(north))&&section(road(c))&&
                (!outward||!high||section(north));
        };
        auto through=[&](){
            if(!end){
                if(Siphon::terminal(a)&&!approach(a,b))return false;
                if(Siphon::terminal(b)&&!approach(b,a))return false;
                return section(pin);
            }
            Cell start=end>0?Siphon::head:Siphon::tail;
            Cell finish=end>0?Siphon::tail:Siphon::head;
            Pin board=door(start,{0,Siphon::deck,0});
            if(!aboard&&(!approach(start,a)||!section(board)))return false;
            append({board.p,board.up});
            Pin exit=door(finish,{0,Siphon::deck,0});
            course.board({exit.p,exit.up,Move::Ride,board.p,X,float(end),Kind::Carrier});
            from=exit.p;
            return approach(finish,b)&&section(pin);
        };
        course.arrived=through();
        if(!course.arrived&&!atlas.stopped()&&!aboard)return walk(course.steps.empty()?from:course.steps.front().p,pin,budget);
        if(course.arrived&&!course.steps.empty()){
            course.pin.p=course.steps.back().p;
            course.pin.up=course.steps.back().up;
        }
        return std::move(course);
    }
    Path walk(V from,Pin pin,int budget){
        course={atlas.origin,pin,{},atlas.generation};
        if(!pin.valid)return {};
        Bank a=bank(from),b=bank(pin.p);
        auto exit=[](const Bank& d,V p){
            auto bottom=d.base*d.wall.surface(14,-55);
            auto top=d.base*d.wall.surface(d.wall.length()-14,-55);
            return len2(p-top.p)<len2(p-bottom.p)?d.wall.length()-14.f:14.f;
        };
        Pin in=entrance(from,pin.p),out=entrance(pin.p,from);
        bool linked=true;
        if(!a.direction&&in.valid)linked=enter(from,in,budget);
        if(!linked)return std::move(course);
        Pin down=outerStair(in,pin.p),up=outerStair(out,from);
        Pin exitStreet=thoroughfare(from,pin.p);
        Pin arrivalStreet=thoroughfare(pin.p,from);
        linked=enter(from,down,budget)&&enter(from,exitStreet,budget);
        if(!linked)return std::move(course);
        if(a.same(b)){
            float distance=fabsf(a.focus.distance-b.focus.distance);
            if(distance>8.f){
                Plot above(atlas);
                auto line=above.highStreet(from,pin,a,b,budget);
                visited+=above.visited;
                if(line.arrived||atlas.stopped())return line;
            }
            bool nearby=false;
            if(distance<=141.f&&distance>2*RiverWard::join){
                Wetland works(a.wall,atlas.seed);
                auto approach=[&](const Bank& bank){
                    auto& q=bank.focus;
                    return fabsf(q.side-works.lateral(q.distance,RiverWard::line))<3.42f;
                };
                if(approach(a)&&approach(b))for(auto& ward:works.wards)
                    nearby|=ward&&std::abs(ward.mid-.5f*(a.focus.distance+b.focus.distance))<distance*.5f-ward.join;
            }
            if(distance>141.f||nearby)
                linked=river(from,a,a.focus.distance,b.focus.distance,budget);
        }else{
            if(a.direction)linked=river(from,a,a.focus.distance,exit(a,pin.p),budget);
            if(linked&&b.direction)linked=river(from,b,exit(b,from),b.focus.distance,budget);
        }
        if(linked)linked=enter(from,arrivalStreet,budget)&&enter(from,up,budget);
        if(linked&&!b.direction&&out.valid&&!atlas.stopped())linked=enter(from,out,budget);
        if(linked&&!atlas.stopped())course.arrived=reach(from,pin,budget);
        if(!course.steps.empty()&&course.arrived){
            auto& last=course.steps.back();
            course.pin.p=last.p;course.pin.up=last.up;
        }
        return std::move(course);
    }
};
} // namespace gs::routes
#include "chimney_path.hpp"
