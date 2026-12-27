#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;
// Sample both banks, straight and curved approaches and the crossings
// above and below the tracks. Fail a walk if any seam breaks contact.
static bool walks(){
    int trips=0,fail=0,sites=0,linked=0;
    float min=30,max=0;
    for(u64 seed:{homeSeed,u64(394)}){
        Game g;g.restart(seed);
        for(int line:{0,5,-5})for(int z=-17;z<=17;z++)for(int hand:{0,1}){
            Cell id{line+hand,0,z};
            auto c=Concourse::plan(id,seed);
            if(!c)continue;
            sites++;
            Borough base{id,seed};
            Bazaar m{base,c};
            auto trip=[&](const char* name,V start,V face,Cell goal,float u,float y,float pos,int reach){
                g.city.origin=id;
                Runner &r=g.r;r=Runner{};r.p=start+Y*.002f;r.forward=face;
                g.city.refresh(r.p,true);
                int air=0,n=0;float pace=50,fast=0;
                bool arrive=false;
                FlightPace check;
                for(;n<2110;n++){
                    g.step(Input{.advance=1});g.events.sounds.clear();
                    if(n>98){
                        measurePace(pace,n*tick,r.speed());
                        if(!check.holds(r,n*tick,11.65f))break;
                        fast=std::max(fast,r.speed());
                        air+=!r.grounded;
                        if(r.speed()<.5f||r.p.y<-44.f)break;
                    }
                    bool across=fabsf(face.x)>.7f;
                    if(g.city.origin==goal&&reach*(across?r.p.x-u:r.p.z-pos)>0){
                        arrive=fabsf(r.p.y-y)<.3f&&fabsf(across?r.p.z-pos:r.p.x-u)<(across?m.stairway*.5f-radius:1.3f);
                        break;
                    }
                }
                min=std::min(min,pace);max=std::max(max,fast);
                if(!arrive||air||fast>12.15f){
                    if(fail++<8)printf("Lost %s in %lld/%lld at %.2f %.2f %.2f (%.3f to %.3f m/s, %d airborne ticks)\n",
                            name,id.x,id.z,r.p.x,r.p.y,r.p.z,pace,fast,air);
                }
                trips++;
            };
            float curb=m.first-3.72f,rim=m.last+3.82f;
            float edge=(m.end+.5f*m.roofWidth())*m.roofSide();
            Cell opposite=id-Cell{c.bank,0,0};
            trip("roof",{m.x(39.13f),m.upper,edge},-X*c.bank,opposite,-m.x(39.13f),m.upper,edge,-c.bank);
            trip("cellar",{m.x(39.33f),m.cellar,0},-X*c.bank,opposite,-m.x(39.33f),m.cellar,0,-c.bank);
            for(int n=0;n<4;++n)for(int d:{-1,1}){
                int k=d*c.bank;
                float x=m.x(d>0?curb:rim),u=m.x(d>0?rim:curb);
                for(int t:{1,-1}){
                    float z=t*m.hand*m.turn;
                    float ground=t>0?m.street(n):m.street(n+1),middle=m.lane(n);
                    trip("side",{x,d>0?ground:middle,z},X*k,id,u,d>0?middle:ground,z,k);
                }
                if(m.rampAt(n)){
                    float y=m.street(n+int(m.goesDown()));
                    trip("cross",{x,d>0?y:m.lane(n),0},X*k,id,u,d>0?m.lane(n):y,0,k);
                }
            }
            for(int d:{1,-1}){
                float x=c.bank*(Arcade::stair-40);
                trip("stair",{x,d>0?Arcade::ground:c.deck,-21.73f*d*c.sign},Z*(d*c.sign),id,x,d>0?c.deck:Arcade::ground,20.964f*d*c.sign,d*c.sign);
                x=c.bank*(c.walk-40);
                Cell target=id+Cell{0,0,d};
                auto other=Concourse::plan(target,seed);
                bool through=other&&other.centre==c.centre;
                linked+=through;
                trip("walk",{x,c.deck,-21.765f*d},Z*d,through?target:id,x,c.deck,20.23f*d,d);
            }
        }
    }
    printf("%d sites, %d links, %d transits, %d failed, %.3f .. %.3f\n",sites,linked,trips,fail,min,max);
    return !fail&&sites>50&&linked>12&&trips>1400;
}

