#include "game/practice.hpp"
#include "game/survey_run.hpp"
#include "platform/files.hpp"
#include "platform/settings.hpp"
#include "platform/mix.hpp"
#include "view/interface.hpp"
#include "view/body.hpp"
#include <chrono>

namespace gs {
struct Capture {
    bool test=false,video=false,check=false,bench=false,chase=false,hud=true;
    std::string take="run",dir=".work/frames";
    int w=1280,h=720,fps=30,frames=225,quality=2;
    u64 seed=homeSeed;
    Cell address{};
    V camera{},target{},track{};
    std::optional<V> start,aim;
    int interval=0,replayFrom=-1,departure=-1;
    float elapsed=0;
    int destination()const{
        if(!take.starts_with("route-"))return -1;
        int which=std::atoi(take.c_str()+6);
        return which>=1&&which<=stopCount?which-1:-1;
    }
    bool wayfinding()const{
        return take=="waterway"||take=="ropewalk"||take=="walkto"||take=="navigate"||take=="pin"||take=="ticket"||take=="kite"||take=="loftline"||take=="galley"||destination()>=0;
    }

    bool photo=false,tripod=false;
    std::ofstream rgba,audio;
    struct Still {std::string name;V from,to;Cell lot;float time;};
    std::vector<Still> plates;
    void select(int i){
        const auto &image=plates[i];
        take=image.name;camera=image.from;target=image.to;
        address=image.lot;elapsed=image.time;
    }
    std::vector<float> samples;
    void parse(int argc,char** argv){
        for(int i=1;i<argc;i++){
            std::string arg=argv[i];
            auto val=[&](){return i+1<argc?argv[++i]:"";};
            if(arg=="--capture"){test=true;dir=val();}
            else if(arg=="--check"){test=true;check=true;}
            else if(arg=="--benchmark"){test=true;bench=true;}
            else if(arg=="--take")take=val();
            else if(arg=="--from")departure=std::clamp(atoi(val()),0,stopCount+1)-1;
            else if(arg=="--frames")frames=std::clamp(atoi(val()),1,30000);
            else if(arg=="--fps")fps=std::clamp(atoi(val()),10,120);
            else if(arg=="--video")video=true;
            else if(arg=="--chase")chase=true;
            else if(arg=="--no-hud")hud=false;
            else if(arg=="--replay-from")replayFrom=atoi(val());
            else if(arg=="--width")w=std::clamp(atoi(val()),480,3840);
            else if(arg=="--height")h=std::clamp(atoi(val()),270,2160);
            else if(arg=="--start")start=V{float(atof(val())),float(atof(val())),float(atof(val()))};
            else if(arg=="--track")track={float(atof(val())),float(atof(val())),float(atof(val()))};
            else if(arg=="--sample")interval=std::max(1,atoi(val()));
            else if(arg=="--eye"){camera={float(atof(val())),float(atof(val())),float(atof(val()))};photo=true;}
            else if(arg=="--aim")aim=V{float(atof(val())),float(atof(val())),float(atof(val()))};
            else if(arg=="--tripod"){camera={float(atof(val())),float(atof(val())),float(atof(val()))};tripod=true;}
            else if(arg=="--to")target={float(atof(val())),float(atof(val())),float(atof(val()))};
            else if(arg=="--cell")address={atoll(val()),atoll(val()),atoll(val())};
            else if(arg=="--still")plates.push_back({val(),camera,target,address,elapsed});
            else if(arg=="--time")elapsed=float(atof(val()));
            else if(arg=="--seed")seed=strtoull(val(),nullptr,10);
            else if(arg=="--quality")quality=std::clamp(atoi(val()),0,2);
        }
        if(test&&!bench&&!check){
            if(!plates.empty()){
                photo=true;frames=int(plates.size());select(0);
            }
            std::error_code e;fs::create_directories(dir,e);
            if(video)rgba.open(dir+"/capture.rgba",std::ios::binary);
            audio.open(dir+"/capture.f32",std::ios::binary);
        }
    }
    bool save(int i,Mixer &mixer){
        int count=48000/fps;
        if(mixer.loaded){
            samples.resize(2*count);mixer.mix(samples.data(),count);
            if(audio.is_open()){
                audio.write((char*)samples.data(),std::streamsize(samples.size()*sizeof(float)));
                if(!audio)return false;
            }else if(video)return false;
        }
        bool still=!bench&&(!plates.empty()||i==0||i==frames-1||
            (interval?i%interval==0:frames<25||i%(fps/2)==0||i==73||i==114||i==131));
        if(still||video){
            rlDrawRenderBatchActive();
            auto img=LoadImageFromScreen();
            if(!img.data)return false;
            if(video&&(img.width!=w||img.height!=h||img.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)){
                std::fprintf(stderr,"Readback %dx%d (%d), expected %dx%d RGBA\n",img.width,img.height,img.format,w,h);
                UnloadImage(img);
                return false;
            }
            if(video)rgba.write((const char*)img.data,std::streamsize(w*h*4));
            bool ok=!still||ExportImage(img,TextFormat("%s/%s-%04d.png",dir.c_str(),take.c_str(),plates.empty()?i:0));
            UnloadImage(img);
            if(!ok||(video&&!rgba))return false;
        }
        return true;
    }
};

struct App {
    Game game;
    routes::Guide guide;
    SurveyRun itinerary;
    Options opts;
    Renderer draw;
    Ui ui;
    Mixer mixer;
    Screen screen=Screen::Title;
    bool active=false,quit=false,skipMouse=false;
    float time=0;
    int selected=0,setting=0;
    double accumulator=0;
    Input queued{};
    Runner previous{},pose{};
    PoseTrack rig;
    Courier courier;
    Chase follow;
    bool captureChase=false;
    Replay reel;
    Replay::Frame take{};
    bool firstPerson=false,grab=false,scrub=false,held=false;
    void startPlayback(){
        grab=scrub=held=firstPerson=false;follow={};
        reel.start(opts);
        prospect.reset(game.city.seed,reel.at(0).origin);
        draw.prime=true;
    }
    void playbackInput(){
        if(!IsWindowFocused()){
            grab=scrub=false;reel.paused=true;
            return;
        }
        if(IsKeyPressed(KEY_ESCAPE)||IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){
            change(Screen::Pause);selected=1;
            return;
        }
        bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if(IsKeyPressed(KEY_TAB)||(click&&ui.onButton(ui.cameraX()))){
            firstPerson=!firstPerson;follow={};
        }else if(firstPerson&&!reel.rolls.empty()&&(IsKeyPressed(KEY_C)||(click&&ui.onRoll()))){
            reel.fullRoll=!reel.fullRoll;
        }else if(IsKeyPressed(KEY_R))follow={};
        else if(IsKeyPressed(KEY_SPACE)||(click&&ui.onButton(ui.playX())))reel.toggle();
        else if(IsKeyPressed(KEY_H)||(click&&ui.onButton(ui.rateX())))reel.half=!reel.half;
        else if(click&&ui.onTime()){
            scrub=true;held=reel.paused;reel.paused=true;
        }else if(click&&!firstPerson)grab=follow.orbit=true;
        if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
            if(scrub)reel.paused=held;
            grab=scrub=false;
        }
        if(scrub){
            double t=(GetMousePosition().x/ui.s-ui.barStart())/(ui.barEnd()-ui.barStart());
            reel.seek(t*reel.end());follow.valid=false;
        }else if(grab){
            auto d=GetMouseDelta();
            follow.drag(d.x*.0055f,d.y*.0055f,take.runner.pitch);
        }
        int direction=int(IsKeyPressed(KEY_RIGHT)||IsKeyPressedRepeat(KEY_RIGHT))-
                      int(IsKeyPressed(KEY_LEFT)||IsKeyPressedRepeat(KEY_LEFT));
        if(direction)reel.seek(reel.cursor+direction*(reel.paused?2:60));
    }
    void playback(float dt){
        reel.advance(dt);
        take=reel.read(tween);
        if(take.origin!=prospect.origin){
            if(follow.valid)follow.before=Fold::frame(take.origin,prospect.origin).point(follow.before);
            prospect.origin=take.origin;
            prospect.refresh(take.runner.p,true);
        }else prospect.refresh(take.runner.p);
        prospect.moving(take.runner.p,take.travel,take.travel-tick);
        mixer.tape.replay(take.audio,reel.paused,reel.half);
    }

