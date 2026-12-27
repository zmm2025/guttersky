#pragma once
#include "shortcuts.hpp"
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
    // Route from a work floor back to the street. The rest of the
    // journey can use a different stair, possibly in a different chart.
    bool fromStairs(V from,Pin pin,int budget){
        if(budget<1200||len2(from-pin.p)<sq(63.f)||atlas.stopped())return false;
        auto id=Weir::read(atlas.origin,from,atlas.seed).cell;
        if(id.y||id==district(pin))return false;
        id=landing(id,pin.p);
        auto f=Fold::frame(atlas.origin,id);
        V start=f.local(from);
        if(fabsf(start.y-Borough::street)<2.4f||fabsf(start.z)>52.f)return false;
        if(Cradle::foundation(id,atlas.seed)){
            auto q=f.local(pin.p);
            if(q.y>Cradle::terrace-2.f&&fabsf(q.x)<222.f&&fabsf(q.z)<222.f)return false;
        }
        auto& stair=atlas.page(id).entrance;
        if(!stair)return false;
        auto& line=flight(stair,start);
        int first=stopAt(line,start);
        V end=line[first];
        if(fabsf(end.y-start.y)>5.f||len2(start-end)>sq(122.f))return false;
        Atlas chart({id,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
        Plot trip(atlas);
        if(len2(start-end)>sq(.47f)){
            Search local(chart);
            auto access=local.find(start,{end,Y,id,true,end},std::min(budget,7200));
            visited+=local.visited;
            if(!trip.extend(access,f))return false;
        }else trip.append({from,atlas.vertical(from)});
        if(!trip.follow(chart,f,line,first,0))return false;
        bool ok=trip.reach(f.point(line.front()),pin,budget,false);
        visited+=trip.visited;
        if(!ok)return false;
        for(auto& s:trip.course.steps)append(s);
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
        if(fabsf(goal.y-Borough::street)<2.09f||fabsf(goal.x)>124||fabsf(goal.z)>61)return false;
        if(Cradle::foundation(id,atlas.seed)){
            auto q=f.local(from);
            if(q.y>Cradle::terrace-2.f&&fabsf(q.x)<222.f&&fabsf(q.z)<222.f)return false;
        }
        auto& stair=atlas.page(id).entrance;
        if(!stair||atlas.stopped())return false;
        auto& line=flight(stair,goal);
        int last=stopAt(line,goal);
        V start=line.front(),end=line[last];
        if(len2(end-f.local(from))<sq(30.f)&&len2(start-f.local(from))>sq(20.f))return false;
        Atlas chart({id,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
        Path finish;
        if(len2(end-goal)>sq(.45f)){
            Search steps(chart);
            finish=steps.find(end,pin.local(f),std::min(7300,budget));
            visited+=steps.visited;
            if(!finish.arrived||atlas.stopped())return false;
        }
        Plot road(atlas);
        V door=f.point(start);
        bool ok=road.reach(from,{door,f.b.y,id,true,door,{},true},budget,false);
        visited+=road.visited;
        if(!ok||road.course.steps.empty()||len2(road.course.steps.back().p-door)>sq(.78f))return false;
        if(!road.follow(chart,f,line,0,last))return false;
        if(finish.arrived&&!road.extend(finish,f))return false;
        for(auto& s:road.course.steps)append(s);
        return true;
    }
    bool reach(V start,Pin pin,int budget,bool depart=true){
        if(len2(start)>sq(362.f)){
            // A local chart keeps both the metre bins and the vertical
            // probes aligned with the street at a distant connection.
            Cell here=Weir::read(atlas.origin,start,atlas.seed).cell;
            auto f=Fold::frame(atlas.origin,here);
            if(here!=atlas.origin&&len2(f.local(start))<sq(203.f)){
                Atlas world({here,atlas.seed,{},{},{},{},atlas.generation},atlas.serial);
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
        // The Lantern's upper gallery continues into adjoining blocks.
        // Probe that short, level connection before going down to the
        // receiving street and climbing the next building.
        auto fromCell=Weir::read(atlas.origin,start,atlas.seed).cell;
        bool gallery=Cradle::foundation(fromCell,atlas.seed)||Cradle::foundation(district(pin),atlas.seed);
        auto publicWay=[&](){return (depart&&fromStairs(start,pin,budget))||viaStairs(start,pin,budget);};
        if(!gallery&&publicWay())return true;
        Search search(atlas);
        bool longHaul=len2(start-pin.p)>sq(142.f)||fabsf(dot(pin.p-start,pin.up))>9.f;
        Path local;
        Cell far=Weir::read(atlas.origin,pin.p,atlas.seed).cell;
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
    // There are two walking banks on the long water districts. Follow
    // the actual meanders and sample the exact triangulated riverbed.
    bool river(V& start,Bank entry,float from,float until,int budget){
        auto w=entry.wall;
        Wetland wet(w,atlas.seed);
        float side=-55.f;
        auto point=[&](float d){return entry.base*wet.place(d,side);};
        auto join=point(from);
        if(len2(join.p-start)>sq(1.29f)){
            if(!reach(start,Pin{join.p,join.b.y,{},true,join.p},budget))return false;
        }
        int n=std::max(1,int(ceilf(fabsf(until-from)/1.484f)));
        Search test{atlas};
        for(int i=0;i<=n&&!atlas.stopped();i++){
            auto p=point(lerp(from,until,float(i)/n));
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
        if(path.rides.empty())return path.length/speed;
        float elapsed=0;
        for(int i=1;i<int(path.steps.size());++i){
            if(path.steps[i].move!=Move::Ride){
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
            if(fabsf(a.focus.distance-b.focus.distance)>141.f)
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
