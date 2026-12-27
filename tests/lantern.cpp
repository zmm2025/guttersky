#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

namespace {
int onFoot(Cradle c,u64 seed,float lane,int direction){
    auto a=c.face(c.run(),lane,.021f);
    Game g;
    g.restart(seed,{c.foot,a.p,-a.b.z*direction,a.b.y});
    float slowest=99,drift=0,angle=1;
    bool crown=false;
    int air=0;
    for(int t=0;t<24000;t++){
        Runner& r=g.r;
        V before=Fold::frame(c.foot,g.city.origin).b*r.up;
        g.step({.advance=1});g.events.sounds.clear();
        if(t<103)continue;
        Frame3 frame=Fold::frame(c.foot,g.city.origin);
        V p=frame.point(r.p);
        V up=frame.b*r.up;
        measurePace(slowest,t*tick,r.speed());
        angle=std::min(angle,dot(up,before));
        drift=std::max(drift,fabsf(p.z-a.p.z));
        if(!r.grounded)air++;
        if(t%3==0&&ray(r.p+r.up*.112f,r.up,2.42f,g.city.near)){
            printf("Obstruction in lane %.2f at %.2f %.2f %.2f\n",lane,p.x,p.y,p.z);
            return 1;
        }
        if(slowest<10.86f||angle<.998f||air>3||drift>.31f||g.resetFlash>0)break;
        if(p.y>c.floor+c.height-.84f&&dot(up,Y)<-.993f)crown=true;
        if(crown&&p.y<c.floor+.449f&&p.x*direction>0&&dot(up,Y)>.995f){
            printf("Loop %.1fm lane %.1f direction %d, %.1fs, min %.3fm/s, air %d, drift %.4fm\n",
                   c.length(),lane,direction,g.clock,slowest,air,drift);
            return 0;
        }
    }
    printf("Failed on foot seed %llu, lane %.1f, time %.2f, min %.3f, angle %.6f, air %d, drift %.4f\n",
           (unsigned long long)seed,lane,g.clock,slowest,angle,air,drift);
    return 1;
}

int gait(const Lamplighter& m){
    float error=0,slip=0;
    for(double t=0;t<m.hall.length()/m.speed;t+=.013){
        for(int car=0;car<m.cars();car++)for(int j=0;j<4;j++){
            auto u=m.leg(t,car,j),v=m.leg(t+tick,car,j);
            error=std::max(error,fabsf(len(u.knee-u.ankle)-4.657f));
            if(u.planted&&v.planted)slip=std::max(slip,len(u.pad.p-v.pad.p));
        }
    }
    printf("Lower leg length error %.6fm, slip in stance %.6fm\n",error,slip);
    return error>.00018f||slip>.0008f;
}

int ride(const Lamplighter& m,int car,float offset){
    const auto& c=m.hall;
    double begin=car*.914+6.66;
    Frame3 deck=m.deck(begin,car);
    Game g;
    g.haulTime=begin;
    auto read=Weir::read(c.foot,deck.p,homeSeed);
    Frame3 floor=Fold::frame(read.cell,c.foot)*deck;
    V base={offset*.871f,.00015f,offset};
    g.restart(homeSeed,{read.cell,floor.point(base),-floor.b.z,floor.b.y});
    g.r.grounded=true;g.r.carrier=m.token(car);
    float drift=0,vert=0,lean=1;
    int lost=0;
    for(int n=0;n*tick<c.length()/m.speed+.13;n++){
        g.step({});g.events.sounds.clear();
        auto at=Fold::frame(c.foot,g.city.origin);
        auto current=m.deck(g.haulTime,car);
        V q=current.local(at.point(g.r.p));
        float d=len(reject(q-base,Y));
        drift=std::max(d,drift);vert=std::max(vert,fabsf(q.y));
        lean=std::min(lean,dot(at.b*g.r.up,current.b.y));
        if(!g.r.grounded||g.r.carrier!=m.token(car))lost++;
        if(d>.51f||lost>3)break;
    }
    printf("Car %d offset %.2f losses %d drift %.5fm vertical %.5fm alignment %.6f\n",car,offset,lost,drift,vert,lean);
    return lost||drift>.025f||vert>.061f||lean<.992f;
}

int board(const Lamplighter& m,double phase){
    Game g;
    LighterRun script;
    g.haulTime=phase;
    g.depart(script.stop);
    int rides=0;
    for(int t=0;t<1560+int(LighterRun::climb/tick);t++){
        g.step(script.input(g));g.events.sounds.clear();
        if(g.r.carrier==m.token(0))rides++;
        if(script.aboard&&g.r.carrier!=m.token(0))return 1;
    }
    printf("Boarding departure %.2f, %.2fs on leading car, draft %.2f, machinery %.2f\n",
           phase,rides*tick,g.garden.draft,g.garden.boiler);
    return !script.aboard||rides<942||g.garden.draft<.9f||g.garden.boiler<.89f;
}

// Approach every stair from both landings. Use the swept centre line
// of the upper glasshouse so the runner also encounters its full bend.
int streets(Cradle c,u64 seed){
    int failed=0,count=0;
    float worst=100;
    for(int j=0;j<c.count();++j){
        if(!c.upright(j))continue;
        auto id=c.tile(j);
        auto tile=City::build(id,seed);
        int bay=(j%c.half()-c.curves-1+(j>=c.half()?5:0))%11;
        for(bool high:{false,true}){
            std::vector<V> points;
            if(high){
                if(tile.roads.size()<2)continue;
                for(auto& q:tile.roads[0].points)points.push_back(q.p);
                points.insert(points.begin(),points.front()-X*1.752f);
                points.push_back(points.back()+X*1.752f);
            }else{
                if(bay!=0&&bay!=4&&bay!=8)continue;
                float z=.5f*c.bay()-3.887f;
                points={{-36.732f,Lantern::tier,z},{25.72f,Lantern::tier,z}};
            }
            auto start=placement(c.foot,id,seed);
            Cell base=Weir::read(c.foot,start.point(points[0]),seed).cell;
            auto floor=placement(base,id,seed);
            for(int hand:{1,-1}){
                if(hand<0)std::reverse(points.begin(),points.end());
                Game g;
                auto forward=norm(reject(points[1]-points[0],Y));
                g.restart(seed,{base,floor.point(points[0]+Y*.131f),floor.b*forward,floor.b.y});
                size_t next=1;
                bool end=false;
                FlightPace check;
                for(int t=0;t<2630;t++){
                    auto &r=g.r;
                    auto f=placement(g.city.origin,id,seed);
                    V q=f.local(r.p);
                    V d=norm(reject(points[next]-points[next-1],Y));
                    float a=dot(points[next]-q,d);
                    if(a<.84f){
                        if(next+1==points.size()){end=true;break;}
                        next++;
                    }
                    V target=points[next];
                    if(next+1<points.size()&&a<2.41f)target+=norm(points[next+1]-target)*(2.41f-a);
                    V dir=f.b*reject(target-q,Y);
                    g.step(steer(r,dir,dir));g.events.sounds.clear();
                    if(t<90)continue;
                    measurePace(worst,t*tick,r.speed());
                    if(!check.holds(r,t*tick,10.8f)||!r.grounded||g.resetFlash>0)break;
                }
                if(!end)printf("Blocked on bridge %d lane %d direction %d at %.2fs\n",j,int(high),hand,g.clock);
                failed+=!end;
                ++count;
            }
        }
    }
    printf("%d/%d uninterrupted bridge runs, slowest %.3f m/s\n",count-failed,count,worst);
    return failed||count!=28;
}


// Every receiver has a stair from the street. The two return landings
// must stay clear in both directions, on the inverted bank as well.
int airCourt(Cradle c,u64 seed){
    int failed=0,total=0;
    float worst=100.f;
    auto climb=[&](Cell bank,std::vector<V> path){
        Game g;
        ArcadeRun trial;
        g.restart(seed,{bank,path[0]+Y*.017f,norm(reject(path[1]-path[0],Y))});
        float pace=100.f;
        int air=0;
        V p{};
        FlightPace check;
        bool steady=true;
        for(int i=0;i<4710&&!trial.done;i++){
            g.step(trial.follow(g,bank,path,2.234f));g.events.sounds.clear();
            p=Fold::frame(bank,g.city.origin).point(g.r.p);
            if(i<102)continue;
            measurePace(pace,i*tick,g.r.speed());
            if(!g.r.grounded)air++;
            steady&=check.holds(g.r,i*tick,11.4f);
            if(g.resetFlash>0||!steady)break;
        }
        worst=std::min(worst,pace);total++;
        if(!trial.done||!steady||air>2||fabsf(p.y-path.back().y)>.381f){
            printf("Air court stopped at %.2f %.2f %.2f, step %d of %d, min %.2f m/s\n",
                p.x,p.y,p.z,trial.corner,int(path.size()),pace);
            failed++;
        }
    };
    for(Cell base:{c.foot,c.crown()})for(int hand:{-1,1})for(int end:{-1,0,1}){
        float s=float(hand),k=end?float(end):1.f;
        float h=c.terrace,l=c.floor,mid=(Borough::street+h)*.5f;
        auto a=[&](float x,float y,float z){return V{s*x,y,k*z};};
        climb(base+Cell{hand,0,end},{
            a(34,-16,-34),a(-29.17f,mid,-34),a(-29.17f,mid,-23.456f),a(29.86f,h,-23.456f),a(29.86f,h,-15.23f)});
        if(!end)continue;
        Cell side=base+Cell{0,0,end};
        float door=c.spanZ+1.597f+c.datum*k-80.f;
        std::vector<V> path={a(33.027f,h,door-25.f),a(33.027f,l,32.948f),a(0,l,32.948f),a(0,l,door-1.5f),
            a(0,l,c.datum*k+17.f-80.f),a(0,h,c.datum*k+7.f-80.f)};
        climb(side,path);
        std::reverse(path.begin(),path.end());
        climb(side,path);
    }
    printf("%d/%d air court stairs, slowest %.3fm/s\n",total-failed,total,worst);
    return failed;
}

// A support strut used to obstruct the turn from roof to balcony.
int balcony(u64 seed){
    Game g;
    CourtRun trial;
    if(!trial.start(g,seed))return 1;
    auto &run=trial.run;
    FlightPace pace;
    for(int t=0;t<5490&&!run.done;t++){
        g.step(trial.input(g));g.events.sounds.clear();
        if(g.resetFlash>0)break;
        if(g.clock>trial.arrival+1.22f&&!pace.holds(g.r,g.clock,9.f))break;
    }
    auto p=Fold::frame(CX,g.city.origin).point(g.r.p);
    if(run.done&&fabsf(p.y-Cradle::floor)<.231f)return 0;
    printf("Lift exit seed %llu stopped at %.2f %.2f %.2f step %d\n",(unsigned long long)seed,p.x,p.y,p.z,run.corner);
    return 1;
}

int exchange(float start){
    Game g;
    GlassRun run;
    run.leave=start;
    g.haulTime=LighterRun::depart;
    g.depart(LighterRun::stop);
    FlightPace pace;
    for(int t=0;t<7040;t++){
        auto in=run.input(g);
        if(run.done)return 0;
        g.step(in);g.events.sounds.clear();
        if(g.resetFlash>0)break;
        if(run.landed&&(!g.r.grounded||!pace.holds(g.r,g.clock-start,10.64f)))break;
    }
    printf("Missed exchange leaving at %.2fs, corner %d, time %.2fs\n",start,run.leg,g.clock);
    return 1;
}

int airHouses(){
    int count=0,bad=0;
    float lo=98,hi=0;
    for(int i=0;i<3;i++){
        auto seed=homeSeed+719*i;
        auto shaft=Cradle::plan(0,0,seed);
        for(int j=0;j<shaft.count();++j){
            auto id=shaft.tile(j);
            auto tile=City::build(id,seed);
            auto seat=placement(shaft.foot,id,seed);
            for(auto& field:tile.fields){
                float k=sign(field.at.x),top=field.height-2.816f;
                auto read=Weir::read(shaft.foot,seat.point(field.at),seed);
                Frame3 floor=placement(read.cell,id,seed);
                V q=field.at;
                Game game;
                game.restart(seed,{read.cell,floor.point(q+Y*.013f),floor.b.x*k,floor.b.y});
                bool land=false;
                float peak=0;
                for(int t=0;t<782;t++){
                    Input in{};
                    in.jump=t==15;in.jumpDown=t>=15&&t<80;
                    if(q.y>=top-6.438f||peak>top)in.advance=q.x*k<fabsf(field.at.x)+7.613f?1:0;
                    game.step(in);game.events.sounds.clear();
                    auto pos=Fold::frame(read.cell,game.city.origin).point(game.r.p);
                    q=floor.local(pos);
                    peak=std::max(peak,q.y);
                    if(q.x*k>=fabsf(field.at.x)+4.f&&fabsf(q.y-top)<.176f&&game.r.grounded){land=true;break;}
                }
                if(!land)printf("Missed fan deck in bay %d at %.2f %.2f\n",j,field.at.x,field.at.z);
                lo=std::min(lo,peak-top);hi=std::max(hi,peak-top);
                count++;bad+=!land;
            }
        }
    }
    printf("Fan deck landings %d of %d, %.2f to %.2fm of clearance\n",count-bad,count,lo,hi);
    return bad||!count;
}
}

