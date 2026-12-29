#pragma once
#include "transit.hpp"
#include "drying.hpp"
#include "inspection.hpp"
#include "sluice.hpp"
#include "lamplighter.hpp"
#include <unordered_map>
#include <functional>
#include <string>
namespace gs {
template<class T>struct Placed : T {
    Frame3 pose;
    Placed(const T& item,Frame3 p):T(item),pose(p){}
};
struct GardenSound {
    float washers=0,washerPan=0,washerPhase=0;
    float condensate=0,court=0,gutter=0,gutterPan=0;
    float dock=0,rigging=0,riggingPan=0;
    float locks=0,pump=0,pumpPan=0,wheel=0,wheelPan=0,wheelPhase=0;
    float water=0,waterPan=0,leaves=0,leafPan=0,growth=0;
    float spray=0,sprayPan=0,reservoir=0;
    float market=0,stalls=0,porters=0,cartPan=0;
    float sluice=0,rhythm=0,forge=0,beat=0,spices=0;
    float draft=0,arc=0,boiler=0,boilerPan=0;
    float sheave=0,sheavePan=0,tenter=0,tenterPan=0;
    float silk=0,loom=0,loomPan=0,stroke=0,phrase=0;
    float salt=0,ridge=0,cutter=0,toolPan=0,toolPhase=0;
};
class City {
public:
    u64 seed=homeSeed;
    Cell origin{};
    std::unordered_map<Cell,Chunk,Hasher> chunks;
    std::vector<Solid> near,targets;
    std::vector<Linen> linen;
    std::vector<Placed<Cradle>> shafts;
    std::vector<Placed<Hauler>> freight;
    std::vector<Placed<Scout>> scouts;
    std::vector<Placed<Cutter>> cutters;
    std::vector<Placed<LiftCar>> lifts;
    std::vector<Placed<BaleLift>> bales;
    std::vector<Placed<Porter>> porters;
    std::vector<Placed<DropForge>> presses;
    std::vector<Placed<Noria>> wheels;
    std::vector<Placed<ParcelHoist>> sorters;
    std::vector<Placed<WarpHoist>> spindles;
    std::vector<Tramway::Car> cars;
    size_t staticNear=0,staticTargets=0;
    std::vector<Field> fields;
    std::vector<Placed<Enclosure>> halls;
    float cover(V at)const{
        float amount=0;
        for(const auto& room:halls)
            amount=std::max(amount,room.amount(room.pose.local(at)));
        return amount;
    }
    const char* location(V p)const{
        const char* river=nullptr;
        Weir::nearby(origin,p,0,seed,[&](Weir w,Frame3 frame){
            auto q=w.project(frame.local(p));
            if(q.weight<.6f||q.lift>48.f)return;
            int row=0;
            while(row+1<Weir::count&&w.end(row+1)<q.distance)++row;
            if(Ropewalk::on(w,row)){
                auto block=Ropewalk::plan(w,seed,row);
                if(q.side< -85.f||(block.span()&&q.distance<w.end(row)+7.f&&
                   q.side< -24.f&&q.lift>block.low-2.f)){
                    river=block.name();
                    return;
                }
            }
            int strip=int(std::clamp(roundf(q.side/Weir::across),-1.f,1.f));
            auto it=chunks.find(w.tile(row,strip));
            if(it!=chunks.end())river=it->second.name;
            if(!river)river=strip==-1?"Mill Reach":"Orchard Wall";
        });
        if(river)return river;
        if(origin==CZ&&Loom::inLoft(p))return "Sun Loft";
        if(!halls.empty())for(const auto& room:halls)if(room.lantern&&room.amount(room.pose.local(p))>.1f){
            auto foundation=Cradle::foundation(origin,seed);
            if(foundation)return foundation.name();
        }
        auto lot=chunks.find(origin);
        return lot!=chunks.end()?lot->second.name:nullptr;
    }
    V sampled{1.e9f,0,0};
    static Chunk build(Cell p,u64 seed,int level=0){
        if(p.y<0)return Lantern(p,seed,level).make();
        if(p.y)return Sluice(p,seed,level).make();
        auto ch=Fabric(p,seed,level).make();
        if(level<2)Inspection::assign(ch,seed);
        return ch;
    }
    Chunk& get(Cell p){
        auto it=chunks.find(p);
        if(it==chunks.end())it=chunks.emplace(p,build(p,seed)).first;
        return it->second;
    }
    void reset(u64 k,Cell base={}){
        seed=k;origin=base;chunks.clear();near.clear();targets.clear();linen.clear();fields.clear();halls.clear();shafts.clear();freight.clear();scouts.clear();cutters.clear();lifts.clear();bales.clear();porters.clear();wheels.clear();presses.clear();sorters.clear();spindles.clear();
        cars.clear();staticNear=staticTargets=0;sampled={1.e9f,0,0};
    }
    void moving(V pos,double clock,double last){
        near.erase(near.begin()+staticNear,near.end());
        targets.erase(targets.begin()+staticTargets,targets.end());
        auto add=[&](Frame3 pose,Solid item){
            auto s=item.placed(pose);
            if(s.near(pos,25.f))targets.push_back(s);
            if(s.near(pos,9.f))near.push_back(s);
        };
        for(const auto& f:freight){
            if(len2(f.pose.point(f.at(clock))-pos)>sq(50.f))continue;
            auto emit=[&](Solid item){add(f.pose,item);};
            f.solidParts(clock,last,emit);
            f.joints(clock,last,emit);
        }
        for(const auto& shaft:shafts){
            Lamplighter::traffic(shaft,clock,shaft.pose.local(pos),39.f,[&](const Lamplighter& f,int i,Frame3,float d){
                f.parts(clock,last,i,d<29.f,[&](Solid s){add(shaft.pose,s);});
            });
        }
        cars.clear();
        Tramway::traffic(origin,pos,clock,last,seed,84.f,[&](Tramway::Car car){
            cars.push_back(car);
            car.parts([&](const Solid& item){add({},item);});
        });
        Siphon::traffic(origin,pos,clock,last,36.f,[&](const Siphon::Coach& c){
            add({},c.hull());
        });
        for(const auto& chain:spindles)chain.parts(clock,last,[&](Solid s){add(chain.pose,s);});
        for(const auto& chain:sorters)chain.parts(clock,last,[&](Solid s){add(chain.pose,s);});
        for(const auto& press:presses)press.parts(clock,last,[&](Solid s){add(press.pose,s);});
        for(const auto& bale:bales)bale.parts(clock,last,[&](Solid s){add(bale.pose,s);});
        for(const auto& wheel:wheels)wheel.parts(clock,last,[&](Solid s){add(wheel.pose,s);});
        for(const auto& cart:porters)cart.parts(clock,last,[&](Solid s){add(cart.pose,s);});
        for(const auto& car:lifts)car.parts(clock,last,[&](Solid s){add(car.pose,s);});
        for(const auto& mill:cutters)mill.parts(clock,last,[&](Solid s){add(mill.pose,s);});
        for(const auto &unit:scouts)unit.parts(clock,last,[&](Solid s){add(unit.pose,s);});
    }
    void refresh(V pos,bool force=false){
        if(!force && len2(pos-sampled)<sq(4.f))return;
        sampled=pos;
        near.clear();targets.clear();linen.clear();fields.clear();halls.clear();shafts.clear();freight.clear();scouts.clear();cutters.clear();lifts.clear();bales.clear();porters.clear();wheels.clear();presses.clear();sorters.clear();spindles.clear();
        auto visit=[&](Cell id,Frame3 frame){
            V q=frame.local(pos);
            if(fabsf(q.x)>112||fabsf(q.z)>144)return;
            auto &ch=get(id);
            for(const auto& s:ch.sites)if(s.type==Monument::Drying&&len2(s.at-q)<sq(s.size+s.dims.x+6.f)){
                Linen::pieces(s,[&](Linen towel){
                    if(len2(towel.pin.p-q)<sq(8.4f)){
                        towel.pin=frame*towel.pin;
                        linen.push_back(towel);
                    }
                });
            }
            for(const auto& room:ch.halls)halls.emplace_back(room,frame);
            if(ch.inspector&&len2(ch.inspector.middle()-q)<sq(51.f))scouts.emplace_back(ch.inspector,frame);
            for(const auto& mill:ch.cutters)cutters.emplace_back(mill,frame);
            for(const auto& chain:ch.spindles)spindles.emplace_back(chain,frame);
            for(const auto& chain:ch.sorters)sorters.emplace_back(chain,frame);
            for(const auto& cart:ch.porters)porters.emplace_back(cart,frame);
            for(const auto& press:ch.presses)presses.emplace_back(press,frame);
            for(const auto& wheel:ch.wheels)wheels.emplace_back(wheel,frame);
            for(const auto &lift:ch.lifts)lifts.emplace_back(lift,frame);
            for(const auto &bale:ch.bales)bales.emplace_back(bale,frame);
            if(ch.activeFreight)freight.emplace_back(ch.route,frame);
            auto add=[&](const Solid& s){
                if(!s.near(q,28.f))return;
                auto t=s.placed(frame);
                targets.push_back(t);
                if(s.near(q,10.5f))near.push_back(t);
            };
            for(const auto &s:ch.shapes)add(s);
            for(const auto &s:ch.fittings)add(s);
            for(auto &road:ch.roads)road.pieces(q,27.f,add);
            for(auto f:ch.fields){
                if(len2(reject(f.at-q,f.axis))<sq(f.silk?82.f:38.f)&&fabsf(dot(f.at-q,f.axis))<f.height+37.f){
                    f.at=frame.point(f.at);f.axis=frame.b*f.axis;f.outlet=frame.b*f.outlet;
                    fields.push_back(f);
                }
            }
        };
        Cell mid=Fold::nearest(origin,pos);
        for(int x=-1;x<=1;x++)for(int z=-2;z<=2;z++){
            Cell id={mid.x+x,0,mid.z+z};
            visit(id,Fold::frame(origin,id));
        }
        Weir::patches(origin,pos,31.f,seed,visit);
        Cradle::patches(origin,pos,31.f,seed,visit);
        Cradle::nearby(origin,pos,84.f,seed,[&](const Cradle& c,Frame3 root){
            V mid{0,c.floor+.5f*c.height,c.datum};
            Enclosure shade{mid,{c.reach+3.f,.5f*c.height+3.f,c.spanZ+2.8f},
                {.113f,.297f,.292f},.96f,mid,0,false,false,0,true,c.radius};
            halls.emplace_back(shade,root);
            // The shadow and shelter of a through-shaft reach both lower
            // streets. They are outside its rotating gravity field.
            for(float side:{-1.f,1.f}){
                V seat=mid+Y*(side*(.5f*c.height+36.17f));
                if(fabsf(root.local(pos).y-seat.y)>118.f)continue;
                Enclosure foyer{seat,{c.reach+2.317f,37.913f,c.spanZ+1.572f},
                    {.252f,.214f,.18f},.68f};
                halls.emplace_back(foyer,root);
            }
            shafts.emplace_back(c,root);
        });
        staticNear=near.size();staticTargets=targets.size();
        if(chunks.size()>185){
            std::erase_if(chunks,[&](const auto& pair){
                if(pair.first.y)return len2(placement(origin,pair.first,seed).p-pos)>sq(240.f);
                auto d=pair.first-mid;
                return std::abs(d.x)>4||std::abs(d.z)>5;
            });
        }
    }
};
} // namespace gs
