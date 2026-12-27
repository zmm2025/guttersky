#pragma once
#include "stonework.hpp"
#include "catchment.hpp"

namespace gs {
// A tram stop in the flood opening opposite an orchard. Each pier owns
// half the hall, measured from the axle. The concourse clears a standing
// passenger on the roof. The lower walk meets both loading doors.
struct Tideglass:Stonework {
    float hand;
    float kerb;
    static constexpr float high=7.384f;
    static constexpr float lane=-1.6f;
    static constexpr float half=2.561f;
    static bool stop(Cell c,u64 seed){
        if(imod(c.x,5)>1||imod(c.z,4))return false;
        Cell west=imod(c.x,5)?c-CX:c;
        if(Fold::turn(west,1)||Fold::turn(west,-1))return false;
        auto w=Weir::from(west+Cell{0,0,Fold::phase(west)},seed);
        if(w.crown()!=west||w.direction>0)return false;
        return Catchment::cut(west,seed)&&Catchment::cut(west+CX,seed)&&
            !Catchment::cut(west+CX+CX,seed);
    }
    V q(float d,float y,float z)const{return {hand*(d-40.f),Borough::street+y,z};}
    void stone(float a,float c,float l,float r,float h,float rise,F skin){
        b.clad(q((a+c)*.5f,h,(l+r)*.5f),{c-a,rise,r-l},skin);
    }
    void pier(float d,float z,float size,float reach){
        V head=q(d,-1.635f,z);
        b.pier(head.x,z,-178.f,head.y,size,3.578f);
        if(b.level==3)return;
        for(float s:{-1.f,1.f}){
            b.bar(head-Y*20.1f,q(d+s*reach,-1.322f,z),1.842f,1.316f,Kind::Girder,Spine);
            b.bar(head-Y*6.27f,q(d+s*reach,-1.472f,z),.824f,.867f,Kind::Girder,Steam);
        }
    }
    // Fan trusses on tall feet span the two galleries. The glass roof
    // changes pitch at the rain gutter immediately behind each column.
    void roof(){
        constexpr float eave=12.63f;
        constexpr float sill=8.882f;
        for(float k:{-1.f,1.f}){
            float z=2.38f+k*sill;
            for(float d:{10.769f,24.722f}){
                stone(d-.491f,d+.491f,z-.655f,z+.655f,0,eave,F::Copper);
                stone(d-.837f,d+.837f,z-.918f,z+.918f,0,1.382f,F::Indigo);
                b.bar(q(d,eave-4.163f,z),q(d,eave+.09f,z-4.36f*k),.484f,.624f,Kind::Girder,Steam);
                if(!b.broad()){
                    for(float arm:{-1.f,1.f})
                        b.bar(q(d,eave-3.481f,z),q(d+arm*3.31f,eave-.19f,z),.353f,.434f,Kind::Girder,Bay);
                    b.prop(Monument::Lantern,q(d,5.653f,z-k*1.361f),{},1.362f,{0,2});
                    b.bar(q(d,5.727f,z),q(d,5.727f,z-k*1.39f),.131f,.132f,Kind::Girder);
                }
            }
            b.bar(q(.007f,eave-.16f,z),q(29.51f,eave-.16f,z),.812f,.697f,Kind::Girder,Bay);
            auto sky=[&](float t,float d){return q(d,eave+4.93f*sinf(t*pi*.5f),z-k*sill*t);};
            for(int i=0;i<5;i++){
                V a=sky(i*.2f,14.691f),t=sky((i+1)*.2f,14.691f);
                Basis axes=Basis::along(t-a,Y);
                b.clad((a+t)*.5f+axes.y*.122f,{29.37f,.154f,len(t-a)},i==0?F::Zinc:i==4?F::Opal:F::Skylight,axes);
                for(int j=0;j<=5;j++){
                    float d=.234f+5.779f*j;
                    V s=sky(i*.2f,d),e=sky((i+1)*.2f,d);
                    b.bar(s,e,j==5?.631f:.296f,.589f,Kind::Girder,Bay);
                    if(!b.broad()&&i>0)
                        b.clad((s+e)*.5f-axes.y*.363f,{.189f,.074f,len(e-s)-.046f},F::Opal,axes);
                }
            }
        }
        if(!b.broad()){
            V dial=q(30.235f,14.09f,2.38f);
            b.tube(dial+Y*2.491f,dial+Y*3.611f,.136f,Kind::Bar);
            b.tube(dial-X*.693f,dial+X*.693f,2.553f,Kind::Power,Intake);
            b.prop(Monument::Roundel,dial,Basis::along(X*hand),2.553f);
            b.bar(dial+Y*3.57f-X*(hand*1.718f),dial+Y*3.57f+X*(hand*.113f),.364f,.191f,Kind::Girder,Steam);
            b.prop(Monument::Express,q(29.794f,10.168f,2.38f),Basis::along(X*hand),1.224f,{7.311f,0,0});
            b.bar(q(29.168f,10.782f,-1.47f),q(29.168f,10.782f,6.23f),.411f,1.615f,Kind::Girder,Bay);
            for(float z:{-.84f,5.613f})b.tube(q(29.2f,11.14f,z),q(29.2f,16.512f,z),.061f,Kind::Bar);
        }
    }
    void make(){
        b.ch.name="Tideglass";
        b.ch.hub=q(15.91f,0,4.385f*float(imod(b.ch.id.x,10)<2?1:-1));
        float left=lane-half,right=lane+half;
        // Direct paths to the gates flank the stair. A pair of splayed
        // walks opens onto the wider platforms where coaches draw in.
        auto rim=[&](float d,float side){
            float t=ease(35.f,68.f,d);
            return q(d,0,2.38f+side*lerp(10.637f,6.827f,t)+
                (hand<0?-.944f:2.846f)*sq(sinf(t*pi)));
        };
        auto section=[&](float t){float d=lerp(kerb,80.f,t);return std::pair{rim(d,-1),rim(d,1)};};
        gallery(14,section,Borough::street,1.654f,F::Terrazzo,F::Copper);
        for(float k:{-1.f,1.f}){
            pier(18.668f,2.38f+k*6.732f,3.978f,14.86f);
            pier(66.15f,2.38f+k*4.812f,3.73f,13.693f);
            for(int i=0;i<14;i++){
                float d=lerp(kerb,80.f,i/14.f),next=lerp(kerb,80.f,(i+1)/14.f);
                V p=rim(d,k),q=rim(next,k);
                b.bar(p-Y*1.817f,q-Y*1.817f,.643f,.913f,Kind::Girder,Steam);
                if(!b.broad())b.railing(p-Z*(.174f*k),q-Z*(.174f*k),1.12f,Lip);
            }
        }
        stone(.006f,19.811f,left,right,high-1.039f,1.039f,F::Plaster);
        V lower=q(34.637f,0,lane),upper=q(19.811f,high,lane);
        flight(lower,upper,2*half,Z);
        for(float k:{-1.f,1.f}){
            float z=lane+k*(half-.164f);
            b.bar(q(.008f,high-1.132f,z),q(19.728f,high-1.132f,z),.565f,.758f,Kind::Girder,Steam);
            for(float d:{10.81f,18.31f}){
                stone(d-.483f,d+.483f,z-.392f,z+.392f,0,high-1.036f,F::Basalt);
                b.bar(q(d,high-3.07f,z),q(d-3.09f,high-1.33f,z),.396f,.441f,Kind::Girder,Bay);
            }
            if(!b.broad())b.railing(q(.125f,high,z),q(19.619f,high,z),.894f);
        }
        if(!b.broad())b.railing(lower-Z*(half-.134f),upper-Z*(half-.134f),.88f);
        roof();
        if(b.broad())return;
        for(float d:{39.f,67.12f}){
            float k=d>50?-1.f:1.f;
            V spot=rim(d,k)-Z*(k*1.661f);
            b.trough(spot,5.16f,1.64f,.831f,Basis::along(Z*k),3.37f,1.213f);
            b.tree(spot+Y*.782f,6.713f+k,hand*k>0);
            b.box(spot-Z*(k*1.166f)+Y*.223f,{4.728f,.446f,.677f},Kind::Counter,Shop);
        }
        for(float k:{-1.f,1.f}){
            V g=rim(53.f,k)-Z*(k*1.059f);
            b.lamp(g,-Z*k,4.527f,3.382f);
        }
    }
};
} // namespace gs
