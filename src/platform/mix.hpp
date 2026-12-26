#pragma once
#include "game/runner.hpp"
#include "files.hpp"
#include <atomic>

namespace gs {

struct Sample {
    std::vector<short> pcm;
    int frames=0,channels=0;
    float step=1;
    void load(Bundle& files,const std::string& name){
        auto blob=files.get("audio/"+name+".ogg");
        if(!blob)return;
        Wave wave=LoadWaveFromMemory(".ogg",blob.data,blob.size);
        if(!wave.data)return;
        if(wave.sampleSize!=16)WaveFormat(&wave,wave.sampleRate,16,wave.channels);
        frames=int(wave.frameCount);channels=int(wave.channels);
        step=wave.sampleRate/48000.f;
        auto *src=static_cast<const short*>(wave.data);
        pcm.assign(src,src+frames*channels);
        UnloadWave(wave);
    }
    V2 read(double at) const{
        int i=int(at);
        float a=float(at-i);
        int j=i+1==frames?0:i+1;
        int x=i*channels,y=j*channels;
        float l=lerp(float(pcm[x]),float(pcm[y]),a)/32768.f;
        float r=channels==2?lerp(float(pcm[x+1]),float(pcm[y+1]),a)/32768.f:l;
        return {l,r};
    }
};

// A single producer sends small POD events. The render thread never waits for
// audio, and the callback has no locks, file reads, allocations or game state.
struct Mixer {
    static constexpr int hz=48000;
    enum Id:int {Foot=0,Grid=10,Land=20,Glove=23,Skid=25,Air=28,Click=29,
                 Wind=34,Shaft,Works,Strings,Pulse,Last};
    std::array<Sample,Last> samples;
    struct Voice { int id=-1;double pos=0;float pitch=1,gain=0,pan=0; };
    std::array<Voice,36> voices{};
    struct Mix {float master=.7f,fx=.85f,music=.62f,rush=0,air=0,yard=0,quiet=1,duct=0;};
    struct Message {Mix mix{};Voice cue{};};
    std::array<Message,256> queue{};
    std::atomic<unsigned> pushed{},popped{};
    Mix dest{},current{};
    double elapsed=0;
    float lpfL=0,lpfR=0;
    static inline Mixer* currentDevice=nullptr;
    AudioStream stream{};
    bool enabled=false,loaded=false;
    Rng rnd{8349};
    int prev[5]={-1,-1,-1,-1,-1};
    static void callback(void* out,unsigned count){
        if(currentDevice)currentDevice->mix(static_cast<float*>(out),int(count));
    }
    void init(Bundle &files,bool device){
        if(device){
            InitAudioDevice();
            if(!IsAudioDeviceReady())return;
        }
        for(int i=0;i<10;i++){
            samples[Foot+i].load(files,"step"+std::to_string(i));
            samples[Grid+i].load(files,"grate"+std::to_string(i));
        }
        for(int i=0;i<3;i++){
            samples[Land+i].load(files,"land"+std::to_string(i));
            samples[Skid+i].load(files,"slide"+std::to_string(i));
        }
        for(int i=0;i<2;i++)samples[Glove+i].load(files,"palm"+std::to_string(i));
        for(int i=0;i<5;i++)samples[Click+i].load(files,"click"+std::to_string(i));
        samples[Air].load(files,"air");
        samples[Wind].load(files,"hiss");
        samples[Shaft].load(files,"void");
        samples[Works].load(files,"works");
        samples[Strings].load(files,"wakes");
        samples[Pulse].load(files,"windcut");
        for(int i=0;i<Last;i++)if(samples[i].frames==0)std::fprintf(stderr,"Audio missing at %d\n",i);
        for(int k=0;k<5;k++)voices[k].id=Wind+k;
        voices[4].pos=samples[Pulse].frames*.283;
        loaded=true;
        if(device){
            SetAudioStreamBufferSizeDefault(768);
            stream=LoadAudioStream(hz,32,2);
            if(!IsAudioStreamValid(stream)){CloseAudioDevice();return;}
            currentDevice=this;
            SetAudioStreamCallback(stream,callback);
            PlayAudioStream(stream);enabled=true;
        }
    }
    ~Mixer(){
        if(enabled){StopAudioStream(stream);UnloadAudioStream(stream);CloseAudioDevice();currentDevice=nullptr;}
    }
    void send(Message msg){
        unsigned n=pushed.load(std::memory_order_relaxed);
        if(n-popped.load(std::memory_order_acquire)>=queue.size())return;
        queue[n%queue.size()]=msg;pushed.store(n+1,std::memory_order_release);
    }
    void play(int id,float gain,float pitch=1,float pan=0){
        send({{},{id,0,pitch,gain,std::clamp(pan,-1.f,1.f)}});
    }
    int variant(int group,int n){
        int pick=rnd.pick(n-1);
        if(prev[group]<0)pick=rnd.pick(n);
        else if(pick>=prev[group])pick++;
        return prev[group]=pick;
    }
    void update(Events& ev,const Runner& r,int district,bool quiet,float volume,float music,float effects){
        if(!loaded){ev.sounds.clear();return;}
        float speed=r.speed();
        float drive=ease(5.5f,15.75f,speed);
        float wind=ease(4,22,len(r.v))*(r.grounded?.73f:1.f);
        Mix now{volume,effects,music,drive,wind,district==1||district==4?.86f:.35f,quiet?.28f:1.f,0};
        send({now,{}});
        for(auto e:ev.sounds){
            float gain=e.amount,pan=e.pan;
            bool steel=e.surface==Kind::Grate||e.surface==Kind::Plate||e.surface==Kind::Wall;
            int index=(steel?Grid:Foot)+variant(steel?1:0,10);
            switch(e.type){
            case Cue::Step:
                play(index,.41f*gain,rnd.range(.86f,1.015f)+speed*.007f,pan);
                if(steel)play(Foot+variant(0,10),.12f*gain,rnd.range(.68f,.83f),pan);
                break;
            case Cue::Jump:
                play(Air,.42f,rnd.range(.84f,1.15f));
                play(index,.4f,rnd.range(1.01f,1.18f));break;
            case Cue::Land:play(Land+variant(2,3),.78f*gain,rnd.range(.85f,1.04f)-.105f*gain);break;
            case Cue::Skid:play(Skid+variant(3,3),.61f,rnd.range(.96f,1.21f),-.24f);break;
            case Cue::Vault:play(Glove+variant(4,2),.4f,rnd.range(.82f,1.04f),-.19f);play(Air,.31f,1.22f);break;
            case Cue::Kick:play(index,.68f,.86f,pan);play(Air,.53f,1.17f,-pan);break;
            case Cue::Wall:play(index,.48f,.76f,pan*.69f);play(Glove+variant(4,2),.35f,.76f,pan*.62f);break;
            case Cue::Boost:case Cue::Flip:play(Click+4,.51f,1.24f);break;
            case Cue::Check:play(Click,.37f,.95f);play(Click+2,.2f,1.31f);break;
            case Cue::Finish:play(Click+1,.48f,.85f);play(Click+2,.37f,.87f);break;
            case Cue::Reset:play(Click+3,.35f,1.53f);break;
            case Cue::Select:play(Click,.33f,rnd.range(.9f,1.18f));break;
            }
        }
        ev.sounds.clear();
    }
    void accept(){
        unsigned i=popped.load(std::memory_order_relaxed);
        const unsigned n=pushed.load(std::memory_order_acquire);
        while(i!=n){
            auto msg=queue[i++%queue.size()];
            if(msg.cue.id<0)dest=msg.mix;
            else{
                int which=5;float least=100.f;
                for(int j=5;j<int(voices.size());j++){
                    if(voices[j].id<0){which=j;break;}
                    float life=voices[j].gain*(1.f-float(voices[j].pos/samples[voices[j].id].frames));
                    if(life<least){which=j;least=life;}
                }
                voices[which]=msg.cue;
            }
        }
        popped.store(i,std::memory_order_release);
    }
    void mix(float* out,int frames){
        accept();
        std::fill(out,out+frames*2,0.f);
        float dt=frames/float(hz);
        elapsed+=dt;
        auto smoothGain=[&](float &x,float y,float k){x=damp(x,y,k,dt);};
        smoothGain(current.master,dest.master,18.f);smoothGain(current.music,dest.music,8.f);
        smoothGain(current.fx,dest.fx,9.f);smoothGain(current.quiet,dest.quiet,8.f);
        smoothGain(current.rush,dest.rush,dest.rush>current.rush?1.25f:.42f);
        smoothGain(current.air,dest.air,5.f);smoothGain(current.yard,dest.yard,.54f);
        float t=current.rush;
        auto loop=[&](int k,float gain,float pitch){
            auto &v=voices[k];v.gain=gain;v.pitch=pitch;
        };
        loop(0,.25f*current.air*current.fx,.72f+.51f*current.air);
        loop(1,.39f*current.fx,.95f+.03f*current.air);
        loop(2,.51f*current.yard*current.fx,.97f+.04f*current.yard);
        loop(3,(.68f-.32f*t)*current.music,1);
        loop(4,(.028f+.78f*t)*current.music,1);
        for(int k=0;k<int(voices.size());k++){
            auto &voice=voices[k];if(voice.id<0)continue;
            auto &s=samples[voice.id];if(!s.frames)continue;
            float g=voice.gain*(k<5?current.quiet:current.fx)*current.master;
            float l=g*sqrtf(1-voice.pan),r=g*sqrtf(1+voice.pan);
            double step=voice.pitch*s.step;
            for(int i=0;i<frames;i++){
                if(voice.pos>=s.frames){
                    if(k>=5){voice.id=-1;break;}
                    voice.pos-=s.frames;
                }
                V2 v=s.read(voice.pos);
                voice.pos+=step;
                out[2*i]+=v.x*l;out[2*i+1]+=v.y*r;
            }
        }
        for(int i=0;i<frames*2;i++){
            float f=out[i];out[i]=f/(1.f+std::max(0.f,fabsf(f)-.83f)*1.3f);
        }
    }
};
} // namespace gs
