#pragma once
#include "tenements.hpp"

namespace gs {

// The dock, tide gate and artisans' street share a single survey. The
// frames are parallel on this bank of the fold. Each section can be
// visited, lit and streamed independently of its neighbours.
struct Drydock:Houses {
    static constexpr Cell slip{3,0,2};
    static bool inside(Cell id){
        return !id.y&&id.x>=1&&id.x<=4&&(id.z==2||(id.z==3&&id.x>=2));
    }
    static constexpr float street=Borough::street,deck=-7.224f,keel=-23.354f,
        pit=-25.48f,ledge=3.824f,joist=14.812f,ridge=Cradle::terrace;
    int bay;
    float center;
    Rng cargo;
    explicit Drydock(Borough& block):Houses{block},bay(int(block.ch.id.x-slip.x)),
        center(80.f*bay),cargo{hash64(block.ch.key+4017)}{}
    V p(float x,float y,float z)const{return {x-center,y,z};}
    void floor(float l,float r,float n,float s,float y,float thick,F coat){
        slab(l-center,r-center,n,s,y,thick,coat);
    }
    void pier(V foot,float w,float d,float top,F coat){
        b.clad(foot,{w,top-foot.y,d},coat);
    }
    void rail(V a,V z,float h=.952f){
        if(close())b.railing(a,z,h);
    }
    void stair(V a,V z,float width,V outside){
        if(a.y>z.y)std::swap(a,z);
        flight(a,z,width,outside);
    }
    void lamp(V a,V size,bool cold=false){
        b.box(a,size,Kind::Lamp,Shelter|Branch|(cold?Reverse:Plain));
    }
    void plate(V a,V normal,int i,float h=1.f){
        if(b.level<3)b.prop(Monument::Registry,a,Basis::along(normal),h,{0,float(i)});
    }
    void bitt(V a,float r=.33f){
        if(!close())return;
        b.tube(a,a+Y*.172f,r*1.33f,Kind::Pipe,Reverse);
        b.tube(a+Y*.172f,a+Y*.747f,r*.873f,Kind::Pipe);
        b.tube(a+Y*.747f,a+Y*.931f,r*1.225f,Kind::Pipe,Steam|Branch);
    }
    void crate(V foot,float w,float h,float d,bool red){
        b.clad(foot,{w,h,d},red?F::Fired:F::Plank);
        if(!close())return;
        for(float k:{-1.f,1.f}){
            b.clad(foot+X*(k*w*.353f)-Y*.019f,{.118f,h+.061f,d+.067f},F::CastIron);
            truss(foot-X*(w*.44f)+Y*.09f+Z*(k*d*.502f),
                  foot+X*(w*.44f)+Y*(h-.11f)+Z*(k*d*.502f),.069f,.138f,F::Wood);
        }
    }

