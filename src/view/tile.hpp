#pragma once
#include "transit.hpp"
#include "panels.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

namespace gs {

// Only the CPU side of a tile is prepared away from the render thread.
// The renderer owns every GL name and all changes to the live city.
struct TileGeometry {
    Batch mesh;
    V center{},half{};
    void bake(const Chunk& ch,u64 seed,int lod,PanelCuts& cuts){
        mesh.clear();
        Architecture{mesh,Rng{ch.key},lod,ch.district}.build(ch);
        if(!ch.id.y)TransitArt{mesh}.tracks(ch.id,seed,lod);
        cuts.solve(mesh);
        if(mesh.data.empty()){center=half=zero;return;}
        V lo=mesh.data.front().pos,hi=lo;
        for(const auto& v:mesh.data){
            V p=v.pos;
            lo={std::min(p.x,lo.x),std::min(p.y,lo.y),std::min(p.z,lo.z)};
            hi={std::max(p.x,hi.x),std::max(p.y,hi.y),std::max(p.z,hi.z)};
        }
        center=(lo+hi)*.5f;half=(hi-lo)*.5f;
    }
};

// At most one replacement is in flight. Re-evaluate what the camera
// needs each frame instead of queueing an old view after a quick turn.
class TileWorker {
    struct Job {Cell id;u64 seed;int lod;};
    Job task{};
    PanelCuts cuts;
    TileGeometry result;
    Chunk chunk;
    std::mutex gate;
    std::condition_variable wake;
    bool posted=false,stopping=false;
    bool busy=false;
    std::atomic<bool> ready=false;
    std::thread thread;

    void work(){
        for(;;){
            Job job;
            {
                std::unique_lock lock(gate);
                wake.wait(lock,[&]{return posted||stopping;});
                if(stopping)return;
                job=task;
                posted=false;
            }
            chunk=City::build(job.id,job.seed,job.lod<2?0:job.lod);
            result.bake(chunk,job.seed,job.lod,cuts);
            ready.store(true,std::memory_order_release);
        }
    }
public:
    bool occupied()const{return busy;}
    void submit(Cell id,u64 seed,int lod){
        if(busy)return;
        busy=true;
        if(!thread.joinable())thread=std::thread(&TileWorker::work,this);
        {
            std::lock_guard lock(gate);
            task={id,seed,lod};
            posted=true;
        }
        wake.notify_one();
    }
    template<class Consume>void collect(Consume consume){
        if(!busy||!ready.load(std::memory_order_acquire))return;
        consume(task.id,task.seed,task.lod,result,chunk);
        ready.store(false,std::memory_order_relaxed);
        busy=false;
    }
    ~TileWorker(){
        if(!thread.joinable())return;
        {
            std::lock_guard lock(gate);
            stopping=true;
        }
        wake.notify_one();
        thread.join();
    }
};

} // namespace gs
