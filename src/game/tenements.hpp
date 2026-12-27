#pragma once
#include "stonework.hpp"
namespace gs {

// Measure a row from the occupied side of the street. The ground floor
// recedes under the rooms, leaving a walkable shopfront or a covered stoop.
struct Houses : Stonework {
    bool close()const{return !b.broad();}
    void truss(V a,V end,float width,float depth,F coat){
        auto basis=Basis::along(end-a);
        b.box((a+end)*.5f,{width,depth,len(end-a)},Kind::Cladding,unsigned(coat),basis);
    }
    void sign(V p,V out,float width,int label,int color){
        if(!close())return;
        auto f=Basis::along(out);
        b.prop(Monument::Chase,p,f,.832f,{width,float(label),float(color)});
    }
    // Working stalls have a real counter and an open gap at both ends.
    void stall(V foot,V out,float width,float height,int craft,int color){
        Basis f=Basis::along(out);
        float table=width*.622f;
        if(!close())return;
        b.clad(foot+out*.677f,{table,.933f,1.302f},F::Wood,f);
        b.clad(foot+out*.711f+Y*.933f,{table+.109f,.128f,1.421f},F::Terrazzo,f);
        b.prop(Monument::Counter,foot,f,height,{table,float(craft),float(color)});
        sign(foot+Y*(height-1.411f)+out*.129f,out,std::min(width-.383f,7.133f),craft,color);
    }
    void stoop(V p,Basis f,float w,float h,int tint){
        float pitch=w*.489f;
        for(int side:{-1,1}){
            V base=p+f.x*(side*pitch*.5f);
            b.prop(Monument::Shutter,base,f,h,{pitch-.105f,0,0});
        }
        if(tint%3==1)
            b.prop(Monument::Drying,p+f.z*1.121f+Y*.524f,f,3.112f,{w*.766f,0,0});
        else if(!(tint%3))
            b.trough(p+f.x*.184f*w+f.z*1.413f,w*.449f,.617f,.532f,f,2.27f,.724f);
    }
    // Each facade has actual floor levels. Sills, awnings and balconies
    // are part of collision. Only window reveals and artwork are visual.
    void front(V foot,Basis f,float span,float rise,int floors,int hue,bool entry){
        b.prop(Monument::Tenement,foot,f,rise,{span,float(floors),float(hue)});
        if(!close()||!entry)return;
        float step=rise/floors;
        for(int k=1;k<floors;k++){
            if(imod(hue+k,3)==0)continue;
            float w=span*(k&1?.447f:.591f);
            V seat=foot+Y*(k*step)+f.x*((span-w)*.392f*(k&1?1.f:-1.f));
            float apron=(k+hue)%4?1.528f:1.852f;
            V rim=seat+f.z*(apron-.114f);
            b.clad(seat+f.z*(.5f*apron)-Y*.291f,{w,.291f,apron},k&1?F::Plaster:F::Zinc,f);
            if((k+hue)%4==1)b.trough(rim-f.z*.18f,w-.18f,.526f,.574f,f,1.546f,.624f);
            else{
                b.railing(rim-f.x*(w*.5f-.137f),rim+f.x*(w*.5f-.137f),.831f);
                if(k%5==2)b.prop(Monument::Drying,seat+Y*.298f+f.z*.982f,f,3.146f,{w-.4f,0,0});
            }
        }
    }
    static F paint(int hue){
        constexpr F paint[]={F::Plaster,F::Stucco,F::Fired,F::Glazed,F::Warm,F::Copper,
            F::Straw,F::Tile,F::Zinc,F::Brick,F::Indigo,F::Plank};
        return paint[imod(hue,12)];
    }
    // All dimensions include the eaves. The party walls and rear of each
    // house remain usable even if its neighbours are a different height.
    void house(V foot,V out,float width,float depth,int floors,float height,int color,int work=-1,bool patio=true){
        auto f=Basis::along(out);
        V across=f.x;
        float recess=patio?2.74f:.491f;
        float lintel=height-.427f;
        float cap=floors*height;
        F skin=paint(color);
        F frame=color%3?F::Wood:F::CastIron;
        V core=foot-out*(.5f*depth);
        b.clad(core-out*(.5f*recess),{width,lintel,depth-recess},frame,f);
        for(float k:{1.f,-1.f}){
            V post=foot+across*(k*(width*.5f-.438f))-out*.58f;
            b.clad(post,{.68f,lintel,.707f},color&1?F::Stucco:F::Basalt,f);
            if(close()){
                b.clad(post,{.805f,.771f,.821f},F::Copper,f);
                truss(post+Y*(height-1.77f),post-across*(k*1.392f)+Y*(height-.59f),.489f,.51f,frame);
            }
        }
        if(patio&&close()){
            V shop=foot-out*recess;
            if(work>=0)stall(shop,out,width-1.32f,lintel,work,color);
            else stoop(shop,f,width-1.42f,lintel,color);
        }else if(close())b.prop(Monument::Shutter,foot-out*recess,f,lintel,{width-1.537f,0,0});
        b.clad(core+Y*lintel,{width+.066f,height-lintel,depth+.186f},F::Zinc,f);
        V level=foot+Y*height;
        float rise=cap-height;
        if(floors>1){
            b.clad(core+Y*height,{width,rise,depth},skin,f);
            front(level,f,width,rise,floors-1,color,patio);
            front(level-out*depth,Basis::along(-out),width,rise,floors-1,color+3,false);
            for(float side:{1.f,-1.f}){
                V q=level+across*(side*width*.5f)-out*(.5f*depth);
                front(q,Basis::along(across*side),depth,rise,floors-1,color+6,false);
            }
        }
        V crown=core+Y*cap;
        b.clad(crown-Y*.347f,{width+.283f,.332f,depth+.326f},F::Zinc,f);
        if(b.level==3)return;
        // Roof drying frames, solar collectors and header tanks.
        switch(imod(color+floors,4)){
            case 0:{
                V top=crown-out*(.204f*depth);
                float r=std::min(width,depth)*.178f;
                b.tube(top,top+Y*(r*2.144f),r,Kind::Tank,Reverse);
                for(float side:{1.f,-1.f}){
                    V q=top+across*(side*(r+.295f));
                    b.conduit({q,q+Y*(r*.984f),q+Y*(r*.984f)-across*(side*.43f)},.154f);
                }
                break;
            }
            case 1:{
                for(float k:{1.f,-1.f}){
                    V end=crown+out*(depth*.324f*k);
                    truss(crown+Y*(depth*.122f),end,width*.804f,.246f,k>0?F::Skylight:F::Zinc);
                }
                b.clad(crown,{width*.687f,.327f,depth*.58f},F::Onyx,f);
                break;
            }
            case 2:{
                b.clad(crown+out*(depth*.244f),{width*.65f,.762f,depth*.369f},F::Leafage,f);
                b.tree(crown+Y*.42f+out*(depth*.243f),std::min(7.23f,depth*.652f),color%3==0);
                if(close())b.prop(Monument::Vine,crown+out*(depth*.433f)+Y*.613f,f,3.91f,{width*.59f,0,0});
                break;
            }
            case 3:{
                float d=width*.38f;
                for(float k:{1.f,-1.f}){
                    V post=crown+across*(k*d);
                    b.clad(post,{.19f,2.578f,.196f},frame);
                }
                if(close())b.prop(Monument::Drying,crown,f,3.272f,{2*d,0,0});
                break;
            }
        }
    }
};
} // namespace gs
