#include "game/practice.hpp"
#include <cstdio>
#include <string_view>
using namespace gs;
// Check that a menu departure is in the selected district and that a
// train or carrier cannot sweep a stationary runner off the new start.
int main(){
    int checks=0,errors=0;
    // The address book promises two specific tram lines. Test their
    // allocation on every selectable seed before running live departures.
    for(u64 seed=10000;seed<100000;seed++){
        if(!Cradle::plan(0,0,seed))++errors;
        auto high=Weir::plan(0,0,seed).crown();
        if(!Tideglass::stop(high,seed)||!Tideglass::stop(high+CX,seed))++errors;
        for(auto& p:stops)if(p.trade>=0){
            auto site=p.locate(seed);
            if(!site||site.trade!=p.trade||site.bay||site.bank!=-1)errors++;
        }
        for(int i:{1,2})for(int bank:{0,1}){
            const auto &place=stops[i];
            auto c=Concourse::plan(place.cell+Cell{bank,0,0},seed);
            if(!c||c.name()!=std::string_view(place.name)){++errors;break;}
        }
    }
    Game g;
    for(int k=0;k<11;k++){
        u64 seed=k==0?homeSeed:hash64(361*k)%90000+10000;
        g.restart(seed);
        for(int i=0;i<stopCount;++i){
            g.haulTime=k*11.238+4.;
            g.trial=true;g.best=103.773;
            double now=g.haulTime;
            g.depart(i);
            const auto &p=stops[i];
            auto start=p.anchor(seed);
            bool ok=g.city.origin==start.cell&&g.city.seed==seed&&!g.running&&!g.trial&&g.time==0&&
                fabs(g.haulTime-now)<.0001&&g.best==103.773&&len2(g.r.p-start.at)<.001f;
            if(i>0&&!p.orchard){
                const char *label=g.city.location(g.r.p);
                ok&=label&&std::string(label)==p.title(seed);
            }
            float drift=0;
            for(int j=0;j<204;++j){
                g.step({});g.events.sounds.clear();
                V delta=Fold::frame(start.cell,g.city.origin).point(g.r.p)-start.at;
                drift=std::max(drift,len(delta));
                if(j>32)ok&=g.r.grounded&&!g.r.carrier;
            }
            ok&=drift<.233f;
            g.reset();
            ok&=len(g.r.p-start.at)<.002f;
            for(int j=0;j<120;j++){g.step({.advance=1});g.events.sounds.clear();}
            if(!ok||g.r.path<4.f){
                errors++;
                if(errors<15)printf("Departure %s seed %llu drift %.3f path %.2f y %.3f %d\n",p.name,(unsigned long long)seed,drift,g.r.path,g.r.p.y,int(g.r.grounded));
            }
            g.race();
            if(!g.trial||g.city.origin!=Cell{}||g.best!=103.773||!g.valid||g.time!=0.)++errors;
            checks++;
        }
    }
    // The high and low walks have separate clearances. Check the
    // landing over a live train, including the transition to the rail.
    for(double phase:{0.,11.22,17.1}){
        TideRun play;
        g.restart(homeSeed);g.haulTime=phase;g.depart(play.stop);
        int seat=0,stairs=0;
        bool arrive=false;
        for(int tick=0;tick<1660;tick++){
            g.step(play.input(g));g.events.sounds.clear();
            auto f=Fold::frame(stops[play.stop].cell,g.city.origin);
            V p=f.point(g.r.p);
            if(g.r.carrier||g.resetFlash>0||(p.x>21.f&&p.x<55.f&&p.y<-8.84f))break;
            seat+=g.r.seat.active;
            stairs+=g.r.grounded&&g.r.groundKind==Kind::Stair;
            if(g.r.grounded&&p.x>107.f){arrive=true;break;}
        }
        if(!arrive||!play.off||seat<107||stairs<192){
            printf("Tideglass %.2f, reached %d, rail %d, treads %d\n",phase,arrive,seat,stairs);++errors;
        }
    }
    printf("%d starts, %d errors\n",checks,errors);
    return errors!=0;
}
