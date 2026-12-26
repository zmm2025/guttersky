#pragma once
#include "rlgl.h"
#include <cstring>

namespace gs {
// Let the hardware keep early depth tests while resolving the small relief
// on distant facades. Scope all non-default GL state to the main view.
struct ViewDepth {
    using Enum=unsigned;
    using SetClip=void(*)(Enum,Enum);
    using SetFunc=void(*)(Enum);
    using SetClear=void(*)(double);
    using SetRange=void(*)(double,double);
    using SetImage=void(*)(Enum,int,int,int,int,int,Enum,Enum,const void*);
    SetClip clip=nullptr;
    SetFunc compare=nullptr;
    SetClear clear=nullptr;
    SetRange range=nullptr;
    SetImage allocate=nullptr;
    bool reversed=false;
    static constexpr Enum lowerLeft=0x8CA1,negativeOneToOne=0x935E,zeroToOne=0x935F;
    static constexpr Enum lessEqual=0x203,greaterEqual=0x206;
    static constexpr Enum texture2D=0x0DE1,depth32f=0x8CAC,depthComponent=0x1902,real=0x1406;

    template<class T>static T proc(const char *s){return reinterpret_cast<T>(rlGetProcAddress(s));}
    static bool hasClipControl(){
        auto get=proc<void(*)(Enum,int*)>("glGetIntegerv");
        if(!get)return false;
        int major=0,minor=0;
        get(0x821B,&major);get(0x821C,&minor);
        if(major>4||(major==4&&minor>=5))return true;
        auto ext=proc<const unsigned char*(*)(Enum,unsigned)>("glGetStringi");
        if(!ext)return false;
        int count=0;
        get(0x821D,&count);
        for(int i=0;i<count;i++){
            auto name=reinterpret_cast<const char*>(ext(0x1F03,i));
            if(name&&std::strcmp(name,"GL_ARB_clip_control")==0)return true;
        }
        return false;
    }
    void init(){
        range=proc<SetRange>("glDepthRange");
        if(!hasClipControl())return;
        clip=proc<SetClip>("glClipControl");
        clear=proc<SetClear>("glClearDepth");
        compare=proc<SetFunc>("glDepthFunc");
        allocate=proc<SetImage>("glTexImage2D");
        reversed=clip&&clear&&compare&&allocate;
    }
    // rlLoadTextureDepth configures nearest sampling but leaves the internal
    // precision to the driver. Specify it before this attachment is used.
    void precision(unsigned id,int width,int height){
        if(!reversed)return;
        rlEnableTexture(id);
        allocate(texture2D,0,depth32f,width,height,0,depthComponent,real,nullptr);
        rlDisableTexture();
    }
    void begin()const{
        if(!reversed)return;
        clip(lowerLeft,zeroToOne);compare(greaterEqual);clear(0.);
    }
    void end()const{
        if(reversed){clip(lowerLeft,negativeOneToOne);compare(lessEqual);clear(1.);}
        else if(range)range(0.,1.);
    }
};
} // namespace gs
