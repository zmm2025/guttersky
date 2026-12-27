#include "game/practice.hpp"
#include <cstdio>
using namespace gs;

int orchardBanks(){
    int attempts=0,missed=0,trees=0;
    for(u64 seed:{homeSeed,u64(6441),u64(32192)})for(int group=-1;group<2;++group){
        Weir w=Weir::plan(group,0,seed);
        for(bool upper:{false,true}){
            Cell base=upper?w.crown():w.foot;
            for(int off=-3;off<=3;off++){
                Cell id=base+Cell{w.direction,0,off};
                auto port=Weir::landing(id,seed);
                if(!port||fabsf(port.river)<35.4f)continue;
                auto lot=City::build(id,seed);
                for(auto& t:lot.sites)if(t.type==Monument::Fig||t.type==Monument::Flowering){
                    if(fabsf(t.at.y-Borough::street-2.5f)>1.21f)continue;
                    bool supported=false;
                    for(auto& s:lot.shapes){
                        if(s.kind!=Kind::Cladding||s.key!=unsigned(Finish::Leafage))continue;
                        auto hit=ray(t.at+Y*.196f,-Y,.244f,Scene{&s,1});
                        if(hit&&hit.normal.y>.946f){supported=true;break;}
                    }
                    if(!supported)missed++;
                    trees++;
                }
                std::vector<Solid> nearby;
                for(auto& s:lot.shapes)if(s.near({15.f*port.side,Borough::street+3,0},40))nearby.push_back(s);
                int flights=0;
                for(auto& s:lot.shapes){
                    if(!s.stairs()||fabsf(s.b.z.z)>.01f||fabsf(s.r.x-1.437f)>.01f)continue;
                    V dir=norm(reject(s.b.z,Y));
                    V low=s.c+s.b.y*s.r.y-s.b.z*s.r.z;
                    V top=s.c+s.b.y*s.r.y+s.b.z*s.r.z;
                    flights++;
                    for(float side:{-.38f,.39f}){
                        Runner r;Events events;
                        r.forward=dir;
                        r.p=low-dir*3.1f+Y*.029f+Z*side;
                        Input in{};in.advance=1;
                        bool rose=false,ok=false;
                        float left=0;
                        for(int i=0;i<856;i++){
                            r.tick(nearby,{},in,events);
                            rose|=r.p.y>top.y-.04f&&r.grounded;
                            left=dot(r.p-low,dir);
                            if(rose&&left>32.28f&&r.p.y<low.y+.1f&&r.grounded){ok=true;break;}
                            if(i>124&&r.speed()<.1f)break;
                        }
                        if(!ok){
                            if(missed<6)printf("Garden blocked %lld/%lld %llu %.2f reached %.3f %.3f %.3f at %.2f\n",(long long)id.x,(long long)id.z,(unsigned long long)seed,side,r.p.x,r.p.y,r.p.z,left);
                            missed++;
                        }
                        attempts++;
                    }
                }
                if(flights!=2)missed++;
            }
        }
    }
    printf("Gardens %d approaches, %d roots, %d misses\n",attempts,trees,missed);
    return !attempts||!trees||missed;
}

int lowerWards(){
    int collisions=0,blocks=0,cars=0;
    for(u64 seed:{homeSeed,u64(31856),u64(78789)}){
        for(int x=-9;x<=11;x+=2)for(int z=-9;z<=11;z++){
            auto ch=City::build({x,0,z},seed);
            auto volume=[](const Solid& s){
                if(std::min({s.r.x,s.r.y,s.r.z})<1.911f)return false;
                return s.kind==Kind::Housing||s.kind==Kind::Store||s.kind==Kind::Workshop;
            };
            // Test the resulting solids independently of the lot planner.
            // The carrier's swept box includes both of its extreme stops.
            auto check=[&](const Solid& a,const Solid& b){
                if(fabsf(a.c.y-b.c.y)>=a.bound.y+b.bound.y-.13f)return;
                for(V axis:{a.b.x,a.b.z,b.b.x,b.b.z}){
                    float ap=dot(a.r,abs3(a.b.local(axis)));
                    float bp=dot(b.r,abs3(b.b.local(axis)));
                    if(fabsf(dot(a.c-b.c,axis))>=ap+bp-.13f)return;
                }
                if(collisions++<4)printf("Overlapping parcels at %d %d seed %llu, %u %u\n",
                    x,z,static_cast<unsigned long long>(seed),a.key,b.key);
            };
            for(size_t i=0;i<ch.shapes.size();i++){
                auto& a=ch.shapes[i];
                if(!volume(a))continue;
                blocks++;
                for(size_t j=0;j<i;j++)if(volume(ch.shapes[j]))check(a,ch.shapes[j]);
                for(auto& car:ch.lifts){
                    car.parts(-car.phase,-car.phase,[&](Solid s){
                        s.c+=Y*((s.key==car.id?1:-1)*car.rise*.5f);
                        s.bound.y=s.r.y+=car.rise*.5f;
                        check(a,s);
                        cars++;
                    });
                }
            }
        }
    }
    printf("%d buildings, %d lift sweeps, %d interpenetrations\n",blocks,cars,collisions);
    return blocks<1590||cars<34||collisions;
}

int main(){
    int failures=orchardBanks()+lowerWards(),exits=0,walks=0;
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
