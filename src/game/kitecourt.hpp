#pragma once
#include "tenements.hpp"
namespace gs {

// Kite makers buy offcuts from the silk mill. Tram parcels arrive on the
// street below, finished work goes out at the air shaft three floors up.
struct KiteCourt:Houses {
    static constexpr float ground=Borough::street,floor=5.3f,roof=31.82f;
    static constexpr float rise=(roof-floor)/3.f,first=floor+rise,second=first+rise;
    void footbridge(){
        // A quiet shortcut across the cooling pipes from the bath roof.
        b.sweep({10.26f,0,-1.03f},{11.87f,0,-1.03f},{14.05f,.4f,-1.03f},
            {15.86f,.4f,-1.03f},2.371f,.413f,Side,0,6);
        V a={29.1f,.4f,-2.414f},z={62.02f,floor,-7.87f};
        b.sweep(a,a+X*14.71f,z-X*12.42f,z,4.082f,.637f,Laundry,0,b.broad()?8:24);
        // Tied ribs spring from the two buildings without a post in
        // either track. The suspension rod between them is grippable.
        auto& path=b.ch.roads.back();
        int n=int(path.points.size())-1;
        for(float k:{-1.f,1.f}){
            V prev{};
            for(int j=0;j<=8;j++){
                auto seat=path.points[j*n/8];
                V curb=seat.point(k*1.884f,0);
                V rib=curb+Y*(5.82f*sinf(pi*j/8.f)-1.26f);
                if(j)truss(prev,rib,.418f,.407f,F::Copper);
                if(j>0&&j<8)b.tube(curb-Y*.45f,rib,.084f,Kind::Pipe,Steam);
                if(j<8&&close()&&j!=5)b.railing(curb,path.points[(j+1)*n/8].point(k*1.884f,0),.889f);
                prev=rib;
            }
        }
        auto mid=path.points[n/2];
        b.tube(mid.point(-1.886f,4.512f),mid.point(1.886f,4.512f),.082f,Kind::Bar);
    }
    void market(){
        // This street passes under the court. Long inclined side streets
        // also join the work floor directly at opposing corners.
        slab(-30.9f,40,-40,40,ground,2.128f,F::Zinc);
        for(float side:{-1.f,1.f}){
            float w=side>0?12.69f:11.74f;
            V out=-Z*side;
            for(int part=0;part<3;part++){
                V at={-7.316f+part*11.964f,ground,side*w};
                b.clad(at-out*1.878f,{11.896f,floor-ground-1.16f,3.756f},F::Brick);
                if(close()){
                    stall(at,out,10.863f,4.743f,side>0?part+4:part+7,part+(side>0?1:3));
                    b.prop(Monument::Shutter,at+Y*5.186f,Basis::along(out),4.17f,{10.122f,0,0});
                    b.prop(Monument::Shutter,at+Y*10.759f,Basis::along(out),4.43f,{10.122f,0,0});
                }
                V cornice=at+out*1.437f;
                b.clad(cornice+Y*4.649f,{11.961f,.438f,3.278f},F::Copper);
                V post=at-X*5.002f+out*3.34f;
                b.clad(post,{.842f,20.133f,.834f},F::CastIron);
                b.clad(post,{1.454f,1.012f,1.472f},F::Warm);
                b.clad(post+Y*12.458f,{1.103f,3.821f,1.12f},F::Tile);
                truss(post+Y*15.14f,post+out*5.855f+Y*19.58f,1.241f,1.003f,F::Zinc);
                b.clad(post+Y*19.45f+out*3.228f,{1.523f,.71f,7.883f},F::Wood);
                if(close())b.prop(Monument::Lantern,post+out*.571f+Y*3.265f,{},1.254f);
            }
            for(int j=0;j<4;j++){
                float x=-16.83f+j*13.277f;
                house({x,ground,side*28.649f},out,13.072f,9.982f,b.rng.integer(3,6),
                      4.164f,2+j+(side>0?2:0),j==2?0:-1);
            }
        }
        V l={-25.471f,ground,-22.459f},r={11.112f,floor,-22.459f};
        flight(l,r,5.661f,-Z);
        slab(r.x,19.88f,-25.2895f,-17.f,floor,.87f,F::Fired);
        slab(-11.316f,r.x,-19.6285f,-17.f,floor-.046f,.806f,F::Zinc);
        V a={25.72f,ground,23.185f},e={-9.8f,floor,23.185f};
        flight(a,e,5.544f,Z);
        slab(-17.98f,e.x,17.6f,25.957f,floor,.91f,F::Zinc);
        slab(e.x,15.148f,17.6f,20.413f,floor-.046f,.814f,F::Brick);
        for(V p:{r,e}){
            V post=p+X*(p.z>0?-5.728f:6.369f);
            b.clad({post.x,ground,post.z},{1.951f,floor-ground-1.f,2.441f},F::Plaster);
            b.clad(post-Y*7.17f,{2.282f,2.118f,2.762f},F::Glazed);
        }
        for(float z:{-9.671f,10.916f}){
            b.clad({28.f,ground,z},{4.337f,floor-ground-1.155f,6.296f},F::Zinc);
            if(close())b.prop(Monument::Shutter,{25.8315f,ground,z},Basis::along(-X),4.728f,{5.85f,0,0});
            for(float x:{-12.f,5.f,28.f}){
                V p={x,ground-107.f,z};
                b.clad(p,{10.18f,104.884f,8.345f},F::Basalt);
            }
        }
        b.ch.halls.push_back({{7.f,ground+10.12f,0},{25.362f,10.168f,17.321f},{.882f,.707f,.61f},.84f});
    }
    void court(){
        // An open three-flight stair hugs the inside of an atrium. The
        // corner landings extend into the surrounding shops and verandas.
        slab(-17.98f,31.53f,-17.f,17.6f,floor,1.16f,F::Terrazzo);
        V west={-10,floor,-7.951f},east={10,first,-7.951f};
        V north={12.992f,first,-5.2f},south={12.992f,second,9.6f};
        V high={10,second,12.134f},last={-10,roof,12.134f};
        flight(west,east,5.502f,-Z);
        flight(north,south,5.421f,X);
        // The inner rail overlooks the trees. The top opens onto the post walk.
        flight(high,last,5.068f,-Z,1.417f);
        slab(10,16.118f,-10.702f,-5.2f,first,.758f,F::Plaster);
        slab(10,16.118f,9.6f,14.668f,second,.758f,F::Plaster);
        slab(-17.98f,-10,9.6f,14.668f,roof,.758f,F::Plaster);
        // The other side is wide enough to walk past a lift and cut
        // through from the mail exchange to the Lantern without a turn.
        slab(-17.98f,-12.049f,-10.702f,9.6f,roof,.72f,F::Fired);
        slab(-17.98f,10,-15.89f,-10.702f,first,.683f,F::Zinc);
        slab(10,20.768f,-15.89f,-10.702f,first,.683f,F::Zinc);
        slab(16.118f,20.768f,-10.702f,14.668f,second,.791f,F::Fired);
        slab(16.118f,20.768f,-10.702f,-5.2f,first,.713f,F::Zinc);
        slab(-17.98f,13.07f,14.668f,20.024f,roof,.838f,F::Warm);
        // Second floor wraps to the foot of the third flight.
        slab(10.f,20.768f,14.668f,19.463f,second,.764f,F::Fired);
        // Corner posts carry both balconies, outside the running line.
        for(float x:{-17.176f,-12.944f,16.862f,19.928f}){
            for(float z:{-11.758f,10.79f}){
                float y=x<0?roof:second;
                V p={x,floor,z};
                b.clad(p,{.83f,y-floor-.737f,.79f},F::CastIron);
                b.clad(p,{1.262f,1.715f,1.227f},F::Copper);
                b.clad(p+Y*(y-floor-3.332f),{1.124f,2.517f,1.071f},F::Plaster);
                if(close()){
                    V lamp=p+Z*(z>0?-.569f:.569f)+Y*3.118f;
                    b.prop(Monument::Lantern,lamp,{},1.433f);
                }
            }
        }
        for(float x:{-8.71f,1.187f,9.087f}){
            V p={x,floor,-13.671f};
            b.clad(p,{.721f,first-floor-.663f,.886f},F::Brick);
            b.clad(p+Y*5.731f,{1.018f,2.37f,1.228f},F::Warm);
            // Cross-brace to a high-level girder that carries the sail loft.
            V anchor={x,roof-.723f,16.11f};
            truss(anchor,anchor+X*3.552f+Z*3.698f-Y*5.173f,.632f,.694f,F::Wood);
        }
        b.clad({-.65f,roof-.914f,19.495f},{31.614f,.542f,.774f},F::Wood);
        if(close()){
            b.railing({-11.92f,roof,-10.327f},{-11.92f,roof,7.11f},.938f);
            b.railing({16.226f,second,-9.87f},{16.226f,second,7.22f},.924f);
            b.railing({-17.843f,first,-10.973f},{-11.114f,first,-10.973f},.958f);
        }
        // The foliage shades the workshop. A built-in bench at the rim
        // leaves a choice between going over the planter and going around.
        for(int k:{-1,1}){
            V p={k*5.773f,floor,4.09f};
            b.trough(p,4.356f,2.881f,.815f,{},0,.733f);
            b.tree(p+Y*.566f,10.79f+k*.497f,k>0);
            b.clad(p-Z*1.75f,{4.982f,.464f,.589f},F::Plank);
        }
        for(V p:{V{-14.14f,roof,-8.224f},V{-4.676f,first,-11.152f},V{4.283f,roof,19.387f}})
            b.trough(p,4.238f,.831f,.667f,{},3.267f,1.267f);
    }
    void workshops(){
        // A two storey deep lintel spans the stair up from the tram.
        slab(-17.98f,20.768f,-26.527f,-15.89f,first,1.348f,F::Wood);
        for(float x:{-17.45f,19.833f}){
            b.clad({x,ground,-26.824f},{1.323f,first-ground-1.066f,1.287f},F::CastIron);
            truss({x,first-8.544f,-26.824f},{x*.657f,first-1.624f,-26.319f},.985f,1.748f,F::Wood);
        }
        for(int j=0;j<3;j++){
            V p={-11.475f+j*12.812f,first,-15.89f};
            int stories=j==1?10:b.rng.integer(7,10);
            house(p,Z,12.448f,10.521f,stories,rise*.5f,3+j,j);
        }
        // The spinners' wing is a landmark from the other side of the shaft.
        for(int j=0;j<2;j++){
            V p={20.768f,floor,j?3.476f:-9.314f};
            house(p,-X,12.562f,10.601f,j?6:9,rise*.5f,j?6:2,3+j);
        }
        slab(-17.98f,13.817f,19.463f,28.136f,second,.799f,F::Brick);
        for(int j=0;j<3;j++){
            V p={-12.561f+j*10.401f,second,20.024f};
            house(p,-Z,10.087f,7.857f,j==2?4:j==1?10:b.rng.integer(7,11),rise*.5f,10-j);
        }
        for(float x:{-16.327f,-4.087f,10.523f}){
            V foot={x,ground,27.172f};
            b.clad(foot,{1.701f,second-ground-.787f,1.567f},F::Basalt);
            truss(foot+Y*(second-ground-9.69f),foot-Z*6.775f+Y*(second-ground-1.247f),1.154f,1.331f,F::Wood);
        }
        // Paired houses squeeze the tram entrance under the outgoing bridge.
        for(int j:{-1,1}){
            float z=j<0?-13.53f:11.543f;
            house({-27.363f,ground,z},X,12.218f,3.399f,j>0?6:4,4.149f,j<0?5:8,1,false);
        }
    }
    void sails(){
        // Wing frames are suspended by their spars. Three different scales
        // give away the depth of the light well from below or from its roof.
        V girder={0,52.034f,0};
        truss(girder-Z*17.632f,girder+Z*22.244f,1.368f,1.379f,F::Wood);
        for(int j:{-1,0,1}){
            float height=j==0?12.96f:j>0?6.88f:7.462f;
            V p={float(j)*5.496f,first+(j==0?12.277f:j<0?3.441f:25.916f),j==0?.23f:float(j)*3.657f};
            Basis f=Basis{}.turn(Y,-1.298f+.638f*j).turn(Z,.247f*j+.16f);
            V attach=p+f.y*height*.41f;
            V top=girder+Z*attach.z;
            b.tube(attach,top,.042f,Kind::Pipe,Branch);
            b.prop(Monument::Kite,p,f,height,{height*.857f,float(j+1),0});
            if(close())b.tube(p-f.x*height*.424f,p+f.x*height*.424f,.045f,Kind::Bar);
        }
    }
    void make(){
        b.ch.name="Kite Court";
        b.ch.hub={0,floor,0};
        // This is the receiving bridge at the top of the counterweight.
        V a={13.07f,roof,17.346f},z={40,roof,15.328f};
        b.sweep(a,a+X*9.217f,z-X*8.527f,z,5.356f,.865f,Side|Bay,0,b.broad()?6:18);
        for(float side:{-1.f,1.f}){
            V x=a+Z*2.322f*side,q=z+Z*2.322f*side;
            V low=(x+q)*.5f-Y*6.48f;
            truss(x-Y*.944f,low,.68f,.656f,F::Copper);
            truss(q-Y*.944f,low,.68f,.656f,F::Copper);
            b.tube(low,(x+q)*.5f-Y*.541f,.15f,Kind::Pipe);
            if(close())b.railing(x,q,.971f);
        }
        market();
        court();
        workshops();
        sails();
    }
};
} // namespace gs
