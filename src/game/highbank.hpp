#pragma once
#include "urban.hpp"
#include "riverward.hpp"

namespace gs {

// A long work floor and the houses cut into its retaining wall. Coordinates
// here follow the straight reach. X grows towards the water and Z leads
// downhill. The same rooms can face either side of the larger fold.
struct Highbank {
    using F=Finish;
    using R=Ropewalk;
    Borough& b;
    R lot;
    float x,y,half;
    bool near,close;
    static constexpr float base=R::base,side=R::halfWidth;
    Highbank(Borough& town,R a):b(town),lot(a),x(a.localX()),y(a.hall),half(a.half),
        near(!town.broad()),close(!town.level){}
    V p(float u,float rise,float z)const{return {x+u,rise,z};}
    V at(V v)const{return v+X*x;}
    void box(V a,V c,F f){
        b.clad(p((a.x+c.x)*.5f,a.y,(a.z+c.z)*.5f),c-a,f);
    }
    void slab(float a,float d,float left,float right,float top,float thick,F f){
        box({a,top-thick,left},{d,top,right},f);
    }
    void spar(V a,V c,float width,float deep,F f){
        b.bar(at(a),at(c),width,deep,Kind::Cladding,unsigned(f));
    }
    void pipe(V a,V c,float radius,unsigned coat=Steam){
        b.tube(at(a),at(c),radius,Kind::Pipe,coat);
    }
    void post(float u,float z,float foot,float top,float w,F f){
        slab(u-.5f*w,u+.5f*w,z-.51f*w,z+.51f*w,top,top-foot,f);
    }
    void guard(V a,V c,float h=.986f){
        if(near)b.railing(at(a),at(c),h);
        else b.bar(at(a)+Y*h,at(c)+Y*h,.114f,.137f,Kind::Rail);
    }
    void detail(Monument art,V pos,V dir,float h,V dims={}){
        b.prop(art,at(pos),Basis::along(dir),h,dims);
    }
    void border(V pos,float w,V dir,float trail){
        if(near)b.trough(at(pos),w,.537f,.51f,Basis::along(dir),trail,.627f);
    }

    // A high, narrow hoist leaves the middle of the gantry open.
    // Two loading benches below double as a way back after a miss.
    void derrick(){
        float limit=lot.hole;
        float a=lot.cut-limit,d=lot.cut+limit;
        bool cloth=lot.use==R::Drying;
        float u=-1.711f;
        float dock=base+2.913f;
        float upper=y+.024f;
        Rng tempo{lot.key+101};
        if(b.level<3)b.ch.bales.push_back({p(u,dock,lot.cut),upper-dock,
            tempo.range(0,14),(u32(lot.key)&0xffffff00u)|52u,cloth});
        // Keep the lifting run above head height even at the low stop.
        // The return side is open at ground level all the way along.
        for(float k:{-1.f,1.f}){
            float z=lot.cut+k*(limit+.47f);
            float w=upper+5.883f;
            slab(-side-.175f,side+.175f,z-.202f,z+.202f,w,.392f,cloth?F::Wood:F::Zinc);
            for(float s:{-1.f,1.f}){
                float x=s*(side-.218f);
                if(near)spar({x,y+4.226f,z},{s*1.042f,w-.245f,z},.176f,.197f,F::CastIron);
            }
            // The two sheaves are clear of both the jump and the heads
            // of riders on the outer edge of the load.
            float end=lot.cut+k*.836f;
            for(float s:{-1.f,1.f}){
                float x=u+s*.784f;
                post(x,end,y+5.291f,y+6.222f,.172f,F::Copper);
            }
            pipe({u-.918f,upper+5.527f,end},{u+.918f,upper+5.527f,end},.095f,Bay);
            if(!cloth)post(0,z,w-.218f,upper+6.627f,.237f,F::Shale);
        }
        for(float s:{-1.f,1.f}){
            float edge=(side-.173f)*s;
            slab(edge-.133f,edge+.133f,a-.72f,d+.72f,y+6.067f,.344f,cloth?F::Fired:F::Shale);
            slab(u+.784f*s-.094f,u+.784f*s+.094f,a-.564f,d+.564f,y+6.362f,.442f,F::CastIron);
        }
        if(cloth){
            // A green and ochre canvas fly sits on the timber pair.
            for(float s:{-1.f,1.f}){
                V ridge{0,y+7.495f,lot.cut},eave{s*3.074f,y+6.309f,lot.cut};
                spar(ridge,eave,limit*2+2.15f,.182f,s>0?F::OchreCanvas:F::GreenCanvas);
                for(float k:{-1.f,1.f}){
                    V f=Z*(k*(limit+.443f))-Y*.182f;
                    spar(ridge+f,eave+f,.217f,.318f,F::Wood);
                }
            }
            pipe({0,y+7.482f,a-1.141f},{0,y+7.482f,d+1.141f},.149f,Bay);
        }else{
            // A long cantilever and a diagonal tie pick out the dry slip
            // against the pale curve of the tank.
            slab(-.371f,.371f,a-2.486f,d+2.486f,y+6.862f,.618f,F::Fired);
            for(float s:{-1.f,1.f}){
                float z=lot.cut+s*(limit+.47f);
                for(float k:{-1.f,1.f})
                    spar({k*2.221f,y+5.973f,z},{0,y+6.719f,z},.239f,.198f,F::Shale);
                if(near)pipe({0,y+6.994f,z},{0,y+6.994f,z+.51f*s},.323f,Bay);
            }
        }
        float z=lot.cut;
        slab(-3.763f,-2.586f,z-1.614f,z+1.614f,dock,.375f,cloth?F::Glazed:F::Brick);
        for(float k:{-1.f,1.f}){
            post(-3.253f,z+k*1.296f,base-.314f,dock-.227f,.31f,F::CastIron);
            if(z*k<=0){
                V foot{-3.177f,base-.087f,z+k*7.286f},stop{-3.177f,dock,z+k*1.614f};
                b.steps(at(foot),at(stop),1.154f);
                if(near){
                    V offset=-X*.463f;
                    spar(foot+offset-Y*.069f,stop+offset-Y*.442f,.138f,.327f,F::CastIron);
                    guard(foot+offset,stop+offset,.826f);
                }
                continue;
            }
            float h=base;
            for(int j=0;j<3;j++){
                float front=1.61f+(2-j)*1.234f;
                float l=z+k*front,r=l+k*1.219f;
                h+=.719f;
                slab(-3.641f,-2.584f,std::min(l,r),std::max(l,r),h,h-base+.064f,
                     j==1?F::Zinc:F::Wood);
            }
        }
    }

