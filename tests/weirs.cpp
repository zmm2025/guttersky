#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

namespace {
// The spray and the expanding rings travel with the water, even when
// the player leaves a cell, changes direction or stops taking steps.
bool wakeTrail(){
    Solid channel({0,-1,0},{60,2,80},{},Kind::Channel);
    Scene scene(&channel,1);
    Runner r;
    r.p={0,.03f,22};
    Events ev;
    for(int i=0;i<230;i++)r.tick(scene,{},Input{.advance=1},ev);
    if(r.splashes<5)return false;
    int live=0;
    Frame3 local{{-31,4,19},Basis{}.turn(X,pi*.5f)};
    Runner turned=r;turned.rebase(local);
    for(size_t i=0;i<r.wakes.size();i++){
        auto& a=r.wakes[i];auto& b=turned.wakes[i];
        if(a.age>=Runner::Wake::life)continue;
        if(fabsf(a.at.y)>.002f||len(local.point(a.at)-b.at)>.001f||
           dot(local.b*a.along,b.along)<.999f||dot(local.b*a.normal,b.normal)<.999f)return false;
        live++;
    }
    if(live<3)return false;
    for(int i=0;i<280;i++)r.tick(scene,{},Input{},ev);
    return std::all_of(r.wakes.begin(),r.wakes.end(),[](auto& mark){return mark.age>=Runner::Wake::life;});
}

// The delivery carrier stays off the jumping line at both stations.
// Board from the lower wharf, ride past the floor joists and continue
// along the working street. Also stay aboard for an entire return.
bool carriage(u64 seed,const Weir& w,const Ropewalk& block,bool board){
    auto deck=w.surface(block.mid,block.walk);
    auto id=w.tile(Weir::arcs+block.bay,-1);
    auto page=City::build(id,seed);
    if(page.bales.size()!=1)return false;
    auto lift=page.bales.front();
    auto pose=placement(w.foot,id,seed);
    float wharf=block.base+2.913f;
    if(len2(deck.point({-1.711f,wharf,block.cut})-pose.point(lift.lower))>sq(.003f))
        return false;
    Game g;
    g.haulTime=lift.leg()*2.-lift.phase+.18;
    float side=block.cut>0?-1.f:1.f;
    if(board)g.haulTime-=1.062;
    auto start=board?deck.point({-3.126f,block.base+.017f,block.cut+side*8.349f}):pose.point(lift.lower+Y*.001f);
    auto cell=Weir::read(w.foot,start,seed).cell;
    auto here=Fold::frame(cell,w.foot);
    g.restart(seed,{cell,here.point(start),here.b*deck.b.x,here.b*deck.b.y});
    int lost=0,riding=0;
    float drift=0;
    bool aboard=false,atDock=false;
    for(int i=0;i<int((2*lift.leg()+.39f)/tick);++i){
        V p=deck.local(Fold::frame(w.foot,g.city.origin).point(g.r.p));
        auto now=lift.age(g.haulTime);
        Input input;
        if(board){
            if(!atDock){
                float distance=(p.z-block.cut)*side;
                input.sideways=-side*std::clamp(distance*.384f,0.f,.785f);
                if(distance<.431f){
                    if(fabsf(p.y-wharf)>.138f)return false;
                    atDock=true;
                }else if(i>302)return false;
            }else if(!aboard){
                input.advance=p.x< -1.953f?.343f:0;
                if(fabsf(p.x+1.711f)<.28f&&g.r.carrier==lift.id)aboard=true;
                if(now>lift.dwell&&!aboard)return false;
            }else if(now>=lift.leg()&&now<lift.leg()+lift.dwell){
                input.advance=-.642f;
                if(p.x< -2.981f&&g.r.grounded&&g.r.carrier!=lift.id)
                    return riding>140&&!lost&&fabsf(p.y-block.hall)<.116f;
                if(p.y<block.hall-.149f)return false;
            }
        }
        g.step(input);g.events.sounds.clear();
        if(g.resetFlash>0||lost)return false;
        if(g.r.carrier==lift.id)riding++;
        else if(!board||(aboard&&now<lift.leg()))lost++;
        if(!board){
            V at=Fold::frame(w.foot,g.city.origin).point(g.r.p);
            drift=std::max(drift,len(at-pose.point(lift.top(g.haulTime))));
        }
    }
    return !board&&drift<.008f&&!lost;
}

// Exercise the dry upper paths with the ordinary movement controller.
// A missed wall run must leave the player a walkable exit on either side.
bool crossFloor(u64 seed,const Weir& w,const RiverWard& yard,float side){
    using T=RiverWard;
    std::vector<V> way;
    bool recovery=yard.trade==T::Filter;
    if(recovery){
        way={{-.24f,.035f,-side*9.6f},{-.24f,0,-side*3.f},{1.8f,-yard.deck,-side*.96f},
             {5.86f,-yard.deck+.093f,-side*.62f},{5.94f,0,side*7.18f},{.1f,0,side*8.4f}};
    }else if(yard.trade==T::Vats){
        float high=(5.727f+.153f*yard.bays)*2-yard.deck+Noria::offset;
        way={{-4.808f,.068f,-8.2f},{-4.808f,high*.5f,11.4f},{-8.281f,high*.5f,11.03f},
             {-8.181f,high,-11.3f},{5.326f,high,-11.35f}};
        if(side<0){std::reverse(way.begin(),way.end());way[0].y+=.04f;}
    }else if(yard.trade==T::Granary){
        way={{-5.373f,.033f,side*17.684f},{-5.373f,5.841f,side*.154f},
             {17.271f,5.841f,.06f},{17.24f,0,-side*16.52f}};
    }else return true;
    Frame3 work=yard.frame(w);
    work.p+=work.b.y*yard.deck;
    Cell start=Weir::read(w.foot,work.p,seed).cell;
    auto frame=Fold::frame(start,w.foot)*work;
    Game g;
    g.restart(seed,{start,frame.point(way.front()),frame.b*norm(reject(way[1]-way[0],Y)),frame.b.y});
    int wet=0,high=0;
    float slow=100;
    size_t next=1;
    for(int i=0;i<1320;i++){
        frame=Fold::frame(g.city.origin,w.foot)*work;
        auto at=frame.local(g.r.p);
        if(len(reject(way[next]-at,Y))<(next==1&&recovery?.31f:.61f)){
            if(++next==way.size()){
                bool ok=fabsf(at.y-way.back().y)<.55f&&(recovery?wet>16:high>60&&slow>5.f);
                if(!ok)printf("Floor %d wet %d upper %d slowest turn %.2f\n",yard.trade,wet,high,slow);
                return ok;
            }
        }
        V move=frame.b*(way[next]-at);
        g.step(steer(g.r,move,move-g.r.up*.51f));
        g.events.sounds.clear();
        if(g.resetFlash>0)return false;
        if(next>1)slow=std::min(slow,g.r.speed());
        if(g.r.grounded&&at.y<-.5f)wet++;
        if(g.r.grounded&&at.y>.1f)high++;
    }
    return false;
}
}

