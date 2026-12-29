#pragma once
#include "stonework.hpp"

namespace gs {

// The original railway cut now carries the furnace walkers. A municipal
// laundry grew round the cut, with the boiler room on one side and the
// pressing rooms on the other. The inhabited street is the vault's roof.
struct Exchange:Stonework {
    static constexpr float dock=-1.f,hot=2.27f,walk=7.82f,loft=16.64f,street=31.82f;
    static constexpr float radius=14.8f,hip=13.61f,front=32.02f,rear=-24.26f;
    static constexpr float west=-17.36f,east=19.49f;
    static constexpr V lift={23.79f,hot,0};
    // Widen the two bays that receive the diagonal transfer.
    static float station(int j){
        return j==2?-7.29f:j==3?1.78f:lerp(rear+.74f,front-.74f,j/6.f);
    }

    void lower(){
        // Fill the spaces between the charging houses and the west boiler
        // room. The centre stays open to the cooling pit some 30 m below.
        for(float s:{1.f,-1.f}){
            float a=s*24.26f,c=s*25.78f;
            slab(-28.46f,-15.78f,std::min(a,c),std::max(a,c),dock,2.42f,F::Basalt);
            slab(-28.46f,-18.4f,std::min(c,s*front),std::max(c,s*front),dock,2.46f,F::Warm);
            b.pier(-26.22f,s*28.98f,Borough::street+.13f,dock-2.46f,1.2f,2.73f);
        }
        // Ground and mezzanine loading doors sit on opposite sides of a
        // continuous hoist. Its counterweight has a separate shaft.
        slab(14.56f,21.81f,-6.74f,6.74f,hot,.74f,F::Glazed);
        slab(21.81f,28.43f,-6.74f,-3.72f,hot,.74f,F::Glazed);
        slab(21.81f,28.43f,4.41f,6.74f,hot,.74f,F::Glazed);
        slab(25.78f,28.43f,-3.72f,4.41f,hot,.74f,F::Glazed);
        for(float s:{1.f,-1.f}){
            float z=s*5.96f;
            b.pier(18.98f,z,Borough::street+.13f,hot-.74f,1.71f,1.358f);
        }
        // A floor-length run from the receiving court. The chimneys pass
        // through the open well between the first and second flights.
        flight({west,dock,25.78f},{west,walk,8.86f},3.616f,-X);
        slab(-18.641f,-12.32f,-25.58f,8.86f,walk,.647f,F::Stucco);
        slab(-28.46f,-18.641f,-25.58f,-1.97f,walk,.647f,F::Stucco);
        slab(-28.46f,-18.641f,1.97f,8.86f,walk,.647f,F::Stucco);
        slab(-28.46f,-19.168f,8.86f,front,walk,.647f,F::Stucco);
        slab(-15.552f,-12.32f,8.86f,front,walk,.647f,F::Stucco);
        slab(-19.168f,-15.552f,25.78f,front,walk,.647f,F::Stucco);
        slab(-28.46f,-26.94f,-1.97f,1.97f,walk,.647f,F::Stucco);
        // The boiler flues pierce this part of the balcony. A separate
        // walking strip follows the outer wall behind the hot shafts.
        flight({west,walk,-2.08f},{west,loft,-19.48f},3.616f,-X);
        slab(-28.46f,28.43f,-front,-25.58f,walk,.647f,F::Wood);
        slab(12.32f,17.74f,-25.58f,front,walk,.647f,F::Warm);
        slab(17.74f,21.81f,-25.58f,11.52f,walk,.647f,F::Warm);
        slab(17.74f,21.81f,22.72f,front,walk,.647f,F::Warm);
        for(float k:{-1.f,1.f}){
            slab(21.81f,28.43f,k<0?-25.58f:22.72f,k<0?-22.72f:front,walk,.647f,F::Wood);
            b.pier(25.78f,k*23.52f,hot,walk-.647f,1.26f,1.28f);
        }
        flight({east,hot,22.72f},{east,walk,11.52f},3.5f,X);
        // The covered transfer crosses the moving carriage, with over 5 m of
        // clearance above its highest equipment even while it is docking.
        b.sweep({-12.32f,walk,4.96f},{-4.67f,walk,4.96f},{2.77f,walk,-4.38f},
                {12.32f,walk,-4.38f},4.84f,.685f,Bay|Side|Laundry,0,b.broad()?6:19);
        if(b.broad())return;
        b.railing({-18.48f,walk,-1.87f},{-18.48f,walk,1.87f},.76f);
        b.railing({-12.45f,walk,7.48f},{-12.45f,walk,24.59f},.83f);
        b.railing({12.46f,walk,-1.89f},{12.46f,walk,11.68f},.921f);
        b.railing({12.46f,walk,-24.936f},{12.46f,walk,-6.96f},.87f);
        for(float z:{-24.14f,-12.66f,11.46f,20.86f}){
            b.lamp({12.814f,walk,z},-X,3.09f,4.86f);
        }
    }
    void high(){
        // A full transverse stair runs up the north elevation. Its opening
        // continues through the roof. Look back to see the whole machine.
        slab(-28.46f,28.43f,-front,rear,loft,.714f,F::Stucco);
        slab(-28.46f,-radius,rear,-19.48f,loft,.714f,F::Stucco);
        slab(-28.46f,-19.168f,-19.48f,-2.08f,loft,.714f,F::Wood);
        slab(-15.552f,-radius,-19.48f,-2.08f,loft,.714f,F::Wood);
        slab(-28.46f,-radius,-2.08f,-1.97f,loft,.714f,F::Stucco);
        slab(-28.46f,-26.94f,-1.97f,1.97f,loft,.714f,F::Stucco);
        slab(-18.641f,-radius,-1.97f,1.97f,loft,.714f,F::Stucco);
        slab(-28.46f,-radius,1.97f,front,loft,.714f,F::Stucco);
        slab(radius,28.43f,rear,-22.82f,loft,.714f,F::Wood);
        slab(radius,17.74f,-22.82f,-5.42f,loft,.714f,F::Wood);
        slab(21.24f,28.43f,-22.82f,-5.42f,loft,.714f,F::Wood);
        slab(radius,28.43f,-5.42f,-4.29f,loft,.714f,F::Wood);
        flight({east,walk,-5.42f},{east,loft,-22.82f},3.5f,X);
        slab(radius,21.81f,-4.29f,4.41f,loft,.714f,F::Wood);
        slab(25.78f,28.43f,-4.29f,4.41f,loft,.714f,F::Wood);
        slab(radius,28.43f,4.41f,front,loft,.714f,F::Wood);
        flight({-14.69f,loft,-28.14f},{14.31f,street,-28.14f},4.88f,-Z);
        slab(14.31f,28.43f,-front,rear,street,.94f,F::Stucco);
        slab(-28.46f,-14.69f,-front,rear,street,.94f,F::Stucco);
        slab(-28.46f,-radius,rear,front,street,.94f,F::Stucco);
        slab(radius,28.43f,rear,-4.29f,street,.94f,F::Stucco);
        slab(radius,21.81f,-4.29f,4.41f,street,.94f,F::Stucco);
        slab(25.78f,28.43f,-4.29f,4.41f,street,.94f,F::Stucco);
        slab(radius,28.43f,4.41f,5.62f,street,.94f,F::Stucco);
        slab(radius,17.74f,5.62f,27.11f,street,.94f,F::Stucco);
        slab(21.24f,28.43f,5.62f,27.11f,street,.94f,F::Stucco);
        slab(radius,28.43f,27.11f,front,street,.94f,F::Stucco);
        flight({east,loft,5.62f},{east,street,27.11f},3.5f,X);
        // The load from the next street is carried down to the tracks
        // through the two long abutments and the end frames.
        vault({{0,hip,front},{}},radius,street-hip,front-rear,F::Warm,F::Glazed);
        for(float side:{-1.f,1.f}){
            float x=side*(radius+.336f);
            // The upper corridor follows the back of the arched soffit.
            // Line the two ends of the barrel all the way to the roof.
            room(x-.336f,x+.336f,rear,front,hip,loft-.714f,F::Basalt);
            room(x-.336f,x+.336f,rear,front,loft,street-.94f,F::Warm);
            for(int j=0;j<=6;j++){
                float z=station(j);
                room(x-.336f,x+.336f,z-.684f,z+.684f,walk,hip,F::Glazed);
                if(!b.broad()&&j>0){
                    float u=lerp(rear+.74f,front-.74f,(j-.5f)/6.f);
                    V foot={side*(radius+.69f),loft,u};
                    b.prop(j%2?Monument::Shutter:Monument::Drying,foot,Basis::along(side*X),4.083f,{6.91f,0,.38f});
                    b.bar(foot+Y*4.81f-Z*4.53f,foot+Y*4.81f+Z*4.53f,.29f,.39f,Kind::Girder,Steam);
                }
            }
        }
        if(b.broad())return;
        b.railing({-19.302f,loft,-19.31f},{-19.302f,loft,-2.33f},.87f);
        b.railing({-14.51f,loft,-24.394f},{13.56f,loft,-24.394f},.87f);
        b.railing({-14.47f,street,-24.112f},{13.75f,street,-24.112f},.86f);
        b.railing({-28.31f,street,-31.832f},{-14.82f,street,-31.832f},.894f);
    }
    // A sloping row of laundry rooms encloses the west edge. The arches
    // support a broad promenade. The tips of the flues come up between them.
    void walls(){
        constexpr float pitch=8.48f;
        for(int side:{-1,1}){
            float wall=side<0?-28.46f:28.43f;
            float core=wall-side*.686f;
            float spring=side<0?2.593f:3.15f;
            float base=side<0?dock:hot;
            for(int j=0;j<8;j++){
                float z=(j-3.5f)*pitch;
                constexpr float w=1.47f;
                float low=std::abs(z)>25.f?(side>0?Borough::street+.13f:dock):base;
                room(core-.686f,core+.686f,z-.5f*w,z+.5f*w,low,walk-.647f,F::Basalt);
                room(core-.686f,core+.686f,z-.5f*w,z+.5f*w,walk,loft-.714f,F::Stucco);
                room(core-.686f,core+.686f,z-.5f*w,z+.5f*w,loft,street-.94f,F::Tile);
                if(!j)continue;
                float middle=z-pitch*.5f;
                float a=middle-pitch*.5f+w*.5f,h=middle+pitch*.5f-w*.5f;
                if(side<0){
                    // This side faces the steam baths. The dormers sit
                    // above the deep brick chimney foundations.
                    room(wall,wall+.36f,a,h,loft,loft+3.2f,F::Indigo);
                    room(wall,wall+.36f,a,h,loft+7.62f,street-.94f,F::Brick);
                    if(j!=4)room(wall,wall+.27f,a,h,walk,loft-.714f,F::Wood);
                }else{
                    if(j!=4)room(wall-.25f,wall,a,h,loft+6.9f,street-.94f,F::Warm);
                    room(wall-.275f,wall,a,h,walk+2.29f,loft-.714f,F::Basalt);
                }
                if(b.broad())continue;
                Basis frame=Basis::along(-X*side);
                V inner={wall-side*.401f,walk,middle};
                if(side<0&&j!=4)b.prop(Monument::Shutter,inner,frame,5.12f,{h-a-.314f,0,.35f});
                if(side<0&&j%2==0)
                    b.prop(Monument::Drying,inner+Y*4.84f,frame,2.76f,{6.38f,0,.87f});
                if(side>0&&j!=4){
                    V foot=inner+Y*(loft-walk);
                    b.prop(Monument::Shutter,foot+Y*7.46f,frame,5.13f,{h-a-.37f,0,.35f});
                }
                float r=(pitch-w)*.5f;
                vault({{wall, spring,middle},Basis::along(X*side)},r,walk-.647f-spring,1.372f,F::Warm,F::Brick);
            }
        }
    }
    void ribs(){
        // The thrust of each curved beam lands on a pair of piers by
        // the pit. Three stands of shops fit between the piers.
        for(int j=0;j<=6;j++){
            float z=station(j);
            for(float side:{1.f,-1.f}){
                float x=side*(radius+.336f);
                float t=fabsf(z)>25.78f?dock:side<0?dock:hot;
                if(j==6)x=side*11.43f;
                if(side<0&&fabsf(z)<25.78f){
                    float ox=-16.431f;
                    float base=Borough::street+.13f;
                    room(x-.331f,x+.331f,z-.568f,z+.568f,base,walk-.647f,F::Basalt);
                    b.bar({ox,dock-3.76f,z},{x,dock-.58f,z},.77f,1.361f,Kind::Girder);
                }else{
                    room(x-.331f,x+.331f,z-.568f,z+.568f,t,walk-.647f,F::Basalt);
                }
                if(j==6){
                    b.bar({x,5.61f,z},{side*15.046f,walk-.26f,z},.94f,1.1f,Kind::Girder,Bay);
                }
                float high=side<0?dock+3.52f:hot+2.1f;
                b.bar({x,high,z},{side*12.64f,walk-.752f,z},.68f,.523f,Kind::Girder,Bay);
            }
            if(b.broad())continue;
            // Coloured ceramic inner rail, metal ties and a hanging row of
            // glass luminaires. Each fixture is attached to the arch above.
            constexpr int count=16;
            auto band=[&](int i,float radius){
                float t=i*pi/count;
                return V{-radius*cosf(t),hip+radius*sinf(t),z};
            };
            for(int i=0;i<count;i++){
                V p=band(i,radius-.242f),q=band(i+1,radius-.242f);
                b.bar(p,q,.752f,.554f,Kind::Girder,Steam,Z);
                b.bar(band(i,radius-.641f),band(i+1,radius-.641f),.81f,.22f,Kind::Girder,Spine,Z);
                b.bar(p,band(i,radius-.685f),.813f,.164f,Kind::Girder,Bay,Z);
            }
            for(int i:{3,8,13}){
                V root=band(i,radius-.731f);
                float drop=i==8?(j%2?5.4f:2.44f):3.f;
                lantern(root,drop,i==8?4.3f:2.34f,j%3==1&&i!=8);
            }
        }
    }
    void lantern(V roof,float drop,float length,bool cool=false){
        V q=roof-Y*drop;
        for(float side:{1.f,-1.f}){
            V tip=q+X*side*(length*.5f-.11f);
            b.tube(roof,tip,.031f,Kind::Pipe,Branch);
        }
        b.box(q,{length,.312f,.492f},Kind::Lamp,Shelter|(cool?Reverse:Plain));
    }
    void rooms(){
        // The dye works has individual open-fronted washing bays. Walk
        // behind the row of vats, or use the cross beams to change sides.
        for(float z:{-18.78f,-9.82f,14.8f,23.31f}){
            float x=-23.339f;
            room(x-2.63f,x+2.63f,z-3.04f,z+3.04f,loft,loft+1.136f,F::Glazed);
            slab(x-2.32f,x+2.32f,z-2.72f,z+2.72f,loft+1.18f,.044f,F::Clear);
            for(float edge:{1.f,-1.f}){
                float v=z+edge*3.11f;
                room(x-2.98f,x+3.28f,v-.13f,v+.13f,loft,street-.94f,F::Tile);
            }
            if(b.broad())continue;
            V q={x,loft,z};
            b.conduit({q+Y*1.263f+X*1.127f,q+Y*4.62f+X*1.127f,q+Y*4.62f-X*1.58f,q+Y*8.33f-X*1.58f},.198f);
            b.tube(q+Y*8.33f-X*1.58f,q+Y*14.24f-X*1.58f,.396f,Kind::Pipe,Steam);
            b.prop(Monument::Drying,{x,loft+4.523f,z-2.93f},{},4.24f,{5.16f,0,1.24f});
            b.trough({z<0?-25.716f:x,walk,z},4.31f,1.15f,.84f,Basis::along(X),0,.56f);
        }
        if(b.broad())return;
        for(int k:{1,-1}){
            V q={-13.295f,walk,14.38f*k};
            b.trough(q,5.436f,1.49f,.74f,Basis::along(X),2.58f,.54f);
            b.tree(q+Y*.71f,6.254f,k>0);
            V pot={13.691f,walk,k>0?17.43f:-16.936f};
            b.trough(pot,5.31f,1.736f,.713f,Basis::along(-X),4.6f,.671f);
            b.tree(pot+Y*.69f,k>0?6.75f:5.47f,k<0);
        }
        for(float z:{-27.8f,-18.f,-8.39f,3.2f,13.28f,26.4f}){
            lantern({-23.78f,loft-.72f,z},4.06f,3.57f,true);
            lantern({16.63f,loft-.72f,z},2.48f,1.95f);
        }
        b.prop(Monument::DyeWorks,{0,30.051f,front},{},1.623f);
        for(int i=0;i<6;i++){
            int side=i%2?-1:1;
            float z=.5f*(station(i)+station(i+1));
            float length=std::min(5.45f,station(i+1)-station(i)-2.41f);
            V anchor={side*12.041f,20.84f,z};
            for(int j:{-1,1}){
                V root=anchor+Z*(j*(length*.5f+.091f));
                b.bar(root,root+X*side*1.143f,.143f,.139f,Kind::Girder,Steam);
            }
            b.bar(anchor-Z*(length*.5f+.138f),anchor+Z*(length*.5f+.138f),.126f,.158f,Kind::Girder,Bay);
            b.prop(Monument::Bunting,anchor,Basis::along(-X*side),i%3==0?6.386f:5.462f,{length,0,0});
        }
        for(int i=0;i<4;++i){
            float z=-11.47f-i*3.721f;
            b.unit({-22.7f,walk,z},{1.74f,1.26f,2.17f},Kind::Counter,Station);
        }
    }
    void roof(){
        // Washing lines hang from the homes on the vault. The service
        // corridor below each row of homes opens onto the drying green.
        constexpr float green=41.54f;
        for(int k=0;k<2;k++){
            float a=k?-2.6f:-22.31f,s=k?27.61f:-6.24f;
            float left=k?-26.17f:-25.48f,right=k?-13.34f:-10.91f;
            slab(left,right,a,s,green,.66f,F::Warm);
            room(left,left+3.21f,a,s,street,green-.66f,F::Brick);
            int count=k?4:2;
            for(int i=0;i<count;i++){
                float z=lerp(a+.26f,s-.26f,i/float(count-1));
                room(right-.92f,right-.31f,z-.23f,z+.23f,street,green-.66f,F::Glazed);
                V shade={right-.612f,green-.69f,z};
                b.bar(shade-Y*3.12f,shade-X*3.11f,.28f,.49f,Kind::Girder,Steam);
            }
            float top=green+(k?17.24f:25.86f);
            float rim=k?-19.851f:-15.21f;
            room(left+.12f,rim,a+.56f,s-.54f,green,top,k?F::Indigo:F::Stucco);
            for(float y=green;y<top-1.f;y+=4.31f){
                slab(rim,rim+2.28f,a+.56f,s-.54f,y+3.934f,.34f,k?F::Stucco:F::Glazed);
                if(b.broad())continue;
                int bays=k?3:2;
                float pitch=(s-a-1.51f)/bays;
                for(int j=0;j<bays;j++){
                    V q={rim+.022f,y,lerp(a+.77f,s-.74f,(j+.5f)/bays)};
                    b.prop(Monument::Shutter,q,Basis::along(X),3.64f,{pitch-.34f,0,.31f});
                    if((j+k)%2)b.prop(Monument::Drying,q+X*1.815f,Basis::along(X),2.78f,{pitch-.41f,0,.94f});
                }
                b.railing({rim+2.16f,y+3.934f,a+.79f},{rim+2.16f,y+3.934f,s-.72f},.84f);
            }
            b.tube({left+2.33f,top,(a+s)*.5f},{left+2.33f,top+3.67f,(a+s)*.5f},1.57f,Kind::Tank,Intake);
            if(!b.broad()){
                for(int j=0;j<count;j++){
                    float z=lerp(a+.31f,s-.31f,(j+.5f)/count);
                    b.prop(Monument::Shutter,{left+3.23f,street,z},Basis::along(X),4.43f,{(s-a)/count-.86f,0,.3f});
                    lantern({left+6.26f,green-.66f,z},3.43f,3.49f);
                }
            }
        }
        flight({5.47f,street,17.612f},{-13.34f,green,17.612f},4.61f,Z);
        // A deep threshold joins the two gardens. Leave a full second
        // crossing at street level beneath the bridge.
        slab(-24.68f,-13.51f,-6.24f,-2.6f,green,.721f,F::Stucco);
        room(-24.68f,-21.99f,-6.24f,-2.6f,green,green+3.15f,F::Tile);
        for(int i:{-1,1}){
            V q={6.63f,street,i>0?25.4f:-9.84f};
            b.clad(q,{5.65f,.714f,6.72f},F::Glazed);
            if(!b.broad()){
                b.trough(q+Y*.714f,5.18f,6.24f,.152f,{},0,.662f);
                b.tree(q+Y*.844f,9.54f+i*2.23f,i>0);
            }
        }
        if(!b.broad()){
            b.trough({-14.83f,green,5.9f},10.41f,2.04f,.81f,Basis::along(X),4.16f,.75f);
            b.tree({-14.87f,green+.736f,4.2f},7.31f,true);
            b.tree({-14.69f,green+.767f,8.88f},9.24f,false);
            b.railing({-26.34f,street,31.87f},{-6.83f,street,31.87f},.87f);
            b.railing({5.37f,street,31.87f},{15.72f,street,31.87f},.87f);
        }
    }
    void postal(){
        // Seen from the loading floor, the arched water main disappears
        // into the intake tower. Above, it is the street to the post room.
        constexpr float seat=54.39f;
        constexpr float spring=18.45f;
        constexpr float half=(seat-front)*.5f;
        vault({{26.88f,spring,front+half},Basis::along(X)},half,street-spring,10.53f,F::Warm,F::Indigo);
        room(16.35f,26.88f,front-1.193f,front,loft,spring,F::Tile);
        if(b.broad())return;
        for(float x:{16.58f,26.65f}){
            b.railing({x,street,front+.08f},{x,street,seat-.08f},.77f);
            b.tube({x,street-.752f,front},{x,street-.752f,seat},.347f,Kind::Pipe,Steam);
        }
        for(int k=0;k<3;++k){
            V planter={25.46f,street,front+4.64f+k*6.63f};
            b.trough(planter,5.41f,2.03f,.642f,Basis::along(X),2.68f,.71f);
            if(k!=1)b.tree(planter+Y*.62f,5.28f+k,k==0);
        }
    }
    // A pair of expansion loops feed the pressure vessel. Workers reach
    // its valves through the wide service aisle on the tank side.
    void returnPipe(){
        constexpr float x=23.286f,y=.4f,near=-.219f,far=-4.17f;
        constexpr float center=(near+far)*.5f,lip=1.238f,width=near-far-.326f;
        V floor={x,y,center};
        Basis face=Basis::along(X);
        b.box(floor+Y*(lip+.474f),{width,.948f,1.242f},Kind::Gate,Steam,face);
        b.ch.shortcuts.push_back({{floor,face},width-.134f,1.242f,lip,Shortcut::Shutter});
        for(float z:{near,far}){
            V p={x,y,z};
            b.tube(p,p+Y*3.83f,.243f,Kind::Pipe,Steam);
            b.box(p+Y*.25f,{.926f,.5f,.698f},Kind::Girder,Bay);
            if(b.broad())continue;
            for(float h:{.63f,1.919f,3.21f})
                b.tube(p+Y*h,p+Y*(h+.171f),.315f,Kind::Pipe,Intake);
        }
        b.conduit({{x,y+3.452f,near},{x,y+4.442f,near},{x,y+4.442f,-8.174f}},.315f);
        b.tube({x,y+3.594f,far},{x,y+4.351f,far},.269f,Kind::Pipe,Steam);
        b.tube({x,y+2.432f,near},{x,y+2.432f,far},.245f,Kind::Pipe,Steam);
        if(b.broad())return;
        for(float dir:{-1.f,1.f}){
            float u=x+dir*.493f;
            b.box({u,y+2.2f,center},{.172f,.114f,width+.064f},Kind::Lamp,Shelter);
            for(float z:{near-.643f,far+.643f}){
                b.tube({u,y+2.271f,z},{u,y+4.38f,z},.058f,Kind::Pipe,Branch);
                b.bar({u,y+4.314f,z},{x,y+4.314f,z},.17f,.213f,Kind::Girder,Bay);
            }
        }
        b.tube({x,y+4.442f,-7.631f},{x,y+4.442f,-8.147f},.632f,Kind::Pipe,Intake);
    }
    void intake(){
        returnPipe();
        // This half is generated with the home block. The flues and the
        // pressure vessel remain serviceable on the floor below.
        constexpr float a=-25.61f;
        slab(16.35f,26.88f,a,-4.32f,street,1.217f,F::Stucco);
        slab(16.35f,20.28f,-4.32f,10.82f,street,.613f,F::Wood);
        room(16.35f,26.88f,a,a+1.238f,.4f,18.45f,F::Tile);
        for(float z:{-24.82f,-5.74f}){
            for(float x:{16.834f,26.28f})
                room(x-.467f,x+.467f,z-.457f,z+.457f,z<-20.f?18.45f:.4f,street-1.217f,F::Indigo);
            b.bar({16.642f,30.1f,z},{26.61f,30.1f,z},.672f,1.04f,Kind::Girder,Bay);
        }
        if(b.broad())return;
        b.railing({16.466f,street,-3.96f},{16.466f,street,5.963f},.882f);
        b.railing({20.166f,street,-3.96f},{20.166f,street,10.56f},.882f);
        b.trough({25.37f,street,-12.321f},12.63f,2.38f,.68f,Basis::along(X),4.71f,.611f);
        b.tree({25.32f,street+.64f,-11.62f},7.98f,true);
        b.lamp({16.811f,street,-18.26f},X,3.27f,4.624f);
        b.bar({16.86f,street-.68f,-4.68f},{16.86f,street-5.41f,-6.68f},.61f,.71f,Kind::Girder,Steam);
        for(float off:{.0f,3.31f}){
            V start={16.65f+off,street-.73f,-4.32f},end={16.65f+off,street-.73f,10.82f};
            b.bar(start,end,.278f,.493f,Kind::Girder,Spine);
        }
    }
    void make(){
        b.ch.name="Dye Exchange";
        b.ch.halls.push_back({{0,.81f,3.88f},{28.47f,31.01f,28.14f},{.123f,.266f,.405f},.86f});
        b.ch.halls.push_back({{0,-6.88f,-28.14f},{28.47f,23.52f,3.88f},{.281f,.173f,.139f},.77f});
        lower();high();walls();ribs();rooms();roof();postal();
    }
};
} // namespace gs
