#include "game/run.hpp"
#include <cstdio>
#include <ctime>
#include <set>

using namespace gs;
namespace {
int fails=0;
void expect(bool ok,const char* title){
    printf("%s  %s\n",ok?"PASS":"FAIL",title);
    if(!ok)fails++;
}
u64 fingerprint(const Chunk &c){
    u64 code=4657353;
    auto put=[&](float f){code=hash64(code^std::bit_cast<u32>(f));};
    for(auto &p:c.shapes){
        for(auto v:{p.c,p.r,p.b.x,p.b.y,p.b.z}){put(v.x);put(v.y);put(v.z);}
        put(float(p.key));put(float(p.kind));
    }
    for(auto &r:c.roads){
        put(r.half);put(r.thick);
        for(auto &q:r.points){put(q.p.x);put(q.p.y);put(q.p.z);put(q.b.y.z);}
    }
    for(auto &f:c.fields){put(f.at.x);put(f.at.z);put(f.radius);}
    return code;
}
}
int main(){
    bool stable=true,axes=true,valid=true,seeded=true;
    std::set<u64> unique;
    int count=0,built=0;
    for(int i=1;i<=4096;i++){
        Cell a{17*i-50,0,i%77-49};
        if(i>3800)a.z+=3000000000LL;
        Chunk c=Fabric(a,homeSeed).make();
        auto fp=fingerprint(c);
        stable&=fp==fingerprint(Fabric(a,homeSeed).make());
        // Open water and shared bridge sections can legitimately repeat.
        // Test the structures themselves, without including the address in the fingerprint.
        if(!Catchment::cut(a,homeSeed)){
            seeded&=fp!=fingerprint(Fabric(a,homeSeed+1).make());
            unique.insert(fp);
            built++;
        }
        for(auto &v:c.shapes){
            if(v.form==Solid::Form::Face){
                V area=cross(v.b.y-v.b.x,v.b.z-v.b.x);
                valid&=len2(area)>1.e-11f;
                for(V edge:{v.b.x,v.b.y,v.b.z}){
                    V excess=abs3(edge)-v.bound;
                    valid&=std::max({excess.x,excess.y,excess.z})<.00001f;
                }
            }else{
                axes&=fabsf(dot(cross(v.b.x,v.b.y),v.b.z)-1)<.0001f;
                valid&=v.r.x>.001f&&v.r.y>.001f&&v.r.z>.001f;
            }
            valid&=len(v.c)<335;
            count++;
        }
    }
    expect(stable,"The same address reconstructs identically");
    expect(seeded,"A seed change varies the block");
    printf("%d built lots and %d open spans\n",built,4096-built);
    expect(built>3100&&built<4020,"The river cuts through inhabited districts");
    expect(int(unique.size())==built,"All occupied lots in a 4096-address sweep are distinct");
    expect(axes&&valid,"Orthonormal solids, nondegenerate faces and finite coordinates");
    printf("Examined %d colliders\n",count);
    City city;
    bool okay=true;
    size_t peak=0;
    for(int i=0;i<500;i++){
        city.origin={17*i,0,-60*i};
        city.refresh({12.f,0,1.f},true);
        peak=std::max(peak,city.near.size());
        okay&=city.chunks.size()<500&&city.near.size()<1024;
    }
    printf("Peak nearby collision candidates %zu (including triangles)\n",peak);
    expect(okay,"Bounded active neighbourhood across 500 teleports");

    std::vector<Field> fields;
    Events effects;
    Runner r;
    std::vector<Solid> bank{{{0,-.6f,0},{30.f,1.2f,240.f},Basis{}.turn(Z,.21f)}};
    r.p={0,1,10};r.grounded=false;
    for(int j=0;j<300;j++)r.tick(bank,fields,Input{.advance=1},effects);
    expect(r.grounded&&r.speed()>10.f&&fabsf(dot(r.floorN,X))>.2f,"Contact on banked concrete");
    float y=r.p.y;
    r.tick(bank,fields,Input{.advance=1,.jump=true},effects);
    expect(!r.grounded&&r.p.y>y+.05f,"Jump from bank");
    r=Runner{};r.p={0,.08f,2};
    std::vector<Solid> shortFloor{{{0,-.5f,5},{6,1,10}}};
    for(int i=0;i<53;i++)r.tick(shortFloor,fields,Input{.advance=1},effects);
    r.tick(shortFloor,fields,Input{.advance=1,.jump=true},effects);
    expect(r.v.y>7,"Coyote jump after leaving the lip");
    r=Runner{};r.grounded=false;r.p={0,.4f,0};r.v=-Y*9;r.coyote=0;r.jumpAge=.4f;
    for(int i=0;i<11;i++)r.tick(shortFloor,fields,Input{.jump=i==0},effects);
    expect(r.v.y>6,"Buffered jump triggers after landing");
    // Hold duck until directly below a low obstruction, then release.
    std::vector<Solid> tunnel{{{0,-.5f,0},{10,1,100}},{{0,1.5f,0},{8,.85f,6}}};
    r=Runner{};r.p={0,.01f,1};r.h=crouched;
    for(int i=0;i<60;i++)r.tick(tunnel,fields,Input{},effects);
    expect(r.h<1.09f&&r.grounded,"No standing up inside a gate");
    for(int i=0;i<180;i++)r.tick(tunnel,fields,Input{.advance=1},effects);
    expect(r.h>1.79f&&r.grounded,"Stand after clearing gate");
    std::vector<Solid> inclined{{{-1.19f,1.5f,0},{1,8,100},Basis{}.turn(Z,.135f),Kind::Wall}};
    r=Runner{};r.p={-.24f,1,2};r.v=-Z*12;r.grounded=false;r.coyote=0;
    int wallTicks=0;
    for(int i=0;i<83;i++){
        r.tick(inclined,fields,Input{.advance=1},effects);
        wallTicks+=r.wall;
    }
    expect(wallTicks>=70&&fabsf(r.wallN.y)>.1f,"Wall run follows a leaning face");
    r.tick(inclined,fields,Input{.advance=1,.jump=true},effects);
    expect(r.v.x>3.f&&r.v.y>7.f,"Kick away from leaning wall");
    int crossings=0;
    for(int test=0;test<150;test++){
        Game game;game.restart(homeSeed+test);
        for(int i=0;i<612;i++)game.step(rehearsal(game));
        if(game.city.origin==-CZ&&game.valid&&game.r.p.y> -1.12f&&game.r.p.z<32.f&&game.r.speed()>10.f)crossings++;
        else if(test<30)printf("miss %d  result %g valid %d  %.2f %.2f %.2f   %s\n",test,game.firstTime,game.valid,game.r.p.x,game.r.p.y,game.r.p.z,label(game.r.action));
    }
    printf("%d/150 opening runs\n",crossings);
    expect(crossings==150,"First crossing over 150 seeds");
    return fails!=0;
}
