#include "game/run.hpp"
#include <cstdio>

using namespace gs;
int failed=0;
void expect(bool ok,const char* msg){
    printf("%s  %s\n",ok?"PASS":"FAIL",msg);
    failed+=!ok;
}
int main(){
    const std::vector<Solid> room{
        {{0,-.55f,0},{50,1.1f,50}},
        {{0,8.55f,0},{50,1.1f,50}},
        {{7.5f,4.f,0},{1,12,50}},
        {{-7.5f,4.f,0},{1,12,50}}
    };
    Runner r;r.p={0,.005f,0};r.forward=X;r.pitch=0;
    Events ev;
    r.tick(room,{},Input{.flip=true},ev);
    expect(dot(r.up,-X)>.999f&&dot(r.forward,Y)>.996f,"Bind to right wall");
    expect(dot(r.gravity.view(r.up),Y)>.992f,"View remains continuous on entry");
    for(int i=0;i<100;i++)r.tick(room,{},Input{},ev);
    expect(r.grounded&&fabsf(r.p.x-7)<.005f,"Stand on wall");
    for(int i=0;i<45;i++)r.tick(room,{},Input{.advance=1},ev);
    expect(r.p.y>2.1f&&r.grounded,"Run vertically in new frame");
    r.tick(room,{},Input{.flip=true},ev);
    expect(dot(r.up,-Y)>.99f,"Bind to ceiling");
    for(int i=0;i<170;i++)r.tick(room,{},Input{},ev);
    expect(r.grounded&&fabsf(r.p.y-8.f)<.005f,"Standing upside-down");
    r.tick(room,{},Input{.jump=true},ev);
    expect(r.v.y<-8.f,"Ceiling jump launches down");
    for(int i=0;i<126;i++)r.tick(room,{},Input{},ev);
    expect(r.grounded&&fabsf(r.p.y-8.f)<.005f,"Land back on ceiling");
    r.tick(room,{},Input{.restore=true},ev);
    expect(dot(r.up,Y)>.99f,"Return to natural gravity");
    for(int i=0;i<140;i++)r.tick(room,{},Input{},ev);
    expect(r.grounded&&fabsf(r.p.y)<.005f,"Land after restoration");
    r=Runner{};r.pitch=1.42f;
    r.tick(room,{},Input{.flip=true},ev);
    expect(dot(r.up,-Y)>.999f,"Direct 180-degree bind");
    Rng rand{83713}; bool stable=true;
    for(int i=0;i<19000;i++){
        Input cmd{rand.range(-.8f,.8f),rand.range(-.23f,1.f),rand.range(-.09f,.09f),rand.range(-.075f,.075f)};
        cmd.jump=rand.chance(.018f);cmd.flip=rand.chance(.022f);cmd.restore=rand.chance(.005f);
        if(fabsf(r.p.z)>19.f)r.p.z=0;
        r.tick(room,{},cmd,ev);
        stable&=fabsf(dot(r.up,r.forward))<.001f&&fabsf(len(r.up)-1)<.001f&&len(r.p)<33;
        stable&=clear(r.p,r.up,r.h,radius,room,.02f);
    }
    expect(stable,"Stress rotating contacts in a closed shaft");
    float apex[2]={};
    for(int k=0;k<2;k++){
        r=Runner{};r.p={0,0,0};
        std::vector<Field> fields;
        if(k)fields.push_back({{},8,10,1});
        for(int i=0;i<182;i++){
            r.tick(room,fields,Input{.jump=i==0},ev);
            apex[k]=std::max(r.p.y,apex[k]);
        }
    }
    printf("Jump peaks %.2f m and %.2f m\n",apex[0],apex[1]);
    expect(apex[1]>apex[0]*2,"Low gravity extends the jump");
    return failed>0;
}
