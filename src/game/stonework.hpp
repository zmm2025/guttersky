#pragma once
#include "urban.hpp"
namespace gs {

// An opening is cut all the way through the wall. The arch, its recessed
// lining and the tread on top share the same vertices as the contact mesh.
struct Stonework {
    Borough& b;
    using F=Finish;
    void slab(float l,float r,float n,float s,float top,float depth,F material){
        b.clad({.5f*(l+r),top-depth,.5f*(n+s)},{r-l,depth,s-n},material);
    }
    void room(float l,float r,float n,float s,float low,float high,F material){
        slab(l,r,n,s,high,high-low,material);
    }
    void flight(V p,V q,float width,V side,float openEnd=0){
        V d=q-p;
        Basis f=Basis::along(d);
        b.steps(p,q,width);
        b.clad((p+q)*.5f-f.y*1.021f,{width+.014f,.53f,len(d)},F::Basalt,f);
        if(b.broad())return;
        V outside=side*(.5f*width-.131f);
        b.railing(p+outside,q+outside-norm(d)*openEnd,.876f);
        for(float t:{.057f,.354f,.661f,.949f}){
            V girder=lerp(p,q,t)-f.y*.89f;
            b.bar(girder-f.x*(.5f*width+.07f),girder+f.x*(.5f*width+.07f),.276f,.283f,Kind::Girder,Bay);
        }
    }
    void handrail(V level,V end){
        V offset=Y*.951f;
        V cap=Basis::along(end-level).y*.058f;
        constexpr unsigned tag=StairRail::tag;
        auto& rail=b.ch.handrails.emplace_back();
        rail.foot=level;
        rail.street=end;
        // Keep the next waypoint on the rail closer than the street below.
        int spans=std::max(2,int(ceilf(len(level-end)/8.6f)));
        for(int k=0;k<=spans;k++)rail.crown.push_back(lerp(level,end,float(k)/spans)+offset);
        b.bar(level+offset-cap,end+offset-cap,.127f,.116f,Kind::Rail,tag);
        b.bar(level+Y*.411f,end+Y*.411f,.067f,.065f,Kind::Rail,tag|Under);
        for(int k=0;k<=spans*3;k++){
            V post=lerp(level,end,float(k)/(spans*3));
            b.unit(post-Y*.102f,{.122f,.973f,.114f},Kind::Rail,tag|Pylon);
        }
    }
    void facet(V a,V q,V r,Finish skin){
        b.ch.shapes.push_back(Solid::face(a,q,r,Kind::Cladding,unsigned(skin)));
    }
    void quad(V a,V q,V r,V s,Finish skin){
        facet(a,q,r,skin);facet(r,s,a,skin);
    }
    void vault(Frame3 f,float radius,float crown,float depth,Finish skin,Finish surround){
        auto [u,v,w]=f.b;
        V step=w*depth;
        int steps=b.level>1?8:16;
        V a{},highA{},ringA{};
        for(int i=0;i<=steps;++i){
            float angle=pi*i/steps;
            V spoke=v*sinf(angle)-u*cosf(angle);
            V q=f.p+spoke*radius;
            V high=f.p+v*crown-u*(cosf(angle)*radius);
            V ring=f.p+spoke*(radius+.415f);
            if(i){
                quad(a,q,high,highA,skin);
                quad(a-step,highA-step,high-step,q-step,skin);
                quad(a,a-step,q-step,q,Finish::Basalt);
                quad(highA,high,high-step,highA-step,Finish::Stucco);
                if(b.level<2){
                    // Individual voussoirs stand proud of the spandrel.
                    for(float k:{1.f,-1.f}){
                        V front=k>0?zero:-step;
                        V start=front+w*(k*.169f);
                        V low0=lerp(a,q,.021f),low1=lerp(a,q,.979f);
                        V top0=lerp(ringA,ring,.018f),top1=lerp(ringA,ring,.982f);
                        Finish trim=i%3!=0?surround:Finish::Warm;
                        if(k>0)quad(low0+start,low1+start,top1+start,top0+start,trim);
                        else quad(low0+start,top0+start,top1+start,low1+start,trim);
                        V left=k>0?low0:low1,right=k>0?low1:low0;
                        quad(left+start,left+front,right+front,right+start,Finish::Warm);
                    }
                }
            }
            a=q;highA=high;ringA=ring;
        }
    }
    // The apron follows the same serpentine edge on several levels. Vary
    // the setback between floors to leave deep balconies and shade below.
    template<typename Edge>void gallery(int parts,Edge trace,float top,float thickness,Finish surface,Finish fascia){
        V a{},c{};
        V drop=Y*thickness;
        for(int i=0;i<=parts;++i){
            auto [next,end]=trace(float(i)/parts);
            next.y=top;end.y=top;
            if(i){
                V dir=next-a,across=c-a;
                bool flip=dot(cross(dir,across),Y)<0;
                V p=flip?c:a,q=flip?end:next,r=flip?next:end,s=flip?a:c;
                quad(p,q,r,s,surface);
                quad(p-drop,s-drop,r-drop,q-drop,Finish::Warm);
                quad(q,p,p-drop,q-drop,fascia);
                quad(s,r,r-drop,s-drop,fascia);
                if(i==1)quad(p,s,s-drop,p-drop,fascia);
                if(i==parts)quad(r,q,q-drop,r-drop,fascia);
            }
            a=next;c=end;
        }
    }
};
} // namespace gs
