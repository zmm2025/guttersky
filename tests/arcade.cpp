#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

struct Circuit {
    Cell base=-CZ;
    int corner=1,air=0;
    float pace=30,fast=0;
    bool run(Game& game,std::span<const V> goals,float early=2.33f){
        Runner& r=game.r;
        r=Runner{};corner=1;air=0;pace=30;fast=0;
        game.city.origin=base;
        r.p=goals[0]+Y*.002f;r.forward=norm(reject(goals[1]-goals[0],Y));
        game.city.refresh(r.p,true);
        FlightPace check;
        ArcadeRun run;
        for(int j=0;j<int(goals.size())*720;j++){
            Input in=run.follow(game,base,goals,early);
            corner=run.corner;
            if(run.done)return true;
            game.step(in);
            game.events.sounds.clear();
            if(j>98){
                measurePace(pace,j*tick,r.speed());
                if(!check.holds(r,j*tick,11.79f))return false;
                fast=std::max(fast,r.speed());
                air+=!r.grounded;
                if(r.speed()<.47f||r.p.y<-28.f)return false;
            }
        }
        return false;
    }
};
int main(){
    Game g;g.restart(homeSeed);auto& r=g.r;
    int failures=0,passed=0;Circuit c;
    auto run=[&](const char* name,std::span<const V> path){
        for(float ahead:{2.19f,2.41f,2.65f}){
            bool arrive=c.run(g,path,ahead);
            V p=Fold::frame(c.base,g.city.origin).point(r.p);
            bool good=arrive&&fabsf(p.y-path.back().y)<.13f&&c.fast<12.01f&&c.air==0;
            if(good){passed++;continue;}
            printf("%s %.2f  turn%d  at %.3f %.3f %.3f v%.3f..%.3f air%d %s\n",name,ahead,c.corner,p.x,p.y,p.z,c.pace,c.fast,c.air,good?"ok":"FAIL");failures+=!good;
        }
    };
    constexpr float y=Exchange::street;
    run("west",std::span{ArcadeRun::dyeWorks}.subspan(1));
    V dry[]={ {16.34f,y,17.61f},{-16.4f,41.54f,17.61f} };
    run("dry",dry);
    V east[]={ {19.49f,2.27f,24.12f},{19.49f,16.64f,-23.96f}};
    run("east",east);
    V over[]={ {19.49f,16.64f,-4.86f},{19.49f,y,31.26f}};
    run("upper",over);
    V through[]={ {-17.36f,7.82f,4.96f},{-12.32f,7.82f,4.96f},{-7.42f,7.82f,3.765f},{3.24f,7.82f,-2.52f},{9.02f,7.82f,-4.38f},{16.97f,7.82f,-4.38f}};
    run("cross",through);
    g.city.origin=-CZ;
    auto &ch=g.city.get(-CZ);
    g.city.refresh({0,5,0},true);
    auto weather=[&](V point,bool inside){
        float cover=g.city.cover(point);
        if(inside?cover<.98f:cover>.012f){
            printf("unexpected cover %.3f at %.2f %.2f %.2f\n",cover,point.x,point.y,point.z);
            failures++;
        }
    };
    weather({0,14.31f,4},true);
    weather({-17.36f,10,-3},true);
    weather({17.36f,15,11},true);
    weather({11,30.34f,10},true);
    weather({11,31.86f,10},false);
    weather({0,2,35.11f},false);
    weather({0,8,-34.13f},false);
    g.city.origin={};g.city.refresh({0,5,-37.5f},true);
    weather({0,14.31f,-76},true);
    weather({0,14.31f,-44.89f},false);
    g.city.origin=-CZ;
    printf("inside %zu solids, %zu sites, %zu bridges\n",ch.shapes.size(),ch.sites.size(),ch.roads.size());
    if(ch.lifts.empty())return 2;
    auto lift=ch.lifts[0];
    r=Runner{};r.p=lift.foot+Y*.001f;g.haulTime=0;
    g.city.refresh(r.p,true);
    int lost=0,blocked=0;float error=0;
    for(int i=0;i<2.01*lift.leg()/tick;i++){
        g.step({});
        error=std::max(error,len(r.p-lift.at(g.haulTime)));
        if(r.carrier!=lift.id)lost++;
        if(!clear(r.p+.004f*Y,Y,height,radius,g.city.near))blocked++;
    }
    printf("hoist drift %.4fm, lost %d blocked %d\n",error,lost,blocked);
    for(float t:{0.f,5.f,12.f}){
        g.haulTime=t;g.restart(homeSeed);
        bool sent=false;float room=0;
        for(int i=0;i<int((3*Borough::worker(-CZ,g.city.seed).tempo+7.f)/tick)&&!sent;i++){
            g.step(freightRun(g));g.events.sounds.clear();
            if(g.r.carrier)room=std::max(room,g.chamber);
            sent=delivered(g);
        }
        printf("dispatch %.0f delivered %d resonance %.3f at %.3f %.3f %.3f\n",t,int(sent),room,r.p.x,r.p.y,r.p.z);
        failures+=!sent||room<.855f;
    }
    c.base={};
    run("press",ArcadeRun::printWorks);
    V back[]={{18.435f,31.82f,8.374f},{7.72f,31.82f,8.374f},{7.72f,15.87f,-22.85f},
               {-32.854f,3.9675f,-22.85f},{-32.854f,0,-11.11f}};
    run("stairs down",back);
    V fire[]={{-9.614f,4.32f,5.221f},{-20.138f,7.935f,4.729f},{-20.138f,7.935f,-4.028f},
         {4.806f,15.87f,-4.028f},{4.806f,15.87f,-19.726f},{7.72f,15.87f,-19.726f},
         {7.72f,31.82f,8.374f},{18.435f,31.82f,8.374f}};
    run("side",fire);
    V traverse[]={{-23.726f,7.935f,-4.028f},{4.816f,15.87f,-4.028f},{4.816f,15.87f,-19.712f},
         {-9.156f,15.87f,-19.712f},{-9.156f,15.87f,-7.972f},{-29.52f,15.87f,-7.972f},{-29.52f,15.87f,-11.22f},{-32.864f,15.87f,-11.22f}};
    run("kitchens",traverse);
    std::reverse(std::begin(traverse),std::end(traverse));
    run("cases",traverse);
    std::reverse(std::begin(fire),std::end(fire));
    run("air handler",fire);
    weather({-4.f,19.f,-17.4f},true);weather({0.f,19.f,-8.43f},false);
    r=Runner{};r.p=PrintHouse::platen+Z*3.44f;
    g.listenToFreight(g.haulTime);
    if(g.transit.press<.93f||fabsf(g.transit.pressPan)>.01f||g.transit.sorting<.73f)failures++;
    c.base=CX-CZ;
    using W=Rainwell;
    constexpr float top=W::crown,n=W::north,d=W::gate,h=W::pots;
    run("rainwell",ArcadeRun::cistern);
    V exit[]={{-61.45f,n,-25.44f},{25.6f,n,-25.44f}};
    run("fernery",exit);
    V lower[]={{-53.52f,h,0},{-20.76f,h,0},{-15.314f,h,1.413f},{-9.64f,h,5.303f},{-4.45f,h,11.28f},
               {-1.62f,h,16.36f},{-1.f,h,24.88f}};
    run("pots",lower);
    V low[]={{-36.49f,-16,0},{-23.61f,-16,0},{-15.62f,-16,-.901f},
             {-6.72f,-16,-3.73f},{5.16f,-16,-8.54f},{13.39f,-16,-10.58f},{23.81f,-16,-11.41f}};
    run("inlet",low);
    V street[]={{-55.48f,d,13.34f},{-25.4f,d,13.34f},{-25.4f,d,26.24f},{22.41f,top,26.24f}};
    run("gate",street);
    V mantle[]={{-25.67f,W::platform,-12.36f},{-9.67f,W::pond,-12.36f}};
    run("pool",mantle);
    V intake[]={ {14.67f,W::pond,7.63f},{14.67f,W::platform,28.44f} };
    run("shallows",intake);
    g.city.origin=c.base;
    g.city.refresh({0,12,0},true);
    weather({2,12,17},true);weather({0,-16,-5},true);weather({-42.f,1.86f,0},true);weather({3,55,4},false);
    for(float offset:{-.44f,0.f,.39f}){
        g.city.origin=c.base;r=Runner{};
        r.p=W::air+Y*(W::pond+.513f)+X*offset;r.forward=X;
        g.city.refresh(r.p,true);
        float maxY=-100;int drift=0;
        for(int i=0;i<800;i++){
            g.step(Input{.advance=maxY>W::drain-1.f?1.f:0.f,.jump=i==6});
            g.events.sounds.clear();
            maxY=std::max(r.p.y,maxY);
            if(i>6&&r.grounded&&r.p.y>44.f)break;
            drift+=r.action==Action::Updraft;
        }
        bool pass=r.grounded&&r.p.y>W::drain&&drift>294;
        printf("updraft %.2f / %.2f to %.2f, contact %d kick %d %s\n",offset,maxY,r.p.y,r.grounded,drift,pass?"ok":"FAIL");
        failures+=!pass;
    }
    // An old mine straddles the tracks. Follow a ridge over the cutting,
    // both lower passages and the two different grades of cart ramp.
    c.base=ArcadeRun::cutting;
    auto ridge=std::to_array(ArcadeRun::salt);
    run("ridge",ridge);
    std::reverse(ridge.begin(),ridge.end());run("ridge east",ridge);
    V underground[]={{0,-1,50.34f},{-.692f,-5.6f,-22.356f},{80.692f,-5.6f,-22.356f},{80.692f,-16,53.62f}};
    run("cart",underground);
    std::reverse(std::begin(underground),std::end(underground));run("cart return",underground);
    V mezzanine[]={{14.031f,16.64f,51.49f},{14.031f,16.68f,23.41f},{65.969f,16.68f,23.41f},{65.969f,16.64f,53.27f}};
    run("gallery",mezzanine);
    std::reverse(std::begin(mezzanine),std::end(mezzanine));run("gallery return",mezzanine);
    for(int sign:{-1,1}){
        auto seam=SaltCut::measure({sign>0,0,-2},homeSeed);
        float k=sign<0?seam.bay:1.61f-.78f*seam.bay;
        V curve[]={{40+sign*25.084f,-5.6f,-23.68f},{40+sign*25.084f,-5.6f,-18.476f},
            {40+sign*(25.084f+k*.5f),-.03f,-9.1255f},{40+sign*(25.084f+k),5.54f,.225f},
            {40+sign*(25.084f+k*.5f),11.11f,9.5755f},{40+sign*25.084f,16.68f,18.926f},{40+sign*25.084f,16.68f,25.41f}};
        run(sign<0?"west bow":"east bow",curve);
    }
    g.city.origin=c.base;
    g.city.refresh({32,1,0},true);
    weather({8.41f,3,7},true);weather({40,-15.1f,8},true);weather({65,15,3},true);
    weather({40,42,7},false);weather({40,9,34.81f},false);
    // Walk up from either approach, then stay aboard for two reversals.
    c.base=ArcadeRun::cutting+CX;
    g.city.origin=c.base;
    g.city.refresh({6.5f,13,0},true);
    if(g.city.cutters.size()!=1){printf("missing cutter\n");return 11;}
    Cutter rig=g.city.cutters.front();
    float yDock=rig.pivot.y;
    V toDock[]={{-3.14f,-5.6f,23.07f},{-3.14f,yDock,-17.093f},{4.842f,yDock,-17.093f}};
    run("quarry stairs",toDock);
    std::reverse(std::begin(toDock),std::end(toDock));run("from dock",toDock);
    V toStair[]={{-13.298f,16.68f,23.41f},{-5.824f,yDock,23.41f},{-5.824f,yDock,11.82f},{4.779f,yDock,11.82f}};
    run("carriage",toStair);
    std::reverse(std::begin(toStair),std::end(toStair));run("carriage out",toStair);
    g.city.origin=c.base;r=Runner{};
    g.haulTime=rig.period-rig.delay;
    r.p=rig.at(g.haulTime)+Y*.005f;r.forward=-X;
    g.city.refresh(r.p,true);
    float deviation=0,maxS=0,maxAudio=0,lowAudio=1;
    int slips=0;
    for(int t=0;t<=2456;t++){
        g.step({});g.events.sounds.clear();
        V pos=rig.at(g.haulTime);
        deviation=std::max(deviation,len(pos-r.p));
        maxS=std::max(maxS,len(r.supportVelocity));
        maxAudio=std::max(maxAudio,g.garden.cutter);
        lowAudio=std::min(lowAudio,g.garden.cutter);
        if(r.carrier!=rig.id||!r.grounded)slips++;
    }
    printf("cutter drift %.6f max %.2f m/s sound %.2f..%.2f slips %d\n",deviation,maxS,lowAudio,maxAudio,slips);
    if(deviation>.052f||slips||maxS<4.25f||lowAudio<.29f||maxAudio<.917f||g.garden.salt<.98f)failures++;
    // Check the dispatch roof and loading lane with no privileged movement.
    g.restart(homeSeed);
    ArcadeRun corridor;
    for(int i=0;i<4600&&!corridor.done;i++){
        g.step(corridor.input(g,false));
        g.events.sounds.clear();
    }
    if(!corridor.done||fabsf(g.r.p.y-Exchange::street)>.15f){
        printf("missed loading court turn %d at %.3f %.3f %.3f\n",corridor.corner,g.r.p.x,g.r.p.y,g.r.p.z);
        failures++;
    }
    printf("Passed %d sustained sprints, %d failed checks\n",passed,failures);
    return failures+(error>.01f||lost||blocked);
}
