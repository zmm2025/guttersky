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
    for(u64 seed:{homeSeed,homeSeed+174})for(Cell cell:{Cell{},-CZ,CX-CZ,-CZ-CZ,CX-CZ-CZ,CZ,Cell{-5,0,-21},Cell{4,0,-45}}){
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
    printf("%d streamed meshes, %zu vertices, %d differences\n",accepted,vertices,failures);
    // Destruction is safe with work still outstanding.
    worker.submit({},homeSeed,0);
    return failures||accepted!=64;
}
