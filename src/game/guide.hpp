#pragma once
#include "route.hpp"
#include <condition_variable>
#include <mutex>
#include <thread>

namespace gs::routes {

// One request can supersede another, including while the ray is being
// traced. Never make the simulation or drawing wait for a new survey.
class Worker {
    std::atomic<u64> serial{};
    std::mutex gate;
    std::condition_variable wake;
    std::thread thread;
    Request pending;
    Path output;
    bool halt=false,posted=false,ready=false,preliminary=false;
    void publish(Path path,bool preview){
        std::lock_guard lock(gate);
        if(path.generation!=serial.load())return;
        output=std::move(path);ready=true;preliminary=preview;
    }
    void loop(){
        for(;;){
            Request r;
            {
                std::unique_lock lock(gate);
                wake.wait(lock,[&]{return posted||halt;});
                if(halt)return;
                r=pending;posted=false;
            }
            Atlas map(r,&serial);
            if(!r.pin.valid){
                r.pin=map.pick(r.eye,r.aim);
                if(map.stopped())continue;
                publish({r.origin,r.pin,{},r.generation},r.pin.valid);
                if(!r.pin.valid)continue;
            }
            auto route=Plot(map).find(r.from,r.pin);
            if(map.stopped())continue;
            publish(std::move(route),false);
        }
    }
public:
    void cancel(){
        serial.fetch_add(1);
        std::lock_guard lock(gate);posted=ready=false;
    }
    void post(Request r){
        if(!thread.joinable())thread=std::thread(&Worker::loop,this);
        r.generation=serial.fetch_add(1)+1;
        {
            std::lock_guard lock(gate);pending=r;posted=true;ready=false;
        }
        wake.notify_one();
    }
    bool take(Path& path,bool& preview){
        std::lock_guard lock(gate);
        if(!ready)return false;
        ready=false;
        if(output.generation!=serial.load())return false;
        path=std::move(output);preview=preliminary;return true;
    }
    ~Worker(){
        if(!thread.joinable())return;
        serial.fetch_add(1);
        {std::lock_guard lock(gate);halt=true;}
        wake.notify_one();thread.join();
    }
};
struct Guide {
    Worker worker;
    Path path;
    int first=0;
    float cooldown=0,gapTime=0,hold=0,reached=0,missed=0;
    bool busy=false,armed=false;
    V attempt{};
    void clear(){
        worker.cancel();path={};first=0;busy=armed=false;
        cooldown=gapTime=hold=reached=missed=0;
    }
    void mark(const Game& game,V eye,V aim){
        clear();busy=armed=true;attempt=game.r.p;
        worker.post({game.city.origin,game.city.seed,game.r.p,eye,norm(aim),{},0,game.haulTime,game.r.carrier});
    }
    void destination(const Game& game,Anchor door){
        clear();
        auto f=Fold::frame(game.city.origin,door.cell);
        V p=f.point(door.at);
        path.origin=game.city.origin;
        path.pin={p,f.b*door.up,door.cell,true,p};
        if(len2(p-game.r.p)<sq(1.91f)){
            path.arrived=true;
            reached=.86f;
            return;
        }
        busy=true;
        attempt=game.r.p;
        worker.post({path.origin,game.city.seed,game.r.p,{},{},path.pin,0,game.haulTime,game.r.carrier});
    }
    void button(bool down,float dt){
        if(!down)armed=false;
        if(armed&&(hold+=dt)>.425f)clear();
    }
    Frame3 local(const Game& g)const{return Fold::frame(g.city.origin,path.origin);}
    // Read the same clock as the actual cage. A missed car keeps its
    // schedule, and the label counts down to the next one.
    struct Arrival {
        V door{},deck{};
        float seconds=0;
        bool aboard=false,ready=false,leaving=false,cable=false,tram=false;
        explicit operator bool()const{return aboard||ready||seconds>0;}
    };
    Arrival lift(const Game& g)const{
        auto to=local(g);
        if(auto line=crossing(g,path,first)){
            if(line.tram){
                V target=line.aboard?line.island:line.ready?line.deck:line.island;
                return {target,line.deck,line.seconds,line.aboard,line.ready,false,false,true};
            }
            V wait=line.island+X*(line.lane*2.192f);
            V target=line.aboard?line.island:line.ready?line.deck:wait;
            return {target,line.deck,line.seconds,line.aboard,line.ready,false,true};
        }
        for(int i=std::max(1,first);i<int(path.steps.size())&&i<first+14;i++){
            const auto& s=path.steps[i];
            if(s.move!=Move::Lift)continue;
            V start=to.point(s.edge),end=to.point(s.p);
            if(len2(g.r.p-start)>sq(14.f)&&!g.r.carrier)continue;
            for(auto& car:g.city.lifts){
                bool rising=dot(end-start,car.pose.b*car.face.y)>0;
                V door=car.pose.point(car.foot+car.face.y*(rising?0.f:car.rise));
                if(len2(door-start)>.15f)continue;
                V deck=car.pose.point(car.at(g.haulTime));
                bool onboard=car.id==g.r.carrier;
                float leg=car.leg();
                if(!onboard&&len2(g.r.p-end)<sq(2.17f))return {};
                double t=g.haulTime+car.phase+(rising?0:leg)+(onboard?leg:0);
                float phase=float(fmod(t,2.*leg));
                if(phase<0)phase+=2*leg;
                bool still=phase<LiftCar::stop-(onboard?.17f:.47f);
                return {onboard?end:door,deck,still?0.f:2*leg-phase,onboard,still,!rising};
            }
        }
        return {};
    }
    Move cue(V p)const{
        if(busy||reached>0||!path.arrived)return Move::Walk;
        float dist=0;
        for(int i=first+1;i<int(path.steps.size())&&dist<16.f;++i){
            auto& step=path.steps[i];
            if(step.move==Move::Walk){dist+=len(p-step.p);p=step.p;continue;}
            if(step.move==Move::Ride||step.move==Move::Lift)break;
            auto dir=norm(reject(step.p-path.steps[i-1].p,step.up));
            float ahead=dot(step.edge-p,dir);
            if(ahead>-.62f&&dist+ahead<14.5f)return step.move;
            break;
        }
        return Move::Walk;
    }
    float distance(V p)const{
        // Measure along the run. A dot on the ceiling may be only six
        // metres away with two full flights still ahead.
        auto& line=path.steps;
        int n=int(line.size());
        if(!path.arrived||first+1>=n)return len(path.pin.p-p);
        int i=first+1;
        float d=line[i].move==Move::Ride?len(line[first].p-p)+path.extent(i):len(line[i].p-p);
        for(++i;i<n;++i)d+=path.extent(i);
        return d;
    }
    float nearest(V p){
        int count=int(path.steps.size());
        int index=first;
        float best=1.e9f;
        for(int i=0;i<count;i++){
            V a=path.steps[i].p;
            V step=i+1<count&&path.steps[i+1].move!=Move::Ride?path.steps[i+1].p-a:zero;
            float t=sat(dot(p-a,step)/std::max(.0001f,len2(step)));
            float dist=len2(p-a-step*t);
            if(dist<best){best=dist;index=i;}
        }
        first=index;
        return sqrtf(best);
    }
    void update(const Game& g,float dt){
        if(reached>0){if((reached-=dt)<=0)clear();return;}
        if(missed>0)missed=std::max(0.f,missed-dt);
        if(busy){
            bool preview=false;
            if(worker.take(path,preview)){
                first=0;busy=preview;cooldown=.47f;gapTime=0;
                if(!path.pin.valid){missed=.75f;return;}
            }
        }
        if(!path.pin.valid)return;
        auto to=local(g);
        V p=to.local(g.r.p);
        // While aboard, the closest step can already be on the far
        // platform. Keep the current exit signal until we step off.
        auto ride=path.next(first);
        if(g.r.carrier&&ride&&crossing(g,path,first).aboard){
            first=ride.step-1;gapTime=0;return;
        }
        float gap=nearest(p);
        if(busy)return;
        if(path.arrived&&!g.r.carrier&&len2(p-path.pin.p)<sq(2.05f)&&
           fabsf(dot(p-path.pin.p,path.pin.up))<1.35f){
            reached=.86f;
            path.steps.clear();path.rides.clear();first=0;return;
        }
        cooldown=std::max(0.f,cooldown-dt);
        if(auto line=crossing(g,path,first)){
            if(line.aboard)first=path.next(first).step-1;
            if(line.aboard||len2(g.r.p-line.island)<sq(8.46f)){gapTime=0;return;}
        }
        if(!path.rides.empty()&&g.r.carrier){
            for(auto& car:g.city.cars)if(car.key==g.r.carrier){
                // A rider who stayed on past the intended stop needs the
                // next reachable platform, even inside the old arrival radius.
                gap=std::max(gap,4.f);
            }
        }
        if(gap<3.42f||!g.r.grounded){gapTime=0;return;}
        if((gapTime+=dt)<.29f||cooldown>0)return;
        if(!path.arrived&&len2(p-attempt)<sq(9.f))return;
        attempt=g.r.p;
        Pin goal=path.pin;
        goal.p=to.point(goal.p);goal.target=to.point(goal.target);goal.up=to.b*goal.up;goal.face=to.b*goal.face;
        busy=true;worker.post({g.city.origin,g.city.seed,g.r.p,{},{},goal,0,g.haulTime,g.r.carrier});
    }
};
} // namespace gs::routes