    Lens view{};
    V track{};
    bool planted=false;
    Cell tripodCell{};Lens tripod{};
    DeliveryRun delivery;
    RoofRun roof;
    CornerRun corner;
    RailRun brass;
    WashlineRun washline;
    TideRun tide;
    MarqueeRun marquee;
    GardenRun gardens;
    ArcadeRun hall;
    Cell market{};
    MillRun mill;
    CourtRun court;
    LighterRun lantern;
    GlassRun glass;
    SilkRun silk;
    CableRun cable;
    SpillRun spill;
    StopRun stop;
    City prospect;
    int shown=-1;
    float selectionTime=0,previewTime=0;
    Lens lookout{};
    void showStart(){
        shown=selected;
        const auto &place=stops[shown];
        Anchor a=place.anchor(game.city.seed);
        prospect.reset(game.city.seed,a.cell);
        V p=place.lookout,target=place.aim;
        if(place.cell==Stillhouse::first){p.y+=a.at.y;target.y+=a.at.y;}
        if(place.trade>=0){
            auto site=Concourse::plan(a.cell,prospect.seed);
            if(site.trade==Concourse::Foundry){p.z*=site.sign;target.z*=site.sign;}
            else{p.y+=site.deck;target.y+=site.deck;}
        }
        if(place.orchard){
            p=a.at+a.up*3.55f-a.dir*2.81f;
            target=a.at+a.dir*20.f+cross(a.dir,a.up)*5.f+a.up*6.f;
        }
        if(place.quarter!=Quarter::Other){
            V eye=a.at+Y*2.063f;
            V side=cross(a.dir,Y);
            p=eye-a.dir*1.49f;
            target=a.at+a.dir*9.84f-Y*.792f;
            if(place.quarter==Quarter::Planting){
                p=eye+Y*1.353f-a.dir*1.572f;
                target=eye+a.dir*8.33f+side*3.614f+Y*2.811f;
            }else if(place.quarter==Quarter::Water){
                p=eye+Y*2.112f-a.dir*1.83f;
                target=a.at+a.dir*15.18f+Y*10.67f;
            }else if(place.quarter==Quarter::News){
                p=eye+a.dir*4.74f+side*1.21f;
                target=a.at+a.dir*9.163f-side*13.717f-Y*2.281f;
            }
        }
        lookout={p,norm(target-p),a.up,66};
        prospect.refresh(p,true);
        int ward=place.orchard?2:district(a.cell,prospect.seed);
        draw.pal=Weather::mood(ward);
    }
    bool photo=false,cursorTest=false;
    void init(Bundle& files,Capture &cap){
        if(cap.test){
            track=cap.track;captureChase=cap.chase;
            planted=cap.tripod;tripodCell=cap.address;
            // Keep the spectator's focus independent of the route pin.
            tripod={cap.camera,norm(cap.aim.value_or(cap.target)-cap.camera,-Z),Y,48};
        }
        if(!cap.test){
            auto epoch=std::chrono::system_clock::now().time_since_epoch();
            game.haulTime=fmod(std::chrono::duration<double>(epoch).count(),86400.);
        }
        game.restart(cap.seed);
        if(!cap.test){loadOptions(opts,game);HideCursor();}
        else{opts.quality=cap.quality;opts.hud=cap.hud;}
        previous=pose=game.r;
        // A recorded frame must always contain the same scenery, even on
        // a machine that takes longer to draw than to build the next block.
        draw.stream.background=!cap.test||cap.bench;
        ui.init(files);draw.init(files);
        if(!courier.init(files.get("art/courier.bin"))){
            TraceLog(LOG_ERROR,"Could not read courier mesh");
            quit=true;
            return;
        }
        mixer.init(files,!cap.test);
        if(cap.test){
            if(cap.take!="title")screen=Screen::Play;
            if(cap.take=="starts"||cap.take=="directory"){
                screen=Screen::Starts;active=cap.take=="directory";
            }
            if(cap.take=="help")screen=Screen::Help;
            if(cap.take=="credits")screen=Screen::Credits;
            if(cap.take=="settings")screen=Screen::Settings;
            if(cap.take=="pause"){screen=Screen::Pause;active=true;cursorTest=true;}
            if(cap.take=="crossarm"||cap.take=="wallstep"){
                game.r.forward=RoofRun::approach(cap.take=="crossarm");
                game.r.pitch=.118f;
                pose=previous=game.r;
            }
            if(cap.wayfinding()){
                if(cap.departure>=0&&cap.departure<stopCount)game.depart(cap.departure);
                auto w=Weir::plan(0,0,game.city.seed);
                auto target=Wetland(w,game.city.seed).place(584,-55.f).p;
                Cell address=game.city.origin;
                if(cap.take=="waterway"||cap.take=="ropewalk"){
                    // Use developed distances even when the start and
                    // finish are on opposite sides of the address change.
                    Wetland water(w,cap.seed);
                    float from=cap.start?std::clamp(cap.start->x,1.f,w.length()-1.f):243.f;
                    float to=cap.target.x>0?std::min(cap.target.x,w.length()-1.f):w.length()-238.f;
                    auto a=water.place(from,RiverWard::line,.083f);
                    auto b=water.place(to,RiverWard::line);
                    if(cap.take=="ropewalk"){
                        auto edge=w.shoulder()+3.3f;
                        from=std::clamp(from,edge,w.length()-edge);
                        to=std::clamp(to,edge,w.length()-edge);
                        a=Ropewalk::plan(w,cap.seed,Ropewalk::row(w,from)).floor(w,from,.059f);
                        b=Ropewalk::plan(w,cap.seed,Ropewalk::row(w,to)).floor(w,to);
                    }
                    auto origin=Weir::read(w.foot,a.p,cap.seed).cell;
                    auto basis=Fold::frame(origin,w.foot);
                    a=basis*a;target=basis.point(b.p);
                    int row=0;
                    while(row<Weir::count-1&&w.end(row+1)<to)++row;
                    address=w.tile(row,-1);
                    game.restart(cap.seed,{origin,a.p,a.b.z*sign(from-to),a.b.y});
                }
                if(cap.take=="walkto"){
                    auto bounded=[](i64 n){return n>=-1024&&n<=1024;};
                    if(bounded(cap.address.x)&&bounded(cap.address.z)&&cap.address.y==0&&len2(cap.target)<sq(500.f)){
                        address=cap.address;
                        if(cap.start&&len2(reject(*cap.start,Y))<sq(112.f)&&fabsf(cap.start->y)<289.f){
                            V up=Weir::read(address,*cap.start,cap.seed).axes.y;
                            V dir=norm(reject(cap.target-*cap.start,up),-Z);
                            game.restart(cap.seed,{address,*cap.start,dir,up});
                        }
                        target=Fold::frame(game.city.origin,address).point(cap.target);
                    }else target=game.r.p;
                }
                if(cap.take=="ticket")target={.1f,-1.1f,-30.58f};
                if(cap.take=="kite")target={234.71f,KiteCourt::roof,15.341f};
                if(cap.take=="loftline")target=Loom::atPlate+Z*80.f;
                if(cap.take=="galley")target={-9.5f,4.33f,.2f};
                if(int door=cap.destination();door>=0){
                    auto a=stops[door].anchor(game.city.seed);
                    address=a.cell;
                    target=Fold::frame(game.city.origin,address).point(a.at);
                }
                auto& r=game.r;
                auto gaze=norm(target-(r.p+r.up*1.665f));
                if(cap.destination()>=0||cap.take=="walkto"||cap.take=="waterway"||cap.take=="ropewalk")gaze=r.facing();
                r.forward=norm(reject(gaze,r.up),r.forward);r.pitch=asinf(std::clamp(dot(gaze,r.up),-1.f,1.f));
                pose=previous=r;
                Lens camera=eyes(r,opts.fov,opts.motion,opts.fullRoll);
                routes::Request req{game.city.origin,game.city.seed,r.p,camera.p,camera.dir,{},1,cap.elapsed,r.carrier};
                routes::Atlas map(req);
                auto goal=cap.take=="navigate"||cap.take=="pin"||cap.take=="ticket"?map.pick(req.eye,req.aim):
                    routes::Pin{target,map.vertical(target,address),address,true,target};
                guide.path=routes::Plot(map).find(req.from,goal);
            }
            if(cap.take=="siphon"){
                game.haulTime=CableRun::begin;
                game.depart(15);pose=previous=game.r;
            }
            if(cap.take=="swift"){
                game.haulTime=SilkRun::begin;
                game.depart(10);pose=previous=game.r;
            }
            if(cap.take=="laundry"){
                game.restart(game.city.seed,WashRun::start(game.city.seed));
                pose=previous=game.r;
            }
            if(cap.take=="washline"){
                game.restart(game.city.seed,WashlineRun::start());
                pose=previous=game.r;
            }
            if(cap.take=="tideglass"){
                game.depart(TideRun::stop);
                pose=previous=game.r;
            }
            if(cap.take=="marquee"){
                game.restart(game.city.seed,MarqueeRun::start());
                pose=previous=game.r;
            }
            if(cap.take=="banister"){
                game.restart(game.city.seed,RailRun::start());
                pose=previous=game.r;
            }
            if(cap.take=="corner"){
                game.restart(game.city.seed,CornerRun::start());
                pose=previous=game.r;
            }
            if(cap.take=="footwork"||cap.take=="glide"||cap.take=="gather"){
                game.restart(game.city.seed,Footwork::start());
                pose=previous=game.r;
            }
            if(cap.take=="roll"||cap.take=="steady"){
                game.restart(game.city.seed,RoofDrop::start());
                opts.fullRoll=cap.take=="roll";
                pose=previous=game.r;
            }
            if(cap.take=="wallpass"){
                game.restart(game.city.seed,WallPass::start());
                pose=previous=game.r;
            }
            if(cap.take=="hoist"){
                game.city.origin=CZ;
                game.haulTime=MillRun::boardTime;
                game.r.p=MillRun::dock;game.r.forward=X;
                game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="draft"){
                game.city.origin=CZ+CZ;
                game.r.p=MillRun::start;
                game.r.forward=X;
                game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="loom"){
                game.r.forward=norm(V{.65f,0,60.77f});
                pose=previous=game.r;
            }
            if(cap.take=="lamplighter"||cap.take=="shaft"||cap.take=="glass"){
                game.depart(LighterRun::stop);pose=previous=game.r;
            }
            if(cap.take=="intake"){
                if(court.start(game,game.city.seed))pose=previous=game.r;
            }
            if(cap.take=="noria"){
                ArcadeRun::atInlet(game);pose=previous=game.r;
            }
            if(cap.take=="shades"||cap.take=="forge"){
                game.depart(cap.take=="shades"?7:8);
                market=game.city.origin;
                pose=previous=game.r;
            }
            if(cap.take=="citrus"||cap.take=="porter"){
                game.city.origin=ArcadeRun::citrus;
                if(cap.take=="citrus"){
                    game.r.p=ArcadeRun::bazaar[0]+Y*.002f;
                    game.r.forward=-Z;game.r.pitch=.142f;
                }else{
                    game.r.p={17.282f,3.184f,4.688f};
                    game.r.pitch=-.087f;game.r.forward=norm(V{-1.f,0,1.91f});
                }
                game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="salt"){
                game.city.origin=ArcadeRun::cutting;
                game.r.p=ArcadeRun::salt[0]+Y*.002f;
                game.r.forward=-X;
                game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="rainwell"){
                hall.atTram(game);pose=previous=game.r;
            }
            if(cap.take=="fireescape"){
                atFactory(game);
                pose=previous=game.r;
            }
            if(cap.take=="commute"){
                game.r.p=Tramway::pose({},0,Tramway::pitch*.5f,game.city.seed).point({0,Tramway::apron+.004f,0});
                game.r.pitch=.17f;
                game.haulTime=Tramway::dwell-.81;
                game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="delivery"){
                atPost(game);
                pose=previous=game.r;
            }
            if(cap.take=="avenue"||cap.take=="overpass"){
                game.r.p={38.f,-16.f,0};
                game.r.pitch=.32f;game.city.refresh(game.r.p,true);
                pose=previous=game.r;
            }
            if(cap.take=="down"||cap.take=="legs")game.r.pitch=previous.pitch=pose.pitch=-1.465f;
            if(cap.photo)compose(cap);
            time=cap.elapsed;
            if(cap.take=="noria")game.haulTime=24.197;
            else if(cap.take=="siphon")game.haulTime=CableRun::begin;
            else if(cap.take=="swift")game.haulTime=SilkRun::begin;
            else if(cap.take=="lamplighter"||cap.take=="glass")game.haulTime=LighterRun::depart;
            else if(cap.take!="fireescape"&&cap.take!="delivery"&&cap.take!="commute"&&cap.take!="hoist"&&cap.take!="intake")game.haulTime=time;
        }
    }
    void compose(const Capture& cap){
        photo=true;
        V up=Weir::read(cap.address,cap.camera,game.city.seed).axes.y;
        view={cap.camera,norm(cap.target-cap.camera,-Z),up,66};
        game.city.origin=cap.address;game.city.refresh(cap.camera,true);
        game.ward=district(cap.address+sector(cap.camera),game.city.seed);
        draw.pal=Weather::mood(game.ward);
        game.r.p=cap.camera;
        game.r.forward=norm(reject(view.dir,Y),-Z);
        time=cap.elapsed;game.haulTime=time;
        draw.prime=true;
    }
    void change(Screen next){
        if(screen==next)return;
        if(screen==Screen::Play){EnableCursor();HideCursor();}
        if(screen==Screen::Starts||screen==Screen::Replay){
            prospect.reset(game.city.seed);
            draw.prime=true;draw.pal=Weather::mood(game.ward);
        }
        if(next==Screen::Starts){shown=-1;selectionTime=0;previewTime=0;}
        if(next==Screen::Replay)startPlayback();
        screen=next;
        if(next==Screen::Play){
            active=true;
            DisableCursor();skipMouse=true;
            queued={};
            if(!rig.live){accumulator=0;previous=pose=game.r;}
        }else{selected=0;setting=0;}
        game.events.emit(Cue::Select);
    }
    void menuInput(){
        bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool enter=IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE);
        bool esc=IsKeyPressed(KEY_ESCAPE)||IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        float off=(ui.h-720)*.5f;
        bool moved=GetMouseDelta().x!=0||GetMouseDelta().y!=0;
        if(screen==Screen::Title||screen==Screen::Pause){
            if(esc&&active){change(Screen::Play);return;}
            bool replay=active&&reel.available();
            int rows=replay?7:6;
            if(IsKeyPressed(KEY_UP)||IsKeyPressed(KEY_W))selected=(selected+rows-1)%rows;
            if(IsKeyPressed(KEY_DOWN)||IsKeyPressed(KEY_S))selected=(selected+1)%rows;
            for(int i=0;i<rows;i++)if(ui.hovered(55,Ui::menuTop(replay)+off+i*52,270,50)){
                if(moved||click)selected=i;
                if(click)enter=true;
            }
            if(IsKeyPressed(KEY_F2)){
                game.restart(10000+hash64(game.city.seed)%90000);
                draw.prime=true;game.events.emit(Cue::Reset);
                guide.clear();reel.clear();rig.live=false;selected=0;
                previous=pose=game.r;
                return;
            }
            if(enter){
                if(selected==rows-1){quit=true;return;}
                if(replay&&selected==1){change(Screen::Replay);return;}
                Screen choices[]={Screen::Play,Screen::Starts,Screen::Help,Screen::Settings,Screen::Credits};
                change(choices[selected-int(replay&&selected>1)]);
            }
        }else if(screen==Screen::Starts){
            if(esc||(click&&ui.hovered(45,ui.h-104,174,62))){
                change(active?Screen::Pause:Screen::Title);selected=active&&reel.available()?2:1;return;
            }
            int last=selected;
            float wheel=GetMouseWheelMove();
            if(IsKeyPressed(KEY_UP)||IsKeyPressedRepeat(KEY_UP)||IsKeyPressed(KEY_W)||wheel>0)
                selected=(selected+stopCount-1)%stopCount;
            if(IsKeyPressed(KEY_DOWN)||IsKeyPressedRepeat(KEY_DOWN)||IsKeyPressed(KEY_S)||wheel<0)
                selected=(selected+1)%stopCount;
            if(IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_PAGE_UP)||(click&&ui.pageHover(-1)))
                selected=Ui::pageTurn(selected,-1);
            if(IsKeyPressed(KEY_RIGHT)||IsKeyPressed(KEY_PAGE_DOWN)||(click&&ui.pageHover(1)))
                selected=Ui::pageTurn(selected,1);
            bool middle=active&&IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE);
            bool mark=active&&(IsKeyPressed(KEY_M)||(click&&ui.routeButton()));
            if(click||middle)for(int i=0;i<stopCount;i++)
                if(ui.stopRow(i,selected)){selected=i;mark|=middle;break;}
            if(mark){
                guide.destination(game,stops[selected].anchor(game.city.seed));
                change(Screen::Play);
                return;
            }
            if(last!=selected)selectionTime=time+(click?0.f:.059f);
            if(!enter&&!(click&&ui.startButton()))return;
            game.depart(selected);guide.clear();reel.clear();rig.live=false;
            change(Screen::Play);
        }else{
            if(esc||(click&&ui.hovered(45,626+off,205,78))||((click||enter)&&screen!=Screen::Settings)){
                change(active?Screen::Pause:Screen::Title);return;
            }
            if(screen==Screen::Settings){
                if(IsKeyPressed(KEY_UP)||IsKeyPressed(KEY_W))setting=(setting+Options::count-1)%Options::count;
                if(IsKeyPressed(KEY_DOWN)||IsKeyPressed(KEY_S))setting=(setting+1)%Options::count;
                int d=int(IsKeyPressed(KEY_RIGHT)||IsKeyPressed(KEY_D)||IsKeyPressedRepeat(KEY_RIGHT))-
                    int(IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_A)||IsKeyPressedRepeat(KEY_LEFT));
                for(int i=0;i<Options::count;i++)if(ui.hovered(63,off+Ui::settingTop+i*Ui::settingStep,543,Ui::settingStep-1)){
                    if(moved||click)setting=i;
                    if(click)d=GetMousePosition().x/ui.s<509?-1:1;
                    if(GetMouseWheelMove()!=0)d=GetMouseWheelMove()>0?1:-1;
                }
                if(d){adjust(opts,setting,d);game.events.emit(Cue::Select);}
            }
        }
    }
    void inputs(){
        if(IsKeyPressed(KEY_F11)){
            ToggleBorderlessWindowed();
            if(screen!=Screen::Play){EnableCursor();HideCursor();}
            else{DisableCursor();skipMouse=true;}
        }
        if(screen==Screen::Replay){playbackInput();return;}
        if(screen!=Screen::Play){menuInput();return;}
        if(!IsWindowFocused()||IsKeyPressed(KEY_ESCAPE)){change(Screen::Pause);return;}
        if(IsKeyPressed(KEY_F3))opts.debug=!opts.debug;
        if(IsKeyPressed(KEY_F1))opts.hud=!opts.hud;
        if(IsKeyPressed(KEY_F4)||IsKeyPressed(KEY_T)||IsKeyPressed(KEY_F2)||IsKeyPressed(KEY_R)){
            reel.clear();rig.live=false;queued={};accumulator=0;
        }
        if(IsKeyPressed(KEY_F2)||IsKeyPressed(KEY_F4)||IsKeyPressed(KEY_T))guide.clear();
        if(IsKeyPressed(KEY_F4))game.race();
        if(IsKeyPressed(KEY_T))game.reset(true);
        if(IsKeyPressed(KEY_R))game.reset();
        if(IsKeyPressed(KEY_F2)){game.restart(10000+hash64(game.city.seed)%90000);draw.prime=true;}
        if(!rig.live)previous=game.r;
        auto delta=GetMouseDelta();
        if(!skipMouse){
            float dx=delta.x*opts.sensitivity*rad,dy=delta.y*opts.sensitivity*rad*(opts.invert?-1:1);
            game.r.look(dx,dy);
        }
        skipMouse=false;
        if(IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)){
            auto camera=eyes(game.r,opts.fov,opts.motion,opts.fullRoll);
            guide.mark(game,camera.p,camera.dir);
        }
        guide.button(IsMouseButtonDown(MOUSE_BUTTON_MIDDLE),GetFrameTime());
        queued.sideways=float(IsKeyDown(KEY_D))-float(IsKeyDown(KEY_A));
        queued.advance=float(IsKeyDown(KEY_W))-float(IsKeyDown(KEY_S));
        queued.jump|=IsKeyPressed(KEY_SPACE)||GetMouseWheelMove()!=0;
        queued.jumpDown=IsKeyDown(KEY_SPACE);
        queued.walk=!opts.autoRun&&!IsKeyDown(KEY_LEFT_CONTROL)&&!IsKeyDown(KEY_RIGHT_CONTROL);
        queued.duck=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    }
    void update(Capture &cap,float dt){
        ui.layout();
        time+=dt;
        bool watching=screen==Screen::Replay;
        if(!cap.test)inputs();
        if(screen==Screen::Replay)playback(watching?dt:0);
        else mixer.tape.live(screen==Screen::Play);
        if(screen==Screen::Starts){
            if(cap.test)selected=cap.departure>=0&&cap.departure<stopCount?cap.departure:int(time*2.f)%stopCount;
            if(shown<0||(selected!=shown&&time>=selectionTime))showStart();
            if(active)previewTime+=dt;
        }
        if(photo){
            double prev=game.haulTime;
            game.haulTime=time;game.clock=time;
            game.listenToFreight(prev);
            game.listenToGarden(Weir::read(game.city.origin,game.r.p,game.city.seed).affinity);
        }else if(screen==Screen::Play){
            accumulator+=dt;
            while(accumulator+1e-8>=tick){
                Input in=queued;
                if(cap.test){
                    if(cap.wayfinding()){
                        if(game.clock>.91f){
                            if(game.clock<1.55f||cap.take=="pin"){
                                // Frame the first turn without consuming a jump
                                // when the take begins on a launch surface.
                                auto look=itinerary;
                                auto preview=look.input(game,guide.path);
                                in.lookX=preview.lookX;in.lookY=preview.lookY;
                            }else in=itinerary.input(game,guide.path);
                        }
                    }
                    else if(cap.take=="avenue"||cap.take=="overpass"){
                        in.advance=1;
                        in.lookY=(game.r.pitch-(.31f+.235f*sinf(float(game.time)*.278f)))*.027f;
                    }
                    else if(cap.take=="crossarm"||cap.take=="wallstep")in=roof.input(game,cap.take=="crossarm");
                    else if(cap.take=="laundry")in=WashRun{}.input(game);
                    else if(cap.take=="washline")in=washline.input(game);
                    else if(cap.take=="tideglass")in=tide.input(game);
                    else if(cap.take=="marquee")in=marquee.input(game);
                    else if(cap.take=="banister")in=brass.input(game);
                    else if(cap.take=="corner")in=corner.input(game);
                    else if(cap.take=="footwork"||cap.take=="glide")in=Footwork{}.input(game,cap.take=="glide");
                    else if(cap.take=="gather")in=Footwork{}.gather(game);
                    else if(cap.take=="roll"||cap.take=="steady")in=RoofDrop{}.input(game);
                    else if(cap.take=="wallpass")in=WallPass{}.input(game);
                    else if(cap.take=="siphon")in=cable.input(game);
                    else if(cap.take=="swift")in=silk.input(game);
                    else if(cap.take=="exchange"||cap.take=="rainwell")in=hall.input(game,cap.take=="rainwell");
                    else if(cap.take=="draft")in=mill.air(game);
                    else if(cap.take=="hoist")in=mill.ride(game);
                    else if(cap.take=="loom")in=hall.follow(game,CZ,ArcadeRun::rotary,2.41f);
                    else if(cap.take=="lamplighter")in=lantern.input(game);
                    else if(cap.take=="intake")in=court.course.empty()?Input{}:court.input(game);
                    else if(cap.take=="glass")in=glass.input(game);
                    else if(cap.take=="shaft"){
                        in.advance=1;
                        in.lookY=(game.r.pitch-(.197f+.211f*sinf(game.clock*.894f)))*.057f;
                    }
                    else if(cap.take=="noria")in=hall.waterwheel(game);
                    else if(cap.take=="shades")in=hall.follow(game,market,ArcadeRun::canopies,2.87f);
                    else if(cap.take=="citrus")in=hall.follow(game,ArcadeRun::citrus,ArcadeRun::bazaar,2.86f);
                    else if(cap.take=="porter"){
                        for(const auto& cart:game.city.porters)if(cart.floor.y>0&&len2(cart.pose.p)<1.f){
                            auto state=cart.at(game.haulTime+.17);
                            V to=cart.load(state)-game.r.p-Y*1.99f;
                            in=steer(game.r,Z,to,0.f);break;
                        }
                    }
                    else if(cap.take=="salt")in=hall.follow(game,ArcadeRun::cutting,ArcadeRun::salt,2.41f);
                    else if(cap.take=="print")in=hall.follow(game,{},ArcadeRun::printWorks,2.41f);
                    else if(cap.take=="garden")in=gardens.input(game);
                    else if(cap.take=="waters")in=spill.input(game);
                    else if(cap.take=="falls")in=spill.input(game,SpillRun::Water);
                    else if(cap.take=="orchard")in=spill.input(game,SpillRun::Orchard);
                    else if(cap.take=="fireescape")in=stop.input(game);
                    else if(cap.take=="commute"){
                        float t=game.clock;
                        V dir=norm(V{.53f*sinf(t*.37f),.12f+.27f*sinf(t*.6f),-1.f});
                        in=steer(game.r,dir,dir,0);
                    }
                    else if(cap.take=="delivery")in=delivery.input(game);
                    else if(cap.take=="freight")in=freightRun(game);
                    else if(cap.take=="pan"){
                        // Look behind, check the canopy and return to the street.
                        float t=game.clock;
                        auto sweep=[](float t){return pi*ease(.8f,1.11f,t)+pi*ease(3.1f,3.59f,t);};
                        float phase=fmodf(t,5.f);
                        in.lookX=sweep(phase+tick)-sweep(phase);
                        in.lookY=game.r.pitch-.72f*sinf(t*(2*pi/5));
                    }
                    else if(cap.take=="down")in={};
                    else {in=rehearsal(game);if(cap.take=="legs")in.lookY=0;}
                }
                previous=game.r;
                Cell old=game.city.origin;
                game.step(in);
                if(old!=game.city.origin){
                    auto turn=Fold::frame(game.city.origin,old);
                    previous.rebase(turn);rig.rebase(turn);
                    if(follow.valid)follow.before=turn.point(follow.before);
                }
                rig.advance(game.r,game.city.near,game.clock);
                reel.remember(game,rig.now,time-float(accumulator)+tick,mixer.tape.stamp());
                queued.jump=false;
                accumulator-=tick;
            }
        }
        if(!photo&&!active&&screen!=Screen::Play)game.haulTime+=dt;
        if(screen==Screen::Play)guide.update(game,dt);
        pose=tween(previous,game.r,sat(float(accumulator/tick)));
        mixer.update(game.events,game.r,game.ward,screen!=Screen::Play,opts.volume,opts.music,opts.effects,game.chamber,game.machinery,game.enginePan,game.ventilation,game.fanPan,game.transit,game.garden);
    }
    Lens vista(float dt){
        if(photo)return view;
        if(screen==Screen::Starts)return lookout;
        if(screen==Screen::Replay){
            if(firstPerson)return eyes(take.runner,opts.fov,opts.motion,reel.fullRoll);
            return follow.view(take.runner,prospect.near,float(GetScreenWidth())/GetScreenHeight(),
                               opts.fov,opts.motion,dt);
        }
        if(!active&&screen!=Screen::Play){
            // Drift past the garden canopy with the folded river in view.
            float a=.069f*time;
            V at={-6.1f+4.15f*sinf(a),36.2f+1.42f*sinf(a+.27f),25.19f+1.29f*cosf(a)};
            return {at,norm(V{-.484f-.167f*sinf(a),.059f-.094f*sinf(a+.24f),-1.f}),Y,66};
        }
        // The inspection camera shares the interpolated gameplay pose. Leave
        // input, simulation and the listener at the runner's position.
        if(planted){
            Frame3 mount=placement(game.city.origin,tripodCell,game.city.seed);
            return {mount.point(tripod.p),mount.b*tripod.dir,mount.b.y,tripod.fov};
        }
        if(len2(track)>1.e-4f){
            V hip=pose.p+pose.up*(.92f-.31f*pose.compression-pose.takeoff.lower);
            if(pose.seated>0&&rig.live){
                V center=rig.sample(sat(float(accumulator/tick))).pelvis;
                hip+=pose.up*(pose.seated*(dot(center-hip,pose.up)+.152f));
            }
            // When a vault tucks the feet, the collision base can be
            // above the knee. Keep the hand in frame by following the
            // runner's actual rise, with a little lead from the eye.
            if(float w=pose.reach.crossingWeight();w>0&&rig.live){
                V center=rig.sample(sat(float(accumulator/tick))).pelvis;
                float rise=dot(center-pose.p,pose.up);
                float target=lerp(rise,pose.eye-.616f,.37f);
                hip+=pose.up*(w*(target-dot(hip-pose.p,pose.up)));
            }
            V offset=pose.right()*track.x+pose.forward*track.z+pose.up*track.y;
            if(len2(reject(offset,pose.up))>.0001f)return {hip+offset,-norm(offset),pose.up,48};
        }
        if(captureChase)return follow.view(pose,game.city.near,float(GetScreenWidth())/GetScreenHeight(),
            opts.fov,opts.motion,screen==Screen::Play?dt:0.f);
        return eyes(pose,opts.fov,opts.motion,opts.fullRoll);
    }
    void paint(float dt,bool capture){
        bool watching=screen==Screen::Replay;
        auto &r=watching?take.runner:pose;
        bool live=screen==Screen::Play;
        Lens camera=vista(dt);
        bool preview=screen==Screen::Starts;
        if(!preview)draw.pal.update(watching?take.ward:game.ward,dt);
        draw.ink=opts.ink;draw.scale=opts.quality==0?.69f:opts.quality==1?.86f:1.f;
        draw.detail=opts.quality==0?.71f:opts.quality==1?.86f:1.f;
        draw.cast=opts.quality>0;draw.shadowSize=opts.quality==1?1024:2048;
        draw.begin(GetScreenWidth(),GetScreenHeight());
        draw.travel=photo||!live?game.haulTime:std::max(0.,game.haulTime+accumulator-tick);
        if(watching)draw.travel=take.travel;
        if(!photo&&!preview&&(active||live||watching)){
            Posture runner=watching?take.body:rig.live?rig.sample(sat(float(accumulator/tick))):Posture(r,game.city.near,game.clock);
            bool outside=watching?(!firstPerson&&follow.external):planted||len2(track)>1.e-4f||(captureChase&&follow.external);
            draw.shadowOnly=courier.draw(draw.dynamic,runner,r,watching?take.clock:game.clock,
                                         !outside,draw.cast,camera.p,camera.fov);
            draw.runnerCount=courier.count();
            draw.runnerEnd=int(draw.dynamic.data.size());
            draw.runnerCenter=runner.pelvis;
            draw.lines.body={r.p+r.up*(r.h-.168f),runner.pelvis-r.up*.269f,
                             runner.arms[0].end,runner.arms[1].end};
            for(int i=0;i<2;i++){
                const auto& l=runner.legs[i];
                const auto& a=runner.arms[i];
                draw.imprint(i,l.end,l.along,l.normal,a.end+a.along*.067f);
            }
            draw.shallows(r);
        }
        if(live&&opts.hud)draw.ribbon.build(draw.dynamic,guide,game,camera.p);
        if(preview){
            draw.travel+=previewTime;
            draw.render(prospect,camera,time,0,0,0);
        }else draw.render(watching?prospect:game.city,camera,watching?take.weather:time,
            ease(11,23,r.speed())*opts.motion,r.landing*opts.motion,
            sat(r.boost*2+r.gravity.mix*.48f+(r.floating?.28f:0.f)),(live||watching)?0:screen==Screen::Title?.1f:.4f);
        if(photo||planted||len2(track)>1.e-4f)return;
        switch(screen){
            case Screen::Play:
                if(opts.hud||opts.debug)ui.hud(game,opts,camera,dt);
                if(opts.hud)ui.pin(guide,game,camera);
                break;
            case Screen::Replay:ui.timeline(reel,firstPerson,follow.orbit);break;
            case Screen::Pause:case Screen::Title:ui.menu(screen,selected,active,game.city.seed,reel.available());break;
            case Screen::Starts:ui.starts(selected,shown,active,game.city.seed);break;
            case Screen::Settings:ui.controlsPanel(opts,setting);break;
            case Screen::Help:ui.controls(opts);break;
            case Screen::Credits:ui.credits();break;
        }
        if(cursorTest)ui.pointer({223.f*ui.s,343.f*ui.s});
        else if(!live&&!capture&&(!watching||!grab)&&(IsWindowFocused()||IsCursorOnScreen()))ui.pointer(GetMousePosition());
    }
};
inline int run(Capture &cap,Bundle& files){
    App app;
    app.init(files,cap);
    std::vector<double> timings,simulation,streaming,drawCalls,presentation;
    int maxPending=0,gaps=0,tiles=0,upgrading=0;
    int frame=0,lastLimit=-1;
    while(!app.quit&&(cap.test?frame<cap.frames:!WindowShouldClose())){
        auto begin=GetTime();
        float dt=cap.test?1.f/cap.fps:std::min(GetFrameTime(),.0833f);
        if(cap.test&&frame>0&&!cap.plates.empty()){cap.select(frame);app.compose(cap);}
        if(cap.test&&frame==cap.replayFrom&&app.reel.available()){
            app.active=true;app.startPlayback();app.screen=Screen::Replay;
        }
        app.update(cap,dt);
        auto prepared=cap.bench?GetTime():0.;
        if(!cap.test){
            int limit=IsWindowFocused()?(app.screen==Screen::Play?app.opts.limit:60):15;
            if(limit!=lastLimit){SetTargetFPS(limit);lastLimit=limit;}
        }
        BeginDrawing();ClearBackground(BLACK);
        app.paint(dt,cap.test);
        if(cap.test&&!cap.save(frame,app.mixer)){
            EndDrawing();
            std::fprintf(stderr,"Could not save frame %d\n",frame);
            return 5;
        }
        auto ready=cap.bench?GetTime():0.;
        EndDrawing();
        if(cap.test&&frame>=5){
            auto finish=GetTime();
            timings.push_back((finish-begin)*1000.);
            if(cap.bench){
                simulation.push_back((prepared-begin)*1000.);
                streaming.push_back(app.draw.uploadMs);
                drawCalls.push_back((ready-prepared)*1000.-app.draw.uploadMs);
                presentation.push_back((finish-ready)*1000.);
                const auto &s=app.draw.stream;
                if(s.pending&&gaps<8){
                    std::printf("frame %d: %d pending, nearest %.1fm at %lld %lld %lld from %lld %lld\n",
                        frame,s.pending,s.nearestGap,(long long)s.atGap.x,(long long)s.atGap.y,
                        (long long)s.atGap.z,(long long)s.focus.x,(long long)s.focus.z);
                }
                maxPending=std::max(maxPending,s.pending);
                upgrading=std::max(upgrading,app.draw.stream.upgrades);
                gaps+=app.draw.stream.pending>0;
                tiles+=app.draw.stream.made;
            }
        }
        ++frame;
    }
    if(cap.test){
        auto &g=app.game;
        std::printf("frames %i, first %.3f, peak %.2f, meshes %d, vertices %d, %.1f %.1f %.1f\n",
            frame,g.firstTime,g.r.best,app.draw.stream.live,app.draw.stream.vertices,g.r.p.x,g.r.p.y,g.r.p.z);
        if(!timings.empty()){
            auto report=[](const char* name,std::vector<double>& s){
                std::sort(s.begin(),s.end());
                std::printf("%s p50 %.3f p95 %.3f p99 %.3f max %.3f ms\n",name,s[s.size()/2],
                    s[s.size()*95/100],s[s.size()*99/100],s.back());
            };
            if(cap.bench){
                std::printf("peak %d queued upgrades, %td frames above 16.67 ms\n",upgrading,
                    std::count_if(timings.begin(),timings.end(),[](double ms){return ms>1000./60;}));
                report("simulation",simulation);report("stream",streaming);
                report("draw+mix",drawCalls);report("present",presentation);
                const auto& stream=app.draw.stream;
                std::printf("last frame %d of %d street vertices, %d shadow vertices\n",
                            stream.submitted,stream.vertices,stream.casters);
                std::printf("%d tiles built, %d frames backlogged, peak %d tiles, %s depth\n",tiles,gaps,maxPending,
                    app.draw.viewDepth.reversed?"float reversed":app.draw.viewDepth.range?"three-band":"standard");
            }
            report("CPU+present",timings);
        }
        if(!cap.photo&&cap.take=="run"&&cap.frames>=cap.fps*5&&g.r.path<40)return 7;
    }else{
        EnableCursor();saveOptions(app.opts,app.game);
    }
    return 0;
}
} // namespace gs

