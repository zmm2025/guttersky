#pragma once
#include "fold.hpp"

namespace gs {

// The inner walls of a ventilating shaft reach from one face of the city
// to the next. Four bends and two aprons join the opposed streets. Survey
// distance runs clockwise from the bottom left of the lower apron.
struct Cradle {
    Cell foot{};
    u64 key=0;
    float radius=0,reach=0,spanZ=0;
    float height=0,datum=0;
    int bays=0;
    static constexpr float floor=55.893f,terrace=31.82f;
    static constexpr int curves=2;
    explicit operator bool()const{return bays>0;}
    bool first()const{return foot==Cell{3,0,0};}
    Cell crown()const{return foot-Cell{0,0,Fold::phase(foot)==46?29:24};}
    const char* name()const{
        if(first())return "The Lantern";
        static const char* labels[]={"North Lung","Black Kite","Whalebone","Crown Hollow",
            "The Warrens","Kingswell","False Dawn","Cinder Reach","Underlight","Starling"};
        return labels[(key>>32)%std::size(labels)];
    }
    bool clear(u64 seed)const;
    static Cradle plan(i64 group,i64 z,u64 seed){
        Cradle w;
        w.foot={5*group+3,0,z};
        w.key=hashCell(w.foot,seed+7754487);
        if(!w.first()&&(w.key%8>1||(group==1&&z==0)))return {};
        if(!w.clear(seed))return {};
        Rng r{w.key};
        w.radius=w.first()?57.384f:r.range(49.85f,65.14f);
        w.reach=w.first()?101.936f:r.range(95.81f,103.74f);
        w.spanZ=w.first()?72.682f:r.range(65.18f,79.54f);
        auto far=Fold::frame(w.foot,w.crown());
        w.height=far.p.y-2*floor;
        w.datum=far.p.z*.5f;
        w.bays=w.first()?11:r.integer(10,14);
        return w;
    }
    static Cradle from(Cell id,u64 seed){return plan(floorDiv(id.x,5),id.z,seed);}
    static Cradle foundation(Cell id,u64 seed){
        if(id.y||imod(id.x,5)<2)return {};
        int p=Fold::phase(id),k;
        if(p==95||p<2)k=p==95?-1:p;
        else if(p>=23&&p<=25)k=p;
        else if((p>=45&&p<=47)||(p>=74&&p<=76))k=p-46;
        else return {};
        return plan(floorDiv(id.x,5),id.z+k,seed);
    }
    // Use a separate address space for small districts in the gap so
    // CPU and GPU geometry can change resolution along the full height.
    Cell tile(int j)const{return {foot.x,-1-j,foot.z};}
    static int band(Cell id){return int(-id.y-1);}
    int half()const{return 1+2*curves+bays;}
    int count()const{return 2*half();}
    float run()const{return reach-radius;}
    float arch()const{return .5f*pi*radius;}
    float straight()const{return height-2*radius;}
    float bay()const{return straight()/bays;}
    float leg()const{return 2*run()+2*arch()+straight();}
    float length()const{return 2*leg();}
    float start(int j)const{
        int i=j%half();
        float arc=arch(),base=(j/half())*leg();
        if(!i)return base;
        if(i<=curves+1)return base+2*run()+arc*(float(i-1)/curves);
        int m=i-1-curves;
        return base+2*run()+arc+(m<=bays?m*bay():straight()+arc*(float(m-bays)/curves));
    }
    float middle(int j)const{return .5f*(start(j)+start(j+1));}
    bool upright(int j)const{
        int i=j%half();
        return i>curves&&i<=curves+bays;
    }
    bool plaza(int j)const{return j%half()==0;}
    // Local X points along the length of the shaft's mouth, -Z along
    // the perimeter. The outward radius determines the pull, including
    // when the runner leaves the masonry and crosses a gap.
    Frame3 face(float distance,float side=0,float rise=0)const{
        float d=distance;
        if(d<0)d+=length();
        if(d>=length())d-=length();
        bool high=d>=leg();
        if(high)d-=leg();
        float r=run(),s=0,c=1,x=d-r,y=0;
        if(d>=2*r){
            d-=2*r;
            if(d>=arch()&&d<=arch()+straight()){
                x=reach;y=radius+d-arch();s=1;c=0;
            }else{
                bool top=d>arch();
                float a=top?(2*arch()+straight()-d)/radius:d/radius;
                s=sinf(a);c=cosf(a);
                x=r+radius*s;y=radius*(1-c);
                if(top){y=height-y;c=-c;}
            }
        }
        if(high){x=-x;y=height-y;c=-c;s=-s;}
        Basis axes{Z,{-s,c,0},{-c,-s,0}};
        return {V{x,y+floor,datum+side}+axes.y*rise,axes};
    }
    Frame3 pose(Cell origin,Cell id)const{
        return Fold::frame(origin,foot)*face(middle(band(id)));
    }
    struct Reading {float mix=0;V up=Y;bool upper=false;};
    Reading project(V world)const{
        V p=world-V{0,floor,datum};
        float w=ease(spanZ+6.f,spanZ-1.f,fabsf(p.z))*ease(reach+13.f,reach+1.f,fabsf(p.x));
        bool upper=p.y>height*.5f;
        float y=upper?height-p.y:p.y;
        w*=ease(-8.f,-1.f,y);
        if(w<=0)return {};
        float dx=p.x-std::clamp(p.x,-run(),run());
        float cap=std::max(0.f,radius-y);
        // Only the quiet centre of the shaft is equidistant from both
        // banks. The two curved corner fields remain exactly radial.
        float side=sign(p.x);
        if(cap==0&&fabsf(dx)<.1f)dx=side*std::max(.1f,fabsf(dx));
        return {w,norm(V{-dx,upper?-cap:cap,0},upper?-Y:Y),upper};
    }
    template<class F>static void nearby(Cell origin,V point,float range,u64 seed,F visit){
        i64 group=floorDiv(origin.x+i64(floorf(point.x/80.f+.5f)),5);
        i64 cycle=floorDiv(origin.z+Fold::repeat/2,Fold::repeat);
        int width=range<180?1:int(range/400.f)+2;
        for(int k=-1;k<=1;k++)for(int index:{0,46}){
            i64 z=(cycle+k)*Fold::repeat-index;
            if(range<180.f&&(z-origin.z< -36||z-origin.z>73))continue;
            Frame3 frame=Fold::frame(origin,{origin.x,0,z});
            V p=frame.local(point);
            if(fabsf(p.z)>range+124.f||p.y<floor-range-41.f||p.y>range+1004.f)continue;
            for(i64 i=group-width;i<=group+width;i++){
                float dx=(5*i+3-origin.x)*span.x;
                if(fabsf(point.x-dx)>range+129.f)continue;
                auto c=plan(i,z,seed);
                if(!c)continue;
                Frame3 base=frame;base.p.x=dx;
                visit(c,base);
            }
        }
    }
    template<class F>static void patches(Cell origin,V point,float range,u64 seed,F emit){
        nearby(origin,point,range,seed,[&](const Cradle& c,Frame3 root){
            V q=root.local(point);
            for(int i=0;i<c.count();++i){
                Frame3 at=c.face(c.middle(i));
                V p=at.local(q);
                if(fabsf(p.z)>range+76.f||fabsf(p.x)>range+94.f||p.y< -range-43.f||p.y>range+124.f)continue;
                emit(c.tile(i),root*at);
            }
        });
    }
};
} // namespace gs
