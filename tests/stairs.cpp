#include "game/practice.hpp"
#include<cstdio>
#include "pace.hpp"
using namespace gs;
// Only yaw and forward are applied. The turn follows the outside of a
// semicircle, with deliberate differences in how early we start steering
// and which side of each tread carries the runner.
struct Switchback {
    int floor=0;
    float xOffset=0;
    float early=0;
    float width=1.703f;
    bool up=true;
    float targetX()const{return -31.153f+(floor%2?-1.f:1.f)*(up?-1.f:1.f)*width+xOffset;}
    Input input(Game& g){
        auto&r=g.r;
        int sign=floor%2?1:-1;
        float z=sign>0?BathCourt::south:BathCourt::north;
        float here=sign*(r.p.z-z)+early;
        V along=Z*float(sign);
        V desired=along;
        if(here>0.f&&floor<7){
            float center=-31.153f+xOffset;
            V radial={r.p.x-center,0.f,r.p.z-z+sign*early};
            V outward=norm(radial);
            V tangent=up?cross(outward,Y):cross(Y,outward);
            desired=tangent-outward*((len(radial)-width)*.35f);
        }else desired+=X*(targetX()-r.p.x)*.41f;
        if(here<0.f&&here>-.32f&&(r.p.x+31.153f-xOffset)*(targetX()+31.153f-xOffset)<0){
            ++floor;
            desired=-along;
        }
        if(floor==7&&here>.27f)floor++;
        float angle=atan2f(dot(desired,r.right()),dot(desired,r.forward));
        return Input{.advance=1.f,.lookX=std::clamp(angle,-.063f,.063f)};
    }
};
// Run on the same grade with and without treads. Banking the street
// rotates the risers away from gravity. A player who doesn't steer
// should stay on the line of entry, even with just Shift held.
static int descent(float bank,bool stairs,bool steer){
    V up=rotate(Y,Z,bank),axis=norm(Z+up*.47f);
    Basis b=Basis::along(axis,up);
    Solid deck(-b.y*.32f,{6,.64f,44},b,stairs?Kind::Stair:Kind::Road,stairs?Circulation|100u:0);
    deck.localUp=up;
    Runner r;Events events;
    r.forward=norm(reject(-axis,Y));
    r.p=axis*19.f+b.y*.008f;r.v=-axis*11.9f;
    r.floorN=b.y;r.groundKind=deck.kind;r.onFlight(deck);
    V across=r.right();
    for(int i=0;i<300;i++){
        r.tick({&deck,1},{},Input{.advance=steer?1.f:0.f,.duck=true},events);
        if(!r.slide||!r.grounded||fabsf(dot(r.p,across))>.012f||fabsf(dot(r.v,across))>.018f)return 1;
    }
    return dot(r.p,-axis)<16.f||r.speed()<13.f;
}

// A long flight lets both the climbing pace and step pattern settle.
// Check actual shoe contacts against real riser indices on the mesh.
static int flight(int sign){
    V axis=norm(Z+Y*.47f);
    Basis b=Basis::along(axis);
    Solid deck(-b.y*.32f,{5,.64f,44},b,Kind::Stair,Circulation|100u);
    Runner r;Events events;
    r.p=axis*(-19.f*sign)+b.y*.008f;r.v=axis*(11.9f*sign);
    r.forward=Z*sign;r.floorN=b.y;r.groundKind=deck.kind;r.onFlight(deck);
    int strikes=0,previous=0,left=-1;
    bool planted[2]{};
    for(int i=0;i<392;i++){
        r.tick({&deck,1},{},Input{.advance=1},events);
        if(!r.grounded)return 1;
        if(i<115)continue;
        if(sign>0?(r.speed()<5.41f||r.speed()>6.39f):(r.speed()<7.3f||r.speed()>8.46f))return 1;
        for(int j=0;j<2;j++){
            auto& foot=r.soles[j];
            if(!planted[j]&&foot.fixed&&foot.weight>.99f){
                int stair=int(roundf(foot.at.y/(axis.y*.44f)));
                if(fabsf(stair*axis.y*.44f-foot.at.y)>.004f||left==j)return 1;
                if(strikes&&sign*(stair-previous)!=(sign>0?3:4))return 1;
                previous=stair;strikes++;left=j;
            }
            planted[j]=foot.fixed&&foot.weight>.99f;
        }
    }
    return strikes<8;
}

