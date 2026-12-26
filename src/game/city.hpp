#pragma once
#include "machine.hpp"
#include <unordered_map>
#include <functional>
#include <string>

namespace gs {
constexpr u64 homeSeed=73031;
enum Mark : unsigned { Plain=0, Lane=1, Climb=2, Under=4, Lip=8, Rail=16, Station=32, Side=64, Spine=128, Reverse=256, Viaduct=512, Pylon=1024, Drum=2048, Block=4096, Dock=8192, Track=16384 };
struct Field { V at; float radius, height; unsigned type; };
enum class Monument:unsigned { Aerial,Turbine,Arcade,Spindle,Intake,Cooling,Shutter,Switch };
struct Site {Monument type;V at;Basis frame;float size;u64 key;};
struct Chunk {
    Cell id{};
    u64 key{};
    std::vector<Solid> shapes;
    std::vector<Field> fields;
    std::vector<Site> sites;
    bool activeFreight=false;
    Hauler route{};
    V hub{};
    int district{};
};
inline int district(Cell c,u64 seed){
    // A warped neighbourhood map keeps the individual blocks of a ward together.
    auto q=[](i64 a,int n){return (a+(a<0?1-n:0))/n;};
    Cell ward{q(c.x+1,3),q(c.y,2),q(c.z+1,3)};
    if(ward==Cell{})return 0;
    if(c== -CZ-CZ||c== -CZ-CZ-CZ)return 2;
    if(c==CX+CX)return 4;
    if(c== -CY)return 3;
    if(c== CY+CY)return 5;
    return 1+int(hashCell(ward,seed)%5);
}
constexpr const char *wardName[]={"Intake Nine","Lacquer Works","Cold Exchange","Rain Archive","Kiln District","Night Ferry"};
inline V hubOffset(Cell c,u64 seed){
    if(c==Cell{} || c== -CZ)return {};
    Rng rnd{hashCell(c,seed+117)};
    if(trench(c,seed)||trench(c+CZ,seed))
        return {rnd.range(-4.5f,1.8f),rnd.range(-3.25f,3.25f),rnd.range(-3,3)};
    return {rnd.range(-12.f,12.f),rnd.range(-5.f,5.f),rnd.range(-12.f,12.f)};
}
inline V hubLocal(Cell c,Cell origin,u64 seed){return offset(c-origin)+hubOffset(c,seed);}

struct Planner {
    u64 seed;
    Chunk ch;
    Rng rng;
    Planner(Cell c,u64 k):seed(k),rng{hashCell(c,k+8)}{
        ch.id=c; ch.key=hashCell(c,k); ch.hub=hubOffset(c,k); ch.district=district(c,k);
    }
    void box(V p,V size,Kind kind=Kind::Concrete,unsigned flags=0,Basis b={}){
        ch.shapes.emplace_back(p,size,b,kind,flags);
    }
    void plank(V a,V b,float width,float depth,Kind kind=Kind::Plate,unsigned flags=Lane){
        V d=b-a; Basis base=Basis::along(d);
        box((a+b)*.5f-base.y*(depth*.5f),{width,depth,len(d)+.035f},kind,flags,base);
    }
    void start(){
        // Local teaching line. Each technique also has a slower way around it.
        plank({0,.006f,-7.92f},{0,.006f,-15},7,.95f,Kind::Concrete,Lane|Lip);
        plank({0,-.15f,-18.8f},{0,-.15f,-40},6.4f,.75f,Kind::Plate,Lane|Lip);
        box({-.8f,.32f,-24.7f},{4.55f,.94f,.78f},Kind::Vault,Climb);
        box({0,1.65f,-33.4f},{4.3f,1.08f,1.8f},Kind::Gate,Under);
        for(float s:{-1.f,1.f})
            box({1.94f*s,.85f,-33.4f},{.34f,2.1f,1.8f},Kind::Hull);
        box({-1.33f,.65f,-46.2f},{.76f,6.3f,19.8f},Kind::Wall,Climb|Rail);
        plank({0,-.55f,-53.2f},{0,-.55f,-64.f},6.7f,1.1f,Kind::Grate,Lane|Lip);
        plank({0,-.55f,-64},{0,.013f,-70.f},6.7f,.9f);
        plank({0,.013f,-70.f},{0,.018f,-75.f},6.7f,.9f);
        plank({2.1f,-.15f,-36.f},{6.7f,-1.9f,-44.8f},2.6f,.5f,Kind::Grate,Side);
        plank({6.7f,-1.9f,-44.7f},{5.4f,-1.9f,-52.4f},2.6f,.42f,Kind::Grate,Side);
        plank({5.4f,-1.9f,-52.3f},{1.7f,-.55f,-57.2f},2.6f,.5f,Kind::Grate,Side);
        // East and west wings give a running start without a compulsory lesson.
        box({-7,2.25f,-9},{1,8.9f,15.f},Kind::Wall,Climb|Rail);
        plank({-6.8f,2.5f,-20},{-6.8f,2.5f,-33.2f},3.9f,1.2f,Kind::Plate,Side|Lip);
        box({7.8f,1.f,-19.1f},{6.8f,2.3f,6.8f},Kind::Plate,Side);
        plank({7.8f,2.15f,-19.f},{12,5.5f,-33},3.7f,.8f,Kind::Grate,Side);
        box({11.8f,4.7f,-36.2f},{6.8f,1.6f,8.2f},Kind::Plate,Side);
    }
    void practice(){
        // Walk straight to the first crossing or take the arch on the left.
        // The arch is dimensioned for two 90-degree binds plus an upright exit.
        plank({-5.6f,-.082f,.68f},{-15.f,-.06f,-.26f},5.5f,.78f,Kind::Plate,Side);
        box({-13.7f,-.67f,-12.7f},{8.f,1.24f,26.3f},Kind::Concrete,Side|Reverse);
        box({-17.8f,5.05f,-14.f},{1.f,10.6f,26.f},Kind::Wall,Reverse|Rail);
        box({-12.9f,10.68f,-18.4f},{10.85f,1.55f,35.f},Kind::Plate,Reverse);
        box({-10.f,5.1f,-30.85f},{.84f,9.76f,10.2f},Kind::Wall,Reverse|Climb);
        box({-13.65f,.27f,-36.65f},{9.65f,1.3f,12.7f},Kind::Floor,Side);
        plank({-13.65f,.92f,-41.5f},{-12.f,3,-50},3.6f,.63f,Kind::Grate,Side);
        plank({-12.f,3,-50},{-5.6f,-.074f,-73.42f},4.85f,.92f,Kind::Plate,Side);
        ch.fields.push_back({{-13.5f,.69f,-39.f},6.f,12.f,1});
        ch.sites.push_back({Monument::Turbine,{24.35f,23.1f,-74.3f},Basis::along({-.235f,0,.971f}),14.2f,ch.key});
        ch.sites.push_back({Monument::Aerial,{-22.f,-7,-5.f},{},1.9f,ch.key+1});
    }
    void link(Cell delta){
        V a=ch.hub,b=hubLocal(ch.id+delta,ch.id,seed);
        V inward=norm(reject(b-a,Y));
        if(ch.id== -CX && delta==CX){
            V bend={55.f,-.67f,5.85f};
            plank(a+inward*5.82f,bend,5.1f,.92f,Kind::Concrete,Side);
            plank(bend,{74.f,-.055f,3.83f},4.04f,.71f,Kind::Plate,Side);
            return;
        }
        a+=inward*5.82f-Y*.014f;
        b-=inward*5.82f+Y*.014f;
        Rng r{hashCell(ch.id,seed+(delta.x?997:1101))};
        Basis frame=Basis::along(b-a);
        V left=frame.x,forward=frame.z,flat=norm(reject(forward,Y));
        float length=len(b-a);
        auto at=[&](float s,float across=0.f,float rise=0.f){return a+forward*s+left*across+Y*rise;};
        float width=r.range(3.45f,7.8f), drop=r.range(.45f,2.3f);
        int style=r.pick(8);
        if(trench(ch.id,seed)&&delta== -CZ)style=r.chance(.6f)?1:5;
        if(ch.id==Cell{} && delta==CX)style=4;
        if(ch.id== -CZ && delta== -CZ)style=2;
        Kind material=r.chance(.46f)?Kind::Plate:Kind::Concrete;
        auto strip=[&](V from,V to,float w,Kind k,unsigned tags=Lane|Lip){
            plank(from,to,w,drop,k,tags);
        };
        float mid=length*r.range(.42f,.58f);
        float s=r.side();
        if(style==0 || style==1){
            float cut=mid+r.range(-6,4);
            float gap=r.range(3,6.4f);
            strip(a,at(cut),width,material);
            strip(at(cut+gap),b,width*.91f,material);
            float height=r.range(.78f,1.35f);
            box(at(cut-10,-s*width*.13f,height*.45f),{width*.73f,height,1.1f},Kind::Vault,Climb,frame);
            if(style==1){
                Basis tilt=Basis::along(flat).turn(flat,s*r.range(.025f,.165f));
                box(at(cut+2,s*(width*.5f+.28f),.5f),{.9f,7.4f,22.f},Kind::Wall,Climb|Rail,tilt);
            }
        }else if(style==2){
            float shift=s*r.range(3.2f,8.f);
            float lift=r.range(2.2f,5.f);
            V top=at(mid,shift,lift);
            strip(a,top-flat*1.4f,width,material);
            strip(top+flat*1.4f,b,width*.87f,Kind::Grate);
            strip(at(9),at(mid,-shift*.9f,-2.2f),width*.53f,Kind::Plate,Side);
            strip(at(mid,-shift*.9f,-2.2f),at(length-9),width*.53f,Kind::Plate,Side);
        }else if(style==3){
            strip(a,at(mid-6),width,material);
            strip(at(mid+6),b,width,material);
            for(float side:{-1.f,1.f}){
                auto bank=Basis::along(flat).turn(flat,side*r.range(-.05f,.18f));
                box(at(mid,side*2.15f,.5f),{.9f,6.8f,22.f},Kind::Wall,Climb|Rail,bank);
            }
            strip(at(mid-11,2.4f),at(mid,6.6f,-2),2.6f,Kind::Grate,Side);
            strip(at(mid,6.6f,-2),at(mid+11,2.4f),2.6f,Kind::Grate,Side);
        }else if(style==4){
            float high=r.range(2.8f,5.7f);
            strip(a,at(mid-4,0,high),width,Kind::Grate);
            strip(at(mid+1,0,high-1),b,width,material);
            for(int i=0;i<3;i++){
                float sideLen=s*(width*.6f+2.6f);
                V p=at(mid-12+12*i,sideLen,high-1+i*1.1f);
                box(p-Y,{4.7f,2.f,8.8f},Kind::Plate,Side,frame);
            }
        }else if(style==5){
            int n=r.integer(3,5);
            float step=length/n;
            V p=a;
            for(int i=0;i<n;i++){
                V q=i==n-1?b:at((i+1)*step,r.range(-2.6f,2.6f),r.range(-1.25f,1.25f));
                strip(p+(i?flat*1.7f:zero),q-(i<n-1?flat*1.8f:zero),width*r.range(.8f,1.3f),material);
                p=q;
            }
        }else{
            strip(a,b,width,material,Lane);
            int n=style==6?r.integer(1,3):1;
            for(int i=1;i<=n;i++){
                float pos=length*i/(n+1.f);
                float w=width*.65f;
                if(style==6){
                    box(at(pos,-s*width*.16f,.54f),{w,1.1f,r.range(.5f,1.6f)},Kind::Vault,Climb,frame);
                    s=-s;
                }else{
                    box(at(pos,0,1.98f),{w,1.42f,3.35f},Kind::Gate,Under,frame);
                    for(float side:{-1.f,1.f})box(at(pos,(w*.5f)*side,1.f),{.25f,2.6f,3.35f},Kind::Hull,0,frame);
                }
            }
        }
        if(r.chance(.54f)){
            float dx=-s*(width*.5f+3.5f);
            float lift=r.range(-3.f,1.9f);
            V pivot=at(mid,dx,lift);
            plank(at(6),pivot,r.range(1.4f,2.7f),.48f,Kind::Grate,Side);
            plank(pivot,at(length-6),r.range(1.5f,3.6f),.48f,Kind::Grate,Side);
        }
    }
    void addWard(V focus,float sx,float sz,int profile){
        Rng r{ch.key+266};
        int ward=ch.district;
        V h=ch.hub;
        auto site=[&](Monument type,V p,V normal,float scale){
            ch.sites.push_back({type,p,Basis::along(normal),scale,hash64(ch.key+ch.sites.size())});
        };
        V nearFace=focus-Z*(sz*.5f);
        bool first=ch.id==Cell{}||ch.id== -CZ;
        if(!first&&r.chance(.42f)){
            float high=r.range(10,17);
            V a=h+V{-r.range(8,13),high,-r.range(7,12)};
            V b=a+V{r.range(-5,6),r.range(-2,4),-r.range(19,38)};
            plank(a,b,r.range(5,11),r.range(.57f,2.6f),Kind::Concrete,Reverse);
            V wall=a+V{-1,0,-3.5f};
            box(wall-Y*(high*.5f),{1.35f,high,8.f},Kind::Wall,Reverse|Rail);
        }
        if(ward==0){
            if(!first&&r.chance(.52f))
                site(Monument::Turbine,nearFace+Y*r.range(12,25),-Z,std::min(sx*.5f,r.range(6,11)));
            if(r.chance(.44f))site(Monument::Aerial,focus-X*(sx*.5f+2.f)+Y*18,X,r.range(1.5f,3));
        }else if(ward==1){
            float length=r.range(15,38),d=r.range(5,9);
            V ledge=nearFace+Y*r.range(9,17)-Z*4;
            box(ledge,{length,2.2f,d},Kind::Plate,Side);
            site(Monument::Shutter,ledge+Y*1.13f-Z*d*.5f,-Z,length);
            for(float k:{-1.f,1.f})box(ledge+X*k*(length*.48f)+Y*7,{.98f,16,d},Kind::Hull,Pylon);
        }else if(ward==2){
            // Condenser vaults form a line of open arches along the north road.
            float along=r.range(9,15);
            V start=h-Z*along;
            float side=r.range(8,13);
            float tall=r.range(12,22);
            auto end=hubLocal(ch.id-CZ,ch.id,seed);
            Basis b=Basis::along(reject(end-h,Y));
            V roof=start+b.z*20+Y*tall;
            box(roof,{2*side+2.1f,1.94f,44},Kind::Concrete,Reverse,b);
            for(int j=0;j<5;j++){
                V at=start+b.z*(j*10.f);
                for(float k:{1.f,-1.f})box(at+b.x*k*side+Y*(tall*.5f),{1.55f,tall+1.7f,1.64f},Kind::Hull,Pylon,b);
            }
            site(Monument::Arcade,start+Y*tall,b.z,side);
        }else if(ward==3){
            site(Monument::Cooling,focus+X*(sx*.5f+1.1f)+Y*25,X,r.range(5,11));
            V dock=nearFace+Y*1.5f-Z*5.4f;
            box(dock,{sx*.78f,2.2f,9.4f},Kind::Plate,Side);
            box(dock-Y*9.f,{sx*.56f,16.f,7},Kind::Hull,Drum);
        }else if(ward==4){
            V p=nearFace+V{0,18,-4.f};
            site(Monument::Spindle,p,-Z,std::clamp(sx*.49f,5.5f,9.4f));
            for(float u:{-1.f,1.f})
                box(p+X*(u*(sx*.51f+1.25f)),{1.8f,37,2.8f},Kind::Hull,Pylon);
        }else{
            V pivot=nearFace+Y*20.f;
            site(Monument::Switch,pivot,-Z,sx);
            box(pivot-Z*6.5f,{sx+6.f,2.6f,14.f},Kind::Plate,Reverse|Side);
            for(int i=0;i<3;i++){
                V p=h+V{r.range(10,16),r.range(8,21),float(-14-13*i)};
                box(p,{5.f,1.1f,9.f},Kind::Plate,Side|Lip);
            }
        }
        V leftEdge=focus-X*(sx*.5f+2);
        if(profile==0||profile==4)site(Monument::Intake,leftEdge+Y*11,-X,std::min(7.f,sz*.36f));
        if(r.chance(.42f)){
            V base=nearFace+Y*r.range(25,39);
            float width=std::min(sx*.35f,6.f);
            V end=base-Z*r.range(15,26);
            plank(base,end,width,r.range(1,4),Kind::Plate,Side|Reverse);
            box(end-Y*1.3f,{width+1.65f,2.6f,7.f},Kind::Hull,Block);
        }
    }
    void railLine(){
        Hauler load=hauler(ch.id,seed);
        ch.activeFreight=hasFreight(ch.id,seed);
        ch.route=load;
        bool home=ch.id==Cell{};
        float top=load.rise-.28f;
        if(ch.activeFreight){
            V a=load.local(0,top,-5.3f),b=load.local(0,top,-65.4f);
            box(a-Y*.71f,{10.f,1.42f,7.5f},Kind::Plate,Side|Lip|Dock);
            box(b-Y*.71f,{10.f,1.42f,8.4f},Kind::Plate,Side|Lip|Dock);
            plank(ch.hub+V{5.82f,-.026f,-2.1f},a-X*4.98f-Y*.012f,4.3f,.74f,Kind::Grate,Side|Dock);
            V exit=hubLocal(ch.id-CZ,ch.id,seed);
            plank(b-X*4.98f-Y*.012f,exit+V{5.34f,-.092f,4.38f},4.6f,1.12f,Kind::Plate,Side|Dock);
            if(home){
                plank({11.8f,5.5f,-36.2f},{17.88f,5.91f,-36.2f},5.57f,.85f,Kind::Plate,Side|Dock|Lip);
            }
            for(float k:{-1.f,1.f}){
                V p=load.local(k*load.rail(),load.bed,-35.5f);
                box(p-Y*1.6f,{3.84f,3.2f,61.8f},Kind::Plate,Track);
            }
            for(int j=0;j<5;j++){
                V p=load.local(0,load.bed-3.5f,-9.1f-13.1f*j);
                box(p,{2*load.rail()+6,1.43f,1.4f},Kind::Concrete,Track);
            }
        }else if((ch.key&3)==0){
            V a=load.local(0,top,-14.3f),b=load.local(-2,top-2,-54.f);
            plank(a,b,9.15f,3.44f,Kind::Plate,Side|Reverse);
            plank(ch.hub+V{4.3f,0,-4.f},a+Z,4,.57f,Kind::Grate,Side);
            ch.sites.push_back({Monument::Shutter,b+Z*4.f,Basis::along(Z),9.6f,ch.key+17});
        }
    }
    Chunk make(){
        auto &c=ch.id;
        bool home=c==Cell{};
        float w=home?16.f:rng.range(12.f,22.f),d=home?16.f:rng.range(12.f,23.f);
        if(c== -CZ){w=18.f;d=18.f;}
        float h=rng.range(2.5f,8.4f);
        box(ch.hub-Y*h*.5f,{w,h,d},Kind::Floor,Station);
        if(home){start();practice();}else link(-CZ);
        link(CX);
        // Paired shafts occupy the same horizontal address on neighbouring strata.
        V dock=ch.hub+V{w*.285f,0,d*.285f};
        if(home || c== -CZ || rng.chance(.54f)){
            ch.fields.push_back({dock,2.25f,49.f,0});
        }
        bool lowGravity=rng.chance(.3f);
        if(!home && (lowGravity||c== -CZ))ch.fields.push_back({ch.hub+V{.5f,-.5f,-1.3f},12.f,10.f,1});
        V mast=ch.hub+V{-w*.41f,0,d*.41f};
        box(mast+Y*3.6f,{1.1f,7.2f,1.1f},Kind::Signal,Station);
        // Large blocks sit inside the plazas, leaving runner corridors clear.
        auto column=[&](Cell layer){
            Rng r{hashCell(layer,seed+293)};
            return V{r.range(33,47),r.range(-4,4),r.range(33,47)};
        };
        bool works=trench(c+CZ,seed);
        if(trench(c,seed))railLine();
        V focus=column(c);
        V tip=column(c+CY)+Y*span.y;
        int profile=rng.pick(6);
        float sx=rng.range(10,26),sz=rng.range(12,23);
        if(works){
            focus.x=52.8f;tip.x=52.8f;
            sx=13.4f;sz=std::min(sz,18.1f);
        }
        V low=focus-Y*3.f;
        V high=tip+Y*2;
        if(profile==0)high.y-=rng.range(13,23);
        if(profile==1)low.y+=rng.range(11,23);
        box((low+high)*.5f,{sx,high.y-low.y,sz},Kind::Hull,Spine);
        int count=rng.integer(2,5);
        for(int i=0;i<count;i++){
            float s=works?1.f:rng.side();
            V p=focus+V{s*(sx*.5f+rng.range(1.5f,6.f)),rng.range(1,36),rng.range(-sz*.52f,sz*.52f)};
            V size{rng.range(4,11),rng.range(3,20),rng.range(4,16)};
            // Preserve a through-lane on either side of the block, including
            // the free space above the roofs on the neighbouring address.
            p.x=std::clamp(p.x,(works?44.f:20.5f)+size.x*.5f,59.5f-size.x*.5f);
            box(p,size,Kind::Hull,(i==0?unsigned(Spine):0u));
        }
        // Catwalks spiral between the column's skirts and the local interchange.
        if(profile!=5&&!works){
            V balcony=V{focus.x-sx*.5f-3.f,rng.range(2.8f,7.1f),focus.z-sz*.5f-4.f};
            V corner=ch.hub+V{w*.45f,-.09f,d*.44f};
            plank(corner,balcony,rng.range(2,4.6f),.65f,Kind::Grate,Side);
            box(balcony-Y*.8f,{9.f,1.6f,10.f},Kind::Plate,Side);
            V sideDeck=balcony+V{sx*.75f,3.9f,0};
            plank(balcony,sideDeck,4.f,.65f,Kind::Plate,Side);
            plank(sideDeck,sideDeck+V{0,4,sz+10},3.25f,.9f,Kind::Grate,Side);
        }
        if(!works)addWard(focus,sx,sz,profile);
        else{
            V face=focus-X*(sx*.5f+.24f)+Y*15;
            ch.sites.push_back({Monument::Intake,face,Basis::along(-X),6.f,ch.key+2});
            for(int j=0;j<3;j++){
                V p=face+Y*(j*11.f-11.f)-X*2.15f;
                box(p,{5.24f,.93f,sz+4.35f},Kind::Plate,Side|Reverse);
            }
        }
        return std::move(ch);
    }
};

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
    V sampled{1.e9f,0,0};
    Chunk& get(Cell p){
        auto it=chunks.find(p);
        if(it==chunks.end())it=chunks.emplace(p,Planner(p,seed).make()).first;
        return it->second;
    }
    void reset(u64 k,Cell base={}){
        seed=k;origin=base;chunks.clear();near.clear();targets.clear();fields.clear();freight.clear();scouts.clear();staticNear=staticTargets=0;sampled={1.e9f,0,0};
    }
    void moving(V pos,double clock,double last){
        near.erase(near.begin()+staticNear,near.end());
        targets.erase(targets.begin()+staticTargets,targets.end());
        for(const auto &route:freight){
            if(len2(route.at(clock)-pos)>sq(50.f))continue;
            route.solidParts(clock,last,[&](Solid piece){
                if(piece.near(pos,24.f))targets.push_back(piece);
                if(piece.near(pos,9.f))near.push_back(piece);
            });
        }
    }
    void refresh(V pos,bool force=false){
        if(!force && len2(pos-sampled)<sq(4.f))return;
        sampled=pos;
        near.clear();targets.clear();fields.clear();freight.clear();scouts.clear();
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
