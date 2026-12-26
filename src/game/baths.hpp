#pragma once
namespace gs {

struct BathCourt {
    Borough& town;
    static constexpr float level=3.9675f,walk=-4*level;
    static constexpr float north=-21.16f,south=-12.82f;
    static constexpr float west=-35.46f,east=-17.48f;
    Basis right=Basis::along(X),left=Basis::along(-X),back=Basis::along(-Z);
    void pad(float a,float b,float c,float d,float y,float h,Finish coat){
        town.clad({(a+b)*.5f,y-h,(c+d)*.5f},{b-a,h,d-c},coat);
    }
    void plank(V a,V b,float w,float depth,Finish coat,V up=Y){
        Basis f=Basis::along(b-a,up);
        town.clad((a+b)*.5f-f.y*depth,{w,depth,len(b-a)},coat,f);
    }
    void stairs(){
        for(int i=-4;i<=3;++i){
            float y=level*i;
            int side=i%2?-1:1;
            float x=side==1?-32.856f:-29.45f;
            float start=side==1?south:north,end=side==1?north:south;
            float next=(i+1)*level;
            V a={x,y,start},b={x,next,end};
            if(town.level<2)town.steps(a,b,3.07f,21);
            else plank(a,b,3.06f,.37f,Finish::Warm);
            // Broad return landings double as the arcades on both sides.
            if(i!=-4){
                float z0=side==1?south:north-3.36f;
                float x1=i>1?-23.92f:i==0?-17.48f:-18.46f;
                pad(west,x1,z0,z0+3.36f,y,.366f,i%2?Finish::Wood:Finish::Stucco);
                if(i==0)pad(x1,-13.195f,z0+.048f,z0+3.32f,0,.337f,Finish::Wood);
                if(i!=0&&!town.broad()){
                    V post={x1-.58f,y,z0+1.64f};
                    town.trough(post,3.13f,1.12f,.637f,right,1.62f,.51f);
                }
            }
            if(i==3)pad(west,-28.029f,south,south+3.36f,next,.42f,Finish::Stucco);
            if(town.broad())continue;
            V rim=X*(side==1?-1.436f:1.436f);
            town.railing(a+rim,b+rim,.935f);
            // The inner parapet is short enough to plant on or vault.
            plank(a-rim+Y*.158f,b-rim+Y*.158f,.151f,.202f,Finish::Glazed);
            for(float k:{.184f,.519f,.845f}){
                V p=lerp(a,b,k)-Y*.432f;
                town.bar(p-rim,p+rim,.128f,.146f,Kind::Girder);
            }
            if(i%2==0){
                town.clad({-34.92f,y,south-2.73f},{.27f,level*2,2.44f},Finish::Indigo);
                if(i==0||i==2)
                    town.prop(Monument::Vine,{-34.75f,y+level*2-.033f,south-2.73f},right,3.52f,{2.54f,0,0});
            }
        }
        for(float x:{west+.287f,-27.45f})for(float z:{north-.195f,south+.196f}){
            float y=x<-30?17.94f:z< -17?level-.366f:2*level-.366f;
            town.clad({x,walk,z},{.36f,y-walk,.38f},Finish::Onyx);
        }
    }
    void upperCourt(){
        // The upper stairs wrap the light well. A direct turn at the first
        // landing still serves each flat. Continuing round the perimeter
        // gives a runner three wide corners and a longer approach to each.
        constexpr float r1=-28.38f,r2=-20.69f,r3=-20.77f,r4=-28.029f;
        constexpr float a=-22.85f,b=-20.17f,c=-13.59f,d=-11.31f;
        constexpr float edge=-15.93f;
        auto stair=[&](V p,V q,V outer){
            if(town.broad())plank(p,q,3.21f,.39f,Finish::Stucco);
            else{
                town.steps(p,q,3.21f,21);
                V rim=outer*1.514f;
                town.railing(p+rim,q+rim,.852f);
                plank(p-rim+Y*.083f,q-rim+Y*.083f,.162f,.172f,Finish::Glazed);
                plank(p+rim-Y*.199f,q+rim-Y*.199f,.168f,.581f,Finish::Glazed);
            }
        };
        stair({r1,level,a},{r2,2*level,a},-Z);
        pad(r2,edge,-24.544f,b,2*level,.381f,Finish::Wood);
        stair({-18.14f,level*2,b},{-18.14f,level*3,c},X);
        pad(r3,edge,c,-9.46f,3*level,.387f,Finish::Wood);
        stair({r3,3*level,d},{r4,4*level,d},Z);
        // Outboard columns land on the pool's lower gallery.
        for(float z:{-21.711f,-12.67f}){
            bool north=z<-17.f;
            float y=north?level:0.f;
            float x=north?-18.821f:-17.831f;
            float top=north?2*level:3*level;
            town.clad({x,y,z},{.226f,top-y-.367f,.236f},Finish::Glazed);
            town.bar({x,top-2.55f,z},{-16.141f,top-.495f,z},.256f,.248f,Kind::Girder,Bay);
        }
        if(town.broad())return;
        town.railing({r2,2*level,-24.37f},{edge-.156f,2*level,-24.37f},.857f);
        // The eastern door on the second landing continues into the press.
        town.railing({edge-.156f,3*level,c},{edge-.156f,3*level,-9.616f},.857f);
        town.trough({-16.65f,level*3,-10.26f},1.17f,1.24f,.54f,right,1.14f,.53f);
    }
    void pool(float x,float z,float y,float w,float d){
        town.box({x,y+.121f,z},{w,.242f,d},Kind::Channel);
        for(float side:{-1.f,1.f}){
            town.clad({x+(w+.36f)*side*.5f,y,z},{.36f,.399f,d+.72f},Finish::Tile);
            town.clad({x,y,z+(d+.36f)*side*.5f},{w,.399f,.36f},Finish::Tile);
        }
    }
    void baths(){
        // A stepped court open to the sky. The water descends one floor
        // at a time through settling tanks and collection basins.
        for(int i=-3;i<=0;i++){
            float y=level*i;
            pad(-27.41f,-17.31f,north,south,y,.344f,Finish::Stucco);
            if(town.broad())continue;
            pool(-22.18f,-17.12f,y,5.38f,5.661f);
            town.trough({-26.94f,y,-17.51f},6.27f,.871f,.663f,right,i==0?0:2.21f,.451f);
            // Cedar bench beside the water.
            if(i==0||i==-2){
                pad(-18.52f,-17.71f,-19.43f,-15.51f,y+.58f,.17f,Finish::Wood);
                for(float z:{-19.11f,-15.83f})
                    town.clad({-18.11f,y,z},{.61f,.417f,.226f},Finish::Onyx);
            }
            town.trough({-17.84f,y,-14.46f},2.72f,.94f,.84f,right,2.46f,.41f);
            if(i==0){
                town.tree({-26.914f,.61f,-17.11f},4.89f,false);
                town.prop(Monument::Reed,{-19.99f,.219f,-19.39f},{},1.28f);
                town.prop(Monument::Reed,{-20.34f,.23f,-19.67f},{},.77f);
            }
        }
        if(town.level<3){
            town.clad({-26.17f,walk,-18.38f},{.46f,level*4-.344f,4.63f},Finish::Tile);
            town.clad({-17.89f,walk,north+.314f},{.41f,level*4-.344f,.42f},Finish::Onyx);
            for(float x:{-18.38f,-25.42f})
                town.tube({x,walk,-13.16f},{x,-.344f,-13.16f},.21f,Kind::Pipe);
        }
    }
    void boiler(){
        // A glazed wall and a hot pipe chase flank the northern doorway.
        // Open arches on the return landings look into the drying room.
        for(int i=-3;i<=3;++i){
            float y=i*level;
            float edge=i>1?-22.82f:-17.72f;
            float z=i>1?-28.12f:-30.31f;
            pad(-34.82f,edge,z,north-3.36f,y,.36f,i%2?Finish::Wood:Finish::Stucco);
            if(i%2==0&&i<=0)pad(west+.64f,edge,north-3.36f,north,y,.358f,Finish::Stucco);
            if(i==3)break;
            float h=y+level-.371f;
            pad(-34.81f,edge,z,z+.32f,h,h-y,Finish::Tile);
            if(i==1)continue;
            if(!town.broad()){
                town.prop(Monument::Shutter,{(edge-30.02f)*.5f,y,z+.34f},{},level-.38f,{edge+30.02f,0,.27f});
                town.prop(Monument::Drying,{-32.55f,y,z+.33f},{},level-.38f,{3.76f,0,.38f});
                town.clad({-32.42f,y,z+1.301f},{3.32f,.968f,.886f},Finish::Wood);
                town.clad({-32.42f,y+.968f,z+1.301f},{3.46f,.116f,1.06f},Finish::Stucco);
            }
            for(float x:{-34.55f,-30.47f,edge-.29f})
                town.clad({x,y,north-3.759f},{.28f,level-.36f,.32f},Finish::Glazed);
            if(i==0)town.trough({edge-.62f,y,z+2.61f},4.26f,1.182f,.68f,right,2.76f,.54f);
        }
        for(float x:{-32.71f,-30.59f}){
            V low={x,walk,-27.35f};
            town.tube(low,low+Y*level,.78f,Kind::Tank);
        }
        for(float x:{-32.35f,-30.31f}){
            V q={x,level*3,-26.111f};
            town.tube(q+Y*.48f,q+Y*(x<-32?5.82f:4.19f),.782f,Kind::Pipe,Steam);
        }
        pad(-32.95f,-29.3f,-27.81f,-24.94f,level*3+.48f,.48f,Finish::Indigo);
        if(!town.broad()){
            town.trough({-25.84f,level*3,-24.97f},5.37f,.83f,.73f,{},3.16f,.63f);
            town.tree({-25.92f,level*3+.626f,-24.91f},5.12f,true);
            town.prop(Monument::BathSign,{-23.5f,5.95f,-29.962f},{},2.522f,{8.97f,0,0});
        }
    }
    void kitchens(){
        for(int i=-3;i<=5;++i){
            float y=i*level,b=i<=0?-34.9f:i<4?-34.57f:-32.64f;
            float t=i>3?-24.56f:i>1?-21.63f:-18.41f;
            float lip=i%2==0?.88f:2.41f;
            pad(b,t,south+3.36f,lip,y,.419f,i==0||i==2?Finish::Warm:Finish::Stucco);
            if(i==5)break;
            float inside=t-(i<1?5.12f:3.16f);
            float roof=y+level-.418f;
            // At the press floor, recess the kitchen. The through lane
            // from the top stair to the office runs along its north face.
            float frontDoor=i==4?-5.847f:-8.22f;
            if(i!=0){
                // Private rooms recede behind a public terrace.
                pad(b+.41f,inside,frontDoor,.016f,roof,roof-y,i%2?Finish::Indigo:Finish::Glazed);
                if(!town.broad()){
                    town.prop(Monument::Shutter,{inside+.013f,y,i==4?-2.926f:-3.81f},right,level-.42f,{i==4?5.346f:6.34f,0,.24f});
                    town.prop(Monument::Drying,{inside-2.91f,y,.036f},{},level-.431f,{3.76f,0,.22f});
                    town.prop(Monument::Shutter,{b+.39f,y,i==4?-2.946f:-4.21f},left,level-.422f,{i==4?5.215f:6.13f,0,.27f});
                    if(i<1||i==4)
                        town.trough({t-.634f,y,i==4?-4.137f:-6.41f},i==4?3.138f:4.51f,.991f,.63f,right,2.64f,.47f);
                    if(i%2==1)
                        town.trough({b+2.85f,y,lip-.48f},4.48f,.96f,.714f,{},2.31f,.58f);
                }
            }
            for(float z:{frontDoor+.11f,.32f}){
                town.clad({inside+.14f,y,z},{.293f,level-.413f,.31f},Finish::Onyx);
            }
        }
        // Keep the west entrance clear under the housing. The service
        // counter and the shared wash sink back onto the south wall.
        town.clad({-26.36f,0,.329f},{7.97f,3.54f,.524f},Finish::Tile);
        for(float x:{-34.24f,-30.62f}){
            town.clad({x,0,-8.96f},{.32f,3.54f,.36f},Finish::Onyx);
            town.clad({x,0,.28f},{.32f,3.54f,.36f},Finish::Onyx);
        }
        town.clad({-26.36f,0,-.316f},{6.214f,1.092f,.73f},Finish::Wood);
        town.clad({-26.36f,0,-3.05f},{5.62f,1.07f,1.01f},Finish::Glazed);
        town.clad({-26.36f,1.07f,-3.05f},{5.81f,.14f,1.34f},Finish::Wood);
        if(!town.broad()){
            town.prop(Monument::Pantry,{-26.36f,.021f,.056f},back,3.46f,{6.19f,0,.74f});
            town.prop(Monument::PantrySign,{-26.36f,2.879f,-3.62f},back,.74f,{4.32f,0,0});
            for(float x:{-28.32f,-24.4f})
                town.clad({x,3.211f,-3.694f},{.084f,.369f,.088f},Finish::Onyx);
            for(float x:{-28.33f,-27.04f,-25.68f,-24.39f}){
                V foot={x,0,-4.57f};
                town.clad(foot,{.158f,.598f,.154f},Finish::Onyx);
                town.clad(foot+Y*.598f,{.523f,.081f,.511f},Finish::Wood);
            }
            town.trough({-18.95f,0,-2.06f},5.73f,.96f,.63f,right,3.1f,.623f);
            town.tree({-18.96f,.556f,-3.62f},2.21f,true);
            for(int i=1;i<=5;++i){
                float y=level*i;
                if(i>2&&i!=4){
                    town.trough({-30.76f,y,-8.862f},3.45f,1.09f,.72f,back,2.52f,.73f);
                    if(i==5)town.tree({-30.91f,y+.693f,-8.86f},7.64f,false);
                }
                if(i==1||i==3||i==5){
                    float x=i==1?-19.25f:i==3?-22.52f:-25.69f;
                    town.trough({x,y,i==1?-6.23f:-1.17f},3.58f,1.52f,.788f,right,2.29f,.5f);
                    town.tree({x,y+.71f,i==1?-6.23f:-1.15f},i==5?7.63f:i==3?3.8f:4.39f,i==3);
                }
            }
        }
        // Short landing from the air handler to the upper kitchen.
        town.sweep({-13.2f,4.32f,1.66f},{-15.09f,4.32f,1.66f},{-16.49f,level,-.74f},{-18.41f,level,-.74f},
                    2.36f,.317f,Side,0,12);
    }
    void fittings(){
        // The bath balconies are hung from the flues and braced to columns
        // outside the swimming lane. Four open bays connect to the stairs.
        for(float x:{-24.8f,-18.05f}){
            town.clad({x,walk,-21.54f},{.286f,level*5-.36f,.315f},Finish::Glazed);
            town.clad({x,walk,-24.26f},{.23f,level*5-.36f,.23f},Finish::Onyx);
        }
        for(int j=-3;j<=1;++j){
            float y=level*j;
            auto timber=j%2?Finish::Onyx:Finish::Wood;
            float outer=-17.98f;
            town.clad({(outer-27.26f)*.5f,y-.668f,-21.52f},{outer+27.26f,.304f,.284f},timber);
            if(town.broad())continue;
            // Leave the front of the pool clear where the next flight begins.
            if(j!=0){
                town.railing({outer,y,-21.41f},{-23.872f,y,-21.41f},.843f);
                if(j<0)town.railing({-17.419f,y,-18.7f},{-17.419f,y,-16.f},.823f);
            }
            if(j==0){
                // Two slim weirs feed the pool from the filter wall.
                for(float z:{-18.18f,-15.47f}){
                    town.clad({-25.62f,y,z},{.24f,1.182f,.466f},Finish::Tile);
                    town.clad({-25.08f,y+1.182f,z},{1.32f,.132f,.427f},Finish::Wood);
                    town.box({-24.39f,y+.751f,z},{.066f,.99f,.336f},Kind::Channel,Steam);
                    town.clad({-25.015f,y+1.315f,z},{1.286f,.047f,.36f},Finish::Salt);
                }
                town.railing({-17.474f,y,-19.83f},{-17.474f,y,-15.956f},.923f);
                // Warm air vents under the changing bench.
                for(int i=0;i<4;++i)
                    town.clad({-18.701f,y+.007f,-19.29f+i*.22f},{.216f,.027f,.126f},Finish::Onyx);
            }
        }
        if(town.broad())return;
        for(int i=-3;i<=5;++i){
            float y=level*i;
            float x=i>3?-24.56f:i>1?-21.63f:-18.41f;
            float edge=i%2==0?.88f:2.41f;
            float westEdge=i<=0?-34.9f:i<4?-34.57f:-32.64f;
            town.clad({x-.058f,y-.211f,-4.31f},{.169f,.107f,10.29f},Finish::Glazed);
            if(i==1||i==0)continue;
            if(i!=2&&i!=4)town.railing({x-.136f,y,-3.85f},{x-.136f,y,-1.61f},.892f);
            town.railing({westEdge+.151f,y,-7.971f},{westEdge+.151f,y,-2.55f},.931f);
            if(i>=2&&i!=5)
                town.railing({x-.417f,y,edge-.126f},{x-5.63f,y,edge-.126f},.932f);
        }
        town.trough({-18.813f,0,-8.132f},2.28f,.744f,.551f,right,1.71f,.46f);
        town.clad({-32.43f,level*4,-12.683f},{2.13f,.264f,.24f},Finish::Glazed);
        town.railing({-34.94f,level*4,-9.71f},{-31.438f,level*4,-9.71f},.873f);
        town.railing({-34.94f,level*4,-9.71f},{-34.94f,level*4,-12.62f},.873f);
        // Copper downpipes mark the otherwise blind face of the stairwell.
        for(float z:{-8.77f,-8.52f}){
            float x=-33.98f;
            town.tube({x,walk,z},{x,4*level,z},.104f,Kind::Pipe,Steam);
        }
    }
    void make(){
        // The street runs underneath both wings. Only the load-bearing
        // columns and heater tanks carry all the way to the pavement.
        for(float x:{-33.95f,-26.84f,-19.31f})for(float z:{-29.53f,-7.87f,-.48f}){
            town.pier(x,z,Borough::base,Borough::street-2.74f,2.11f,2.06f);
            town.clad({x,walk,z},{.768f,level-.35f,.82f},Finish::Basalt);
        }
        stairs();
        upperCourt();
        boiler();
        baths();
        kitchens();
        fittings();
    }
};

inline void Borough::bathhouse(){
    BathCourt{*this}.make();
}
} // namespace gs