// Steer through all four half landings while deliveries are in flight.
// Vary the turn-in distance to catch a lip that one line can miss.
static bool sprint(){
    Game g;g.restart(homeSeed);
    int errors=0,trips=0;
    constexpr Cell bank=ArcadeRun::citrus;
    const auto& course=ArcadeRun::bazaar;
    for(float t:{0.f,1.f,3.f,6.f,8.f,11.f,16.f,20.f,23.f,27.f,30.f})for(float steer:{2.60f,2.23f,2.98f,3.37f}){
        g.haulTime=t;g.city.origin=bank;
        Runner &r=g.r;r=Runner{};
        r.p=course[0]+Y*.002f;r.forward=-Z;
        g.city.refresh(r.p,true);
        ArcadeRun run;
        FlightPace check;
        for(int i=0;i<7800;++i){
            auto input=run.follow(g,bank,course,steer);
            if(run.done)break;
            g.step(input);g.events.sounds.clear();
            if(i>98&&(!r.grounded||!check.holds(r,i*tick,11.72f)||r.speed()>12.15f))break;
        }
        V at=Fold::frame(bank,g.city.origin).point(r.p);
        if(!run.done||len(at-course[std::size(course)-1])>1.12f){
            if(errors++<5)printf("Stopped at corner %d, %.3f %.3f %.3f, start %.2f, lead %.2f\n",
                                run.corner,at.x,at.y,at.z,t,steer);
        }
        ++trips;
    }
    printf("%d/%d full ascents at sprint pace\n",trips-errors,trips);
    return errors==0;
}

static bool deliveries(){
    int total=0,impacts=0,lost=0,rides=0,changes=0;float worst=0;
    Game g;g.restart(homeSeed);
    for(int z=-17;z<=17;z++)for(int x:{0,1,-5,-4}){
        Cell cell{x,0,z};
        if(!Concourse::plan(cell,g.city.seed))continue;
        g.city.origin=cell;
        auto carts=g.city.get(cell).porters;
        for(auto cart:carts){
            ++total;
            for(float t=0;t<cart.period;t+=.073f){
                V root=cart.load(cart.at(t))+Y*(Porter::tray.y*.5f);
                g.city.refresh(root,t==0);
                for(float du:{-.317f,.317f})for(float dz:{-.7f,.7f}){
                    V p=root+V{du,0,dz};
                    for(auto &s:g.city.near){
                        auto h=collide(p,Y,height,radius,s);
                        if(h.depth>.002f){
                            if(impacts++<5)printf("Obstructed tray in %lld/%lld at %.3f s, shape %d\n",cell.x,cell.z,t,int(s.kind));
                        }
                    }
                }
            }

            g.r=Runner{};g.city.origin=cell;
            g.haulTime=cart.period-cart.delay;
            V pos=cart.load(cart.at(g.haulTime))+Y*(Porter::tray.y*.5f);
            g.r.p=pos+Y*.001f;g.r.forward=Z;
            g.city.refresh(g.r.p,true);
            float error=0;
            for(int i=0;i<int(cart.period/tick);++i){
                g.step({});
                auto p=cart.load(cart.at(g.haulTime))+Y*(Porter::tray.y*.5f);
                error=std::max(error,len(g.r.p-p));
                for(auto& e:g.events.sounds)changes+=e.type==Cue::Delivery;
                g.events.sounds.clear();
                if(g.r.carrier!=(cart.id^1u)||error>.005f){
                    if(lost++<8)printf("Lost cart %lld/%lld at %.3f s, drift %.5f\n",cell.x,cell.z,float(i)*tick,error);
                    break;
                }
            }
            rides++;
            worst=std::max(worst,error);
        }
    }
    printf("%d carts, %d collisions, %d rides, %d losses, %d handoffs, max drift %.6f\n",total,impacts,rides,lost,changes,worst);
    return !lost&&!impacts&&total>=10&&changes>=6*rides;
}

