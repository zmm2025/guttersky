#pragma once
#include "stonework.hpp"
#include "exchange.hpp"

namespace gs {

// The west arcade is open to the railway. The other three sides of the
// settling tank are cut into the footings of the catchment above it.
struct Rainwell:Stonework {
    static constexpr float platform=Borough::street,pond=-20.45f;
    static constexpr float pots=Exchange::hot,north=Exchange::loft,gate=Exchange::street;
    static constexpr float drain=46.81f,crown=53.72f;
    static constexpr float west=-30.9f,east=30.92f,back=-31.25f,front=31.04f;
    static constexpr float x0=-23.61f,x1=22.08f,z0=-23.06f,z1=22.5f;
    static constexpr float tie=28.43f-span.x;
    static constexpr V fall{4.81f,0,3.66f},air=fall;

    void footing(){
        // The pool is shallow and walkable. Both stone staircases run all
        // the way into the water and the near spillway has no guard rail.
        constexpr float footing=-73.1f;
        room(west,x0,back,front,footing,platform,F::Basalt);
        room(x1,east,back,front,footing,platform,F::Basalt);
        room(x0,x1,back,z0,footing,platform,F::Basalt);
        room(x0,x1,z1,front,footing,platform,F::Basalt);
        room(x0,x1,z0,z1,footing,pond-.361f,F::Tile);
        b.volume(x0,x1,z0,z1,pond-.361f,pond,Kind::Channel);
        flight({-14.59f,pond,-12.36f},{x0,platform,-12.36f},5.48f,-Z);
        flight({14.67f,pond,13.47f},{14.67f,platform,z1},6.77f,X);
        // The inlet and outlet sit on opposite sides of the head pool.
        b.sweep({x0,platform,0},{-5.18f,platform,0},{-.71f,platform,-11.41f},
                {x1,platform,-11.41f},6.14f,1.22f,Laundry|Side,0,b.broad()?9:21);
        for(int i:{5,11,17}){
            if(b.broad())break;
            V p=b.ch.roads.back().points[i].p;
            b.tube(p-Y*4.45f,p-Y*1.22f,1.124f,Kind::Pipe,Branch|Steam);
        }
        // The current that takes mist out of the pump room can also
        // carry a runner through the aperture in the collection roof.
        b.tube(air+Y*pond,air+Y*(pond+.22f),3.22f,Kind::Pipe,Branch);
        b.blower(air+Y*(pond+.51f),2.95f,70.41f,.82f);
        if(b.broad())return;
        b.railing({x0-.216f,platform,-21.6f},{x0-.216f,platform,-15.41f},.782f);
        b.railing({x0-.216f,platform,-9.42f},{x0-.216f,platform,-3.3f},.782f);
        for(float z:{-16.4f,8.74f,17.68f}){
            V sill={x1+.963f,platform,z};
            b.trough(sill,6.64f,1.67f,.764f,Basis::along(-X),2.41f,.69f);
            b.tree(sill+Y*.7f,z>10?10.533f:7.34f,z<10);
        }
    }
    void terraces(){
        // A rising public path around the reservoir. Each stair spans
        // most of one side, leaving long straight approaches into turns.
        constexpr float first=-6.66f;
        flight({-26.93f,platform,4.95f},{-26.93f,first,22.42f},4.82f,-X);
        slab(west,-21.61f,22.42f,front,first,1.038f,F::Warm);
        flight({-21.61f,first,26.26f},{-4.62f,pots,26.26f},5.88f,Z);
        slab(-4.62f,east,20.68f,front,pots,1.27f,F::Warm);
        slab(20.21f,east,19.61f,20.68f,pots,1.27f,F::Warm);
        // A pair of broad garden paths cross at different heights over
        // the water. The upper one brings the tram arcade into the pots.
        slab(west,-21.f,-6.72f,6.72f,pots,1.01f,F::Warm);
        b.sweep({-21.f,pots,0},{-8.34f,pots,0},{-1.f,pots,14.08f},
                {-1.f,pots,20.68f},6.16f,.92f,Roof|Courtyard|Shelter,0,b.broad()?9:23);
        flight({25.43f,pots,19.61f},{25.43f,north,-5.17f},4.94f,X);
        slab(20.21f,east,-20.91f,-5.17f,north,1.094f,F::Tile);
        slab(27.9f,east,-5.17f,19.61f,north,1.094f,F::Tile);
        slab(west,east,back,-20.91f,north,1.094f,F::Tile);
        // The face of the fernery swells between the pillars.
        auto edge=[](float u){
            return V{lerp(-20.43f,20.21f,u),north,-20.91f+2.13f+3.27f*sq(sinf((u+.014f)*pi*2))};
        };
        gallery(b.broad()?10:26,[&](float u){
            V q=edge(u);
            return std::pair{V{q.x,north,-20.91f},q};
        },north,1.11f,F::Leafage,F::Brick);
        flight({-25.4f,north,-20.91f},{-25.4f,gate,7.28f},5.34f,-X);
        slab(west,-20.76f,7.28f,front,gate,1.21f,F::Stucco);
        slab(-20.76f,-18.f,20.68f,front,gate,1.21f,F::Stucco);
        // The high walk is tucked into the outer wall and skirts the
        // stairwell. A direct crossing links it to the dye-works roof.
        slab(west,-28.07f,back,7.28f,gate,1.21f,F::Stucco);
        slab(-28.07f,-18.14f,back,-20.91f,gate,1.21f,F::Stucco);
        flight({-18.f,gate,26.24f},{19.22f,crown,26.24f},6.62f,Z);
        slab(west,east,back,-20.91f,crown,1.73f,F::Warm);
        slab(west,-18.f,20.68f,front,crown,1.73f,F::Warm);
        slab(19.22f,east,20.68f,front,crown,1.73f,F::Warm);
        slab(-18.f,19.22f,20.68f,22.93f,crown,1.73f,F::Warm);
        slab(-18.f,19.22f,29.55f,front,crown,1.73f,F::Warm);
        if(b.broad())return;
        b.railing({-17.77f,crown,22.77f},{18.57f,crown,22.77f},.92f);
        b.railing({-17.77f,crown,29.69f},{18.57f,crown,29.69f},.92f);
        for(float u:{.133f,.34f,.617f,.888f}){
            V q=edge(u)-Z*1.719f;
            b.trough(q,5.63f,2.28f,.821f,{},5.94f,.889f);
            b.tree(q+Y*.81f,11.486f+3.7f*sinf(17*u),u<.42f);
        }
    }
    void pedestrianArcade(){
        constexpr float mid=(tie+west)*.5f;
        constexpr float r=(west-tie)*.5f;
        // A road and deep railway run underneath the trunk water main.
        // The train roof stays accessible continuously through both spans.
        vault({{mid,-10.52f,6.72f},{}},r,pots+10.52f,13.44f,F::Warm,F::Brick);
        vault({{mid,-9.71f,-22.12f},{}},r,12.31f,6.64f,F::Indigo,F::Tile);
        vault({{mid,2.6f,-22.12f},{}},r,north-2.6f,6.64f,F::Warm,F::Glazed);
        slab(tie,west,-16.48f,7.28f,gate,1.8f,F::Stucco);
        slab(tie,west,7.28f,front,gate,1.79f,F::Stucco);
        for(float x:{tie,west}){
            float sign=x==tie?-1.f:1.f;
            for(float z:{-25.44f,-5.61f,5.61f}){
                float y=z< -12?-9.71f:-10.52f;
                float size=z< -12?6.64f:2.22f;
                float width=x==tie?.88f:1.099f;
                // The original charging house already carries the last
                // part of the northern arch. Stop its footing at the reveal.
                float end=x==tie&&z< -12.f?-24.26f:z+size*.5f;
                float start=z-size*.5f;
                b.clad({x+width*.5f*sign,platform,(start+end)*.5f},{width,y-platform,end-start},F::Brick);
            }
        }
        // The west side of the high street is laid across these cast-iron
        // bents. Foot traffic can pass between them at the level below.
        for(float x:{tie+1.71f,west-1.713f}){
            for(float z:{-5.61f,5.61f,18.538f,28.812f}){
                float base=z<9.f?pots:platform;
                float seat=gate-1.812f;
                b.tube({x,base+1.88f,z},{x,seat,z},.68f,Kind::Pipe,Branch|Steam);
                b.tube({x,base,z},{x,base+1.88f,z},1.06f,Kind::Pipe,Branch);
                V post={x,seat-6.49f,z};
                b.bar(post,post+Y*6.44f+X*(x<mid?6.41f:-6.41f),.96f,1.164f,Kind::Girder,Steam);
            }
            b.bar({x,gate-2.17f,-16.39f},{x,gate-2.17f,30.981f},1.104f,.98f,Kind::Girder,Bay);
        }
        if(b.broad())return;
        for(float z:{-25.41f,-4.338f,4.338f,16.36f,26.41f}){
            V p={mid,z< -15?-.617f:z<8?-1.3f:gate-3.557f,z};
            for(float s:{-1.f,1.f}){
                V q=p+X*s*3.11f;
                b.tube(q,q+Y*1.86f,.041f,Kind::Pipe,Branch);
            }
            b.box(p,{6.51f,.238f,.547f},Kind::Lamp,Shelter|(z<1?Reverse:Plain));
        }
        for(float z:{-6.48f,6.48f}){
            b.railing({tie+3.49f,pots,z},{west-3.49f,pots,z},.882f);
            b.trough({mid,pots,z*.81f},9.44f,1.45f,.747f,Basis::along(z>0?Z:-Z),2.21f,.618f);
        }
        for(float z:{-28.57f,-22.29f})b.railing({tie+.34f,north,z},{west-.34f,north,z},.83f);
        b.railing({tie+.25f,gate,-16.36f},{west-.25f,gate,-16.36f},1.05f);
        b.trough({mid,gate,-14.94f},16.28f,2.15f,.751f,Basis::along(-Z),4.96f,.681f);
        b.trough({mid,gate,29.604f},16.28f,2.34f,.716f,{},3.76f,.773f);
        for(float x:{mid-5.63f,mid+3.24f}){
            b.tree({x,gate+.732f,-15.043f},9.16f,x<mid);
            b.tree({x+.5f,gate+.684f,29.42f},6.24f,x>mid);
        }
    }
    // The stone piers stand proud of the pump wall. Slits above the
    // shutters let daylight reach the alcoves along the tank.
    void envelope(){
        for(int side=0;side<3;side++){
            bool end=side==2;
            V outward=end?X:side?Z:-Z;
            V along=end?Z:X;
            V corner=end?V{east,0,back}:V{west,0,side?front:back};
            float run=end?front-back:east-west;
            int count=end?6:side?7:5;
            float pitch=run/count;
            auto wall=[&](float a,float c,float y,float top,float thick,F coat,float reveal=0.f){
                V foot=corner+along*(.5f*(a+c))+outward*(.5f*(thick-reveal))+Y*y;
                b.clad(foot,{c-a,top-y,thick+reveal},coat,Basis::along(outward));
            };
            wall(0,run,platform-51.f,platform,1.094f,F::Basalt);
            for(int j=0;j<count;j++){
                float a=pitch*j,c=pitch*(j+1);
                float bevel=j%2?1.62f:1.21f;
                wall(a,a+bevel,platform,crown,3.67f,j%2?F::Brick:F::Basalt,j%2?.526f:.379f);
                if(j==count-1){
                    wall(c-1.212f,c,platform,crown,2.46f,F::Brick,.468f);
                    c-=1.212f;
                }
                a+=bevel;
                bool door=end?j==1||j==2:side?j==2||j==4:j==2;
                if(!door)wall(a,c,platform,platform+6.21f,1.136f,F::Indigo);
                float seat=side==1?pots:north;
                wall(a,c,platform+6.21f,seat,1.453f,F::Basalt);
                bool arch=(j+side)%3==1;
                if(!arch)wall(a,c,seat,seat+5.71f,1.467f,F::Tile);
                float gap=gate+(j%3)*3.62f;
                wall(a,c,seat+5.71f,gap,1.742f,(side+j)%2?F::Glazed:F::Stucco);
                wall(a,c,gap+3.46f,crown,1.501f,F::Brick);
                if(b.broad())continue;
                V origin=corner+along*((a+c)*.5f);
                Basis basis=Basis::along(-outward);
                for(float k:{-.275f,0.f,.275f}){
                    V p=origin+along*(k*(c-a))+outward*.331f;
                    b.tube(p+Y*gap,p+Y*(gap+3.46f),.159f,Kind::Pipe,Branch);
                }
                if(!door)b.prop(Monument::Shutter,origin+platform*Y,basis,5.678f,{c-a-.65f,0,.529f});
                if(!arch&&side<2)b.prop(Monument::Shutter,origin+seat*Y,basis,4.366f,{c-a-.46f,0,.54f});
                V cornice=origin+Y*(gap+.221f);
                b.trough(cornice,c-a-.24f,1.14f,.51f,basis,3.48f+j%3*1.731f,.774f);
                b.box(origin-outward*.301f+Y*(platform+5.912f),{c-a-1.f,.346f,.584f},
                      Kind::Lamp,Shelter|((j+side)%3==0?Reverse:Plain),basis);
            }
        }
    }
    // Each seam runs to the same drain. The top side forms a continuous
    // sloping roof and the underside carries radial steel stiffeners.
    static V perimeter(int index,int n){
        constexpr V corner[]={{west,crown,-20.91f},{east,crown,-20.91f},
                              {east,crown,20.68f},{west,crown,20.68f}};
        int i=index/n;
        return lerp(corner[i%4],corner[(i+1)%4],(index%n)/float(n));
    }
    static V petal(V end,float t){
        V edge=fall+norm(reject(end-fall,Y))*4.73f+Y*drain;
        return lerp(edge,end,t)+Y*((crown-drain)*.408f*sinf(pi*t));
    }
    void basin(){
        size_t begin=b.ch.shapes.size();
        int n=b.broad()?4:8;
        int rings=b.broad()?2:5;
        for(int i=0;i<4*n;i++){
            V a=perimeter(i,n),c=perimeter(i+1,n);
            V first=petal(a,0.f),second=petal(c,0.f);
            for(int j=1;j<=rings;j++){
                float t=j/float(rings);
                V left=petal(a,t),right=petal(c,t);
                V drop=Y*1.46f;
                quad(first,second,right,left,F::Glazed);
                quad(first-drop,left-drop,right-drop,second-drop,j%2?F::Clear:F::Indigo);
                if(j==1)quad(second,first,first-drop,second-drop,F::Tile);
                if(j==rings&&(i/n)%2)quad(left,right,right-drop,left-drop,F::Brick);
                if(!b.broad()){
                    V start=first-Y*1.718f,end=left-Y*1.718f;
                    b.bar(start,end,.441f,.528f,Kind::Girder,Steam);
                    if(i%2==0)b.bar(start-Y*.331f,end-Y*.331f,.163f,.161f,Kind::Lamp,Shelter|Reverse|Branch);
                    V p=right-Y*1.67f;
                    b.bar(end,p,.391f,.41f,Kind::Girder,Bay);
                    if(!(i%2))b.bar(end-Y*.18f,second-Y*1.899f,.24f,.162f,Kind::Girder,Spine);
                }
                first=left;second=right;
            }
        }
        b.prop(Monument::Cataract,fall+Y*pond,{},drain-pond,{4.73f,0,0});
        size_t count=b.ch.shapes.size()-begin;
        auto soffit=[&](V xz){
            V p=reject(xz,Y)+Y*39.f;
            auto ceiling=ray(p,Y,18.f,Scene{b.ch.shapes}.subspan(begin,count));
            return p+Y*(ceiling?ceiling.t+.14f:12.f);
        };
        // The forks terminate at the actual incline above each socket.
        constexpr V stations[]={{-17.613f,pond,16.37f},{-10.92f,pond,-17.456f},
            {16.84f,pond,.23f},{7.49f,pond,18.29f},{-19.943f,pond,-6.889f},
            {9.72f,pond,-17.67f}};
        for(int i=0;i<6;i++){
            V base=stations[i];
            float seat=i%2?32.7f:36.45f;
            V center=base+Y*(seat-pond);
            V tip=soffit(base);
            b.tube(base,base+Y*1.39f,2.07f,Kind::Pipe,Steam|Branch);
            b.tube(base+Y*1.39f,center,1.108f,Kind::Pipe,Branch);
            b.tube(center,tip,.84f,Kind::Pipe,Branch|Steam);
            for(int j=0;j<4;j++){
                float angle=i*.461f+j*tau/4;
                V dir=X*cosf(angle)+Z*sinf(angle);
                V end=soffit(center+dir*4.349f);
                b.tube(center-Y*2.47f,end,.469f,Kind::Pipe,Branch);
            }
            if(b.broad())continue;
            for(int j=0;j<9;j++){
                float a=j*tau/9.f;
                V d=X*cosf(a)+Z*sinf(a);
                V start=base+d*1.084f;
                b.tube(start+Y*1.39f,start+Y*(seat-pond-1.5f),.104f,Kind::Pipe,Branch|Steam);
            }
            for(float y:{pond+1.54f,platform+1.47f,seat-1.38f}){
                V q={base.x,y,base.z};
                b.tube(q,q+Y*.481f,1.481f,Kind::Pipe,Branch|Reverse);
                V center=q+norm(fall-reject(q,Y))*1.373f;
                b.box(center+Y*.27f,{1.613f,.212f,.441f},Kind::Lamp,Shelter|(i%2?Reverse:Plain),
                    Basis::along(norm(fall-reject(q,Y))));
            }
        }
    }
    void headworks(){
        // Rain traps above the long walls feed the collecting roof.
        // The walk on the coping remains open all the way around it.
        for(int j=0;j<3;j++){
            float x=-24.931f+21.522f*j;
            float y=crown+13.37f+9.78f*(j==1);
            float z=-27.11f;
            for(int k:{-1,1}){
                float lane=x+3.711f*k;
                room(lane-.676f,lane+.676f,z-2.58f,z+2.58f,crown,y,F::Brick);
                if(!b.broad())b.tube({lane,crown,z-2.811f},{lane,y+2.1f,z-2.811f},.324f,Kind::Pipe,Steam);
            }
            slab(x-5.38f,x+5.38f,z-4.27f,z+4.27f,y+1.55f,1.55f,F::Glazed);
            b.tube({x,y+1.55f,z},{x,y+10.49f,z},4.141f,Kind::Tank,Intake);
            if(b.broad())continue;
            b.conduit({{x,y+2.93f,z+3.2f},{x,y+2.93f,z+4.88f},{x,crown+.614f,z+4.88f},
                       {x,crown+.614f,z+6.24f}},.556f);
            b.prop(Monument::Drying,{x,crown+3.838f,z+1.86f},{},4.07f,{6.24f,0,1.118f});
            if(j==1)continue;
            b.trough({x,crown,z},5.78f,3.09f,.731f,{},0,.795f);
            b.tree({x,crown+.71f,z},8.63f,j==2);
        }
        b.tube({-24.93f,crown+5.382f,-30.72f},{16.64f,crown+5.382f,-30.72f},.674f,Kind::Pipe,Steam);
        // Cutting beds below the header tanks filter the incoming water.
        if(b.broad())return;
        for(int i=0;i<5;i++){
            float x=2.57f+3.84f*i;
            V p={x,pots,22.31f};
            b.trough(p,3.52f,2.46f,.879f,Basis::along(-Z),4.4f+i*.43f,.76f);
            if(i!=3)b.tree(p+Y*.81f,i%2?11.85f:8.71f,i%3==0);
        }
        for(int s:{-1,1}){
            V p={s>0?25.172f:-24.17f,crown,23.936f};
            b.trough(p,6.76f,3.97f,.95f,{},0,.764f);
            b.tree(p+Y*.868f,8.717f,s==1);
        }
        b.lamp({x0-.53f,platform,5.714f},X,3.58f,5.68f);
        b.lamp({21.67f,pots,21.26f},-Z,3.47f,4.81f);
        b.lamp({-21.49f,gate,19.681f},X,3.46f,5.794f);
        b.prop(Monument::IntakeHall,{(tie+west)*.5f,1.166f,6.72f},{},1.625f,{13.44f,0,.433f});
    }
    void make(){
        b.ch.name="Rainwell";
        b.ch.halls.push_back({{0,16.44f,0},{32.15f,37.28f,32.48f},{.063f,.34f,.292f},.965f,fall+Y*drain,4.73f});
        b.ch.halls.push_back({{-41.68f,7.011f,4.674f},{13.36f,24.81f,26.366f},{.217f,.212f,.292f},.748f});
        b.ch.hub={x0,platform,0};
        footing();terraces();pedestrianArcade();envelope();basin();headworks();
    }
};
} // namespace gs
