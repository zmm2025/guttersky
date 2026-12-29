#pragma once
#include "machine.hpp"
#include "lift.hpp"
#include "cutter.hpp"
#include "fold.hpp"
#include "roads.hpp"

namespace gs {
constexpr u64 homeSeed=73031;
enum Mark : unsigned {
    Plain=0, Lane=1, Climb=2, Under=4, Lip=8, Rail=16, Station=32, Side=64,
    Spine=128, Reverse=256, Viaduct=512, Pylon=1024, Drum=2048, Block=4096, Dock=8192,
    Track=16384, Shop=32768, Bay=65536, Steam=131072, Overlook=262144, Flue=524288,
    Lift=1048576, Intake=2097152, Band=4194304, Laundry=8388608,
    Shelter=16777216, Circulation=33554432, Branch=67108864, Courtyard=134217728,
    Avenue=268435456, Main=536870912, Roof=1073741824, Relief=2147483648u
};
struct Field {
    V at;
    float radius,height;
    unsigned type;
    V axis=Y;
    float core=.72f;
    bool silk=false;
    // A duct may have a public landing above it. The offset is
    // relative to the grille, in the same frame as the air current.
    V outlet{};
};
enum class Monument:unsigned { Turbine, Fig, Flowering, Reed, Vine, Citrus, HerbBox, Sunshade, Shutter, Drying, FishShop, Glasshouse, BathSign, PantrySign, Aperture, OrchardSign, Pantry, Cuttings, PostBoxes, Express, DyeWorks, Bunting, Cataract, IntakeHall, Gazette, TypeCase, Letterpress, SaltSign,
    Watermark, Selvedge, Skein, Banner, WeaveShop, Creel, Pinion, Pattern, Jacquard, Proof, DryingBed, ServicePlate,
    Grocer, Lightwell, Gable, Roundel, Lantern, Spillway, Landing, Furnace, Kite, Chase, Tenement, Counter, Registry, Loft, Exhaust, Passage, CourtSign, CourtDoor, Ropery, HoistLip,
    LaundryWall, WashSign, Cleaners, Dispatch, Postmark, BeltPost, Condenser, StillSign, SluiceDial,
    SortingLip, Clerestory, ClockFace, FoundryBell, BellSign };
enum class MillLabel {Rise,Dock,Stairs,Packing,Pattern,Air};
enum class Finish:unsigned { Stucco, Glazed, Indigo, Wood, Onyx, Warm, Straw, Salt, Brick, Leafage, Tile, Clear, Basalt, Halite, StoneCap, CastIron, Copper, Skylight, Terrazzo, Fired, Plaster, Zinc, Shale, Plank, RedCanvas, GreenCanvas, OchreCanvas, BlueCanvas, Opal, Mullion, Gauge, RedBrick };
struct Site {
    Monument type;V at;Basis frame;float size;u64 key;V dims{};
    // Large fitted objects have a solid public face even when the shelf
    // detail has been culled. Measure from the rear of the cabinet.
    static constexpr float sash=.215f,guard=1.113f;
};
struct Line { V a,b;float sag,width; };
struct Enclosure {
    V center,half,light;
    float resonance;
    V outlet{};
    float radius=0;
    bool quarry=false,mill=false;
    int market=0;
    bool lantern=false;
    float bendRadius=0;
    bool settling=false,condensing=false,bells=false;
    float amount(V p)const{
        V d=half-abs3(p-center);
        if(radius>0&&p.y>outlet.y-8.f){
            float r=len(reject(p-outlet,Y));
            float rel=std::max(0.f,1.f-std::max(0.f,r-radius)/15.6f);
            d.y=std::min(d.y,center.y+half.y-p.y-(center.y+half.y-outlet.y)*rel*rel);
            if(r<radius)d.y=std::min(d.y,(outlet.y-p.y)*.21f);
        }
        float horizon=std::min(d.x,d.z);
        if(lantern)return ease(-4.12f,1.1f,horizon)*ease(-2.61f,.72f,d.y);
        return ease(-.35f,5.92f,horizon)*ease(0.f,1.21f,d.y);
    }
};
struct Pigment {
    u8 value=0,edge=0,reach=0;
    static Pigment make(float value,float edge){
        return {u8(sat(value)*255.f+.5f),u8(sat(edge)*255.f+.5f)};
    }
};
struct Wash {
    size_t index;
    std::array<Pigment,3> corners;
};
// The landings inside an industrial frontage are also its public
// entrance. Keep the two ends of each flight with the geometry that
// defines it, in the lot's own coordinate system.
struct PublicStair {
    std::vector<V> up,down;
    V xz{},radius{};
    // Public galleries can continue to different exits past a common flight.
    std::vector<std::vector<V>> branches;
    int cage=-1;
    V lowerStop{},upperStop{};
    std::vector<V> streetDoors;
    static constexpr float rise=3.44f;
    struct Canopy {V center{},half{},edge{},out{};} cover;
    explicit operator bool()const{return !up.empty();}
};
// Survey points on the top of a continuous stair rail, from the upper
// approach to the last post. The walking route remains on the treads.
struct StairRail {
    static constexpr unsigned tag=Main|Branch|Drum|Circulation;
    std::vector<V> crown;
    V foot{},street{};
};
// The level approach to a work surface or an opening. The clear span
// is measured along floor.x and the direction of travel along floor.z.
struct Shortcut {
    enum Passage {Counter,Shutter,Gap};
    Frame3 floor;
    float width,depth,lip;
    Passage passage;
    // A tram stop has a parallel approach along its platform edge.
    bool platform=false;
};
struct Chunk {
    Cell id{};
    u64 key{};
    std::vector<Solid> shapes,fittings;
    std::vector<Field> fields;
    std::vector<Enclosure> halls;
    std::vector<Wash> washes;
    std::vector<LiftCar> lifts;
    std::vector<BaleLift> bales;
    std::vector<Porter> porters;
    std::vector<DropForge> presses;
    std::vector<Noria> wheels;
    std::vector<Cutter> cutters;
    const char* name=nullptr;
    std::vector<ParcelHoist> sorters;
    std::vector<WarpHoist> spindles;
    std::vector<Site> sites;
    std::vector<Road> roads;
    std::vector<Line> cables;
    bool activeFreight=false;
    Scout inspector{};
    Hauler route{};
    V hub{};
    PublicStair entrance;
    std::vector<Shortcut> shortcuts;
    std::vector<StairRail> handrails;
    int district{};
};
inline int district(Cell c,u64 seed){
    auto q=[](i64 a,int n){return (a+(a<0?1-n:0))/n;};
    Cell ward{q(c.x+1,3),q(c.y,2),q(c.z+1,3)};
    if(ward==Cell{})return 0;
    if(c==-CZ-CZ||c==-CZ-CZ-CZ)return 2;
    if(c==CX+CX)return 4;
    if(c==-CY)return 3;
    if(c==CY+CY)return 5;
    return 1+int(hashCell(ward,seed)%5);
}
constexpr const char *wardName[]={"Intake Nine","Lacquer Works","Cold Exchange","Rain Archive","Kiln District","Night Ferry"};
struct Planner {
    u64 seed;
    Chunk ch;
    Rng rng;
    Planner(Cell c,u64 k):seed(k),rng{hashCell(c,k+8)}{
        ch.id=c;ch.key=hashCell(c,k);ch.district=district(c,k);
    }
    void box(V p,V size,Kind kind=Kind::Concrete,unsigned flags=0,Basis b={}){
        ch.shapes.emplace_back(p,size,b,kind,flags);
    }
    void bar(V a,V b,float w,float h,Kind k=Kind::Support,unsigned flags=0,V up=Y){
        box((a+b)*.5f,{w,h,len(b-a)},k,flags,Basis::along(b-a,up));
    }
    void tube(V a,V b,float r,Kind k=Kind::Pipe,unsigned flags=0){
        ch.shapes.push_back(Solid::cylinder(a,b,r,k,flags));
    }
    void conduit(std::initializer_list<V> nodes,float r){
        if(nodes.size()<2)return;
        const V *p=nodes.begin();
        V last=p[0];
        auto segment=[&](V a,V b,unsigned tags){
            if(len2(b-a)>.001f)tube(a,b,r,Kind::Pipe,Steam|tags);
        };
        for(size_t j=1;j+1<nodes.size();j++){
            V incoming=p[j]-p[j-1],outgoing=p[j+1]-p[j];
            float bend=std::min({r*2.28f,len(incoming)*.46f,len(outgoing)*.46f});
            V start=p[j]-norm(incoming)*bend,end=p[j]+norm(outgoing)*bend;
            segment(last,start,0);
            V prev=start;
            for(int k=1;k<=6;k++){
                float f=k/6.f;
                V q=lerp(lerp(start,p[j],f),lerp(p[j],end,f),f);
                V d=norm(q-prev);
                segment(prev-d*r*.145f,q+d*r*.145f,Branch);
                prev=q;
            }
            last=end;
        }
        segment(last,p[nodes.size()-1],0);
    }
    void plank(V a,V b,float width,float depth,Kind kind=Kind::Plate,unsigned flags=Lane){
        V d=b-a;Basis base=Basis::along(d);
        box((a+b)*.5f-base.y*(depth*.5f),{width,depth,len(d)},kind,flags,base);
    }
    void sweep(V a,V b,V c,V d,float w,float h,unsigned flags=0,float bank=0,int steps=12,Kind kind=Kind::Bend){
        ch.roads.push_back(Road::curved(a,b,c,d,w,h,kind,flags,steps,bank));
    }
    void volume(float x0,float x1,float z0,float z1,float base,float roof,Kind use,unsigned key=0,V face=Z){
        V p={(x0+x1)*.5f,(base+roof)*.5f,(z0+z1)*.5f};
        float w=fabsf(x0-x1),d=fabsf(z0-z1);
        if(fabsf(face.x)>.5f)std::swap(w,d);
        box(p,{w,roof-base,d},use,key,Basis::along(face));
    }
    void unit(V base,V size,Kind use,unsigned key=0,V face=Z){
        box(base+Y*(size.y*.5f),size,use,key,Basis::along(face));
    }
    void column(float x,float z,float start,float finish,float w,float d,unsigned flags=0){
        box({x,(start+finish)*.5f,z},{w,finish-start,d},Kind::Support,flags);
    }
    void pier(float x,float z,float base,float roof,float w,float d){
        column(x,z,base,roof,w,d,Pylon);
        box({x,roof-.54f,z},{w+1.52f,1.04f,d+.93f},Kind::Support,Bay);
    }
    void steps(V a,V b,float w,int count=0){
        float rise=b.y-a.y;
        if(count<=0)count=std::max(2,int(ceilf(rise/.21f)));
        // The contact plane meets both landings flush. Feet use the visible
        // tread above it, including the full rise of the first step.
        V d=b-a;
        Basis base=Basis::along(d);
        box((a+b)*.5f-base.y*.32f,{w,.64f,len(d)},Kind::Stair,Circulation|unsigned(count),base);
    }
    void railing(V a,V b,float h=1.03f,unsigned flags=0){
        V v=norm(b-a);
        int n=std::max(1,int(ceilf(len(b-a)/3.1f)));
        bar(a+Y*h-v*.06f,b+Y*h+v*.06f,.105f,.115f,Kind::Rail,flags);
        bar(a+Y*(.43f*h),b+Y*(.43f*h),.067f,.065f,Kind::Rail,flags|Under);
        for(int i=0;i<=n;i++){
            V p=lerp(a,b,float(i)/n);
            unit(p,{.134f,h,.14f},Kind::Rail,flags|Pylon);
        }
    }
    void lamp(V base,V arm,float height,float length){
        // A cantilever light over a loading lane, with a bare lower brace
        // rated for the hoist chains. The luminaire sits above hand height.
        V mount=base+Y*height,tip=mount+arm*length;
        unit(base,{.182f,height+1.16f,.182f},Kind::Lamp,Overlook);
        tube(mount,tip,.052f,Kind::Bar);
        V top=tip+Y*.63f;
        bar(tip,top,.1f,.1f,Kind::Girder,Steam);
        bar(mount+Y*1.05f,top,.136f,.146f,Kind::Girder);
        V hub=top-arm*.88f;
        box(hub,{.63f,.142f,1.94f},Kind::Awning,Bay,Basis::along(arm));
        box(hub-Y*.13f,{.49f,.135f,1.57f},Kind::Glazing,Main,Basis::along(arm));
    }
    void serviceLine(V a,V b,float sag,float width=.054f){
        V p=a;
        // A line is only routed between sockets with an unobstructed span.
        // The same catenary samples feed the renderer.
        for(int i=1;i<=16;i++){
            float t=i/16.f;
            V q=lerp(a,b,t)-Y*(4*sag*t*(1-t));
            V dir=norm(q-p);
            if(ray(p,dir,len(q-p),ch.shapes))return;
            p=q;
        }
        ch.cables.push_back({a,b,sag,width});
    }
    void clad(V base,V size,Finish coat,Basis b={}){
        box(base+b.y*(size.y*.5f),size,Kind::Cladding,unsigned(coat),b);
    }
    void panel(V base,Basis b,float width,float height,float depth){
        V center=base+b*V{0,height*.5f,depth*.5f};
        ch.fittings.emplace_back(center,V{width,height,depth},b,Kind::Wall);
    }
    void trim(Monument style,V base,Basis b,float height,V dimensions={}){
        ch.sites.push_back({style,base,b,height,hash64(ch.key+(ch.sites.size()+19)*211),dimensions});
    }
    void prop(Monument style,V base,Basis b,float height,V dimensions={}){
        trim(style,base,b,height,dimensions);
        if(style==Monument::Drying){
            V pole=base+b*V{0,height*.767f,.178f};
            ch.fittings.emplace_back(pole,V{dimensions.x-.097f,.055f,.064f},b,Kind::Wall);
        }
        if(style==Monument::Creel)panel(base,b,dimensions.x,height,Site::guard);
        if(style==Monument::Shutter)panel(base,b,dimensions.x,height-.215f,Site::sash);
    }
    void tree(V foot,float height,bool flowering,Basis b={}){
        tube(foot,foot+b.y*(height*.692f),.042f*height,Kind::Trunk);
        prop(flowering?Monument::Flowering:Monument::Fig,foot,b,height);
    }
    void trough(V foot,float length,float depth,float height,Basis b={},float trail=0,float size=.54f){
        box(foot+b.y*(height*.5f),{length,height,depth},Kind::Garden,0,b);
        V crown=foot+b.y*height;
        if(size>0)prop(Monument::HerbBox,crown,b,size,{length-.17f,0,depth});
        if(trail>0)prop(Monument::Vine,crown+b.z*(.5f*depth),b,trail,{length,0,0});
    }
    void turbine(V p,V axis,float radius){
        ch.sites.push_back({Monument::Turbine,p,Basis::along(axis),radius,hash64(ch.key+ch.sites.size())});
        tube(p-axis*(radius*.24f),p+axis*(radius*.278f),radius*1.07f,Kind::Power,Intake);
    }
    void blower(V p,float radius,float h,float core=.72f){
        ch.fields.push_back({p,radius,h,0,Y,core});
        tube(p-Y*2.2f,p,radius,Kind::Vent,Lift);
    }
};
} // namespace gs