static bool elevators(){
    int trips=0,rides=0,impacts=0,shafts=0;
    float drift=0;
    Game g;
    for(int seed=0;seed<4;seed++){
        g.restart(seed?hash64(seed)%100000000:homeSeed);
        for(int z=-19;z<=14;z++)for(int line:{0,1,-5,-4}){
            Cell id{line,0,z};
            if(!Concourse::plan(id,g.city.seed))continue;
            g.city.origin=id;
            const auto& ch=g.city.get(id);
            if(ch.lifts.empty())continue;
            auto car=ch.lifts.front();++shafts;
            for(int it=0;it<=62;it++){
                V q=car.foot+Y*(car.rise*it/62);
                g.city.refresh(q,it==0);
                for(float k:{-1.f,0.f,1.f})for(float s:{-1.f,0.f,1.f}){
                    V p=q+car.face.x*(1.32f*k)+car.face.z*(1.61f*s);
                    for(const auto& obj:g.city.near){
                        auto c=collide(p,Y,height,radius,obj);
                        if(c.depth>.01f){
                            if(impacts<8){
                                auto z=obj.c;
                                printf("x%lld seed %llu at %.2f %.2f %.2f solid %d %.2f %.2f %.2f\n",static_cast<long long>(id.x),
                                        static_cast<unsigned long long>(g.city.seed),p.x,p.y,p.z,int(obj.kind),z.x,z.y,z.z);
                            }
                            ++impacts;
                        }
                    }
                }
            }
            if(seed>0)continue;
            trips++;
            g.haulTime=car.leg()*2.-car.phase;
            g.r=Runner{};g.r.p=car.foot+Y*.001f;
            g.city.refresh(g.r.p,true);
            float error=0;
            int lost=0;
            for(int i=0;i<int(2.f*car.leg()/tick);i++){
                g.step({});
                if(g.city.origin!=id){lost++;break;}
                error=std::max(error,len(g.r.p-car.at(g.haulTime)));
                lost+=g.r.carrier!=car.id;
                if(error>.5f)break;
            }
            if(error>.005f||lost)printf("drift %.4f lost %d at %.2f %.2f %.2f\n",error,lost,g.r.p.x,g.r.p.y,g.r.p.z);
            drift=std::max(error,drift);
            if(!lost&&error<.005f)rides++;
        }
    }
    printf("%d shafts, obstructions %d. %d full cycles, max displacement %.4f m\n",shafts,impacts,rides,drift);
    return shafts>=33&&!impacts&&rides>=4&&rides==trips;
}

// Check the local dial against the actual presence of a stopped tram,
// including reverse lines and stations far from the initial survey point.
static bool clocks(){
    int samples=0,doors=0,wrong=0;
    for(u64 seed:{homeSeed,u64(394)})for(int line:{-15,-10,0,5,10,15})for(int z:{-84,-4,0,8,48,19724}){
        Cell id{line,0,z};
        V tracks={40,Arcade::ground,0};
        for(int i=0;i<1062;i++){
            double t=i*.101314257;
            bool atStop=false;
            Tramway::traffic(id,tracks,t,t,seed,32.f,[&](const Tramway::Car& car){
                if(car.line==line&&car.stopped&&len(car.frame.p-tracks)<20.f)atStop=true;
            });
            float phase=Tramway::phase(t,Tramway::clockOffset(id,seed));
            bool indicated=phase<Tramway::dwell/Tramway::period;
            wrong+=atStop!=indicated;
            doors+=atStop;samples++;
        }
    }
    printf("%d tram observations, %d during stops, %d incorrect readings\n",samples,doors,wrong);
    return !wrong&&doors>5000;
}

