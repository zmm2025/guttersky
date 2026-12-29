#include "view/tile.hpp"
#include "view/camera.hpp"
#include "view/tile_storage.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace gs;

// Keep a second, literal occupancy map to catch overlap or a lost span
// when levels of detail arrive out of order and two gaps meet.
static bool reuse(){
    constexpr int size=9600;
    VertexRanges page(size);
    std::array<bool,size> busy{};
    std::vector<VertexRanges::Span> live;
    Rng rng{90131};
    auto release=[&](int index){
        auto [first,n]=live[index];
        page.give(first,n);
        for(int i=first;i<first+n;i++)busy[i]=false;
        live[index]=live.back();
        live.pop_back();
    };
    for(int k=0;k<30000;k++){
        if(!live.empty()&&rng.uniform()<.454f){
            release(rng.integer(0,int(live.size())-1));
            continue;
        }
        int n=3*rng.integer(1,182);
        int at=page.take(n);
        if(at<0){
            int run=0;
            for(bool b:busy){
                run=b?0:run+1;
                if(run>=n)return false;
            }
            continue;
        }
        if(at%3||at+n>size)return false;
        for(int i=at;i<at+n;i++){
            if(busy[i])return false;
            busy[i]=true;
        }
        live.push_back({at,n});
    }
    while(!live.empty())release(int(live.size()/2));
    return page.empty()&&page.take(size)==0&&page.take(3)==-1;
}

// Test the public draw ranges against direct homogeneous clipping. Put
// the block on a fold and vary the eye independently of the light map.
static bool clipping(){
    Batch batch;
    std::vector<TileSection> parts;
    V center{},half{};
    Rng rng{563611};
    for(int i=0;i<57;i++){
        V p{rng.range(-43,42),rng.range(-42,90),rng.range(-52,48)};
        for(int j=0;j<64;++j){
            V a=p+V{rng.range(-3,3),rng.range(-6,6),rng.range(-4,4)};
            batch.tri(a,a+X,a+Z,{40,40,255,i%2?u8(Steel):u8(Leaf|flexible)});
        }
    }
    TileSection::partition(batch,true,center,half,parts);
    int done=0;
    for(auto& s:parts){
        if(s.first!=done||s.count%3||s.count<=0)return false;
        done+=s.count;
        for(int i=s.first;i<done;i++){
            auto v=batch.data[i];
            V margin=s.half-abs3(s.center-v.pos);
            float pad=v.rgba.a&flexible?1.1f:0;
            if(std::min({margin.x,margin.y,margin.z})<pad)return false;
        }
    }
    if(done!=int(batch.data.size()))return false;
    int culled=0;
    for(int j=0;j<48;j++){
        Frame3 f{{411,29,-851},Basis{}.turn(X,j*.13f).turn(Y,j*.31f)};
        V eye=f.p+X*5.937f-Y*10.f;
        V dir=rotate(-Z,Y,j*.54f);
        auto proj=Lens{eye,dir,Y,71}.vp(800,512,.052f,1660,j%3==1);
        if(j%3==2){
            proj=MatrixMultiply(MatrixLookAt(eye+dir*76,eye,Y),MatrixOrtho(-26,26,-26,26,.5,182));
            eye=zero;
        }
        std::vector<bool> shown(done);
        int prev=0;
        bool ordered=true;
        int count=TileClip(proj,f,eye).ranges(parts,[&](int first,int end){
            if(first<prev||first>=end||first%3||end%3||end>done){ordered=false;return;}
            std::fill(shown.begin()+first,shown.begin()+end,true);
            prev=end;
        });
        if(!ordered||std::count(shown.begin(),shown.end(),true)!=count)return false;
        culled+=done-count;
        for(int k=0;k<done;k+=3){
            if(shown[k])continue;
            int outside=63;
            for(int corner=0;corner<3;corner++){
                V v=f.point(batch.data[k+corner].pos)-eye;
                auto q=QuaternionTransform({v.x,v.y,v.z,1.f},proj);
                outside&=(q.x>q.w)|((q.y>q.w)<<1)|((q.z>q.w)<<2)|
                         ((q.x<-q.w)<<3)|((q.y<-q.w)<<4)|((q.z<-q.w)<<5);
            }
            if(!outside)return false;
        }
    }
    TileSection::partition({},true,center,half,parts);
    return culled>0&&parts.empty()&&!len2(center)&&!len2(half);
}

int main(){
    if(!clipping()){std::puts("Incomplete street or shadow pass");return 4;}
    if(!reuse()){std::puts("Overlapping or unrecoverable vertex range");return 3;}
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
