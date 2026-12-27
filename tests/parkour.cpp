#include "game/practice.hpp"
#include <cstdio>
using namespace gs;

// Every move in this suite starts with controls on an actual support.
int main(){
    int errors=0;
    auto check=[&](bool ok,const char* name){
        printf("%-56s %s\n",name,ok?"ok":"FAIL");
        if(!ok)errors++;
    };
    for(bool swing:{false,true}){
        Game g;g.restart(homeSeed);
        RoofRun run;
        Runner& r=g.r;
        r.forward=run.approach(swing);r.pitch=.118f;
        bool planted=false,caught=false,stepped=false,mantled=false,land=false;
        int grips=0,loose=0;
        // A loaded kiosk climb takes just under three seconds from
        // rest. Require a grounded finish within the last few strides.
        for(int i=0;i<(swing?300:372);i++){
            g.step(run.input(g,swing));
            for(auto &sound:g.events.sounds){
                grips+=sound.type==Cue::Grip;
                loose+=sound.type==Cue::Loose;
            }
            g.events.sounds.clear();
            planted|=r.spring>0;caught|=r.grip.active;
            stepped|=r.scramble.active;mantled|=r.reach.high&&r.reach.left>0;
            land|=r.grounded&&r.p.y>(swing?3.4f:4.29f);
        }
        if(swing)check(planted&&caught&&land&&grips==1&&loose==1,"Vault, lamp swing and upper workshop landing");
        else check(stepped&&mantled&&land,"Head-on wall step and two-hand pull over the kiosk");
    }

    auto distance=[](bool edge){
        std::vector<Solid> ground{{{0,-1,15},{40,2,30}}};
        Runner r;Events sounds;
        r.p=Z*(edge?.32f:3.f)+Y*.001f;r.v=-Z*11.9f;
        float start=r.p.z;
        for(int i=0;i<132;i++){
            r.tick(ground,{},Input{.advance=1,.jump=i==0},sounds);
            if(r.p.y<0)return start-r.p.z;
        }
        return 0.f;
    };
    float standard=distance(false),bound=distance(true);
    printf("Jump %.3f m, last stride %.3f m\n",standard,bound);
    check(standard>8&&bound>standard+1.f&&bound<standard+3.6f,"A last-stride push carries farther");

    bool step=true,flat=true,limited=true;
    float maxHead=0,slowest=22;
    for(float h:{1.61f,2.2f,2.82f,3.2f,4.1f,4.8f,8.5f}){
        std::vector<Solid> walls={{{0,-1,0},{19,2,60}},{{0,h*.5f,-6},{11,h,12},Basis{},Kind::Wall}};
        for(int start=23;start<61;start++){
            Runner r;Events ev;
            r.p={0,.001f,7.5f};r.v=-Z*11.9f;
            bool ascent=false;
            float apex=0;
            // Include the slow wall step and the planted roof exit.
            // Stop on the first supported stride, before running off.
            for(int i=0;i<252;i++){
                float eye=r.p.y+r.eye;
                bool pulling=r.reach.left>0;
                r.tick(walls,{},Input{.advance=1,.jump=i==start,.jumpDown=i>=start},ev);
                if(r.reach.left>0&&h==2.2f)maxHead=std::max(maxHead,fabsf(r.p.y+r.eye-eye)/tick);
                if(pulling&&r.reach.left<=0&&h<=2.82f)slowest=std::min(slowest,r.speed());
                ascent|=r.scramble.active;apex=std::max(apex,r.p.y);
                if(h<8&&r.grounded&&r.p.y>h-.12f&&r.p.z<0)break;
            }
            if(h>8)limited&=apex<4.f&&!r.scramble.active;
            else if(h>4.7f)step&=ascent&&r.grounded&&r.p.y>h-.12f&&r.p.z<0;
            else flat&=r.grounded&&r.p.y>h-.12f&&r.p.z<0;
        }
    }
    printf("2.2 m catch, head max %.3f, lower ledge exit min %.3f m/s\n",maxHead,slowest);
    check(flat&&step&&limited,"266 wall approaches, step height bounded");
    check(slowest>6.6f&&maxHead<17.f,"Keep pace while lifting the knees independently");

    bool turn=true,free=true;
    for(int side:{-1,1})for(int start=22;start<=66;start++){
        std::vector<Solid> rail{{{0,-1,0},{40,2,80}},{{side*.671f,2.68f,0},{.145f,5.36f,.145f},Basis{},Kind::Lamp,Overlook}};
        for(bool hold:{false,true}){
            Runner r;Events ev;
            r.p={0,.001f,10};r.v=-Z*11.9f;
            bool released=false;
            for(int i=0;i<134;i++){
                V before=r.p;
                bool was=r.grip.active;
                r.tick(rail,{},Input{.advance=1,.jump=i==start,.jumpDown=i>=start&&hold},ev);
                if(!hold)free&=!r.grip.active;
                if(was&&!r.grip.active)released=side*r.v.x>3.7f;
                turn&=len(before-r.p)<.18f&&clear(r.p+Y*.002f,Y,r.h-.004f,radius-.001f,rail);
            }
            if(hold)turn&=released;
        }
    }
    check(turn&&free,"Lamp pivots work in both directions and require intent");
    return errors!=0;
}
