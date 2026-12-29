#pragma once
#include "render.hpp"
#include "game/replay.hpp"
#include <cstdio>
#include <string>
#include <string_view>

namespace gs {
enum class Screen { Title, Play, Pause, Replay, Starts, Settings, Help, Credits };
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
    void pin(const routes::Guide& guide,const Game& game,const Lens& lens){
        auto& path=guide.path;
        if(!path.pin.valid){
            if(guide.busy||guide.missed>0)
                DrawRing({w*s*.5f,h*s*.5f},7*s,8.7f*s,0,guide.busy?238:360,32,guide.busy?paper:alpha(hot,sat(guide.missed*4)));
            return;
        }
        auto frame=guide.local(game);
        V rel=frame.point(path.pin.p)-lens.p;
        auto lift=guide.lift(game);
        auto traffic=routes::approachingTram(game,path,guide.first);
        if(traffic)rel=traffic.point+game.r.up*1.48f-lens.p;
        if(lift)rel=lift.door+game.r.up*1.04f-lens.p;
        // When the next corner is behind the camera, the far destination
        // alone can point the wrong way. Show the next turn at the rim.
        if(path.arrived&&!lift&&!traffic&&!guide.reached&&!guide.busy&&guide.first+1<int(path.steps.size())){
            int next=guide.first+1;
            float ahead=0;
            for(;next+1<int(path.steps.size());next++){
                ahead+=len(path.steps[next].p-path.steps[next-1].p);
                if(ahead>5.83f||path.steps[next].move!=routes::Move::Walk)break;
            }
            V near=frame.point(path.steps[next].p)-game.r.p;
            V dir=norm(reject(near,game.r.up),game.r.forward);
            float facing=dot(dir,game.r.forward);
            if(facing<.172f&&len2(near)>sq(1.81f)){
                float side=gs::sign(dot(dir,lens.right()));
                float cx=w*.5f+side*(w*.5f-39.f),cy=h*.561f;
                for(float k:{4.63f,2.57f})for(int i:{0,1})for(float t:{1.f,-1.f}){
                    float u=cx-side*i*7.712f;
                    DrawLineEx({s*u,s*cy},{s*(u-side*5.647f),s*(cy+7.838f*t)},k*s,
                        alpha(k>3?dark:hot,ease(.172f,-.053f,facing)));
                }
            }
        }
        float d=guide.distance(frame.local(game.r.p));
        float x=dot(rel,lens.right()),y=-dot(rel,lens.up),z=dot(rel,lens.dir);
        float scale=h*.5f/(tanf(.5f*rad*lens.fov)*std::max(.001f,z));
        float left=w*.5f-58,top=h*.5f-91;
        float edge=std::max(fabsf(x)/left,fabsf(y)/top);
        bool off=edge*scale>1||z<0;
        if(off)scale=1/std::max(.001f,edge);
        float cx=w*.5f+x*scale,cy=h*.5f+y*scale;
        bool won=guide.reached>0;
        if(won){cx=w*.5f;cy=h*.5f-47;}
        float size=off?8:10;
        Color ink=won||(lift&&lift.ready)?mint:guide.busy?paper:path.arrived?hot:fog;
        auto stroke=[&](V2 a,V2 b,float width,Color color){
            DrawLineEx({s*(cx+a.x),s*(cy+a.y)},{s*(cx+b.x),s*(cy+b.y)},width*s,color);
        };
        if(off&&!won){
            float factor=std::max(.01f,sqrtf(x*x+y*y));
            V2 u{x/factor,y/factor};
            for(float k:{4.5f,2.5f})for(float side:{1.f,-1.f}){
                V2 a{u.x*8,u.y*8},b{-u.x*4-u.y*side*7,-u.y*4+u.x*side*7};
                stroke(a,b,k,k>3?dark:ink);
            }
        }else{
            for(float k:{4.4f,2.6f})for(float i:{-1.f,1.f})for(float j:{-1.f,1.f})
                stroke({i*size,-16},{0,j*size-16},k,k>3?dark:ink);
            if(!guide.busy)DrawCircleV({cx*s,(cy-16)*s},3.05f*s,ink);
        }
        float py=cy+(off&&!won?14.f:-47.f);
        bool nearby=path.pin.nearby();
        const char *label=won?(nearby?"NEARBY":"HERE"):guide.busy?"...":!path.arrived?"NO LINK":
            TextFormat(nearby?"NEAR  %.0f m":"%.0f m",d);
        switch(guide.cue(frame.local(game.r.p))){
            case routes::Move::Slide:label="SHIFT  SLIDE";break;
            case routes::Move::Vault:label="VAULT";break;
            case routes::Move::Jump:label="SPACE  JUMP";break;
            case routes::Move::Drop:label="RUN OFF EDGE";break;
            case routes::Move::Wind:label="SPACE + W  UPDRAFT";break;
            case routes::Move::Wall:label="WALL RUN";break;
            case routes::Move::Rail:label="SHIFT  RAIL";break;
            case routes::Move::Mantle:label="HOLD SPACE  CLIMB";break;
            case routes::Move::Ascent:label="HOLD SPACE  WALL STEP";break;
            default:break;
        }
        if(traffic&&!won)label="TRAM";
        if(lift&&!won){
            if(lift.ready)label=lift.aboard?"EXIT":"BOARD";
            else if(lift.tram){
                int time=int(ceilf(lift.seconds));
                int count=int(ceilf(lift.seconds/float(Tramway::leg)));
                if(!lift.aboard)label=TextFormat("TRAM  %d s",time);
                else if(count>1)label=TextFormat("%d STOPS  %d s",count,time);
                else label=TextFormat("NEXT STOP  %d s",time);
            }
            else if(lift.cable)label=TextFormat(lift.aboard?"CROSSING  %d s":"SIPHON  %d s",int(ceilf(lift.seconds)));
            else if(lift.aboard)label=lift.leaving?"DESCENDING":"ASCENDING";
            else label=TextFormat("LIFT  %d s",int(ceilf(lift.seconds)));
        }
        float span=width(mono,label,15,0);
        float u=std::clamp(cx,span*.5f+13,w-span*.5f-13);
        slash(u-.5f*span-7,py-2,span+11,20,3,alpha(dark,.81f));
        digits(label,u,py,15,won||(lift&&lift.ready)?mint:paper,.5f);
    }
    void hud(const Game &g,const Options& settings,const Lens& lens,float dt){
        auto &r=g.r;
        float c=w*.5f,mid=h*.5f;
        DrawRectangleGradientV(0,0,int(w*s),int(106*s),alpha(dark,.48f),alpha(dark,0));
        marker(32,35,21,paper);
        const char* place=g.city.location(r.p);
        text(plain,place?place:wardName[g.ward],63,25,31,paper);
        digits(TextFormat("S%05llu    /    %+.2lld  %+.2lld",g.city.seed,(long long)g.city.origin.x,(long long)-g.city.origin.z),64,58,13.8f,fog);
        if(r.floating)digits("LOW G",65,79,14.5f,mint,0,1.1f);
        if(g.trial&&(!g.finished||g.signal>0)){
            bool finish=g.finished;
            const char* prefix=finish?g.valid?"WATER TOWER":"PRACTICE":g.running?"WATER TOWER":"WATER TOWER";
            digits(prefix,w-32,30,14.5f,finish?mint:paper,1,.8f);
            auto tm=stamp(finish?g.firstTime:g.time);
            text(display,tm.c_str(),w-32,42,42,paper,1);
            if(g.best>0)digits(("PB  "+stamp(g.best)).c_str(),w-33,91,15,fog,1);
        }
        if(g.trial&&!g.finished){
            V target=g.finish();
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
    static float menuTop(bool replay){return replay?258.f:316.f;}
    static constexpr float pad=46;
    float barY()const{return h-75;}
    float playX()const{return pad+27;}
    float barStart()const{return pad+64;}
    float barEnd()const{return w-pad-178;}
    float rateX()const{return w-pad-142;}
    float cameraX()const{return w-pad-78;}
    float rollX()const{return w-pad-249;}
    bool onRoll(){return hovered(rollX()-99,barY()+30,198,32);}
    bool onTime(){return hovered(barStart()-7,barY()-23,barEnd()-barStart()+14,46);}
    bool onButton(float x){return hovered(x-23,barY()-21,49,42);}
    void timeline(const Replay& run,bool first,bool orbit){
        float y=barY(),a=barStart(),b=barEnd(),x=playX();
        float t=lerp(a,b,float(run.cursor/run.end()));
        DrawRectangleGradientV(0,int((y-106)*s),int(w*s),int(182*s),alpha(dark,0),alpha(dark,.94f));
        slash(pad-5,y-27,w-2*pad-3,55,12,alpha(dark,.91f));
        marker(pad+10,y-56,19,paper);
        digits("REPLAY",pad+41,y-57,16,paper,0,1.7f);
        digits(stamp(run.cursor*tick).c_str(),b-12,y-57,16,paper,1,.4f);
        digits("/",b-3,y-57,16,fog);
        digits(stamp(run.end()*tick).c_str(),b+14,y-57,16,fog,0,.4f);
        auto button=[&](float p){return onButton(p)?hot:paper;};
        if(run.paused)
            DrawTriangle({(x-6)*s,(y-10)*s},{(x-6)*s,(y+10)*s},{(x+9)*s,y*s},button(x));
        else for(float i:{-6.f,2.f})box(x+i,y-9,4,18,button(x));
        for(float u=120;u<run.end();u+=120)box(lerp(a,b,float(u/run.end())),y-9,1,18,alpha(fog,.62f));
        box(a,y-1.6f,b-a,3.2f,alpha(fog,.44f));
        box(a,y-2,t-a,4,hot);
        if(first)for(int frame:run.rolls){
            float contact=lerp(a,b,float(frame/run.end()));
            box(contact-1.5f,y-11,3,22,mint);
        }
        slash(t-5,y-9,7,18,4,onTime()?mint:paper);
        digits(run.half?"0.5x":"1x",rateX(),y-10,18,button(rateX()),.5f);
        text(plain,first?"Eyes":"Chase",cameraX(),y-14,24,button(cameraX()),.5f);
        digits("SPACE   PLAY / PAUSE       ARROWS   SEEK       TAB   VIEW",pad+7,y+39,14,fog);
        if(!first)digits(orbit?"R   RECENTER":"DRAG   ORBIT",w-pad-161,y+39,14,fog,1);
        else if(!run.rolls.empty()){
            bool hover=onRoll();
            Color ink=hover?dark:mint;
            slash(rollX()-96,y+32,192,28,6,hover?mint:alpha(dark,.89f));
            slash(rollX()-87,y+35,25,22,4,ink);
            digits("C",rollX()-72,y+37,16,hover?mint:dark,.5f);
            digits(run.fullRoll?"A / FULL ROLL":"B / STEADY ROLL",rollX()+15,y+38,15,ink,.5f);
        }
        digits("ESC   BACK",w-pad-19,y+39,14,paper,1);
    }
    void menu(Screen mode,int selected,bool started,u64 seed,bool replay){
        fadeSide();
        bool title=mode==Screen::Title;
        float x=65,base=(h-720)/2;
        if(title){
            marker(x,base+82,27,paper);
            digits("INTAKE   /   09",x+44,base+85,16,paper,0,1.8f);
            text(display,"GUTTERSKY",x-6,base+103,154,hot,0,-1.4f);
            text(display,"GUTTERSKY",x-10,base+97,154,paper,0,-1.4f);
            slash(x+1,base+260,78,5,2,hot);
            digits("HEAT EXCHANGE   /   06",x+95,base+252,15.4f,paper,0,1.f);
        }else{
            marker(x,base+83,25,paper);digits("GUTTERSKY",x+42,base+85,16,paper,0,1.5f);
            text(display,"PAUSED",x-5,base+108,110,paper);
        }
        const char* items[]={started?"Resume":"Start running",started?"Destinations":"Starting points","Controls","Settings","Credits","Exit"};
        for(int i=0;i<(replay?7:6);i++){
            float y=base+menuTop(replay)+i*52;
            const char* name=replay&&i==1?"Watch replay":items[i-int(replay&&i>1)];
            bool focus=i==selected;
            if(focus){
                slash(x-4,y+2,249,47,11,hot);slash(x+250,y+2,5,47,11,paper);
                text(display,">",x+228,y+4,34,dark,1);
            }
            text(plain,name,x+21,y+6,31,focus?dark:paper);
        }
        digits(TextFormat("WORLD SEED    %llu",seed),x,h-67,15.5f,fog,0,.9f);
        digits("F2    CHANGE SEED",x,h-44,14,paper,0,.7f);
        digits("F11    FULLSCREEN",w-54,h-44,14,paper,1,.7f);
    }
    bool startButton(){
        return hovered(w-292,h-105,236,62);
    }
    bool routeButton(){
        return hovered(w-518,h-105,220,62);
    }
    // Keep full-size pointer targets as the timetable grows.
    static constexpr int pages=(stopCount+12)/13;
    static constexpr int rows=(stopCount+pages-1)/pages;
    static constexpr float stopSpace=425.f/rows;
    static int firstStop(int selected){return selected/rows*rows;}
    static int pageTurn(int selected,int direction){
        int next=imod(selected/rows+direction,pages);
        return std::min(next*rows+selected%rows,stopCount-1);
    }
    float stopTop(int row)const{return (h-720)*.5f+146+row*stopSpace;}
    bool stopRow(int i,int selected){
        int row=i-firstStop(selected);
        return row>=0&&row<rows&&hovered(59,stopTop(row),335,stopSpace);
    }
    float pageX(int step)const{return step<0?70.f:326.f;}
    bool pageHover(int step){return hovered(pageX(step)-4,stopTop(rows)+5,57,42);}
    void starts(int selected,int shown,bool active,u64 seed){
        float top=(h-720)*.5f;
        float left=70,edge=left+298;
        box(0,0,edge,h,alpha(dark,.85f));
        DrawRectangleGradientH(int(edge*s),0,int(375*s),int(h*s),alpha(dark,.85f),alpha(dark,0));
        DrawRectangleGradientV(0,int((h-226)*s),int(w*s),int(227*s),alpha(dark,0),alpha(dark,.9f));
        marker(left,top+44,22,paper);
        digits(TextFormat("GUTTERSKY   /   S%05llu",seed),left+33,top+44,14,paper,0,1.1f);
        text(display,active?"Destinations":"Starting points",left-4,top+66,68,paper,0,-.6f);
        int first=firstStop(selected),end=std::min(first+rows,stopCount);
        float mid=.5f*stopSpace;
        box(left+9,stopTop(0)+mid,3,stopSpace*(end-first-1),alpha(fog,.55f));
        for(int i=first;i<end;i++){
            float y=stopTop(i-first);
            bool pick=i==selected;
            if(!pick&&stopRow(i,selected))slash(left+38,y+1,277,stopSpace-3,8,alpha(paper,.19f));
            DrawCircleV({s*(left+10.5f),s*(y+mid)},(pick?10.f:6.5f)*s,pick?hot:paper);
            DrawCircleV({s*(left+10.5f),s*(y+mid)},(pick?4.5f:3.f)*s,dark);
            if(pick){
                box(left+19,y+mid-2,29,4,hot);
                slash(left+38,y+1,277,stopSpace-3,8,hot);
                slash(left+321,y+1,5,stopSpace-3,8,paper);
            }
            digits(TextFormat("%02d",i+1),left+61,y+mid-7,14,pick?dark:fog);
            text(plain,stops[i].title(seed),left+99,y+mid-14,25,pick?dark:paper);
        }
        float switchY=stopTop(rows)+10;
        for(int step:{-1,1}){
            float x=pageX(step);
            Color ink=pageHover(step)?hot:paper;
            slash(x,switchY,45,32,6,alpha(ink,.16f));
            text(display,step<0?"<":">",x+17,switchY-1,30,ink);
        }
        digits(TextFormat("PAGE  %02d / %02d",selected/rows+1,pages),left+93,switchY+8,15,paper,0,.7f);
        digits("ESC   BACK",left,h-82,16,hovered(45,h-104,174,62)?hot:paper,0,.8f);
        const auto &place=stops[shown];
        float right=w-62;
        if(active){
            Color fill=routeButton()?paper:mint;
            slash(right-452,h-100,214,53,12,fill);
            text(display,"Set route",right-422,h-94,34,dark);
            digits("M",right-267,h-80,16,dark,1,.6f);
            digits("START HERE RESETS THE RUN",right,h-35,12,paper,1,.5f);
        }
        text(plain,place.note,right,h-152,27,paper,1);
        Color fill=startButton()?paper:hot;
        slash(right-222,h-100,214,53,12,fill);
        text(display,"Start here",right-196,h-94,34,dark);
        digits("ENTER",right-26,h-80,15,dark,1,.6f);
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
        float y=(h-720)*.5f+166;
        struct Binding {const char *key,*action;};
        const Binding bindings[]={
            {"W A S D",opts.autoRun?"Move. Sprint automatically.":"Move. Hold Ctrl to sprint."},
            {"MOUSE","Look around. Turn along a wall to run across it."},
            {"MIDDLE CLICK","Mark a destination. Hold to clear the route."},
            {"SPACE","Jump or kick off. Push off at the edge for more distance."},
            {"HOLD SPACE","Catch a ledge or spring off a low rail."},
            {"SWING","Hold Space beside a post or bar. Aim and let go."},
            {"WALL STEP","Jump straight at a wall at speed. Hold Space to pull up."},
            {"SHIFT","Duck, slide, roll on landing or drop past a ledge."},
            {"HANDRAIL","Hold Shift along a downhill rail. Space jumps off."},
            {"GRAVITY","Follows the ground as the world curves. Jump in a fan draft to rise."},
            {"R  /  T","Recover on safe ground or return to the starting roof."},
            {"F1  /  F3","Toggle the display or performance details."},
            {"F4","Start or leave the water tower time trial."},
            {"F11","Toggle borderless fullscreen."},
            {"ESC","Pause, watch a replay or change settings."}
        };
        for(auto [key,action]:bindings){
            digits(key,72,y+4,18,y<(h-720)*.5f+361?mint:fog);
            text(plain,action,253,y-3,26,paper);
            y+=31;
        }
    }
    void credits(){
        panel("Credits");
        float y=(h-720)*.5f+181;
        const char* row[]={"ORIGINAL CONCEPT","DIRECTION","ENGINE","TYPE"};
        const char* val[]={"Armaan","Zain","Custom C++  /  raylib","Barlow Condensed  /  IBM Plex Mono"};
        for(int i=0;i<4;i++){
            digits(row[i],72,y+6,16.5f,mint,0,.5f);
            text(plain,val[i],302,y-5,32,paper);y+=53;
        }
        digits("MUSIC",72,y+5,16.5f,mint,0,.5f);
        for(auto titles:{"Wakes  /  Windcut  /  Undertow  /  Press  /  Turbine  /  Silt  /  Selene",
                         "Letters  /  Tide  /  Brine  /  Bias  /  Orangerie  /  Millrace",
                         "Redcast  /  Cardamom  /  Phosphor  /  Petrel  /  Keel  /  Lockkeeper"}){
            text(plain,titles,302,y-4,27,paper);y+=33;
        }
        digits("Original game and media. All rights reserved.",72,y+43,16,fog);
        digits("Typefaces under SIL Open Font License 1.1",72,y+68,15,fog);
        digits("Runner anatomy adapted from Blender Studio Human Base Meshes (CC0)",72,y+93,15,fog);
    }
    static constexpr int settingTop=163,settingStep=40;
    void controlsPanel(const Options &opts,int selected){
        panel("Settings");
        float y=(h-720)*.5f+settingTop;
        static constexpr const char* names[]={"Look sensitivity","Vertical field of view","Camera motion",
            "Roll camera","Master volume","Music","Effects","Print texture","Graphics","Invert Y","Automatic sprint"};
        static_assert(std::size(names)==Options::count);
        const float vals[]={opts.sensitivity*1000,opts.fov,opts.motion*100,0,opts.volume*100,opts.music*100,
                            opts.effects*100,opts.ink*100};
        const char* quality[]={"Low","Medium","High"};
        for(int i=0;i<Options::count;i++){
            if(selected==i)slash(66,y,527,settingStep-3,8,hot);
            Color tone=i==selected?dark:paper;
            const char* val=i==3?(opts.fullRoll?"Full":"Steady"):i==8?quality[opts.quality]:
                i==9?(opts.invert?"On":"Off"):i==10?(opts.autoRun?"On":"Off"):TextFormat("%.0f",vals[i]);
            text(plain,names[i],87,y+3,26,tone);
            text(plain,"<",435,y+3,26,tone);text(plain,val,503,y+3,26,tone,.5f);
            text(plain,">",562,y+3,26,tone);
            y+=settingStep;
        }
        const char* help=selected==3?(opts.motion<=0?"Camera motion at zero keeps the view upright.":
            opts.fullRoll?"Follow the shoulder through a full turn.":"Dip and bank while keeping the horizon upright."):
            "Arrows or click to adjust";
        digits(help,72,y+8,15,fog);
    }
};
} // namespace gs
