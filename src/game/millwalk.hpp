#pragma once
#include "millroof.hpp"
namespace gs {

// The old spinning shed and its extension share one outside fire stair.
// At the break between the two roofs the fitters can cross behind the
// rain hoppers, or take the high line to inspect the glazing.
struct MillWalk:Stonework {
    static constexpr float inner=-36.799f,outer=-39.735f,width=2.613f;
    static constexpr float ridge=86.83f,loft=Loom::loft;
    static constexpr float west=outer-width*.5f,east=inner+width*.5f;
    static constexpr V car={-37.549f,Loom::street,18.95f};
    bool back()const{return b.ch.id==CZ+CZ;}
    bool close()const{return !b.broad();}
    bool build=false;
    V offset{};
    std::vector<V>& line=b.ch.entrance.up;
    void point(V p){
        p+=offset;
        if(line.empty()||len2(p-line.back())>.0001f)line.push_back(p);
    }
    void guard(V a,V c,float h=1.053f){
        if(build&&close()&&len2(a-c)>.48f)b.railing(a,c,h);
    }
    void bracket(V edge,float length=2.816f){
        if(!build||b.level>=3)return;
        V root={Loom::west+.112f,edge.y-.869f,edge.z};
        V toe=edge+V{.176f,-.869f,0};
        b.bar(root,toe,.254f,.407f,Kind::Girder,Steam);
        b.bar(root-Y*length,toe,.236f,.239f,Kind::Girder,Spine);
        if(close())b.unit(root-Y*(length+.231f),{.516f,length+.537f,.608f},Kind::Girder,Bay);
    }
    // A long diagonal is broken into independent flights with a level
    // rest between them. Both stringers finish on the landing beam.
    void run(float x,float a,float floor,float d,float high,int flights,float rest,bool mark=true){
        float sign=d>a?1.f:-1.f;
        float length=(fabsf(d-a)-rest*(flights-1))/flights;
        for(int i=0;i<flights;i++){
            float start=a+sign*i*(length+rest);
            V p{x,lerp(floor,high,float(i)/flights),start};
            V q{x,lerp(floor,high,float(i+1)/flights),start+sign*length};
            if(mark){point(p);point(q);}
            if(!build)continue;
            flight(p,q,width,-X);
            guard(p+X*(width*.5f-.141f),q+X*(width*.5f-.141f),.947f);
            if(i+1<flights){
                float end=q.z+rest*sign;
                slab(x-width*.5f,x+width*.5f,std::min(q.z,end),std::max(q.z,end),q.y,.676f,F::Glazed);
                for(float k:{-1.f,1.f}){
                    V side=q+X*(k*(width*.5f-.157f));
                    guard(side+Z*(sign*.209f),side+Z*(sign*(rest-.216f)));
                }
                bracket(q-X*(width*.5f)+Z*(sign*rest*.57f));
            }
        }
    }
    void turn(float x,float z,float y,float extent){
        float s=extent>0?1.f:-1.f;
        float end=z+extent;
        float next=x==outer?inner:outer;
        float center=z+extent*.532f;
        point({x,y,center});point({next,y,center});point({next,y,z});
        if(!build)return;
        slab(west,east,std::min(z,end),std::max(z,end),y,.733f,F::Copper);
        float rail=end-.152f*s;
        guard({west+.126f,y,rail},{east-.135f,y,rail});
        for(float a:{west+.10f,east-.102f})guard({a,y,z+.138f*s},{a,y,end-.34f*s});
        bracket({west,y,z+extent*.233f});
        bracket({west,y,end-.727f*s});
    }
    void lower(){
        build=!back();offset=back()?-Z*80.f:zero;
        point({inner,Loom::street,-10.272f});
        run(inner,-7.697f,Loom::street,6.683f,-7.415f,1,0);
        constexpr float first=11.238f,far=30.751f;
        if(build){
            slab(west,east,6.683f,first+.012f,-7.415f,.673f,F::Copper);
            guard({west+.125f,-7.415f,6.841f},{west+.125f,-7.415f,first-.18f});
            guard({east-.157f,-7.415f,6.841f},{east-.157f,-7.415f,first-.18f});
            guard({west+.309f,-7.415f,6.827f},{-38.32f,-7.415f,6.827f});
            guard({east-.367f,-7.415f,first-.155f},{-38.175f,-7.415f,first-.155f});
            bracket({west,-7.415f,7.946f},1.865f);
            bracket({west,-7.415f,10.701f},1.681f);
        }
        point({inner,-7.415f,8.922f});
        point({outer,-7.415f,8.922f});
        run(outer,first,-7.415f,far,Loom::market,2,2.361f);
        turn(outer,far,Loom::market,4.72f);
        run(inner,far,Loom::market,-25.14f,loft,4,2.698f);
        if(build){
            slab(west,Loom::west,-29.416f,-25.14f,loft,.712f,F::Copper);
            guard({west+.129f,loft,-29.275f},{Loom::west-.178f,loft,-29.275f});
            guard({west+.139f,loft,-29.01f},{west+.139f,loft,-25.315f});
            for(float z:{-28.553f,-25.571f})bracket({west,loft,z});
        }
        point({inner,loft,-27.12f});point({outer,loft,-27.12f});
        point({outer,loft,-25.14f});
        point({outer,loft,5.94f});
        point({outer,loft,14.372f});point({inner,loft,14.372f});
        point({inner,loft,30.133f});point({outer,loft,30.133f});
        point({outer,loft,40});
        // Walk round the end of the first counter into the pattern room.
        float z=offset.z;
        b.ch.entrance.branches.push_back({
            {inner,loft,z-27.12f},{-27.023f,loft,z-27.12f},
            {-27.023f,loft,z-24.279f},{-25.921f,loft,z-22.396f},
            {-23.614f,loft,z-21.764f},{7.819f,loft,z-21.764f}});
    }
    void upper(){
        build=back();offset=back()?zero:Z*80.f;
        point({outer,loft,-40});
        constexpr float rise=9.86f,end=-34.722f,top=12.958f;
        point({outer,loft,-9.942f});point({outer,loft,rise});
        if(build){
            slab(west,east,rise,14.433f,loft,.732f,F::Copper);
            guard({west+.127f,loft,14.274f},{east-.13f,loft,14.274f});
            for(float x:{west+.143f,east-.153f})guard({x,loft,rise+.217f},{x,loft,14.036f});
            bracket({west,loft,10.32f});bracket({west,loft,13.68f});
        }
        point({outer,loft,12.01f});point({inner,loft,12.01f});
        run(inner,rise,loft,end,55.65f,3,2.688f);
        turn(inner,end,55.65f,-4.81f);
        run(outer,end,55.65f,top,ridge,3,2.051f);
        point({outer,ridge,14.33f});point({inner,ridge,14.33f});
        if(build){
            slab(west,east,top-.001f,17.094f,ridge,.684f,F::Copper);
            guard({west+.106f,ridge,top+.245f},{west+.106f,ridge,16.862f});
            guard({west+.324f,ridge,16.909f},{-39.874f,ridge,16.909f});
            for(float z:{13.442f,15.707f})bracket({west,ridge,z});
        }
        b.ch.entrance.cage=int(line.size())-1;
        point({inner,ridge,top});point({inner,ridge,spur});point({inner,ridge,nearEnd});
        point({inner,ridge,-35.483f});point({inner,ridge,-40.f});
        build=!back();offset=back()?-Z*80.f:zero;
        point({inner,ridge,40.f});point({inner,ridge,13.f});
        point({inner,ridge,-5.f});point({inner,ridge,-26.f});
    }
    void decks(){
        build=true;
        float a=back()?-40.f:-25.14f,c=back()?9.86f:40.f;
        slab(west,outer+width*.5f,a,c,loft,.673f,F::Plank);
        // Clear the last few metres of headroom below each stair by
        // hanging the long walk on the outside of the inner stringer.
        float edge=outer+width*.5f-.138f;
        guard({west+.123f,loft,a+.148f},{west+.123f,loft,c-.172f});
        guard({edge,loft,a+.165f},{edge,loft,back()?-12.57f:9.12f});
        guard({edge,loft,back()?-7.338f:35.862f},{edge,loft,c-.184f});
        float start=back()?-36.41f:-12.711f;
        float stop=back()?2.69f:39.98f;
        for(float z=start;z<stop;z+=6.36f)
            if(!back()||z< -19.f||z> -8.f)bracket({west,loft,z},2.192f);
        float bottom=back()?-40.f:-29.281f,top=back()?12.958f:40.f;
        slab(inner-width*.5f,east,bottom,back()?top-.001f:top,ridge,.697f,F::StoneCap);
        guard({inner-width*.5f+.146f,ridge,bottom+.13f},{inner-width*.5f+.146f,ridge,top-.187f});
        if(!back())guard({inner-width*.5f+.327f,ridge,bottom+.155f},{east-.192f,ridge,bottom+.155f});
        for(float z=bottom+2.527f;z<top-.438f;z+=6.71f)
            bracket({inner-width*.5f,ridge,z},2.367f);
    }
    // A fitter coming out of the cage can reach both head frames. There
    // are two ways up the long sawtooth. The eastern stair runs back along
    // its steeper face to reach the cap above the gable.
    static constexpr float spur=4.064f,nearEnd=-24.312f,farEnd=13.f;
    static constexpr float wing=1.589f,lip=-31.539f;
    static constexpr float crest=110.46f,cap=105.337f,gantry=11.738f;
    void crossing(bool high,float z){
        const float x=high?4.22f:-8.1f,y=high?crest:100.05f;
        const float edge=x-wing;
        const float start=z-wing,stop=z+wing;
        const float shift=80.f*float(int(high)-int(back()));
        auto& branch=b.ch.entrance.branches.emplace_back();
        branch.push_back({inner,ridge,z+shift});
        auto add=[&](V p){branch.push_back(p+Z*shift);};
        V a{lip,ridge,z},c{edge,y,z};
        add(a);add(c);add({x,y,z});
        bool turn=high&&z==nearEnd;
        if(turn){
            add({gantry,y,z});
            add({gantry,y,start});
            add({gantry,cap,-35.556f});
            add({gantry,cap,-38.436f});
        }else add({x,y,high?26.13f:-25.5f});
        if(back()!=high)return;
        slab(east,lip+.012f,start,stop,ridge,.703f,F::Copper);
        flight(a,c,2*wing,Z);
        guard(a-Z*1.447f,c-Z*1.447f);
        for(float w:{start+.143f,stop-.143f})guard({east+.194f,ridge,w},{lip-.194f,ridge,w});
        if(!turn)return;
        const float right=gantry+wing;
        slab(x+wing,right,start,stop,crest,.714f,F::Wood);
        guard({x+wing+.138f,crest,stop-.128f},{right-.142f,crest,stop-.128f});
        guard({x+wing+.155f,crest,start+.174f},{gantry-wing-.179f,crest,start+.174f});
        guard({right-.142f,crest,start+.179f},{right-.142f,crest,stop-.304f});
        V p{gantry,cap,-35.556f},q{gantry,crest,start};
        flight(p,q,2*wing,X);
        guard(p-X*1.447f,q-X*1.447f);
        slab(gantry-wing,right,-39.865f,p.z+.012f,cap,.719f,F::Copper);
        for(float w:{gantry-wing+.144f,right-.144f})
            guard({w,cap,-39.541f},{w,cap,p.z-.158f});
        guard({gantry-wing+.152f,cap,-39.736f},{right-.152f,cap,-39.736f});
        for(float w:{-39.167f,-35.968f,-32.54f,-29.013f,-25.441f,-23.388f}){
            float h=lerp(cap,crest,sat((w-p.z)/(q.z-p.z)));
            V tip{gantry+1.17f,h-.942f,w};
            b.bar(tip,{7.663f,h-1.44f,w},.422f,.582f,Kind::Girder,Bay);
            b.bar(tip,{9.886f,101.18f,w},.248f,.342f,Kind::Girder,Steam);
        }
    }
    void crowns(){
        float x=back()?4.22f:-8.1f,y=back()?crest:100.05f;
        float a=back()?-39.826f:-29.161f,d=back()?29.513f:39.441f;
        slab(x-wing,x+wing,a,d,y,.691f,F::Glazed);
        for(float edge:{x-wing+.138f,x+wing-.144f}){
            for(float z:{a+.142f,d-.142f})
                if(edge<x)guard({edge,y,z},{x+wing-.132f,y,z});
            float low=a+.367f;
            for(float z:back()?std::array{nearEnd,spur}:std::array{farEnd,d+10.f}){
                if(z>d||(edge>x&&z!=nearEnd))continue;
                guard({edge,y,low},{edge,y,z-wing-.137f});
                low=z+wing+.137f;
            }
            guard({edge,y,low},{edge,y,d-.353f});
        }
        float lo=back()?-39.86f:-29.09f;
        for(float z:back()?std::array{nearEnd,spur}:std::array{farEnd,41.f}){
            if(z>40.f)continue;
            guard({east-.128f,ridge,lo},{east-.128f,ridge,z-wing-.138f});
            lo=z+wing+.138f;
        }
        guard({east-.128f,ridge,lo},{east-.128f,ridge,back()?16.889f:39.818f});
        crossing(true,spur);crossing(true,nearEnd);crossing(false,farEnd);
        float shift=back()?0.f:80.f;
        b.ch.entrance.branches.push_back({{4.22f,crest,nearEnd+shift},{4.22f,crest,spur+shift}});
    }
    void sign(V p,V axis,float w,MillLabel name){
        if(b.level>=3)return;
        auto f=Basis::along(axis);
        float h=w*.279f;
        b.box(p,{w,h,.117f},Kind::Cladding,unsigned(F::Onyx),f);
        b.trim(Monument::ServicePlate,p+axis*.059f,f,h,{w,float(name),0});
    }
    void windingRoom(){
        // The outer lane runs through the packing bench. Take a running
        // hand plant or go through the glazed room behind the board.
        constexpr float a=9.282f,d=35.684f,table=22.671f;
        constexpr float side=outer+width*.5f,top=loft+4.159f;
        slab(side,east,a,d,loft,.673f,F::Plank);
        for(float z:{a+.165f,d-.174f})
            guard({side+.145f,loft,z},{east-.287f,loft,z});
        guard({east-.146f,loft,a+.346f},{east-.146f,loft,d-.35f});
        V counter{outer,loft,table};
        b.unit(counter,{2.39f,.993f,1.074f},Kind::Vault,Station);
        b.ch.shortcuts.push_back({{counter,{}},2.39f,1.074f,.993f,Shortcut::Counter});
        constexpr int count=6;
        for(int j=0;j<=count;j++){
            float z=lerp(a,d,float(j)/count);
            for(float x:{west+.023f,east-.011f})
                b.unit({x,loft-.831f,z},{.184f,top-loft+1.07f,.217f},Kind::Girder,Bay);
            b.bar({west-.35f,top,z},{Loom::west,top,z},.237f,.344f,Kind::Girder,Steam);
            if(j==count)continue;
            float q=lerp(a,d,float(j+1)/count);
            slab(west-.17f,east+.218f,z+.084f,q-.084f,top+.231f,.151f,j%2?F::Zinc:F::Skylight);
            if(!close())continue;
            if(j%3==1)b.box({outer,top-.113f,z+.437f},{1.771f,.144f,.178f},Kind::Lamp,Shelter|Branch);
            for(float k:{-1.f,1.f}){
                float x=k<0?west+.012f:east+.052f;
                V p{x,loft+.911f,z+.104f},q0{x,top-.178f,q-.117f};
                if(j==0||j==count-1||k>0){
                    b.bar(p,q0,.119f,.147f,Kind::Girder,Spine,X);
                    b.bar({x,p.y,q0.z},{x,q0.y,p.z},.101f,.135f,Kind::Girder,Steam,X);
                }else{
                    b.clad({x,loft+2.572f,(z+q)*.5f},{.116f,1.456f,q-z-.167f},j==2?F::OchreCanvas:F::RedCanvas);
                    b.tube({x,top-.122f,z},{x,top-.122f,q},.096f,Kind::Bar,Bay);
                }
            }
        }
        sign({outer,top-.579f,a},-Z,3.104f,MillLabel::Packing);
        sign({outer,top-.579f,d},Z,3.104f,MillLabel::Packing);
        if(close()){
            b.tube({inner+.642f,top-.241f,a},{inner+.642f,top-.241f,d},.186f,Kind::Pipe,Steam);
            for(float z:{a,d})for(float k:{-1.f,1.f})
                b.bar({outer+k*1.052f,top-.03f,z},{outer+k*1.052f,top-.44f,z},.091f,.083f,Kind::Bar);
        }
    }
    void screen(){
        // A short return below the loft serves the governor. The door
        // in the guard is opposite the winding passage on the towpath.
        constexpr float valve=18.43f,mid=25.03f;
        float shift=back()?0.f:80.f;
        auto& branch=b.ch.entrance.branches.emplace_back();
        branch.push_back({outer,loft,shift-9.942f});
        for(V p:{V{inner,loft,-9.942f},V{inner,loft,-12.382f},V{inner,mid,-22.139f},
                 V{inner,mid,-24.311f},V{inner,valve,-34.062f},V{inner,valve,-36.917f}})
            branch.push_back(p+Z*shift);
        if(!back())return;
        slab(outer+width*.5f,east,-12.382f,-7.551f,loft,.694f,F::Plank);
        guard({east-.146f,loft,-12.241f},{east-.146f,loft,-7.714f});
        guard({east-.311f,loft,-7.723f},{outer+width*.5f+.175f,loft,-7.723f});
        run(inner,-34.062f,valve,-24.311f,mid,1,0,false);
        run(inner,-22.139f,mid,-12.382f,loft,1,0,false);
        slab(inner-width*.5f,east,-24.311f,-22.139f,mid,.644f,F::Wood);
        slab(inner-width*.5f,east,-39.278f,-34.062f,valve,.721f,F::Plank);
        for(float x:{inner-width*.5f+.127f,east-.166f})
            guard({x,mid,-24.119f},{x,mid,-22.312f});
        guard({inner-width*.5f+.139f,valve,-39.094f},{inner-width*.5f+.139f,valve,-34.239f});
        guard({inner-width*.5f+.334f,valve,-39.096f},{east-.165f,valve,-39.096f});
        for(float z:{-38.716f,-34.633f,-23.117f})
            bracket({inner-width*.5f,z>-30.f?mid:valve,z},2.683f);
        if(b.level<2){
            auto face=Basis::along(-X);
            V foot{-34.951f,valve,-36.125f};
            b.prop(Monument::Pinion,foot,face,5.751f,{6.372f,1,0});
            b.panel(foot,face,6.38f,5.751f,.713f);
            b.box(foot+V{-.551f,5.893f,0},{1.659f,.228f,6.511f},Kind::Girder,Steam);
            b.box(foot+V{-1.287f,5.673f,.193f},{.163f,.137f,3.183f},Kind::Lamp,Shelter|Branch|Reverse);
        }
    }
    void wayboards(){
        if(b.level>1)return;
        if(!back()){
            sign({Loom::west-.103f,loft+3.483f,-27.281f},-X,3.494f,MillLabel::Pattern);
            sign({-34.031f,Loom::street+2.647f,-7.879f},-X,3.554f,MillLabel::Stairs);
            V column{-33.897f,Loom::street+2.641f,-7.92f};
            b.unit(column-Y*2.576f,{.22f,3.185f,.162f},Kind::Girder,Steam);
        }else{
            for(float y:{Loom::street,ridge}){
                b.bar({-39.739f,y+3.817f,16.593f},{-35.191f,y+3.817f,16.593f},.32f,.257f,Kind::Girder,Steam);
                for(float x:{-39.649f,-35.298f}){
                    b.unit({x,y,16.593f},{.157f,3.798f,.174f},Kind::Girder,Bay);
                    b.bar({x,y+3.395f,16.593f},{x,y+3.328f,18.95f},.139f,.172f,Kind::Girder,Steam);
                }
                sign({-37.504f,y+3.188f,16.524f},-Z,3.766f,y<0?MillLabel::Rise:MillLabel::Dock);
                b.box({-37.328f,y+3.798f,16.261f},{2.351f,.124f,.115f},Kind::Lamp,Shelter|Branch);
            }
            b.unit({-34.047f,Loom::eaves-.822f,.75f},{.225f,5.829f,.317f},Kind::Girder,Steam);
            b.bar({-34.122f,ridge-.475f,.75f},{east-.014f,ridge-.428f,.75f},.217f,.313f,Kind::Girder,Bay);
            sign({-34.197f,ridge+1.858f,.75f},-X,2.973f,MillLabel::Air);
        }
    }
    void make(){
        MillRoof{{b}}.make();
        lower();upper();decks();crowns();screen();
        if(!back())windingRoom();
        wayboards();
    }
};
} // namespace gs
