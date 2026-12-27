#pragma once
#include "siphon.hpp"
#include "tenements.hpp"
namespace gs {

// The approach to the salt sheds is shared by loaded tubs and pedestrians.
// The baths across the gorge are fed by a header high above the platform.
struct CableWorks:Houses {
    static constexpr float floor=Siphon::deck,street=Borough::street;
    void post(float x,float z,float base,float top,float size,F color){
        b.clad({x,base,z},{size,top-base,size},color);
        if(!close())return;
        b.clad({x,base,z},{size+.227f,.894f,size+.228f},F::Basalt);
        b.clad({x,top-.552f,z},{size+.271f,.513f,size+.274f},F::Copper);
    }
    void well(V p,float r,float h,bool green){
        b.tube(p,p+Y*h,r,Kind::Tank,Intake);
        b.tube(p+Y*(h-.026f),p+Y*(h+.173f),r-.238f,Kind::Channel);
        if(!close())return;
        for(int i=0;i<9;i++){
            float t=tau*i/9;
            V n=X*cosf(t)+Z*sinf(t);
            V edge=p+n*(r-.349f)+Y*(h+.18f);
            if(green&&i%3==0)b.prop(Monument::Reed,edge-n*.31f,Basis::along(n),1.165f);
            b.clad(edge-n*.126f,{r*.45f,.173f,.588f},F::StoneCap,Basis::along(n));
        }
    }
    void doorway(V p,V normal,float radius,float sill,float roof,F ink){
        auto f=Basis::along(normal);
        for(float k:{-1.f,1.f}){
            V base=p+f.x*(k*(radius+.523f));
            b.clad(base,{1.046f,roof,1.042f},ink,f);
            if(!close())continue;
            b.clad(base,{1.173f,.953f,1.16f},F::Basalt,f);
            b.clad(base+Y*(sill-.322f),{1.225f,.39f,1.256f},F::Copper,f);
        }
        vault({p+Y*sill+normal*.521f,f},radius,roof-sill,1.042f,ink,F::StoneCap);
    }
    void span(){
        constexpr float high=9.714f,r=12.759f;
        // Paired rolled trusses, copper at the feet and daylight along
        // the ridge. Longitudinal strips between the ribs are solid.
        auto rib=[&](int j,int n,float z){
            float t=j*pi/n;
            return V{-r*cosf(t),floor+high+8.163f*sinf(t),z};
        };
        constexpr float front=-15.926f,rear=21.761f;
        int n=b.broad()?12:24;
        for(int j=0;j<n;j++){
            V a=rib(j,n,(front+rear)*.5f),c=rib(j+1,n,a.z);
            bool glass=(j*12/n)%3!=0;
            truss(a,c,rear-front,glass?.183f:.317f,glass?F::Skylight:F::Copper);
        }
        for(int i=0;i<=5;i++){
            float z=lerp(front+.826f,rear-1.944f,i*.2f);
            for(float k:{1.f,-1.f}){
                float x=k*r;
                if(i<4){
                    post(x,z,floor,floor+high,.597f,F::CastIron);
                    truss({x,floor+5.618f,z},{x-k*1.978f,floor+high+2.602f,z},.352f,.571f,F::Copper);
                }
                if(i==0)truss({x,floor+high,front},{x,floor+high,rear},.774f,.964f,F::CastIron);
            }
            if(b.level>2)continue;
            for(int j=0;j<n;j++){
                V a=rib(j,n,z),c=rib(j+1,n,z);
                V v=norm(cross(Z,c-a));
                V base=a+v*.823f,high=c+v*.823f;
                truss(a-v*.221f,c-v*.221f,.421f,.207f,F::CastIron);
                truss(base,high,.307f,.248f,F::Wood);
                if(close()){
                    V foot=lerp(base,high,float(j%2));
                    truss(foot,lerp(a,c,1.f-float(j%2)),.161f,.16f,F::Copper);
                }
            }
            if(i%2==0)continue;
            for(float x:{-6.87f,0.f,6.87f}){
                V p={x,floor+8.764f,z};
                V q={x,floor+high+7.892f*sqrtf(1-sq(x/r)),z};
                b.tube(p,q,.045f,Kind::Pipe,Reverse);
                b.tube(p-Y*.253f,p,.516f,Kind::Tank,Branch);
                b.clad(p-Y*.492f,{.922f,.201f,.924f},F::Opal);
            }
        }
        b.ch.halls.push_back({{0,floor+5.041f,2.61f},{15.861f,6.12f,19.681f},{.97f,.779f,.529f},.716f});
    }
    void salt(){
        span();
        constexpr float mezz=floor+5.419f;
        // The tally office has a passage over the buffer stops. A second
        // stair reaches it from the frontage on the cargo side.
        slab(-35.24f,-24.738f,-19.877f,20.514f,floor,1.148f,F::Plank);
        slab(16.493f,25.321f,-12.821f,20.517f,floor,1.518f,F::Warm);
        slab(-24.483f,23.61f,13.714f,20.317f,mezz,.674f,F::Wood);
        slab(-24.483f,-19.518f,-17.423f,13.714f,mezz,.752f,F::Plank);
        slab(17.166f,23.61f,-3.326f,2.532f,mezz,.655f,F::Zinc);
        slab(21.724f,23.61f,2.532f,13.714f,mezz,.627f,F::Zinc);
        flight({-17.213f,floor,2.796f},{-17.213f,mezz,13.714f},4.219f,-X);
        flight({19.289f,floor,-12.054f},{19.289f,mezz,-3.326f},3.968f,X);
        // Light pylons mark the end of the running rails and seat the
        // footbridge. The face towards the open span is left clear.
        for(float k:{1.f,-1.f}){
            for(float z:{14.376f,19.543f}){
                float x=12.756f*k;
                post(x,z,floor,floor+9.716f,.644f,F::CastIron);
                V cap={x,mezz-.779f,z};
                truss(cap-Y*2.271f,cap-X*(k*4.743f),.474f,.528f,F::Fired);
            }
            b.pier(-29.222f,k*13.368f,-118.f,floor-1.148f,6.581f,5.268f);
            b.pier(21.466f,4.346f+k*11.382f,-131.f,floor-1.518f,3.85f,3.585f);
            for(float z:{-13.89f,-3.241f,9.62f})if(k<0||z> -10.f){
                float x=k<0?-21.35f:22.74f;
                post(x,z,floor,mezz-.61f,.45f,F::Wood);
            }
        }
        truss({-19.742f,mezz-.81f,15.214f},{22.674f,mezz-.81f,15.214f},.671f,.774f,F::Fired);
        for(int i=0;i<3;i++){
            float z=-12.507f+i*12.116f;
            house({-25.873f,floor,z},X,11.128f,8.879f,i==0?5:3,5.42f,8+i,i?9:12);
        }
        house({24.322f,floor,12.034f},-X,14.892f,9.841f,6,4.897f,3,7);
        b.pier(29.41f,11.832f,-112.f,floor,8.262f,14.087f);
        b.clad({29.276f,floor-1.6f,12.131f},{10.421f,1.6f,15.269f},F::Basalt);
        // Three lime bins stand out on the skyline with downpipes,
        // service collars and a reachable inspection deck.
        slab(24.2f,37.431f,-29.418f,4.214f,floor,.991f,F::Shale);
        slab(21.713f,24.2f,-29.418f,-12.821f,floor,1.311f,F::Fired);
        for(int i=0;i<3;i++){
            float z=-3.016f-i*10.25f;
            float h=i==1?27.48f:22.761f;
            V p={31.716f,floor,z};
            b.pier(p.x,p.z,-133.f,floor-1.01f,6.781f,6.223f);
            b.tube(p,p+Y*h,4.557f,Kind::Tank);
            b.tube(p+Y*(h-.319f),p+Y*(h+.363f),4.736f,Kind::Pipe,Steam);
            b.tube(p+Y*(h+.123f),p+Y*(h+2.845f),1.861f,Kind::Tank,Intake);
            V pipe=p-X*4.84f;
            b.tube(pipe,pipe+Y*(h-.718f),.352f,Kind::Pipe,Steam);
        }
        if(!close())return;
        for(float z:{13.852f,20.172f}){
            b.railing({-12.274f,mezz,z},{12.25f,mezz,z},.946f);
        }
        b.railing({-19.669f,mezz,-17.126f},{-19.669f,mezz,11.552f},.89f);
        b.railing({21.869f,mezz,2.842f},{21.869f,mezz,13.149f},.89f);
        b.railing({-23.809f,mezz,-17.249f},{-19.947f,mezz,-17.249f},.953f);
        for(float x:{-5.72f,5.72f}){
            V p={x,mezz-.061f,13.592f};
            b.clad(p-Y*1.138f,{6.112f,1.248f,.304f},F::CastIron);
            sign(p-Y*1.037f-Z*.155f,-Z,6.062f,x<0?16:17,x<0?0:3);
            V foot={x,floor,18.837f};
            b.clad(foot,{5.491f,.401f,.882f},F::Wood);
            b.clad(foot+Y*.402f+Z*.404f,{5.413f,.543f,.121f},F::Copper);
        }
    }
    void springs(){
        // The open cold pool runs under a ring of colonnades. The north
        // bridge and the gullies beneath it are both in reach from the quay.
        constexpr float high=floor+6.615f;
        slab(-36.414f,-24.738f,-24.288f,26.371f,floor,1.738f,F::Salt);
        slab(-24.738f,-12.768f,-25.459f,-20.514f,floor,1.536f,F::Tile);
        slab(-24.738f,-12.768f,20.514f,26.376f,floor,1.437f,F::Warm);
        slab(16.493f,35.826f,-21.061f,16.46f,floor,1.663f,F::StoneCap);
        for(float x:{-31.526f,28.074f}){
            for(float s:{-1.f,1.f})b.pier(x,12.f*s,-133.f,floor-1.643f,7.432f,7.821f);
        }
        V basin={-24.689f,floor,.186f};
        well(basin,7.844f,.43f,true);
        b.tube(basin+Y*.583f,basin+Y*6.974f,1.135f,Kind::Channel,Steam);
        b.tube(basin+Y*6.698f,basin+Y*7.524f,2.563f,Kind::Tank);
        b.tube(basin+Y*7.364f,basin+Y*23.45f,1.909f,Kind::Pipe,Steam);
        V crown=basin+Y*19.784f;
        b.tube(crown,crown+Y*5.338f,6.871f,Kind::Tank,Intake);
        b.tube(crown+Y*5.27f,crown+Y*6.456f,6.923f,Kind::Pipe,Steam);
        auto ring=[&](float a){
            V dir=X*cosf(a)+Z*sinf(a);
            return std::pair{basin+dir*7.924f,basin+dir*11.511f};
        };
        gallery(b.broad()?24:48,[&](float t){return ring(t*tau);},high,.671f,F::Tile,F::Copper);
        for(int i=0;i<12;i++){
            float a=i*pi/6;
            V n=X*cosf(a)+Z*sinf(a);
            V base=basin+n*9.589f;
            post(base.x,base.z,floor,high-.625f,.732f,F::Stucco);
            V knee=base+Y*6.552f;
            truss(knee+Y*2.21f,crown+n*6.43f,.488f,.585f,F::Copper);
            b.tube(knee,knee+Y*2.46f,.244f,Kind::Pipe);
            if(!close())continue;
            if(i%2){
                b.trough(knee+Y*.063f+n*1.083f,2.947f,.827f,.563f,Basis::along(n),4.847f,1.117f);
            }
            V lip=basin+n*6.024f;
            b.tube(lip+Y*.588f,lip+Y*(1.17f+((i*5)%4)*.331f),.114f,Kind::Channel,Steam);
        }
        // Two continuous stairs under the channel take opposite sides
        // of the station back to the roof of the header.
        flight({-27.146f,floor,25.744f},{-27.146f,high,12.372f},4.168f,-X);
        slab(-29.471f,-22.767f,11.631f,12.372f,high,.58f,F::Plank);
        flight({31.132f,floor,5.411f},{31.132f,high,-8.317f},4.26f,X);
        slab(16.669f,35.671f,-17.351f,-8.317f,high,.711f,F::Tile);
        slab(-27.513f,-16.669f,-17.351f,-11.456f,high,.691f,F::Tile);
        slab(-16.669f,16.669f,-17.351f,-12.446f,high,.729f,F::Wood);
        for(float s:{-1.f,1.f}){
            post(s*14.966f,-15.167f,floor,high-.636f,1.054f,F::StoneCap);
            truss({s*14.966f,floor+1.423f,-15.167f},{s*8.418f,high-.891f,-15.167f},1.068f,.865f,F::Wood);
            post(s*24.49f,-15.218f,floor,high-.56f,1.22f,F::Stucco);
            b.tube({s*9.142f,high-.389f,-17.486f},{s*9.142f,high-.389f,-17.893f},.782f,Kind::Pipe,Steam);
            if(!close())continue;
            b.trough({s*8.768f,high,-12.851f},8.324f,.853f,.732f,{},3.728f,1.125f);
            b.trough({s*5.527f,floor,-19.83f},6.217f,.809f,.931f,{},1.22f,.988f);
        }
        // Porcelain water mains pass behind, never across, the doors.
        b.tube({-29.49f,high-.14f,-17.934f},{34.492f,high-.14f,-17.934f},.658f,Kind::Pipe,Reverse);
        b.tube({-29.49f,-61.93f,-17.934f},{-29.49f,high+1.072f,-17.934f},.88f,Kind::Pipe,Steam);
        b.tube({34.408f,-97.83f,-17.934f},{34.408f,high+19.07f,-17.934f},.931f,Kind::Pipe,Steam);
        for(int i=0;i<3;i++){
            float x=19.137f+i*5.31f;
            doorway({x,floor,-4.719f},Z,1.857f,3.109f,5.623f,F::Stucco);
        }
        for(float x:{16.759f,21.929f,27.421f,32.662f})
            post(x,-8.938f,floor,high-.628f,.572f,F::Tile);
        slab(16.583f,32.644f,-8.287f,-4.18f,floor+5.966f,.344f,F::Tile);
        house({22.374f,floor,10.874f},-X,9.834f,6.078f,3,4.532f,7,14);
        well({22.071f,floor,.646f},3.354f,.325f,true);
        b.tree({26.831f,floor,3.26f},10.763f,true);
        b.tree({-16.476f,floor,16.691f},9.332f,true);
        b.tree({-31.426f,floor,-12.641f},12.214f,false);
        if(!close())return;
        b.railing({-14.746f,high,-17.149f},{13.631f,high,-17.149f},.823f);
        b.railing({-3.79f,high,-12.656f},{3.97f,high,-12.656f},.891f);
        for(int i=0;i<4;i++){
            float x=-12.2f+i*8.12f;
            V a={x,high+4.772f,-17.117f},c=a+Z*4.279f;
            b.tube(a-Y*4.772f,a,.108f,Kind::Pipe);
            b.tube(c-Y*4.772f,c,.103f,Kind::Pipe);
            b.tube(a,c,.14f,Kind::Bar);
            if(i<3){
                truss(a+Z*2.114f,a+X*8.113f+Z*2.114f,4.836f,.115f,i%2?F::GreenCanvas:F::OchreCanvas);
            }
        }
        b.trough({-16.889f,floor,20.487f},6.348f,1.119f,1.122f,{},1.624f,.986f);
        b.trough({16.915f,floor,10.619f},10.391f,.949f,.68f,Basis::along(-X),0,1.114f);
    }
    void scaleHouse(){
        constexpr float mezz=floor,centre=28.248f;
        bool salt=b.ch.id.z==Siphon::head.z;
        F frame=salt?F::Fired:F::Tile;
        slab(-35.67f,23.541f,12.711f,24.824f,street,1.417f,F::Terrazzo);
        slab(-35.67f,23.541f,-9.713f,12.711f,street,2.611f,F::Basalt);
        slab(-34.263f,18.316f,31.672f,34.527f,street,1.224f,F::Plank);
        for(float x:{-31.31f,-7.91f,16.947f}){
            for(float z:{-4.271f,16.244f})b.pier(x,z,-123.f,street-1.281f,6.276f,5.636f);
            truss({x,street-13.43f,16.244f},{x,street-2.086f,29.038f},1.734f,1.667f,F::CastIron);
        }
        // A short cut over the weigh house meets the departure platform
        // above the public stairs. Cut across the yard to take either end.
        slab(-28.16f,-2.989f,19.986f,33.198f,mezz,.936f,F::Plank);
        if(salt){
            slab(-40.f,-28.16f,20.724f,24.441f,mezz,.817f,F::Zinc);
            for(float z:{21.04f,24.028f}){
                truss({-40.f,mezz-1.189f,z},{-28.12f,mezz-1.189f,z},.484f,.824f,F::Copper);
                if(close())b.railing({-39.951f,mezz,z},{-28.495f,mezz,z},.888f);
            }
        }
        flight({16.484f,street,22.413f},{-2.989f,mezz,22.413f},4.697f,-Z);
        if(close())b.railing({16.453f,street,24.591f},{-3.001f,mezz,24.591f},.842f);
        for(float x:{-26.161f,-19.127f,-12.093f,-5.059f}){
            doorway({x,street,centre},X,3.657f,4.462f,8.814f,frame);
            truss({x,street+7.776f,20.225f},{x,street+8.534f,24.373f},.685f,.633f,F::CastIron);
        }
        for(int i=0;i<3;i++){
            float x=-28.441f+i*12.148f;
            house({x,street,11.483f},Z,11.212f,18.387f,salt?4:2,4.883f,10-i*2,salt?12:14);
        }
        // Counterbalanced sorting bins, twin scales, outdoor waiting bays.
        for(int i=0;i<2;i++){
            float x=6.523f+i*10.624f;
            float y=street+(salt?24.231f:10.817f)+i*3.642f;
            if(salt){
                b.tube({x,street,.923f},{x,y,.923f},4.642f,Kind::Tank,Intake);
                b.tube({x,y-.932f,.923f},{x,y+.084f,.923f},4.977f,Kind::Pipe,Steam);
                b.tube({x,y,.923f},{x,y+5.42f,.923f},2.372f,Kind::Tank);
                V pipe={x,street,6.31f};
                b.tube(pipe,{x,y+1.074f,6.31f},.612f,Kind::Pipe,Steam);
                b.tube({x,y+.999f,6.31f},{x,y+.999f,.976f},.621f,Kind::Pipe,Steam);
                b.clad({x,street,10.681f},{6.629f,.976f,4.614f},F::Zinc);
                b.clad({x,street+.977f,10.681f},{5.914f,.117f,4.142f},F::Salt);
                for(float s:{1,-1})post(x+s*3.442f,10.914f,street,street+6.762f,.417f,F::Wood);
                b.clad({x,street+6.762f,10.914f},{7.348f,.783f,1.012f},frame);
            }else{
                well({x,street,4.769f},4.898f,.616f,true);
                b.tree({x,street,-2.331f},11.597f,i==0);
            }
        }
        b.ch.halls.push_back({{-15.549f,street+4.17f,26.117f},{15.178f,5.271f,10.743f},{.984f,.712f,.445f},.83f});
        if(b.level>=3)return;
        for(int i=0;i<2;i++){
            float x=-21.547f+i*13.42f;
            b.clad({x,mezz,29.347f},{7.731f,1.322f,5.139f},F::Wood);
            b.clad({x,mezz+1.322f,29.347f},{7.913f,.194f,5.338f},F::Zinc);
            for(int row:{0,1}){
                V deck={x-1.683f,mezz+1.516f,28.113f+row*2.317f};
                b.clad(deck,{2.867f,1.273f,1.922f},F::CastIron);
                if(close()){
                    b.clad(deck+Y*1.273f,{2.714f,.074f,1.776f},salt?F::Halite:F::Leafage);
                    for(int k=0;k<3;k++)b.clad(deck+X*(3.671f+.476f*(k%2))+Y*(k*.536f),
                        {2.5f,.536f,2.09f},k==2?F::Straw:F::Salt);
                }
            }
        }
        if(!close())return;
        b.railing({-28.019f,mezz,32.962f},{-3.188f,mezz,32.962f},.844f);
        b.railing({-26.312f,mezz,20.218f},{-4.268f,mezz,20.218f},.928f);
        b.railing({-34.107f,street,34.331f},{18.174f,street,34.331f},.967f);
        b.railing({-39.831f,street,31.506f},{-34.538f,street,31.506f},.794f);
        b.railing({18.731f,street,31.506f},{30.551f,street,31.506f},.794f);
        for(float x:{-31.181f,9.271f}){
            b.clad({x,street,32.87f},{5.514f,.484f,1.192f},F::Wood);
            b.lamp({x-1.739f,street,33.794f},-Z,4.384f,3.779f);
        }
        sign({-4.514f,street+8.154f,centre},X,5.473f,salt?16:18,0);
        for(float x:{-33.6f,1.4f,18.314f}){
            b.lamp({x,street,16.634f},Z,4.739f,3.387f);
        }
    }
    void crossing(){
        slab(16.493f,40.f,20.724f,24.441f,floor,.817f,F::Zinc);
        for(float z:{21.04f,24.028f}){
            truss({40.f,floor-1.189f,z},{16.484f,floor-1.189f,z},.484f,.824f,F::Copper);
            truss({38.267f,street-2.532f,z},{25.694f,floor-1.394f,z},.543f,.694f,F::CastIron);
            if(close())b.railing({17.157f,floor,z},{39.817f,floor,z},.888f);
        }
        b.pier(37.82f,22.54f,-114.f,floor-1.41f,1.897f,3.06f);
    }
};
} // namespace gs
