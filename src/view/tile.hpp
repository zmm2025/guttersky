#pragma once
#include "transit.hpp"
#include "panels.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <span>
#include <condition_variable>

namespace gs {

// Only the CPU side of a tile is prepared away from the render thread.
// The renderer owns every GL name and all changes to the live city.
struct TileGeometry {
    Batch mesh;
    std::vector<Site> rotors;
    V center{},half{};
    void bake(const Chunk& ch,u64 seed,int lod,PanelCuts& cuts){
        mesh.clear();
        // A large exhaust can fill the skyline, even when its workshop
        // has changed to the cheapest mesh. Retain only its moving part.
        rotors.clear();
        for(Site s:ch.sites)if(s.type==Monument::Turbine&&(lod<2||s.size>=6.f)){
            // The number of other props varies by detail. A rotor must
            // keep its period and phase when its casing is replaced.
            Cell housing{i64(roundf(s.at.x*8)),i64(roundf(s.at.y*8)),i64(roundf(s.at.z*8))};
            s.key=hashCell(housing,ch.key);
            rotors.push_back(s);
        }
        if(!lod)for(auto& s:ch.shapes)if(s.kind==Kind::Vent&&s.form==Solid::Form::Box){
            Architecture::blowers(s,[&](V p,float radius){
                Cell key{i64(roundf(p.x*8)),i64(roundf(p.y*8)),i64(roundf(p.z*8))};
                rotors.push_back({Monument::Exhaust,p,s.b,radius,hashCell(key,ch.key)});
            });
        }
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

// Keep just one job in flight. One nearby upgrade has priority over
// speculative skyline work. Bound the latter to a short strip of blocks
// so a new view or seed can never build up a long queue.
class TileWorker {
public:
    static constexpr int strip=12;
private:
    struct Slot {Cell id;TileGeometry result;Chunk chunk;};
    std::array<Slot,strip> slots;
    int count=0,level=0;
    u64 seed=0;
    PanelCuts cuts;
    std::mutex gate;
    std::condition_variable wake;
    bool posted=false,stopping=false;
    bool busy=false;
    std::atomic<bool> ready=false;
    std::thread thread;

    void work(){
        for(;;){
            {
                std::unique_lock lock(gate);
                wake.wait(lock,[&]{return posted||stopping;});
                if(stopping)return;
                posted=false;
            }
            for(int i=0;i<count;i++){
                Slot& slot=slots[i];
                slot.chunk=City::build(slot.id,seed,level<2?0:level);
                slot.result.bake(slot.chunk,seed,level,cuts);
            }
            ready.store(true,std::memory_order_release);
        }
    }
    void queue(std::span<const Cell> ids,u64 key,int lod){
        if(busy||ids.empty())return;
        busy=true;
        if(!thread.joinable())thread=std::thread(&TileWorker::work,this);
        {
            std::lock_guard lock(gate);
            count=std::min(int(ids.size()),strip);
            for(int i=0;i<count;i++)slots[i].id=ids[i];
            seed=key;level=lod;
            posted=true;
        }
        wake.notify_one();
    }
public:
    bool occupied()const{return busy;}
    void submit(Cell id,u64 key,int lod){queue({&id,1},key,lod);}
    void skyline(std::span<const Cell> ids,u64 key){queue(ids,key,3);}
    template<class Consume>void collect(Consume consume){
        if(!busy||!ready.load(std::memory_order_acquire))return;
        for(int i=0;i<count;i++){
            Slot &slot=slots[i];
            consume(slot.id,seed,level,slot.result,slot.chunk);
        }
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