    // The ends of the walk are level for the width of the transverse
    // footways. Between these seats the grade follows the two addresses.
    void slopes(){
        F floor=lot.use==R::Laundry?F::Terrazzo:lot.use==R::Reel?F::Zinc:F::Plank;
        for(float k:{-1.f,1.f}){
            float rise=k>0?lot.low:lot.high;
            float tail=half-R::landing;
            slab(-side,side,std::min(k*tail,k*half),std::max(k*tail,k*half),rise,.613f,floor);
            V a{0,y,R::pad*k},c{0,rise,tail*k};
            auto frame=Basis::along(c-a);
            b.clad(at((a+c)*.5f)-frame.y*.489f,{side*2,.489f,len(c-a)},floor,frame);
            int bays=std::max(2,int(ceilf((tail-R::pad)/10.82f)));
            for(int j=0;j<=bays;j++){
                float z=lerp(R::pad-1.31f,half-2.54f,j/float(bays))*k;
                float h=lot.level(z);
                if(h<base+1.82f)continue;
                slab(-side+.117f,side-.117f,z-.284f,z+.284f,h-.431f,.482f,F::Shale);
                for(float s:{-1.f,1.f}){
                    float u=s*1.977f;
                    post(u,z,base-.316f,h-.651f,.424f,F::CastIron);
                    if(near&&h>base+3.39f){
                        spar({u,h-2.04f,z},{u,h-.72f,z-1.381f*k},.187f,.224f,F::Shale);
                        post(u,z,base-.21f,base+.434f,.664f,F::StoneCap);
                    }
                }
            }
            for(float s:{-1.f,1.f}){
                V trim=X*(s*(side-.213f));
                spar(a+trim-frame.y*.537f,c+trim-frame.y*.537f,.315f,.426f,F::CastIron);
                if(!near)continue;
                V edge=X*(s*(side-.142f));
                if((lot.pattern==0&&s>0)||s<0||rise<base+1.53f)
                    guard(a+edge,c+edge,.921f);
                else{
                    // A broad stone cap can be taken as a balance line.
                    spar(a+edge+frame.y*.09f,c+edge+frame.y*.09f,.271f,.209f,F::Copper);
                }
            }
        }
        if(lot.opening==R::Well){
            float a=lot.cut-lot.hole,d=lot.cut+lot.hole;
            slab(-side,side,-R::pad,a,y,.512f,floor);
            slab(-side,side,d,R::pad,y,.512f,floor);
            // A hoist well cuts through the work floor. Its yellow jambs
            // stand outside the clear run and carry the overhead crab.
            for(float s:{-1.f,1.f}){
                float z=lot.cut+s*lot.hole;
                // From a low eye the planks line up across the void.
                // Match the painted sill to marks on the upright posts.
                float sill=z+s*.278f;
                slab(-side-.083f,side+.083f,sill-.278f,sill+.278f,y+.024f,.287f,F::CastIron);
                detail(Monument::HoistLip,{0,y+.024f,sill},Z*s,.556f,{2*side,0,0});
                for(float hand:{-1.f,1.f}){
                    float u=hand*(side-.218f);
                    post(u,z+s*.47f,base-.273f,y+5.765f,.346f,F::CastIron);
                    if(near){
                        post(u,z+s*.47f,y-.346f,y+1.38f,.437f,F::OchreCanvas);
                        for(int j=0;j<3;j++){
                            float h=y+.203f+j*.449f;
                            post(u,z+s*.47f,h,h+.192f,.461f,F::Onyx);
                        }
                        post(u,z+s*.47f,y+1.39f,y+1.57f,.423f,F::Stucco);
                    }
                }
            }
            derrick();
        }else slab(-side,side,-R::pad,R::pad,y,.512f,floor);

        for(float s:{-1.f,1.f}){
            float z=s*8.72f;
            slab(-side+.119f,side-.119f,z-.278f,z+.278f,y-.439f,.431f,F::Shale);
            for(float hand:{-1.f,1.f})post(hand*2.071f,z,base-.241f,y-.653f,.363f,F::Fired);
        }
        if(lot.opening==R::Beam||lot.opening==R::Bench){
            bool low=lot.opening==R::Beam;
            float z=lot.cut;
            float h=low?1.286f:lot.use==R::Laundry?.893f:.983f;
            if(low){
                b.unit(p(0,y+h,z),{side*2,2.557f,.836f},Kind::Gate,Steam);
                slab(-side-.17f,side+.17f,z-.544f,z+.544f,y+4.196f,.423f,F::CastIron);
                for(float s:{-1.f,1.f}){
                    post(s*(side-.183f),z,y,y+3.865f,.436f,F::Copper);
                    if(near)for(float k:{-1.f,1.f}){
                        float u=s*(side-.329f);
                        pipe({u,y+.293f,z+.519f*k},{u,y+3.781f,z+.519f*k},.088f);
                    }
                }
            }else{
                b.unit(p(0,y,z),{side*2,h,.782f},Kind::Vault,lot.use==R::Laundry?Bay:Station);
            }
        }
    }

