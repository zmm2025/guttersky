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
                const char *label=g.city.get(start.cell).name;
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
            for(int j=0;j<104;j++){g.step({.advance=1});g.events.sounds.clear();}
            if(!ok||g.r.path<4.f){
                errors++;
                if(errors<15)printf("Departure %s seed %llu drift %.3f path %.2f y %.3f %d\n",p.name,(unsigned long long)seed,drift,g.r.path,g.r.p.y,int(g.r.grounded));
            }
            g.race();
            if(!g.trial||g.city.origin!=Cell{}||g.best!=103.773||!g.valid||g.time!=0.)++errors;
            checks++;
        }
    }
    printf("%d starts, %d errors\n",checks,errors);
    return errors!=0;
}
