#pragma once
#include "urban.hpp"
namespace gs {

// The west and east stairs stop at different heights. The hot aisle
// downstairs returns clothes to the counter. The drying floor on its
// roof joins both stair landings above the heads of the customers.
struct NightWash {
    Borough& b;
    using F=Finish;
    static constexpr float street=Borough::street+.13f,west=street*.5f,east=(street+3.42f)*.5f;
    static constexpr float south=19.426f,north=15.898f,mid=(north+south)*.5f;
    static constexpr float w0=2.52185f,e0=-1.55395f;
    static constexpr float desk=-2.218f;
    static constexpr V drive={-1.779f,street+6.771f,mid};
    static constexpr float span=20.376f,turnRadius=.823f;
    static constexpr float circuit=2*span+tau*turnRadius;
    static constexpr double speed=.978,cycle=13.776;
    static constexpr int slots=27;
    static constexpr bool loaded(int i){return i!=5&&i!=7&&i!=15&&i!=16&&i!=23;}
    // A switch knocks once as a loaded trolley leaves each pulley.
    // Count crossings on the same clock as the visible chain.
    static bool clack(double before,double now,int end){
        auto slot=[&](double t){return i64(std::floor((t*speed/circuit-end*.5)*slots));};
        auto n=slot(now);
        return n!=slot(before)&&loaded(int((slots-n%slots)%slots));
    }
    static constexpr float frontages[]={-12.787f,-9.221f,-5.61f,-.146f,4.42f,9.89f};
    static constexpr bool drum(bool deskSide,int j){return deskSide?(j==0||j==3):(j==2||j==0);}
    void slab(float l,float r,float n,float s,float top,float thickness,F finish){
        b.clad({(l+r)*.5f,top-thickness,(n+s)*.5f},{r-l,thickness,s-n},finish);
    }
    void gallery(){
        // Leave the inside of the turn and the runout below it clear.
        constexpr float outer=-18.434f,inner=-16.246f;
        slab(outer,-15.835f,w0,w0+2.24f,west,.273f,F::CastIron);
        slab(outer,inner,w0+2.24f,north,west,.273f,F::Wood);
        // At this point the stair is a storey below. Widen the turn
        // over its well so a runner can bank round the end of the line.
        constexpr float turn=12.279f,corner=-14.392f;
        slab(inner,corner,turn,north,west,.273f,F::Wood);
        slab(outer,4.118f,north,south,west,.412f,F::Terrazzo);
        b.steps({4.118f,west,mid},{7.877f,east,mid},south-north,9);
        slab(7.877f,13.362f,north,south,east,.377f,F::Wood);
        slab(10.497f,12.761f,e0+2.24f,north,east,.299f,F::Terrazzo);
        // The upper gallery can drop onto this apron from the side.
        // Leave room to plant a second foot before the return leap.
        slab(12.761f,14.644f,7.887f,12.265f,east,.299f,F::CastIron);
        slab(10.497f,13.613f,e0,e0+2.24f,east,.299f,F::CastIron);
        if(b.broad())return;
        for(float z:{2.933f,5.311f,8.86f,12.41f,15.552f}){
            V base={-18.668f,west-.515f,z};
            b.bar(base,{-16.641f,west-.515f,z},.193f,.536f,Kind::Girder,Steam);
            b.bar(base-Y*1.71f,base+X*1.853f,.212f,.214f,Kind::Girder,Spine);
        }
        // Leave a boot's breadth beside the descending crown. The
        // return post is still too close to it to step between them.
        b.railing({outer+.068f,west,w0+.073f},{-16.332f,west,w0+.073f},.982f);
        b.railing({inner-.024f,west,5.408f},{inner-.024f,west,turn-.067f},.968f);
        b.railing({inner-.024f,west,turn+.096f},{corner-.076f,west,turn+.096f},.968f);
        b.railing({corner-.076f,west,turn+.258f},{corner-.076f,west,north+.032f},.968f);
        b.railing({corner+.092f,west,north+.135f},{-13.494f,west,north+.135f},.968f);
        b.railing({outer+.074f,west,south-.092f},{-13.37f,west,south-.092f},.944f);
        b.railing({outer+.028f,west,w0+.244f},{outer+.028f,west,8.67f},.973f);
        for(float z:{-.967f,2.731f,6.827f,10.855f,15.126f}){
            V heel={10.14f,east-.411f,z};
            b.bar(heel,heel+X*2.64f,.29f,.306f,Kind::Girder,Bay);
            b.bar(heel-Y*1.466f,heel+X*2.14f,.225f,.256f,Kind::Girder,Steam);
        }
        b.railing({10.608f,east,e0+.11f},{13.565f,east,e0+.11f},.927f);
        b.railing({12.652f,east,.776f},{12.652f,east,7.768f},.957f);
        b.railing({12.652f,east,12.372f},{12.652f,east,north-.109f},.957f);
        b.railing({13.247f,east,north+.119f},{13.247f,east,16.758f},.947f);
        b.railing({13.247f,east,18.51f},{13.247f,east,south-.123f},.947f);
        b.railing({10.61f,east,south-.108f},{13.241f,east,south-.108f},.94f);
        // Little lattice bridges leave actual hanging space underneath.
        for(float x:{-17.621f,-13.79f,-9.751f,-5.607f,-1.513f,2.817f,8.683f,12.412f}){
            float high=x>7.f?east:west;
            float low=x>7.f?east-.52f:west-.531f;
            b.bar({x,low,15.622f},{x,low,19.707f},.293f,.288f,Kind::Girder,Bay);
            for(float s:{-1,1}){
                V foot={x,low-.875f,mid+s*1.81f};
                b.bar(foot,foot+Y*.871f-Z*(s*.887f),.212f,.154f,Kind::Girder,Steam);
            }
            if(x< -13.2f||x>10.26f)continue;
            for(float s:{-1,1})b.clad({x,high,mid+s*1.694f},{.174f,2.892f,.18f},F::Mullion);
            b.bar({x,high+2.741f,15.651f},{x,high+2.741f,19.68f},.218f,.229f,Kind::Girder,Steam);
        }
        for(float z:{north+.308f,south-.308f})
            b.tube({-13.021f,west+2.509f,z},{3.467f,west+2.509f,z},.083f,Kind::Pipe,Steam);
        for(float x:{-9.756f,-5.605f,-1.506f,2.809f}){
            V p={x-.163f,west,mid};
            b.prop(Monument::Drying,p,Basis::along(X),3.266f,{3.477f,0,.38f});
        }
    }
    void hall(){
        b.ch.halls.push_back({{-2.151f,street+3.568f,mid},{14.855f,4.924f,4.712f},
                              {.994f,.614f,.389f},.851f});
        // A rolling press at the counter. The back aisle is wide enough
        // to turn with a load and to approach the room from either end.
        constexpr float height=.948f,depth=.943f,width=1.532f;
        V roll={desk,street,16.024f+width*.5f};
        Basis across=Basis::along(X);
        b.box(roll+Y*(height*.5f),{width,height,depth},Kind::Vault,Steam|Laundry,across);
        // Leave room for the wall-side shoulder through the release.
        b.ch.shortcuts.push_back({{roll+Z*.242f,across},width-.571f,depth,height,Shortcut::Counter});
        // A steam hood over the press keeps a second push out of the
        // moving hangers. Leave a clear working aisle alongside it.
        b.clad({desk,street+3.369f,17.117f},{4.618f,.317f,1.915f},F::Copper);
        if(!b.broad()){
            b.clad({desk,street+3.335f,17.102f},{4.311f,.034f,1.727f},F::Onyx);
            for(float x:{desk-1.42f,desk+1.42f}){
                b.clad({x,street+3.259f,17.14f},{.196f,.076f,1.467f},F::Opal);
                b.tube({x,street+3.686f,16.819f},{x,street+4.442f,16.819f},.348f,Kind::Pipe,Steam);
                b.tube({x,street+4.442f,16.819f},{x,street+4.442f,16.22f},.348f,Kind::Pipe,Steam);
            }
        }
        for(float side:{-1.f,1.f}){
            float z=side>0?19.431f:15.889f;
            V front={-1.477f,street,z};
            b.clad(front,{23.417f,3.846f,.314f},side>0?F::Glazed:F::Tile);
            if(b.broad())continue;
            for(float x:frontages){
                V q={x,street,z-side*.168f};
                b.clad(q,{.317f,3.702f,.143f},F::Mullion);
                b.clad(q,{.426f,.396f,.213f},F::CastIron);
                b.clad(q+Y*3.445f,{.415f,.254f,.198f},F::Copper);
            }
            for(float v:{.361f,2.738f,3.697f})
                b.clad(front+Y*v-Z*(side*.151f),{23.296f,.117f,.104f},v>.8f?F::Copper:F::CastIron);
            b.trim(Monument::LaundryWall,front-Z*(side*.177f),Basis::along(-Z*side),3.66f,{23.215f,side,0});
            for(float y:{4.024f,4.46f}){
                V start={-13.173f,street+y,z-side*.316f};
                b.tube(start,start+X*23.382f,.151f,Kind::Pipe,Steam);
            }
        }
        if(b.broad())return;
        for(int i=0;i<7;++i){
            float x=-12.785f+i*3.743f;
            b.bar({x,street+4.77f,15.674f},{x,street+4.77f,19.674f},.237f,.222f,Kind::Girder,Bay);
            for(float d:{-1.f,1.f}){
                b.clad({x,street+4.816f,mid+1.47f*d},{.132f,2.706f,.123f},F::CastIron);
                b.clad({x,street+3.985f,mid+d*1.152f},{.123f,.771f,.142f},F::Mullion);
                b.clad({x,street+3.771f,mid+d*1.152f},{.631f,.225f,.213f},F::Opal);
            }
        }
        b.trim(Monument::Cleaners,drive,{},.937f,{span,turnRadius,0});
        for(float x:{-13.817f,10.825f}){
            V c={x,street+3.423f,mid};
            b.clad(c-Y*.433f,{.21f,.866f,3.779f},F::CastIron);
            b.trim(Monument::WashSign,c+X*(x<0?-.119f:.119f),Basis::along(X*(x<0?-1.f:1.f)),.84f,{3.725f,0,0});
            for(float s:{-1.f,1.f})b.bar(c+Z*(s*1.384f)+Y*.34f,c+Z*(s*1.384f)+Y*3.8f,.089f,.091f);
        }
    }
    void make(){gallery();hall();}
};
} // namespace gs
