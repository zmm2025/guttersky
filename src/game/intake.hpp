#pragma once
#include "stonework.hpp"
#include "cradle.hpp"

namespace gs {

// The two ends of a pressure shaft have a public concourse above the
// filters. The same stairs serve the fitters' walk and the dispatch floor.
struct AirCourt:Stonework {
    const Cradle& c;
    static constexpr float h=Cradle::terrace;
    static constexpr float soffit=Cradle::floor-2.316f;
    F clay,frame;
    Rng supply;
    bool cool;
    AirCourt(Borough& block,const Cradle& w,bool high)
        :Stonework{block},c(w),clay(high?F::Plaster:F::Fired),frame(high?F::Zinc:F::Copper),
        supply{hash64(block.ch.key+7799)},cool(high){}
    void light(V p,V size,bool blue=false){
        b.box(p,size,Kind::Lamp,Shelter|Branch|(blue?Reverse:Plain));
    }
    void beam(V a,V d,float width,float thick,F skin){
        b.bar(a,d,width,thick,Kind::Cladding,unsigned(skin));
    }
    // Entrance voussoirs sit over paired, ribbed castings. The space
    // between adjacent ribs is left open at ground level for side streets.
    void portal(V at,V facing,float clear,float base,float top,float depth){
        Basis f=Basis::along(facing);
        for(float k:{-1.f,1.f}){
            V a=at+f.x*((clear+1.097f)*k);
            b.clad(a,{2.194f,top,depth},clay,f);
            b.clad(a,{2.811f,.897f,depth+.736f},F::Basalt,f);
            b.clad(a+Y*(base-.478f),{2.653f,.647f,depth+.527f},frame,f);
            if(!b.broad()){
                for(float t:{-1.f,1.f}){
                    V p=a+facing*((depth*.5f+.124f)*t);
                    b.clad(p+Y*.89f,{.789f,base-1.361f,.374f},frame,f);
                    light(p+Y*(base*.432f)+facing*(.213f*t),{.264f,1.842f,.263f},cool);
                }
            }
        }
        if(b.level<3)vault({at+Y*base+facing*(depth*.5f),f},clear,top-base,depth,clay,frame);
        else b.clad(at+Y*(base+clear*.76f),{2*clear,top-base-clear*.76f,depth},clay,f);
        if(b.level==3)return;
        b.clad(at+Y*top,{2*clear+4.921f,.551f,depth+.492f},frame,f);
        V chain=at+Y*(base+clear-.138f);
        V pendant=chain-Y*3.412f;
        b.tube(chain+Y*.43f,pendant,.069f,Kind::Pipe,Reverse|Branch);
        b.prop(Monument::Lantern,pendant-Y*.561f,f,2.043f);
        light(pendant-Y*.492f,{.49f,.681f,.49f},cool);
    }
    void agency(V p,float sign,float w,float height,bool packets){
        V n=Z*sign;
        Basis f=Basis::along(n);
        F paint=supply.pick(3)?F::Wood:F::Plaster;
        b.clad(p-n*3.241f,{w,4.543f,6.482f},paint);
        b.clad(p-n*3.624f+Y*4.543f,{w-.482f,height-4.543f,5.716f},F::Mullion);
        b.clad(p-n*3.078f+Y*height,{w+.462f,.71f,7.436f},frame);
        b.clad(p-n*2.913f+Y*4.373f,{w+.163f,.562f,7.256f},clay);
        if(b.level==3)return;
        b.box(p+n*.124f+Y*1.987f,{w-1.216f,3.974f,.453f},Kind::Shopfront,packets?5:6,f);
        float cover=supply.range(2.276f,4.128f);
        beam(p+Y*4.442f,p+Y*3.91f+n*cover,w-.367f,.141f,
            packets?F::RedCanvas:cool?F::BlueCanvas:F::OchreCanvas);
        if(b.broad())return;
        for(float k:{1.f,-1.f}){
            V a=p+X*((w*.5f-.474f)*k);
            b.clad(a,{.513f,4.384f,.883f},frame);
            b.bar(a+Y*2.9f,a+Y*4.f+n*(cover-.077f),.121f,.117f,Kind::Girder);
        }
        light(p+n*1.289f+Y*4.046f,{w*.564f,.156f,.231f},!packets);
        if(packets){
            b.unit(p+n*2.081f+X*1.265f,{w*.57f,1.037f,1.163f},Kind::Counter,0,n);
            V a=p+n*2.613f-X*(w*.341f);
            b.unit(a,{1.852f,1.387f,1.293f},Kind::Load,Bay);
            b.unit(a+n*.143f+Y*1.387f,{1.573f,1.045f,1.111f},Kind::Load,Branch);
        }else{
            b.trough(p+n*2.14f+X*(w*.21f),w*.417f,1.486f,.638f,f,0,1.057f);
            V mail=p+n*.441f-X*(w*.215f);
            b.prop(Monument::PostBoxes,mail,f,3.81f,{5.054f,2,1.168f});
            b.clad(mail+n*.896f,{4.934f,1.114f,.836f},F::Wood,f);
        }
    }
    void platform(float s){
        shell();
        constexpr float row=15.341f;
        // Break up the long concourse with service bays. The stair at
        // the front gives access to the top of the inspection offices.
        for(int i:{-1,0,1}){
            float x=s*i*26.729f;
            float cap=14.392f+(i==1?2.028f:0);
            portal({x,h,row},X*s,6.84f,5.469f,cap,1.713f);
            if(i==1)continue;
            float r=x+s*13.365f;
            agency({r,h,29.86f},-1.f,18.226f,supply.range(7.812f,10.327f),i==0);
            if(i==0){
                float high=h+6.308f;
                slab(1.46f,25.561f,-7.322f,-1.684f,high,.759f,frame);
                for(float dx:{3.356f,14.192f,23.896f}){
                    V a={dx,h,-4.261f};
                    b.clad(a,{1.79f,high-h-.759f,2.849f},clay);
                    b.clad(a,{2.219f,1.748f,3.327f},F::Basalt);
                }
                flight({-10.168f,h,-4.503f},{1.46f,high,-4.503f},5.151f,-Z);
                if(!b.broad())b.railing({1.684f,high,-6.996f},{25.347f,high,-6.996f},.956f);
            }
        }
        for(int i=0;i<5;i++){
            // Keep the ends of the tank row clear of the stairs below.
            float x=-20.f+i*10.f;
            V p={x,h,-12.976f};
            float height=supply.range(10.284f,15.833f);
            float r=supply.range(2.854f,3.838f);
            b.tube(p,p+Y*height,r,Kind::Tank,(i&1)?Intake:0u);
            b.tube(p+Y*(height-.14f),p+Y*(height+1.453f),r*.498f,Kind::Pipe,Steam|Branch);
            b.tube(p+Y*(height+1.362f),p+Y*18.722f,.695f,Kind::Pipe,Reverse|Branch);
            if(b.broad())continue;
            V nozzle=p+Z*(r-.312f)+Y*2.168f;
            b.tube(nozzle,nozzle+Z*1.341f,.574f,Kind::Pipe,Steam|Branch);
            b.tube(nozzle+Z*1.187f,nozzle+Z*1.418f,.839f,Kind::Pipe,Reverse|Branch);
            b.tube(p+Y*(height-1.425f),p+Y*(height-.887f),r+.234f,Kind::Pipe,Steam|Branch);
        }
        b.tube({-21.215f,h+18.582f,-12.976f},{21.215f,h+18.582f,-12.976f},1.159f,Kind::Pipe,Steam);
        for(float dx:{-18.736f,18.736f}){
            V p={dx,h+18.582f,-12.976f};
            b.tube(p,p+Z*21.483f,.978f,Kind::Pipe,Steam|Branch);
            b.clad(p+Z*20.129f-Y*4.151f,{3.663f,5.794f,3.321f},frame);
        }
        // Timber stringers above the arcade. A pipe returns to the
        // narrow end of the concourse, beneath the curved housing.
        for(float k:{-1.f,1.f}){
            V p={0,h+16.532f,row+k*7.914f};
            b.clad(p-Y*1.755f,{56.72f,2.142f,1.479f},F::CastIron);
            b.tube(p-X*28.729f,p+X*28.729f,.441f,Kind::Pipe,Steam);
            if(b.broad())continue;
            for(int i:{-1,1}){
                V low=p+X*(26.725f*i)-Y*9.28f;
                beam(low,low-X*(8.329f*i)+Y*7.56f,1.005f,.738f,frame);
            }
        }
        for(float z:{3.395f,26.473f}){
            V p={s*33.425f,h,z};
            b.trough(p,3.464f,2.219f,.824f,{},0,1.121f);
            b.tree(p+Y*.721f,z<20?8.143f:6.817f,cool);
        }
        if(b.level<2){
            b.lamp({-13.743f,h,20.878f},-Z,3.404f,5.227f);
            b.lamp({13.458f,h,9.997f},Z,3.741f,4.996f);
            b.railing({-32.674f*s,h,-18.789f},{25.734f*s,h,-18.789f},.959f);
        }
    }
    // A street-facing filter house above each return stair. Split the
    // canopy along its ridge so the open end still frames the old city.
    void loggia(float t,float start,float end){
        float y=c.floor,span=(end-start)*t;
        float z=(start+end)*.5f;
        float roof=supply.range(11.377f,15.142f);
        float station=start+t*span*.373f;
        b.ch.halls.push_back({{0,y+roof*.5f,z},{13.934f,roof*.5f+2.834f,span*.496f+1.317f},
            {.282f,.196f,.132f},.542f});
        for(float k:{-1.f,1.f}){
            float x=k*18.639f;
            V p={x,y,station};
            float height=roof-.786f;
            b.clad(p,{10.37f,height,span*.467f},clay);
            b.clad(p+Y*height,{11.841f,2.471f,span*.527f},frame);
            b.clad(p+Y*(height+2.471f),{8.36f,4.974f,span*.431f},F::Mullion);
            b.clad(p+Y*(height+7.445f),{9.416f,.818f,span*.515f},F::CastIron);
            V spout=p+Y*(height+8.263f);
            b.tube(spout,spout+Y*8.959f,2.516f,Kind::Pipe,Reverse);
            b.tube(spout+Y*8.084f,spout+Y*9.685f,2.983f,Kind::Pipe,Steam|Branch);
            if(b.level<3){
                V inlet=p-X*(k*5.271f)+Y*(height*.577f);
                b.turbine(inlet,-X*k,3.39f);
                b.conduit({p+Y*5.194f,p+Y*5.194f+X*(7.348f*k),
                    {k*25.987f,y+5.194f,start+t*1.836f},{k*25.987f,soffit,start+t*1.836f}},.823f);
                b.trough({k*19.408f,y,lerp(start,end,.745f)},10.944f,2.248f,.823f,{},0,1.211f);
            }
            for(float v:{.138f,.704f}){
                V shoe={10.726f*k,y,lerp(start,end,v)};
                b.clad(shoe,{1.614f,roof,1.939f},F::CastIron);
                b.clad(shoe,{2.131f,1.312f,2.486f},frame);
                beam(shoe+Y*(roof-4.937f),shoe-X*(k*5.118f)+Y*(roof+.638f),1.087f,.846f,clay);
                if(!b.broad())light(shoe+Y*3.482f-X*(k*.891f),{.217f,3.584f,.627f},cool);
            }
            V eave={k*12.832f,y+roof,z},ridge={0,y+roof+3.851f,z};
            beam(eave,ridge,span*.913f,.484f,k*t<0?F::Skylight:F::Copper);
            b.clad({10.719f*k,y+roof-.471f,z},{2.084f,1.319f,span*.949f},frame);
            if(!b.broad()){
                for(int i=0;i<6;++i){
                    V shift=Z*(span*(i-2.5f)*.179f);
                    beam(eave+shift,ridge+shift,.372f,.773f,F::CastIron);
                }
                V p={k*11.14f,y,end-t*.521f};
                b.railing(p,{k*35.849f,y,p.z},.877f);
                b.lamp({k*27.14f,y,end-t*7.288f},-X*k,4.125f,4.323f);
            }
        }
        b.clad({0,y+roof+3.297f,z},{1.116f,1.324f,span*.964f},F::CastIron);
        if(!b.broad())for(int i:{-1,0,1}){
            V a={0,y+roof+3.338f,z+span*.31f*i};
            b.tube(a,a-Y*4.823f,.134f,Kind::Pipe,Reverse|Branch);
            b.prop(Monument::Lantern,a-Y*5.447f,{},2.588f);
        }
    }
    void shell(){
        // Two panes of rolled glass over the west and east walks. The
        // copper perimeter clearances keep the castings readable at dusk.
        for(float k:{-1.f,1.f}){
            V edge={0,h+17.276f,15.341f+k*9.774f};
            V ridge={0,h+19.739f,15.341f};
            beam(edge,ridge,57.261f,.182f,k>0?F::Skylight:F::Clear);
            b.clad(edge-Y*.764f,{57.554f,.932f,1.134f},frame);
            if(b.level<3)for(int i=-5;i<=5;i++){
                V a=X*(5.341f*i);
                beam(edge+a,ridge+a,.339f,.574f,frame);
            }
        }
        b.clad({0,h+19.416f,15.341f},{57.812f,.635f,.514f},F::Zinc);
    }
    // The filter towers are paired with clean gardens for the crews.
    // Keep the turning space from the underground stair on the inside.
    void yard(float t,float s){
        auto p=[&](float x,float y,float z){return V{s*x,h+y,t*z};};
        float outer=c.spanZ+t*c.datum-80.f;
        float front=std::max(-8.817f,outer+15.622f);
        float space=37.164f-front;
        float edge=front+space*.523f;
        float line=edge-3.433f;
        float height=supply.range(6.613f,8.118f);
        bool green=(s==t)!=cool;
        F arm=green?F::Wood:frame;
        // All four corners have a common service gallery and landing.
        constexpr float left=-15.6f,right=32.946f;
        float x=(left+right)*.5f;
        b.clad(p(x,height-.743f,line),{right-left,.743f,6.866f},green?F::Plank:F::Zinc);
        flight(p(left-1.946f*height,0,line),p(left,height,line),6.119f,-Z*t);
        for(int i=0;i<4;i++){
            V foot=p(left+3.025f+14.168f*i,0,line);
            b.clad(foot,{1.122f,height-.743f,1.347f},arm);
            b.clad(foot,{1.794f,.961f,1.953f},F::Basalt);
            for(float dx:{-1.f,1.f})
                beam(foot+Y*1.927f,foot+X*dx*3.027f+Y*(height-1.035f),.786f,.561f,arm);
        }
        if(b.level<2){
            b.railing(p(left+.187f,height,line-3.216f),p(10.623f,height,line-3.216f),.923f);
            b.railing(p(17.318f,height,line-3.216f),p(right-.226f,height,line-3.216f),.923f);
            light(p(-8.862f,height-1.012f,line),{8.626f,.242f,.384f},green);
            b.lamp(p(11.125f,height,line-2.816f),Z*t,3.517f,5.428f);
            b.railing(p(-32.979f,0,-18.811f),p(25.364f,0,-18.811f),.891f);
        }
        if(green){
            // Hot water from the cooler feeds a row of elevated beds.
            b.clad(p(x,height-.978f,edge+(37.164f-edge)*.5f),
                   {right-left,.978f,37.164f-edge},F::Fired);
            for(int i=0;i<5;i++){
                float at=left+4.972f+i*9.552f;
                V low=p(at,0,34.912f);
                b.clad(low,{1.643f,height-.978f,1.527f},frame);
                V q=p(at,height,edge+(37.164f-edge)*.592f);
                b.trough(q,6.527f,3.686f,1.039f,Basis::along(Z*t),i%2?2.183f:0,1.118f);
                float rise=supply.range(8.163f,15.823f);
                b.tree(q+Y*.892f,rise,i==1||i==4);
            }
            V tip=p(-19.237f,0,36.03f);
            b.tube(tip,tip+Y*(height+2.641f),2.813f,Kind::Tank,Intake);
            b.conduit({tip+Y*(height-2.137f),
                p(31.734f,height-2.137f,36.03f),p(31.734f,height-.911f,36.03f)},.381f);
            if(b.level<2)b.railing(p(left+.136f,height,36.987f),p(right-.152f,height,36.987f),1.063f);
        }else{
            float depth=37.f-edge;
            for(int i=0;i<3;i++){
                float at=-9.539f+i*17.821f;
                float roof=height+supply.range(11.919f,27.122f);
                V p0=p(at,0,edge+depth*.5f);
                F glaze=i!=1?F::Mullion:F::Basalt;
                b.clad(p0,{11.327f,height+4.373f,depth},clay);
                b.clad(p0+Y*(height+4.373f),{11.732f,roof-height-4.373f,depth+.269f},glaze);
                b.clad(p0+Y*roof,{13.082f,.914f,depth+1.281f},frame);
                b.clad(p0+Y*(height+4.127f)-Z*(t*1.312f),{12.863f,.659f,depth+3.778f},F::Zinc);
                if(i==1){
                    V tubeAt=p(at,roof+.914f,edge+depth*.5f);
                    b.tube(tubeAt,tubeAt+Y*9.764f,3.096f,Kind::Pipe,Reverse);
                    b.tube(tubeAt+Y*8.894f,tubeAt+Y*11.142f,3.675f,Kind::Pipe,Steam|Branch);
                    b.turbine(p(at,height+(roof-height)*.623f,edge-.167f),-Z*t,3.112f);
                }
                if(b.level<3){
                    b.box(p(at,height+1.982f,edge-.04f),{9.312f,3.964f,.654f},Kind::Shopfront,
                          i==0?8:i==1?3:10,Basis::along(-Z*t));
                    b.clad(p(at,0,edge-1.044f),{7.452f,1.227f,2.088f},F::Zinc);
                    light(p(at,height+3.959f,edge-2.f),{5.694f,.222f,.367f});
                }
            }
        }
        for(int i=0;i<4;i++){
            float dx=-29.16f+18.371f*i;
            V seat=p(dx,0,front-2.892f);
            b.trough(seat,9.535f,2.124f,.879f,Basis::along(Z*t),0,.786f);
            if(green||i==0)b.tree(seat+Y*.786f,supply.range(6.318f,10.846f),i==2);
        }
    }
    void vestibule(){
        constexpr float row=15.341f;
        for(float k:{-1.f,1.f}){
            V shoe={28.194f*k,h,row};
            portal(shoe,X*k,6.84f,6.692f,17.689f,2.387f);
            for(float t:{-1.f,1.f}){
                V pier=shoe+Z*(t*7.934f);
                b.clad(pier+Y*18.223f,{2.913f,soffit-h-18.223f,2.871f},frame);
                beam(pier+Y*11.316f,pier+Y*20.848f-X*(k*10.47f),1.59f,1.246f,frame);
                b.clad(pier+Y*20.238f-X*(k*10.839f),{22.317f,1.519f,1.389f},F::CastIron);
                V bottom={k*8.256f,h,c.datum+t*10.247f};
                b.clad(bottom,{2.243f,soffit-h,2.276f},clay);
                b.clad(bottom,{2.874f,1.182f,2.641f},F::Basalt);
                b.clad(bottom+Y*18.698f,{2.779f,1.574f,2.791f},frame);
                if(!b.broad()){
                    V left=bottom-X*k*1.191f;
                    light(left+Y*3.393f,{.226f,4.967f,.517f},t<0);
                    b.clad(left+Y*6.014f,{.833f,.56f,1.527f},frame);
                }
                // Flank the steps with pipes that rise with the stair,
                // then turn through the floor of the transfer hall.
                V a={k*6.076f,h,c.datum+t*15.86f};
                V top={a.x,soffit-2.417f,c.datum+t*45.964f};
                b.conduit({a,a+Y*2.623f,top,top+Y*2.417f},.682f);
                for(float u:{.32f,.76f}){
                    V p=lerp(a,top,u);
                    b.clad({p.x,h,p.z},{1.173f,p.y-h,1.117f},F::CastIron);
                    if(!b.broad())light(p+Y*2.384f-X*(.352f*k),{.297f,1.146f,.364f},t<0);
                }
            }
            agency({k*16.817f,h,-12.316f},1,10.156f,7.414f,k>0);
            b.trough({k*15.269f,h,26.746f},8.138f,2.457f,.671f,{},0,.831f);
            b.tree({k*17.862f,h+.648f,26.746f},11.427f,!cool);
        }
        // Coils of opal glass suspended above the landing.
        V ring={0,soffit-.533f,c.datum};
        int n=b.level>1?10:18;
        auto spoke=[&](int i){return V{cosf(2*pi*i/n),0,sinf(2*pi*i/n)};};
        for(int i=0;i<n;i++){
            V a=ring+spoke(i)*6.357f-Y*7.72f;
            V d=ring+spoke(i+1)*6.357f-Y*7.72f;
            beam(a,d,.73f,.893f,frame);
            if(b.level>1)continue;
            beam(a-Y*.714f,d-Y*.714f,.395f,.515f,F::Opal);
            if(i%3)continue;
            b.tube(a,a+Y*8.253f,.143f,Kind::Pipe,Reverse|Branch);
            b.tube(a,a-Y*3.385f,.063f,Kind::Pipe,Steam|Branch);
            b.prop(Monument::Lantern,a-Y*3.684f,{},1.763f);
        }
    }
    // Air is drawn from the street, passed through filters and piped
    // to the upper machinery. Leave both main axes of the street open.
    void filters(Cell d){
        constexpr float street=Borough::street;
        bool outer=d.x!=0;
        float s=d.z<0?-1.f:1.f;
        int which=supply.pick(3);
        for(float k:{-1.f,1.f}){
            float line=outer?s*21.526f:k*20.618f;
            V p={k*16.791f,street,line};
            float height=supply.range(17.385f,29.486f);
            float r=supply.range(4.799f,6.736f);
            b.tube(p,p+Y*height,r,Kind::Tank,which==0?Intake:0u);
            V a=p+Y*height;
            b.tube(a-Y*.571f,a+Y*1.965f,r*.487f,Kind::Pipe,Steam|Branch);
            b.tube(a+Y*1.872f,{p.x,h-1.527f,p.z},1.847f,Kind::Pipe,Reverse);
            if(b.level==3)continue;
            V u=Z*(line<0?1.f:-1.f);
            V q=p+u*(r-.683f)+Y*6.425f;
            b.tube(q,q+u*1.898f,2.323f,Kind::Pipe,Reverse|Branch);
            b.turbine(q+u*2.019f,u,1.895f);
            // Access walk above the cleanout doors.
            V lo=p+u*(r+1.268f),deck=lo+Y*10.867f;
            b.clad(deck-Y*.884f,{13.136f,.884f,4.126f},frame);
            for(float t:{-1.f,1.f}){
                V q=lo+X*(5.991f*t);
                b.clad(q,{1.043f,9.983f,1.542f},F::CastIron);
                beam(q+Y*4.933f,q+Y*9.613f-X*(t*3.916f),.586f,.497f,frame);
            }
            if(b.broad())continue;
            b.railing(deck-X*6.386f+u*1.863f,deck+X*6.386f+u*1.863f,.964f);
            light(deck-Y*1.071f+u*1.164f,{9.171f,.394f,.313f},which==1);
            b.tube(p+Y*1.274f,p+Y*2.738f,r+.471f,Kind::Pipe,Steam|Branch);
            b.tube(a-Y*2.247f,a-Y*1.324f,r+.221f,Kind::Pipe,Steam|Branch);
            b.lamp(p-X*(k*(r+1.782f)),u,3.486f,4.95f);
        }
    }
};
} // namespace gs