int main(int argc,char** argv){
    using namespace gs;
    Capture cap;cap.parse(argc,argv);
    Bundle files;
    if(!files.open(executablePath(argv[0]))){std::fprintf(stderr,"Missing embedded game data.\n");return 2;}
    if(cap.check){
        Game g;g.restart(cap.seed);
        for(int i=0;i<612;i++)g.step(rehearsal(g));
        printf("Files %i, distance %.3f, position %.1f, %.1f, %.1f\n",files.count(),g.r.path,g.r.p.x,g.r.p.y,g.r.p.z);
        return g.r.path>43&&g.city.origin.z==-1&&files.count()>37?0:4;
    }
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(cap.test?(FLAG_WINDOW_HIDDEN|FLAG_WINDOW_UNFOCUSED|FLAG_WINDOW_ALWAYS_RUN):
                              (FLAG_WINDOW_RESIZABLE|FLAG_WINDOW_ALWAYS_RUN));
    InitWindow(cap.w,cap.h,"Guttersky");
    if(!IsWindowReady())return 3;
    // The desktop work area can constrain the initial client rectangle,
    // even on a hidden window. Set the capture surface after creation.
    if(cap.test&&(GetScreenWidth()!=cap.w||GetScreenHeight()!=cap.h))
        SetWindowSize(cap.w,cap.h);
    SetExitKey(KEY_NULL);
    if(!cap.test)SetWindowMinSize(800,450);
    int rc=run(cap,files);
    CloseWindow();
    return rc;
}
