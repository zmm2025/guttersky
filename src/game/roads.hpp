#pragma once
#include "collision.hpp"
namespace gs {

// Surface frames are shared by physics, the road mesh, and its running lights.
// x points across the surface, z follows the line, and y is the contact normal.
struct Section {
    V p{};
    Basis b{};
    V point(float dx,float dy)const{return p+b.x*dx+b.y*dy;}
};
struct Braid {
    V start,dir;
    float extent,rise,radius,half,turn;
    u64 id;
    Section section(float m)const{
        float x=sat(m/extent);
        float theta=turn*smooth(x);
        float rate=turn*6*x*(1.f-x)/extent;
        V u=rotate(Y,dir,theta);
        V c=start+dir*m+(Y-u)*radius+Y*(rise*smooth(x));
        V tangent=dir+cross(u,dir)*(radius*rate)+Y*(rise*6*x*(1-x)/extent);
        return {c,Basis::along(tangent,u)};
    }
    float closest(V p)const{
        float s=dot(p-start,dir);
        if(s<-6||s>extent+6)return s;
        for(int i=0;i<4;i++){
            auto f=section(s);
            float next=dot(p-f.p,f.b.z)*dot(f.b.z,dir);
            s+=next;
            if(fabsf(next)<.0006f)break;
        }
        return s;
    }
    bool near(V p,float margin)const{
        V d=p-start;
        return len2(reject(d,dir))<sq(2*radius+half+fabsf(rise)+margin)
            &&dot(d,dir)>-margin&&dot(d,dir)<extent+margin;
    }
};
struct Road {
    std::vector<Section> points;
    float half=2,thick=1;
    Kind kind=Kind::Road;
    unsigned marks=0;
    V center{},extent{};
    void finish(){
        V a=points.front().p,b=a;
        for(auto &s:points){
            a={std::min(a.x,s.p.x),std::min(a.y,s.p.y),std::min(a.z,s.p.z)};
            b={std::max(b.x,s.p.x),std::max(b.y,s.p.y),std::max(b.z,s.p.z)};
        }
        center=(a+b)*.5f;
        extent=(b-a)*.5f+V{1,1,1}*(half+thick);
    }
    static Road curved(V a,V b,V c,V d,float width,float depth,Kind type,unsigned flags,int steps,float bank=0){
        Road path;
        path.half=width*.5f;path.thick=depth;path.kind=type;path.marks=flags;
        for(int i=0;i<=steps;i++){
            float t=float(i)/steps,u=1.f-t;
            V p=a*(u*u*u)+b*(3*t*u*u)+c*(3*t*t*u)+d*(t*t*t);
            V f=norm((b-a)*(u*u)+(c-b)*(2*u*t)+(d-c)*(t*t),norm(d-a,Z));
            path.points.push_back({p,Basis::along(f,rotate(Y,f,sinf(t*pi)*bank))});
        }
        path.finish();return path;
    }
    static Road helix(const Braid& drum){
        Road path;
        path.half=drum.half;path.thick=.83f;path.kind=Kind::Coil;
        int count=std::max(56,int(drum.extent*1.25f));
        for(int k=0;k<=count;k++)path.points.push_back(drum.section(k*drum.extent/count));
        path.finish();return path;
    }
    template<class T>void walls(int i,T output)const{
        auto &a=points[i],&b=points[i+1];
        V am=a.point(-half,0),ap=a.point(half,0),bm=b.point(-half,0),bp=b.point(half,0);
        V c=a.point(-half,-thick),d=a.point(half,-thick);
        V e=b.point(-half,-thick),f=b.point(half,-thick);
        // A twisted quad divided down a single diagonal forms a ridge.
        // Narrow strips keep the foot contact close to the ruled surface.
        int lanes=kind==Kind::Coil?5:1;
        for(int j=0;j<lanes;j++){
            float u=float(j)/lanes,v=float(j+1)/lanes;
            output(lerp(am,ap,u),lerp(bm,bp,u),lerp(bm,bp,v),lerp(am,ap,v),0);
            output(lerp(c,d,u),lerp(c,d,v),lerp(e,f,v),lerp(e,f,u),1);
        }
        output(am,c,e,bm,2);
        output(ap,bp,f,d,3);
        if(i==0)output(am,ap,d,c,4);
        if(i+2==int(points.size()))output(bm,e,f,bp,4);
    }
    bool near(V p,float margin)const{
        V d=abs3(p-center)-extent;
        return std::max({d.x,d.y,d.z})<=margin;
    }
    template<class T>void pieces(V p,float margin,T emit)const{
        if(!near(p,margin))return;
        for(int i=0;i+1<int(points.size());i++){
            V a=points[i].p,b=points[i+1].p;
            if(len2((a+b)*.5f-p)>sq(margin+half+thick+len(a-b)*.5f))continue;
            walls(i,[&](V a,V b,V c,V d,int){
                emit(Solid::face(a,b,c,kind,marks));emit(Solid::face(c,d,a,kind,marks));
            });
        }
    }
};
} // namespace gs