    // The bilge narrows into a keel between two rows of shores.
    struct Station {float x,beam,floor;};
    static constexpr Station frames[]={
        {-78.612f,3.27f,-15.17f},{-75.36f,6.55f,-18.41f},{-68.61f,9.645f,-21.4f},
        {-60.36f,10.76f,keel},{-50.51f,11.23f,keel},{-40.f,11.23f,keel},
        {-19.38f,11.23f,keel},{12.12f,11.23f,keel},{22.48f,10.61f,keel},
        {32.54f,8.713f,keel+.74f},{40.f,6.33f,keel+1.86f},{47.22f,3.41f,-18.45f},
        {53.72f,.57f,-16.3f}
    };
    V shell(Station f,int course,float k)const{
        constexpr float flare[]={.147f,.654f,.908f,1,1,1,1,1};
        float y[]={f.floor,f.floor*.683f+deck*.317f,f.floor*.43f+deck*.57f,
                   deck-4.926f,deck-4.422f,deck-1.056f,deck-.522f,deck};
        return p(f.x,y[course],k*flare[course]*f.beam);
    }
    void hull(){
        // Keep the actual bow outline and rubbing strakes at the skyline.
        for(int i=1;i<int(std::size(frames));i++){
            auto a=frames[i-1],d=frames[i];
            if(a.x<center-40||d.x>center+40)continue;
            quad(shell(a,7,-1),shell(a,7,1),shell(d,7,1),shell(d,7,-1),F::Plank);
            quad(shell(a,0,1),shell(a,0,-1),shell(d,0,-1),shell(d,0,1),F::CastIron);
            for(float k:{-1.f,1.f}){
                Station l=k>0?a:d,r=k>0?d:a;
                for(int j=0;j<7;j++){
                    constexpr F paints[]={F::CastIron,F::Fired,F::Fired,F::Plaster,F::Indigo,F::Straw,F::Basalt};
                    quad(shell(l,j,k),shell(r,j,k),shell(r,j+1,k),shell(l,j+1,k),paints[j]);
                    if(i==1||i==int(std::size(frames))-1){
                        if((i==1)==(k>0)){
                            auto u=i==1?a:d;
                            quad(shell(u,j,-k),shell(u,j,k),shell(u,j+1,k),shell(u,j+1,-k),F::Basalt);
                        }
                    }
                }
                if(b.level==3)continue;
                V out=norm(cross(shell(r,7,k)-shell(l,7,k),Y));
                V m=shell(l,6,k),n=shell(r,6,k);
                truss(m+out*.13f,n+out*.13f,.338f,.282f,F::Zinc);
                if(!close())continue;
                int count=std::max(1,int(len(n-m)/2.986f));
                for(int j=0;j<count;j++){
                    if(i==8||i==9)continue;
                    V glass=lerp(m,n,(j+.5f)/count)-Y*1.838f;
                    b.tube(glass-out*.06f,glass+out*.192f,.505f,Kind::Pipe,Steam|Branch);
                    b.clad(glass+out*.202f-Y*.236f,{.49f,.472f,.04f},
                        (i+j)%3?F::Warm:F::Opal,Basis::along(out));
                }
                if(i==8)plate(lerp(m,n,.5f)+out*.046f-Y*2.029f,out,0,1.638f);
                if(i>9||i<5){
                    V u=shell(l,7,k)-out*.417f,v=shell(r,7,k)-out*.417f;
                    rail(lerp(u,v,.042f),lerp(u,v,.958f),.893f);
                }
            }
        }
        for(int i=0;i<15;i++){
            float x=-58.48f+i*6.271f;
            if(fabsf(x-center)>40)continue;
            b.clad(p(x,pit,0),{3.11f,keel-pit,5.334f},F::Wood);
            if(b.level>=3)continue;
            for(float k:{-1.f,1.f}){
                V a=p(x,pit,10.113f*k),c=p(x,keel+5.18f,6.915f*k);
                truss(a,c,.745f,.745f,F::Plank);
                b.clad(a,{1.426f,.593f,1.624f},F::Basalt);
                if(close())truss(a+Y*.074f,p(x,pit+.074f,k*2.614f),.383f,.22f,F::Copper);
            }
        }
    }
    // Dry stone courses form long steps along the sides of the dock.
    // Leave the strips along both hull sides clear to run end to end.
    void foundation(){
        float l=std::max(-94.12f,center-40),r=std::min(66.169f,center+40);
        constexpr float rim=20.413f;
        floor(l,r,-14.548f,14.548f,pit,3.14f,F::Basalt);
        for(float k:{-1.f,1.f}){
            float n=k>0?rim:-40.f,s=k>0?40.f:-rim;
            floor(center-40,center+40,n,s,street,2.719f,k<0?F::Terrazzo:F::Shale);
            auto rebate=[&](float a,float d,float lo,float hi,float top,float thick,F coat){
                if(k<0)floor(-d,-a,-hi,-lo,top,thick,coat);
                else floor(a,d,lo,hi,top,thick,coat);
            };
            constexpr float end=5.428f,foot=end+19.834f;
            int parts=b.level==3?3:9;
            for(int j=0;j<parts;j++){
                float a=lerp(14.548f,rim,float(j)/parts);
                float d=lerp(14.548f,rim,float(j+1)/parts);
                float level=lerp(pit,street,float(j+1)/parts);
                auto course=[&](float u,float v){
                    rebate(u,v,a,d,level,level-pit+3.21f+.044f*j,j%3?F::Shale:F::Zinc);
                };
                if(bay)floor(l,r,k<0?-d:a,k<0?-a:d,level,level-pit+3.21f+.044f*j,j%3?F::Shale:F::Zinc);
                else{course(-40,-11.484f);course(foot+4.864f,40);}
            }
            if(!bay){
                // One opposing pair of stairs in the stone courses. A
                // second pair reaches the gantries without a lap of the hull.
                auto q=[&](float x,float y){return p(x*k,y,k*17.484f);};
                rebate(end,foot+4.864f,14.548f,rim,pit,3.712f,F::Basalt);
                rebate(-11.484f,end,14.548f,rim,street,street-pit+3.763f,F::Zinc);
                if(k<0){
                    // Two flights leave the same landing side by side,
                    // one for the gallery and one for the keel blocks.
                    stair(p(-foot,pit,-15.899f),p(-end,street,-15.899f),2.598f,Z);
                    stair(p(-foot,deck,-18.929f),p(-end,street,-18.929f),2.718f,-Z);
                    floor(-29.464f,-foot,-20.882f,-17.178f,deck,.526f,F::Zinc);
                    pier(p(-28.745f,pit,-19.683f),.723f,.751f,deck-.526f,F::CastIron);
                }else stair(q(foot,pit),q(end,street),4.731f,k*Z);
                stair(q(-6.267f,street),q(-23.636f,deck),4.086f,-k*Z);
                rebate(-28.877f,-23.636f,15.053f,20.882f,deck,.579f,F::Zinc);
                pier(p(-26.14f*k,pit,13.793f*k),.664f,.61f,deck-.791f,F::Copper);
                truss(p(-26.14f*k,deck-.791f,13.793f*k),p(-26.14f*k,deck-.791f,21.79f*k),.431f,.482f,F::CastIron);
            }
            for(int j:{-1,1}){
                V a=p(center+j*24,street-2.719f,k*29.12f);
                b.clad(p(center+j*24,-132.f,k*29.12f),{5.612f,a.y+132.f,5.734f},F::Basalt);
                if(b.level<3)truss(a-Y*19,a+X*j*13.355f-Y*1.37f,2.54f,2.46f,F::CastIron);
            }
        }
        if(bay<0){
            floor(-120,-94.12f,-rim,rim,street,street-pit+3.14f,F::Shale);
            for(float k:{-1.f,1.f}){
                stair(p(-94.12f,street,k*10.85f),p(-73.15f,pit,k*10.85f),4.27f,k*Z);
                bitt(p(-95.66f,street,k*7.24f));
            }
        }
        if(bay>0){
            floor(r,76.217f,-rim,rim,street,street-pit+3.14f,F::CastIron);
            for(float k:{-1.f,1.f}){
                stair(p(r,street,k*11.61f),p(44.37f,pit,k*11.61f),4.17f,k*Z);
                bitt(p(67.93f,street,k*8.46f));
            }
        }
    }
    void gangway(){
        // The fitters can cross the vessel at the cargo hatch or get to
        // the bridge through the half-deck. No posts in either opening.
        float l=std::max(-63.728f,center-40),r=std::min(47.451f,center+40);
        for(float k:{-1.f,1.f}){
            auto q=[&](float x,float y,float z){return p(x,y,z*k);};
            floor(l,r,k<0?-26.115f:20.882f,k<0?-20.882f:26.115f,deck,.794f,F::Zinc);
            float edge=bay<0?-1.f:1.f;
            if(bay){
                float origin=bay<0?l:r;
                V a=q(origin,deck,23.498f),b=q(origin+edge*18.721f,street,23.498f);
                stair(a,b,4.845f,Z*k);
            }
            int start=bay<0?-6:bay>0?4:-4;
            for(int i=start;i<start+(bay<0?2:bay>0?1:8);i++){
                float x=i*10.f+4.63f;
                V low=q(x,street,23.61f);
                pier(low,1.056f,1.257f,deck-.794f,F::CastIron);
                if(!close())continue;
                for(float t:{-1.f,1.f}){
                    truss(low+Y*5.71f,low+X*(2.593f*t)+Y*7.91f,.476f,.497f,F::Copper);
                }
                lamp(low+Y*6.628f-X*1.352f,{.386f,1.587f,.452f},k>0);
            }
            if(bay==0){
                for(float x:{-32.73f,-.416f}){
                    floor(x-2.471f,x+2.471f,k<0?-20.882f:11.23f,k<0?-11.23f:20.882f,deck,.481f,F::Plank);
                    rail(q(x+2.24f,deck,11.81f),q(x+2.24f,deck,20.753f));
                    bitt(q(x-2.894f,deck,10.114f));
                    bitt(q(x+3.047f,deck,10.114f));
                }
                if(k<0){
                    // A transfer gate in the rail under the overhead crane.
                    floor(24.576f,29.592f,-20.882f,-9.197f,deck+.142f,.444f,F::Plank);
                    rail(q(29.356f,deck+.142f,10.077f),q(29.356f,deck+.142f,20.4f));
                }
                for(auto [x,y]:{std::pair{-39.15f,-35.9f},{-29.65f,-3.616f},{2.78f,19.644f}}){
                    if(x< -20&&x> -34)rail(q(-23.34f,deck,20.986f),q(y,deck,20.986f));
                    else rail(q(x,deck,20.986f),q(y,deck,20.986f));
                    if(k<0||x<0)rail(q(x,deck,10.876f),q(y,deck,10.876f),.827f);
                }
            }else{
                rail(q(l+.68f,deck,21.048f),q(r-.62f,deck,21.048f));
            }
        }
    }
    // A fan of timber ribs closes the blind end. The middle purlins
    // carry narrow glass strips up the pitch of the roof.
    static constexpr float hip=-80.f,depth=28.62f;
    static constexpr float run[]={0,3.141f,5.923f,11.711f,15.02f,22.814f,25.317f,depth};
    static float pitch(float z){return ridge-.558f*std::max(0.f,z-run[1]);}
    V roof(float x,float z)const{return p(x,pitch(fabsf(z)),z);}
    void rib(V at,V out,bool end){
        V edge=at+out*27.71f;
        float top=pitch(27.71f)-.56f;
        V knee=edge+Y*(joist-5.29f),peak=at+Y*(ridge-2.575f);
        pier(edge+Y*street,1.397f,1.341f,top,F::CastIron);
        pier(edge+Y*street,1.981f,2.018f,street+1.589f,F::Zinc);
        truss(edge+Y*top,peak,.718f,.814f,F::Wood);
        truss(knee,edge-out*9.1f+Y*(top+4.756f),.677f,.832f,F::Wood);
        if(b.level==3)return;
        V tie=at+Y*(top-1.695f);
        truss(edge+Y*(top-1.695f),tie,.662f,.744f,F::Plank);
        for(int j=1;j<=3;j++){
            V bottom=tie+out*(6.9275f*j);
            V high=at+out*(6.9275f*j)+Y*lerp(peak.y,top,j*.25f);
            truss(bottom,high,.459f,.418f,F::Copper);
            truss(bottom-out*6.9275f,high,.457f,.526f,F::Wood);
            if(!close())continue;
            b.clad(bottom-Y*.589f,{.892f,1.081f,.881f},F::CastIron);
            if(j==2||end)lamp(bottom-Y*1.087f,{.586f,1.27f,.568f});
        }
        if(!end)truss(tie,peak,.522f,.512f,F::Copper);
        if(close()){
            for(float t:{street+2.117f,deck-.771f,ledge,joist}){
                b.clad(edge+Y*t,{1.826f,.721f,1.71f},F::Copper);
            }
            V joint=edge+Y*(street+3.716f);
            lamp(joint-out*.816f,{.437f,1.95f,.456f},true);
            if(!end){
                V a=edge-out*.952f;
                b.tube(a+Y*(deck+.314f),a+Y*(joist-.79f),.192f,Kind::Pipe,Steam|Branch);
            }
        }
    }
    void clerestory(float x,float k){
        // Cast frames on the outside of the truss posts. Leave the open
        // end of the berth and the through routes clear of the glass.
        auto q=[&](float a,float y,float z=27.89f){return p(x+a,y,k*z);};
        V middle=q(0,9.112f);
        b.clad(middle,{9.006f,7.049f,.216f},F::Skylight);
        b.clad(q(0,8.437f),{9.23f,.675f,.814f},F::Plank);
        if(b.level>1)return;
        for(int i=-1;i<=1;i++){
            V base=q(i*2.258f,9.113f);
            b.clad(base,{.217f,7.048f,.48f},F::CastIron);
        }
        truss(q(-4.559f,12.649f),q(4.559f,12.649f),.417f,.255f,F::Wood);
        if(x< -40||x>14){
            b.clad(q(0,street-.08f),{9.07f,4.941f,1.175f},F::Fired);
            b.clad(q(0,street+4.861f),{9.161f,.382f,1.357f},F::Zinc);
            b.clad(q(0,street+5.243f),{9.017f,7.143f,.382f},F::Mullion);
            for(float t:{-1.f,1.f}){
                truss(q(t*4.493f,-2.283f),q(0,7.98f),.711f,.572f,F::Wood);
            }
        }
    }
    void lantern(){
        float l=std::max(hip,center-40),r=std::min(48.f,center+40);
        for(float k:{-1.f,1.f}){
            for(int i=1;i<8;i++){
                float n=run[i-1]*k,f=run[i]*k;
                F material=i==2||i==4||i==6?F::Skylight:i==1?F::Zinc:F::Copper;
                V a=roof(l,n),u=roof(l,f),q=roof(r,f),c=roof(r,n);
                if(k>0)quad(a,u,q,c,material);
                else quad(c,q,u,a,material);
                F lining=material==F::Skylight?F::Skylight:F::Plank;
                V down=Y*.275f;
                if(k>0)quad(c-down,q-down,u-down,a-down,lining);
                else quad(a-down,u-down,q-down,c-down,lining);
                if(b.level<3)truss(u-Y*.332f,q-Y*.332f,.412f,.715f,i%2?F::Zinc:F::Plank);
                if(bay!=-1)continue;
                int sections=b.level>1?8:16;
                auto spoke=[&](int j,float z){
                    float angle=j*pi*.5f/sections;
                    return p(hip-fabsf(z)*sinf(angle),pitch(fabsf(z)),z*cosf(angle));
                };
                for(int j=0;j<sections;j++){
                    auto a=spoke(j,n),c=spoke(j+1,n),u=spoke(j,f),d=spoke(j+1,f);
                    if(k>0){facet(a,d,u,material);if(i>1)facet(a,c,d,material);}
                    else{facet(u,d,a,material);if(i>1)facet(d,c,a,material);}
                    if(k>0){facet(u-down,d-down,a-down,lining);if(i>1)facet(d-down,c-down,a-down,lining);}
                    else{facet(a-down,d-down,u-down,lining);if(i>1)facet(a-down,c-down,d-down,lining);}
                    if(!close())continue;
                    truss(u-Y*.316f,d-Y*.316f,.314f,.617f,F::Plank);
                }
            }
            if(bay<0){
                V root=p(hip,0,0);
                for(int j=0;j<=6;j++){
                    if(j==6&&k>0)break;
                    float angle=j*pi/12.f;
                    V n=-X*sinf(angle)+Z*(k*cosf(angle));
                    rib(root,n,true);
                }
            }
            int first=bay<0?-7:bay?4:-4;
            int end=bay<0?-4:bay?5:4;
            for(int i=first;i<end;i++){
                float x=i*10.f+2.f;
                rib(p(x,0,0),Z*k,false);
                if(i<4)clerestory(x+5.f,k);
                if(!close())continue;
                for(int j:{-1,1}){
                    float u=x+j*2.812f;
                    if(u<l||u>r)continue;
                    truss(roof(u,k*3.14f)-Y*.275f,roof(u,k*depth)-Y*.275f,.38f,.412f,F::Wood);
                }
            }
            if(close()){
                float along=k<0?depth-.327f:depth-.255f;
                truss(roof(l,k*along)-Y*.931f,roof(r,k*along)-Y*.931f,.717f,1.517f,F::CastIron);
            }
        }
        if(bay<0){
            float eave=pitch(depth)+.151f;
            floor(-120,hip-depth+.663f,-3.462f,3.462f,eave,.861f,F::Zinc);
            pier(p(-116.913f,street,-1.681f),1.361f,1.425f,eave-.86f,F::CastIron);
            truss(p(-116.913f,5.613f,-1.681f),p(-109.615f,eave-.867f,1.981f),.811f,.771f,F::Wood);
            rail(p(-119.817f,eave,3.211f),p(-109.258f,eave,3.211f));
            V hub=p(hip,ridge,0);
            b.tube(hub-Y*16.778f,hub-Y*1.042f,2.355f,Kind::Pipe,Steam|Branch);
            b.tube(hub-Y*17.381f,hub-Y*15.644f,3.642f,Kind::Pipe,Reverse);
            b.turbine(hub-Y*17.514f,-Y,3.292f);
        }
        if(bay>0){
            V a=p(47.14f,12.557f,0);
            truss(a-Z*27.664f,a+Z*27.664f,1.77f,2.747f,F::Zinc);
            plate(a+X*.899f,X,1,1.735f);
        }
        V mid=p((l+r)*.5f,2.35f,0);
        if(bay<0)mid.x-=14.16f;
        b.ch.halls.push_back({mid,{(r-l)*.5f+(bay<0?14.16f:0.f),27.57f,27.36f},
            {.493f,.706f,.837f},.871f});
    }
    void scaffold(){
        // The upper gallery crosses above the ship's prow. Long steps
        // from either gallery climb up to the truss seats and gutter walk.
        for(float k:{1.f,-1.f}){
            auto q=[&](float x,float y,float z){return p(x,y,k*z);};
            if(bay<0){
                stair(q(-69.91f,deck,30.93f),q(-49.41f,ledge,30.93f),4.338f,Z*k);
                floor(-75.17f,-69.91f,k<0?-33.34f:23.754f,k<0?-23.754f:33.34f,deck,.812f,F::CastIron);
                if(k>0){
                    floor(-74.886f,-69.113f,33.34f,40.f,deck,.722f,F::Plank);
                    rail(q(-74.667f,deck,33.468f),q(-74.667f,deck,39.871f));
                }
                stair(q(-75.17f,deck,31.026f),q(-94.12f,street,31.026f),4.319f,-Z*k);
                floor(-49.41f,-40,k<0?-33.34f:28.816f,k<0?-28.816f:33.34f,ledge,.786f,F::Plank);
                for(float x:{-72.47f,-45.35f}){
                    pier(q(x,street,30.86f),1.449f,1.323f,x<-60?deck-.812f:ledge-.786f,F::Zinc);
                }
                continue;
            }
            if(bay)continue;
            stair(q(-27.42f,deck,23.574f),q(-6.684f,ledge,23.574f),4.438f,Z*k);
            floor(-6.684f,31.624f,k<0?-26.046f:21.088f,k<0?-21.088f:26.046f,ledge,.621f,F::Plank);
            floor(-40,-30.661f,k<0?-33.34f:28.816f,k<0?-28.816f:33.34f,ledge,.786f,F::Plank);
            floor(-37.817f,-31.677f,k<0?-28.816f:21.184f,k<0?-21.184f:28.816f,ledge,.534f,F::Plank);
            stair(q(-30.661f,ledge,31.106f),q(-10.552f,joist,31.106f),4.307f,Z*k);
            floor(-10.552f,-3.169f,k<0?-33.527f:28.866f,k<0?-28.866f:33.527f,joist,.72f,F::Plank);
            stair(q(-3.169f,joist,31.106f),q(3.431f,pitch(depth),31.106f),4.238f,Z*k);
            floor(3.431f,14.161f,k<0?-33.527f:depth,k<0?-depth:33.527f,pitch(depth),.724f,F::Plank);
            // Passing between two ribs, a balcony brings both stairways
            // together on the same level as the ship's wheelhouse.
            floor(-5.551f,-.923f,k<0?-33.34f:26.046f,k<0?-26.046f:33.34f,ledge,.61f,F::Plank);
            // An outside route at the same height runs clear of the stair.
            floor(-38.669f,-.923f,k<0?-38.221f:33.34f,k<0?-33.34f:38.221f,ledge,.675f,F::Zinc);
            if(k<0){
                stair(q(-.923f,ledge,35.929f),q(23.884f,pitch(depth),35.929f),4.393f,Z*k);
                floor(23.884f,30.317f,-38.282f,-depth,pitch(depth),.667f,F::Zinc);
                for(float t:{25.627f,28.941f}){
                    pier(q(t,street,30.466f),1.271f,1.17f,pitch(depth)-.667f,F::CastIron);
                    truss(q(t,joist-3.f,30.616f),q(t,pitch(depth)-.78f,37.619f),.591f,.637f,F::Zinc);
                }
                rail(q(24.367f,pitch(depth),38.113f),q(30.089f,pitch(depth),38.113f));
            }
            if(k<0)rail(q(-38,ledge,37.994f),q(-1.319f,ledge,37.994f));
            else{
                rail(q(-38,ledge,37.994f),q(-22.148f,ledge,37.994f));
                rail(q(-16.804f,ledge,37.994f),q(-1.319f,ledge,37.994f));
            }
            for(float x:{-35.118f,-14.444f}){
                pier(q(x,street,36.378f),1.067f,1.471f,ledge-.675f,F::CastIron);
                truss(q(x,ledge-.697f,34.778f),q(x,street+6.64f,27.62f),.731f,.772f,F::Copper);
            }
            for(float x:{-.719f,9.757f,25.762f}){
                pier(q(x,deck,25.371f),.639f,.683f,ledge-.621f,F::Copper);
                truss(q(x,deck+6.647f,25.371f),q(x,ledge-.634f,21.647f),.478f,.496f,F::CastIron);
            }
            rail(q(-3.774f,ledge,21.242f),q(23.95f,ledge,21.242f));
            rail(q(24.57f,ledge,26.f),q(31.243f,ledge,26.f));
            pier(q(-6.771f,street,31.331f),1.093f,1.148f,joist-.72f,F::CastIron);
            pier(q(11.492f,street,31.611f),1.625f,1.466f,pitch(depth)-.724f,F::CastIron);
        }
        if(bay)return;
        floor(24.317f,31.624f,-21.088f,21.088f,ledge,.843f,F::Copper);
        for(float k:{1.f,-1.f}){
            rail(p(31.272f,ledge,k*19.744f),p(31.272f,ledge,k*1.528f));
            stair(p(24.317f,ledge,k*3.428f),p(3.787f,deck,k*3.428f),3.835f,k*Z);
            for(float e:{1.f,-1.f}){
                pier(p(27.882f,deck,k*e*6.432f+e*1.439f),.827f,1.053f,ledge-.843f,F::CastIron);
            }
        }
        // The roof itself continues into the huge ventilation court.
        floor(-4.641f,4.641f,-40,-3.141f,ridge,.781f,F::Zinc);
        for(float k:{-1.f,1.f}){
            V leg=p(k*3.622f,pitch(26.872f)-1.347f,-26.872f);
            pier(leg,.819f,1.036f,ridge-.781f,F::CastIron);
            truss(leg+Y*4.773f,p(leg.x,ridge-.941f,-38.134f),.842f,.718f,F::Copper);
            rail(p(k*4.357f,ridge,-37.231f),p(k*4.357f,ridge,-5.349f));
        }
    }
    void funnel(float x){
        V base=p(x,-1.362f,0);
        V axis=norm(Y-X*.108f);
        float h=11.583f;
        b.tube(base-Y*.236f,base+axis*h,2.259f,Kind::Pipe,Steam|Branch);
        b.tube(base+axis*h,base+axis*(h+1.785f),2.344f,Kind::Pipe,Reverse);
        if(b.level==3)return;
        for(float sign:{-1.f,1.f}){
            b.tube(base+Z*(sign*1.633f),base+axis*7.917f+Z*(sign*4.353f),.082f,Kind::Pipe);
            truss(base+axis*9.645f,base+Z*(sign*5.965f),.087f,.093f,F::CastIron);
            b.tube(base+X*2.758f+Z*sign*.888f,base+X*2.758f+Z*sign*.888f+Y*7.112f,.342f,Kind::Pipe,Steam);
        }
        for(float y:{1.38f,8.462f,9.045f,10.418f})
            b.tube(base+axis*y,base+axis*(y+.276f),2.411f,Kind::Pipe,Reverse);
        if(close())b.turbine(base+axis*(h+1.798f),axis,1.86f);
    }
    void steamer(){
        if(bay<0){
            // Aft winch, loading hatch, and the ship's derrick.
            for(float k:{-1.f,1.f}){
                for(int j=0;j<3;j++){
                    float x=-44.373f-j*10.942f;
                    bitt(p(x,deck,k*8.866f));
                }
                pier(p(-61.411f,deck,k*2.451f),2.538f,.622f,deck+2.729f,F::CastIron);
                b.tube(p(-61.411f,deck+1.92f,2.016f*k),p(-61.411f,deck+1.92f,2.196f*k),1.718f,Kind::Pipe);
                if(close())for(int j=0;j<3;j++){
                    crate(p(-49.147f+2.496f*j,deck,7.537f*k),2.184f,1.243f+.491f*j,2.115f,j==2);
                }
            }
            b.tube(p(-61.411f,deck+1.92f,-2.103f),p(-61.411f,deck+1.92f,2.103f),1.218f,Kind::Pipe,Steam|Branch);
            b.clad(p(-50.412f,deck,0),{12.237f,.771f,8.812f},F::Zinc);
            b.clad(p(-50.412f,deck+.771f,0),{11.883f,.125f,8.546f},F::RedCanvas);
            V mast=p(-68.851f,deck,0),end=p(-47.335f,6.812f,0);
            b.tube(mast,mast+Y*19.994f,.618f,Kind::Pipe,Steam|Branch);
            truss(mast+Y*4.741f,end,.914f,.836f,F::Fired);
            b.tube(mast+Y*19.682f,end,.109f);
            b.tube(end,end-Y*5.135f,.105f);
            b.tube(end-Y*4.889f,end-Y*5.906f,.567f,Kind::Pipe,Reverse);
            for(float k:{-1.f,1.f})truss(mast+Y*16.474f,p(-72.16f,deck,k*5.09f),.1f,.094f,F::CastIron);
            return;
        }
        if(bay>0){
            for(float k:{-1.f,1.f}){
                bitt(p(44.92f,deck,k*2.93f));
                V root=p(43.82f,deck,k*1.547f);
                pier(root,1.272f,.883f,deck+1.783f,F::Zinc);
            }
            b.tube(p(43.82f,deck+1.27f,-1.159f),p(43.82f,deck+1.27f,1.159f),.931f,Kind::Pipe,Steam);
            return;
        }
        // Glazed pilothouse and the two open boat decks.
        floor(-29.662f,-9.371f,-5.441f,5.441f,-2.085f,-2.085f-deck,F::Plaster);
        floor(-30.48f,-6.472f,-7.219f,7.219f,-1.362f,.723f,F::Basalt);
        // The bridge is open at the rear. Inside the glazing there is
        // room between the chart table and the mechanical telegraph.
        b.clad(p(-7.945f,-1.362f,0),{.53f,1.509f,11.066f},F::Plaster);
        for(float side:{-1.f,1.f}){
            b.clad(p(-11.187f,-1.362f,5.286f*side),{5.954f,1.509f,.494f},F::Plaster);
            b.clad(p(-13.857f,-1.362f,3.41f*side),{.614f,4.164f,3.707f},F::Wood);
            b.clad(p(-11.077f,.147f,5.235f*side),{5.111f,2.655f,.157f},F::Mullion);
            V tele=p(-10.813f,-1.362f,3.995f*side);
            b.tube(tele,tele+Y*1.259f,.216f,Kind::Pipe,Steam|Branch);
            b.tube(tele+Y*1.354f-X*.141f,tele+Y*1.354f+X*.156f,.51f,Kind::Pipe,Reverse);
            if(close())b.prop(Monument::Registry,tele+Y*1.354f-X*.18f,Basis::along(-X),.44f,{0,8});
        }
        for(int j=0;j<=6;j++){
            V a=p(-7.856f,.135f,(j-3)*1.668f);
            pier(a,.458f,.174f,2.827f,F::Plaster);
            if(j%3!=0)b.clad(a+Z*.825f,{.184f,2.667f,1.481f},F::Mullion);
        }
        V wheel=p(-10.371f,-1.362f,0);
        b.tube(wheel,wheel+Y*1.352f,.225f,Kind::Pipe);
        b.tube(wheel+Y*1.285f-X*.441f,wheel+Y*1.285f+X*.127f,.141f,Kind::Pipe,Steam|Branch);
        if(close())b.prop(Monument::Registry,wheel+Y*1.285f-X*.464f,Basis::along(-X),.891f,{0,9});
        b.clad(wheel+X*.884f,{.857f,.947f,4.784f},F::Wood);
        if(close())for(int j=-1;j<=1;j++)
            b.prop(Monument::Registry,wheel+Y*.965f+X*.742f+Z*(j*1.54f),Basis::along(Y,X),.294f,{0,8});
        floor(-14.216f,-7.248f,-5.971f,5.971f,3.234f,.432f,F::Straw);
        for(float k:{-1.f,1.f}){
            if(close()){
                for(int i=-4;i<=4;i++){
                    V a=p(-19.526f+i*2.196f,deck+2.764f,k*5.46f);
                    auto frame=Basis::along(Z*k);
                    b.box(a,{1.626f,1.929f,.142f},Kind::Cladding,unsigned(F::Wood),frame);
                    b.box(a+Z*(.083f*k),{1.423f,1.724f,.112f},Kind::Cladding,unsigned(i%3?F::Opal:F::Warm),frame);
                    b.box(a+Z*(.17f*k),{.103f,1.771f,.086f},Kind::Cladding,unsigned(F::Basalt),frame);
                }
                for(int j=0;j<4;j++)pier(p(-13.582f+j*1.81f,.138f,k*5.348f),.163f,.318f,2.811f,F::Plaster);
            }
            // Boat stairs flare out at the bottom to leave a line on
            // the outside of the quarterdeck clear for a second runner.
            floor(-20.591f,-17.643f,k<0?-9.928f:7.219f,k<0?-7.219f:9.928f,-1.362f,.487f,F::Zinc);
            stair(p(-17.643f,-1.362f,8.575f*k),p(-6.428f,deck,8.575f*k),2.484f,Z*k);
            if(close()){
                // Lockers fill the narrow wedge behind the companionway.
                b.clad(p(-13.59f,deck,k*6.377f),{8.69f,1.343f,1.686f},F::Zinc);
                b.clad(p(-14.63f,deck+1.343f,k*6.377f),{6.433f,.857f,1.592f},F::Plaster);
                for(int i=0;i<4;i++)b.clad(p(-16.62f+i*1.464f,deck+.526f,k*7.245f),
                                         {.563f,.32f,.085f},F::CastIron);
            }
            rail(p(-30.16f,-1.362f,6.913f*k),p(-19.375f,-1.362f,6.913f*k),.875f);
            V davit=p(-24.821f,deck,8.33f*k);
            for(float t:{-1.f,1.f}){
                auto root=davit+X*(t*3.094f);
                truss(root,root+Y*7.653f,.313f,.322f,F::CastIron);
                truss(root+Y*7.653f,root+Y*7.057f+Z*(1.7f*k),.341f,.339f,F::Plaster);
                b.tube(root+Y*7.057f+Z*(1.7f*k),root+Y*4.967f+Z*(1.7f*k),.054f);
            }
            V keel=davit+Y*4.096f+Z*(1.751f*k);
            b.clad(keel,{5.6f,.842f,1.73f},F::Fired);
            for(float t:{-1.f,1.f})
                truss(keel+X*(t*2.639f)+Y*.417f,keel+X*(t*4.23f)+Y*.99f,1.71f,.697f,F::Fired);
            b.clad(keel+Y*.842f,{6.742f,.327f,1.732f},F::Plank);
            V q=p(-11.671f,3.234f,k*3.862f);
            b.tube(q,q+Y*1.023f,.438f,Kind::Pipe,Reverse);
            b.tube(q+Y*.826f-X*.437f,q+Y*.826f+X*.618f,.246f,Kind::Pipe,Steam|Branch);
        }
        plate(p(-7.704f,-.532f,0),X,0,.886f);
        funnel(-26.973f);funnel(-19.31f);
        // Mooring lights and cable lockers on the bow.
        for(float k:{-1.f,1.f}){
            for(int j=0;j<3;j++)bitt(p(9.277f+j*6.162f,deck,k*9.322f),.269f);
            b.tube(p(35.391f,deck,k*4.088f),p(35.391f,deck+2.963f,k*4.088f),.23f);
            lamp(p(35.391f,deck+3.322f,k*4.088f),{.716f,.726f,.679f},k<0);
        }
    }
    void tide(){
        // Refilling pool on the far side of the gate.
        constexpr float start=76.217f,rim=20.413f;
        b.volume(start-center,40,-rim,rim,pit,-19.21f,Kind::Channel);
        for(float k:{-1.f,1.f}){
            V foot=p(70.647f,street,k*16.158f);
            pier(foot,6.987f,7.652f,4.751f,F::Fired);
            b.clad(foot+Y*19.481f,{7.467f,1.078f,8.381f},F::Plaster);
            V pump=foot+Y*20.751f;
            b.tube(pump,pump+Y*6.67f,2.696f,Kind::Tank,Intake);
            b.tube(pump+Y*6.67f,pump+Y*9.235f,1.881f,Kind::Pipe,Steam);
            V hub=foot+Y*11.42f-X*3.555f;
            b.turbine(hub,-X,2.944f);
            if(close()){
                b.conduit({pump+Y*3.279f,pump+Y*3.279f+X*4.571f,foot+X*4.571f+Y*3,
                           foot+X*10.771f+Y*3,foot+X*10.771f-Y*3.211f},.681f);
                for(float z:{-.346f,.346f})
                    lamp(foot-X*3.615f+Z*(8.38f*z)+Y*17.327f,{.458f,3.428f,.47f},true);
            }
            V exit=p(94.132f,-19.199f,k*15.243f);
            b.clad(exit-Y*1.08f,{12.746f,1.41f,3.658f},F::Zinc);
            stair(p(94.132f,street,k*rim),exit+Y*.33f+Z*(1.829f*k),4.37f,X);
        }
        truss(p(70.647f,3.682f,-12.346f),p(70.647f,3.682f,12.346f),4.146f,2.137f,F::Copper);
        // Chains run from the header winch down to the crest of the caisson.
        for(float k:{1.f,-1.f}){
            V foot=p(76.615f,street,k*16.161f),beam=p(76.615f,2.837f,k*16.161f);
            truss(foot-Y*3.892f,beam,.947f,1.38f,F::CastIron);
            truss(beam,p(70.66f,2.837f,k*16.161f),.984f,1.211f,F::Zinc);
            V w=p(76.846f,3.21f,k*10.034f);
            b.tube(w-Z*1.716f,w+Z*1.716f,.933f,Kind::Pipe,Steam);
            for(float a:{-.69f,.69f}){
                V pulley=w+Z*a+X*.81f;
                truss(pulley,p(77.64f,-11.787f,pulley.z),.112f,.116f,F::CastIron);
            }
        }
        truss(p(76.611f,2.837f,-16.731f),p(76.611f,2.837f,16.731f),1.265f,1.222f,F::Copper);
        floor(76.217f,77.991f,-15.345f,15.345f,-11.631f,8.717f,F::Fired);
        for(int i=-4;i<=4;i++)
            pier(p(78.144f,-19.613f,i*3.45f),.757f,.639f,-11.586f,F::CastIron);
        for(float t:{-11.81f,-14.537f,-17.74f})
            truss(p(77.895f,t,-15.387f),p(77.895f,t,15.387f),.838f,.434f,F::Zinc);
        floor(115.61f,120,-rim,rim,street,9.48f,F::Zinc);
    }
    void make(){
        b.ch.name="Eider Slip";
        b.ch.hub={0,street,35.7f};
        foundation();
        hull();
        gangway();
        steamer();
        lantern();
        scaffold();
        if(bay>0)tide();
    }

};
} // namespace gs