// Sample the corners as well as the centre of every basket path. Nothing
// static or rotating can intrude into the passenger space on the return.
static bool cycles(){
    Game g;g.restart(homeSeed);
    int cycles=0,rides=0,cues=0;
    float drift=0;
    for(int line:{0,5,-5,10,-10})for(int z=-32;z<=32;z+=4)for(int bank:{0,1}){
        Cell id{line+bank,0,z};
        auto c=Concourse::plan(id,g.city.seed);
        if(!c||c.trade!=Concourse::Water)continue;
        g.city.origin=id;
        auto wheels=g.city.get(id).wheels;
        for(auto w:wheels){
            for(float dx:{-1.412f,0.f,1.462f})for(float dz:{-1.191f,0.f,1.191f}){
                auto& r=g.r;r=Runner{};g.haulTime=.005;g.city.origin=id;
                V offset=X*dx+Z*dz;
                r.p=w.foot(g.haulTime,0)+offset+Y*.001f;
                r.forward=Z;r.grounded=true;r.carrier=w.id;
                g.city.refresh(r.p,true);
                float worst=0;
                int i=0;
                for(;i<int(round(w.turn/tick));++i){
                    g.step({});
                    for(auto& e:g.events.sounds)cues+=e.type==Cue::Dip;
                    g.events.sounds.clear();
                    V p=w.foot(g.haulTime,0)+offset;
                    worst=std::max(worst,len(p-r.p));
                    if(r.carrier!=w.id||worst>.01f||!r.grounded)break;
                }
                drift=std::max(drift,worst);
                ++cycles;rides+=i==int(round(w.turn/tick));
            }
        }
    }
    printf("%d/%d full rotations, %.5f m max drift, %d dips\n",rides,cycles,drift,cues);
    return rides>=54&&rides==cycles&&cues==rides*Noria::buckets;
}

static bool boarding(){
    Game g;g.restart(homeSeed);
    Cell cell{0,0,4};
    g.city.origin=cell;
    auto wheels=g.city.get(cell).wheels;
    if(wheels.empty())return false;
    auto w=wheels.front();
    int crossed=0;
    for(float t:{.08f,.127f,.197f,.291f})for(int push:{79,86,93,103}){
        auto& r=g.r;r=Runner{};g.city.origin=cell;
        g.haulTime=23.693+t;
        r.p={37.19f,-15.997f,2.343f};r.forward=w.side();
        g.city.refresh(r.p,true);
        int steps=0;
        for(int i=0;i<931;i++){
            Input in;
            if(i<104)in.advance=1;
            if(i==push)in.jump=true;
            if(g.haulTime>=30.291)in.advance=-1;
            g.step(in);g.events.sounds.clear();
            steps+=r.carrier==w.id;
        }
        float rise=Concourse::plan(cell,g.city.seed).deck;
        bool arrived=steps>597&&r.grounded&&!r.carrier&&fabsf(r.p.y-rise)<.069f;
        crossed+=arrived;
        if(!arrived)printf("Missed jump at %.2f/%d. Rode %d ticks to %.2f %.2f %.2f\n",t,push,steps,r.p.x,r.p.y,r.p.z);
    }
    printf("%d/16 running jumps onto the wheel and exits to the upper landing\n",crossed);
    return crossed==16;
}

// Gravity tilts in the middle of these stairs. Losing the tangent
// shifts the runner more than half a metre into a planter on descent.
static bool aqueduct(){
    Game g;
    int slopes=0,passed=0;
    for(u64 seed:{homeSeed,u64(78127),u64(139)}){
        g.restart(seed);
        for(int line:{-10,-5,0,5,10})for(int z=-54;z<54;z++)for(int k:{0,1}){
            Cell id{line+k,0,z};auto c=Concourse::plan(id,seed);
            if(!c||c.trade!=Concourse::Water||c.roof!=Concourse::Court)continue;
            Borough base{id,seed};Bazaar b{base,c};
            for(int dir:{1,-1}){
                auto& r=g.r;g.city.origin=id;r=Runner{};
                float u=b.first-3.7f;
                V start=b.at(3.35f,c.arch,13.411f*c.bank),end=b.at(u,b.upper,start.z);
                if(dir<0)std::swap(start,end);
                r.p=start+Y*.002f;r.forward=b.side()*dir;
                g.city.refresh(r.p,true);
                FlightPace check;
                bool steady=true;
                float minSpeed=25;int air=0;
                for(int i=0;i<1517;++i){
                    g.step({.advance=1});g.events.sounds.clear();
                    if(i>86){
                        measurePace(minSpeed,i*tick,r.speed());
                        steady&=check.holds(r,i*tick,11.55f);
                        air+=!r.grounded;
                        if(r.speed()<.15f)break;
                    }
                    if(dot(end-r.p,r.forward)<0)break;
                }
                slopes++;
                if(len(r.p-end)<.48f&&steady&&!air)passed++;
                else if(slopes-passed<=6)printf("lost %lld/%lld dir%d %.3f/%.3f pos%.3f %.3f %.3f min%.2f air%d\n",id.x,id.z,dir,c.arch,b.upper,r.p.x,r.p.y,r.p.z,minSpeed,air);
            }
        }
    }
    printf("roof stairs %d/%d passed\n",passed,slopes);
    return slopes>=24&&passed==slopes;
}

