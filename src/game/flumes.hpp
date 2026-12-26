#pragma once
#include "arcade.hpp"

namespace gs {

// The open end of a water hall is a public wash garden. Water from the
// high crossings discharges into a trough over the tram, then returns to
// the pumping street through the two flumes beside its stair.
struct Waterworks:Arcade {
    float upper;
    void fall(V lip,V direction,float bottom,float width,float arc){
        if(far())return;
        b.prop(Monument::Spillway,lip,Basis::along(direction),lip.y-bottom,{width,0,arc});
    }
    void sluices(){
        // The water can be crossed at street level, above the weirs,
        // or by climbing the long set of stairs along their back wall.
        for(float k:{-1.f,1.f}){
            float z=k*14.796f;
            V base=at(13.535f,ground,z);
            b.clad(base,{1.746f,c.deck-ground+10.105f,1.892f},F::Glazed);
            for(float h:{ground+.47f,c.deck-.171f,c.deck+8.692f}){
                V p=at(13.535f,h,z);
                b.clad(p,{2.213f,.685f,2.146f},F::Copper);
                if(near())glow(p+Y*.824f,{2.048f,.154f,2.022f},true);
            }
            V pipe=at(13.644f,c.deck+8.227f,z);
            beam(pipe,pipe+side()*16.94f,.575f,.943f,F::CastIron);
            beam(base+Y*9.58f,pipe+side()*6.28f,.683f,.784f,F::Copper);
        }
        float head=c.deck+7.154f;
        deck(12.547f,14.611f,-14.142f,14.142f,head,.897f,F::Copper);
        b.box(at(13.57f,head+.117f,0),{1.948f,.234f,27.92f},Kind::Channel);
        block(14.534f,14.77f,-14.112f,14.117f,head-.079f,head+.776f,F::CastIron);
        for(int k=-1;k<=1;++k){
            float z=k*9.611f;
            deck(11.849f,14.815f,z-4.393f,z+4.393f,ground+.418f,.418f,F::StoneCap);
            b.box(at(13.262f,ground+.567f,z),{2.731f,.302f,8.482f},Kind::Channel);
            for(float u:{11.954f,14.629f}){
                block(u-.126f,u+.115f,z-4.33f,z+4.33f,ground+.414f,ground+.826f,F::Glazed);
            }
            float length=k?5.962f:3.816f;
            fall(at(12.623f,head+.178f,z),-side(),ground+.719f,length,.451f);
            if(!near())continue;
            V cap=at(12.41f,head-.586f,z);
            glow(cap,{.331f,.317f,length+.34f},true);
            for(float s:{-1.f,1.f}){
                float f=z+s*3.676f;
                V tray=at(13.229f,head+1.36f,f);
                b.trough(tray,1.836f,1.619f,.844f,Basis::along(-side()),3.027f,.948f);
                b.clad(tray-Y*1.372f,{1.898f,1.397f,1.834f},F::Tile);
                if(k==0)continue;
                V point=at(13.721f,head+1.596f,f);
                b.tube(point,at(13.721f,c.arch+.878f,f),.08f,Kind::Pipe);
            }
        }
    }
    void cistern(){
        float spring=c.deck+4.644f;
        constexpr float span=12.382f,z0=13.411f,wide=5.81f;
        for(float k:{1.f,-1.f}){
            float mid=k*z0;
            // Both halves of the arch belong to the western bank. There
            // is only one keystone, even where the far bank changes detail.
            if(c.bank<0)vault({at(0,spring,mid+wide*.5f),{}},span,c.arch-spring,wide,F::Plaster,F::Glazed);
            block(span,14.483f,mid-2.431f,mid+2.431f,ground,c.arch-1.364f,F::Fired);
            deck(span,sill,mid-wide*.5f,mid+wide*.5f,c.arch,1.364f,F::Tile);
            for(float h:{ground+.743f,c.deck+.468f,spring-.313f,c.arch-2.112f}){
                b.clad(at(13.417f,h,mid),{2.725f,.625f,5.253f},F::Copper);
            }
            // Two staircases connect the paths on top of the arcades to
            // the outside roof, with a clear landing at both ends.
            bool climbs=k*c.bank>0;
            if(climbs){
                deck(31.599f,sill+4.767f,mid-wide*.529f,mid+wide*.529f,upper,.882f,F::Wood);
                flight(at(8.384f,c.arch,mid),at(31.599f,upper,mid),4.446f,-Z*k);
                beam(at(24.148f,c.arch-.523f,mid),at(31.398f,upper-1.618f,mid),.794f,1.132f,F::Copper);
            }else{
                b.trough(at(22.776f,c.arch,mid+k*1.459f),10.421f,2.596f,1.012f,Basis::along(Z*k),4.577f,1.231f);
                b.tree(at(21.991f,c.arch+1.012f,mid+k*1.46f),10.327f,c.bank<0);
            }
            if(far())continue;
            V bowl=at(2.762f,c.arch,mid-k*1.692f);
            b.trough(bowl,2.979f,2.012f,1.039f,Basis::along(-Z*k),6.128f,1.611f);
            b.trough(at(climbs?6.198f:9.f,c.arch,mid-k*2.037f),climbs?3.486f:7.686f,1.541f,1.366f,Basis::along(-Z*k),4.784f,.911f);
            if(c.bank<0){
                V pour=at(0,c.arch+.343f,mid-k*2.99f);
                b.clad(pour-Y*.498f,{2.856f,.614f,1.512f},F::Copper);
                b.box(pour+Y*.216f,{2.703f,.223f,1.397f},Kind::Channel);
                fall(pour+Y*.319f-Z*(k*.617f),-Z*k,c.deck-.174f,2.693f,1.441f);
            }
            if(near()){
                glow(at(11.963f,c.deck+4.186f,mid),{1.253f,.274f,3.79f},true);
                b.railing(at(.167f,c.arch,mid+k*2.731f),at(12.04f,c.arch,mid+k*2.731f),.937f);
                b.tube(at(13.317f,spring+.18f,mid-2.636f),at(13.317f,c.arch-.857f,mid-2.636f),
                       .339f,Kind::Pipe,Steam);
            }
        }
        if(c.bank<0){
            deck(-3.118f,3.118f,-17.783f,17.783f,c.deck-.424f,.917f,F::Glazed);
            b.box(at(0,c.deck-.298f,0),{5.833f,.249f,35.332f},Kind::Channel);
            for(float u:{-2.977f,2.977f})block(u-.139f,u+.139f,-17.777f,17.777f,c.deck-.447f,c.deck+.239f,F::Plaster);
        }
    }
    void build(){
        if(c.trade!=Concourse::Water)return;
        if(c.roof==Concourse::Court)cistern();
        else if(!intake())sluices();
    }
};
} // namespace gs
