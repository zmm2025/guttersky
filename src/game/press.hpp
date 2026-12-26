#pragma once
#include "stonework.hpp"
#include "posthouse.hpp"

namespace gs {

// The print works straddles the intake. Its lower entrance is shared
// with the baths. A second stair takes bundles to the sorting floor.
struct PrintHouse:Stonework {
    static constexpr float proof=BathCourt::level*2,print=BathCourt::level*4;
    static constexpr float post=PostHouse::high;
    static float phase(double seconds){
        // Eight sheets of four impressions each pass the rollers in
        // the time it takes for the shaft recording to return to its start.
        return float(fmod(seconds,16.46)/16.46);
    }
    static constexpr float end=-27.78f,front=-6.71f,roller=-22.85f;
    static constexpr float west=-14.86f,east=10.26f;
    void floors(){
        // Both public doors use the existing landings of the bathhouse.
        slab(west,-8.42f,end,-16.964f,proof,.716f,F::Wood);
        slab(-15.93f,west,-24.544f,-20.17f,proof,.513f,F::Wood);
        flight({-8.42f,proof,roller},{5.761f,print,roller},4.31f,-Z);
        slab(5.761f,east,end,front,print,.724f,F::Warm);
        slab(west,5.761f,end,-25.005f,print,.724f,F::Warm);
        slab(west,-8.42f,-25.005f,-20.695f,print,.724f,F::Warm);
        slab(west,5.761f,-20.695f,-11.31f,print,.724f,F::Warm);
        slab(west,-8.22f,-11.31f,front,print,.724f,F::Warm);
        slab(2.74f,5.761f,-11.31f,front,print,.724f,F::Warm);
        // The bottom stairwell stays open above its approach.
        slab(-21.63f,-14.53f,-6.91f,-1.183f,proof,.648f,F::Stucco);
        // Climb the intake from the dispatch roof to enter one storey
        // higher, directly above the stairs to the garden.
        flight({-13.2f,4.32f,4.61f},{-18.665f,proof,4.61f},2.75f,Z);
        slab(-21.63f,-18.665f,-1.183f,6.087f,proof,.461f,F::Stucco);
        flight({-14.53f,proof,-4.028f},{-.44f,print,-4.028f},3.74f,Z);
        slab(-24.56f,west,-9.46f,front,print,.714f,F::Glazed);
        slab(-24.56f,-14.53f,front,.88f,print,.714f,F::Glazed);
        slab(-14.53f,-.44f,front,-5.898f,print,.714f,F::Glazed);
        slab(-14.53f,-.44f,-2.158f,.88f,print,.714f,F::Glazed);
        slab(-.44f,east,front,.88f,print,.714f,F::Glazed);
        // The last stair follows the main duct. It is possible to take
        // the outside walk directly to the postal bridge along the roof.
        flight({7.72f,print,-18.126f},{7.72f,post,6.24f},4.22f,X);
        slab(-13.16f,east,-25.61f,-18.126f,post,1.106f,F::Stucco);
        slab(-13.16f,5.61f,-18.126f,-11.31f,post,1.106f,F::Stucco);
        // A light well carries right through both floors. The paving
        // extends past its rim so it can be circled from either side.
        slab(-13.16f,-8.22f,-11.31f,6.24f,post,1.106f,F::Stucco);
        slab(2.74f,5.61f,-11.31f,6.24f,post,1.106f,F::Stucco);
        slab(9.83f,east,-18.126f,6.24f,post,1.106f,F::Stucco);
        slab(east,16.35f,-24.33f,-14.74f,post,.814f,F::Wood);
        slab(-13.16f,16.35f,6.24f,10.82f,post,.873f,F::Stucco);
        if(b.broad())return;
        for(float z:{-24.33f,-14.74f})
            b.railing({10.48f,post,z},{16.14f,post,z},.926f);
        b.railing({5.482f,post,-17.823f},{5.482f,post,5.89f},.81f);
        b.railing({3.74f,post,10.69f},{15.92f,post,10.69f},.99f);
        b.railing({-13.034f,post,-24.92f},{-13.034f,post,-15.413f},.836f);
        b.railing({-12.968f,print,-20.58f},{4.892f,print,-20.58f},.836f);
        b.railing({-14.4f,print,-2.042f},{-.632f,print,-2.042f},.78f);
        b.railing({-13.67f,print,-25.131f},{4.876f,print,-25.131f},.86f);
        b.railing({-18.46f,proof,-1.312f},{-14.83f,proof,-1.312f},.86f);
        b.railing({-21.488f,proof,.973f},{-21.488f,proof,5.844f},.86f);
        b.railing({-18.79f,proof,-.994f},{-18.79f,proof,2.97f},.86f);
        for(float y:{print,post}){
            b.railing({-7.943f,y,-11.445f},{2.417f,y,-11.445f},.893f);
            b.railing({-8.336f,y,-11.157f},{-8.336f,y,y==post?5.876f:-6.954f},.914f);
        }
        for(float z:{-25.947f,-18.623f}){
            V p={-11.874f,proof,z};
            b.trough(p,4.626f,1.276f,.668f,{},2.383f,.517f);
        }
    }
    void frame(){
        // Visibly carry the weight onto the party walls of the two
        // warehouses. None of the piers land in the loading alley.
        constexpr float soffit=print-.724f,cap=post-1.106f;
        for(float x:{-12.71f,9.306f}){
            for(float z:{-27.372f,-17.411f}){
                float tip=x<0?proof-.716f:soffit;
                room(x-.445f,x+.445f,z-.368f,z+.368f,-1.12f,tip,F::Basalt);
                if(tip<soffit)room(x-.312f,x+.312f,z-.304f,z+.304f,proof,soffit,F::Indigo);
                if(b.broad())continue;
                for(int j:{-1,1}){
                    if(x>0&&j>0)continue;
                    V p={x+j*.389f,tip,z};
                    b.bar(p-Y*2.862f,p+X*(j*1.957f),.415f,.547f,Kind::Girder,Bay);
                }
            }
        }
        for(float z:{-17.53f,-11.398f}){
            // Segmental beams curl under each gallery. The central view
            // to the next building stays open through the arches.
            float spring=8.738f;
            float x=-.789f;
            float radius=5.861f;
            vault({{x,spring,z},{}},radius,soffit-spring,.493f,F::Stucco,F::Glazed);
            room(west,x-radius,z-.493f,z,soffit-2.19f,soffit,F::Glazed);
            room(x+radius,east,z-.493f,z,soffit-2.19f,soffit,F::Glazed);
            for(int i:{-1,1}){
                float foot=x+i*(radius+.419f);
                room(foot-.419f,foot+.419f,z-.493f,z,spring,soffit-2.19f,F::Glazed);
                V heel={i<0?-12.29f:9.306f,z<-15.f?3.961f:4.67f,z-.239f};
                V tip={foot,spring,z-.239f};
                b.bar(heel,tip,.479f,.824f,Kind::Girder,Steam);
                if(z>-15.f){
                    // Take the last pair back to the core along the
                    // ceiling, clear of the low service pipes.
                    b.bar(heel,{heel.x,1.914f,-17.399f},.606f,.706f,Kind::Girder,Bay);
                    b.bar(heel,{heel.x,soffit,z-.239f},.61f,.754f,Kind::Girder,Bay);
                }
            }
        }
        for(float z:{-25.106f,-12.023f}){
            // Side walls step inward where the outer stair passes.
            float e=z<-22.f?9.683f:3.787f;
            room(-13.079f,-12.281f,z-.32f,z+.32f,print,cap,F::Tile);
            room(e-.346f,e+.346f,z-.323f,z+.323f,print,cap,F::Tile);
            b.bar({-13.04f,cap-.41f,z},{e+.36f,cap-.41f,z},.923f,.96f,Kind::Girder,Bay);
            for(int j:{-1,1}){
                V p={j<0?-12.652f:e,cap-.618f,z};
                b.bar(p-Y*4.51f,p-X*(4.544f*j),.635f,.716f,Kind::Girder,Steam);
            }
        }
        // Exposed roof posts straddle the small switch room. A truss
        // hangs the south end of the delivery stair and its exit walk.
        for(float x:{-10.322f,3.24f}){
            for(float z:{-.986f,9.84f}){
                float low=z<0?print:x>0?5.72f:0.f;
                room(x-.398f,x+.398f,z-.359f,z+.359f,low,cap,F::Indigo);
                if(z>0){
                    V p={x,cap-.59f,z};
                    b.bar(p-Y*4.638f,p-Z*4.521f,.57f,.826f,Kind::Girder,Bay);
                    b.bar(p-Y*6.38f,p+X*(x<0?-2.541f:6.517f),.57f,.82f,Kind::Girder,Steam);
                }
            }
        }
        b.bar({-12.67f,cap-.426f,9.816f},{16.833f,cap-.426f,9.816f},.68f,1.42f,Kind::Girder,Bay);
        b.bar({9.875f,cap-.032f,-18.91f},{16.83f,25.73f,-24.81f},.671f,.694f,Kind::Girder,Bay);
        b.bar({16.82f,cap-.319f,9.13f},{16.82f,24.78f,-5.821f},.66f,.916f,Kind::Girder,Steam);
    }
    static constexpr V platen={-2.966f,print,-16.731f};
    static constexpr float spindle=3.287f,roll=1.163f;
    static constexpr float spoolA=1.912f,spoolB=8.654f;
    void machine(){
        // The press is a set of solids too. Run between the frames or
        // step up from the delivery bed to the side of the machine.
        V p=platen;
        b.clad(p,{8.183f,.519f,4.168f},F::Basalt);
        for(float y:{spoolA,spoolB}){
            V a=p+Y*y;
            b.tube(a-X*spindle,a+X*spindle,roll,Kind::Tank,Branch);
            b.tube(a-X*4.371f,a+X*4.371f,.282f,Kind::Pipe,Steam|Branch);
        }
        for(float s:{-1.f,1.f}){
            V q=p+X*(s*3.696f);
            b.clad(q+Y*.519f,{.748f,9.106f,1.01f},F::Brick);
            for(float y:{spoolA,spoolB}){
                V a=q+Y*(y-.729f);
                b.clad(a,{.791f,1.461f,1.94f},F::Onyx);
            }
            for(int j=0;j<3;j++){
                V foot=q+Y*(.527f+j*2.612f)-Z*1.32f;
                b.clad(foot,{.584f,2.597f,.526f},F::Glazed);
                b.clad(foot+Y*2.338f+Z*.453f,{1.11f,.378f,1.979f},F::Indigo);
            }
            b.tube(q+Y*1.68f-Z*1.162f,q+Y*9.272f-Z*1.162f,.194f,Kind::Pipe,Steam);
            b.clad(q+Y*9.625f,{1.16f,.241f,2.374f},F::Straw);
        }
        b.clad(p+Z*1.821f+Y*.519f,{5.433f,.596f,.498f},F::Wood);
        b.clad(p+Z*2.143f+Y*.972f,{5.621f,.188f,1.02f},F::Stucco);
        b.clad(p+Z*2.816f-X*3.417f,{2.129f,.933f,1.436f},F::Wood);
        if(!b.broad()){
            b.prop(Monument::Letterpress,p,{},spoolB,{spindle,spoolA,roll});
            // A desk with packs of folded papers and the day's proofs.
            for(int j=-2;j<=2;j++){
                V pile=p+Z*2.321f+X*(j*1.038f)+Y*1.16f;
                int count=j==-1?7:j==2?2:4;
                for(int k=0;k<count;k++){
                    Basis f=Basis::along(rotate(Z,Y,.068f*sinf(float(j*3+k*2))));
                    b.clad(pile+Y*(k*.091f),{.857f,.091f,.576f},k==0||k==3?F::Glazed:F::Stucco,f);
                }
            }
            for(float x:{-12.424f,3.64f}){
                V mount={x,23.37f,-12.312f};
                b.lamp(mount,-Z,1.433f,4.833f);
            }
        }
    }
    void shell(){
        // A tall type store encloses the west wall. Frameless openings
        // face the bath stairs at both levels, looking into the works.
        room(-14.685f,-12.811f,-25.592f,-11.482f,print,29.783f,F::Onyx);
        room(-12.811f,-11.723f,-25.226f,-12.156f,print,24.687f,F::Wood);
        room(-13.16f,-11.96f,-25.582f,-11.476f,29.783f,post-1.106f,F::Glazed);
        for(int i=0;i<4;i++){
            float z=-23.516f+3.09f*i;
            b.clad({-11.69f,print,z},{.818f,.581f,2.947f},F::Basalt);
            b.clad({-11.69f,24.513f,z},{.87f,.599f,2.947f},F::Brick);
            if(!b.broad())for(int k=0;k<2;k++)
                b.prop(Monument::TypeCase,{-11.719f,16.531f+3.967f*k,z},Basis::along(X),3.867f,{2.893f,0,0});
        }
        // Ribbed wall of the upper hall, with deep window reveals. The
        // other side of the web carries the city's morning edition.
        room(-12.162f,10.14f,-25.601f,-25.341f,print,18.72f,F::Brick);
        room(-11.96f,9.866f,-25.601f,-25.341f,27.693f,post-1.106f,F::Glazed);
        for(int i=0;i<5;i++){
            float x=-11.96f+i*4.319f;
            room(x,x+.32f,-25.655f,-25.223f,18.72f,27.693f,F::Onyx);
            room(x+.32f,x+4.319f,-25.519f,-25.438f,18.72f,27.693f,F::Clear);
            if(b.broad())continue;
            for(int j=0;j<3;j++){
                float y=19.12f+j*3.042f;
                room(x+.32f,x+4.319f,-25.57f,-25.374f,y,y+.122f,F::Indigo);
            }
            b.prop(Monument::Shutter,{x+2.296f,18.798f,-25.434f},{},3.113f,{3.991f,0,0});
        }
        for(float z:{-20.37f,-14.31f}){
            room(9.91f,10.242f,z-2.988f,z+2.988f,print,post-1.106f,F::Indigo);
            if(!b.broad())for(int j=0;j<3;j++)
                b.prop(Monument::Shutter,{9.899f,16.191f+j*4.917f,z},Basis::along(-X),4.441f,{5.849f,0,0});
        }
        // The copper spines of the press descend below the floor.
        for(int i=0;i<3;i++){
            float x=-2.21f+.618f*i,y=11.842f-.512f*i;
            b.conduit({{x,print,-14.829f},{x,y,-14.829f},{x,y,-19.423f},{x,print,-19.423f}},.178f);
        }
    }
    void yard(){
        // Bow the garden out over the south eave of the print works.
        gallery(b.broad()?5:19,[](float t){
            float x=lerp(-13.16f,2.74f,t);
            float bow=5.035f*sq(sinf(pi*t))*t;
            return std::pair{V{x,0,10.82f},V{x,0,11.047f+bow}};
        },post,.874f,F::Glazed,F::Tile);
        b.clad({-10.695f,post,-18.731f},{2.71f,2.534f,8.74f},F::Tile);
        for(int i=-1;i<=1;i++){
            float z=-18.731f+i*2.621f;
            b.tube({-10.696f,post+2.534f,z},{-10.696f,post+4.09f,z},1.038f,Kind::Pipe,Steam);
        }
        if(b.broad())return;
        for(float x:{-7.132f,.184f}){
            V anchor={x,post,10.196f};
            b.trough(anchor,6.468f,1.106f,.649f,{},4.799f,.764f);
            b.tree(anchor+Y*.61f,x<0?6.724f:4.379f,x<0);
            b.bar(anchor-Y*1.938f-Z*.417f,anchor-Y*.734f+Z*(x<0?1.396f:1.213f),.44f,.524f,Kind::Girder,Bay);
        }
        b.trough({-8.948f,post,-5.393f},9.476f,1.136f,.563f,Basis::along(X),5.316f,.817f);
        b.trough({-4.768f,post,-12.132f},6.025f,1.295f,.773f,{},3.677f,.472f);
        b.trough({9.461f,print,-1.036f},3.011f,1.484f,.708f,Basis::along(X),3.317f,.624f);
        b.trough({-5.219f,print,.336f},7.466f,1.037f,.644f,{},2.317f,.613f);
        b.tree({-5.221f,print+.613f,.334f},7.466f,false);
        b.trough({-12.707f,print,-10.437f},1.558f,1.239f,.636f,Basis::along(X),3.722f,.561f);
        b.railing({2.839f,post,5.99f},{2.839f,post,-10.751f},.86f);
        // Morning masthead seen from the lower dispatch roof.
        V sign={-.43f,9.513f,-16.598f};
        b.box(sign,{8.317f,1.893f,.293f},Kind::Cladding,unsigned(F::Onyx));
        b.prop(Monument::Gazette,sign+Z*.149f,{},1.893f,{8.317f,0,0});
        for(float s:{-1.f,1.f}){
            V p=sign+X*(s*3.59f);
            b.tube(p+Y*.873f,p+Y*5.716f,.066f,Kind::Pipe,Steam);
        }
        // Light under the bridge and above the collecting trays.
        for(float x:{-5.937f,.517f}){
            V p={x,27.132f,-13.061f};
            b.box(p,{4.637f,.32f,.564f},Kind::Lamp,Shelter);
            for(float sign:{1.f,-1.f}){
                V q=p+X*(sign*2.048f);
                b.bar(q,q+Y*3.687f,.089f,.093f,Kind::Girder,Bay);
            }
        }
    }
    void make(){
        b.ch.halls.push_back({{-2.136f,15.333f,-18.862f},{12.427f,16.485f,7.519f},{.28f,.174f,.176f},.698f});
        floors();frame();machine();shell();yard();
    }
};
} // namespace gs