    // A flight faces the start of the next one. The street is always
    // accessible from the grass, even after a fall through a well.
    void stairs(){
        float s=(lot.pattern&1)?1.f:-1.f;
        V a{4.518f,base-.092f,-11.92f*s},c{4.518f,y,10.742f*s};
        b.steps(at(a),at(c),3.461f);
        guard(a+1.541f*X,c+1.541f*X);
        if(near)guard(a-X*1.566f,c-X*1.566f);
        auto end=[&](float u,float w,float var,float z,float high,F floor){
            float l=std::min(var,z),r=std::max(var,z);
            slab(u,w,l,r,high,.481f,floor);
            guard({w-.164f,high,l+.176f},{w-.164f,high,r-.179f});
        };
        end(side,6.458f,c.z,s*14.67f,y,F::Terrazzo);
        guard({side+.17f,y,14.52f*s},{6.21f,y,14.52f*s});
        for(float hand:{-1.f,1.f}){
            float u=4.544f+hand*1.374f;
            spar({u,base-.129f,-11.79f*s},{u,y-.771f,11.45f*s},.243f,.488f,F::Shale);
            post(u,13.408f*s,base-.82f,y-.423f,.394f,F::CastIron);
            post(u,2.143f*s,base-1.073f,lerp(base,y,.588f),.363f,F::Wood);
        }
        // The back stair opens onto the roof terrace above the houses
        // and the delivery door at the inside edge of the main floor.
        float cap=y+4.716f;
        slab(-7.971f,-side,-14.694f,14.694f,y,.483f,F::Fired);
        for(float z:{-13.59f,-4.713f,4.713f,13.59f}){
            slab(-7.87f,-2.31f,z-.262f,z+.262f,y-.399f,.449f,F::Shale);
            post(-4.117f,z,base-.34f,y-.67f,.481f,F::Wood);
        }
        V start{-5.42f,y,5.783f*s},top{-5.42f,cap,-4.779f*s};
        b.steps(at(start),at(top),3.287f);
        guard(start+X*1.473f,top+X*1.473f);
        if(near){
            guard(start-X*1.477f,top-X*1.477f);
            for(float k:{-1.f,1.f})spar(start+X*(k*1.11f)-Y*.174f,top+X*(k*1.11f)-Y*.831f,
                                       .226f,.613f,F::Wood);
        }
        float l=s>0?-14.23f:4.779f,r=s>0?-4.779f:14.23f;
        slab(-8.216f,-3.482f,l,r,cap,.479f,F::Plank);
        guard({-3.64f,cap,l+.31f},{-3.64f,cap,r-.31f});
        for(float z:{l+.457f,r-.433f}){
            post(-3.831f,z,y-.183f,cap-.419f,.329f,F::CastIron);
            if(near)spar({-3.831f,cap-2.f,z},{-6.321f,cap-.508f,z},.147f,.218f,F::CastIron);
        }
        if(near)border({-4.28f,cap,-11.64f*s},4.193f,X,1.471f);
    }
    // Let each household occupy its own frontage, with a different
    // setback at the eaves. The upper rooms share a tile roof garden.
    void frontage(float u,float l,float r,float bottom,float top,int rows,int hue,V face=X){
        if(b.level>=3||top-bottom<1.54f||r-l<2.6f)return;
        V origin=face.x!=0?V{u,bottom,(l+r)*.5f}:V{(l+r)*.5f,bottom,u};
        detail(Monument::Tenement,origin,face,top-bottom,{r-l-.307f,float(rows),float(hue)});
    }
    void house(float a,float d,float l,float r,float floor,int count,float pitch,int hue,F material){
        float height=pitch*count;
        float top=floor+height;
        box({a,floor,l},{d,top,r},material);
        frontage(d,l,r,floor,top,count,hue);
        if(near){
            frontage(l,a,d,floor,top,count,hue+3,-Z);
            frontage(r,a,d,floor,top,count,hue+5,Z);
            if(count>2)frontage(a,l,r,floor,top,count,hue+1,-X);
        }
        slab(a-.201f,d+.213f,l-.206f,r+.214f,top+.284f,.417f,hue%3?F::Shale:F::Terrazzo);
    }
    void terraces(){
        Rng people{lot.key+433};
        F dyes[]={F::Stucco,F::Brick,F::Glazed,F::Indigo,F::Plaster,F::Fired,F::Salt,F::Warm};
        float cap=y+4.716f;
        int tint=people.pick(11);
        // Public side below the stair. A postbox, separate numbered
        // doors and shop shutters all sit on a common stone ledge.
        box({-23.766f,base-.822f,-14.361f},{-7.971f,cap-.511f,14.361f},dyes[tint%8]);
        slab(-24.076f,-7.971f,-14.568f,14.568f,cap,.511f,F::Terrazzo);
        if(near){
            for(int i=-2;i<=2;i++){
                float z=5.612f*i;
                if(!i&&lot.use==R::Stoop){
                    detail(Monument::PostBoxes,{-7.971f,base,z},X,3.86f,{4.83f,2,0});
                    b.panel(p(-7.971f,base,z),Basis::along(X),4.832f,3.857f,.668f);
                }else if((i+tint)%2)detail(Monument::Shutter,{-7.971f,base,z},X,3.73f,{5.061f,0,0});
                else{
                    detail(Monument::CourtDoor,{-7.971f,base,z},X,3.265f,
                           {2.142f,float(lot.bay*10+5+i),0});
                }
            }
            for(float z:{-13.862f,13.865f})
                pipe({-7.724f,base+.182f,z},{-7.724f,y-.449f,z},.184f,Bay);
            float ht=y-base-4.19f;
            frontage(-7.971f,-13.41f,13.41f,base+3.853f,y-.31f,std::max(1,int(ht/3.21f)),tint+2);
            float s=(lot.pattern&1)?1.f:-1.f;
            detail(Monument::CourtDoor,{-7.971f,y,10.74f*s},X,3.461f,
                   {2.277f,float(10*lot.bay+9),0});
            detail(Monument::Shutter,{-7.971f,y,.386f},X,3.68f,{10.72f,0,0});
            detail(Monument::Shutter,{-7.971f,y,-9.9f*s},X,3.212f,{7.03f,0,0});
        }
        // End houses sometimes overhang the arcade. Leave an alley
        // between neighbours and light wells behind the rope floor.
        for(int sign:{-1,1}){
            float lo=15.86f+people.range(0,1.83f);
            float hi=half-people.range(1.765f,5.74f);
            if(lot.span()&&sign>0)hi=half-7.137f;
            float a=people.range(-24.1f,-20.62f),d=people.range(-7.4f,-4.46f);
            float left=std::min(lo*sign,hi*sign),right=std::max(lo*sign,hi*sign);
            float pitch=people.range(3.492f,4.31f);
            int type=people.pick(8);
            int rise=people.integer(3,8);
            if((lot.use==R::Garden||lot.use==R::Drying)&&sign<0)rise=2;
            if(lot.use==R::Lamps&&sign<0)rise=9;
            float baseLine=base-.112f;
            house(a,d,left,right,baseLine,rise,pitch,type,dyes[type]);
            float roof=baseLine+pitch*rise+.284f;
            float z=.5f*(left+right);
            if(rise>3){
                // One landing can serve two apartments. The little
                // balconies never occupy the tread of the public stair.
                float extent=std::min(2.043f,-side-d-.271f);
                for(int i=1;i<rise;i+=2){
                    float f=baseLine+pitch*i+.074f;
                    float l=left+.47f+(i%3)*.644f,r=right-.61f-((i+1)%4)*.68f;
                    if(r-l<3.237f)continue;
                    slab(d,d+extent,l,r,f,.278f,F::Terrazzo);
                    if(!near)continue;
                    float lip=d+extent-.098f;
                    guard({lip,f,l+.157f},{lip,f,r-.157f},.946f);
                    for(float q:{l+.634f,r-.733f})spar({d,f-1.52f,q},{lip,f-.281f,q},.128f,.143f,F::CastIron);
                    if(i%4==1)border({lip-.398f,f,l+1.82f},2.632f,X,1.159f);
                }
            }
            float w=right-left;
            if(type%3==0&&w>11.17f){
                float lo=a+.898f,hi=d-3.496f;
                house(lo,hi,z-.29f*w,z+.29f*w,roof,2,3.74f,type+4,F::Glazed);
                if(near)border({d-.486f,roof,z},w*.67f,X,1.427f);
            }else if(type%3==1){
                V p0{.5f*(a+d)-.96f,roof,z};
                float r=std::min(w*.251f,2.76f);
                b.tube(at(p0),at(p0+Y*6.278f),r,Kind::Tank,Intake);
                pipe(p0+Y*6.275f,p0+Y*(10.66f+rise*.558f),r*.173f);
                if(near)border({d-.473f,roof,z},.68f*w,X,1.942f);
            }else{
                b.tree(p(d-3.91f,roof,z-.712f),4.84f+type*.349f,type%2);
                if(near)border({d-.528f,roof,z},w*.64f,X,2.32f);
            }
        }
        // A roof garden above the public stair is a safe place to
        // choose between the rambling eaves and the fast delivery route.
        for(float s:{-1.f,1.f}){
            if(near){
                guard({-23.868f,cap,s*14.364f},{-12.113f,cap,s*14.364f});
                border({-19.14f,cap,s*13.765f},6.82f,Z*s,2.153f);
            }
        }
        guard({-23.923f,cap,-14.047f},{-23.923f,cap,14.047f});
    }