int main(){
    int failed=flight(-1)+flight(1),climbs=0;
    for(float bank:{0.f,.037f,-.097f,.185f})for(bool step:{false,true})for(bool steer:{false,true})
        failed+=descent(bank,step,steer);
    std::vector<Solid> pad{Solid({0,-1,0},{300,2,300})};
    for(float turn:{5.f,3.27f,2.1f,1.81f})for(float sign:{1.f,-1.f}){
        Runner r; r.p={0,.001f,0};r.v=-Z*11.9f;
        Events ev;
        int n=int(roundf(pi*turn/tick/11.9f));
        float drift=0;
        for(int j=0;j<n;j++){
            r.tick(pad,{},Input{.advance=1,.lookX=sign*pi/n},ev);
            drift=std::max(drift,fabsf(r.speed()-11.9f));
        }
        if(drift>.031f||len(r.p-2*sign*turn*X)>.15f)++failed;
        // Spinning the view through a half-turn in one tick still brakes.
        r.tick(pad,{},Input{.advance=1,.lookX=pi},ev);
        if(dot(r.v,Z)<10.9f||r.speed()>11.6f)++failed;
    }
    // Compare a controller steering the view slightly ahead to just
    // holding forward and using the mouse through the full corner.
    float minimum=50.f,maximum=0;
    for(int trial=0;trial<2;++trial){
        Game g;g.restart(homeSeed);auto& r=g.r;
        GardenRun wide;
        float slow=30;int air=0;
        FlightPace pace;
        for(int step=0;step<1860;step++){
            auto input=wide.input(g);
            if(trial){
                float yaw=atan2f(input.sideways,input.advance)+input.lookX;
                input={.advance=1,.lookX=std::clamp(yaw,-.062f,.062f)};
            }
            g.step(input);
            measurePace(slow,step*tick,r.speed());
            if(!pace.holds(r,step*tick,11.37f)){failed++;break;}
            if(!r.grounded)air++;
            if(wide.stage==8)break;
        }
        bool ok=wide.stage==8&&fabsf(r.p.y-15.87f)<.08f&&slow>5.15f&&slow<6.4f&&!air;
        printf("Front stairs path %d ok%d %.3fs %5.2f %5.2f %5.2f min %.3f air%d\n",trial,ok,g.clock,r.p.x,r.p.y,r.p.z,slow,air);
        failed+=!ok;
    }
    Game g;g.restart(homeSeed);
    for(bool up:{true,false})for(float off:{-.32f,0.f,.32f})for(float late:{-.33f,0.f,.25f})for(float width:{1.69f,1.89f}){
        g.r=Runner{};auto& r=g.r;
        Switchback loop{0,off,late,width,up};
        r.p={loop.targetX(),up?-15.84f:15.873f,-11.232f};
        r.forward=-Z;r.v=-Z*11.9f;g.city.refresh(r.p,true);
        int air=0;float slow=50,fast=0;
        FlightPace pace;
        for(int i=0;i<2440&&loop.floor<8;i++){
            g.step(loop.input(g));
            if(!r.grounded&&i>10)air++;
            if(i>20){slow=std::min(slow,r.speed());fast=std::max(fast,r.speed());}
            if(!pace.holds(r,i*tick,11.2f))break;
        }
        bool ok=loop.floor==8&&fabsf(r.p.y-(up?15.87f:-15.87f))<.24f&&slow>(up?5.4f:7.3f)&&slow<(up?6.2f:8.6f)&&fast<=11.995f&&air<=1;
        if(!ok)printf("%s x%.2f start %.2f width %.2f floor%d pos %.2f %.2f %.2f %.2f..%.2f air%d\n",up?"UP":"DOWN",off,late,width,loop.floor,r.p.x,r.p.y,r.p.z,slow,fast,air);
        minimum=std::min(minimum,slow);maximum=std::max(maximum,fast);climbs++;
        failed+=!ok;
    }
    printf("%d compact runs %.3f..%.3f m/s | failed %d\n",climbs,minimum,maximum,failed);
    return !!failed;
}
