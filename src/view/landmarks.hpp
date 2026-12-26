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
    void aerial(){
        int tiers=r.integer(3,7);
        float len=r.range(6.8f,11.8f)*a;
        m.pipe(p,p+v*len,a*.33f,a*.09f,Carbon,8);
        m.pipe(p+v*len,p+v*(len+a*3.3f),a*.057f,a*.022f,Steel,6);
        for(int i=0;i<tiers;i++){
            float y=len*(i+1)/(tiers+1);
            float span=a*(1.35f-.40f*i/tiers);
            m.pipe(at(0,y,0),at(0,y+a*.2f,0),span*.8f,span,Deep,9);
            m.pipe(at(0,y+a*.2f,0),at(0,y+a*.3f,0),span,span*.98f,i%3?Slate:Vermilion,9);
            if(detail==0)for(int k=-1;k<=1;k+=2){
                m.pipe(at(k*span*.96f,y,0),at(k*span*.96f,y+a*.7f,0),.073f,.073f,Chalk,5);
            }
        }
        for(float k:{-1.f,1.f}){
            m.cable(at(0,len*.74f,0),at(k*a*3,-3.5f,0),.83f,.058f,Deep,6);
            box(k*a*1.3f,len*.81f,0,{a*2.5f,.11f,.16f},Slate);
        }
        box(0,len+a*3.3f,0,{.21f,.33f,.21f},Coral);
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
    void arcade(){
        for(int k=0;k<5;k++){
            V center=p+n*(k*10.f)-v*(a*.67f);
            if(detail>1)continue;
            for(int i=0;i<12;i++){
                V a1=center+axis(pi*i/12)*a;
                V b=center+axis(pi*(i+1)/12)*a;
                m.bar(a1,b,1.22f,1.93f,i%3?Slate:Steel,1,n);
                if(detail==0 && i%2==1)m.bar(a1+n*.988f,b+n*.988f,.13f,.07f,Ice,1,n);
            }
            if(k<4)for(float sign:{-1.f,1.f}){
                V x=center+u*(a*.89f*sign)+v*(a*.21f);
                m.pipe(x,x+n*10.f,.31f,.31f,DarkPlate,6,false);
                if(detail==0)m.cable(x-v*.33f,x-v*.33f+n*10.f,r.range(.2f,2.3f),.07f,Carbon);
            }
        }
    }
    void spindle(){
        m.pipe(p-v*18,p+v*20,a*.7f,a*.88f,Carbon,16);
        for(int i=-3;i<=3;i++){
            V b=p+v*5*i;
            float w=(1.f-.046f*abs(i))*a;
            m.pipe(b-v*1.6f,b+v,w*.94f,w,i%2?DarkPlate:Slate,14);
            m.pipe(b+v,b+v*1.35f,w,w,Vermilion,14);
            if(detail==0)for(int j=0;j<12;j++){
                V d=u*cosf(tau*j/12)+n*sinf(tau*j/12);
                V root=b+d*(w+.025f);
                m.bar(root-v,root+v,.14f,.12f,j%3?Yellow:Coral,1,d);
            }
        }
        if(detail==0){
            float w=.88f*a;
            for(int i=0;i<6;i++){
                float angle=tau*i/6;
                V d=u*sinf(angle)+n*cosf(angle);
                V x=p+d*(w*1.23f);
                m.pipe(x-v*17.f,x+v*23.f,.22f,.22f,Steel,6);
                m.cable(x+v*22.f,p+v*28.f,1.3f,.11f,Carbon);
            }
        }
    }
    void cooling(){
        for(float side:{1.f,-1.f}){
            V base=p+u*(side*.54f*a);
            float radius=a*.46f;
            m.pipe(base-v*a*2.9f,base,radius*.93f,radius,Panel,16);
            m.pipe(base,base+v*.96f,radius,radius*1.14f,Steel,16);
            m.pipe(base+v*.96f,base+v*1.53f,radius*1.13f,radius*1.12f,Carbon,16);
            for(int i=0;i<6;i++){
                V b=base-v*(a*.45f*i);
                m.pipe(b,b+v*.27f,radius*1.07f,radius*1.03f,i==1?Ice:Deep,14);
            }
            if(detail==0)for(int j=0;j<4;j++){
                V at=base+u*((j-1.5f)*.16f*a)+n*radius;
                m.pipe(at,at-v*(a*2.51f),.11f,.11f,j==0?Vermilion:Steel,5);
            }
        }
    }
    void shutter(){
        int fins=int(a*.63f);
        for(int i=0;i<fins;i++){
            float dx=(i-(fins-1)*.5f)*(a/fins);
            float h=7.4f+1.3f*sinf(i*.47f);
            V c=at(dx,h*.5f,0);
            Basis base=site.frame.turn(v,.62f*sinf(i*.25f+.28f));
            m.box(c,{1.37f,h,.42f},i%5==1?Panel:Vermilion,base,r.range(.72f,1.16f));
            if(detail==0)m.box(c+v*h*.33f+base.z*.23f,{1.13f,.26f,.04f},i%2?Carbon:Light,base);
        }
        box(0,9,0,{a,1.05f,1.7f},Carbon);
        box(0,9,.85f,{a*.85f,.13f,.096f},Coral);
    }
    void vent(){
        box(0,0,0,{2*a,2.1f*a,3.36f},Carbon);
        box(0,.93f*a,1.88f,{2.2f*a,.56f,.67f},Steel);
        for(int i=-5;i<=5;i++){
            auto basis=site.frame.turn(u,.56f);
            m.box(at(0,i*.15f*a,1.86f),{1.84f*a,.093f*a,.18f*a},i%3?DarkPlate:Slate,basis);
        }
        box(-.79f*a,0,2.55f,{.36f,2*a,.69f},Yellow);
    }
    void switchyard(){
        box(0,3.f,4.f,{a*.81f,4.3f,4.3f},Deep);
        for(int i=0;i<8;i++){
            float x=a*(i-3.5f)*.09f;
            box(x,3.56f,6.21f,{a*.07f,1.75f,.13f},i%4?Light:Glass);
        }
        box(0,5.32f,4.12f,{a*.86f,.52f,5.6f},Slate);
        box(0,5.44f,6.96f,{a*.86f,.115f,.11f},Ice);
        if(detail==0)for(int i=0;i<5;i++)m.cable(at(-.39f*a+i*.45f,5.5f,4),at(.55f*a,16,7),4+i*.23f,.06f,Carbon);
    }
    void bake(){
        switch(site.type){
        case Monument::Aerial:aerial();break;
        case Monument::Turbine:turbine();break;
        case Monument::Arcade:arcade();break;
        case Monument::Spindle:spindle();break;
        case Monument::Cooling:cooling();break;
        case Monument::Shutter:shutter();break;
        case Monument::Intake:vent();break;
        case Monument::Switch:switchyard();break;
        }
    }
};
} // namespace gs
