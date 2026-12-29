#pragma once
#include "posture.hpp"
#include "run.hpp"

namespace gs {

// The recorder owns values only. Contacts refer to the local survey
// coordinates in the sample, never to streamed solids or render buffers.
class Replay {
public:
    struct Frame {
        Runner runner;
        Posture body;
        Cell origin;
        double travel;
        float clock,weather;
        u64 audio;
        int ward;
    };
    static constexpr int capacity=12*120+1;
private:
    std::vector<Frame> frames=std::vector<Frame>(capacity);
    int head=0,count=0;
    u64 seed=0;
public:
    double cursor=0;
    bool paused=false,half=false,fullRoll=Options{}.fullRoll;
    std::vector<int> rolls;
    const Frame& at(int i)const{return frames[(head+capacity-count+i)%capacity];}
    bool available()const{return count>1;}
    double end()const{return double(std::max(0,count-1));}
    void clear(){head=count=0;cursor=0;rolls.clear();}
    void remember(const Game& g,const Posture& body,float weather,u64 audio){
        if(seed!=g.city.seed||(count&&g.clock<at(count-1).clock))clear();
        seed=g.city.seed;
        frames[head]={g.r,body,g.city.origin,g.haulTime,g.clock,weather,audio,g.ward};
        head=(head+1)%capacity;
        count=std::min(count+1,capacity);
    }
    void start(const Options& opts={}){
        cursor=0;paused=half=false;
        // Compare the same landing from either lens without changing
        // the live camera preference or restarting the audio track.
        fullRoll=opts.fullRoll;
        rolls.clear();
        if(opts.motion<=0)return;
        for(int i=0;i<count;i++){
            if(at(i).runner.roll>0&&(!i||at(i-1).runner.roll<=0))rolls.push_back(i);
        }
    }
    void seek(double t){cursor=std::clamp(t,0.,end());}
    void toggle(){
        if(cursor>=end()){cursor=0;paused=false;}
        else paused=!paused;
    }
    void advance(float dt){
        if(paused)return;
        seek(cursor+dt/tick*(half?.5:1.));
        if(cursor>=end())paused=true;
    }
    // Interpolate in the later frame, even when a player crossed a
    // gravity seam or the origin moved to the other end of a shaft.
    template<class Blend> Frame read(Blend blend)const{
        int i=int(cursor);
        Frame out=at(i);
        if(cursor==i||i+1>=count)return out;
        const Frame& b=at(i+1);
        float t=float(cursor-i);
        PoseTrack track;
        track.live=true;
        track.now=out.body;
        if(out.origin!=b.origin){
            auto m=Fold::frame(b.origin,out.origin);
            out.runner.rebase(m);track.rebase(m);
        }
        if(len2(out.runner.p-b.runner.p)>sq(1.1f)||dot(out.runner.up,b.runner.up)<.81f)
            return t<.5f?at(i):b;
        track.last=track.now;track.now=b.body;
        auto r=blend(out.runner,b.runner,t);
        r.forward=norm(reject(lerp(out.runner.forward,b.runner.forward,t),r.up),b.runner.forward);
        r.pitch=lerp(out.runner.pitch,b.runner.pitch,t);
        out.runner=r;out.origin=b.origin;
        out.body=track.sample(t);
        out.travel+=(b.travel-out.travel)*t;
        out.clock=lerp(out.clock,b.clock,t);
        out.weather=lerp(out.weather,b.weather,t);
        out.audio=u64(double(out.audio)+(double(b.audio)-double(out.audio))*t);
        if(t>.5f)out.ward=b.ward;
        return out;
    }
};
} // namespace gs
