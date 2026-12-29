#pragma once
#include "neighborhood.hpp"
namespace gs {

// Distances are measured out from the nearest track centre. On a viaduct
// the truss carries a second pavement, leaving the original track bed
// continuous. An express can pass someone walking along the inside edge.
struct StreetWorks {
    Fabric& b;
    using F=Finish;
    enum Trade {Post, Flower, Water, Freight};
    Trade trade;
    float hand,kerb,z;
    bool outside;
    static constexpr float inside=2.973f,lip=5.533f;
    V q(float d,float y,float t)const{return {hand*(d-40.f),Borough::street+y,z+t};}
    Basis face()const{return Basis::along(X*(-hand));}
    void skin(float a,float c,float low,float top,float l,float r,F coat){
        b.clad(q((a+c)*.5f,low,(l+r)*.5f),{c-a,top-low,r-l},coat);
    }
    bool room(float far,float height,float half)const{
        // Check the complete volume before placing a single support.
        // At a stop the loading door and its waiting space have priority.
        V c=q((inside+far)*.5f,height*.5f+.12f,0);
        V size{(far-inside)*.5f+.27f,height*.5f,half};
        auto clear=[&](auto& pieces){
            for(auto& s:pieces){
                auto d=abs3(s.c-c)-size-s.bound;
                if(d.x<0&&d.y<0&&d.z<0)return false;
            }
            return true;
        };
        if(!clear(b.ch.shapes)||!clear(b.ch.fittings))return false;
        for(auto& road:b.ch.roads)for(auto& v:road.points){
            auto d=abs3(v.p-c)-size;
            if(d.x<road.half&&d.y<1.44f&&d.z<road.half)return false;
        }
        return true;
    }
    void balcony(float reach,float half){
        skin(kerb,reach,-.682f,0,-half,half,F::StoneCap);
        b.bar(q(reach-.243f,-.894f,-half),q(reach-.243f,-.894f,half),.526f,.7f,Kind::Girder,Bay);
        for(int i=-2;i<=2;i++){
            float t=i*(half-.47f)*.5f;
            b.bar(q(kerb-.3f,-.918f,t),q(reach,-.918f,t),.414f,.483f,Kind::Girder,Spine);
            b.bar(q(kerb*.56f,-3.875f,t),q(reach-.37f,-1.12f,t),.367f,.413f,Kind::Girder,Steam);
            b.bar(q(kerb*.56f,-3.874f,t),q(kerb-.314f,-1.846f,t),.38f,.341f);
        }
        if(!b.broad()){
            b.railing(q(reach-.14f,0,-half+.12f),q(reach-.14f,0,half-.12f),1.075f);
            for(float side:{-1.f,1.f}){
                float t=side*(half-.118f);
                b.railing(q(kerb+.102f,0,t),q(reach-.166f,0,t),1.075f);
            }
        }
        auto& id=b.ch.id;
        float a=Borough::eave(id,b.seed,-1),c=Borough::eave(id,b.seed,1);
        rail(-a-z,-half);rail(half,c-z);
    }
    void rail(float a,float c){
        if(c-a<.5f||b.broad())return;
        float d=kerb-.129f;
        b.railing(q(d,0,a+.1f),q(d,0,c-.1f),1.064f);
        if(c-a>14.f){
            float t=lerp(a,c,.55f);
            b.unit(q(d,0,t),{.138f,3.64f,.149f},Kind::Lamp,Overlook);
        }
    }
    void counter(float t){
        float depth=trade==Post?1.173f:trade==Freight?1.381f:.966f;
        float rise=trade==Flower?.883f:trade==Water?1.134f:.989f;
        float center=(inside+lip)*.5f;
        unsigned pattern=trade==Flower?Shop:trade==Post?Station:trade==Water?Steam:Bay;
        b.unit(q(center,0,t),{lip-inside,rise,depth},Kind::Vault,pattern);
        b.ch.shortcuts.push_back({{q(center,0,t),{}},lip-inside,depth,rise,Shortcut::Counter,true});
    }
    void sluice(float t){
        // The conduit loop returns below the deck through the two risers.
        // The bottom of the hinged cover is also the visible duck line.
        constexpr float rise=1.262f;
        float a=inside+.131f,c=lip-.102f;
        for(float d:{a,c}){
            b.tube(q(d,0,t),q(d,2.362f,t),.123f,Kind::Pipe,Steam);
            b.unit(q(d,0,t),{.367f,.327f,.464f},Kind::Girder,Bay);
        }
        b.tube(q(a,2.259f,t),q(c,2.259f,t),.219f,Kind::Pipe,Steam);
        b.unit(q((a+c)*.5f,rise,t),{c-a+.14f,.828f,.824f},Kind::Gate,Steam);
        b.ch.shortcuts.push_back({{q((a+c)*.5f,0,t),{}},c-a-.26f,.824f,rise,Shortcut::Shutter,true});
        if(b.broad())return;
        for(float d:{a+.374f,c-.374f})
            b.tube(q(d-.072f,2.259f,t),q(d+.072f,2.259f,t),.276f,Kind::Pipe,Intake);
        b.tube(q(c,2.259f,t),q(c,3.555f,t),.173f,Kind::Pipe,Steam);
        b.tube(q(c,3.477f,t),q(c,3.747f,t),.218f,Kind::Pipe,Intake);
    }
    void sidings(){
        // Hopper shutters roll down from an overhead drum. A vertical
        // jamb on either side takes the guide rail down to the floor.
        constexpr float low=1.197f;
        float a=inside+.118f,c=lip-.087f;
        for(float d:{a,c}){
            skin(d-.106f,d+.106f,0,3.633f,-.224f,.224f,F::CastIron);
            skin(d-.14f,d+.14f,0,.273f,-.268f,.268f,F::Brick);
        }
        b.unit(q((a+c)*.5f,low,0),{c-a-.205f,2.114f,.273f},Kind::Gate,Shop);
        b.tube(q(a-.11f,3.374f,0),q(c+.11f,3.374f,0),.246f,Kind::Pipe,Intake);
        b.ch.shortcuts.push_back({{q((a+c)*.5f,0,0),{}},c-a-.214f,.413f,low,Shortcut::Shutter,true});
    }
    void dispatch(){
        Basis f=face();
        skin(7.312f,7.646f,0,4.563f,-3.32f,3.33f,F::Indigo);
        V shelf=q(7.308f,0,0);
        b.clad(shelf+f.z*.862f,{5.302f,1.114f,.932f},F::Wood,f);
        b.panel(shelf+Y*1.117f,f,5.293f,2.664f,.648f);
        if(!b.broad())b.prop(Monument::PostBoxes,shelf,f,3.801f,{5.29f,2,0});
        skin(3.161f,7.884f,4.189f,4.457f,-3.68f,3.68f,F::Copper);
        skin(3.155f,3.364f,3.978f,4.362f,-3.7f,3.7f,F::Brick);
        if(!b.broad())b.prop(Monument::Express,q(3.031f,4.049f,0),f,1.164f,{6.337f,0,0});
        for(float s:{-1.f,1.f}){
            float t=s*3.104f;
            b.unit(q(5.783f,0,t),{.207f,4.231f,.213f},Kind::Girder,Steam);
            b.brace(q(5.783f,2.756f,t),q(3.41f,4.19f,t),.157f);
            skin(5.796f,7.415f,0,4.102f,t-.08f,t+.08f,F::Glazed);
        }
        counter(-1.511f*hand);
    }
    void florists(){
        // A flower seller's potting bench extends out from the centre
        // of the stall. A planted trough gives the awning a back wall.
        Basis f=face();
        b.trough(q(6.523f,0,0),6.668f,1.724f,1.073f,f,0,0);
        if(!b.broad())b.prop(Monument::Cuttings,q(6.523f,1.073f,0),f,1.387f,{5.457f,0,1.248f});
        for(float s:{-1.f,1.f}){
            float t=s*3.557f;
            skin(6.342f,6.54f,0,3.954f,t-.118f,t+.118f,F::Wood);
            b.brace(q(6.36f,2.01f,t),q(4.843f,3.255f,t),.143f);
            b.bar(q(6.867f,3.894f,t),q(3.185f,2.819f,t),.193f,.153f,Kind::Girder,Steam);
        }
        V a=q(7.516f,4.227f,0),c=q(3.137f,2.944f,0);
        b.bar(a,c,7.814f,.157f,Kind::Awning,Shelter|Steam);
        if(!b.broad())b.tube(q(6.54f,2.296f,-3.619f),q(6.54f,2.296f,3.619f),.066f,Kind::Pipe);
        counter(.86f*hand);
    }
    void header(){
        sluice(0);
        for(float s:{-1.f,1.f}){
            V foot=q(6.773f,0,2.012f*s);
            float height=s>0?4.742f:3.211f;
            b.tube(foot,foot+Y*height,.707f,Kind::Pipe,Steam|Laundry);
            b.tube(foot+Y*(height-.306f),foot+Y*height,.831f,Kind::Pipe,Intake);
            b.tube(foot,foot+Y*.328f,.846f,Kind::Pipe,Intake);
            if(!b.broad()){
                b.tube(foot+Y*1.587f,foot+Y*1.752f,.749f,Kind::Pipe);
                V p=q(lip-.11f,3.318f,0);
                b.conduit({p,p+Z*(2.012f*s),foot+Y*3.318f},.134f);
            }
        }
    }
    void freight(){
        sidings();
        for(int i=-1;i<=1;i++){
            float t=i*2.054f;
            b.unit(q(6.76f,0,t),{1.63f,1.223f,1.932f},Kind::Load,i?Bay:0u);
            if(i*hand>=0)b.unit(q(6.7f,1.223f,t-.097f),{1.465f,1.146f,1.631f},Kind::Load);
        }
        b.bar(q(5.641f,3.823f,-3.473f),q(5.641f,3.823f,3.473f),.327f,.395f,Kind::Girder,Steam);
        for(float k:{-1.f,1.f}){
            float t=k*3.414f;
            b.unit(q(5.641f,0,t),{.242f,3.704f,.252f},Kind::Girder,Bay);
            b.brace(q(5.641f,2.558f,t),q(5.641f,3.752f,t-k*1.456f),.198f);
        }
    }
    bool build(bool surveyed){
        constexpr float wing=9.67f,half=10.78f;
        if(!surveyed&&!room(outside?wing:7.89f,5.18f,outside?half:4.75f))return false;
        if(outside)balcony(wing,half);
        switch(trade){
            case Post:dispatch();break;
            case Flower:florists();break;
            case Water:header();break;
            case Freight:freight();break;
        }
        return true;
    }
};
inline void Fabric::furnish(){
    auto id=ch.id;
    int bank=imod(id.x,5);
    if(bank>1||wharf||Drydock::inside(id)||Tideglass::stop(id,seed)||Weir::claims(id,seed)||
       Cradle::foundation(id,seed)||Siphon::terminal(id-CX))return;
    auto line=id-Cell{bank,0,0};
    float kerb=avenueWidth(line);
    bool outside=land.empty;
    if(!outside&&kerb<8.64f)return;
    u64 code=hashCell(id,seed+716253);
    float hand=bank?1.f:-1.f;
    int sign=(code&8)?1:-1;
    // Draw the trade from its neighbours. A run of exposed track serves
    // several different trades before it gets back to a full station.
    using S=StreetWorks;
    S::Trade use=S::Trade(imod(id.z+int(hashCell({id.x,0,floorDiv(id.z,4)},seed+7141)%4),4));
    if(auto station=Concourse::plan(id,seed)){
        if(station.trade==Concourse::Citrus)use=bank?S::Post:S::Flower;
        if(station.trade==Concourse::Foundry)use=S::Freight;
        if(station.trade==Concourse::Water)use=bank?S::Flower:S::Water;
    }else if(!outside){
        if(land.place==Place::Substation||land.place==Place::Purifier)use=S::Water;
        if(land.place==Place::Kilns)use=S::Freight;
    }
    S work{*this,use,hand,kerb,0,outside};
    if(!outside&&code%13<4)return;
    if(outside&&bank&&code%5<3){
        work.rail(-eave(id,seed,-1),eave(id,seed,1));
        return;
    }
    if(!outside&&level&&baySide==2)baySide=sideOfBay(Fabric(id,seed).make());
    if(!baySide)return;
    float center=10.18f+float((code/17)%9)*1.13f;
    for(int side:{sign,-sign}){
        if(baySide!=2&&baySide!=side)continue;
        float extent=eave(id,seed,side);
        float t=std::min(extent-(outside?11.32f:5.48f),center);
        if(imod(id.z,4)==0){
            int direction=imod(line.x,10)==0?1:-1;
            t=side*hand*direction>0?16.85f:18.35f;
        }
        if(t+(outside?11.f:5.f)>extent||t<8.f)continue;
        work.z=side*t;
        if(work.build(baySide!=2))return;
    }
    if(outside){
        work.z=0;
        work.rail(-eave(id,seed,-1),eave(id,seed,1));
    }
}
} // namespace gs
