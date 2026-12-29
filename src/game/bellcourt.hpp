#pragma once
#include "stillhouse.hpp"

namespace gs {

// The town clock sits above a foundry. Its casting floor is still a
// street. The balconies share their stairs with the houses on each side.
struct BellCourt : Houses {
    static constexpr Cell first{-2,0,2};
    static constexpr float street=Borough::street+.124f,terrace=street+3.179f;
    static constexpr float sill=street+1.231f,rise=15.846f;
    static constexpr float toe=6.533f,crest=10.147f;
    static constexpr float rail=20.76f,rest=16.09f,aisle=18.954f,back=-13.67f;
    static constexpr V landing{23.205f,street+2*rise,aisle};
    static constexpr V mark{-.224f,terrace+.014f,toe};
    static constexpr V sounder={3.347f,street+rise*4+1.134f,back};
    static constexpr double epoch=35507.;
    static double clock(double elapsed){return elapsed+epoch;}
    static bool toll(double now,double last){return floor(clock(now)/60.)>floor(clock(last)/60.);}
    Rng r;
    explicit BellCourt(Borough& lot):Houses{lot},r{b.ch.key+30653}{}
    static bool fits(Cell c){
        if(c==first)return true;
        return !Fold::turn(c,-1)&&!Fold::turn(c,1)&&imod(c.x,5)!=1;
    }
    void plinth(V p,float height,float radius,F ink){
        b.clad(p,{radius,height,radius},ink);
        if(!close())return;
        b.clad(p-Y*.082f,{radius+.456f,.423f,radius+.461f},F::Basalt);
        b.clad(p+Y*.312f,{radius+.304f,.334f,radius+.302f},F::Warm);
        b.clad(p+Y*(height-.661f),{radius+.356f,.391f,radius+.354f},F::Plaster);
        b.clad(p+Y*(height-.303f),{radius+.614f,.335f,radius+.615f},F::Warm);
    }
    void foundation(){
        auto id=b.ch.id;
        float l=-40+Borough::avenueWidth(id-CX),right=40-Borough::avenueWidth(id);
        float n=-Borough::streetEdge(id,-1)+Borough::aisle(id,b.seed);
        float s=Borough::streetEdge(id,1)-Borough::aisle(id+CZ,b.seed);
        slab(l,right,n,s,street,2.25f,F::Fired);
        for(float x:{-25.261f,-10.817f,10.817f,25.261f})for(float z:{-24.75f,-6.2f,16.585f}){
            b.pier(x,z,Borough::base,street-2.494f,3.176f,3.868f);
        }
        for(int k:{-1,1}){
            float x=k*25.271f;
            b.clad({x,street-6.235f,-4.017f},{4.816f,4.319f,47.257f},F::Basalt);
            b.clad({x,street-8.163f,-4.35f},{3.782f,2.047f,46.514f},F::RedBrick);
        }
    }
    // The ledge in front of the casting floor is the lip of an old
    // tram weighbridge. A runner can land on it or stride straight over.
    void forecourt(){
        float top=toe+.149f;
        slab(-14.382f,14.382f,-7.086f,top,terrace,.437f,F::Fired);
        room(-9.484f,9.484f,3.788f,top-.105f,street,terrace-.437f,F::RedBrick);
        slab(-9.567f,9.567f,top-.561f,top+.032f,terrace+.012f,.153f,F::Plaster);
        slab(-9.242f,9.242f,crest-.315f,crest+.315f,sill,.147f,F::Warm);
        room(-9.159f,9.159f,crest-.26f,crest+.26f,street,sill-.147f,F::RedBrick);
        for(float s:{-1.f,1.f}){
            V head{s*11.94f,terrace,top};
            flight({head.x,street,top+6.96f},head,4.59f,X*s);
            plinth({s*13.391f,street,4.466f},terrace-street-.413f,.789f,F::Fired);
            plinth({s*13.377f,street,-4.523f},terrace-street-.414f,.733f,F::Fired);
            if(!close())continue;
            V side=head-X*(2.15f*s);
            b.railing(side,side+V{0,street-terrace,6.96f},.819f);
            // The drain runs across the paving, leaving a flat run-out.
            V base={s*12.419f,street,15.197f};
            b.clad(base-Y*.132f,{5.894f,.149f,.547f},F::Zinc);
            b.trough({11.04f*s,terrace,-3.97f},4.654f,.717f,.641f,{},1.751f,.81f);
        }
        room(-14.231f,14.231f,-6.976f,-3.719f,street,terrace-.437f,F::RedBrick);
        if(!close())return;
        // A shutter lifted for the day leaves a low fast line and a
        // pedestrian lane alongside. Its guideways lie on the two jambs.
        V apron{-2.142f,street,.782f};
        Basis f=Basis::along(X);
        b.box(apron+Y*1.821f,{3.579f,1.284f,.907f},Kind::Gate,Shop|Steam,f);
        b.ch.shortcuts.push_back({{apron,f},3.354f,.907f,1.179f,Shortcut::Shutter});
        b.clad(apron+Y*2.364f,{.839f,.412f,3.981f},F::Copper);
        for(float k:{-1.f,1.f}){
            V post=apron+Z*(1.862f*k);
            b.clad(post,{.239f,2.701f,.23f},F::CastIron);
            b.clad(apron+Y*1.218f+X*(.454f*k),{.094f,.069f,3.437f},F::Opal);
            b.clad({k*7.341f,street+2.629f,0},{.33f,.146f,6.76f},F::Opal);
            b.tube({k*13.453f,street+2.286f,-3.28f},{k*6.125f,street+2.286f,-3.28f},.234f,Kind::Pipe,Steam);
        }
    }
    void bell(V p,float height){
        b.trim(Monument::FoundryBell,p,{},height);
        if(!close())return;
        for(int i=0;i<3;i++){
            constexpr float strike[]={0,.233f,.532f,1.f};
            constexpr float form[]={.536f,.397f,.301f};
            V a=p+Y*(height*strike[i]),q=p+Y*(height*strike[i+1]);
            b.ch.fittings.push_back(Solid::cylinder(a,q,height*form[i],Kind::Wall,Drum));
        }
    }
    void foundry(){
        float roof=street+rise;
        // A deep loggia. Each arcade has shoulders of solid brick and a
        // real opening, so the same window works from both directions.
        room(-14.31f,14.31f,-16.042f,-7.086f,street,terrace,F::RedBrick);
        slab(-15.12f,15.12f,-16.09f,-4.556f,roof,.736f,F::Fired);
        for(float z:{-15.038f,-5.375f}){
            float spring=terrace+5.941f;
            for(int i=0;i<4;i++){
                float x=(i-1.5f)*6.832f;
                vault({{x,spring,z+.517f},{}},2.647f,roof-spring-.736f,1.034f,F::RedBrick,F::Warm);
                if(z<-10||!close())continue;
                if(i!=2){
                    b.clad({x,terrace,z},{5.294f,2.587f,1.019f},F::RedBrick);
                    b.clad({x,terrace+2.572f,z},{5.337f,.294f,1.389f},F::Plaster);
                    for(float off:{-.937f,.937f}){
                        V u{x+off,terrace+2.835f,z+.307f};
                        b.clad(u,{.169f,5.486f,.224f},F::Mullion);
                    }
                    b.clad({x,terrace+4.588f,z+.289f},{5.273f,.157f,.291f},F::Mullion);
                }else{
                    b.trim(Monument::BellSign,{x,terrace+4.119f,z+.542f},{},1.423f,{5.136f,0,0});
                }
            }
            for(int i=-2;i<=2;++i){
                float x=i*6.832f;
                V p={x,terrace,z};
                b.clad(p,{1.538f,roof-terrace-.736f,1.034f},F::RedBrick);
                plinth(p+Z*.502f,roof-terrace-.759f,.781f,F::Warm);
                if(close())b.clad(p+Y*5.801f,{1.739f,.324f,1.668f},F::Plaster);
            }
        }
        b.ch.halls.push_back({{0,(terrace+roof)*.5f,-10.215f},{15.468f,(roof-terrace)*.5f,5.224f},
                            {.864f,.574f,.431f},.868f});
        b.ch.halls.back().bells=true;
        if(!close())return;
        for(float s:{-1.f,1.f}){
            V desk={s*7.256f,terrace,-8.74f};
            b.clad(desk,{5.317f,1.184f,1.841f},F::Wood);
            b.clad(desk+Y*1.157f,{5.562f,.134f,1.92f},F::Copper);
            bell(desk+Y*1.291f-X*(1.439f*s),1.321f);
            bell(desk+Y*1.291f+X*(.214f*s),.928f);
            bell(desk+Y*1.291f+X*(1.724f*s),.659f);
            for(int i=0;i<3;i++){
                V lamp={s*(2.918f+4.782f*i),roof-2.758f,-10.414f};
                b.tube(lamp,lamp+Y*2.186f,.036f,Kind::Pipe,Steam);
                b.clad(lamp,{.319f,.436f,2.606f},F::CastIron);
                b.clad(lamp-Y*.167f,{.226f,.217f,2.413f},F::Opal);
            }
        }
    }
    static float walk(int i){return street+i*rise;}
    // The return flight is beside the first. Both sides meet at the
    // same four bridges, leaving a clear run through the middle of town.
    void climbs(){
        auto& path=b.ch.entrance;
        for(float s:{-1.f,1.f}){
            std::vector<V> route;
            for(int i=0;i<4;++i){
                float x=s*(rail+(i%2?2.445f:-2.445f));
                float start=i%2?-rest:rest,end=-start;
                V p{x,walk(i),start},q{x,walk(i+1),end};
                route.push_back({x,p.y,i%2?-aisle:aisle});
                route.push_back(p);route.push_back(q);
                route.push_back({x,q.y,i%2?aisle:-aisle});
                flight(p,q,4.476f,-s*X);
                if(close()){
                    handrail(q+X*(.557f*s),p+X*(.557f*s));
                    b.railing(p+X*(2.103f*s),q+X*(2.103f*s),.907f);
                    for(int step=1;step<6;++step){
                        V mid=lerp(p,q,step/6.f);
                        V post=mid+X*(s*2.063f);
                        b.clad(post+Y*.934f,{.144f,.087f,.52f},F::Opal);
                    }
                }
                if(s<0)continue;
                float y=walk(i+1),z=i%2?aisle:-aisle;
                auto& bridge=path.branches.emplace_back();
                b.clad({0,y-.872f,z},{51.966f,.872f,(aisle-rest)*2.f},i&1?F::Plank:F::Plaster);
                for(float t:{-1.f,1.f}){
                    float u=z+t*(aisle-rest-.147f);
                    b.clad({0,y-1.44f,u},{51.892f,.589f,.381f},F::CastIron);
                    if(!close())continue;
                    if(u*z>z*z)b.railing({-25.794f,y,u},{25.794f,y,u},.963f);
                    else{
                        float lo=i==0?15.16f:6.4f;
                        for(float k:{-1.f,1.f})
                            if(lo<15)b.railing({k*lo,y,u},{k*15.277f,y,u},.849f);
                    }
                }
                // Junctions must coincide exactly with the landing points.
                float lane=z<0?-20.374f:z;
                bridge={{-23.205f,y,z},{-18.315f,y,z},{-10.615f,y,lane},{0,y,lane},
                        {10.615f,y,lane},{18.315f,y,z},{23.205f,y,z}};
                if(i==3&&close()){
                    // The public opening passes behind the scales.
                    bridge={{-23.205f,y,z},{-18.315f,y,z},{-14.472f,y,z},{-11.461f,y,20.617f},
                            {-7.06f,y,20.617f},{-4.441f,y,z},{0,y,z},{18.315f,y,z},{23.205f,y,z}};
                }
                if(i==0){
                    auto& foundry=path.branches.emplace_back();
                    foundry={{0,y,lane},{0,y,-11.17f},{0,y,-6.439f}};
                }
            }
            if(s>0)path.streetDoors.push_back(route.front());
            if(s<0)path.up=std::move(route);
            else path.branches.push_back(std::move(route));
        }
    }
    void ribs(){
        for(float s:{-1.f,1.f}){
            for(float t:{-1.f,1.f}){
                float z=aisle*t;
                V corner={s*15.489f,street,z+t*1.852f};
                V outer={s*25.573f,street,z+t*2.136f};
                int levels=t<0?3:4;
                for(int i=0;i<levels;i++){
                    float low=walk(i);
                    bool support=(i%2==0)==(t<0);
                    float h=rise-(support?.872f:0.f);
                    plinth({corner.x,low,corner.z},h,1.216f,F::RedBrick);
                    plinth({outer.x,low,outer.z},h,.765f,F::Fired);
                    if(!close()||!support)continue;
                    V foot={outer.x,low,outer.z};
                    truss(foot+Y*(rise-5.794f),foot-s*X*5.377f+Y*(rise-1.347f),.421f,.562f,F::Wood);
                }
                if(t<0){
                    // The arch carries the clock gallery above the rear lane.
                    plinth({s*12.423f,street,z},rise-1.07f,.983f,F::Plaster);
                    truss({s*12.423f,street+6.17f,z},{s*5.719f,walk(1)-1.23f,z},1.041f,.83f,F::Fired);
                }
            }
            for(float z:{-11.691f,11.692f}){
                float x=s*25.986f;
                V p={x,street,z},q={x,walk(4)+4.659f,z};
                b.clad(p,{.917f,q.y-p.y,1.267f},F::RedBrick);
                if(!close())continue;
                for(int i=1;i<=4;++i){
                    V j={x,walk(i),z};
                    b.clad(j-Y*.584f,{1.425f,.578f,1.732f},F::Plaster);
                    if((i%2==0)!=(z>0))continue;
                    V knee={s*21.268f,j.y-1.448f,gs::sign(z)*16.859f};
                    truss(j-Y*4.827f,knee,.484f,.311f,F::Copper);
                }
            }
        }
    }
    void houses(){
        for(int side:{-1,1}){
            float k=float(side);
            // Split the blocks at the foot of the stair and at the
            // entrance to the covered passage.
            for(int i=0;i<2;i++){
                bool alley=side>0&&i==1&&b.ch.id==first;
                float z=i==0?-13.418f:alley?10.384f:12.742f;
                int floors=side<0?r.integer(4,6):r.integer(8,12);
                int skin=(side<0?4:8)+i+r.pick(2);
                house({k*27.463f,street,z},-X*k,alley?9.138f:13.696f,5.143f,floors,4.349f,skin,1+i);
            }
            float high=side<0?walk(3)+8.92f:walk(4);
            V base={k*28.829f,street+11.144f,0};
            float spring=street+6.211f;
            for(float end:{-1.f,1.f}){
                V root{base.x,street,end*4.608f};
                b.clad(root,{3.855f,11.144f,1.451f},F::RedBrick);
                if(close()){
                    b.clad(root,{4.157f,.853f,1.927f},F::Basalt);
                    b.clad(root+Y*5.938f,{4.238f,.35f,1.914f},F::Plaster);
                }
            }
            vault({{base.x-1.9275f*k,spring,0},Basis::along(-k*X)},3.8825f,4.861f,3.855f,F::RedBrick,F::Plaster);
            b.clad(base-Y*.191f,{4.41f,.424f,11.351f},F::Warm);
            b.clad(base,{3.855f,high-base.y,7.765f},side<0?F::Zinc:F::Glazed);
            front(base-X*(k*1.9275f),Basis::along(-k*X),7.765f,high-base.y,8,10+side,false);
            for(int i=0;i<2;i++){
                float z=i==0?-24.115f:24.222f;
                int color=i==0?r.integer(2,6):r.integer(7,10);
                house({k*11.708f,street,z},i==0?Z:-Z,14.74f,6.294f,
                      i==0?r.integer(6,9):r.integer(3,5),4.473f,color,i+4);
            }
        }
    }
    // Rooms over the two stairwells keep the tie beams dry. The upper
    // passage between them houses the brass scales and a glass lantern
    // over the point where the bell ropes come through the floor.
    void weighHouse(){
        float y=walk(4),soffit=y+4.612f;
        for(float s:{-1.f,1.f}){
            float x=s*14.974f;
            for(float z:{-11.691f,11.692f}){
                float base=z<0?walk(1):street;
                V pier={x,base,z};
                plinth(pier,soffit-base,.774f,F::RedBrick);
                V top={x,soffit,z};
                b.clad({s*20.454f,soffit-.781f,z},{12.17f,.807f,.825f},F::Wood);
                for(float q:{-1.f,1.f}){
                    V seat=q<0?top:V{s*25.987f,soffit,z};
                    truss(seat-Y*3.524f,seat-X*(q*s*3.462f)-Y*.547f,.376f,.484f,F::Copper);
                }
            }
            for(float t:{15.489f,25.573f}){
                float z=aisle+(t>20?2.136f:1.852f);
                plinth({s*t,y,z},4.651f,t>20?.746f:.918f,F::Fired);
            }
            // The narrow glass strip follows the stair. Each section of
            // the row behind it has its own roof line and independent bays.
            slab(std::min(s*14.485f,s*20.915f),std::max(s*14.485f,s*20.915f),
                 -14.821f,15.447f,soffit+.381f,.361f,F::Skylight);
            for(int i=0;i<3;i++){
                float z=-9.766f+10.073f*i;
                int floors=i==1?(s>0?4:3):2;
                float width=10.037f,height=4.062f*floors;
                V base={s*23.713f,soffit,z};
                b.clad(base,{5.626f,height,width},i==1?F::Plaster:F::RedBrick);
                b.clad(base+Y*(height-.072f),{6.3f,.519f,10.068f},i==1?F::Zinc:F::Shale);
                for(float dir:{-1.f,1.f}){
                    V out=dir*X;
                    front(base+out*2.813f,Basis::along(out),width,height,floors,5+i,false);
                }
                if(i!=2){
                    V chimney=base+V{s*1.146f,height+.44f,-3.527f};
                    b.clad(chimney,{1.572f,2.16f,1.279f},F::RedBrick);
                    b.clad(chimney+Y*2.121f,{1.882f,.374f,1.552f},F::Plaster);
                    if(close())for(float k:{-1.f,1.f}){
                        V flue=chimney+X*(.403f*k)+Y*2.472f;
                        b.tube(flue,flue+Y*1.069f,.269f,Kind::Pipe,Steam);
                    }
                }
                if(i==1){
                    V sill=base+Y*8.309f;
                    for(float k:{-1.f,1.f})
                        front(sill+Z*(k*width*.5f),Basis::along(k*Z),5.622f,height-8.309f,floors-2,6,false);
                }
                if(!close())continue;
                for(int n=0;n<3;++n){
                    V beam={s*17.768f,soffit-.332f,z+3.33f*(n-1)};
                    b.clad(beam,{6.796f,.357f,.217f},F::Zinc);
                    if(n==1)b.clad(beam-Y*.061f,{3.45f,.112f,.197f},F::Opal);
                }
            }
            // Tall windows between the two outer pilasters.
            float bottom=walk(3)-6.161f,glass=soffit-bottom-.134f;
            V pane={s*26.043f,bottom,0};
            b.clad(pane,{.281f,glass,22.273f},F::Skylight);
            if(b.level<3){
                for(int i=-3;i<=3;i++){
                    V rib=pane+Z*(i*2.974f);
                    b.clad(rib,{.463f,glass+.067f,.21f},F::CastIron);
                }
                for(int i=0;i<4;i++)
                    b.clad(pane+Y*(i*glass/4),{.521f,.383f,22.842f},F::Copper);
            }
            float start=5.271f,span=26.674f-start;
            float at=s*(start+span*.5f);
            V base={at,soffit,18.948f};
            b.clad(base,{span,8.441f,7.002f},F::Fired);
            b.clad(base+Y*8.428f,{span+.422f,.555f,7.635f},F::Copper);
            front(base+X*(s*span*.5f),Basis::along(X*s),7.002f,8.441f,2,5,false);
            if(close()){
                V sill={26.927f*s,soffit+3.879f,base.z};
                b.clad(sill,{1.651f,.198f,6.727f},F::Plaster);
                V out=sill+X*(s*.743f)+Y*.198f;
                b.railing(out-Z*3.247f,out+Z*3.247f,.811f);
                for(float k:{-1.f,1.f})b.railing(out+Z*(k*3.247f),out+Z*(k*3.247f)-X*s,.811f);
            }
            for(float out:{-1.f,1.f})
                front(base+Z*(out*3.501f),Basis::along(Z*out),span,8.441f,2,s<0?4:7,false);
            b.clad({s*9.862f,y,16.05f},{11.616f,4.631f,.369f},F::RedBrick);
            b.clad({s*7.704f,y,21.953f},{15.387f,4.624f,.225f},F::Skylight);
            if(!close())continue;
            for(float c:{3.619f,7.387f,11.239f,14.94f}){
                b.clad({s*c,y,21.884f},{.234f,4.672f,.536f},F::Mullion);
            }
            b.clad({s*15.964f,soffit-.407f,18.51f},{21.516f,.412f,.682f},F::Wood);
            b.clad({s*15.966f,soffit-.494f,18.51f},{18.426f,.106f,.393f},F::Opal);
            front({s*9.862f,y+.446f,16.237f},{},10.753f,3.497f,1,s<0?10:8,false);
        }
        b.ch.halls.push_back({{0,y+2.478f,18.939f},{23.31f,2.675f,4.387f},{.9f,.702f,.457f},.714f});
        for(float s:{-1.f,1.f}){
            V eave={s*5.322f,soffit+.235f,15.338f};
            V ridge={0,soffit+3.623f,15.338f};
            V depth=Z*7.335f;
            if(s>0)quad(eave,ridge,ridge+depth,eave+depth,F::Skylight);
            else quad(eave+depth,ridge+depth,ridge,eave,F::Skylight);
            truss(eave,eave+depth,.394f,.519f,F::Copper);
            if(close())for(float a:{.024f,.351f,.677f,.968f})
                truss(eave+depth*a,ridge+depth*a,.251f,.226f,F::Zinc);
        }
        if(!close())return;
        V bench={-9.33f,y,18.259f};
        Basis face=Basis::along(X);
        b.box(bench+Y*.486f,{2.988f,.972f,.939f},Kind::Vault,Bay|Steam|Drum,face);
        b.ch.shortcuts.push_back({{bench,face},2.988f,.939f,.972f,Shortcut::Counter});
        b.trim(Monument::BellSign,bench+V{0,2.927f,-1.724f},{},1.423f,{5.136f,1,0});
        bell({10.759f,y+2.431f,17.32f},1.368f);
        b.clad({10.759f,y+3.762f,17.32f},{.252f,.919f,.262f},F::Copper);
    }
    void belfry(){
        V plate={0,walk(1),back};
        const float top=walk(4)+6.125f;
        // Bell ropes pass through the three galleries. Leave both ends
        // of the casting roof open to the walk behind the garrets.
        for(float s:{-1.f,1.f})for(float t:{-1.f,1.f}){
            V corner=plate+V{s*5.213f,0,t*4.786f};
            b.clad(corner,{1.276f,top-plate.y,1.418f},F::RedBrick);
            if(!b.broad()){
                b.clad(corner+X*(s*.599f),{.518f,top-plate.y-.727f,.512f},F::Plaster);
                b.clad(corner+Z*(t*.731f),{.484f,top-plate.y-.622f,.56f},F::Warm);
            }
        }
        for(int i=2;i<=4;i++){
            float y=walk(i);
            float z1=i==3?-rest:back-5.597f;
            slab(-6.148f,6.148f,z1,back+5.671f,y,.772f,F::RedBrick);
            for(float h:{-1.f,1.f}){
                float z=back+h*5.287f;
                if(i==3&&h<0)continue;
                b.clad({0,y-1.071f,z},{12.359f,.359f,.682f},F::Copper);
                if(!close())continue;
                if(i==3||h<0)b.railing({-4.52f,y,z},{4.52f,y,z},.868f);
                else for(float s:{-1.f,1.f})b.railing({s*2.92f,y,z},{s*4.384f,y,z},.864f);
            }
        }
        // The walks between the two turrets are suspended over the
        // yard. Their rods meet the two main timber trusses overhead.
        for(int n:{2,4}){
            float y=walk(n);
            float u=back+5.671f;
            auto& line=b.ch.entrance.branches.emplace_back();
            line={{0,y,aisle},{0,y,rest},{0,y,u},{0,y,back}};
            slab(-2.731f,2.731f,u,rest,y,.594f,F::Plank);
            for(float s:{-1.f,1.f}){
                float x=s*2.504f;
                b.clad({x,y-.99f,(rest+u)*.5f},{.392f,.422f,rest-u-.057f},F::Wood);
                if(close())b.railing({x,y,u+.126f},{x,y,rest-.18f},.952f);
                if(n!=4)continue;
                V a={x,y-.526f,u},q={x,y-.526f,rest};
                V p=lerp(a,q,.492f)+Y*3.824f;
                truss(a,p,.258f,.283f,F::Copper);
                truss(p,q,.261f,.285f,F::Copper);
                if(b.level>2)continue;
                for(int j=1;j<8;++j){
                    V low=lerp(a,q,j*.125f);
                    V ring=lerp(a,q,j*.125f)+Y*(3.824f*(1-fabsf(1-j*.25f)));
                    b.tube({x,walk(2)-.732f,low.z},ring,.063f,Kind::Pipe,Steam);
                }
            }
        }
        for(float side:{-1.f,1.f}){
            V p=sounder;
            p.x*=side;
            float height=side>0?3.014f:2.366f;
            V post=p+Y*height;
            b.clad(post,{.672f,.482f,3.756f},F::Wood);
            b.clad(post+Y*.431f,{.41f,top-post.y-1.754f,.426f},F::Copper);
            bell(p,height);
        }
        room(-5.651f,5.651f,back-5.292f,back+5.292f,top-1.371f,top+11.618f,F::RedBrick);
        for(float k:{-1.f,1.f}){
            b.trim(Monument::ClockFace,{0,top+.165f,back+k*5.292f},Basis::along(Z*k),9.447f,{9.447f,0,0});
            b.trim(Monument::ClockFace,{k*5.651f,top+.165f,back},Basis::along(X*k),9.447f,{9.447f,0,0});
        }
        for(float h:{-1.318f,10.685f})
            b.clad({0,top+h,back},{12.986f,.948f,12.389f},F::Warm);
        // The ribs turn inward in two stages above the four dials.
        V foot={0,top+11.633f,back};
        auto rim=[&](float width,float h){return foot+Y*h+V{width,0,width-.274f};};
        V a=rim(6.354f,0);
        for(V q:{rim(4.426f,.941f),rim(2.516f,3.089f),rim(1.142f,6.748f),rim(.646f,8.978f)}){
            auto corner=[&](V p,float k,float l){return V{k*p.x,p.y,back+l*(p.z-back)};};
            for(float k:{-1.f,1.f}){
                quad(corner(a,-k,k),corner(a,k,k),corner(q,k,k),corner(q,-k,k),F::Copper);
                quad(corner(a,k,k),corner(a,k,-k),corner(q,k,-k),corner(q,k,k),F::Copper);
                if(!b.broad())for(float l:{-1.f,1.f})
                    truss(corner(a,k,l),corner(q,k,l),.138f,.172f,F::Zinc);
            }
            a=q;
        }
        b.clad(foot+Y*8.921f,{1.394f,.393f,.971f},F::Warm);
        b.tube({0,top+18.618f,back},{0,top+23.81f,back},.182f,Kind::Pipe,Steam);
        b.clad({0,top+22.881f,back},{1.071f,.581f,1.173f},F::Opal);
    }
    void make(){
        b.ch.name="Bell Court";
        b.ch.hub={0,street,0};
        foundation();forecourt();foundry();climbs();ribs();houses();belfry();weighHouse();
    }
};

// The foundry sends its waste heat to the roof gardens. The public
// way shares the two pipe trusses. A narrow inspection tread continues
// around the open expansion joint, even at the steepest garden height.
struct SteamWalk : Houses {
    static constexpr float west=25.983f,east=80.f-west,breakAt=2.193f;
    static constexpr float near=16.286f,far=21.667f,tread=19.935f;
    void make(){
        auto id=b.ch.id;
        bool fromClock=id==BellCourt::first;
        if(!fromClock&&id!=Stillhouse::first)return;
        Borough lot(Stillhouse::first,b.seed);
        float low=BellCourt::walk(2),high=Stillhouse(lot).roof+.074f,level=(low+high)*.5f;
        float x0=fromClock?0.f:80.f;
        float u=(fromClock?west:east)-x0;
        float end=40-x0,k=fromClock?1.f:-1.f;
        float run=std::max(5.473f,.923f*(high-low));
        float join=end-k*(40-west-run),lip=end-k*breakAt;
        float start=fromClock?low:high,mid=(near+far)*.5f;
        auto slope=[&](V a,V d,float w,float h,F coat){
            Basis frame=Basis::along(d-a);
            b.clad((a+d)*.5f-frame.y*h,{w,h,len(a-d)},coat,frame);
        };
        // End the ramp before the wall cap. Running the slope through
        // the cap leaves a vertical step in the middle of the approach.
        if(!fromClock)slab(-west,-Stillhouse::finish,near,far,high,.346f,F::Zinc);
        slope({u,start,mid},{join,level,mid},far-near,.449f,F::Shale);
        slab(std::min(join,lip),std::max(join,lip),near,far,level,.713f,F::Wood);
        slab(std::min(lip,end),std::max(lip,end),tread,far,level,.591f,F::Zinc);
        if(fromClock)b.ch.shortcuts.push_back({{{end,level,(tread+near)*.5f},Basis::along(X)},
                                             tread-near,breakAt*2,0,Shortcut::Gap});
        if(close()){
            b.trim(Monument::SortingLip,{lip,level,(tread+near)*.5f},Basis::along(X*k),
                   .712f,{tread-near,k,0});
        }
        // Glazed covers meet in a raised ridge. Posts stand outside
        // the usable width so even the service path clears the shoulders.
        for(float side:{-1.f,1.f}){
            float z=side<0?near:far;
            V a={u,start,z},q={join,level,z},tail={end,level,z};
            float eave=4.214f;
            slope(a-Y*.672f,q-Y*.672f,.574f,.576f,F::Copper);
            slope(q-Y*.672f,tail-Y*.672f,.574f,.576f,F::Copper);
            b.tube(a-Y*1.916f,q-Y*1.916f,.527f,Kind::Pipe,Steam);
            b.tube(q-Y*1.916f,tail-Y*1.916f,.527f,Kind::Pipe,Steam);
            V ridge1={u,start+5.467f,mid},ridge2={join,level+5.467f,mid},ridge3={end,level+5.467f,mid};
            a.y+=eave;q.y+=eave;tail.y+=eave;
            auto glass=[&](V p,V d,V v,V w){
                if(k*side<0)quad(p,d,v,w,F::Skylight);
                else quad(w,v,d,p,F::Skylight);
            };
            glass(a,q,ridge2,ridge1);
            glass(q,tail,ridge3,ridge2);
            if(b.level>2)continue;
            truss(a,q,.231f,.268f,F::Zinc);
            truss(q,tail,.231f,.268f,F::Zinc);
            for(float t:{.136f,.524f,.972f}){
                V post=lerp(a,q,t);
                b.clad(post-Y*(eave+2.423f),{.214f,eave+2.483f,.266f},F::Copper);
                truss(post,lerp(ridge1,ridge2,t),.227f,.226f,F::Copper);
                if(close())b.clad(post-Y*.687f,{.139f,.464f,.271f},F::Opal);
            }
            if(close()){
                V off=-Y*eave-Z*(side*.097f);
                b.railing(a+off+X*(k*.286f),q+off,.845f);
                b.railing(q+off,tail+off-X*(k*.104f),.845f);
            }
        }
    }
};
} // namespace gs
