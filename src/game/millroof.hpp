#pragma once
#include "loom.hpp"
namespace gs {

// Daylight falls between the purlins. Moist air from the dye house
// escapes through the circular cowls on the opposite pitch.
struct MillRoof:Stonework {
    bool north()const{return b.ch.id==CZ;}
    float ridge()const{return north()?-8.1f:4.22f;}
    float height()const{return north()?99.19f:109.62f;}
    Frame3 pitch(float x,float z)const{
        float dx=ridge()-(x<ridge()?Loom::west:Loom::east);
        V d=norm(X+Y*((height()-Loom::eaves)/dx));
        return {{x,height()+(x-ridge())*d.y/d.x,z},{Z,d,cross(Z,d)}};
    }
    // The leading and trailing edges are deep flashing. On the long
    // panes a row of raised glazing bars breaks the reflection.
    void window(float a,float d,float s,float t,bool warm=false){
        auto m=pitch((a+d)*.5f,(s+t)*.5f);
        float w=t-s,h=(d-a)/m.b.y.x;
        auto box=[&](V p,V size,F coat){
            b.box(m.point(p),size,Kind::Cladding,unsigned(coat),m.b);
        };
        box({0,0,.499f},{w,h,.313f},F::Onyx);
        box({0,0,.701f},{w-.369f,h-.346f,.184f},warm?F::Skylight:F::Clear);
        if(b.level>=3)return;
        for(float k:{-1.f,1.f}){
            box({k*(w*.5f-.139f),0,.709f},{.182f,h,.349f},F::Zinc);
            box({0,k*(h*.5f-.115f),.691f},{w-.382f,.212f,.284f},F::Copper);
        }
        if(b.broad())return;
        int n=int(ceilf(w/2.22f));
        for(int j=1;j<n;j++)
            box({w*(float(j)/n-.5f),0,.841f},{.112f,h-.28f,.169f},j%3==0?F::Zinc:F::Copper);
        int rows=std::max(2,int(ceilf(h/2.956f)));
        for(int j=1;j<rows;j++)
            box({0,h*(float(j)/rows-.5f),.806f},{w-.242f,.123f,.112f},F::Onyx);
    }
    void vent(float x,float z,float radius){
        auto m=pitch(x,z);
        V u=m.b.x,v=m.b.y,n=m.b.z;
        V c=m.p+n*(.617f+radius*.219f);
        b.turbine(c,n,radius);
        b.tube(m.p+n*.316f,c-n*radius*.168f,1.137f*radius,Kind::Tank,Intake);
        if(b.level>=3)return;
        for(int k=0;k<8;k++){
            float t=tau*(k+.5f)/8;
            V d=u*cosf(t)+v*sinf(t),q=m.p+d*(radius*1.185f);
            b.bar(q+n*.38f,c+d*radius,.379f,.423f,Kind::Girder,Steam,cross(d,n));
        }
        // The hub protrudes through the plane of the grating.
        b.tube(c+n*radius*.228f,c+n*radius*.378f,radius*.184f,Kind::Power,Intake);
    }
    void gutter(float x,float a,float d){
        auto m=pitch(x,a);
        V foot=m.p+m.b.z*.616f;
        b.tube(foot,foot+Z*(d-a),.278f,Kind::Pipe,Steam);
        if(b.broad())return;
        int n=int(ceilf((d-a)/4.263f));
        for(int j=0;j<n;j++){
            V p=foot+Z*((j+.5f)*(d-a)/n);
            b.tube(p-Z*.094f,p+Z*.112f,.366f,Kind::Pipe,Branch);
        }
    }
    // A high return duct out to the crest. The motor housings sit on
    // transverse pairs of legs following the fall of the roof.
    void returnAir(float a,float d,float z,float top){
        const float span=4.673f;
        for(float x:{a+.609f,d-.644f}){
            V foot=pitch(x,z).p;
            room(x-.248f,x+.253f,z-span+.37f,z+span-.37f,foot.y-.056f,top-.532f,F::CastIron);
            b.bar({x,top-.746f,z-span+.25f},{x,top-.746f,z+span-.25f},.815f,.624f,Kind::Girder,Bay);
        }
        slab(a,d,z-span,z+span,top,.667f,F::Zinc);
        V center={(a+d)*.5f,top,z};
        b.unit(center,{d-a-.961f,1.417f,span*1.726f},Kind::Vent,Steam);
        if(b.level>=3)return;
        for(float side:{-1.f,1.f}){
            V p=center+Z*(side*(span+.239f));
            b.conduit({center+Z*(side*2.72f)+Y*.602f,p+Y*.602f,p-Y*2.847f,
                       pitch(d-.98f,p.z).p-Y*.411f},.334f);
        }
    }
    void make(){
        if(north()){
            window(-30.438f,-18.526f,-28.878f,-13.54f,true);
            window(-29.68f,-19.033f,-11.82f,9.953f);
            window(-15.373f,-11.479f,-19.644f,8.791f);
            window(-29.149f,-18.483f,16.435f,37.511f,true);
            vent(-13.876f,27.311f,2.72f);
            vent(-13.876f,19.681f,2.369f);
            window(-4.465f,6.863f,-14.993f,1.168f,true);
            vent(1.863f,13.732f,6.183f);
            returnAir(-5.117f,3.834f,-23.86f,99.53f);
            window(10.582f,16.188f,-27.f,17.158f);
            window(19.383f,26.478f,2.821f,23.615f);
            window(-4.422f,6.138f,23.886f,37.682f);
        }else{
            window(-29.638f,-18.641f,-38.764f,-27.271f);
            window(-15.185f,.207f,-38.632f,-27.57f,true);
            window(-29.942f,-18.677f,-21.156f,.948f,true);
            vent(-7.783f,-10.45f,6.534f);
            window(-29.716f,-18.521f,7.183f,28.379f);
            window(-15.487f,-6.178f,7.672f,22.866f,true);
            window(10.013f,16.796f,-20.47f,13.225f);
            vent(23.413f,-22.118f,4.24f);
            vent(23.413f,-9.381f,4.24f);
            vent(23.413f,3.38f,4.24f);
            returnAir(6.765f,13.52f,23.954f,110.414f);
        }
        gutter(-32.149f,north()?-30.418f:-39.748f,north()?39.878f:30.648f);
        gutter(27.962f,north()?-30.233f:-39.571f,north()?39.764f:30.738f);
    }
};
} // namespace gs
