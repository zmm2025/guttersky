#pragma once
#include "drydock.hpp"

namespace gs {
struct Coopers:Drydock {
    using Drydock::Drydock;
    static constexpr float left=-14.721f,right=21.17f,spanZ=12.214f,porch=19.231f;
    static constexpr float mark=4.131f;
    void cask(V a,float r,float h,bool brass=false){
        b.tube(a,a+Y*h,r,Kind::Cask,brass?1u:0u);
    }
    void post(V foot,float w,float top,F coat){pier(foot,w,w,top,coat);}
    void arches(){
        // One barrel vault runs east to the stern. Two shorter tunnels
        // bring the timber into the hall from the market and the mill.
        constexpr float spring=-9.659f;
        vault({{right,spring,0},Basis::along(X)},spanZ,mark-spring,right-left,F::Fired,F::Plaster);
        for(float k:{1.f,-1.f}){
            auto q=[&](float x,float y,float z){return V{x,y,z*k};};
            V mid=q(2.914f,street,porch);
            auto f=Basis::along(Z*k);
            V start={mid.x,spring,mid.z};
            vault({start,f},10.571f,mark-spring,porch-spanZ,F::Glazed,F::Warm);
            for(float t:{-1.f,1.f}){
                float lo=t<0?left:mid.x+10.571f,hi=t<0?mid.x-10.571f:right;
                float w=hi-lo,depth=porch-spanZ;
                V pier=q((lo+hi)*.5f,street,(spanZ+porch)*.5f);
                b.clad(pier,{w,mark-street,depth},F::Fired);
                b.clad(pier,{w+.136f,2.083f,depth+.383f},F::Plaster);
                b.clad(pier+Y*(spring-street-.383f),{w+.311f,.594f,depth+.716f},F::CastIron);
                b.clad(pier+Y*(mark-street-.786f),{w+.209f,.683f,depth+.685f},F::Copper);
                V post=q(t<0?lo:hi,street,0);
                V front=post+X*(t*.114f)+Z*((spanZ+porch)*.5f*k);
                if(!close())continue;
                b.prop(Monument::Shutter,front,Basis::along(X*t),5.643f,{depth-1.376f,0,0});
                sign(front+Y*7.661f,X*t,5.418f,k==t?19:24,k>0?8:3);
                V bearing=pier+Y*13.413f+Z*(k*(.5f*depth+.086f));
                b.turbine(bearing,Z*k,w*.292f);
            }
            // Each stave curves into a hooked iron shoe on the sill.
            for(int j=0;j<6;j++){
                float x=lerp(left,right,(j+.5f)/6);
                if(j==1||j==4)continue;
                bool middle=j==2||j==3;
                V anchor=q(x,spring,spanZ-.396f);
                if(!middle){
                    post(anchor-Y*(spring-street),.881f,spring+.56f,F::Wood);
                    lamp(anchor-X*.601f-Y*1.047f,{.436f,2.719f,.581f},true);
                }else truss(anchor,q(x,street,spanZ-.7f),.799f,.838f,F::Plank);
                for(int part=0;part<10;part++){
                    auto ring=[&](int i){
                        float a=i*pi/20.f;
                        return q(x,spring+(spanZ-.384f)*sinf(a),(spanZ-.384f)*cosf(a));
                    };
                    truss(ring(part),ring(part+1),.684f,.918f,part%5?F::Wood:F::CastIron);
                }
            }
            for(float t:{-1.f,1.f}){
                float x=t<0?left:right;
                V lintel=q(x,mark-1.263f,3.619f);
                b.clad(lintel+X*(t*.167f)-Y*.61f,{.363f,1.488f,5.916f},F::CastIron);
                if(close())sign(lintel+X*(t*.361f)-Y*.283f,X*t,5.371f,t==k?19:21,t>0?8:5);
            }
        }
        for(float k:{-1.f,1.f}){
            V leaf={-2.089f,.357f,k*4.274f};
            truss(leaf-X*12.261f,leaf+X*22.273f,.373f,.486f,F::CastIron);
            for(int i=0;i<4;i++){
                V lantern=leaf+X*(i*9.437f-8.925f);
                b.tube(lantern,lantern-Y*2.411f,.089f,Kind::Pipe);
                lamp(lantern-Y*2.062f,{1.534f,.366f,.687f});
            }
        }
        b.ch.halls.push_back({{3.143f,-7.583f,0},{18.713f,8.366f,13.397f},{.563f,.727f,.794f},.742f});
    }
    void staves(){
        // Saw benches and stakes leave a clear diagonal through the works.
        for(int k:{-1,1}){
            V bench={2.761f+k*7.561f,street,k*6.879f};
            b.clad(bench,{6.247f,.829f,2.493f},F::Fired);
            b.clad(bench+Y*.829f,{6.422f,.157f,2.641f},F::Plank);
            for(float j:{-1.f,1.f}){
                V base=bench+X*(j*4.571f);
                cask(base,.961f,1.868f,k>0);
                cask(base+Z*(k*2.272f),.887f,1.446f,j>0);
            }
            if(!close())continue;
            for(int i=0;i<7;i++){
                V p=bench+Z*(i*.349f-.987f)+Y*.99f;
                truss(p-X*2.61f+Y*.281f,p,.292f,.129f,F::Wood);
                truss(p,p+X*2.61f+Y*.281f,.293f,.129f,F::Wood);
            }
            for(int j=0;j<5;j++){
                V floor=bench+X*(k*6.391f)+Z*(.63f*j-1.235f);
                truss(floor,floor+Y*5.23f-X*(1.683f*k),.618f,.304f,F::Wood);
            }
        }
        cask({-22.611f,street,-6.745f},1.171f,2.153f);
        cask({-25.018f,street,-6.171f},1.292f,1.883f,true);
        cask({-23.292f,street,-8.75f},.921f,1.087f);
    }
    void gallery(){
        float high=pitch(depth)+.151f;
        for(float k:{-1.f,1.f}){
            auto q=[&](float x,float y,float z){return V{x,y,k*z};};
            flight(q(-24.47f,street,23.456f),q(-5.137f,deck,23.456f),4.868f,-k*Z);
            // Leave a turning bay between the cartway and the long
            // return stair. The edge is also a through route below it.
            slab(-5.137f,25.618f,k<0?-28.266f:20.867f,k<0?-20.867f:28.266f,deck,.691f,F::Zinc);
            flight(q(35.866f,street,31.214f),q(18.286f,deck,31.214f),4.887f,k*Z);
            slab(10.859f,18.286f,k<0?-34.337f:28.266f,k<0?-28.266f:34.337f,deck,.636f,F::Zinc);
            flight(q(15.719f,deck,23.396f),q(-5.514f,mark,23.396f),4.507f,-k*Z);
            slab(-13.517f,-5.514f,k<0?-26.843f:porch,k<0?-porch:26.843f,mark,.713f,F::Wood);
            for(float x:{-8.881f,1.346f,21.412f}){
                V foot=q(x,street,25.893f);
                float target=x<0?mark-.714f:deck-.691f;
                float z=x<0?26.286f:25.762f;
                post(q(x,street,z),.769f,target,F::CastIron);
                truss(foot+Y*(target-street-4.122f),q(x,target,21.467f),.612f,.543f,F::Copper);
            }
            rail(q(-4.873f,deck,28.044f),q(10.527f,deck,28.044f));
            rail(q(18.701f,deck,28.044f),q(25.441f,deck,28.044f));
            b.trough(q(23.527f,deck,23.281f),2.944f,2.361f,.912f);
            b.tree(q(23.527f,deck+.842f,23.281f),9.474f,k>0);
            // The cooper's rain tuns feed the steam kettles overhead.
            V tank=q(31.521f,street,15.355f);
            cask(tank,5.861f,mark-street,true);
            V tap=tank-X*5.798f+Y*5.625f;
            b.conduit({tap,tap-X*1.474f,tap-X*1.474f-Y*2.71f,tap-X*4.639f-Y*2.71f},.445f);
            V spring=q(30.682f,mark-5.647f,9.221f);
            b.turbine(spring,-k*Z,2.597f);
            slab(right,27.079f,k<0?-17.677f:13.438f,k<0?-13.438f:17.677f,mark+.116f,.642f,F::Plank);
            V foot=q(-24.423f,street,31.825f);
            house(foot,-k*Z,9.724f,5.461f,3,4.331f,k>0?11:4,19);
            for(int j=0;j<3;j++){
                V pot=q(-16.736f+j*2.414f,street,35.178f);
                cask(pot,1.131f,1.984f+(j%2)*.667f,k<0);
            }
        }
        // Reach the apse of the Eider roof from the arch. Long side stairs
        // and a barrel-top crossing share the same height at each end.
        flight({-10.683f,mark,14.624f},{-10.683f,high,-12.938f},5.617f,-X);
        slab(-14.496f,16.934f,-18.174f,-12.938f,high,.694f,F::Plank);
        flight({-3.123f,mark,16.338f},{19.332f,high,1.197f},5.272f,{.5591f,0,.8291f});
        slab(16.934f,27.625f,-18.174f,4.178f,high,.863f,F::Copper);
        slab(27.625f,40,-3.462f,3.462f,high,.742f,F::Zinc);
        for(float x:{-10.023f,3.147f,19.113f}){
            post({x,mark,-15.653f},1.274f,high-.694f,F::Fired);
            if(x>0)truss({x,mark+4.82f,-15.653f},{x+6.229f,high-.793f,-15.653f},.654f,.712f,F::Wood);
        }
        post({22.856f,street,-1.417f},1.013f,high-.862f,F::Zinc);
        rail({-13.874f,high,-17.931f},{26.995f,high,-17.931f});
        rail({27.842f,high,3.247f},{39.688f,high,3.247f});
        V a={7.765f,mark,-5.283f};
        cask(a,4.937f,7.245f);
        b.tube(a+Y*7.245f,a+Y*10.413f,2.211f,Kind::Tank,Steam);
        b.turbine(a+Y*10.636f,Y,1.867f);
        for(float k:{1.f,-1.f}){
            b.conduit({a+Y*2.2f+X*(k*4.791f),a+Y*2.2f+X*(k*7.239f),a+X*(k*7.239f)},.411f);
        }
    }
    void build(){
        b.ch.name="Coopers' Arch";
        b.ch.hub={-11.45f,street,2.413f};
        float curb=40.f-10.32f;
        slab(-40,-curb,-40,40,street,2.77f,F::Shale);
        slab(-curb,40,-40,40,street,3.879f,F::Warm);
        for(float k:{-1.f,1.f})for(float t:{-1.f,1.f})
            post({k*25.13f,-144.f,t*26.443f},4.414f,street-3.879f,F::Basalt);
        arches();
        staves();
        gallery();
    }
};
} // namespace gs
