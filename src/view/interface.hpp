#pragma once
#include "render.hpp"
#include "game/run.hpp"
#include <cstdio>
#include <string>
#include <string_view>

namespace gs {
enum class Screen { Title, Play, Pause, Settings, Help, Credits };
struct Ui {
    Font display{},plain{},mono{};
    float w=1280,h=720,s=1;
    static constexpr Color paper=rgb(0xfff5df),hot=rgb(0xff4b2c),dark=rgb(0x071320),fog=rgb(0xb6d1d4),mint=rgb(0x6cf2dc);
    void init(Bundle& bundle){
        auto load=[&](const char* path,int size){
            auto bytes=bundle.get(path);
            auto font=LoadFontFromMemory(".ttf",bytes.data,bytes.size,size,nullptr,95);
            GenTextureMipmaps(&font.texture);SetTextureFilter(font.texture,TEXTURE_FILTER_TRILINEAR);
            return font;
        };
        display=load("type/BarlowCondensed-ExtraBoldItalic.ttf",168);
        plain=load("type/BarlowCondensed-SemiBold.ttf",72);
        mono=load("type/IBMPlexMono-Medium.ttf",42);
    }
    ~Ui(){
        if(display.texture.id)UnloadFont(display);
        if(plain.texture.id)UnloadFont(plain);
        if(mono.texture.id)UnloadFont(mono);
    }
    void layout(){
        s=std::min(GetScreenHeight()/720.f,GetScreenWidth()/1152.f);
        s=std::max(s,.28f);w=GetScreenWidth()/s;h=GetScreenHeight()/s;
    }
    void box(float x,float y,float ww,float hh,Color color){
        DrawRectangleRec(Rectangle{x*s,y*s,ww*s,hh*s},color);
    }
    void slash(float x,float y,float ww,float hh,float skew,Color color){
        V2 a{(x+skew)*s,y*s},b{(x+ww+skew)*s,y*s},c{(x+ww)*s,(y+hh)*s},d{x*s,(y+hh)*s};
        DrawTriangle(a,d,c,color);DrawTriangle(c,b,a,color);
    }
    float width(Font f,const char* text,float size,float gap=0)const{
        return MeasureTextEx(f,text,size*s,gap*s).x/s;
    }
    void text(Font f,const char *str,float x,float y,float size,Color color,float align=0,float gap=0){
        float dx=x-width(f,str,size,gap)*align;
        DrawTextEx(f,str,{roundf(dx*s),roundf(y*s)},size*s,gap*s,color);
    }
    void digits(const char *str,float x,float y,float size,Color c,float align=0,float gap=0){
        text(mono,str,x,y,size,c,align,gap);
    }
    void marker(float x,float y,float size,Color a){
        for(int i=0;i<3;i++)
            slash(x+(size*.31f)*i,y,size*.206f,size*.74f,size*.225f,i==0?hot:a);
    }
    bool hovered(float x,float y,float ww,float hh){
        auto p=GetMousePosition();return p.x>=x*s&&p.y>=y*s&&p.x<=(x+ww)*s&&p.y<=(y+hh)*s;
    }
    static std::string stamp(double sec){
        char data[32];int t=int(sec*1000+.5);
        snprintf(data,sizeof(data),"%02d:%02d.%03d",t/60000,t/1000%60,t%1000);
        return data;
    }
    void hud(const Game &g,const Options& settings,const Lens& lens,float dt){
        auto &r=g.r;
        float c=w*.5f,mid=h*.5f;
        DrawRectangleGradientV(0,0,int(w*s),int(106*s),alpha(dark,.48f),alpha(dark,0));
        DrawRectangleGradientV(0,int((h-106)*s),int(w*s),int(108*s),alpha(dark,0),alpha(dark,.54f));
        marker(32,35,21,paper);
        text(plain,wardName[g.ward],63,25,31,paper);
        digits(TextFormat("S%05llu    /    %+.3lld",g.city.seed,(long long)(g.city.origin+sector(r.p)).y),64,58,13.8f,fog);
        digits("M/S",103,h-54,14.5f,paper);
        text(display,TextFormat("%02.0f",r.speed()),31,h-92,66,paper);
        for(int i=0;i<20;i++)slash(33+6.4f*i,h-32,4.4f,7,2,i<r.speed()?(r.focus>.02f?mix(i<13?paper:hot,mint,sat(r.focus*1.6f)):i<13?paper:hot):alpha(paper,.21f));
        if((!r.grounded||r.slide||r.reach.left>0)&&r.action!=Action::Float)text(plain,label(r.action),103,h-78,22,r.wall?mint:paper);
        if(r.floating||r.gravity.live||dot(r.up,Y)<.995f){
              const char *tag=r.floating?"LOW G":r.up.y<-.98f?"CEILING":"INDUCTION";
              digits(tag,65,79,14.5f,mint,0,1.1f);
          }
          if(!g.finished||g.signal>0){
            bool finish=g.finished;
            const char* prefix=finish?g.valid?"FIRST CROSSING":"PRACTICE":g.running?"CROSSING  /  01":"FIRST CROSSING";
            digits(prefix,w-32,30,14.5f,finish?mint:paper,1,.8f);
            auto tm=stamp(finish?g.firstTime:g.time);
            text(display,tm.c_str(),w-32,42,42,paper,1);
            if(g.best>0)digits(("PB  "+stamp(g.best)).c_str(),w-33,91,15,fog,1);
        }else digits(TextFormat("%05.0f M",r.path),w-32,34,17,paper,1);
        if(!g.finished){
            V target=offset(-CZ-g.city.origin)+Y*2.82f+Z*7;
            V rel=target-lens.p;
            if(dot(rel,lens.dir)>3.f&&len2(rel)<sq(180.f)){
                auto screen=GetWorldToScreen(target,lens.camera());
                float x=screen.x/s,y=screen.y/s;
                if(x>w*.09f&&x<w*.91f&&y>=76.f&&y<h-80.f){
                    float size=9;
                    box(x-size-1,y-24,2,10,paper);box(x+size-1,y-24,2,10,paper);
                    DrawTriangle({(x-size)*s,(y-11)*s},{x*s,(y-2)*s},{(x+size)*s,(y-11)*s},hot);
                    auto t=TextFormat("%.0f m",len(rel));
                    digits(t,x+1,y-44,15,dark,.5f);
                    digits(t,x,y-45,15,paper,.5f);
                }
            }
        }
        DrawCircleV({c*s,mid*s},3.f*s,alpha(dark,.61f));DrawCircleV({c*s,mid*s},1.7f*s,paper);
        if(g.finished&&g.signal>1.9f){
            slash(c-162,75,324,74,14,alpha(dark,.9f));
            slash(c-162,75,6,74,14,hot);
            digits(g.valid?"CROSSING COMPLETE":"PRACTICE COMPLETE",c+6,80,15,mint,.5f,1);
            text(display,stamp(g.firstTime).c_str(),c+5,95,46,paper,.5f);
        }
        if(settings.debug){
            box(24,104,330,66,alpha(dark,.86f));
            digits(TextFormat("FPS %3d   FRAME %5.2f ms   %s",GetFPS(),dt*1000,label(r.action)),34,112,15,paper);
            digits(TextFormat("XYZ  %.1f  %.1f  %.1f",r.p.x,r.p.y,r.p.z),34,137,15,mint);
        }
        if(g.resetFlash>.01f)box(0,0,w,h,alpha(dark,g.resetFlash*.86f));
    }
    void pointer(V2 xy)const{
        // Draw after every overlay so the menu works with a hidden hardware
        // cursor in a borderless window and with fractional desktop scaling.
        float scale=std::clamp(s,.79f,2.6f);
        auto q=[&](float x,float y){return V2{xy.x+scale*x,xy.y+scale*y};};
        auto blade=[&](float x,float y,float factor,Color c){
            auto at=[&](float a,float b){return q(x+a*factor,y+b*factor);};
            DrawTriangle(at(0,0),at(2,25),at(22,15),c);
            DrawLineEx(at(9,16),at(14,28),5*factor*scale,c);
        };
        blade(-1,-1,1.15f,Color{3,10,21,245});
        blade(.55f,.88f,.95f,paper);
        DrawTriangle(q(3.7f,7.f),q(4.6f,18.7f),q(13.9f,14.3f),hot);
    }
    void fadeSide(){
        DrawRectangleGradientH(0,0,int(w*s*.72f),int(h*s),alpha(dark,.98f),alpha(dark,0));
        DrawRectangleGradientV(0,int(.62f*h*s),int(w*s),int(.39f*h*s),alpha(dark,0),alpha(dark,.76f));
    }
    void menu(Screen mode,int selected,bool started,u64 seed){
        fadeSide();
        bool title=mode==Screen::Title;
        float x=65,base=(h-720)/2;
        if(title){
            marker(x,base+82,27,paper);
            digits("INTAKE   /   09",x+44,base+85,16,paper,0,1.8f);
            text(display,"GUTTERSKY",x-6,base+103,154,hot,0,-1.4f);
            text(display,"GUTTERSKY",x-10,base+97,154,paper,0,-1.4f);
            slash(x+1,base+260,78,5,2,hot);
            digits("FREIGHT LINE     /     03",x+95,base+252,15.4f,paper,0,1.f);
        }else{
            marker(x,base+83,25,paper);digits("GUTTERSKY",x+42,base+85,16,paper,0,1.5f);
            text(display,"PAUSED",x-5,base+108,110,paper);
        }
        const char* items[]={started?"Resume":"Start running","Controls","Settings","Credits","Exit"};
        for(int i=0;i<5;i++){
            float y=base+316+i*52;
            bool focus=i==selected;
            if(focus){
                slash(x-4,y+2,249,47,11,hot);slash(x+250,y+2,5,47,11,paper);
                text(display,">",x+228,y+4,34,dark,1);
            }
            text(plain,items[i],x+21,y+6,31,focus?dark:paper);
        }
        digits(TextFormat("WORLD SEED    %llu",seed),x,h-67,15.5f,fog,0,.9f);
        digits("F2    CHANGE SEED",x,h-44,14,paper,0,.7f);
        digits("F11    FULLSCREEN",w-54,h-44,14,paper,1,.7f);
    }
    void panel(const char* title){
        fadeSide();box(0,0,w,h,alpha(dark,.46f));
        float y=(h-720)*.5f;
        text(display,title,67,y+44,82,paper);
        slash(70,y+140,82,4,2,hot);
        digits("ESC    BACK",71,y+650,17,paper,0,1);
    }
    void controls(const Options& opts){
        panel("Controls");
        float y=(h-720)*.5f+177;
        const char* tags[]={"W A S D","MOUSE","SPACE","C  /  CTRL",opts.autoRun?"PACE":"SHIFT","GRAVITY","DRAFT","R","T","F1  /  F3","F11","ESC"};
        const char* desc[]={"Move at a run. Steer in the air.","Look around. Face along a wall to run across it.",
            "Jump or kick off a wall. Hold to reach for a ledge.","Slide, duck, roll on impact or keep falling to a lower deck.",
            opts.autoRun?"Automatic sprint. Shift is unbound.":"Hold to sprint.","Follow the curve of a gravity rail.","Jump into a running fan current to rise.","Recover on the last safe surface.","Restart the first crossing.","Toggle the display or performance details.","Toggle borderless fullscreen.","Pause and release the mouse."};
        for(int i=0;i<12;i++){
            digits(tags[i],72,y+4,18,i==2||i==3?mint:fog);
            text(plain,desc[i],253,y-3,26,paper);
            y+=37;
        }
    }
    void credits(){
        panel("Credits");
        float y=(h-720)*.5f+189;
        const char* row[]={"ORIGINAL CONCEPT","DIRECTION","ENGINE","TYPE","MUSIC"};
        const char* val[]={"Armaan","Zain","Custom C++  /  raylib","Barlow Condensed  /  IBM Plex Mono","Wakes  /  Windcut  /  Undertow  /  Press  /  Turbine"};
        for(int i=0;i<5;i++){
            digits(row[i],72,y+6,16.5f,mint,0,.5f);
            text(plain,val[i],302,y-5,32,paper);y+=62;
        }
        digits("Original game and media. All rights reserved.",72,y+43,16,fog);
        digits("Typefaces under SIL Open Font License 1.1",72,y+68,15,fog);
    }
    void controlsPanel(const Options &opts,int selected){
        panel("Settings");
        float y=(h-720)*.5f+163;
        const char *names[]={"Look sensitivity","Vertical field of view","Camera motion","Master volume","Music","Effects","Print texture","Graphics","Invert Y","Automatic sprint"};
        for(int i=0;i<10;i++){
            if(selected==i)slash(66,y,527,40,8,hot);
            float vals[]={opts.sensitivity*1000,opts.fov,opts.motion*100,opts.volume*100,opts.music*100,opts.effects*100,opts.ink*100};
            Color tone=i==selected?dark:paper;
            const char* quality[]={"Low","Medium","High"};
            const char* val=i==7?quality[opts.quality]:i==8?(opts.invert?"On":"Off"):i==9?(opts.autoRun?"On":"Off"):TextFormat("%.0f",vals[i]);
            text(plain,names[i],87,y+4,26,tone);
            text(plain,"<",438,y+4,26,tone);text(plain,val,503,y+4,26,tone,.5f);
            text(plain,">",558,y+4,26,tone);
            y+=44;
        }
        digits("Arrows or click to adjust",72,y+8,15,fog);
    }
};
} // namespace gs