    void pergola(float cap){
        // The vine beds end at the same projection as the slats. Leave
        // a complete run under the trellis and a second one on its roof.
        for(float s:{-1.f,1.f}){
            float x0=s<0?-21.87f:-14.394f;
            slab(x0-.88f,x0+.88f,-12.68f,12.68f,cap+.733f,.736f,F::Brick);
            spar({x0,cap+4.129f,-12.991f},{x0,cap+4.129f,12.991f},.349f,.352f,F::Wood);
            for(int j=-2;j<=2;j++){
                post(x0,j*5.731f,cap+.703f,cap+4.076f,.263f,F::Wood);
                if(j==0||!near)continue;
                b.tree(p(x0,cap+.73f,j*5.68f-sign(float(j))*2.832f),3.16f,j>0);
            }
            if(near)for(int j:{-1,1})
                detail(Monument::Vine,{x0+.15f*s,cap+4.19f,j*5.841f},X*s,2.484f,{10.767f,0,0});
        }
        for(int i=-6;i<=6;i++){
            if(!near&&(i%2))continue;
            float z=1.973f*i;
            slab(-22.731f,-13.48f,z-.164f,z+.164f,cap+4.498f,.297f,F::Wood);
            if(near&&i%2==0)
                detail(Monument::Vine,{-18.272f,cap+4.406f,z+.141f},Z,1.026f,{8.447f,0,0});
        }
        for(int i=0;i<4;i++){
            float h=cap+1.34f*i;
            float z=-11.3f+4.046f*i;
            if(i)slab(-12.95f,-9.28f,z-1.51f,z+1.51f,h,.471f,F::Terrazzo);
            if(i>0)for(float hand:{-1.f,1.f})post(-11.064f+hand*1.377f,z,cap-.203f,h-.349f,.357f,F::Wood);
        }
    }
    void winding(float cap){
        float eave=y+5.204f;
        F roof=lot.use==R::Reel?F::Zinc:F::Indigo;
        // One long overhang contains the reversing gear above the work
        // floor. Carry the trusses through the outer wall into the pier.
        for(float z:{-14.12f,-7.44f,0.f,7.44f,14.12f}){
            slab(-8.47f,3.071f,z-.252f,z+.252f,eave,.608f,F::Shale);
            // Leave the landing clear for the complete radius of the
            // turn. The middle frame bears on the door jamb instead.
            bool jamb=z==0&&fabsf(lot.cut)<1.436f;
            bool landing=z*((lot.pattern&1)?1.f:-1.f)>13;
            if(landing){
                // Carry this end on a knee brace, clear of the stair
                // landing below and the fan intakes on the roof.
                float inner=sign(z)*7.44f;
                spar({2.342f,eave-1.783f,inner},{2.342f,eave-.486f,z},.256f,.226f,F::Copper);
                spar({2.342f,eave-.244f,inner},{2.342f,eave-.242f,z},.423f,.392f,F::Shale);
            }else if(!jamb)post(2.342f,z,y-.37f,eave-.412f,.318f,F::CastIron);
            else spar({2.342f,y+4.017f,lot.cut},{2.342f,eave-.438f,z},.263f,.214f,F::Shale);
            if(near){
                if(!landing&&!jamb)spar({2.342f,eave-1.68f,z},{.845f,eave-.57f,z},.218f,.169f,F::Copper);
                b.unit(p(-.327f,eave-.743f,z),{2.062f,.122f,.257f},Kind::Lamp,Branch|Shelter);
            }
        }
        slab(-8.642f,3.276f,-14.344f,14.344f,eave+.355f,.411f,roof);
        b.ch.halls.push_back({p(-1.317f,y+1.82f,0),{5.469f,3.479f,14.564f},{.327f,.241f,.168f},.71f});
        if(lot.use==R::Reel){
            house(-21.73f,-13.633f,-12.724f,11.823f,cap,4,4.72f,5,F::Fired);
            box({-7.882f,eave+.355f,-11.826f},{1.728f,eave+9.654f,11.826f},F::Brick);
            for(int k:{-1,1}){
                float z=k*5.628f;
                b.turbine(p(2.791f,eave+5.14f,z),X,3.789f);
                // A red duct returns above the roof. Keep the two fan
                // intakes at eye height from the adjacent landing.
                pipe({-3.47f,eave+9.64f,z},{-3.47f,eave+14.927f,z},1.813f);
                pipe({-3.47f,eave+14.927f,z},{-13.782f,eave+14.927f,z},1.823f);
                if(near){
                    for(int n=0;n<3;n++)
                        pipe({-5.381f-n*3.57f,eave+14.927f,z},{-5.137f-n*3.57f,eave+14.927f,z},1.95f,Bay);
                    frontage(k*11.826f,-7.882f,1.728f,eave+.835f,eave+9.32f,2,k+4,Z*float(k));
                }
            }
            slab(-8.027f,1.866f,-12.14f,12.14f,eave+9.932f,.418f,F::Copper);
            b.blower(p(-10.921f,cap+.311f,-8.53f),1.961f,19.27f);
        }else{
            house(-23.136f,-16.267f,-11.122f,9.132f,cap,3,3.683f,10,F::Warm);
            for(int i=-1;i<=1;i++){
                float z=i*8.32f;
                float rise=eave+4.878f+1.71f*(i+1);
                float width=i==0?7.41f:6.174f;
                float a=z-.5f*width,d=z+.5f*width;
                box({-6.734f,eave+.355f,a},{.718f,rise,d},i==0?F::Plaster:F::Brick);
                slab(-6.913f,1.166f,a-.213f,d+.227f,rise+.316f,.421f,F::Glazed);
                if(!near)continue;
                detail(Monument::Shutter,{.718f,eave+.42f,z},X,3.537f,{width-.437f,0,0});
                slab(.718f,2.271f,a+.246f,d-.247f,eave+.611f,.266f,F::Terrazzo);
                guard({2.14f,eave+.611f,a+.38f},{2.14f,eave+.611f,d-.38f});
                if(i>=0)detail(Monument::Drying,{.718f,rise-2.864f,z},X,3.122f,{width-.373f,0,0});
                if(i>0)frontage(.718f,a,d,eave+3.967f,rise-2.851f,1,8);
            }
            for(float k:{-1.f,1.f}){
                pipe({-9.522f,cap,k*9.958f},{-9.522f,cap+8.846f,k*9.958f},.29f,Bay);
                b.serviceLine(p(-9.522f,cap+8.764f,k*9.958f),p(-9.522f,cap+8.764f,-k*9.958f),k>0?1.616f:.932f,.047f);
            }
        }
    }
    void skyline(){
        float cap=y+4.716f;
        if(lot.use==R::Garden){pergola(cap);return;}
        if(lot.use==R::Reel||lot.use==R::Laundry){winding(cap);return;}
        if(lot.use==R::Slip||lot.use==R::Lamps){
            int n=lot.use==R::Slip?3:6;
            float a=cap+4.361f*n;
            house(-23.117f,-13.663f,-11.37f,10.692f,cap,n,4.361f,3,F::Indigo);
            // A lantern room crowns the lift stack, with the intake on
            // the same roof as the path out of the stairwell.
            float high=a+10.883f;
            box({-22.175f,a+.284f,-5.442f},{-14.917f,high,4.761f},F::Salt);
            for(float z:{-3.53f,-.32f,2.89f}){
                detail(Monument::Loft,{-14.917f,a+.677f,z},X,8.981f,{2.921f,2,3});
            }
            slab(-22.893f,-14.271f,-6.021f,5.276f,high+.419f,.527f,F::Copper);
            slab(-20.534f,-16.467f,-2.563f,1.967f,high+2.943f,2.579f,F::Opal);
            slab(-20.883f,-16.114f,-2.986f,2.33f,high+3.289f,.438f,F::Shale);
            b.blower(p(-10.781f,cap+.321f,7.918f),2.187f,a-cap+6.429f);
            if(near){
                for(float s:{-1.f,1.f})detail(Monument::Bunting,{-13.23f,a-.214f,6.88f*s},X,8.172f,{3.317f,0,0});
                border({-8.423f,cap,-7.297f},10.272f,X,1.266f);
            }
            return;
        }
        if(lot.use==R::Drying){
            // Stagger the drying racks to frame the hoist well rather
            // than filling the entire plot with another apartment.
            for(int j=0;j<3;j++){
                float z=(j-1)*8.014f;
                float h=cap+(j==1?9.36f:6.879f);
                for(float u:{-12.291f,-21.385f}){
                    for(float s:{-1.f,1.f})post(u,z+s*2.936f,cap,h,.313f,F::Wood);
                    for(float f:{.472f,.983f}){
                        float ht=lerp(cap,h,f);
                        slab(u-.135f,u+.135f,z-3.31f,z+3.31f,ht,.247f,F::Wood);
                        if(near)detail(Monument::Drying,{u+.147f,ht-2.51f,z},X,3.22f,{5.541f,0,0});
                    }
                }
                for(float k:{-1.f,1.f}){
                    V a{-16.84f,h+1.262f,z},d{-16.84f,h-.017f,z+k*3.694f};
                    spar(a,d,11.261f,.231f,(j==1)?F::GreenCanvas:F::OchreCanvas);
                    if(near)for(float s:{-1.f,1.f})spar(a+X*s*4.55f-Y*.23f,d+X*s*4.55f-Y*.238f,.17f,.237f,F::Wood);
                }
            }
            return;
        }
        // Terraced west homes have several usable roof levels. The
        // kitchen on the lower one leaves the path to its stairs open.
        house(-23.485f,-15.221f,-12.42f,3.17f,cap,lot.span()?4:2,3.584f,6,F::Brick);
        house(-22.832f,-13.278f,4.56f,12.18f,cap,1,3.81f,2,F::Salt);
        b.tree(p(-11.877f,cap,-6.92f),6.394f,true);
        if(near){
            border({-8.369f,cap,5.62f},8.731f,X,1.97f);
            detail(Monument::Drying,{-13.278f,cap+.518f,8.218f},X,3.097f,{6.131f,0,0});
        }
    }