// Follow every finished roof link in both directions. Keep the first
// few metres of each landing in the test, including approaches on a fold.
static bool laundry(){
    int all=0,failed=0,bends=0;
    for(u64 seed:{homeSeed,u64(15761),u64(82543)}){
        Game g;g.restart(seed);
        for(int line:{-5,0,5})for(int z=-16;z<=16;++z)for(int bank:{0,1}){
            Cell a{line+bank,0,z},d=a-CZ;
            auto c=Concourse::plan(a,seed);
            if(!c)continue;
            Borough survey(a,seed);
            Bazaar site(survey,c);
            site.laundryWalk();
            if(survey.ch.roads.empty())continue;
            auto &span=survey.ch.roads.back();
            for(int sign:{-1,1})for(float off:{0.f,1.87f,-1.87f}){
                Cell start=sign<0?a:d,target=sign<0?d:a;
                auto lot=Fold::frame(start,a);
                auto from=lot.point(sign<0?span.points.front().p:span.points.back().p);
                auto to=Fold::frame(target,a).point(sign<0?span.points.back().p:span.points.front().p);
                g.city.origin=start;auto &r=g.r;r=Runner{};
                r.p=from+Y*.002f+X*off-Z*(5.82f*sign);r.forward=Z*sign;
                g.city.refresh(r.p,true);
                int air=0;
                bool reached=false;
                for(int i=0;i<620;i++){
                    g.step(Input{.advance=1});g.events.sounds.clear();
                    if(i>35&&!r.grounded)++air;
                    if(g.city.origin!=target||(r.p.z-to.z)*sign<4.f)continue;
                    reached=std::abs(r.p.y-to.y)<.07f&&r.speed()>11.4f;
                    break;
                }
                if(!reached||air){
                    if(++failed<10)printf("Broken laundry walk at %lld %lld, seed %llu, dir %d offset %.2f y %.2f, expected %.2f, air %d\n",
                        (long long)a.x,(long long)a.z,(unsigned long long)seed,sign,off,r.p.y,to.y,air);
                }
                ++all;bends+=Fold::turn(a,-1)!=0;
            }
        }
    }
    printf("Roof links %d of %d, %d runs across bends\n",all-failed,all,bends);
    return !failed&&all>=100&&bends>=36;
}

static bool forging(){
    Game g;g.restart(homeSeed);
    int n=0,lost=0,missed=0,exits=0,rounds=0;
    float drift=0;
    for(int x:{-5,0,5,10,-10})for(int z=-32;z<=32;z+=4)for(int bank:{0,1}){
        Cell id{x+bank,0,z};
        auto c=Concourse::plan(id,g.city.seed);
        if(!c||c.trade!=Concourse::Foundry)continue;
        g.city.origin=id;
        auto presses=g.city.get(id).presses;
        if(presses.size()!=1){printf("Missing press at %d/%d\n",x+bank,z);return false;}
        auto press=presses.front();
        for(float dx:{-.798f,0.f,.798f})for(float dz:{-.815f,0.f,.815f}){
            Runner& r=g.r;r=Runner{};g.city.origin=id;
            g.haulTime=4.05-press.offset;
            V offset=press.facing*V{dx,0,dz};
            r.p=press.platform(g.haulTime)+offset+Y*.001f;
            r.grounded=true;r.carrier=press.id;
            g.city.refresh(r.p,true);
            bool ok=true;
            int cues=0;
            for(int j=0;j<int(round(2*press.period/tick));j++){
                g.step({});
                for(auto& e:g.events.sounds)cues+=e.type==Cue::Strike;
                g.events.sounds.clear();
                float delta=len(press.platform(g.haulTime)+offset-r.p);
                if(delta>.01f||!r.grounded||r.carrier!=press.id){
                    ok=false;
                    if(lost<3)printf("Press %d/%d, side %.2f depth %.2f, at %.3f delta %.4f m, grounded %d carried %d\n",x+bank,z,dx,dz,g.haulTime,delta,int(r.grounded),!!r.carrier);
                    break;
                }
                drift=std::max(drift,delta);
            }
            n++;lost+=!ok;missed+=ok&&cues<2;
        }
        g.city.origin=id;
        auto &r=g.r;
        r=Runner{};g.haulTime=6.521-press.offset;
        r.p=press.platform(g.haulTime)+Y*.002f;r.forward=-press.facing.z;
        r.grounded=true;r.carrier=press.id;
        g.city.refresh(r.p,true);
        for(int j=0;j<202;j++){g.step({});g.events.sounds.clear();}
        float height=press.base.y+DropForge::low+DropForge::lift;
        for(int j=0;j<66;j++){g.step(Input{.advance=1});g.events.sounds.clear();}
        bool reached=!r.carrier&&r.grounded&&fabsf(r.p.y-height)<.1f;
        if(!reached&&rounds<5)printf("Exit %d/%d at %.2f %.2f %.2f y %.3f expected %.3f, %d\n",x+bank,z,r.p.x,r.p.y,r.p.z,r.p.y,height,int(r.grounded));
        exits+=reached;rounds++;
    }
    printf("%d starting positions, %d lost riders, %d missed strokes, max drift %.4f, %d/%d upper exits\n",n,lost,missed,drift,exits,rounds);
    return n>=54&&!lost&&!missed&&exits==rounds;
}

