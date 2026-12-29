#include "view/works.hpp"
#include "view/lamps.hpp"
#include "view/transit.hpp"
#include "view/panels.hpp"
#include "view/laundry.hpp"
#include <cstdio>
using namespace gs;

namespace {
struct Skin {
    V p[3],lo,hi,n;
    V local[3],axis;
    float plane;
    int major,ink,shade,parcel;
};
V lower(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V upper(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}

// Intersect the painted triangles themselves, after building the actual
// tile meshes and transforming them into a common neighbourhood frame.
double overlap(const Skin& a,const Skin& b){
    // A shared edge can acquire a spurious sliver if two long triangles
    // are rounded after different translations. For a single lot both
    // surfaces already have an exact, common coordinate frame.
    bool local=a.parcel==b.parcel;
    auto xPos=local?a.local:a.p,yPos=local?b.local:b.p;
    V normal=local?a.axis:a.n,d=abs3(normal);
    int major=d.x>d.z&&d.x>d.y?0:d.y>d.z?1:2;
    // A side shared by two long triangles may be only a fraction of
    // a millimetre long after clipping. Project along the dominant normal
    // and keep the orientation tests in double precision.
    struct Point {double x,y;};
    auto project=[&](V p){
        return Point{component(p,(major+1)%3),component(p,(major+2)%3)};
    };
    auto turn=[](Point a,Point b,Point c){
        return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    };
    Point x[9],y[9];int n=3;
    for(int i=0;i<3;i++)x[i]=project(xPos[i]);
    double deproject=component(normal,major);
    for(int j=0;j<3;j++){
        Point p=project(yPos[j]),q=project(yPos[(j+1)%3]);
        Point prev=x[n-1];
        double h=turn(p,q,prev)*deproject;
        int m=0;
        for(int k=0;k<n;k++){
            Point v=x[k];
            double t=turn(p,q,v)*deproject;
            if((t<0&&h>0)||(h<0&&t>0)){
                double f=h/(h-t);
                y[m++]={prev.x+(v.x-prev.x)*f,prev.y+(v.y-prev.y)*f};
            }
            if(t>=0)y[m++]=v;
            h=t;prev=v;
        }
        if(m<3)return 0;
        n=m;std::copy_n(y,n,x);
    }
    double area=0;
    for(int j=2;j<n;j++)area+=turn(x[0],x[j-1],x[j]);
    return fabs(.5*area/deproject);
}
void collect(std::vector<Skin>& faces,const Batch& batch,Frame3 pose,int parcel){
    for(size_t i=0;i<batch.data.size();i+=3){
        auto v=batch.data.data()+i;
        if(v->rgba.a>=Evergreen&&v->rgba.a<=Apricot)continue;
        // Normals are shared by both triangles of some bent quads.
        // Use the geometry here instead of the normal used to shade it.
        V axis=cross(v[1].pos-v[0].pos,v[2].pos-v[0].pos);
        if(len2(axis)<4.e-10f)continue;
        axis=axis/len(axis);
        V n=pose.b*axis,r=abs3(n);
        int k=r.x>r.z&&r.x>r.y?0:r.y>r.z?1:2;
        V a=pose.point(v[0].pos),b=pose.point(v[1].pos),c=pose.point(v[2].pos);
        if(len2(cross(b-a,c-a))<4.e-10f)continue;
        // Repeated copies of the same material still have different
        // local texture origins on the far side of a cell boundary.
        faces.push_back({{a,b,c},lower(lower(a,b),c),upper(upper(a,b),c),n,
            {v[0].pos,v[1].pos,v[2].pos},axis,
            dot(a,n),k,int(v->rgba.a),int(v->rgba.r),parcel});
    }
}
int conflicts(std::vector<Skin>& faces,float& total){
    std::sort(faces.begin(),faces.end(),[](const Skin& a,const Skin& b){
        return a.major==b.major?a.plane<b.plane:a.major<b.major;
    });
    int hits=0;
    for(size_t i=0;i<faces.size();i++){
        const auto& a=faces[i];
        for(size_t j=i+1;j<faces.size();j++){
            const auto& b=faces[j];
            if(b.major!=a.major||b.plane-a.plane>.0037f)break;
            if(a.parcel==b.parcel&&a.ink==b.ink&&a.shade==b.shade)continue;
            if(a.hi.x+.0001f<b.lo.x||a.lo.x-.0001f>b.hi.x||
               a.hi.y+.0001f<b.lo.y||a.lo.y-.0001f>b.hi.y||
               a.hi.z+.0001f<b.lo.z||a.lo.z-.0001f>b.hi.z)continue;
            if(len2(a.n-b.n)>1.5e-8f)continue;
            auto gap=[&](V v){return fabsf(dot(v-a.p[0],a.n));};
            if(gap(b.p[0])>.00009f||gap(b.p[1])>.00009f||gap(b.p[2])>.00009f)continue;
            float area=overlap(a,b);
            if(area<.00012f)continue;
            if(hits++<9){
                V q=(lower(a.hi,b.hi)+upper(a.lo,b.lo))*.5f;
                printf("conflict %.5f m2 at %.3f %.3f %.3f normal %.2f %.2f %.2f paints %d/%d parcels %d/%d\n",
                    area,q.x,q.y,q.z,a.n.x,a.n.y,a.n.z,a.ink,b.ink,a.parcel,b.parcel);
            }
            total+=area;
        }
    }
    return hits;
}
int inspect(std::initializer_list<Cell> ids,int first,int next=-1){
    PanelCuts cuts;
    std::vector<Skin> faces;
    Cell root=*ids.begin();
    if(root.y<0)root=Cradle::from(root,homeSeed).foot;
    if(root.y>0)root=Weir::from(root,homeSeed).foot;
    if(next<0)next=first;
    int parcel=0;
    Batch batch;
    for(Cell id:ids){
        int level=parcel?next:first;
        auto ch=City::build(id,homeSeed,level<2?0:level);
        batch.clear();
        Architecture{batch,Rng{ch.key},level,ch.district}.build(ch);
        if(!id.y)TransitArt{batch}.tracks(id,homeSeed,level);
        cuts.solve(batch);
        auto pose=placement(root,id,homeSeed);
        collect(faces,batch,pose,parcel++);
    }
    float total=0;
    int hits=conflicts(faces,total);
    printf("Detail %d/%d, %d cells, %zu faces, %d conflicts covering %.5f m2\n",first,next,parcel,faces.size(),hits,total);
    return hits;
}

// Moving meshes skip the static panel cutter. Check their actual paint at
// different phases and on hulls with different lengths and track gauges.
int moving(){
    int errors=0,models=0;
    float total=0;
    Batch mesh;
    TransitArt art{mesh};
    std::vector<Skin> faces;
    auto check=[&](const char* name,int sample){
        faces.clear();collect(faces,mesh,{},0);
        int hits=conflicts(faces,total);
        if(hits)printf("%s %d had %d overlaps\n",name,sample,hits);
        errors+=hits;models++;mesh.clear();
    };
    for(int i:{0,1,2,6,10,14,35,51,69,111,173,414,756,965,1280,1329}){
        double t=.2134*i;
        Hauler h=i<3?Borough::worker(-CZ,homeSeed):hauler({i,0,2},homeSeed);
        for(float distance:{12.f,73.f,116.f}){
            Foundry(mesh,h,t,distance).bake();check("freight",i);
        }
        Lamplighter worker{Cradle::plan(0,0,homeSeed),i%3};
        for(float distance:{14.f,51.f,98.f,166.f}){
            LighterArt(mesh,worker,t,i%3,distance).bake();check("lamplighter",i);
        }
        Survey{mesh}.draw(makeScout(-Z*7,Z*6,CX,homeSeed),t,zero);check("surveyor",i);
        art.winch(LiftCar{},t,zero);check("lift",i);
        art.bale(BaleLift{zero,5.16f,.34,52u,i%2!=0},t,zero);check("bale lift",i);
        art.mail(ParcelHoist{{},32,11},t,zero);check("post",i);
        art.miner(Cutter{},t,zero);check("cutter",i);
        art.porter(Porter{zero,i%2?1.f:-1.f,.724f,16u,unsigned(i%4)},t,zero);check("porter",i);
        WarpHoist chain{Loom::winding,Loom::travel,300};
        art.winder(chain,t,chain.deck(t,0));check("spindles",i);
        Site unit{Monument::Turbine,{-1.74f,25.62f,28.38f},Basis::along(-Z),16.925f,u64(i)};
        for(int lod:{0,1,2}){
            Landmark fan(mesh,unit,lod);
            fan.turbine();fan.fan(float(t),9+i%5,lod);check("fan",i);
        }
        Noria wheel{{0,0,0},8.836f,i%2?1:-1,i%3?1:-1,128};
        art.noria(wheel,t,X*12.72f);check("waterwheel",i);
        Site hooks{Monument::Cleaners,{},Basis{},.937f,23,{NightWash::span,NightWash::turnRadius,0}};
        WashArt(mesh,hooks,0).laundry(t,{});check("garments",i);
        Site bank{Monument::LaundryWall,{},Basis{},3.66f,27,{23.215f,i%2?1.f:-1.f,0}};
        WashArt(mesh,bank,0).laundry(t,{});check("turning drums",i);
        DropForge forge{{},Basis::along(X*(i%2?1.f:-1.f)),0,34u};
        art.forge(forge,t,{-3.f,5.f,2.2f});check("forge",i);
        Site dial{Monument::Roundel,{40,11.119f,21.184f},{},3.674f,13};
        MarketArt clock(mesh,dial,i%2);
        clock.dial();clock.hands(Tramway::phase(t,0.));check("clock",i);
        int lane=i%2?1:-1;
        Siphon::Coach coach{{},Siphon::trip(t,lane)};
        art.cableCar(coach,23.f);check("rack car",i);
        art.departures(lane,t,41.f);check("departure board",i);
        Tramway::Car car{};
        car.first=i%3==0;car.last=i%3==2;car.stopped=i%2;car.line=i;
        art.coach(car,3);check("tram",i);
        car.n=Tramway::van;car.first=car.last=false;
        art.coach(car,3);check("mail van",i);
    }
    printf("%d moving meshes, %d conflicts covering %.5f m2\n",models,errors,total);
    return errors;
}
}
int softSurfaces(){
    int missing=0,leaves=0,held=0,loose=0;
    for(int lod:{0,1}){
        Batch plants,fabric;
        Site tree{Monument::Fig,{0,1,0},{},5.61f,19};
        Site strand{Monument::Vine,{0,3,0},{},3.47f,11,{3.36f,0,0}};
        Botany(plants,tree,lod).grow();
        Botany(plants,strand,lod).grow();
        for(auto& v:plants.data){
            auto m=v.rgba.a;
            bool moves=m&flexible;
            int dye=m&127;
            if(dye==Bark&&moves)missing++;
            if(dye>=Evergreen&&dye<=Apricot){
                if(!moves)missing++;
                leaves+=v.rgba.b>115;
            }
        }
        Site flag{Monument::Bunting,zero,{},4.376f,12,{5.611f,0,0}};
        Interior(fabric,flag,lod).bunting();
        Textile(fabric,flag,lod).drape(zero,X*3,-Y*6,Z,Madder,.3f,7,14);
        for(auto& v:fabric.data){
            if(!(v.rgba.a&flexible)){missing++;continue;}
            if(fabsf(v.pos.y)<.001f){held++;if(v.rgba.b)missing++;}
            if(v.pos.y< -3.8f){loose++;if(v.rgba.b<147)missing++;}
        }
    }
    printf("Flexible leaves %d, %d hem points under %d pins, %d missed tags\n",
        leaves,loose,held,missing);
    return missing||leaves<200||loose<300||held<100;
}
int planters(){
    int trees=0,floating=0;
    for(int detail:{0,1,2,3})for(Cell id:{Cell{},Cell{-7,0,-3},Cell{-7,0,-2},Cell{-2,0,4}}){
        auto ch=City::build(id,homeSeed,detail<2?0:detail);
        std::vector<V> roots;
        for(auto& s:ch.shapes)if(s.kind==Kind::Trunk)roots.push_back(s.c-s.b.z*s.r.z);
        for(V p:roots){
            bool anchored=false;
            for(auto& s:ch.shapes){
                if(s.kind==Kind::Trunk||!Architecture::retained(s,roots,detail))continue;
                auto hit=ray(p+Y*.419f,-Y,.459f,Scene{&s,1});
                if(hit&&hit.normal.y>.46f){anchored=true;break;}
            }
            trees++;floating+=!anchored;
        }
    }
    printf("%d tree roots, %d missing supports after culling\n",trees,floating);
    return floating||trees<42;
}
int main(){
    int errors=moving()+planters()+softSurfaces();
    // Covered shop bridges, exposed pipe galleries and a suspension span
    // should agree with the far side even one level apart.
    for(int level:{0,1,2}){
        errors+=inspect({{2,0,-3},{2,0,-4},{3,0,-3}},level,level+1);
        errors+=inspect({{1,0,-6},{1,0,-7},{2,0,-6}},level,level+1);
    }
    for(int level:{0,1,2,3})errors+=inspect({Cell{},-CZ,CX-CZ,CX},level);
    for(int level:{0,1,2,3})errors+=inspect({Cell{},CZ,CZ+CZ},level);
    for(int level:{0,1,2}){
        errors+=inspect({CZ,{},CZ+CZ,CZ-CX,CZ+CX},level,level+1);
        errors+=inspect({CZ+CZ,CZ,CZ+CZ+CZ,CZ+CZ-CX,CZ+CZ+CX},level,level+1);
    }
    for(int i:{0,1,2,3}){
        errors+=inspect({{-1,0,3},{0,0,3},{-1,0,4},{0,0,4}},i,(i+1)%4);
        errors+=inspect({{-4,0,3},{-3,0,3},{-4,0,4},{-3,0,4}},i,(i+1)%4);
        // Deck and roof continue into the lock, cooperage and chandlery.
        int next=(i+1)%4;
        errors+=inspect({{3,0,2},{2,0,2},{4,0,2},{3,0,1}},i,next);
        errors+=inspect({{1,0,2},{0,0,2},{1,0,3},{2,0,2}},i,next);
        errors+=inspect({{3,0,3},{2,0,3},{4,0,3},{3,0,2}},i,next);
        errors+=inspect({{2,0,3},{1,0,3},{2,0,2},{2,0,4}},i,next);
        errors+=inspect({{4,0,3},{4,0,2},{5,0,3},{4,0,4}},i,next);
        errors+=inspect({{4,0,4},{3,0,4},{4,0,3},{4,0,5}},i,next);
    }
    for(int i:{0,1,2,3}){
        for(Cell c:{Cell{2,0,-2},Cell{-5,0,1},Cell{3,0,-2},Cell{-2,0,3}})
            errors+=inspect({c,c+CZ,c-CZ},i,(i+1)%4);
    }
    errors+=inspect({Cell{},-CX},0,1);
    errors+=inspect({-CX,-CX-CX},1,2);
    errors+=inspect({{0,0,-2},{1,0,-2},-CZ,CX-CZ},0,1);
    errors+=inspect({-CZ,{0,0,-2},{1,0,-2}},1,2);
    errors+=inspect({{1,0,-2},{0,0,-2},{1,0,-3},{0,0,-3}},2,3);
    errors+=inspect({{0,0,-2},{0,0,-3}},1,2);
    for(int level:{0,1,2,3}){
        int next=(level+1)%4;
        errors+=inspect({{0,0,-4},{1,0,-4},{0,0,-5},{1,0,-5}},level,next);
        errors+=inspect({{0,0,4},{1,0,4},{0,0,3},{1,0,3}},level,next);
        Cell plant=Stillhouse::first;
        errors+=inspect({plant,plant+CX,plant-CX,plant+CZ,plant-CZ},level,next);
        Cell court=BellCourt::first;
        errors+=inspect({court,court+CX,court-CX,court+CZ,court-CZ},level,next);
    }
    for(int level:{0,1,2}){
        errors+=inspect({{5,0,-4},{6,0,-4}},level,level+1);
        errors+=inspect({{-5,0,8},{-4,0,8},{-5,0,7},{-4,0,7}},level,level+1);
    }
    errors+=inspect({{0,0,-8},{0,0,-9}},2,3);
    errors+=inspect({{-3,0,3},{-2,0,3}},0);
    errors+=inspect({{0,0,-83},{0,0,-84},{1,0,-83},{1,0,-84}},1,2);
    for(int level:{0,1,2}){
        errors+=inspect({{-5,0,5},{-4,0,5},{-5,0,4},{-4,0,4}},level,level+1);
        errors+=inspect({{-4,0,5},{-5,0,5}},level+1,level);
    }
    errors+=inspect({{4,0,-44},{4,0,-45}},1,2);
    errors+=inspect({{-10,0,-53},{-10,0,-54}},1,2);
    for(int z:{-16,-79,-80}){
        for(int i:{0,1})errors+=inspect({{i,0,z},{i,0,z-1}},0,1);
    }
    for(int level:{0,1,2,3})errors+=inspect({{-1,0,-1},{-1,0,-2}},level,(level+1)%4);
    auto weir=Weir::plan(0,0,homeSeed);
    errors+=inspect({-CX-CX,weir.tile(0,0),weir.tile(0,1)},0,1);
    errors+=inspect({weir.tile(3,0),weir.tile(4,0)},1,2);
    for(int level:{0,1,2,3}){
        int next=(level+1)%4;
        Cell pipe=Siphon::aqueduct;
        errors+=inspect({pipe-CX,pipe,pipe+CX},level,next);
        errors+=inspect({{1,0,-16},{2,0,-16}},level,next);
        errors+=inspect({{7,0,-14},{8,0,-14}},level,next);
    }
    for(auto dock:{Siphon::head,Siphon::tail}){
        for(int i=0;i<4;i++)
            errors+=inspect({dock,dock+CX,dock==Siphon::head?dock-CZ:dock+CZ},i,(i+1)%4);
    }
    auto river=Weir::plan(0,0,homeSeed);
    for(int row=Weir::arcs;row<Weir::arcs+Weir::vertical;row++)
        for(int i=0;i<4;i++)
            errors+=inspect({river.tile(row,-1),river.tile(row,0)},i,(i+1)%4);
    auto high=river.crown();
    for(int i=0;i<4;i++)
        errors+=inspect({high-CX,high,high+CX,high+CX+CX},i,(i+1)%4);
    auto shaft=Cradle::plan(0,0,homeSeed);
    for(int level:{0,1,2,3}){
        int next=(level+1)%4;
        for(int i=0;i<shaft.count();i++){
            auto tile=shaft.tile(i);
            errors+=inspect({tile,shaft.tile((i+1)%shaft.count())},level,next);
            if(shaft.plaza(i)){
                auto bank=i?shaft.crown():shaft.foot;
                errors+=inspect({tile,bank,bank+CZ,bank-CZ},level,next);
                errors+=inspect({bank,bank+CX,bank-CX},level,next);
            }
        }
    }
    errors+=inspect({{2,0,-25},{3,0,-25},{2,0,-26},{3,0,-26}},0,1);
    return errors!=0;
}
