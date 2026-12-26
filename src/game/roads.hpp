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
struct Road {
    std::vector<Section> points;
    float half=2,thick=1;
    float batter=0; // Inset of the lower edge of a retaining wall.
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
    template<class T>void walls(int i,T output)const{
        auto &a=points[i],&b=points[i+1];
        V am=a.point(-half,0),ap=a.point(half,0),bm=b.point(-half,0),bp=b.point(half,0);
        float foot=half-batter;
        V c=a.point(-foot,-thick),d=a.point(foot,-thick);
        V e=b.point(-foot,-thick),f=b.point(foot,-thick);
        // A twisted quad divided down a single diagonal forms a ridge.
        // Narrow strips keep the foot contact close to the ruled surface.
        int lanes=dot(a.b.x,b.b.x)<.998f&&half>1.5f?3:1;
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
            if(fabsf(dot(p-.5f*(a+b),points[i].b.z))>margin+len(a-b)+thick+
                       half*fabsf(dot(points[i+1].b.x,points[i].b.z)))continue;
            walls(i,[&](V a,V b,V c,V d,int){
                emit(Solid::face(a,b,c,kind,marks));emit(Solid::face(c,d,a,kind,marks));
            });
        }
    }
};
} // namespace gs
