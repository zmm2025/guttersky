#include "game/practice.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;

struct Circuit {
    int corner=1,air=0;
    float pace=30,fast=0;
    bool run(Game& game,std::span<const V> goals,float early=2.33f){
        Runner& r=game.r;
        r=Runner{};corner=1;air=0;pace=30;fast=0;
        game.city.origin={};
        r.p=goals[0]+Y*.002f;r.forward=norm(reject(goals[1]-goals[0],Y));
        game.city.refresh(r.p,true);
        FlightPace check;
        for(int j=0;j<int(goals.size())*471;j++){
            V d=norm(reject(goals[corner]-goals[corner-1],Y));
            V delta=reject(goals[corner]-r.p,Y);
            float rest=dot(delta,d);
            if(size_t(corner+1)==goals.size()&&rest<.62f)return true;
            V next=size_t(corner+1)<goals.size()?norm(reject(goals[corner+1]-goals[corner],Y)):d;
            V aim=reject(delta,d)+d*std::clamp(rest,0.f,early)+next*std::max(early-rest,0.f);
            if(rest<.715f&&size_t(corner+1)<goals.size())corner++;
            float yaw=atan2f(dot(aim,r.right()),dot(aim,r.forward));
            game.step(Input{.advance=1,.lookX=std::clamp(yaw,-.064f,.064f)});
            game.events.sounds.clear();
            if(j>98){
                measurePace(pace,j*tick,r.speed());
                if(!check.holds(r,j*tick,11.25f))return false;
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
    int failures=0;
    Circuit c;
    auto check=[&](const char* name,std::span<const V> path){
        for(float ahead:{2.13f,2.43f,2.72f}){
            bool arrive=c.run(g,path,ahead);
            bool ok=arrive&&fabsf(r.p.y-path.back().y)<.12f&&c.air<=2&&c.fast<12.1f;
            printf("%s %.2f  turn%d  x%.2f y%.2f z%.2f  %.3f..%.3f m/s  air%d  %s\n",
              name,ahead,c.corner,r.p.x,r.p.y,r.p.z,c.pace,c.fast,c.air,ok?"ok":"FAIL");
            failures+=!ok;
        }
    };
    V nursery[]={{0,0,3.5f},{-21.253f,3.45f,4.31f},{-21.253f,11.903f,26.95f},
                 {-27.61f,11.903f,26.95f},{-27.61f,19.838f,-5.73f}};
    check("nursery",nursery);
    V packing[]={{-29.754f,-15.87f,2.84f},{-29.754f,-6.21f,25.69f},
                 {-26.155f,-6.21f,25.69f},{-26.155f,3.45f,4.65f}};
    check("packing",packing);
    for(bool swing:{false,true}){
        g.restart(homeSeed);
        RoofRun run;
        r.forward=run.approach(swing);
        bool step=false,catchHand=false;
        for(int i=0;i<(swing?300:372);i++){
            g.step(run.input(g,swing));
            step|=r.scramble.used||r.scramble.active;
            catchHand|=r.grip.active;
        }
        printf("plant%d at %.2f %.2f %.2f  step%d grip%d\n",swing,r.p.x,r.p.y,r.p.z,step,catchHand);
        failures+=swing?!catchHand:(!step||!r.grounded||r.p.y<4.29f);
    }
    int hits=0;
    for(float shift:{-.41f,0.f,.41f})for(float start:{3.f,6.f,9.f,11.f,13.f,15.f}){
        r=Runner{};g.city.origin={};
        r.p={SeedHouse::siloX,SeedHouse::floor+.288f,SeedHouse::bins[0]+shift};
        r.forward=X;g.city.refresh(r.p,true);
        bool seen=false;
        for(int i=0;i<400;i++){
            g.step(Input{.advance=r.p.y>start&&r.p.x<-28.462f?1.f:0.f,.jump=i==2});
            if(r.boost>0)seen=true;
            if(seen&&r.grounded)break;
        }
        if(seen&&r.grounded&&r.p.y>15.4f&&r.p.x>-30.67f)hits++;
    }
    printf("silo exits %d/18\n",hits);
    failures+=hits!=18;
    std::vector<V> post{{PostHouse::x-PostHouse::bend,PostHouse::ground,25.24f}};
    for(int i=1;i<=5;i++)for(int j=0;j<=7;j++)
        post.push_back(PostHouse::curve(i,float(j)/7.f,0));
    post.push_back({PostHouse::x+PostHouse::bend,PostHouse::high,24.12f});
    check("sort",post);

    g.restart(homeSeed);
    const auto& parcels=g.city.get({}).sorters;
    if(parcels.size()!=1)return 1;
    auto chain=parcels[0];
    g.haulTime=0;
    r.p=chain.deck(0,0)+Y*.001f;
    g.city.refresh(r.p,true);
    float drift=0,fastest=0;
    int lost=0,crushed=0;
    for(int j=0;j<int(1.006*chain.length()/chain.pace/tick);j++){
        g.step({});
        V p=chain.deck(g.haulTime,0);
        float error=len(p-r.p);
        drift=std::max(drift,error);
        fastest=std::max(fastest,len(r.supportVelocity));
        lost+=r.carrier!=chain.id;
        if(!clear(p+.004f*Y,Y,height,radius,g.city.near))++crushed;
    }
    printf("mail loop drift %.5f lost %d compressed %d speed %.4f\n",drift,lost,crushed,fastest);
    failures+=drift>.009f||lost||crushed||fastest>chain.pace+.02f;
    g.restart(homeSeed);
    atPost(g);DeliveryRun trip;
    for(int j=0;j<120*27&&trip.stage<7;j++)g.step(trip.input(g));
    V here=g.reference().point(r.p);
    printf("parcel lift to skywalk %.2f %.2f %.2f stage %d\n",here.x,here.y,here.z,trip.stage);
    failures+=trip.stage<7;
    return !!failures;
}