    void nameplate(V at,V normal,float w,float h){
        if(b.level>2)return;
        V q=this->at(at);
        auto face=Basis::along(normal);
        b.box(q-normal*.086f,{w,h,.172f},Kind::Cladding,unsigned(F::Onyx),face);
        b.trim(Monument::Ropery,q,face,h,{w,float(lot.use),0});
    }
    void overpass(){
        float z=half-R::centre,deck=lot.low;
        const bool closed=lot.use==R::Lamps;
        constexpr float end=59.114f,foot=80.093f;
        float rise=closed?5.274f:6.228f;
        float cap=deck+rise;
        F frame=closed?F::CastIron:F::Wood;
        F paving=closed?F::Tile:F::Plank;
        // The load of the occupied span is carried by two trusses, with
        // the trestles standing clear of the channel on the wettest day.
        slab(side,end,z-2.87f,z+2.87f,deck,.782f,paving);
        for(float s:{-1.f,1.f}){
            float edge=z+s*2.578f;
            slab(side-.093f,end+.144f,edge-.327f,edge+.327f,deck-.37f,1.134f,F::Shale);
            for(float u:{10.37f,56.872f}){
                // The sockets are deep enough for both banks, with
                // separate masonry plinths under the two sill plates.
                float top=deck-1.21f;
                post(u,edge,-5.938f,top,1.184f,frame);
                post(u,edge,-6.1f,base+1.f,1.683f,F::Basalt);
                for(float k:{-1.f,1.f}){
                    float length=(u<20)==(k>0)?9.46f:3.173f;
                    spar({u,top-5.72f,edge},{u+length*k,top-.053f,edge},.583f,.693f,frame);
                }
                if(near){
                    post(u,edge,top-6.122f,top-5.611f,1.37f,F::Copper);
                    post(u,edge,top-1.311f,top-.884f,1.423f,F::Copper);
                }
            }
            slab(6.456f,58.47f,edge-.31f,edge+.31f,cap,.668f,frame);
            for(int k=0;k<=8;k++){
                float u=lerp(6.853f,58.08f,k*.125f);
                post(u,edge,deck-.46f,cap-.281f,.483f,frame);
                if(k>=8)continue;
                float v=lerp(6.853f,58.08f,(k+1)*.125f);
                V a{u,deck+.121f,edge},c{v,cap-.382f,edge};
                if(k>=4)std::swap(a.y,c.y);
                spar(a,c,.349f,.448f,frame);
                if(closed){
                    float inner=edge-.31f*s;
                    slab(u+.156f,v-.156f,inner-.072f,inner+.072f,cap-.496f,
                         rise-.497f,(k==3||k==4)?F::Opal:F::Skylight);
                    if(near){
                        for(int n=1;n<=3;n++)post(lerp(u,v,n*.25f),inner,deck+.033f,cap-.552f,.214f,F::Copper);
                        slab(u+.14f,v-.14f,inner-.117f,inner+.117f,deck+1.118f,1.127f,F::Fired);
                        slab(u+.161f,v-.161f,inner-.12f,inner+.12f,cap-1.586f,.179f,F::Plaster);
                    }
                }else{
                    guard({u+.182f,deck,edge-.353f*s},{v-.181f,deck,edge-.353f*s});
                    if(near&&k%3!=1)border({(u+v)*.5f,deck,edge+.527f*s},4.6f,Z*s,2.772f);
                }
            }
            if(near){
                guard({side+.17f,deck,z+s*2.696f},{6.461f,deck,z+s*2.696f});
                guard({end,deck,z+s*2.08f},{foot,R::shelf-.19f,z+s*2.08f});
            }
        }
        V a{foot,R::shelf-.19f,z},c{end,deck,z};
        b.steps(at(a),at(c),4.72f);
        for(float s:{-1.f,1.f}){
            float edge=z+s*1.778f;
            spar({end-.537f,deck-.837f,edge},{foot,R::shelf-.761f,edge},.416f,.724f,F::Shale);
            post(65.114f,edge,-1.132f,lerp(deck,R::shelf,.298f)-.461f,.678f,F::Shale);
        }
        slab(6.231f,58.643f,z-3.394f,z+3.394f,cap+.472f,.486f,closed?F::Copper:F::Terrazzo);
        b.ch.halls.push_back({p(32.31f,deck+rise*.5f,z),{29.22f,.5f*rise+.78f,3.58f},
                             closed?V{.385f,.223f,.094f}:V{.146f,.25f,.214f},closed?.91f:.524f});
        if(near){
            for(float k:{1.f,-1.f}){
                float q=k>0?58.713f:6.143f;
                slab(q-.163f,q+.163f,z-2.634f,z+2.634f,cap+.051f,.923f,frame);
                nameplate({q+.201f*k,cap-.424f,z},X*k,5.514f,1.08f);
            }
            for(int i=0;i<8;i++){
                float u=7.08f+i*6.382f;
                slab(u-.226f,u+.226f,z-2.324f,z+2.324f,cap-.288f,.337f,F::Shale);
                if(closed){
                    pipe({u,cap-.371f,z},{u,cap-1.224f,z},.042f,Bay);
                    detail(Monument::Lantern,{u,cap-1.621f,z},Z,1.169f,{0,2,0});
                }else b.unit(p(u,cap-.744f,z),{.371f,.136f,2.232f},Kind::Lamp,Branch|Shelter);
            }
        }
        float roof=cap+.472f;
        if(closed){
            // Amber panels wrap around the outside of the lamp works.
            // A tall central monitor lights the passage from both ends.
            for(int j=-2;j<=2;j++){
                float u=32.311f+j*9.833f,peak=roof+10.921f-fabsf(float(j))*2.42f;
                float w=j?4.273f:4.493f;
                box({u-w,roof,z-3.122f},{u+w,peak,z+3.122f},F::Indigo);
                for(float s:{1.f,-1.f}){
                    for(int i=-1;i<=1;i++)
                        detail(Monument::Loft,{u+i*2.721f,roof+.063f,z+s*3.122f},
                               Z*s,peak-roof-.466f,{2.361f,j?1.f:2.f,2});
                    V ridge{u,peak+1.768f,z},gutter{u,peak-.13f,z+s*3.817f};
                    spar(ridge,gutter,w*2+.547f,.271f,F::Copper);
                    if(!j)nameplate({u,roof-.547f,z+s*3.524f},Z*s,8.664f,1.56f);
                }
            }
        }else{
            for(float s:{-1.f,1.f}){
                float u=32.31f+18.453f*s;
                box({u-6.15f,roof,z-3.233f},{u+6.15f,roof+9.881f,z+3.233f},F::Brick);
                float eave=roof+9.881f;
                slab(u-6.453f,u+6.453f,z-3.526f,z+3.526f,eave+.462f,.571f,F::Fired);
                for(float k:{1.f,-1.f}){
                    frontage(z+k*3.233f,u-6.15f,u+6.15f,roof,eave,2,9,Z*k);
                    if(near)detail(Monument::Bunting,{u,eave+.32f,z+k*3.647f},Z*k,5.138f,{3.713f,0,0});
                }
                b.tube(p(u,eave+.362f,z),p(u,eave+6.797f,z),2.744f,Kind::Tank,Steam);
                pipe({u,eave+6.75f,z},{u,eave+10.283f,z},.961f);
                pipe({u,eave+10.283f,z},{32.31f,eave+10.283f,z},.953f);
            }
            for(int k=-2;k<=2;k++)b.tree(p(32.31f+k*4.699f,roof,z-.21f),4.73f+.359f*(k+2),k%2==0);
            for(float s:{-1.f,1.f}){
                slab(20.089f,44.533f,z+3.291f*s-.197f,z+3.291f*s+.197f,roof+.881f,1.029f,F::Copper);
                nameplate({32.311f,roof-.148f,z+3.626f*s},Z*s,11.268f,2.462f);
            }
        }
    }
    void build(){
        slopes();
        stairs();
        terraces();
        skyline();
        if(lot.span())overpass();
        // The lamp and counting house signs can be read from the water.
        // Smaller address plates mark the stair for people coming uphill.
        for(float s:{-1.f,1.f}){
            float z=s*8.72f;
            if(near){
                for(float u:{-1.717f,1.717f})post(u,z,y-1.683f,y-.498f,.117f,F::CastIron);
                nameplate({0,y-1.275f,z+s*.339f},Z*s,3.371f,.685f);
            }
        }
    }
};
} // namespace gs
