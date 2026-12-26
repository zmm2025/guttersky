#pragma once
#include "machine.hpp"
#include "roads.hpp"

namespace gs {
constexpr u64 homeSeed=73031;
enum Mark : unsigned {
    Plain=0, Lane=1, Climb=2, Under=4, Lip=8, Rail=16, Station=32, Side=64,
    Spine=128, Reverse=256, Viaduct=512, Pylon=1024, Drum=2048, Block=4096, Dock=8192,
    Track=16384, Shop=32768, Bay=65536, Steam=131072, Overlook=262144, Flue=524288,
    Lift=1048576, Intake=2097152, Band=4194304, Laundry=8388608,
    Shelter=16777216, Circulation=33554432, Branch=67108864, Courtyard=134217728
};
struct Field { V at; float radius, height; unsigned type; };
enum class Monument:unsigned { Aerial,Turbine,Arcade,Spindle,Intake,Cooling,Shutter,Switch };
struct Site {Monument type;V at;Basis frame;float size;u64 key;};
struct Line { V a,b;float sag,width; };
struct Chunk {
    Cell id{};
    u64 key{};
    std::vector<Solid> shapes;
    std::vector<Field> fields;
    std::vector<Braid> guides;
    std::vector<Site> sites;
    std::vector<Road> roads;
    std::vector<Line> cables;
    bool activeFreight=false;
    Hauler route{};
    V hub{};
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
inline V hubOffset(Cell c,u64 seed){
    if(c==Cell{}||c==-CZ)return {};
    Rng r{hashCell(c,seed+117)};
    return {r.range(-2.6f,2.6f),r.range(-3.25f,3.25f),r.range(-2.1f,2.1f)};
}
inline V hubLocal(Cell c,Cell origin,u64 seed){return offset(c-origin)+hubOffset(c,seed);}

// A ward occupies a vertical run of blocks. The tramway follows the contour
// between its stations. Lots, air wells and service trenches have fixed edges
// so the next storey can share the supporting columns and the same shafts.
struct Planner {
    u64 seed;
    Chunk ch;
    Rng rng;
    Planner(Cell c,u64 k):seed(k),rng{hashCell(c,k+8)}{
        ch.id=c;ch.key=hashCell(c,k);ch.hub=hubOffset(c,k);ch.district=district(c,k);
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
        box((a+b)*.5f-base.y*(depth*.5f),{width,depth,len(d)+.018f},kind,flags,base);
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
        V bias=Y*(.5f*rise/count);
        V d=b-a;
        Basis base=Basis::along(d);
        box((a+b)*.5f+bias-base.y*.32f,{w,.64f,len(d)},Kind::Stair,Circulation|unsigned(count),base);
    }
    void railing(V a,V b,float h=1.03f,unsigned flags=0){
        V v=norm(b-a);
        int n=std::max(1,int(ceilf(len(b-a)/3.1f)));
        bar(a+Y*h-v*.06f,b+Y*h+v*.06f,.105f,.115f,Kind::Rail,flags);
        bar(a+Y*(.43f*h),b+Y*(.43f*h),.067f,.065f,Kind::Rail,flags|Under);
        for(int i=0;i<=n;i++){
            V p=lerp(a,b,float(i)/n);
            unit(p,{.106f,h,.112f},Kind::Rail,flags|Pylon);
        }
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
    void turbine(V p,V axis,float radius){
        ch.sites.push_back({Monument::Turbine,p,Basis::along(axis),radius,hash64(ch.key+ch.sites.size())});
        tube(p-axis*(radius*.24f),p+axis*(radius*.278f),radius*1.07f,Kind::Power,Intake);
    }
    void blower(V p,float radius,float h){
        ch.fields.push_back({p,radius,h,0});
        tube(p-Y*2.2f,p,radius,Kind::Vent,Lift);
    }
    void resonator(V p,float radius){
        ch.fields.push_back({p,radius,9.5f,1});
        for(float side:{-1.f,1.f}){
            V q=p+X*(side*radius);
            unit(q,{.66f,4.65f,1.17f},Kind::Power,Reverse);
            unit(q+Y*4.52f-X*(side*.44f),{1.62f,.43f,1.21f},Kind::Power,Reverse);
        }
    }
    void coil(V p,V dir,float length,float spin,float radius=4.65f,float half=2.87f){
        Braid guide{p,dir,length,0,radius,half,spin,hash64(ch.key+71)};
        ch.guides.push_back(guide);
        ch.roads.push_back(Road::helix(guide));
        auto b=Basis::along(dir);
        float r=sqrtf(sq(half)+sq(radius+.82f))+.65f;
        V center=p+Y*radius;
        int sections=16;
        for(int i:{0,1,2}){
            float depth=length*(i*.36f+.14f);
            V axis=center+dir*depth;
            for(int j=0;j<sections;j++){
                float a=(j+.5f)*tau/sections;
                V normal=rotate(Y,dir,a);
                box(axis+normal*r,{2.f*r*tanf(pi/sections)+.07f,.91f,i==1?1.48f:.81f},
                    Kind::Power,Drum|unsigned(j%3==0?Spine:Plain),Basis::along(dir,normal));
            }
            for(float s:{-1.f,1.f}){
                V foot=axis+b.x*(s*.69f*r)-Y*(.72f*r);
                column(foot.x,foot.z,-22.f,foot.y,1.14f,1.56f,Spine);
            }
        }
        for(float s:{-1.f,1.f})for(float h:{-.36f,.36f}){
            V socket=center+b.x*(s*.932f*r)+Y*(r*h);
            tube(socket+dir*(length*.12f),socket+dir*(length*.88f),.27f,Kind::Pipe,Reverse);
        }
    }

    void details();
    void opening(){
        // Intake Nine. The compressor hall, turntable and loading sheds are
        // alternate crossings of a single, continuously operating dry dock.
        volume(-8.5f,7.1f,-15,8.4f,-18.2f,0,Kind::Workshop,Station|Lane);
        volume(-21.f,-8.5f,-9.f,8.4f,-18.2f,0,Kind::Housing,Station|Reverse);
        volume(-8.5f,-5.26f,-14.35f,-3.4f,0,6.72f,Kind::Cabin,Shop|Station,X);
        unit({-6.78f,6.72f,-8.1f},{2.37f,1.13f,3.25f},Kind::Vent);
        tube({-6.82f,6.72f,-13.56f},{-6.82f,11.56f,-13.56f},.51f,Kind::Pipe,Steam);
        unit({-4.39f,0,-12.1f},{1.62f,.92f,2.45f},Kind::Vent);
        unit({-4.7f,0,-6.82f},{.93f,1.12f,.86f},Kind::Load);
        unit({-4.03f,0,-5.98f},{.67f,.51f,.75f},Kind::Load);
        unit({-3.54f,0,-12.81f},{.67f,.68f,.72f},Kind::Load);
        for(float s:{-1.f,1.f}){
            unit({3.44f*s,0,-14.78f},{.17f,.91f,.26f},Kind::Lamp,Lip);
        }
        railing({-5.27f,0,-14.74f},{-3.54f,0,-14.74f},.82f);
        railing({3.54f,0,-14.74f},{6.95f,0,-14.74f},.82f);
        volume(4.91f,7.1f,-12.18f,-7.85f,0,1.15f,Kind::Vent,Steam,-X);
        tube({5.48f,.39f,-7.85f},{5.48f,.39f,-5.1f},.38f,Kind::Pipe,Steam);
        unit({5.49f,0,-4.9f},{1.11f,1.64f,.84f},Kind::Counter,Steam);
        // The normal route crosses two roofs. The heat exchanger feeds a
        // pressure manifold on the left and discharges into the pump tower.
        volume(-5.85f,8.12f,-40,-18.8f,-18.2f,-.15f,Kind::Workshop,Intake|Lip);
        volume(-5.8f,-3.51f,-33.5f,-20.f,-.15f,3.06f,Kind::Cabin,Steam,X);
        for(float z:{-22.1f,-24.5f,-26.9f})tube({-4.62f,3.06f,z},{-4.62f,5.21f,z},.71f,Kind::Vent,Steam);
        box({-1.01f,.32f,-24.7f},{5.0f,.94f,.78f},Kind::Vault,Climb);
        tube({1.52f,.36f,-24.7f},{4.25f,.36f,-24.7f},.29f,Kind::Pipe);
        box({.26f,1.65f,-33.4f},{7.58f,1.08f,1.8f},Kind::Gate,Under);
        for(float x:{-2.03f,2.13f})unit({x,-.15f,-33.4f},{.36f,1.56f,1.8f},Kind::Support,Bay);
        volume(-6.34f,-.95f,-56.1f,-36.3f,-18.2f,8.62f,Kind::Workshop,Climb|Rail,X);
        volume(-6.34f,-3.35f,-47.f,-36.3f,8.62f,16.2f,Kind::Housing,Shop,Z);
        unit({-2.08f,8.62f,-51.4f},{1.46f,1.27f,2.93f},Kind::Vent);
        tube({-4.94f,8.62f,-53.8f},{-4.94f,16.36f,-53.8f},1.3f,Kind::Tank,Steam);
        // A curved inspection walk hugs the pump cylinder above the pit.
        tube({9.32f,-22,-46.43f},{9.32f,17.3f,-46.43f},5.01f,Kind::Tank,Intake);
        tube({9.32f,17.3f,-46.43f},{9.32f,22,-46.43f},2.42f,Kind::Pipe,Steam);
        volume(4.f,12.5f,-40.99f,-25.78f,-18.2f,6.64f,Kind::Workshop,Spine|Shop,-X);
        volume(8.38f,12.5f,-25.78f,-18.15f,-18.2f,6.64f,Kind::Workshop,Shop,-X);
        volume(4.f,8.38f,-25.78f,-18.15f,-18.2f,1.75f,Kind::Workshop,Spine,-X);
        volume(8.38f,13.6f,-37.6f,-27.41f,6.64f,19.47f,Kind::Housing,Laundry|Shop,-X);
        tube({5.29f,6.64f,-30.5f},{5.29f,11.06f,-30.5f},1.03f,Kind::Tank);
        volume(3.77f,8.96f,-18.15f,-15.34f,-12.43f,2.16f,Kind::Housing,Bay);
        steps({6.75f,2.16f,-18.15f},{6.75f,6.64f,-25.78f},3.15f);
        sweep({2.62f,-.15f,-39.96f},{3.95f,-.41f,-44.14f},{1.64f,-2.12f,-45.2f},
            {2.63f,-2.12f,-48.04f},3.05f,.56f,Side|Bay,.09f);
        sweep({2.63f,-2.12f,-48.04f},{3.24f,-2.12f,-50.04f},{4.92f,-.55f,-51.83f},
            {4.92f,-.55f,-54.19f},3.05f,.56f,Side|Bay,-.085f);
        for(float z:{-44.f,-48.82f})bar({6.01f,-4.95f,z},{2.53f,-2.57f,z},.41f,.42f);
        plank({11.75f,6.64f,-36.2f},{17.86f,5.91f,-36.2f},4.25f,.83f,Kind::Grate,Side|Dock|Lip);
        volume(-5.86f,13.95f,-64,-56.1f,-18.2f,-.55f,Kind::Workshop,Dock|Lip);
        volume(-.95f,13.95f,-56.1f,-53.2f,-18.2f,-.55f,Kind::Workshop,Dock|Lip);
        sweep({1.58f,-.55f,-64},{1.58f,-.55f,-66.21f},{.9f,0,-68.23f},{.9f,0,-70.1f},12.63f,1.22f,Lane,0,7);
        unit({-4.56f,-.55f,-60.13f},{2.32f,1.14f,5.92f},Kind::Vent);
        for(int j=0;j<3;j++)unit({6.03f+j*1.07f,-.55f,-61.33f},{.97f,1.02f,1.23f},Kind::Load,j==2?Steam:Plain);
        volume(9.3f,13.82f,-63.72f,-54.35f,-.55f,5.68f,Kind::Cabin,Dock,-X);
        // An induction line spirals inside the old stator. Walk onto the
        // ceramic lining from either of the connected service buildings.
        coil({-15,0,-9},-Z,58.f,tau);
        volume(-20.65f,-5.52f,-70.1f,-67.f,-15.4f,0,Kind::Workshop,Reverse);
        unit({-19.16f,0,-3.26f},{2.24f,3.7f,9.32f},Kind::Cabin,Reverse,X);
        unit({-11.29f,0,-7.6f},{1.18f,1.35f,1.36f},Kind::Power);
        for(float s:{-1.f,1.f})bar({-15+4.7f*s,-21.51f,-6.85f},{-15+4.7f*s,-21.51f,-69.86f},1.94f,1.1f,Kind::Support,Spine);
        // Cable ends stop at connectors on the two walls. There are no
        // free cable endpoints suspended over unexplored lots.
        for(int j=0;j<3;j++){
            V a={-5.18f,5.82f,-11.34f-.32f*j},b={3.92f,5.59f,-26.04f-.32f*j};
            box(a-X*.041f,{.14f,.28f,.23f},Kind::Counter);
            box(b+X*.041f,{.14f,.28f,.23f},Kind::Counter);
            serviceLine(a+X*.045f,b-X*.045f,1.f+j*.19f,.052f);
        }
        // Two service corridors cross under the roofline. The lower one
        // offers a way out for a missed wall run.
        sweep({1.28f,-3.6f,-40.02f},{1.28f,-4.56f,-44.29f},{1.08f,-4.6f,-49.22f},
            {1.08f,-2.36f,-53.2f},3.43f,.64f,Side|Under);
        unit({1.15f,-2.67f,-52.75f},{2.75f,.71f,.85f},Kind::Stair,Side);
        beamGrid();
    }

    void beamGrid(){
        for(float z:{-5.8f,-30.1f,-57.f}){
            bar({-21.2f,-19.f,z},{13.82f,-19.f,z},1.9f,2.f,Kind::Support,Spine);
            for(float x:{-4.64f,10.65f})column(x,z,-22.f,-18.f,2.57f,2.08f,Spine);
        }
        tube({-2.28f,-20.46f,7.71f},{-2.28f,-20.46f,-72.29f},.86f,Kind::Pipe,Steam);
    }
    void freightYard(){
        Hauler h=hauler(ch.id,seed);
        bool home=ch.id==Cell{};
        ch.activeFreight=hasFreight(ch.id,seed);
        ch.route=h;
        float top=h.rise-.28f;
        V a=h.local(0,top,-5.3f),b=h.local(0,top,-65.4f);
        volume(20.59f,30.61f,-9.05f,-1.55f,-12.f,top,Kind::Workshop,Dock|Bay,-Z);
        volume(19.68f,31.5f,-69.61f,-61.2f,-12.f,top,Kind::Workshop,Dock|Bay);
        for(float z:{-6.51f,-65.14f}){
            pier(25.6f,z,-22,-11.93f,5.92f,4.34f);
            for(float side:{-1.f,1.f}){
                unit({25.6f+side*4.37f,top,z},{.44f,1.46f,.45f},Kind::Lamp,Dock);
            }
        }
        V enter=ch.hub+V{5.82f,-.026f,-2.1f};
        V exit=hubLocal(ch.id-CZ,ch.id,seed)+V{5.34f,-.01f,4.38f};
        V start=a-X*5.01f;
        V end=b-X*5.92f;
        sweep(enter,enter+X*5.02f,start-X*4.93f,start,4.3f,.98f,Side|Dock,0,14);
        sweep(end,end-X*4.12f,exit+X*5.f,exit,4.6f,1.24f,Side|Dock,0,14);
        // The ends of the travelling beams are seated inside both piers.
        // These rails continue to carry utilities even at an abandoned dock.
        for(float k:{-1.f,1.f}){
            V p=h.local(k*h.rail(),h.bed,-35.5f);
            box(p-Y*1.6f,{3.84f,3.2f,62.f},Kind::Plate,Track);
            tube(p+X*(2.08f*k)-Y*1.47f-Z*31.f,p+X*(2.08f*k)-Y*1.47f+Z*31.f,.36f,Kind::Pipe,Steam);
        }
        for(int j=0;j<5;j++){
            V p=h.local(0,h.bed-3.6f,-9.1f-13.1f*j);
            box(p,{2*h.rail()+6,1.43f,1.7f},Kind::Support,Track);
        }
        // The furnace takes the worker's sealed charge at the far end.
        volume(39.82f,54.35f,-67.8f,-46.82f,-22.f,20.46f,Kind::Workshop,Steam|Dock,-X);
        volume(39.82f,51.98f,-24.3f,-7.52f,-22.f,17.65f,Kind::Workshop,Bay|Dock,-X);
        for(float n:{-20.f,-51.f}){
            V socket={39.8f,h.rise-3.98f,n};
            tube(socket,socket-X*4.15f,1.84f,Kind::Pipe,Dock);
            tube(socket-X*4.f,socket-X*4.64f,2.21f,Kind::Pipe,Intake);
            tube(socket+X*1.6f+Z*2.8f,{41.4f,22.f,n+2.8f},1.09f,Kind::Pipe,Steam);
            bar(socket+Z*1.84f-Y*1.11f,socket-X*3.88f+Z*1.84f-Y*1.11f,.46f,.54f);
        }
        for(int j=0;j<3;j++){
            tube({44.5f+3.57f*j,-22.f,-34.95f},{44.5f+3.57f*j,22.f,-34.95f},1.57f,Kind::Pipe,Steam);
        }
        sweep({43.7f,4.1f,-24.3f},{36.86f,4.6f,-29.21f},{38.16f,7.76f,-42.8f},{44.2f,8.13f,-46.84f},
            3.12f,.89f,Side|Bay,-.14f,12);
        if(!ch.activeFreight){
            tube({24.4f,h.bed,-26.85f},{24.4f,top+4.6f,-26.85f},4.26f,Kind::Tank,Dock);
            tube({29.15f,h.bed,-42.4f},{29.15f,top-1.6f,-42.4f},5.55f,Kind::Tank,Intake);
            sweep({25.f,top,-9.f},{19.7f,top,-16.2f},{14.14f,top+2,-26.12f},{19.63f,top+2,-33.74f},3.7f,.91f,Dock,-.16f);
            sweep({19.63f,top+2,-33.74f},{27.f,top+2,-43.4f},{27.f,top,-48.6f},{25.6f,top,-61.2f},3.7f,.91f,Dock,.08f);
        }
        if(home){
            for(int j=0;j<3;j++)unit({28.51f,top,-2.3f-1.24f*j},{.92f,.97f,1.05f},Kind::Load,Steam);
            unit({21.32f,top,-2.85f},{1.18f,1.14f,1.36f},Kind::Counter,Dock);
        }
    }

    void exchange(){
        float y=ch.hub.y;
        Cell c=ch.id;
        bool landing=c==-CZ;
        // The public concourse links air shafts, a cross-town road and the
        // neighbouring rooftops. Keep its central inspector's circuit open.
        volume(-8.2f,8.9f,-9.1f,10,-18.2f,y,Kind::Workshop,Station|Bay);
        volume(-20.82f,-8.2f,-9.1f,10,-18.2f,y,Kind::Housing,Shop|Station,-X);
        if(landing){
            resonator({-14.7f,y,1.35f},4.51f);
            volume(-20.74f,-9.22f,-8.46f,-5.19f,y,6.38f,Kind::Cabin,Reverse|Shop);
            volume(17.3f,35.21f,-11.3f,9.74f,5.49f,22,Kind::Workshop,Spine|Intake);
            volume(17.3f,35.21f,-11.3f,-4.7f,-20.4f,5.49f,Kind::Workshop,Spine|Intake);
            volume(17.3f,35.21f,5.57f,9.74f,-20.4f,5.49f,Kind::Workshop,Spine|Intake);
            volume(17.3f,35.21f,-4.7f,5.57f,-20.4f,-.43f,Kind::Workshop,Spine|Intake);
            turbine({25.67f,13.7f,9.71f},Z,7.2f);
            // The receiver sits directly below the plant's high air intakes.
            for(int j=0;j<3;j++)tube({16.8f,-18.f,-9.2f+2.8f*j},{16.8f,20.31f,-9.2f+2.8f*j},.79f,Kind::Pipe,Steam);
            unit({5.15f,y,8.27f},{1.17f,.83f,.94f},Kind::Load);
            unit({6.5f,y,8.44f},{1.18f,1.14f,.98f},Kind::Load);
            for(float s:{-1.f,1.f})unit({s*3.85f,y,7.2f},{.16f,3.48f,.24f},Kind::Lamp,Station);
        }else{
            int style=(ch.district+rng.pick(4))%6;
            if(style==2||style==4)resonator({-14.3f,y,1.05f},4.35f);
            else{
                float top=rng.range(3.67f,9.3f);
                volume(-20.31f,-16.34f,-6.73f,5.62f,y,y+top,Kind::Cabin,Shop|Laundry,X);
                unit({-14.73f,y,-1.91f},{2.93f,.58f,1.14f},Kind::Counter,Shop);
                unit({-14.66f,y,3.18f},{2.43f,1.41f,2.71f},Kind::Vent);
            }
            if(style&1){
                volume(5.87f,8.6f,-8.33f,-3.78f,y,y+3.61f,Kind::Cabin,Bay,-X);
                unit({5.72f,y,-4.71f},{1.25f,1.33f,1.63f},Kind::Counter,Shop);
            }else{
                unit({7.42f,y,-6.2f},{2.31f,1.08f,3.51f},Kind::Vent,Steam);
            }
            unit({-5.76f,y,7.41f},{1.28f,.72f,1.52f},Kind::Load);
            unit({-4.38f,y,7.91f},{1.21f,.94f,1.36f},Kind::Load);
        }
    }
    void avenue(){
        Cell c=ch.id;
        bool home=c==Cell{};
        float y=ch.hub.y,h=hubOffset(c+CX,seed).y;
        // This side of the terminal has a detachable highway, access to the
        // next stratum and the crew's entrances, facing onto the same street.
        float depth=home?2.95f:1.63f;
        float w=rng.range(4.4f,6.4f);
        float z=rng.range(-3.61f,4.05f);
        V a={home?7.05f:8.83f,y,depth},e={59.3f,h,1.36f};
        if(c==-CZ){
            // The turbine building has a service arcade on its south side.
            a.z=.56f;
            sweep(a,{17,y,.31f},{40,y,.28f},{41.f,y,.24f},5.48f,1.08f,Viaduct,0,10);
            sweep({41.f,y,.24f},{45.f,y,.25f},{52.f,h,.8f},e,5.48f,1.08f,Viaduct,.047f,10);
        }else{
            V m={35.44f,y+rng.range(-1.36f,3.47f),z};
            sweep(a,a+X*9.5f,m-X*9.35f,m,w,1.63f,Viaduct,-.044f,10);
            sweep(m,m+X*9.35f,e-X*7.43f,e,w,1.63f,Viaduct,.04f,10);
            pier(m.x,m.z,-22,m.y-1.52f,3.74f,3.36f);
            if(!trench(c,seed)&&rng.chance(.63f)){
                V g={31.5f,m.y+4.37f,z};
                for(float k:{-1.f,1.f})column(g.x,g.z+k*(w*.5f+.33f),-22,g.y,1.27f,.91f);
                box(g,{1.58f,1.62f,w+1.54f},Kind::Power,Bay,Basis::along(X));
            }
        }
        if(c!=-CZ){
            float dock=home?7.1f:8.9f;
            volume(dock,10.66f,5.08f,10,-11.1f,y,Kind::Workshop,Intake);
            auto fan=[&](Cell p){return p==Cell{}||(p!=-CZ&&!(p.y&1)&&hashCell({p.x,0,p.z},seed+481)%4!=0);};
            if(fan(c)){
                blower({13.48f,y,8.41f},2.86f,44.f+hubOffset(c+CY,seed).y-y);
                for(float zz:{6.48f,10.34f})bar({9.76f,y-4.12f,zz},{14.27f,y-1.48f,zz},.51f,.62f,Kind::Support,Spine);
            }else if(fan(c-CY)){
                volume(9.58f,13.91f,4.71f,5.63f,y-1.44f,y,Kind::Workshop,Intake);
                railing({9.81f,y,9.97f},{10.54f,y,9.97f},.95f,Reverse);
            }
        }
        if(!trench(c,seed)&&c!=-CZ){
            volume(34.19f,53.5f,-10.88f,-5.37f,-18.55f,y+4.46f,Kind::Cabin,Shop|Laundry);
            volume(38.86f,51.34f,-6.91f,5.21f,-18.55f,std::min(y,h)-3.62f,Kind::Store,Shop);
        }
    }

    void roof(V center,float width,float depth,Kind use,unsigned key,float base=-18.2f){
        unit({center.x,base,center.z},{width,center.y-base,depth},use,key);
    }
    void passage(){
        float y=ch.hub.y,h=hubOffset(ch.id-CZ,seed).y;
        bool cut=trench(ch.id,seed);
        bool station=ch.id==-CZ;
        int style=station?3:(ch.district*2+rng.pick(5))%7;
        bool winding=!station&&((ch.key>>3)%7==0||ch.id==-CZ-CZ-CZ);
        float x=ch.hub.x*.61f,s=rng.side();
        float far=rng.range(-3.61f,3.61f),level=lerp(y,h,.5f)+rng.range(-1.41f,1.8f);
        V a{x,y,-9.04f},b{far,h,-70.f};
        float first=y+rng.range(-1.9f,.24f);
        float last=h+rng.range(-1.74f,.4f);
        // Two end buildings frame the alley. Their roof access differs with
        // the craft practised in the ward.
        if(style==0||style==4){
            float side=cut?1.f:s;
            V ramp={x+side*1.3f,first,-19.12f};
            sweep(a,a-Z*3.54f,ramp+Z*4.f,ramp,7.31f,.78f,Side,.084f*side,7);
            roof({x,first,-24.8f},13.26f,11.4f,Kind::Workshop,Bay);
            roof({far,last,-55.62f},14.64f,15.1f,Kind::Workshop,Lip|Bay);
            V q={far,last,-63.16f};
            sweep(q,q-Z*2.46f,b+Z*1.36f,b,7.1f,.87f,Lane,0,6);
            unit({x-3.64f*side,first,-22.61f},{2.61f,.96f,4.2f},Kind::Vent);
            float bow=side*rng.range(3.8f,5.31f);
            V m={x+bow,level,-38.48f};
            sweep({x,first,-30.48f},{x,first,-33.62f},m+Z*3.71f,m,3.83f,.8f,Side,-.17f*side,9);
            sweep(m,m-Z*4.15f,{far,last,-44.27f},{far,last,-48.08f},3.83f,.8f,Side,.17f*side,9);
            tube({x,-18.2f,-39.04f},{x,level+7.22f,-39.04f},2.3f,Kind::Tank,Intake);
            for(int i=0;i<2;i++)unit({far+i*1.4f,last,-56.41f},{1.28f,.88f,1.26f},Kind::Load);
        }else if(style==1||style==5){
            float lift=level+3.47f;
            roof({x,first,-22.12f},14.32f,17.96f,Kind::Housing,Shop|Lip);
            roof({far,last,-56.39f},12.21f,22.1f,Kind::Workshop,Lip);
            unit({x-2.8f,first,-18.86f},{3.52f,1.31f,4.02f},Kind::Vent,Steam);
            unit({x+.8f,first,-20.11f},{4.1f,.94f,.84f},Kind::Vault,Climb);
            unit({far+3.65f,last,-61.81f},{2.34f,2.74f,5.66f},Kind::Cabin,Shop);
            // Twin buried water mains make a faster, narrower alternative to
            // the elevated repair walk on the right.
            for(float k:{-.94f,.94f})tube({x+k,first-.88f,-30.9f},{far+k,last-.88f,-45.57f},.85f,Kind::Pipe,Steam);
            V m={6.82f,lift,-35.46f};
            plank({x+4.41f,first,-24.2f},m,3.32f,.85f,Kind::Grate,Side);
            plank(m,{far+3.35f,last,-50.18f},3.32f,.85f,Kind::Grate,Side);
            pier(m.x,m.z,-22,lift-.76f,1.1f,1.6f);
        }else if(style==2||style==6){
            volume(-5.81f,8.61f,-33.72f,-9.1f,-18.2f,y,Kind::Workshop,Steam|Lip);
            float face=x-1.76f;
            volume(-7.81f,face,-49.47f,-28.6f,y-17,y+8.74f,Kind::Housing,Rail|Shop,X);
            volume(-6.56f,9.76f,-70.f,-49.47f,-18.2f,h,Kind::Workshop,Station);
            float middle=std::min(y,h)-2.4f;
            sweep({x+4.4f,y,-33.71f},{x+6.1f,y,-38.15f},{8.68f,middle,-40.88f},
                {7.68f,middle,-43.72f},4.12f,.87f,Side|Bay,.07f);
            sweep({7.68f,middle,-43.72f},{6.6f,middle,-45.85f},{4.32f,h,-46.6f},
                {4.32f,h,-49.51f},4.12f,.87f,Side|Bay,-.05f,8);
            if(style==6){
                unit({x,y,-18.64f},{5.86f,.89f,1.06f},Kind::Vault,Climb);
                for(float dx:{-2.72f,2.72f})unit({x+dx,y,-25.3f},{.58f,2.4f,1.26f},Kind::Support);
                box({x,y+1.94f,-25.3f},{5.2f,1.46f,1.26f},Kind::Gate,Under);
            }
            for(int i=0;i<3;i++)unit({6.86f,h,-53.24f-i*5.36f},{3.4f,1.34f,4.1f},Kind::Vent,Steam);
        }else{
            // A banked viaduct crosses the full height of a machinery well.
            // Its join is tangent-continuous where the two spans meet.
            float side=cut?1.f:s;
            V mid={6.43f*side,level+2.88f,-40.5f};
            sweep(a,a-Z*13.44f,mid+Z*12.38f,mid,7.12f,1.47f,Lane|Viaduct,-.16f*side,16);
            sweep(mid,mid-Z*13.44f,b+Z*12.38f,b,7.12f,1.47f,Lane|Viaduct,.16f*side,16);
            for(float z:{-26.f,-40.5f,-55.f}){
                V p=ch.roads[z<-45?ch.roads.size()-1:ch.roads.size()-2].points[z==-40.5f?16:8].p;
                pier(p.x,p.z,-22,p.y-1.21f,2.82f,4.11f);
            }
            float dx=side*6.43f;
            unit({dx+side*1.78f,mid.y,-40.5f},{2.46f,.87f,.85f},Kind::Vault,Climb);
        }
        if(winding){
            float r=4.31f;
            coil({-15,y,-9.1f},-Z,55.f,rng.side()*tau,r,2.74f);
            sweep({-15,y,-64.1f},{-15,y,-65.62f},{-15,h,-68.4f},{-15,h,-70.1f},5.48f,.91f,Reverse);
        }else{
            // A row of tenements. The lower roofs, landings, duct runs and
            // canvas shades form a secondary path above their service alley.
            float t=y+rng.range(1.42f,5.24f);
            float v=rng.range(6.f,17.46f);
            volume(-20.38f,-11.91f,-29.16f,-12.66f,-19.f,t,Kind::Housing,Shop|Laundry,X);
            volume(-21.f,-10.66f,-48.59f,-32.14f,-22.f,v,Kind::Housing,Shop|Spine,X);
            volume(-20.64f,-11.91f,-68.2f,-51.14f,-19.f,h+1.86f,Kind::Housing,Shop|Laundry,X);
            plank({-14.82f,y,-6.62f},{-14.82f,t,-16.22f},3.65f,.72f,Kind::Grate,Side);
            // A balcony and a staircase wrap the bay rather than crossing it.
            float shelf=std::min(t,v-.36f);
            plank({-13.47f,t,-26.36f},{-9.29f,shelf,-32.26f},2.74f,.38f,Kind::Grate,Side);
            volume(-10.66f,-8.12f,-49.71f,-31.5f,shelf-.42f,shelf,Kind::Awning,Shop);
            plank({-9.42f,shelf,-49.23f},{-13.72f,h+1.86f,-54.34f},2.73f,.48f,Kind::Grate,Side);
            unit({-18.37f,t,-22.56f},{2.74f,1.45f,6.04f},Kind::Vent,Steam);
            tube({-17.8f,h+1.86f,-59.3f},{-17.8f,h+7.23f,-59.3f},1.92f,Kind::Tank);
        }
        beamGrid();
    }

    void neighbourhood(){
        Cell id=ch.id;
        bool underPlant=id==-CZ;
        float top=underPlant?6.7f:rng.range(2.74f,14.8f);
        float x0=14.34f;
        int type=(ch.district+rng.pick(4))%6;
        if(underPlant)type=2;
        // The same deep shafts pass from ward to ward. The living quarters,
        // reservoirs and process floors can attach on different sides.
        volume(41.8f,51.4f,-44.f,-28.f,-22,22,Kind::Workshop,Spine|Intake,-X);
        if(type==2||type==5){
            for(int i=0;i<3;i++){
                V p={25.42f+2.6f*sinf(i*2.f),-22,-21.4f-i*16.35f};
                float r=rng.range(5.3f,7.33f),y=i==1?18.81f:top;
                tube(p,{p.x,y,p.z},r,Kind::Tank,i==1?Intake:Steam);
                tube(p+X*(r*.81f)+Y*(y+22),V{p.x+r*.81f,y+2.9f,p.z},.51f,Kind::Pipe,Steam);
            }
            sweep({20.36f,top,-21.62f},{11.56f,top,-27.74f},{14.32f,top-1.4f,-46.2f},
                {21.64f,top,-53.86f},3.51f,.64f,Side|Bay,-.18f,19);
            for(int j=0;j<2;j++){
                V q={31.1f,top-2.1f-j*1.74f,-37.56f};
                tube(q,q+X*10.7f,.67f,Kind::Pipe,Steam);
            }
        }else if(type==0||type==3){
            float y=rng.range(-2.7f,1.45f);
            volume(x0,34.5f,-63.26f,-16.3f,-21.97f,y,Kind::Store,Shop,-X);
            volume(25.84f,34.4f,-59.63f,-18.65f,y,top,Kind::Housing,Laundry|Shop,-X);
            for(int j=0;j<4;j++){
                V p={20.63f,y,-22.f-j*10.26f};
                float ht=3.15f+.084f*j;
                unit(p+X*2.99f,{5.1f,ht,8.87f},Kind::Store,Shop,-X);
                box(p+Y*(ht-.34f)-X*.79f,{3.15f,.18f,5.3f},Kind::Awning,Shop,Basis{}.turn(Z,.115f));
                for(int i=0;i<2;i++)unit(p+V{-1.f,0,3.42f-i*1.1f},{1.22f,rng.range(.56f,1.06f),1.04f},Kind::Load);
            }
            steps({16.86f,y,-22.17f},{16.86f,y+2.94f,-28.39f},2.82f);
            plank({16.86f,y+2.94f,-28.39f},{16.86f,y+2.94f,-53.39f},2.77f,.31f,Kind::Grate,Side);
            for(int i=0;i<4;i++)column(16.76f,-28.71f-7.9f*i,y,y+2.83f,.24f,.24f);
            if(y<ch.hub.y+2)plank({7.17f,ch.hub.y,-7.42f},{16.88f,y,-16.42f},3.92f,.7f,Kind::Grate,Side);
        }else{
            volume(15.1f,34.37f,-56.63f,-19.54f,-22.f,top-2.7f,Kind::Workshop,Steam,-X);
            // Sawtooth roofs face the side of the shaft that still gets light.
            for(int j=0;j<5;j++){
                V p={24.74f,top-2.7f,-19.54f-7.41f*j};
                plank(p,p-Z*7.4f+Y*2.7f,19.26f,.29f,Kind::Awning,Bay);
                box(p-Z*7.28f+Y*1.31f,{19.16f,2.72f,.27f},Kind::Hatch,Bay);
            }
            tube({35.79f,-22,-31.6f},{35.79f,22,-31.6f},1.42f,Kind::Pipe,Steam);
            tube({35.79f,-22,-38.6f},{35.79f,22,-38.6f},1.88f,Kind::Pipe,Steam);
            turbine({15.02f,top-11.7f,-38.74f},-X,7.64f);
        }
        if(!underPlant&&type!=0){
            float y=ch.hub.y;
            sweep({8.64f,y,-1.14f},{15.f,y,-1.42f},{17.84f,top,-15.f},{23.1f,top,-19.6f},
                3.32f,.55f,Side|Bay,.086f,12);
        }
        for(int j=0;j<2;j++){
            float z=j?-55.8f:-19.28f;
            float h=rng.range(1.22f,16.72f);
            volume(39.1f,55.66f,z-7.87f,z+7.42f,-20.65f,h,j?Kind::Housing:Kind::Workshop,Shop|Spine,-X);
            unit({47.f,h,z},{5.35f,1.36f,6.72f},Kind::Vent,Steam);
            box({39.8f,h-3.71f,z},{5.62f,.71f,9.1f},Kind::Awning,Side);
        }
    }
    Chunk make(){
        if(ch.id==Cell{})opening();
        else{exchange();passage();}
        if(trench(ch.id,seed))freightYard();else neighbourhood();
        avenue();
        details();
        return std::move(ch);
    }
};
} // namespace gs

#include "details.hpp"