int main(){
    auto c=Cradle::plan(0,0,homeSeed);
    if(!c)return 2;
    Lamplighter worker{c};
    int failures=gait(worker);
    for(double t:{-.289,-.177,0.,.144,.297})failures+=board(worker,LighterRun::depart+t);
    for(int car:{0,2,5})for(float x:{0.f,-3.814f,3.554f})failures+=ride(worker,car,x);
    for(int i=0;i<52;i++)failures+=balcony(i?10000+hash64(i*7783)%90000:homeSeed);
    for(int i=0;i<11;i++)failures+=exchange(16.277f+LighterRun::climb+.105f*i);
    failures+=airHouses();
    for(u64 seed:{homeSeed,homeSeed+1681,homeSeed+39111})
        failures+=streets(Cradle::plan(0,0,seed),seed);
    for(auto [group,z]:std::array<std::pair<int,int>,3>{{{0,0},{3,-46},{-3,0}}}){
        u64 seed=homeSeed;
        auto shaft=Cradle::plan(group,z,seed);
        for(int t=0;t<100&&!shaft;t++)shaft=Cradle::plan(group,z,++seed);
        if(!shaft){++failures;continue;}
        failures+=airCourt(shaft,seed);
        for(int hand:{-1,1})for(float x:{-2.51f,0.f,2.62f})failures+=onFoot(shaft,seed,x,hand);
    }
    printf("%d shaft failures\n",failures);
    return failures!=0;
}
