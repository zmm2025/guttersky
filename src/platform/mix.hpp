#pragma once
#include "game/runner.hpp"
#include "files.hpp"
#include "tape.hpp"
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
    ReplayAudio tape;
    static constexpr int hz=48000;
    enum Id:int {Foot=0,Grid=10,Land=20,Glove=23,Skid=25,Air=28,Click=29,
                 Wind=34,Shaft,Works,Strings,Pulse,Water,Hollow,Undertow,Press,Turbine,Walker,Shift=Walker+4,Push=Shift+3,Intake=Push+6,Engage,Venting,Pressure,Sole,Winch=Sole+17,Catch,Pawl,Train,Brake,Release,Clasp,Snap=Clasp+6,Silt=Snap+6,Brook,Leaves,Splash,Conveyor=Splash+6,Ratchet,Letters,Spray,Tide,Rollers,Brine,Cutting,Bias,Jacquard,Parade,Produce,Rattle,Crate,Millrace,Scoop,WoodSoles,WetSoles,Redcast,Cardamom,Drop,CanvasSoles,Phosphor,Downdraught,Bellows,Servos,Knuckle,Sheave=Knuckle+7,Tenter,Webbing,Effort,Petrel,Rope,Keel,Yards,
                 Lockkeeper,Pump,Staves,Tumble,Hangers,Banister,Condensate,Selene,Toll,Pavane,Last};
    std::array<Sample,Last> samples;
    struct Voice { int id=-1;double pos=0;float pitch=1,gain=0,pan=0;float start=0,end=0,fade=0; };
    static constexpr int beds=50;
    std::array<Voice,beds+20> voices{};
    struct Mix {float master=.7f,fx=.85f,music=.62f,rush=0,air=0,yard=0,quiet=1,duct=0,rain=0,speedway=0,depth=0,inside=0,motor=0,side=0,fan=0,fanSide=0,chain=0;TransitSound transit{};GardenSound garden{};float rail=0,glide=0;};
    struct Message {Mix mix{};Voice cue{};};
    std::array<Message,256> queue{};
    std::atomic<unsigned> pushed{},popped{};
    Mix dest{},current{};
    double elapsed=0;
    bool playing=false;
    float lpfL=0,lpfR=0;
    std::array<float,1733> earlyL{};
    std::array<float,2477> earlyR{};
    int frontL=0,frontR=0;
    std::array<float,7901> echoA{};
    std::array<float,10949> echoB{};
    int delayA=0,delayB=0;
    float tailA=0,tailB=0;
    static inline Mixer* currentDevice=nullptr;
    AudioStream stream{};
    bool enabled=false,loaded=false;
    Rng rnd{8349};
    std::array<int,23> prev=[](){std::array<int,23> a;a.fill(-1);return a;}();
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
        samples[Water].load(files,"water");
        samples[Hollow].load(files,"hollow");
        samples[Undertow].load(files,"undertow");
        samples[Press].load(files,"press");
        samples[Turbine].load(files,"turbine");
        for(int i=0;i<4;i++)samples[Walker+i].load(files,"walker"+std::to_string(i));
        for(int i=0;i<3;i++)samples[Shift+i].load(files,"shift"+std::to_string(i));
        for(int i=0;i<6;i++)samples[Push+i].load(files,"push"+std::to_string(i));
        samples[Intake].load(files,"intake");
        samples[Engage].load(files,"engage");
        samples[Venting].load(files,"vent");
        samples[Pressure].load(files,"pressure");
        samples[Silt].load(files,"silt");
        samples[Brook].load(files,"brook");
        samples[Leaves].load(files,"garden");
        samples[Conveyor].load(files,"chain");
        samples[Ratchet].load(files,"ratchet");
        samples[Letters].load(files,"letters");
        samples[Spray].load(files,"spray");
        samples[Tide].load(files,"tide");
        samples[Rollers].load(files,"rollers");
        samples[Brine].load(files,"brine");
        samples[Cutting].load(files,"cutter");
        samples[Parade].load(files,"orangerie");
        samples[Produce].load(files,"produce");
        samples[Rattle].load(files,"porter");
        samples[Crate].load(files,"crate");
        samples[Millrace].load(files,"millrace");samples[Scoop].load(files,"scoop");
        for(int i=0;i<7;i++)samples[Knuckle+i].load(files,"knuckle"+std::to_string(i));
        samples[Bellows].load(files,"bellows");samples[Servos].load(files,"servos");
        samples[Phosphor].load(files,"phosphor");samples[Downdraught].load(files,"downdraught");
        samples[Redcast].load(files,"redcast");samples[Cardamom].load(files,"cardamom");
        samples[Drop].load(files,"dropforge");
        samples[Sheave].load(files,"sheave");samples[Tenter].load(files,"tenter");
        samples[Petrel].load(files,"petrel");samples[Rope].load(files,"ropeway");
        samples[Keel].load(files,"keel");samples[Yards].load(files,"yards");
        samples[Lockkeeper].load(files,"lockkeeper");
        samples[Pump].load(files,"pumping");
        samples[Staves].load(files,"staves");
        samples[Tumble].load(files,"tumble");
        samples[Hangers].load(files,"hangers");
        samples[Banister].load(files,"banister");
        samples[Condensate].load(files,"condensate");
        samples[Selene].load(files,"selene");
        samples[Toll].load(files,"toll");
        samples[Pavane].load(files,"pavane");
        samples[Webbing].load(files,"webbing");samples[Effort].load(files,"effort");
        samples[CanvasSoles].load(files,"canvassoles");
        samples[WoodSoles].load(files,"oaksoles");samples[WetSoles].load(files,"wetsoles");
        samples[Bias].load(files,"bias");
        samples[Jacquard].load(files,"jacquard");
        for(int i=0;i<17;i++)samples[Sole+i].load(files,"sole"+std::to_string(i));
        samples[Winch].load(files,"drum");
        samples[Catch].load(files,"catch");
        samples[Pawl].load(files,"pawl");
        samples[Train].load(files,"traction");
        samples[Brake].load(files,"brake");
        samples[Release].load(files,"release");
        for(int i=0;i<6;++i){
            samples[Splash+i].load(files,"splash"+std::to_string(i));
            samples[Clasp+i].load(files,"clasp"+std::to_string(i));
            samples[Snap+i].load(files,"snap"+std::to_string(i));
        }
        for(int i=0;i<Last;i++)if(samples[i].frames==0)std::fprintf(stderr,"Audio missing at %d\n",i);
        for(int k=0;k<10;k++)voices[k].id=Wind+k;
        voices[10].id=Walker+3;
        voices[11].id=Intake;
        voices[12].id=Winch;voices[13].id=Train;
        voices[14].id=Silt;voices[15].id=Brook;voices[16].id=Leaves;
        voices[17].id=Conveyor;voices[18].id=Letters;
        voices[19].id=Spray;voices[20].id=Tide;voices[21].id=Rollers;
        voices[22].id=Brine;voices[23].id=Cutting;
        voices[24].id=Bias;voices[25].id=Jacquard;
        voices[26].id=Parade;voices[27].id=Produce;voices[28].id=Winch;
        voices[34].id=Bellows;voices[35].id=Servos;
        voices[38].id=Petrel;voices[39].id=Rope;
        voices[40].id=Keel;voices[41].id=Yards;
        voices[42].id=Lockkeeper;voices[43].id=Pump;voices[44].id=Staves;
        voices[45].id=Tumble;
        voices[46].id=Banister;
        voices[47].id=Condensate;voices[48].id=Selene;
        voices[49].id=Pavane;
        voices[40].pos=.186*samples[Keel].frames;
        voices[36].id=Sheave;voices[37].id=Tenter;
        voices[32].id=Phosphor;voices[33].id=Downdraught;
        voices[29].id=Millrace;voices[30].id=Redcast;voices[31].id=Cardamom;
        voices[32].pos=samples[Phosphor].frames*.349f;
        voices[22].pos=samples[Brine].frames*.482f;
        voices[26].pos=samples[Parade].frames*.23;
        voices[14].pos=samples[Silt].frames*.34;
        voices[3].pos=samples[Strings].frames*.116;
        voices[7].pos=samples[Undertow].frames*.084;
        voices[4].pos=samples[Pulse].frames*.283;
        loaded=true;
        if(device){
            SetAudioStreamBufferSizeDefault(384);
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
    void portion(int id,float gain,float pitch,float pan,float start,float end,float fade){
        float frames=hz*samples[id].step;
        send({{},{id,start*frames,pitch,gain,std::clamp(pan,-1.f,1.f),
            start*frames,end*frames,frames*fade}});
    }
    int variant(int group,int n){
        int pick=rnd.pick(n-1);
        if(prev[group]<0)pick=rnd.pick(n);
        else if(pick>=prev[group])pick++;
        return prev[group]=pick;
    }
    void update(Events& ev,const Runner& r,int district,bool quiet,float volume,float music,float effects,float chamber=0,float machine=0,float direction=0,float fan=0,float fanSide=0,TransitSound transit={},GardenSound garden={}){
        if(!loaded){ev.sounds.clear();return;}
        float speed=r.speed();
        float drive=ease(5.5f,15.75f,speed);
        float wind=ease(4,22,len(r.v))*(r.grounded?.73f:1.f);
        Mix now{volume,effects,music,drive,wind,district==1||district==4?.86f:.35f,quiet?.28f:1.f,0};
        now.rain=district==3?1.f:district==2?.46f:.064f;
        now.duct=sat(r.gravity.mix*.67f+(r.floating?.56f:0.f));
        now.speedway=(district==1||district==4)?1.f:(district==5?.5f:0.f);
        now.depth=(district==2||district==3||district==5)?1.f:(dot(r.up,Y)<.96f?.78f:0.f);
        now.inside=sat(chamber*.85f+(r.floating?.16f:.04f));
        now.motor=machine;now.side=direction;
        now.transit=transit;now.garden=garden;
        if(!quiet&&r.seat.active&&r.seat.age>=r.seat.duration){
            auto& seat=r.seat;
            now.glide=ease(2.6f,15.1f,seat.pace);
            now.rail=(.123f+.151f*now.glide)*(1.f+.374f*seat.load-.28f*seat.release);
        }
        if(quiet){
            // Freeze the mechanical accents with their machines. Keep the
            // room tone and score running while the menu is open.
            now.garden.porters=now.garden.loom=now.garden.cutter=now.transit.press=0;
            now.garden.wheel=now.garden.washers=0;
        }
        now.fan=fan;now.fanSide=fanSide;
        now.chain=sat(r.focus*(.4f+.18f*r.chain));
        send({now,{}});
        for(auto e:ev.sounds){
            float gain=e.amount,pan=e.pan;
            bool steel=e.tread==Tread::Metal||e.surface==Kind::Carrier||e.surface==Kind::Grate||e.surface==Kind::Plate||
                e.surface==Kind::Wall||e.surface==Kind::Vent||e.surface==Kind::Hatch||
                e.surface==Kind::Rail||e.surface==Kind::Stair||e.surface==Kind::Duct;
            bool hollow=e.surface==Kind::Tank||e.surface==Kind::Pipe||e.surface==Kind::Power;
            bool ceramic=e.tread==Tread::Tile||e.surface==Kind::Store||e.surface==Kind::Housing||
                (e.surface==Kind::Cladding&&e.tread==Tread::Default);
            bool wet=e.surface==Kind::Channel;
            int index=ceramic?Sole+variant(6,9):hollow?Sole+9+variant(7,8):
                (steel?Grid:Foot)+variant(steel?1:0,10);
            auto fabric=[&](bool lining,float level){
                float at=.5f*(variant(18+lining,4)+(lining?4:0));
                portion(Webbing,level,rnd.range(.86f,1.16f),pan*.78f,at,at+.484f,.047f);
            };
            auto exhale=[&](bool impact){
                float at=.5f*(variant(20+impact,4)+(impact?4:0));
                portion(Effort,impact?.275f:.386f,rnd.range(.905f,1.025f),pan*.24f,at,at+.489f,.038f);
            };
            if(e.type==Cue::Step&&speed>5.1f&&pan>0)fabric(true,.088f*gain);
            if(e.type==Cue::Land&&gain>.94f)exhale(true);
            if(e.type==Cue::Skid||e.type==Cue::Jump||e.type==Cue::Vault)fabric(false,.163f);
            if(wet&&(e.type==Cue::Step||e.type==Cue::Land||e.type==Cue::Jump||e.type==Cue::Skid))
                play(Splash+variant(11,6),gain*(e.type==Cue::Step?.54f:.83f),rnd.range(.84f,1.07f),pan);
            if((e.tread==Tread::Timber||e.tread==Tread::Slate||e.tread==Tread::Canvas)&&
               (e.type==Cue::Step||e.type==Cue::Land||e.type==Cue::Jump)){
                bool oak=e.tread==Tread::Timber,cloth=e.tread==Tread::Canvas;
                float zero=.5f*(oak?variant(14,12):cloth?variant(16,13):variant(15,10));
                float level=e.type==Cue::Step?(oak?.459f:cloth?.58f:.542f):e.type==Cue::Land?.529f:.249f;
                int bank=oak?WoodSoles:cloth?CanvasSoles:WetSoles;
                portion(bank,level*gain,rnd.range(.897f,1.084f),pan,zero,zero+.499f,.061f);
                if(e.type==Cue::Step)continue;
            }
            switch(e.type){
            case Cue::Step:
                play(index,(wet?.09f:ceramic?.454f:hollow?.61f:steel?.31f:.284f)*gain,
                    rnd.range(.89f,1.011f)+speed*.006f-(hollow?.24f:0.f),pan);
                if(steel)play(Sole+9+variant(7,8),.14f*gain,rnd.range(.76f,.96f),pan);
                if(ceramic)play(Foot+variant(0,10),.073f*gain,rnd.range(1.14f,1.29f),pan);
                break;
            case Cue::Jump:
                play(Push+variant(5,6),.58f,rnd.range(.92f,1.12f));
                play(Air,.33f,rnd.range(.97f,1.15f));
                if(steel)play(index,.29f,rnd.range(.94f,1.08f));
                break;
            case Cue::Land:play(Land+variant(2,3),.78f*gain,rnd.range(.85f,1.04f)-.105f*gain);break;
            case Cue::Skid:{
                int sound=variant(3,3);
                if(e.surface==Kind::Rail){
                    play(Skid+sound,.61f,rnd.range(.96f,1.21f),-.24f);
                    break;
                }
                // Each recording has a different run-up to the first
                // scrape. Put that transient under the hip, not the step.
                constexpr float onset[]={.159f,.451f,.684f};
                constexpr float level[]={.56f,.388f,.673f};
                float pitch=rnd.range(.873f,1.042f)+.061f*drive;
                portion(Skid+sound,level[sound]*gain,pitch,pan,onset[sound],onset[sound]+.689f,.159f);
                if(sound==2||wet||steel)fabric(true,.217f*gain);
                if(!wet)play(index,(hollow?.176f:steel?.092f:.16f)*gain,.74f,pan);
                break;
            }
            case Cue::Vault:play(Push+variant(5,6),.26f,1.1f);play(Air,.31f,1.22f);break;
            case Cue::Brush:fabric(true,.537f*gain);break;
            case Cue::Hanger:{
                float t=1.25f*variant(22,8);
                portion(Hangers,gain*.384f,rnd.range(.921f,1.061f),pan,t+.043f,t+1.248f,.16f);
                break;
            }
            case Cue::Rustle:fabric(true,.202f*gain);break;
            case Cue::Effort:exhale(false);break;
            case Cue::Plant:fabric(false,.23f*gain);play(Glove+variant(4,2),.48f*gain,rnd.range(.86f,1.14f),pan);break;
            case Cue::Grip:play(Clasp+variant(9,6),.68f*gain,rnd.range(.84f,1.08f),pan);break;
            case Cue::Loose:play(Snap+variant(10,6),.53f*gain,rnd.range(.86f,1.16f),pan);break;
            case Cue::Kick:play(Push+variant(5,6),.54f,.94f,pan);play(index,.31f,.86f,pan);play(Air,.53f,1.17f,-pan);break;
            case Cue::Wall:play(index,.48f,.76f,pan*.69f);play(Glove+variant(4,2),.35f,.76f,pan*.62f);break;
            case Cue::Boost:play(Pressure,.35f,1.15f);break;
            case Cue::Flip:play(Shift+1,.86f,rnd.range(.97f,1.16f));play(Shift+2,.38f,1.28f);break;
            case Cue::Drift:play(Shift,.39f,.81f);break;
            case Cue::Couple:play(Engage,.71f*gain,rnd.range(.92f,1.02f),pan);break;
            case Cue::Vent:play(Venting,.58f*gain,rnd.range(.86f,1.06f),pan);break;
            case Cue::Stamp:play(Knuckle+variant(17,7),gain*.254f,rnd.range(.726f,1.089f),pan);break;
            case Cue::Stride:{
                int k=variant(8,3);
                constexpr float start[]={1.802f,1.425f,3.595f};
                constexpr float end[]={3.45f,4.8f,5.48f};
                portion(Walker+(k==1),gain*(k==2?.69f:.53f),rnd.range(.84f,1.08f),pan,start[k],end[k],.32f);
                break;
            }
            case Cue::Servo:portion(Walker+rnd.pick(2),.27f*gain,rnd.range(1.08f,1.35f),pan,.51f,1.12f,.16f);break;
            case Cue::Arrival:play(Catch,.65f*gain,rnd.range(.87f,1.04f),pan);break;
            case Cue::Departure:play(Pawl,.48f*gain,rnd.range(.85f,.96f),pan);break;
            case Cue::Brake:play(Brake,.73f*gain,rnd.range(.91f,1.01f),pan);break;
            case Cue::Depart:play(Release,.62f*gain,rnd.range(.94f,1.08f),pan);break;
            case Cue::Strike:{
                // The hammer and the foundation have very different tails.
                play(Drop,.636f*gain,rnd.range(.644f,.831f),pan);
                play(Land+variant(2,3),.81f*gain,rnd.range(.563f,.685f),pan);
                play(Pawl,.279f*gain,rnd.range(.618f,.838f),pan);
                break;
            }
            case Cue::Toll:play(Toll,.763f*gain,.847f,pan);break;
            case Cue::Dip:{
                constexpr float starts[]={.453f,4.164f,8.425f,12.525f};
                int i=variant(13,4);
                portion(Scoop,.71f*gain,rnd.range(.913f,1.083f),pan,starts[i],starts[i]+1.899f,.38f);
                play(Splash+variant(11,6),.164f*gain,rnd.range(.74f,.90f),pan);
                break;
            }
            case Cue::Delivery:{
                // The motor brake and the crate itself meet at full reach.
                constexpr float starts[]={.47f,1.699f,3.19f,5.651f,7.359f,9.048f,10.677f};
                int n=variant(12,7);
                portion(Rattle,.59f*gain,rnd.range(.887f,1.113f),pan,starts[n],starts[n]+.891f,.116f);
                if(n==2||n==5)play(Crate,.19f*gain,rnd.range(.736f,1.111f),pan);
                break;
            }
            case Cue::Tray:play(Ratchet,.51f*gain,rnd.range(.932f,1.054f),pan);break;
            case Cue::Pass:play(Walker+2,.71f*gain,rnd.range(.81f,1.24f),pan);break;
            case Cue::Check:play(Click,.37f,.95f);play(Shift,.23f,1.31f);break;
            case Cue::Finish:play(Click+1,.48f,.85f);play(Shift+1,.38f,1.49f);break;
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
                int which=beds;float least=100.f;
                for(int j=beds;j<int(voices.size());j++){
                    if(voices[j].id<0){which=j;break;}
                    float life=voices[j].gain*(1.f-float(voices[j].pos/samples[voices[j].id].frames));
                    if(life<least){which=j;least=life;}
                }
                voices[which]=msg.cue;
            }
        }
        popped.store(i,std::memory_order_release);
    }
    static constexpr int blockFrames=512;
    void mix(float* out,int frames){
        for(int i=0;i<frames;i+=blockFrames)block(out+2*i,std::min(frames-i,blockFrames));
        tape.process(out,frames,current.master);
    }
    void block(float* out,int frames){
        float sendRoom[2*blockFrames]{};
        accept();
        std::fill(out,out+frames*2,0.f);
        float dt=frames/float(hz);
        elapsed+=dt;
        auto smoothGain=[&](float &x,float y,float k){x=damp(x,y,k,dt);};
        smoothGain(current.rail,dest.rail,dest.rail>0?19.f:49.f);
        if(dest.rail>0)smoothGain(current.glide,dest.glide,13.f);
        smoothGain(current.master,dest.master,18.f);smoothGain(current.music,dest.music,8.f);
        smoothGain(current.fx,dest.fx,9.f);smoothGain(current.quiet,dest.quiet,8.f);
        smoothGain(current.rush,dest.rush,dest.rush>current.rush?1.25f:.42f);
        smoothGain(current.air,dest.air,5.f);smoothGain(current.yard,dest.yard,.54f);
        smoothGain(current.rain,dest.rain,.54f);smoothGain(current.speedway,dest.speedway,.58f);
        smoothGain(current.depth,dest.depth,.46f);smoothGain(current.duct,dest.duct,6.f);
        smoothGain(current.inside,dest.inside,2.75f);
        smoothGain(current.motor,dest.motor,2.96f);smoothGain(current.side,dest.side,5.5f);
        smoothGain(current.fan,dest.fan,5.2f);smoothGain(current.fanSide,dest.fanSide,6.1f);
        auto &s=current.transit,&d=dest.transit;
        smoothGain(s.lift,d.lift,6.f);smoothGain(s.liftPan,d.liftPan,7.f);
        smoothGain(s.train,d.train,5.f);smoothGain(s.trainPan,d.trainPan,7.8f);
        smoothGain(s.pitch,d.pitch,6.2f);
        bool resume=dest.quiet>.9f&&!playing;
        playing=dest.quiet>.9f;
        smoothGain(s.rope,d.rope,7.1f);smoothGain(s.ropePitch,d.ropePitch,6.9f);
        smoothGain(s.ropePan,d.ropePan,14.4f);
        if(d.passage>=0.f&&(resume||s.passage<0.f||s.passage>d.passage+.75f))
            voices[38].pos=std::min(d.passage*hz*.99999f,std::max(0.f,float(samples[Petrel].frames-1)));
        s.passage=d.passage;
        smoothGain(s.crossing,d.crossing,d.crossing>s.crossing?1.68f:2.21f);
        if((resume||s.press<.0001f)&&d.press>.0001f)voices[21].pos=d.phase*samples[Rollers].frames;
        smoothGain(s.press,d.press,5.67f);smoothGain(s.pressPan,d.pressPan,7.44f);
        smoothGain(s.mail,d.mail,4.8f);smoothGain(s.mailPan,d.mailPan,7.3f);
        smoothGain(s.sorting,d.sorting,d.sorting>s.sorting?.89f:.36f);
        smoothGain(current.chain,dest.chain,2.46f);
        float t=sat(current.rush+.19f*current.chain);
        float deep=current.depth,iron=current.speedway;
        auto &place=current.garden,&arrive=dest.garden;
        if((resume||place.washers<.0001f)&&arrive.washers>.0001f)
            voices[45].pos=arrive.washerPhase*samples[Tumble].frames;
        smoothGain(place.washers,arrive.washers,6.52f);
        smoothGain(place.washerPan,arrive.washerPan,12.3f);
        smoothGain(place.condensate,arrive.condensate,1.842f);
        smoothGain(place.court,arrive.court,1.637f);
        smoothGain(place.gutter,arrive.gutter,4.234f);
        smoothGain(place.gutterPan,arrive.gutterPan,7.317f);
        if((resume||place.wheel<.0001f)&&arrive.wheel>.0001f)
            voices[44].pos=arrive.wheelPhase*samples[Staves].frames;
        smoothGain(place.wheel,arrive.wheel,5.68f);smoothGain(place.wheelPan,arrive.wheelPan,9.34f);
        smoothGain(place.pump,arrive.pump,4.13f);smoothGain(place.pumpPan,arrive.pumpPan,6.12f);
        smoothGain(place.locks,arrive.locks,arrive.locks>place.locks?.992f:.687f);
        if((resume||place.sluice<.0001f)&&arrive.sluice>.0001f)
            voices[29].pos=arrive.rhythm*samples[Millrace].frames;
        if((resume||place.forge<.0001f)&&arrive.forge>.0001f)
            voices[30].pos=arrive.beat*samples[Redcast].frames;
        smoothGain(place.forge,arrive.forge,arrive.forge>place.forge?1.4f:.681f);
        smoothGain(place.spices,arrive.spices,arrive.spices>place.spices?1.276f:.682f);
        smoothGain(place.sluice,arrive.sluice,arrive.sluice>place.sluice?1.312f:.643f);
        smoothGain(place.water,arrive.water,4.7f);smoothGain(place.waterPan,arrive.waterPan,6.1f);
        smoothGain(place.leaves,arrive.leaves,3.3f);smoothGain(place.leafPan,arrive.leafPan,4.9f);
        smoothGain(place.growth,arrive.growth,arrive.growth>place.growth?.76f:.34f);
        smoothGain(place.spray,arrive.spray,4.17f);smoothGain(place.sprayPan,arrive.sprayPan,5.63f);
        smoothGain(place.reservoir,arrive.reservoir,arrive.reservoir>place.reservoir?.811f:.46f);
        if((resume||place.cutter<.0001f)&&arrive.cutter>.0001f)
            voices[23].pos=arrive.toolPhase*samples[Cutting].frames;
        smoothGain(place.salt,arrive.salt,arrive.salt>place.salt?.84f:.36f);
        if(place.silk<.0001f&&arrive.silk>.0001f)
            voices[24].pos=arrive.phrase*samples[Bias].frames;
        if((resume||place.loom<.0001f)&&arrive.loom>.0001f)
            voices[25].pos=arrive.stroke*samples[Jacquard].frames;
        smoothGain(place.boiler,arrive.boiler,6.2f);
        smoothGain(place.boilerPan,arrive.boilerPan,10.661f);
        smoothGain(place.draft,arrive.draft,arrive.draft>place.draft?1.19f:.64f);
        smoothGain(place.arc,arrive.arc,1.8f);
        smoothGain(place.dock,arrive.dock,arrive.dock>place.dock?1.073f:.694f);
        smoothGain(place.rigging,arrive.rigging,4.833f);
        smoothGain(place.riggingPan,arrive.riggingPan,5.421f);
        smoothGain(place.silk,arrive.silk,arrive.silk>place.silk?1.04f:.583f);
        smoothGain(place.sheave,arrive.sheave,9.712f);smoothGain(place.sheavePan,arrive.sheavePan,6.772f);
        smoothGain(place.tenter,arrive.tenter,6.673f);smoothGain(place.tenterPan,arrive.tenterPan,5.427f);
        smoothGain(place.loom,arrive.loom,6.93f);smoothGain(place.loomPan,arrive.loomPan,7.84f);
        smoothGain(place.ridge,arrive.ridge,1.63f);
        smoothGain(place.cutter,arrive.cutter,7.f);
        smoothGain(place.toolPan,arrive.toolPan,7.6f);
        smoothGain(place.market,arrive.market,arrive.market>place.market?1.283f:.629f);
        smoothGain(place.stalls,arrive.stalls,2.134f);
        smoothGain(place.porters,arrive.porters,9.44f);smoothGain(place.cartPan,arrive.cartPan,11.4f);
        float mineral=ease(.105f,.829f,place.salt);
        float sluice=ease(.071f,.804f,place.sluice)*(1.f-mineral);
        float tide=ease(.119f,.819f,place.reservoir)*(1.f-mineral-sluice);
        float orchard=ease(.208f,.86f,place.growth);
        float letters=ease(.088f,.817f,s.sorting);
        float mill=ease(.04f,.839f,place.silk)*(1.f-sluice-tide-mineral);
        float market=ease(.038f,.844f,place.market)*(1.f-sluice-tide-mineral-mill);
        float rest=std::max(0.f,1.f-sluice-tide-mineral-mill-market);
        float forge=ease(.049f,.824f,place.forge)*rest;
        float tea=ease(.059f,.807f,place.spices)*(rest-forge);
        float lamp=ease(.039f,.847f,place.draft)*(rest-forge-tea);
        float dock=ease(.071f,.952f,place.dock);
        float score=current.music*(1.f-s.crossing)*(1.f-dock);
        float condenser=ease(.035f,.941f,place.condensate)*(rest-forge-tea-lamp);
        float court=ease(.054f,.928f,place.court)*(rest-forge-tea-lamp-condenser);
        float district=score*(rest-forge-tea-lamp-condenser-court);
        float musical=district*(1.f-current.duct*.21f)*(1.f-orchard)*(1.f-letters);
        float drive=ease(.25f,.90f,t);
        float sweep=ease(-.66f,.66f,sinf(float(elapsed)*.057f-1.1f));
        auto loop=[&](int k,float gain,float pitch){
            auto &v=voices[k];v.gain=gain;v.pitch=pitch;
        };
        float open=1.f-.72f*current.inside;
        loop(0,.25f*current.air*current.fx*(.825f+.175f*open),.72f+.51f*current.air);
        loop(1,.39f*current.fx*open,.95f+.03f*current.air);
        loop(2,.51f*current.yard*current.fx,.97f+.04f*current.yard);
        // Each pair has room to breathe before another district takes over.
        loop(3,(.80f-.45f*drive)*musical*(1.f-deep)*(1.f-iron),1);
        loop(4,(.91f*drive)*musical*(1.f-iron)*(1.f-.42f*deep),1);
        loop(5,.8f*current.rain*current.fx*open,1);
        loop(6,(.27f+.14f*deep)*current.fx,.97f+.07f*current.duct);
        loop(7,deep*(.89f-.31f*drive)*musical,1);
        loop(8,iron*(.69f+.17f*drive)*(1.f-sweep)*musical,1);
        loop(9,iron*(.65f+.19f*drive)*sweep*musical,1);
        loop(10,.32f*current.motor*current.fx,.73f+.035f*sinf(float(elapsed)*.65f));
        voices[10].pan=current.side*.79f;
        loop(11,.52f*current.fan*current.fx,.89f+.21f*current.fan);
        voices[11].pan=current.fanSide*.89f;
        loop(12,.53f*s.lift*current.fx,.85f+.23f*s.lift);
        voices[12].pan=s.liftPan*.79f;
        loop(13,.82f*s.train*current.fx,s.pitch);
        voices[13].pan=s.trainPan*.884f;
        float locks=ease(.072f,.927f,place.locks);
        float trees=district*orchard*(1.f-letters);
        loop(14,trees*sqrtf(1.f-locks)*(.77f+.14f*drive),1.f);
        loop(15,current.fx*place.water*.711f,.96f);
        voices[15].pan=place.waterPan*.78f;
        loop(16,current.fx*place.leaves*.489f,.977f+.062f*current.air);
        voices[16].pan=place.leafPan*.544f;
        loop(17,current.fx*s.mail*.46f,1.f);
        voices[17].pan=s.mailPan*.82f;
        loop(18,district*letters*(.805f+.12f*drive),1.f);
        loop(19,current.fx*place.spray*.737f,.832f);
        voices[19].pan=place.sprayPan*.667f;
        loop(20,score*tide*(.787f+.18f*drive),1.f);
        loop(21,current.fx*s.press*.437f,1.f);
        voices[21].pan=s.pressPan*.875f;
        loop(22,score*mineral*(.74f+.12f*drive+.267f*place.ridge),1.f);
        loop(23,current.fx*place.cutter*.296f,1.f);
        voices[23].pan=place.toolPan*.873f;
        loop(24,score*mill*(.837f+.15f*drive),1.f);
        // Thirty physical strokes per loop. Follow the same beat as the
        // shuttle and score, independent of the audio callback block size.
        loop(25,current.fx*place.loom*(.53f-.218f*place.sheave),13.92f/(30*.46875f));
        voices[25].pan=place.loomPan*.842f;
        loop(26,score*market*(.904f+.151f*drive),1.f);
        loop(27,current.fx*place.stalls*.362f,1.f);
        loop(28,current.fx*place.porters*.387f,.642f+.874f*place.porters);
        loop(29,score*sluice*(1.172f+.132f*drive),1.f);
        loop(30,score*forge*(.937f+.164f*drive),1.f);
        loop(31,score*tea*(.988f+.123f*drive),1.f);
        loop(32,score*lamp*(1.248f+.159f*drive+.14f*place.arc),1.f);
        loop(33,current.fx*place.draft*(.159f+.121f*place.arc),.721f+.354f*place.arc);
        loop(34,current.fx*place.boiler*.361f,.782f+place.boiler*.172f);
        loop(35,current.fx*place.boiler*place.boiler*.284f,.74f+.21f*place.boiler);
        voices[34].pan=place.boilerPan*.79f;voices[35].pan=place.boilerPan*.94f;
        loop(36,current.fx*place.sheave*.557f,.877f);
        loop(37,current.fx*place.tenter*.736f,.931f+.146f*drive);
        voices[36].pan=place.sheavePan*.84f;voices[37].pan=place.tenterPan*.716f;
        voices[28].pan=place.cartPan*.91f;
        loop(38,.927f*s.crossing*current.music,1);
        loop(39,.579f*s.rope*current.fx,s.ropePitch);
        voices[39].pan=.884f*s.ropePan;
        loop(40,current.music*dock*(1.f-s.crossing)*(.87f+.197f*drive),1);
        loop(41,current.fx*.623f*place.rigging,.94f);
        voices[41].pan=place.riggingPan*.692f;
        loop(42,trees*sqrtf(locks)*(.783f+.106f*drive-.169f*place.pump),1.f);
        loop(43,current.fx*place.pump*.782f,1.f);
        voices[43].pan=place.pumpPan*.723f;
        // Sixteen turns of the pawl per recording. Keep the latch in
        // phase with the wheel even after leaving and returning to it.
        loop(44,current.fx*place.wheel*.446f,float(18.258/(16*Noria::beat)));
        voices[44].pan=place.wheelPan*.868f;
        loop(45,current.fx*place.washers*.653f,1.f);
        voices[45].pan=place.washerPan*.816f;
        loop(46,current.fx*current.rail,.729f+current.glide*.485f);
        voices[46].pan=-.123f;
        loop(47,current.fx*place.gutter*.836f,1.f);
        voices[47].pan=place.gutterPan*.858f;
        loop(48,score*condenser*(.764f+.161f*drive-.148f*place.gutter),1.f);
        loop(49,score*court*(.955f+.221f*drive),1.f);
        for(int k=0;k<int(voices.size());k++){
            auto &voice=voices[k];if(voice.id<0)continue;
            auto &s=samples[voice.id];if(!s.frames)continue;
            float g=voice.gain*(k<beds?current.quiet:current.fx)*current.master;
            float l=g*sqrtf(1-voice.pan),r=g*sqrtf(1+voice.pan);
            double step=voice.pitch*s.step;
            if(g<.0001f&&k<beds){voice.pos=fmod(voice.pos+step*frames,s.frames);continue;}
            bool inRoom=k>=beds||(k>=10&&k<=13)||k==15||k==17||k==19||k==21||k==23||k==25||k==27||k==28||k==35||k==36||k==37||k==39||k==41||k==44;
            int last=voice.end>0?std::min(s.frames,int(voice.end)):s.frames;
            for(int i=0;i<frames;i++){
                if(voice.pos>=last){
                    if(k>=beds){voice.id=-1;break;}
                    voice.pos-=s.frames;
                }
                V2 v=s.read(voice.pos);
                if(voice.fade>0){
                    float f=std::min(sat(float((voice.pos-voice.start)/(hz*.006f*s.step))),
                                     sat(float((last-voice.pos)/voice.fade)));
                    v.x*=f;v.y*=f;
                }
                voice.pos+=step;
                float vl=v.x*l,vr=v.y*r;
                out[2*i]+=vl;out[2*i+1]+=vr;
                if(inRoom){
                    sendRoom[2*i]+=vl;
                    sendRoom[2*i+1]+=vr;
                }
            }
        }
        // Two short cross-fed reflections and a diffuse pair after them.
        // Only the sound in the room drives the tail, so the orchestra
        // stays in focus during a fast transition through a doorway.
        float room=current.inside;
        float mix=.058f+room*.224f;
        float filter=1.f-.6f*current.duct;
        auto soft=[](float f){return f/(1.f+std::max(0.f,fabsf(f)-.8f)*1.32f);};
        for(int i=0;i<frames;i++){
            float l=out[2*i],r=out[2*i+1];
            float directL=sendRoom[2*i],directR=sendRoom[2*i+1];
            float front=earlyL[frontL],side=earlyR[frontR];
            earlyL[frontL]=.74f*directL+.228f*directR+side*.21f;
            earlyR[frontR]=.71f*directR+.25f*directL-front*.19f;
            if(++frontL==int(earlyL.size()))frontL=0;
            if(++frontR==int(earlyR.size()))frontR=0;
            tailA=lerp(tailA,echoA[delayA],.29f);tailB=lerp(tailB,echoB[delayB],.32f);
            echoA[delayA]=.41f*directL+.18f*directR+.416f*side+tailB*(.37f+.22f*room);
            echoB[delayB]=.23f*directL+.39f*directR+.53f*front+tailA*(.36f+.23f*room);
            if(++delayA==int(echoA.size()))delayA=0;
            if(++delayB==int(echoB.size()))delayB=0;
            lpfL=lerp(lpfL,l+(tailA+.57f*front)*mix,filter);
            lpfR=lerp(lpfR,r+(tailB+.54f*side)*mix,filter);
            out[2*i]=soft(lpfL);out[2*i+1]=soft(lpfR);
        }
    }
};
} // namespace gs
