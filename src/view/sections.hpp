#pragma once
#include "geometry.hpp"

namespace gs {
// A nearby block may span several hundred metres vertically. Keep triangle
// order within the mesh so that rendering a smaller frustum never changes
// the result at shared edges. Group adjacent facets of the same building.
struct TileSection {
    V center,half;
    int first,count;
    // The largest sweep of cloth and wind in the vertex shader is under 1.1 m.
    static constexpr float drift=1.12f;
    static void partition(const Batch& mesh,bool split,V& center,V& half,std::vector<TileSection>& result){
        result.clear();
        const int n=int(mesh.data.size());
        if(!n){center=half=zero;return;}
        split=split&&n>=9216;
        auto low=[](V a,V b){return V{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};};
        auto high=[](V a,V b){return V{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};};
        V minCorner=mesh.data[0].pos,maxCorner=minCorner;
        auto publish=[&](int l,int r,V a,V b,bool soft){
            float pad=soft?drift:.025f;
            V padding{pad,pad,pad};
            minCorner=low(minCorner,a-padding);
            maxCorner=high(maxCorner,b+padding);
            if(!split)return;
            result.push_back({(a+b)*.5f,(b-a)*.5f+padding,l,r-l});
        };
        // Measure in small runs, then coalesce neighbouring runs in place.
        int stride=split?192:n;
        int first=0;
        V lo{},hi{};
        bool flexibleEdge=false;
        for(int i=0;i<n;i+=stride){
            V a=mesh.data[i].pos,b=a;
            unsigned flags=0;
            int end=std::min(n,i+stride);
            for(int j=i;j<end;j++){
                const auto& v=mesh.data[j];
                a=low(a,v.pos);b=high(b,v.pos);
                flags|=v.rgba.a;
            }
            bool soft=flags&flexible;
            if(i!=first){
                V l=low(lo,a),h=high(hi,b);
                if((i-first<1728&&len2(h-l)<sq(29.f))||len2(h-l)<sq(14.f)){
                    lo=l;hi=h;flexibleEdge|=soft;
                    continue;
                }
                publish(first,i,lo,hi,flexibleEdge);
            }
            first=i;lo=a;hi=b;flexibleEdge=soft;
        }
        publish(first,n,lo,hi,flexibleEdge);
        center=(minCorner+maxCorner)*.5f;
        half=(maxCorner-minCorner)*.5f;
    }
};

// The light and the eye see different parts of the same room. Pull their
// six clip planes into a tile's own frame once per pass. In reversed depth
// the redundant far plane is conservative for the infinite projection too.
struct TileClip {
    struct Plane {V n,r;float d;};
    std::array<Plane,6> planes;
    TileClip(const Matrix& m,Frame3 f,V eye){
        V w={m.m3,m.m7,m.m11};
        auto pair=[&](int i,V v,float d){
            for(int k=0;k<2;k++){
                float side=k?-1.f:1.f;
                V g=w+v*side;
                V normal=f.b.local(g);
                planes[2*i+k]={normal,abs3(normal),m.m15+side*d+dot(g,f.p-eye)};
            }
        };
        pair(0,{m.m0,m.m4,m.m8},m.m12);
        pair(1,{m.m1,m.m5,m.m9},m.m13);
        pair(2,{m.m2,m.m6,m.m10},m.m14);
    }
    bool includes(const TileSection& s)const{
        for(auto& plane:planes)
            if(dot(plane.n,s.center)+dot(plane.r,s.half)+plane.d<0)return false;
        return true;
    }
    template<class Emit>
    int ranges(const std::vector<TileSection>& parts,Emit emit)const{
        // Drawing a short gap is cheaper than another command.
        int begin=0,end=0,drawn=0;
        auto flush=[&](){
            if(end>begin){emit(begin,end);drawn+=end-begin;}
        };
        for(auto& s:parts){
            if(!includes(s))continue;
            if(!end||s.first-end>576){
                flush();begin=s.first;
            }
            end=s.first+s.count;
        }
        flush();
        return drawn;
    }
};
} // namespace gs
