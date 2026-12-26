#pragma once
#include "blocks.hpp"
#include <unordered_map>
#include <functional>
#include <string>
namespace gs {
// Geometry is local to its address. Only the short-lived collision set uses the
// runner's frame, keeping 32-bit vertex precision even after a very long run.
class City {
public:
    u64 seed=homeSeed;
    Cell origin{};
    std::unordered_map<Cell,Chunk,Hasher> chunks;
    std::vector<Solid> near,targets;
    std::vector<Hauler> freight;
    std::vector<Scout> scouts;
    size_t staticNear=0,staticTargets=0;
    std::vector<Field> fields;
    std::vector<Braid> guides;
    V sampled{1.e9f,0,0};
    Chunk& get(Cell p){
        auto it=chunks.find(p);
        if(it==chunks.end())it=chunks.emplace(p,Planner(p,seed).make()).first;
        return it->second;
    }
    void reset(u64 k,Cell base={}){
        seed=k;origin=base;chunks.clear();near.clear();targets.clear();fields.clear();guides.clear();freight.clear();scouts.clear();staticNear=staticTargets=0;sampled={1.e9f,0,0};
    }
    void moving(V pos,double clock,double last){
        near.erase(near.begin()+staticNear,near.end());
        targets.erase(targets.begin()+staticTargets,targets.end());
        auto add=[&](Solid piece){
            if(piece.near(pos,24.f))targets.push_back(piece);
            if(piece.near(pos,9.f))near.push_back(piece);
        };
        for(const auto &route:freight){
            if(len2(route.at(clock)-pos)>sq(50.f))continue;
            route.solidParts(clock,last,add);
            route.joints(clock,last,add);
        }
        for(const auto &unit:scouts)unit.parts(clock,last,add);
    }
    void refresh(V pos,bool force=false){
        if(!force && len2(pos-sampled)<sq(4.f))return;
        sampled=pos;
        near.clear();targets.clear();fields.clear();guides.clear();freight.clear();scouts.clear();
        Cell main=sector(pos);
        for(int x=-2;x<=1;x++)for(int z=-1;z<=2;z++)for(int y=-2;y<=2;y++){
            Cell delta=main+Cell{x,y,z};
            auto &chunk=get(origin+delta);
            V shift=offset(delta);
            if(inspected(chunk.id,seed)&&len2(chunk.hub+shift-pos)<sq(49.f))scouts.push_back(makeScout(chunk.hub+shift,chunk.id,seed));
            if(chunk.activeFreight){
                auto route=chunk.route;
                route.shift=shift;
                freight.push_back(route);
            }
            for(auto &s:chunk.shapes){
                if(s.near(pos-shift,26.f)){
                    targets.push_back(s);targets.back().c+=shift;
                }
                if(!s.near(pos-shift,17.f))continue;
                near.push_back(s);near.back().c+=shift;
            }
            for(auto &road:chunk.roads){
                road.pieces(pos-shift,21.f,[&](Solid s){
                    s.c+=shift;
                    if(s.near(pos,21.f))targets.push_back(s);
                    if(s.near(pos,9.5f))near.push_back(s);
                });
            }
            for(auto guide:chunk.guides){
                guide.start+=shift;
                if(guide.near(pos,8))guides.push_back(guide);
            }
            for(auto f:chunk.fields){
                f.at+=shift;
                if(len2(reject(f.at-pos,Y))<sq(25.f)&&fabsf(f.at.y-pos.y)<70)fields.push_back(f);
            }
        }
        staticNear=near.size();staticTargets=targets.size();
        if(chunks.size()>470){
            std::erase_if(chunks,[&](const auto& pair){
                auto d=pair.first-origin-main;
                return std::abs(d.x)>3||std::abs(d.z)>3||std::abs(d.y)>3;
            });
        }
    }
};
} // namespace gs
