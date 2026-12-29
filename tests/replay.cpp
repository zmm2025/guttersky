#include "game/practice.hpp"
#include "game/replay.hpp"
#include "view/camera.hpp"
#include "platform/tape.hpp"
#include <cstdio>

using namespace gs;

int audio(){
    ReplayAudio tape;
    tape.live(true);
    auto sample=[](int i){return (i%1000)*.0005f;};
    std::array<float,1600> pcm{};
    for(int k=0;k<1100;k++){
        for(int i=0;i<800;i++){
            pcm[i*2]=sample(k*800+i);
            pcm[i*2+1]=-pcm[i*2];
        }
        tape.process(pcm.data(),800);
    }
    auto head=tape.stamp();
    if(head!=880000)return 1;
    tape.live(false);
    for(int i=0;i<1000;i++)tape.process(pcm.data(),800);
    if(tape.stamp()!=head)return 2;
    for(bool half:{false,true}){
        int mark=809462;
        tape.replay(mark,false,half);
        tape.process(pcm.data(),800);
        for(int k=355;k<800;k++){
            int j=mark+(half?k/2:k);
            float a=half&&k%2?.5f*(sample(j)+sample(j+1)):sample(j);
            if(fabsf(pcm[2*k]-a)>.000001f||fabsf(pcm[2*k+1]+a)>.000001f)return 3;
        }
    }
    tape.replay(805222,false,false);
    tape.process(pcm.data(),800,0.f);
    for(int k=355;k<800;k++)if(pcm[2*k]!=0||pcm[2*k+1]!=0)return 6;
    tape.replay(809462,true,false);
    tape.process(pcm.data(),800);
    if(tape.stamp()!=head||pcm[1598]!=0||pcm[1599]!=0)return 4;
    tape.live(true);
    tape.process(pcm.data(),800);
    if(tape.stamp()!=head+800)return 5;
    return 0;
}

int trail(){
    Game game;
    game.haulTime=SilkRun::begin;
    game.restart(homeSeed);game.depart(10);
    PoseTrack pose;
    Replay reel;
    SilkRun route;
    int rides=0,changes=0,views=0;
    for(int i=0;i<3300;i++){
        auto origin=game.city.origin;
        game.step(route.input(game));game.events.sounds.clear();
        if(origin!=game.city.origin)pose.rebase(Fold::frame(game.city.origin,origin));
        pose.advance(game.r,game.city.near,game.clock);
        reel.remember(game,pose.now,i*tick,u64(i)*400);
        if(i>=1&&origin!=game.city.origin){
            changes++;
            reel.seek(reel.end()-.5);
            auto f=reel.read(tween);
            if(f.origin!=game.city.origin||len(f.runner.p-game.r.p)>.21f||
                len(f.body.pelvis-pose.sample(.5f).pelvis)>.001f||
                f.audio!=u64(i)*400-200)return 1;
        }
        if(i%5==0){
            Chase eye;
            auto lens=eye.view(game.r,game.city.near,1.7778f,74,.8f,tick);
            if(!std::isfinite(len(lens.dir)+len(lens.p))||fabsf(dot(lens.up,lens.dir))>.001f)return 2;
            views+=eye.external;
        }
    }
    if(!changes||!reel.available()||reel.end()!=1440||views<290)return 3;
    Cell cell=game.city.origin;
    auto position=game.r.p;
    auto travel=game.haulTime;
    reel.start();
    for(int i=0;i<=1440;i++){
        auto f=reel.read(tween);
        if(f.audio!=u64(3299-1440+i)*400)return 4;
        if(f.runner.carrier)rides++;
        if(fabs(f.travel-travel+(1440-i)*tick)>.00015)return 5;
        reel.advance(tick);
    }
    if(!reel.paused||rides<260)return 6;
    reel.toggle();reel.half=true;reel.advance(2*tick);
    if(reel.cursor!=1||reel.paused)return 7;
    reel.seek(-100);reel.toggle();reel.advance(.1f);
    if(reel.cursor!=0||game.city.origin!=cell||len(game.r.p-position)>0||game.haulTime!=travel)return 8;
    game.reset(true);reel.remember(game,pose.now,0,9000);
    if(reel.available())return 9;
    printf("Replay across %d changes of origin, %d steps aboard, %d exterior views\n",changes,rides,views);
    return 0;
}

