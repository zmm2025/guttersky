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
int main(){
    int failed=0,climbs=0;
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
        for(int step=0;step<1300;step++){
            auto input=wide.input(g);
            if(trial){
                float yaw=atan2f(input.sideways,input.advance)+input.lookX;
                input={.advance=1,.lookX=std::clamp(yaw,-.062f,.062f)};
            }
            g.step(input);
            measurePace(slow,step*tick,r.speed());
            if(!r.grounded)air++;
            if(wide.stage==8)break;
        }
        bool ok=wide.stage==8&&fabsf(r.p.y-15.87f)<.08f&&slow>11.37f&&!air;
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
        for(int i=0;i<1600&&loop.floor<8;i++){
            g.step(loop.input(g));
            if(!r.grounded&&i>10)air++;
            if(i>20){slow=std::min(slow,r.speed());fast=std::max(fast,r.speed());}
            if(i>120&&r.speed()<3)break;
        }
        bool ok=loop.floor==8&&fabsf(r.p.y-(up?15.87f:-15.87f))<.24f&&slow>11.2f&&fast<=11.995f&&air<=1;
        if(!ok)printf("%s x%.2f start %.2f width %.2f floor%d pos %.2f %.2f %.2f %.2f..%.2f air%d\n",up?"UP":"DOWN",off,late,width,loop.floor,r.p.x,r.p.y,r.p.z,slow,fast,air);
        minimum=std::min(minimum,slow);maximum=std::max(maximum,fast);climbs++;
        failed+=!ok;
    }
    printf("%d compact runs %.3f..%.3f m/s | failed %d\n",climbs,minimum,maximum,failed);
    return !!failed;
}
