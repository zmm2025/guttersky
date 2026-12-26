#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int failed=0;
void expect(bool ok,const char* msg){
    printf("%s  %s\n",ok?"PASS":"FAIL",msg);
    failed+=!ok;
}
int main(){
    Events ev;
    int total=0,ok=0;
    float largest=0,minCos=1,peak=0;
    for(int id=0;id<Fold::repeat;id++)for(float side:{-1.f,1.f})for(int sign:{1,-1})for(bool walk:{true,false}){
        Game g;g.restart(homeSeed);
        Cell origin={0,0,-id};
        g.city.reset(homeSeed,origin);
        Runner &r=g.r;
        int front=sign;
        float z=sign*(Fold::side(origin,sign,-16.f)-4.87f);
        r.p={40+side*2.f,-13,z};
        g.city.refresh(r.p,true);
        r.up=Fold::normal(origin,r.p);
        auto under=ray(r.p,-Y,6,g.city.near);
        if(!under){total++;continue;}
        r.p=under.point+Y*.001f;
        r.floorN=under.normal;
        r.forward=norm(reject(Z*sign,r.up));
        r.v=norm(reject(Z*sign,r.floorN))*(walk?6.21f:11.9f);
        bool flight=false,landed=false,midair=false;
        V external=g.reference().b*r.up;
        for(int i=0;i<262;i++){
            Input control;
            control.walk=walk;control.advance=1;
            control.jump=i==(walk?53:22);
            Cell c=g.city.origin;
            V was=r.p;
            g.step(control);
            V up=g.reference().b*r.up;
            flight|=!r.grounded;
            if(c.z!=g.city.origin.z&&flight&&!r.grounded)midair=true;
            if(flight&&r.grounded)landed=true;
            minCos=std::min(minCos,dot(external,up));external=up;
            peak=std::max(peak,r.speed());
            largest=std::max(largest,len(Fold::frame(c,g.city.origin).point(r.p)-was));
        }
        bool match=g.city.origin==origin+Cell{side>0?1:0,0,front}&&g.valid&&flight&&midair&&landed&&r.grounded;
        if(!match&&total-ok<4)printf("miss %d dir%d walk%d flight%d mid%d landed%d pos %.2f %.2f %.2f\n",id,sign,walk,flight,midair,landed,r.p.x,r.p.y,r.p.z);
        ok+=match;total++;
    }
    printf("Jumps through street seams %d/%d, largest step %.5f, tilt %.4f degrees, top %.3f\n",ok,total,largest,acosf(minCos)/rad,peak);
    expect(ok==total,"Both directions, walking and sprinting through a full folded district");
    expect(minCos>.9999f&&largest<.17f&&peak<13.f,"No placement discontinuity or unearned velocity at a boundary");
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