int main(){
    // Three unscripted surfaces across both terraces, including water.
    // Move using the regular controller and only use the projected field
    // for steering. A level error, dropped step or lost input is a failure.
    int steps=0,fail=!wakeTrail();
    for(i64 q:{0,1}){
        auto w=Weir::plan(q,0,homeSeed);
        Wetland marsh(w,homeSeed);
        for(float x:{-55.f,11.f,66.f})for(int rev:{0,1}){
            Game g;g.restart(homeSeed);
            auto &r=g.r;
            const unsigned max=150*120;
            float high=-2,low=10,tilt=0,minimum=33;
            int air=0,bad=0;
            Frame3 start=marsh.place(rev?w.length()-5.f:5.f,x,.11f);
            g.city.origin=rev?w.crown():w.foot;
            start=Fold::frame(g.city.origin,w.foot)*start;
            r.p=start.p;
            r.forward=start.b.z*(rev?1.f:-1.f);
            r.up=r.floorN=start.b.y;
            g.city.refresh(r.p,true);
            for(unsigned i=0;i<max;++i){
                auto into=Fold::frame(w.foot,g.city.origin);
                auto before=w.project(into.point(r.p));
                auto next=marsh.place(std::clamp(before.distance+(rev?-4.8f:4.8f),0.f,w.length()),x);
                V look=into.local(next.p)-r.p;
                g.step(steer(r,look,look-r.up*.5f));steps++;
                Frame3 frame=Fold::frame(w.foot,g.city.origin);
                auto where=w.project(frame.point(r.p));
                float error=where.lift-marsh.grade(where.distance,x);
                low=std::min(low,error);high=std::max(high,error);
                auto n=w.surface(where.distance).b.y;
                tilt=std::max(tilt,len(frame.b*r.up-n));
                measurePace(minimum,i*tick,r.speed());
                if(!r.grounded&&i>1)air++;
                if((rev&&where.distance<5.)||(!rev&&where.distance>w.length()-5.))break;
                if(i+1==max||g.resetFlash>0||(i>120&&r.speed()<6.f)||fabsf(where.side-marsh.lateral(where.distance,x))>4.21f||fabsf(error)>2.25f){
                    printf("At step %u, x %.3f d %.4f h %.4f  pos %.3f %.3f %.3f, %.2f m/s\n",i,where.side,where.distance,where.lift,r.p.x,r.p.y,r.p.z,r.speed());
                    bad++;break;
                }
            }
            printf("Line %.1f %s %.2f s, planted %.5f to %.5f, tilt %.5f air %d, min %.3f\n",x,rev?"down":"up",g.clock,low,high,tilt,air,minimum);
            fail+=bad||air>1||minimum<10.5f;
        }
    }
    for(u64 seed:{homeSeed,u64(33077)}){
        auto w=Weir::plan(seed==homeSeed?0:1,seed==homeSeed?0:-46,seed);
        Wetland marsh(w,seed);
        int trades[7]{};
        for(auto& yard:marsh.wards){
            trades[yard.trade]++;
            for(float d:{-1.f,1.f})fail+=!crossFloor(seed,w,yard,d);
        }
        int uses[8]{};
        for(int row=Weir::arcs;row<Weir::arcs+Weir::vertical;row++){
            auto lot=Ropewalk::plan(w,seed,row);
            uses[lot.use]++;
            if(lot.opening==Ropewalk::Well)for(bool board:{true,false}){
                if(!carriage(seed,w,lot,board)){
                    printf("Missed %s loading stage %s\n",lot.name(),board?"from the stair":"on the ride");
                    fail++;
                }
            }
        }
        for(int n:uses)fail+=n!=1;
        if(trades[0]!=2)fail++;
        for(int i=1;i<7;i++)fail+=trades[i]!=1;
    }
    printf("%d steps, %d failed crossings\n",steps,fail);
    return fail;
}
