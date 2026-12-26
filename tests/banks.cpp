#include "game/practice.hpp"
#include <cstdio>
using namespace gs;

int main(){
    int failures=0,exits=0,walks=0;
    // The wall and the quay may stream independently. Survey the true
    // upper and lower shorelines in the receiving city's local frame.
    for(u64 seed:{homeSeed,u64(8147),u64(981003)})for(i64 group:{-1,0,1})for(i64 z:{0,-46}){
        Weir w=Weir::plan(group,z,seed);
        for(bool upper:{false,true}){
            Cell base=upper?w.crown():w.foot;
            for(float x:{-55.f,11.f,66.f}){
                auto crest=Fold::frame(base,w.foot)*w.surface(upper?w.length():0,x);
                V toward=X*float(-w.direction);
                Cell entry=Fold::nearest(base,crest.p+toward*.692f);
                auto edge=Weir::landing(entry,seed);
                auto p=Fold::frame(entry,base).point(crest.p);
                bool aligned=edge&&edge.upper==upper&&fabsf(p.y-Borough::street)<.002f&&
                     fabsf(p.x-edge.side*40.f)<.002f&&fabsf(p.z-edge.section(x))<.002f;
                if(!aligned){
                    ++failures;
                    printf("Unseated bank %lld/%lld, upstream %d at %.1f\n",(long long)group,(long long)z,upper,x);
                    continue;
                }
                Chunk lot=City::build(entry,seed);
                bool clear=true;
                for(float i=.23f;i<=8.f;i+=.37f){
                    V probe=p+toward*i;
                    auto support=ray(probe+Y*.204f,-Y,.42f,lot.shapes);
                    if(!support||support.normal.y<.9f||fabsf(support.point.y-p.y)>.05f){
                        clear=false;break;
                    }
                    for(auto& s:lot.shapes){
                        if(collide(probe+Y*.072f,Y,height,radius,s).depth>.026f){
                            clear=false;break;
                        }
                    }
                }
                ++exits;
                if(!clear){
                    ++failures;
                    printf("Obstruction seed %llu entry %lld/%lld at %.1f, %.1f\n",
                           (unsigned long long)seed,(long long)entry.x,(long long)entry.z,p.x,p.z);
                }
            }
        }
    }
    for(auto line:{SpillRun::Stairs,SpillRun::Water,SpillRun::Orchard}){
        Game game;game.restart(homeSeed);
        SpillRun trip;
        float min=50;int air=0;
        for(int i=0;i<2400&&trip.distance<52.f;i++){
            game.step(trip.input(game,line));
            if(i>100)min=std::min(min,game.r.speed());
            if(!game.r.grounded&&i>4)++air;
            if(i>180&&game.r.speed()<1.7f)break;
        }
        V last=Fold::frame({},game.city.origin).point(game.r.p);
        bool success=trip.distance>=52.f&&game.resetFlash<=0&&min>7.24f&&air<9;
        printf("Approach %d %s, %.2fs %6.2f %6.2f %6.2f, speed %.3f, air %d\n",
               int(line),success?"pass":"fail",game.clock,last.x,last.y,last.z,min,air);
        failures+=!success;
        walks+=success;
    }
    printf("%d banks, %d approaches, %d failures\n",exits,walks,failures);
    return !!failures;
}
