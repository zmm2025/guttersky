#include "view/tile.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace gs;

int main(){
    TileWorker worker;
    TileGeometry expected;
    PanelCuts cuts;
    int accepted=0,failures=0;
    size_t vertices=0;
    auto until=std::chrono::steady_clock::now()+std::chrono::seconds(45);
    const Cell cells[]={Cell{},-CZ,CX-CZ,-CZ-CZ,CX-CZ-CZ,CZ,Cell{-5,0,-21},Cell{4,0,-45},
                        Cell{3,0,0},Cell{3,-1,0},Cell{3,-2,0},Cell{3,-4,0},Cell{3,-13,0},Cell{3,-27,0}};
    for(u64 seed:{homeSeed,homeSeed+174})for(Cell cell:cells){
        for(int lod:{0,1,2,3}){
            worker.submit(cell,seed,lod);
            // Requests made while a previous tile is building cannot take
            // ownership of its result, even across a change of city.
            worker.submit(cell+CZ,seed+127,3);
            Chunk ch=City::build(cell,seed,lod<2?0:lod);
            expected.bake(ch,seed,lod,cuts);
            while(worker.occupied()){
                worker.collect([&](Cell at,u64 key,int detail,const TileGeometry& g,Chunk& data){
                    const auto& a=g.mesh.data;
                    const auto& b=expected.mesh.data;
                    if(g.rotors.size()!=expected.rotors.size())++failures;
                    else for(size_t i=0;i<g.rotors.size();i++)
                        if(g.rotors[i].key!=expected.rotors[i].key||len2(g.rotors[i].at-expected.rotors[i].at))++failures;
                    if(at!=cell||key!=seed||detail!=lod||ch.key!=data.key||ch.shapes.size()!=data.shapes.size()||
                       len2(g.center-expected.center)||len2(g.half-expected.half)||a.size()!=b.size()||
                       (!a.empty()&&std::memcmp(a.data(),b.data(),a.size()*sizeof(Vertex)))){
                        printf("Mismatch at %lld %lld detail %d, %zu/%zu vertices\n",cell.x,cell.z,lod,a.size(),b.size());
                        failures++;
                    }
                    vertices+=a.size();accepted++;
                });
                if(std::chrono::steady_clock::now()>until)return 2;
                std::this_thread::yield();
            }
        }
    }
    // A fringe request is bounded even when a turn reveals a whole
    // skyline. A later request must not overwrite an uncollected strip.
    std::array<Cell,TileWorker::strip+3> strip;
    for(int i=0;i<int(strip.size());i++)strip[i]={i-1,0,-4};
    int fringe=0;
    worker.skyline(strip,homeSeed);
    worker.submit({},homeSeed+735,0);
    while(worker.occupied()){
        worker.collect([&](Cell id,u64 key,int lod,const TileGeometry& g,Chunk& ch){
            if(fringe>=TileWorker::strip||id!=strip[fringe]||key!=homeSeed||lod!=3||ch.id!=id){
                failures++;return;
            }
            expected.bake(City::build(id,key,lod),key,lod,cuts);
            const auto &a=g.mesh.data,&b=expected.mesh.data;
            if(a.size()!=b.size()||(!a.empty()&&std::memcmp(a.data(),b.data(),a.size()*sizeof(Vertex))))failures++;
            vertices+=a.size();fringe++;
        });
        if(std::chrono::steady_clock::now()>until)return 2;
        std::this_thread::yield();
    }
    if(fringe!=TileWorker::strip)failures++;
    printf("%d skyline blocks, %d streamed meshes, %zu vertices, %d differences\n",fringe,accepted,vertices,failures);
    // Destruction is safe with work still outstanding.
    worker.submit({},homeSeed,0);
    return failures||accepted!=8*std::size(cells);
}
