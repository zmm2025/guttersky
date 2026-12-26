#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int failed=0;
void expect(bool ok,const char* msg){
    printf("%s  %s\n",ok?"PASS":"FAIL",msg);
    failed+=!ok;
}
int main(){
    int turns=0,done=0,ceiling=0,drop=0;
    float minAxis=1.f,peakPace=0,miss=0;
    Events ev;
    for(float length:{52.f,60.f,68.f})for(float spin:{-tau,tau}){
        Braid guide{{0,0,0},-Z,length,0,4.75f,2.95f,spin,121};
        auto track=Road::helix(guide);
        std::vector<Solid> surface;
        surface.emplace_back(V{0,-1,6.f},V{12,2,12});
        surface.emplace_back(V{0,-1,-length-6.f},V{12,2,12});
        track.pieces({},110.f,[&](Solid s){surface.push_back(s);});
        for(int d:{1,-1})for(bool slow:{false,true})for(bool hop:{false,true})for(float lane:{-1.8f,0.f,1.8f}){
            ++turns;
            Runner r;
            r.p={lane,.002f,d>0?4.f:-length-4.f};
            r.forward=-Z*float(d);
            bool inverted=false,airborne=false,unexpected=false,jumped=false;
            V sample{1.e5f,0,0};
            std::vector<Solid> local;
            for(int step=0;step<1680;step++){
                if(len2(sample-r.p)>sq(1.5f)){
                    sample=r.p;local.clear();
                    for(auto &s:surface)if(s.near(sample,5.5f))local.push_back(s);
                }
                V u=r.up;
                float m=guide.closest(r.p);
                bool jump=hop&&!jumped&&r.up.y<-.92f;
                Input in{.advance=1,.jump=jump,.walk=slow};
                jumped|=jump;
                r.tick(local,{},in,ev,tick,std::span(&guide,1));
                if(r.up.y<-.985f)inverted=true;
                if(r.up.y<-.7f&&!r.grounded&&jumped)airborne=true;
                if(!r.grounded&&!jumped)unexpected=true;
                minAxis=std::min(minAxis,dot(u,r.up));
                peakPace=std::max(peakPace,r.speed());
                if(r.gravity.live&&!hop)miss=std::max(miss,fabsf(dot(r.p-guide.section(m).p,r.up)));
                if(d>0?r.p.z<-length-1:r.p.z>1)break;
                if(r.p.y< -2.f)break;
            }
            bool ok=(d>0?r.p.z<-length-1:r.p.z>1)&&r.up.y>.999f&&inverted&&r.grounded;
            if(!ok&&turns-done<7)printf("len %.0f d%d slow%d hop%d x%.1f p%.2f %.2f %.2f up%.2f g%d v%.2f\n",length,d,slow,hop,lane,r.p.x,r.p.y,r.p.z,r.up.y,r.grounded,r.speed());
            done+=ok;ceiling+=inverted&&(!hop||airborne);drop+=unexpected;
        }
    }
    printf("exits %d/%d  inverted %d  drop %d  worst step %.3f deg  top %.3f  normal error %.3f\n",done,turns,ceiling,drop,acosf(minAxis)/rad,peakPace,miss);
    expect(done==turns&&ceiling==turns,"Full turns in both directions including inverted jumps");
    expect(drop==0&&minAxis>.999f&&peakPace<13,"Continuous support, orientation and speed");
    Runner r;r.p={0,.001f,0};
    std::vector<Solid> pad{{{0,-.4f,0},{8,.8f,8}}};
    std::vector<Field> air{{{},2.6f,44,0}};
    for(int i=0;i<120;i++)r.tick(pad,air,{},ev);
    expect(r.grounded&&r.v.y<.01f,"You can walk across a fan without being flung upwards");
    r.tick(pad,air,Input{.jump=true},ev);
    expect(r.v.y>9.f&&r.v.y<9.6f,"Draft begins at a normal takeoff speed");
    for(int i=0;i<329;i++)r.tick(pad,air,{},ev);
    expect(r.p.y>43&&r.v.y<19.f,"Air stream can lift a runner to the upper ward");
    air[0].type=1;r=Runner{};r.p=zero;
    for(int i=0;i<94;i++)r.tick(pad,air,Input{.jump=i==0},ev);
    expect(r.floating&&r.p.y>3.5f,"Reduced gravity in a field");
    return failed;
}