static bool awnings(){
    Game g;g.restart(homeSeed);
    int climbs=0,runs=0,fail=0;
    for(int line:{-5,5,-10,10})for(int z=-20;z<=20;z++)for(int hand:{0,1}){
        Cell id{line+hand,0,z};
        auto c=Concourse::plan(id,homeSeed);
        if(!c||c.trade!=Concourse::Spices)continue;
        auto go=[&](V foot,V face){
            g.city.origin=id;
            Runner &r=g.r;r=Runner{};r.p=foot;r.forward=face;
            g.city.refresh(r.p,true);
        };
        for(int s:{-1,1}){
            Runner &r=g.r;
            float x=c.bank*(23.258f-40.f);
            go({x,c.deck+.003f,0},Z*s);
            int dropped=0;
            FlightPace climb;
            bool steady=true;
            for(int t=0;t<539&&r.p.z*s<17.9f;t++){
                g.step(Input{.advance=1});g.events.sounds.clear();
                if(t>12&&!r.grounded)dropped++;
                steady&=climb.holds(r,t*tick,11.4f);
            }
            climbs++;
            if(fabsf(r.p.z)<17.7f||r.p.y<c.deck+6.5f||dropped||!steady){
                if(++fail<=12)printf("ascent %lld/%lld /%d x %.2f y %.2f deck %.2f z %.2f air %d speed %.3f\n",id.x,id.z,s,r.p.x,r.p.y,c.deck,r.p.z,dropped,r.speed());
                continue;
            }
            r.forward=-X*c.bank;r.v={};
            bool arrived=false;dropped=0;
            for(int t=0;t<653;t++){
                g.step(Input{.advance=1});g.events.sounds.clear();
                if(t>12&&!r.grounded)dropped++;
                if(g.city.origin==id-Cell{c.bank,0,0}&&r.p.x*c.bank<17){
                    arrived=r.p.y>c.deck+6.5f;break;
                }
            }
            runs++;
            if(!arrived||dropped||r.speed()<11.4f){
                if(++fail<=12)printf("span %lld/%lld /%d x %.2f y %.2f z %.2f air %d speed %.3f\n",id.x,id.z,s,r.p.x,r.p.y,r.p.z,dropped,r.speed());
            }
        }
    }
    printf("%d flights, %d canopy runs, %d failures\n",climbs,runs,fail);
    return climbs>32&&runs>32&&fail==0;
}

int main(){
    bool good=walks();
    good&=sprint();
    good&=deliveries();
    good&=elevators();
    good&=clocks();
    good&=cycles();
    good&=aqueduct();
    good&=boarding();
    good&=laundry();
    good&=forging();
    good&=awnings();
    return !good;
}
