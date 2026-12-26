#pragma once
#include "geometry.hpp"

namespace gs {
// Different districts share the same palette slots, but have distinct massing,
// silhouettes, surface rhythm and mechanical motion.
struct Landmark {
    Batch &m;
    const Site &site;
    Rng r;
    V p,u,v,n;
    float a;
    int detail;
    Landmark(Batch& b,const Site& s,int lod):m(b),site(s),r{s.key},p(s.at),
        u(s.frame.x),v(s.frame.y),n(s.frame.z),a(s.size),detail(lod){}
    V at(float dx,float dy,float dz)const{return p+u*dx+v*dy+n*dz;}
    V axis(float f)const{return u*cosf(f)+v*sinf(f);}
    void box(float x,float y,float z,V size,Ink ink){
        m.box(at(x,y,z),size,ink,site.frame);
    }
    void ring(float depth,float radius,float width,Ink ink,int seg=32){
        m.band(p+n*depth,u,v,radius,width,ink,seg);
        m.band(p+n*(depth-.01f),-u,v,radius,width,ink,seg);
    }
    void radialBlade(float angle,float scale,float forward,Ink ink){
        V dir=axis(angle),next=axis(angle+.37f);
        V tang=axis(angle+pi*.5f);
        V hub=p+n*forward;
        V a0=hub+dir*(scale*.24f)-tang*(.094f*scale);
        V b=hub+next*(scale*.91f)-tang*(.21f*scale)-n*(scale*.085f);
        V c=hub+next*(scale*.91f)+tang*(.072f*scale);
        V d=hub+dir*(scale*.24f)+tang*(.135f*scale);
        m.quad(a0,b,c,d,ink);m.quad(d,c,b,a0,ink);
        m.bar(c,d,.075f,.115f,Steel,1,n);
    }
    void fan(float phase,int blades,int lod){
        for(int i=0;i<blades;i++)radialBlade(phase+tau*i/blades,a,.21f*a,i%4?DarkPlate:Slate);
        if(lod==0){
            V q=p+n*a*.372f;
            for(int i=0;i<3;i++){
                V d=axis(phase+tau*i/3);
                m.bar(q+d*a*.059f,q+d*a*.143f,.17f,.054f,Light,1,n);
            }
        }
    }
    void turbine(){
        float lip=a*.268f;
        m.pipe(p-n*a*.255f,p+n*a*.095f,a*1.073f,a*1.022f,Carbon,28);
        m.pipe(p+n*a*.11f,p+n*a*.35f,a*.235f,a*.176f,Deep,20);
        if(detail>1)return;
        ring(lip,1.081f*a,.115f*a,Slate,36);
        ring(lip+.012f,a*.954f,a*.093f,Carbon,36);
        ring(lip+.038f,a*.986f,a*.031f,Yellow,36);
        ring(lip+.052f,a*.862f,a*.017f,Ice,36);
        ring(a*.365f,a*.147f,a*.017f,Vermilion,24);
        for(int i=0;i<18;i++){
            float f=tau*i/18;
            V x=axis(f),y=axis(f+pi*.5f);
            Basis b{x,y,n};
            V at=p+x*(a*1.043f)+n*lip;
            m.box(at,{a*.16f,a*.072f,a*.132f},i%3?Deep:Steel,b);
            if(detail==0){
                m.box(at+n*.077f*a,{a*.06f,a*.021f,.03f},i%3?Light:Yellow,b);
                if(i%3==1)m.bar(at-n*a*.24f,p+x*a*1.27f-n*a*.7f,.65f,.42f,Carbon,1,n);
            }
        }
    }
    void bake(){turbine();}
};
} // namespace gs
