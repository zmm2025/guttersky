#pragma once
#include "game/math.hpp"
#include <atomic>

namespace gs {

// Only the audio thread touches sample memory. The game stamps a pose
// with the last mixed sample and sends a single playback command back.
class ReplayAudio {
    static constexpr int capacity=48000*16,fade=320;
    static constexpr u64 menu=0,record=1,hold=2,normal=3,slow=4;
    static_assert(std::atomic<u64>::is_always_lock_free);
    std::atomic<u64> command{menu},published{0};
    std::vector<V2> ring=std::vector<V2>(capacity);
    std::vector<float> levels=std::vector<float>(capacity);
    u64 head=0,read=0,mode=menu;
    V2 tail{},start{};
    int ramp=0;
public:
    u64 stamp()const{return published.load(std::memory_order_relaxed);}
    void live(bool playing){command.store(playing?record:menu,std::memory_order_relaxed);}
    void replay(u64 at,bool paused,bool half){
        command.store((at<<3)|(paused?hold:half?slow:normal),std::memory_order_relaxed);
    }
    void process(float* output,int count,float master=1.f){
        u64 state=command.load(std::memory_order_relaxed);
        u64 next=state&7,mark=state>>3;
        bool jump=next>hold&&(read/2+3600<mark||mark+3600<read/2);
        if(jump||mode!=next){
            if(next>=hold||mode>=hold){
                start=tail;ramp=fade;
            }
            read=2*mark;mode=next;
        }
        for(int i=0;i<count;i++){
            auto out=output+2*i;
            V2 v={out[0],out[1]};
            if(mode==record){
                ring[head%capacity]=v;levels[head%capacity]=master;
                ++head;
            }else if(mode>=hold){
                v={};
                u64 j=read/2;
                if(mode!=hold&&j<head&&head-j<=capacity){
                    v=ring[j%capacity];
                    if((read&1)&&j+1<head){
                        auto b=ring[(j+1)%capacity];
                        v={.5f*(v.x+b.x),.5f*(v.y+b.y)};
                    }
                    float gain=std::min(1.f,master/std::max(.00001f,levels[j%capacity]));
                    v.x*=gain;v.y*=gain;
                    read+=mode==slow?1:2;
                }
            }
            if(ramp>0){
                float blend=float(ramp--)/fade;
                v={lerp(v.x,start.x,blend),lerp(v.y,start.y,blend)};
            }
            tail=v;out[0]=v.x;out[1]=v.y;
        }
        if(mode==record)published.store(head,std::memory_order_relaxed);
    }
};
} // namespace gs