int viewLimits(){
    // Repeat a sprint start at both ends of free look, including a
    // sideways gravity frame and an interpolated replay sample.
    for(float pitch:{-1.555f,1.485f})for(V up:{Y,-Y,X}){
        Runner r;
        r.up=r.floorN=up;
        r.p=up*.001f;r.pitch=pitch;
        Solid ground(-up*.5f,{96,1,96},{cross(-Z,up),up,Z});
        Events events;
        for(int i=0;i<290;i++){
            Runner prev=r;
            Input input{.advance=1};
            input.jump=i==96;
            input.jumpDown=i>=96&&i<130;
            input.duck=i>=190;
            r.tick({&ground,1},{},input,events,tick,up);
            for(float motion:{0.f,1.f}){
                auto pose=tween(prev,r,.5f);
                auto lens=eyes(pose,74,motion);
                if(dot(lens.right(),pose.right())<.81f||dot(lens.dir,pose.forward)<.001f||
                   !std::isfinite(len(lens.p))||fabsf(dot(lens.dir,lens.up))>.0001f)return 1;
            }
        }
    }
    return 0;
}

// The replay can switch lenses at a sub-tick sample. The timeline,
// body, recording and saved play preference stay on the same landing.
int rollReplay(){
    Game g;g.restart(homeSeed,RoofDrop::start());
    Replay tape;PoseTrack pose;
    int start=-1;
    for(int k=0;k<395;k++){
        g.step(RoofDrop{}.input(g));
        g.events.sounds.clear();
        pose.advance(g.r,g.city.near,g.clock);
        tape.remember(g,pose.now,k*tick,k*400);
        if(start<0&&g.r.roll>0)start=k;
    }
    Options opts;
    tape.start();
    if(start<0||tape.rolls.size()!=1||tape.rolls[0]!=start||!tape.fullRoll||!opts.fullRoll)return 1;
    tape.paused=true;
    int over=0;
    for(double k=start-2.5;k<tape.end();k+=.5){
        tape.seek(k);
        auto a=tape.read(tween);
        Lens turn=eyes(a.runner,opts.fov,opts.motion,tape.fullRoll);
        Lens live=eyes(a.runner,opts.fov,opts.motion);
        if(dot(live.up,turn.up)<.999f||dot(live.dir,turn.dir)<.999f||len(live.p-turn.p)>.00001f)return 9;
        tape.fullRoll=false;
        tape.advance(.05f);
        auto b=tape.read(tween);
        Lens upright=eyes(b.runner,opts.fov,opts.motion,tape.fullRoll);
        if(upright.up.y<.61f||!std::isfinite(turn.up.y))return 2;
        if(tape.cursor!=k||a.audio!=b.audio||a.clock!=b.clock||len(a.body.pelvis-b.body.pelvis)>.00001f)return 3;
        if(a.runner.roll>0){
            // In the upright view, keep the swinging toe below the
            // lower edge on this approach. A test against the near
            // plane alone misses a shoe sweeping across the screen.
            float phase=a.runner.rollAge();
            if(phase>.70f&&phase<.94f){
                for(const auto& leg:a.body.legs){
                    V toe=leg.end+leg.along*.176f-leg.normal*.041f-upright.p;
                    float z=dot(toe,upright.dir);
                    float h=z*tanf(.5f*rad*upright.fov);
                    if(z>0&&fabsf(dot(toe,upright.right()))<h*16/9&&dot(toe,upright.up)>-h)return 8;
                }
            }
        }
        over+=turn.up.y<-.75f;
        tape.fullRoll=true;
    }
    if(over<4||!opts.fullRoll)return 4;
    opts.fullRoll=false;
    tape.start(opts);
    if(tape.fullRoll||tape.rolls.size()!=1)return 5;
    opts.fullRoll=true;
    opts.motion=0;
    tape.start(opts);
    if(!tape.rolls.empty())return 6;
    tape.clear();
    tape.start();
    if(!tape.rolls.empty()||tape.available())return 7;
    return 0;
}

int main(){
    int film=trail(),sound=audio(),view=viewLimits(),roll=rollReplay();
    printf("Replay movement %d sound %d view %d roll %d\n",film,sound,view,roll);
    return film||sound||view||roll;
}
