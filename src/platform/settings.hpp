#pragma once
#include "files.hpp"
#include "game/run.hpp"
#include <iomanip>
namespace gs {
inline fs::path settingsPath(){
#ifdef _WIN32
    const wchar_t* path=_wgetenv(L"LOCALAPPDATA");
    if(!path)return {};
    return fs::path(path)/"Guttersky"/"profile";
#else
    if(auto config=std::getenv("XDG_CONFIG_HOME"))return fs::path(config)/"guttersky"/"profile";
    if(auto path=std::getenv("HOME"))return fs::path(path)/".config"/"guttersky"/"profile";
    return {};
#endif
}
inline void adjust(Options &o,int index,int d){
    auto step=[d](float& val,float n,float a=0,float b=1){val=std::clamp(val+n*d,a,b);};
    switch(index){
    case 0:step(o.sensitivity,.005f,.015f,.45f);break;
    case 1:step(o.fov,1,51,105);break;
    case 2:step(o.motion,.05f);break;
    case 3:if(d)o.fullRoll=!o.fullRoll;break;
    case 4:step(o.volume,.05f);break;
    case 5:step(o.music,.05f);break;
    case 6:step(o.effects,.05f);break;
    case 7:step(o.ink,.05f);break;
    case 8:o.quality=std::clamp(o.quality+d,0,2);break;
    case 9:if(d)o.invert=!o.invert;break;
    case 10:if(d)o.autoRun=!o.autoRun;break;
    }
}
inline void loadOptions(Options &opts,Game& game){
    std::ifstream in(settingsPath());
    Options o;u64 seed;double pb;bool previousHints;
    if(in>>o.sensitivity>>o.fov>>o.motion>>o.volume>>o.music>>o.effects>>o.ink>>
            o.quality>>o.invert>>previousHints>>seed>>pb){
        for(int i=0;i<Options::count;i++)adjust(o,i,0);
        bool automatic,hud;
        if(in>>automatic>>hud){o.autoRun=automatic;o.hud=hud;}
        game.restart(seed);
        int course=0;
        if(in>>course&&course==3)game.best=std::clamp(pb,0.,86400.);
        bool full;
        if(in>>full)o.fullRoll=full;
        opts=o;
    }
}
inline void saveOptions(Options o,const Game& g){
    auto path=settingsPath();if(path.empty())return;
    std::error_code e;fs::create_directories(path.parent_path(),e);if(e)return;
    std::ofstream file(path);
    if(file)file<<std::setprecision(9)<<o.sensitivity<<" "<<o.fov<<" "<<o.motion<<" "<<o.volume<<" "<<o.music
        <<" "<<o.effects<<" "<<o.ink<<" "<<o.quality<<" "<<o.invert<<" "<<true<<" "<<g.city.seed<<" "<<g.best<<" "<<o.autoRun<<" "<<o.hud<<" 3 "<<o.fullRoll<<"\n";
}
} // namespace gs
