#pragma once
#include "stonework.hpp"

namespace gs {

// Heat from the baths dries seed on the south slope. Two of the old
// grain bins survive as open air shafts through the packing house.
struct SeedHouse:Stonework {
    static constexpr float floor=3.45f,middle=BathCourt::level*3,top=BathCourt::level*5;
    static constexpr float back=24.88f,roof=29.41f;
    static constexpr float siloX=-32.57f,radius=2.656f;
    static constexpr float bins[]={12.482f,22.711f};
    static constexpr float slab=.493f;
    void pad(float l,float r,float a,float c,float y,float d,Finish color){
        b.clad({(l+r)*.5f,y-d,(a+c)*.5f},{r-l,d,c-a},color);
    }
    void base(){
        constexpr float grade=Borough::street+.13f;
        // The retail level wraps a real packing hall. Leave an opening
        // in the slab for both the stair and the view to the street.
        if(b.level<3)b.volume(-33.2f,-18.42f,6.41f,roof,Borough::base,grade-2.7f,Kind::Workshop,Spine);
        pad(-33.2f,-27.88f,6.41f,roof,floor,.518f,Finish::Stucco);
        pad(-27.88f,-24.43f,13.13f,roof,floor,.518f,Finish::Stucco);
        pad(-24.43f,-18.42f,6.41f,roof,floor,.518f,Finish::Stucco);
        pad(-33.2f,-24.43f,3.578f,6.41f,floor,.377f,Finish::Stucco);
        b.steps({-28.815f,floor,3.578f},{-28.815f,BathCourt::level,2.41f},8.77f,3);
        constexpr float half=(floor+grade)*.5f;
        b.steps({-29.754f,grade,6.41f},{-29.754f,half,23.68f},3.42f);
        b.steps({-26.155f,half,23.68f},{-26.155f,floor,6.41f},3.45f);
        pad(-31.61f,-24.43f,23.68f,27.42f,half,.43f,Finish::Wood);
        for(float x:{-32.62f,-23.94f,-18.92f})for(float z:{6.87f,15.39f,26.81f}){
            b.clad({x,grade,z},{.715f,floor-grade-.518f,.813f},Finish::Glazed);
            b.clad({x,grade,z},{1.01f,1.197f,1.14f},Finish::Basalt);
        }
        // Stacked cold rooms. The outside galleries reach the same loading
        // floor on either side, with windows recessed from the street.
        for(int i=0;i<4;i++){
            float y=grade+i*4.65f;
            pad(-23.59f,-18.42f,8.74f,24.56f,y+4.65f,.36f,Finish::Warm);
            pad(-23.59f,-20.46f,9.21f,23.87f,y+4.29f,4.29f,i==2?Finish::Tile:Finish::Indigo);
            if(b.broad())continue;
            for(float z:{12.71f,20.35f})
                b.prop(Monument::Shutter,{-20.45f,y,z},Basis::along(X),4.29f,{6.92f,0,.23f});
            if(i!=3)b.trough({-18.96f,y+4.65f,10.92f+i*5.22f},4.19f,.98f,.68f,Basis::along(X),2.62f);
        }
        pad(-33.2f,-18.42f,27.83f,roof,floor-.518f,floor-.518f-grade,Finish::Basalt);
        if(b.broad())return;
        b.railing({-24.31f,floor,6.66f},{-24.31f,floor,13.19f},.814f);
        b.railing({-27.97f,floor,6.66f},{-27.97f,floor,13.19f},.814f);
        b.railing({-31.332f,grade,6.41f},{-31.332f,half,23.68f},.917f);
        b.railing({-31.44f,half,27.26f},{-24.57f,half,27.26f},.974f);
        b.railing({-24.56f,half,23.68f},{-24.56f,floor,6.41f},.867f);
        b.bar({-30.13f,grade+6.392f,27.784f},{-30.13f,half-.382f,25.36f},.425f,.36f,Kind::Girder);
        b.bar({-25.36f,grade+6.392f,27.784f},{-25.36f,half-.382f,25.36f},.425f,.36f,Kind::Girder);
    }
    static float lift(float t){
        return t-.054f*sinf(t*tau);
    }
    static V course(bool upper,float t,float u){
        float z=upper?lerp(back,2.41f,t):lerp(6.41f,back,t);
        float y=upper?lerp(middle,top,lift(t)):lerp(floor,middle,lift(t));
        // Scallop the roof around the old walls. The outer eave follows
        // the planted gullies instead of straightening them to the grid.
        float west=-24.43f-.66f*sq(sinf(t*pi));
        float east=-18.42f+1.81f*sq(sinf(t*pi));
        if(upper){
            float d=std::min(fabsf(z-bins[0]),fabsf(z-bins[1]));
            west=-32.465f+2.807f*sq(1-sat((d-1.3f)/5.1f));
            east=-25.26f+1.028f*sq(sinf(t*pi));
        }
        return {lerp(west,east,u),y,z};
    }
    void canopy(bool upper){
        constexpr float edge[]={0,.066f,.273f,.644f,.901f,1};
        constexpr Finish lower[]={Finish::Glazed,Finish::Leafage,Finish::Leafage,Finish::Leafage,Finish::Tile};
        constexpr Finish raised[]={Finish::Wood,Finish::Clear,Finish::Wood,Finish::Clear,Finish::Glazed};
        int parts=b.broad()?14:32;
        V down=Y*slab;
        for(int j=1;j<=parts;++j){
            float t=(j-1.f)/parts,s=float(j)/parts;
            for(int k=0;k<5;++k){
                float x=edge[k],w=edge[k+1];
                V a=course(upper,t,x),q=course(upper,s,x),r=course(upper,s,w),c=course(upper,t,w);
                if(upper){std::swap(a,q);std::swap(c,r);}
                quad(a,q,r,c,upper?raised[k]:lower[k]);
                quad(c-down,r-down,q-down,a-down,upper?Finish::Warm:Finish::Wood);
                if(k==0)quad(a,a-down,q-down,q,Finish::Stucco);
                if(k==4)quad(r,r-down,c-down,c,Finish::Stucco);
                if((!upper&&j==1)||(upper&&j==parts))quad(c,c-down,a-down,a,Finish::Stucco);
                if((!upper&&j==parts)||(upper&&j==1))quad(q,q-down,r-down,r,Finish::Stucco);
            }
        }
    }
    // Every shell is cut open at the foot. The rain lip curls towards
    // the light and the slit on the roof side lets a runner drop inside.
    void silo(int id){
        float z=bins[id];
        constexpr float bore=radius-.39f;
        V core={siloX,floor,z};
        float crest=id?24.913f:33.219f;
        auto arch=[&](float distance,float inset,float extent){
            return sqrtf(sat((extent-distance)/(extent-inset)));
        };
        auto ring=[&](float theta){
            V d=X*cosf(theta)+Z*sinf(theta);
            float throat=arch(fabsf(d.z),.292f,.766f);
            float sill=floor+(d.x>0?7.31f:4.25f)*throat;
            float mouth=d.x>0.f?throat:0.f;
            float lip=crest-4.86f*d.z*(1-mouth)-(id?11.56f:17.22f)*mouth;
            V outer=core+d*radius,inner=core+d*bore;
            return std::array<V,4>{
                outer+Y*(sill-floor),outer+Y*(lip-floor),inner+Y*(lip-floor),inner+Y*(sill-floor)};
        };
        int count=b.broad()?14:30;
        auto a=ring(0);
        for(int i=1;i<=count;i++){
            auto q=ring(tau*(i%count)/count);
            quad(a[0],a[1],q[1],q[0],id==0?Finish::Warm:Finish::Glazed);
            quad(a[1],a[2],q[2],q[1],Finish::Brick);
            quad(a[2],a[3],q[3],q[2],Finish::Tile);
            quad(a[3],a[0],q[0],q[3],Finish::Wood);
            if(!b.broad()){
                // Serrated enamel drip course, carried over each reveal.
                V r=norm(reject(a[0]-core,Y)),s=norm(reject(q[0]-core,Y));
                V p=a[1]+r*.097f,h=q[1]+s*.097f;
                quad(a[1],p,h,q[1],Finish::Warm);
                quad(p-Y*.38f,p,h,h-Y*.38f,Finish::Stucco);
                if(i%3==2&&a[1].y-a[0].y>4.f&&r.x<.13f){
                    V low=a[0]+r*.059f+Y*.51f;
                    b.tube(low,p-Y*.57f,.091f,Kind::Pipe,Steam);
                }
            }
            a=q;
        }
        pad(-35.57f,-33.2f,z-3.023f,z+3.023f,floor,.518f,Finish::Basalt);
        if(!id){
            // The duct keeps the flow strong out to the inner wall.
            b.blower(core+Y*.285f,2.232f,10.87f,.896f);
        }else{
            // Hanging propagation baskets in the cool shaft.
            b.tube(core,core+Y*.636f,1.782f,Kind::Tank,Intake);
            b.tree(core+Y*.619f,2.461f,true);
            b.bar(core+Y*14.81f-Z*2.37f,core+Y*14.81f+Z*2.37f,.312f,.281f,Kind::Girder,Steam);
            for(int i=0;i<3&&!b.broad();++i){
                V q=core+Z*((i-1)*1.18f);
                V pot=q+Y*(6.27f+i*2.171f);
                b.tube(pot,q+Y*14.81f,.017f,Kind::Pipe,Branch);
                b.trough(pot,1.47f,.862f,.546f,Basis::along(X),2.376f,.917f);
            }
        }
        if(b.broad())return;
        for(float k:{1.f,-1.f}){
            V low={siloX,floor,z+k*2.168f};
            b.clad(low-Y*1.058f,{1.742f,1.058f-.518f,1.32f},Finish::Basalt);
            b.clad(low-Y*1.186f,{1.625f,.128f,1.191f},Finish::Warm);
            b.bar(low-Y*.981f,low+X*1.65f-Y*3.82f,.62f,.72f,Kind::Girder,Spine);
        }
        for(int j=0;j<7;j++){
            float ang=pi+(j-3)*.347f;
            V out=X*cosf(ang)+Z*sinf(ang);
            V q=ring(ang)[1]+out*.115f-Y*.27f;
            b.prop(Monument::Vine,q,Basis::along(out),2.4f+3.57f*sq(sinf(ang*3.515f)),{.977f,0,0});
        }
    }
    void terraces(){
        pad(course(true,0,0).x,-18.42f,back,roof,middle,slab,Finish::Warm);
        // Faceted beds on the low pitch retain a level water line.
        for(int i:{2,4,7,10,12,15}){
            float t=i/18.f;
            bool right=(i%3==0||i==2||i==7);
            V p=course(false,t,right?.895f:.12f);
            float h=lerp(.78f,1.14f,sq(sinf(9*t)));
            b.trough(p-Y*.657f,1.702f,1.333f,h+.58f,Basis::along(right?X:-X),right?1.69f:0,.742f);
            if(i==2||i==12||i==15)b.tree(p+Y*(h-.12f),i==12?6.427f:4.871f,i==2);
        }
        // The pitched glazing fits between the original grain bins. Short
        // beams stand proud of the eaves, with a clear run over the middle.
        for(bool upper:{false,true}){
            V edge[2]={course(upper,0,0),course(upper,0,1)};
            for(int j=1;j<=12;++j){
                float t=j/12.f;
                V left=course(upper,t,0),right=course(upper,t,1);
                if(upper||j>=3)b.bar(left-Y*.629f,right-Y*.629f,.367f,.307f,Kind::Girder,Bay);
                for(int i=0;i<2;++i){
                    V e=i?right:left;
                    V last=edge[i];edge[i]=e;
                    if(!b.broad()&&upper)b.bar(last-Y*.18f,e-Y*.18f,.212f,.58f,Kind::Girder,Steam);
                    if(j%3!=1||(!upper&&j<4))continue;
                    V head=lerp(e,i?left:right,.093f)-Y*.546f;
                    V heel={i?(upper?-25.46f:-18.91f):(upper?-28.97f:-23.43f),floor,e.z};
                    if(upper&&i==1&&e.z<13.14f)heel.x=-28.14f;
                    if(upper&&e.z<6.41f)continue;
                    b.bar(heel,head,.292f,.334f,Kind::Girder,Spine);
                }
            }
        }
        // The rear fascia is the roof of the old loading arcade.
        for(float x:{-29.43f,-18.94f}){
            b.clad({x,floor,28.83f},{.879f,middle-floor-slab,.849f},Finish::Indigo);
            b.clad({x,floor,25.43f},{.584f,middle-floor-slab,.448f},Finish::Glazed);
        }
        if(b.broad())return;
        b.prop(Monument::OrchardSign,{-19.51f,9.367f,26.987f},Basis::along(X),1.132f,{6.58f,0,0});
        for(float z:{25.69f,28.69f})b.clad({-19.511f,9.93f,z},{.134f,1.481f,.121f},Finish::Onyx);
        b.trough({-21.41f,middle,28.63f},5.63f,1.43f,.727f,{},2.482f,.713f);
        b.tree({-21.19f,middle+.64f,28.64f},7.3f,false);
        b.railing({-29.84f,middle,29.27f},{-24.67f,middle,29.27f},.821f);
        b.railing({-18.58f,middle,25.71f},{-18.58f,middle,27.93f},.881f);
    }
    void nursery(){
        // The foot of the slope is closed with a slatted tool store. The
        // passage under the broad end is tall enough for the loading bench.
        constexpr float end=13.f/32;
        V shelving=course(false,end,.5f);
        for(float x:{-24.43f,-18.42f}){
            V a={x,floor,6.41f};
            for(int i=1;i<=13;i++){
                V p=course(false,i/32.f,.5f);
                V q={x,p.y-.421f,p.z};
                if(q.y<=floor)continue;
                V heel={x,floor,q.z};
                if(a.y<=floor)facet(a,q,heel,Finish::Warm);
                else quad(a,q,heel,{x,floor,a.z},i%2?Finish::Wood:Finish::Warm);
                a=q;
            }
        }
        b.clad({-21.425f,floor,shelving.z-.164f},{6.01f,shelving.y-floor-.421f,.328f},Finish::Wood);
        if(!b.broad()){
            b.prop(Monument::Shutter,{-21.425f,floor,shelving.z+.013f},{},shelving.y-floor-slab,{5.81f,0,0});
            b.trough({-21.24f,floor,shelving.z+.614f},5.18f,.941f,.74f,{},0,.844f);
            for(float z:{20.71f,25.37f}){
                V table={-26.51f,floor,z};
                b.clad(table,{3.461f,1.071f,.741f},Finish::Tile);
                b.clad(table+Y*1.071f,{3.62f,.136f,.95f},Finish::Wood);
                b.prop(Monument::Cuttings,table+Y*1.207f,{},1.33f,{3.41f,0,.946f});
            }
            for(float z:{16.36f,21.91f,26.81f}){
                V p={-21.26f,floor,z};
                float cap=z<back?course(false,(z-6.41f)/(back-6.41f),.52f).y-slab:middle-slab;
                for(float x:{-.99f,.99f})
                    b.tube(p+X*x+Y*2.86f,p+X*x+Y*(cap-floor+.063f),.031f,Kind::Pipe,Branch);
                b.box(p+Y*2.873f,{2.326f,.211f,.618f},Kind::Glazing,Main);
            }
        }
    }
    void links(){
        // A low threshold accepts a loaded cart from the post roof. The
        // second bridge carries irrigation mains back to the condenser.
        b.sweep({-13.2f,1.8f,22.76f},{-14.52f,1.8f,22.76f},
                {-16.87f,floor,22.76f},{-18.42f,floor,22.76f},3.861f,.41f,Side,0,10);
        b.sweep({-33.2f,floor,17.62f},{-38.27f,floor,17.62f},{-43.68f,0,12.98f},
                {-48.70f,0,12.98f},2.847f,.367f,Side,0,12);
        if(b.broad())return;
        const auto& points=b.ch.roads.back().points;
        for(int i=0;i<12;i++){
            auto f=points[i],g=points[i+1];
            for(float k:{.964f,-.964f}){
                V a=f.point(k,-1.111f),d=g.point(k,-1.111f);
                b.tube(a,d,.72f,Kind::Pipe,i%4?Branch:Steam);
                if(i%3==1)b.bar(a-f.b.y*.263f,f.point(k*1.249f,-.158f),.276f,.297f,Kind::Girder);
            }
        }
        b.lamp({-32.69f,floor,15.51f},Z,3.943f,3.974f);
        b.railing({-18.49f,floor,15.83f},{-18.49f,floor,19.43f},.796f);
    }
    void make(){
        base();
        canopy(false);
        canopy(true);
        for(int i:{0,1})silo(i);
        terraces();
        nursery();
        links();
    }
};
} // namespace gs
