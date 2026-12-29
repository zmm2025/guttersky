#pragma once
#include "urban.hpp"
#include "riverward.hpp"

namespace gs {

// Local heights are relative to the unloading floor. Everything, including
// the drainage chute under a broken floor, belongs to the same wall parcel.
struct Lockyard {
    using F=Finish;
    using Ward=RiverWard;
    Borough& site;
    RiverWard ward;
    Frame3 dock;
    Rng rng;
    bool near,close;
    Lockyard(Borough& town,const Weir& w,RiverWard a):
        site(town),ward(a),dock(w.patch(Weir::band(town.ch.id),-1).inverse()*a.frame(w)),
        rng{a.key+671},near(town.level<2),close(!town.level){
        dock.p+=dock.b.y*a.deck;
    }
    V p(V q)const{return dock.point(q);}
    V p(float x,float h,float z)const{return p({x,h,z});}
    void mass(V lo,V hi,F coat){
        site.box(p((lo+hi)*.5f),hi-lo,Kind::Cladding,unsigned(coat),dock.b);
    }
    void slab(float x,float top,float z,float width,float h,float depth,F coat){
        site.clad(p(x,top-h,z),{width,h,depth},coat,dock.b);
    }
    void spar(V a,V b,float w,float h,F coat){
        site.bar(p(a),p(b),w,h,Kind::Cladding,unsigned(coat),dock.b.y);
    }
    void pipe(V a,V b,float r,unsigned tag=Steam){
        site.tube(p(a),p(b),r,Kind::Pipe,tag);
    }
    void rail(V a,V b,float rise=.98f){
        V top=Y*rise;
        site.bar(p(a+top),p(b+top),.092f,.103f,Kind::Rail,0,dock.b.y);
        if(!near)return;
        site.bar(p(a+top*.51f),p(b+top*.51f),.051f,.066f,Kind::Rail,Under,dock.b.y);
        int n=int(ceilf(len(b-a)/2.83f));
        for(int j=0;j<=n;j++)
            site.box(p(lerp(a,b,float(j)/n)+top*.49f),{.111f,rise,.116f},Kind::Rail,Pylon,dock.b);
    }
    void climb(V a,V b,float width,int rails=0){
        auto u=Basis::along(b-a);
        int n=int(ceilf((b.y-a.y)/.204f));
        site.box(p((a+b)*.5f-u.y*.177f),{width,.354f,len(b-a)},Kind::Stair,
                 Circulation|unsigned(n),dock.b*u);
        V edge=u.x*(width*.5f-.137f);
        if(rails&1)rail(a-edge,b-edge);
        if(rails&2)rail(a+edge,b+edge);
    }
    void herb(V foot,float extent,int side,float trail=0){
        if(!near)return;
        site.trough(p(foot),extent,.621f,.386f,dock.b*Basis::along(Z*float(side)),trail,.578f);
    }
    void mooring(float x,float z,float top,float w=.376f){
        slab(x,top,z,w,top+ward.deck+1.4f,w,F::Wood);
        if(near)slab(x,top-.132f,z,w+.084f,.154f,w+.093f,F::CastIron);
    }
    // A dry ramp rises from each end of the shallow basin, leaving
    // the winding channel and both banks free at all times.
    void quay(){
        bool race=ward.crossing==Ward::Raceway;
        float start=race?ward.gap:0.f;
        F tread=ward.trade==Ward::Fish?F::Plank:ward.trade==Ward::Vats?F::Tile:
                ward.trade==Ward::Paper?F::Wood:F::Terrazzo;
        float edge=Ward::apron;
        if(!race)slab(0,0,0,4.64f,.453f,2*edge,tread);
        for(float s:{-1.f,1.f}){
            if(race){
                slab(0,0,s*(start+edge)*.5f,4.64f,.453f,edge-start,tread);
                slab(0,-.298f,s*(start+.19f),4.827f,.157f,.462f,F::Copper);
                slab(0,.024f,s*(start+.138f),4.538f,.163f,.277f,F::Fired);
                if(near)for(float x:{-1.953f,-1.563f,1.563f,1.953f})
                    slab(x,.033f,s*(start+.151f),.158f,.039f,.253f,F::Stucco);
            }
            V a{0,-ward.deck-.21f,s*Ward::toe},b{0,0,s*edge};
            auto u=Basis::along(b-a);
            site.clad(p((a+b)*.5f-u.y*.39f),{4.21f,.39f,len(b-a)},tread,dock.b*u);
            if(ward.trade==Ward::Vats){
                rail({ward.railSide,0,s*ward.head},{ward.railSide,-ward.drop(),s*ward.tail},ward.seat);
            }
            for(float hand:{-1.f,1.f}){
                for(float t:{std::max(start+1.437f,4.18f),11.68f})mooring(hand*1.91f,s*t,-.493f,.49f);
                slab(hand*1.91f,-.422f,s*(edge+start)*.5f,.618f,.386f,edge-start-.168f,F::CastIron);
                V trim=X*(hand*2.153f);
                spar(a+trim-u.y*.07f,b+trim-u.y*.07f,.099f,.214f,F::Copper);
                spar(a+X*hand*1.73f-u.y*.46f,b+X*hand*1.73f-u.y*.46f,.38f,.53f,F::Shale);
                if(near){
                    mooring(hand*1.784f,s*15.93f,-ward.deck*.416f-.367f);
                    slab(hand*2.271f,-.09f,s*(edge+start)*.5f,.129f,.15f,edge-start-.344f,F::Warm);
                }
            }
        }
        if(race){
            site.box(p(2.132f,-ward.deck-.156f,0),{15.63f,.497f,2*start-.12f},Kind::Channel,Steam,dock.b);
            for(float s:{-1.f,1.f}){
                slab(1.882f,-.611f,s*start,15.381f,ward.deck,.277f,F::StoneCap);
                slab(1.829f,-.507f,s*start,15.342f,.114f,.582f,F::Glazed);
                if(near){
                    // Water is still shallow enough to wade away downstream.
                    site.box(p(6.719f,-ward.deck+.07f,s*start*.864f),{5.074f,.238f,.29f},Kind::Channel,0,dock.b);
                }
            }
        }else{
            // A scale out on the fish pier or a partly lowered sheet
            // shutter. Both rest on the deck supports, never in the water.
            bool gate=ward.crossing==Ward::Shutter;
            float lip=gate?1.287f:ward.trade==Ward::Fish?.896f:1.013f;
            float depth=gate?.721f:ward.trade==Ward::Fish?1.075f:.722f;
            float tall=gate?2.487f:lip;
            unsigned finish=Dock|(ward.trade==Ward::Fish?Shop:ward.trade==Ward::Vats?Steam:
                            ward.trade==Ward::Granary?Shop:Station);
            site.box(p(0,(gate?lip:0)+.5f*tall,0),{4.644f,tall,depth},
                     gate?Kind::Gate:Kind::Vault,finish,dock.b);
            if(gate)for(float s:{-1.f,1.f}){
                slab(s*2.224f,3.922f,0,.372f,3.928f,.96f,F::CastIron);
                if(near)for(float d:{-1.f,1.f})pipe({s*2.211f,.213f,d*.547f},{s*2.211f,3.68f,d*.547f},.111f);
            }
            if(gate)slab(0,3.976f,0,4.92f,.214f,1.221f,F::Copper);
        }
    }
    // The shop stair climbs from the waterside to a common catwalk.
    // People bringing goods can continue down the opposite bank. The
    // runner can leave the catwalk for the stepped roofs on either side.
    static constexpr float loft=4.57f;
    void crossing(F paving){
        mass({-6.64f,-.501f,-12.4f},{-2.32f,0,12.4f},paving);
        for(float z:{-11.4f,-3.88f,3.81f,11.4f}){
            mooring(-5.9f,z,-.469f,.621f);
            slab(-4.42f,-.461f,z,4.21f,.362f,.551f,F::Shale);
        }
        climb({-4.38f,0,5.713f},{-4.38f,loft,-4.43f},3.54f,3);
        mass({-6.69f,loft-.532f,-8.38f},{19.18f,loft,-4.43f},paving);
        mass({15.28f,-.572f,-11.75f},{19.18f,0,12.41f},paving);
        climb({17.19f,0,5.713f},{17.19f,loft,-4.43f},3.442f,3);
        climb({17.19f,-ward.deck+.37f,17.615f},{17.19f,0,12.41f},3.17f,2);
        climb({-4.45f,-ward.deck+.271f,-17.44f},{-4.45f,0,-12.4f},3.55f,1);
        for(float z:{-10.8f,-3.351f,3.84f,11.28f})
            for(float x:{15.864f,18.422f})mooring(x,z,-.54f,.486f);
        for(float z:{-8.072f,-4.78f}){
            slab(6.22f,loft-.481f,z,25.716f,.413f,.32f,F::CastIron);
            for(float x:{-5.54f,2.96f,15.96f,18.48f}){
                float h=x>=15.8f||x<0?-.11f:-ward.deck-1.17f;
                slab(x,loft-.646f,z,.461f,loft-.646f-h,.472f,F::Wood);
                if(near&&x>2&&x<17){
                    float s=x>8?-1.f:1.f;
                    spar({x,loft-2.927f,z},{x+2.081f*s,loft-.732f,z},.217f,.226f,F::CastIron);
                }
            }
        }
        rail({-6.41f,loft,-8.199f},{18.951f,loft,-8.199f});
        rail({-2.63f,loft,-4.568f},{15.351f,loft,-4.568f});
        rail({15.475f,0,6.071f},{15.475f,0,12.24f});
        for(int k=0;k<3;k++){
            float x=k*4.17f+2.19f;
            herb({x,loft,-7.748f},3.27f,-1,rng.range(.677f,2.15f));
        }
    }
    // A segmental arch with a real soffit. A row of them can share its
    // centre and springing line but vary the span and height independently.
    void vault(float x,float y,float z,float radius,float rise,float depth,F coat){
        int n=site.level<2?14:8;
        auto end=[&](int i){
            float angle=pi*i/n;
            return V{x-cosf(angle)*radius,y+sinf(angle)*rise,z};
        };
        for(int i=0;i<n;i++){
            V a=end(i),b=end(i+1);
            // The arch extrudes along the canal.
            V t=norm(b-a);
            Basis basis{Z,cross(t,Z),t};
            site.box(p((a+b)*.5f),{depth,.527f,len(b-a)+.092f},
                     Kind::Cladding,unsigned(coat),dock.b*basis);
        }
    }
    void screen(V foot,V normal,float width,float height){
        if(!near)return;
        site.prop(Monument::Shutter,p(foot),dock.b*Basis::along(normal),height,{width,0,0});
    }
    void shade(float x,float y,float z,float w,float deep,int side,F coat){
        V a{x,y,z},b=a+V{0,-deep*.203f,deep*side};
        spar(a,b,w,.128f,coat);
        for(float sign:{-1.f,1.f}){
            V d=X*(sign*(w*.5f-.164f));
            spar(a+d-Y*.978f,b+d-Y*.093f,.087f,.093f,F::Wood);
        }
    }
    void foundation(float x0,float x1,float a,float b,F coat,bool plinth=false){
        constexpr float thick=.554f;
        mass({x0,-thick,a},{x1,0,b},coat);
        if(plinth){
            mass({x0+.13f,-ward.deck-4.f,a+.132f},{x1-.132f,-thick,b-.134f},F::Shale);
            return;
        }
        int n=int(ceilf((b-a)/5.62f));
        for(int i=0;i<=n;++i){
            float z=lerp(a+.641f,b-.648f,float(i)/n);
            for(float x:{x0+.751f,x1-.764f})mooring(x,z,-.735f,.551f);
            slab((x0+x1)*.5f,-.533f,z,x1-x0-.34f,.41f,.477f,F::CastIron);
        }
    }
    // One open flight on the outside of the store. The balconies split
    // at the stairs, keeping the heads clear of the next floor.
    void landing(float x,int k,F coat){
        float y=loft*k;
        for(float sign:{-1.f,1.f}){
            float z=sign*6.43f;
            slab(x,y,z,3.37f,.441f,3.764f,coat);
            if(near){
                rail({x-1.537f,y,z+sign*1.728f},{x+1.511f,y,z+sign*1.728f});
                spar({x-1.64f,y-2.86f,z+sign*1.52f},{x+1.412f,y-.452f,z+sign*1.52f},.192f,.23f,F::CastIron);
            }
        }
    }
    void loftWalk(float x,int n,F coat){
        for(float side:{-1.f,1.f}){
            float z=side*7.922f;
            slab(x+.98f,loft-.451f,z,.346f,loft-.451f,.341f,F::CastIron);
        }
        for(int j=1;j<=n;j++){
            float y=j*loft;
            landing(x,j,coat);
            if(j<n){
                float s=j&1?1.f:-1.f;
                climb({x,y,-s*4.548f},{x,y+loft,s*4.548f},2.942f,3);
            }
        }
    }
    void iceHouse(){
        site.ch.name="Shoal Steps";
        foundation(-19.74f,-6.64f,-12.37f,12.26f,F::Plank);
        const float sx=-8.375f;
        loftWalk(sx,2,F::Wood);
        // Ice trays under rooms projecting over the market passage.
        mass({-19.35f,0,-11.947f},{-12.821f,loft-.417f,11.818f},F::Tile);
        mass({-19.623f,loft-.417f,-12.18f},{-10.078f,loft,12.08f},F::Plank);
        slab(-11.331f,1.03f,2.88f,.864f,1.03f,7.14f,F::Glazed);
        slab(-11.331f,1.157f,2.88f,1.12f,.127f,7.38f,F::Wood);
        if(near){
            auto f=dock.b*Basis::along(X);
            site.prop(Monument::FishShop,p(-12.814f,.012f,2.88f),f,3.92f,{9.82f,0,2.51f});
            screen({-12.811f,0,-6.43f},X,6.483f,3.921f);
            screen({-15.83f,.13f,-11.954f},-Z,5.813f,3.681f);
            screen({-15.83f,.13f,11.827f},Z,5.613f,3.681f);
        }
        for(float z:{-11.3f,-2.442f,8.141f,11.39f}){
            slab(-10.642f,loft-.41f,z,.312f,loft-.41f,.346f,F::Wood);
            slab(-11.69f,loft-.388f,z,2.452f,.205f,.348f,F::Zinc);
        }
        // The low apartment roof joins the second landing. Around the
        // stairwell several taller dwellings huddle beneath different eaves.
        constexpr F rooms[]={F::Indigo,F::Glazed,F::Straw,F::Stucco,F::Plank,F::Fired};
        int bays=ward.bays;
        float step=23.981f/bays;
        for(int j=0;j<bays;j++){
            float z=-12.047f+step*(j+.5f);
            int floors=(j==0||j==bays-1)?1:rng.integer(1,ward.storeys);
            F hue=rooms[rng.pick(6)];
            float width=step-.14f,rise=floors*loft;
            float front=rng.range(-11.824f,-10.862f);
            mass({-19.341f,loft,z-width*.5f},{front,loft+rise-.248f,z+width*.5f},hue);
            float middle=(front-19.331f)*.5f;
            float length=front+20.32f;
            slab(middle,loft+rise,z,length,.277f,step-.086f,F::Zinc);
            if(floors==1&&j!=0&&j!=bays-1){
                site.trough(p(middle,loft+rise,z),step-.381f,1.32f,.548f,dock.b*Basis::along(-X));
            }
            if(!near)continue;
            for(int k=0;k<floors;++k){
                float y=(k+1)*loft;
                screen({front+.008f,y+.127f,z},X,width-.391f,3.918f);
                screen({-19.35f,y+.268f,z},-X,width-.684f,3.192f);
                if(j==0||j==bays-1){
                    float s=j?1.f:-1.f;
                    screen({middle,y+.121f,z+s*(width*.5f+.009f)},Z*s,length-1.376f,3.536f);
                    shade(middle,y+3.771f,z+s*width*.5f,length-.572f,1.328f,int(s),j?F::BlueCanvas:F::RedCanvas);
                }
                if((j+k)%2==1)site.prop(Monument::Drying,p(front+.45f,y+.632f,z),dock.b*Basis::along(X),3.687f,{width-.365f,0,0});
            }
        }
        // The light huts on the other bank stand on separate piles.
        // Gaps in the row lead down to the water behind them.
        for(int j=0;j<3;++j){
            float z=-7.76f+7.36f*j,h=(j==0?loft:rng.range(3.74f,5.53f));
            float a=z-3.294f,b=z+3.294f;
            foundation(19.18f,24.16f,a,b,F::Wood);
            mass({20.272f,0,a+.234f},{23.93f,h-.204f,b-.251f},rooms[rng.pick(6)]);
            slab(21.613f,h,z,4.849f,.238f,6.469f,F::Zinc);
            screen({20.264f,.136f,z},-X,5.42f,h-.522f);
            screen({22.09f,.2f,b-.242f},Z,3.14f,h-.73f);
            if(near)site.trough(p(19.86f,.028f,z-1.212f),2.72f,.623f,.658f,dock.b*Basis::along(-X),.638f,.511f);
        }
        // Sheltered moorings face the auction quay. The gangplank rises
        // from the skiff to the wharf, leaving the middle of the river open.
        float x=7.317f,z=5.151f,y=-ward.deck+.573f;
        slab(x,y,z,2.34f,.648f,7.541f,F::Wood);
        for(float s:{-1.f,1.f}){
            slab(x+s*1.037f,y+.374f,z,.231f,.702f,7.636f,F::Fired);
            spar({x,y-.161f,z+s*3.699f},{x,y+.222f,z+s*4.94f},2.34f,.348f,F::Wood);
            mooring(x+1.869f,z+s*3.142f,y+1.042f,.198f);
            if(near)pipe({x+.842f,y+.219f,z+s*2.671f},{x+1.838f,y+.891f,z+s*3.132f},.035f);
        }
        spar({2.309f,-.071f,z},{x-.86f,y+.431f,z},1.274f,.163f,F::Plank);
        for(float t:{-2.13f,1.37f,2.924f})slab(x,y+.412f,z+t,2.243f,.127f,.423f,F::StoneCap);
        // Swing derrick on the weighing pier, sheets paid out to the skiff.
        pipe({2.841f,-ward.deck-.652f,0},{2.841f,6.83f,0},.251f,Intake);
        for(float h:{.194f,2.981f,5.331f,6.703f})
            pipe({2.841f,h,0},{2.841f,h+.181f,0},h<1?.493f:.347f);
        V hook{6.946f,5.352f,2.431f};
        spar({2.831f,5.477f,0},hook,.279f,.348f,F::Copper);
        spar({2.858f,3.361f,0},hook,.184f,.221f,F::CastIron);
        pipe({2.841f,6.774f,0},hook,.043f);
        pipe(hook,hook-Y*2.891f,.055f);
        pipe(hook-Y*2.771f,hook-Y*3.124f,.164f,Intake);
        for(int k=0;k<3;k++){
            float x=-9.483f+1.011f*k;
            site.tube(p(x,0,8.203f),p(x,.983f,8.203f),.471f,Kind::Cask,k%2);
        }
        site.ch.halls.push_back({p(-10.721f,2.041f,0),{4.562f,2.91f,12.21f},{.36f,.258f,.183f},.38f});
    }
    void pressHouse(){
        site.ch.name="Rag Paper Mill";
        // Daylight comes in from one side of each monitor. On top of the
        // mill the same pitched sheets can be run down towards the river.
        float h=loft*2.f;
        int n=ward.bays;
        float pitch=28.841f/n;
        float spike=rng.range(1.357f,2.643f);
        foundation(-21.25f,-2.32f,-14.265f,14.26f,F::Fired,true);
        foundation(15.281f,21.487f,-13.852f,13.917f,F::Plank);
        climb({-4.77f,0,-5.83f},{-4.77f,loft,4.578f},3.46f,2);
        mass({-12.3f,loft-.415f,4.578f},{19.567f,loft,8.322f},F::Plank);
        rail({-2.966f,loft,4.737f},{15.711f,loft,4.737f});
        rail({-12.128f,loft,8.16f},{19.351f,loft,8.16f});
        climb({-9.77f,loft,4.578f},{-9.77f,h,-5.744f},3.742f,3);
        // A strip of open roof above the gallery lets the wet sheets
        // travel up to the north lights without fouling a truss.
        mass({-12.174f,h-.444f,-13.85f},{-7.431f,h,-5.744f},F::Stucco);
        rail({-11.983f,h,-13.69f},{-7.612f,h,-13.69f});
        climb({17.427f,0,-5.52f},{17.427f,loft,4.578f},3.425f,3);
        climb({-10.62f,-ward.deck+.37f,19.717f},{-10.62f,0,14.26f},4.322f,3);
        climb({17.78f,-ward.deck+.21f,-18.97f},{17.78f,0,-13.852f},3.926f,1);
        for(float z:{4.82f,8.056f}){
            slab(3.334f,loft-.386f,z,31.493f,.334f,.357f,F::CastIron);
            for(float x:{-11.752f,-6.546f,4.41f,15.748f,18.958f}){
                float y=x>0&&x<10?-ward.deck-1.3f:0.f;
                slab(x,loft-.712f,z,.38f,loft-.712f-y,.369f,F::CastIron);
            }
        }
        for(int j=0;j<=n;++j){
            float at=-14.41f+j*pitch;
            for(float x:{-20.68f,6.174f}){
                slab(x,h+.221f,at,.392f,h+ward.deck+1.331f,.38f,F::Zinc);
                if(near)slab(x,.617f,at,.627f,ward.deck+1.22f,.641f,F::Brick);
            }
            float peak=h+spike;
            for(auto span:{std::pair{-21.09f,-12.18f},std::pair{-7.427f,6.689f}}){
                auto [a,b]=span;
                float mid=.5f*(a+b);
                slab(mid,h+.263f,at,b-a,.483f,.248f,F::CastIron);
                if(j==n)continue;
                spar({mid,h+.214f,at},{mid,peak,at+pitch},b-a-.093f,.247f,F::Plaster);
                slab(mid,peak,at+pitch,b-a-.084f,spike-.144f,.184f,F::Skylight);
                int count=int(ceilf((b-a)/4.31f));
                for(int k=0;k<=count;++k){
                    float x=lerp(a+.166f,b-.17f,float(k)/count);
                    slab(x,peak+.172f,at+pitch,.181f,spike+.154f,.236f,F::Copper);
                }
            }
            if(j==n)break;
            if(!near)continue;
            for(float x:{-20.88f,6.393f,-5.219f})
                spar({x,h+.369f,at},{x,peak+.195f,at+pitch},.131f,.156f,F::Copper);
        }
        for(float x:{-12.4f,-7.206f}){
            slab(x,h+.043f,0,.331f,.381f,29.167f,F::Fired);
            for(float z:{-13.486f,-6.183f,5.281f,13.664f})
                slab(x,h-.327f,z,.312f,h-.327f,.315f,F::Fired);
        }
        // The low stone tables carry screens. The tapered rolls sit side
        // by side in the older cast iron press alongside the outfeed.
        for(int j=0;j<3;j++){
            float z=-8.661f+j*8.43f;
            slab(-16.373f,.924f,z,5.387f,.924f,5.931f,F::Stucco);
            slab(-16.373f,1.051f,z,5.622f,.142f,6.153f,F::Wood);
            for(float side:{1.f,-1.f}){
                float d=z+side*1.458f;
                slab(-16.411f,1.182f,d,4.92f,.123f,2.424f,F::Straw);
                if(near){
                    slab(-16.477f,1.204f,d,4.574f,.046f,2.137f,
                         j==2?F::Brick:j?F::Opal:F::Warm);
                    pipe({-18.947f,1.439f,d+1.067f},{-13.97f,1.439f,d+1.067f},.27f);
                }
            }
        }
        for(int j=0;j<3;j++){
            float z=-11.3f+j*5.233f;
            for(float t:{-1.f,1.f}){
                float x=3.875f+t*1.12f;
                slab(x,3.428f,z,.234f,ward.deck+4.558f,.473f,F::CastIron);
            }
            for(float y:{1.11f,2.224f,3.314f})pipe({2.671f,y,z},{5.138f,y,z},.532f,j?Intake:Steam);
        }
        // A drying loft along the far quay. The full depth of every rack
        // stays in collision, including the backing behind the pegs.
        for(int j=0;j<4;++j){
            float z=(j-1.5f)*6.48f;
            mass({20.234f,0,z-3.174f},{21.061f,5.41f,z+3.174f},j%2?F::BlueCanvas:F::Wood);
            if(near)site.prop(Monument::Drying,p(19.983f,.071f,z),dock.b*Basis::along(-X),4.84f,{5.794f,0,0});
        }
        slab(20.035f,5.531f,0,3.32f,.214f,26.741f,F::Zinc);
        for(float x:{-19.371f,3.472f}){
            if(near)for(float z:{-14.37f,14.366f}){
                float side=sign(z);
                site.prop(Monument::Bunting,p(x,h-.238f,z+.129f*side),dock.b*Basis::along(Z*side),4.97f,{2.11f,0,0});
            }
        }
        site.ch.halls.push_back({p(-6.947f,4.227f,0),{13.735f,6.38f,14.35f},{.406f,.339f,.231f},.61f});
    }
    void hotHouse(){
        site.ch.name="Fern Exchange";
        // The central roof is watered from two aqueducts just below
        // the spring line. A strip of missing lights exposes the ribs.
        constexpr float left=-5.723f,right=17.677f;
        constexpr float x0=.5f*(left+right),radius=.5f*(right-left);
        float sill=7.08f+ward.storeys*.536f;
        float rise=rng.range(4.62f,7.542f);
        float line=13.971f,step=2.f*line/ward.bays;
        foundation(-20.4f,-2.32f,-13.831f,13.854f,F::Stucco,true);
        foundation(15.423f,21.34f,-13.6f,13.593f,F::Tile,true);
        for(float x:{left,right}){
            slab(x,sill-.067f,0,.853f,.682f,line*2.05f,F::Glazed);
            pipe({x,sill-.83f,-line-.32f},{x,sill-.83f,line+.32f},.239f,Intake);
            for(int j=0;j<=ward.bays;j++){
                float z=-line+j*step;
                slab(x,sill,z,.712f,sill+ward.deck+.84f,.69f,F::CastIron);
                slab(x,1.061f,z,1.096f,ward.deck+2.046f,1.015f,F::StoneCap);
                slab(x,sill-.11f,z,.953f,.59f,.957f,F::Copper);
                if(!near)continue;
                float side=x>0?1.f:-1.f;
                pipe({x+side*.36f,-.036f,z+.237f},{x+side*.36f,sill-.189f,z+.237f},.12f);
                spar({x,sill-2.78f,z},{x-side*2.84f,sill+rise*.638f,z},.205f,.314f,F::CastIron);
            }
        }
        int vent=1+int(ward.key%(ward.bays-2));
        for(int j=0;j<=ward.bays;j++){
            float z=-line+j*step;
            vault(x0,sill-.047f,z,radius-.114f,rise-.142f,.287f,F::CastIron);
            if(j==vent||j==ward.bays)continue;
            vault(x0,sill,z+step*.5f,radius,rise,step-.134f,F::Skylight);
        }
        for(float s:{-1.f,1.f}){
            slab(x0+s*2.456f,sill+rise+.14f,0,.184f,.531f,2*line+.642f,F::Copper);
            float z=s*(line-.138f);
            slab(x0,sill-.43f,z,right-left,.421f,.42f,F::CastIron);
            if(near){
                for(int k=-2;k<=2;k++){
                    V foot{x0+k*4.66f,sill-.348f,z};
                    float r=(foot.x-x0)/radius;
                    pipe(foot,foot+Y*(.351f+rise*sqrtf(1-r*r)),.075f);
                }
                site.prop(Monument::OrchardSign,p(x0,sill-.636f,z+s*.253f),dock.b*Basis::along(Z*s),1.117f,{6.476f,0,0});
            }
        }
        // The planting terraces climb the slope, with an open return
        // on the long side and a warm aisle under the tree canopy.
        float y1=.5f*sill;
        mass({-20.35f,y1-.49f,-13.674f},{-11.73f,y1,13.722f},F::Glazed);
        mass({-20.084f,sill-.587f,-13.45f},{-15.363f,sill,13.643f},F::Terrazzo);
        mass({-15.363f,sill-.513f,-13.447f},{-5.742f,sill,-9.37f},F::Terrazzo);
        for(float x:{-19.403f,-12.462f})for(float z:{-12.542f,-3.654f,4.223f,12.318f}){
            float h=x< -16?sill-.538f:y1-.439f;
            slab(x,h,z,.614f,h,.542f,F::Warm);
        }
        climb({-9.37f,0,-5.77f},{-9.37f,y1,5.74f},3.747f,3);
        mass({-11.73f,y1-.438f,5.74f},{-7.246f,y1,10.18f},F::Glazed);
        climb({-13.672f,y1,5.79f},{-13.672f,sill,-9.37f},3.269f,3);
        for(float sign:{-1.f,1.f}){
            climb({-4.067f,.21f-ward.deck,sign*18.84f},{-4.067f,0,sign*13.856f},2.962f,sign>0?1:2);
            climb({19.812f,.226f-ward.deck,-sign*19.44f},{19.812f,0,-sign*13.6f},2.935f,1);
            rail({-19.923f,sill,12.905f*sign},{-15.681f,sill,12.905f*sign});
        }
        for(int k=0;k<4;k++){
            float z=-9.91f+6.583f*k;
            V plum{-18.109f,sill,z};
            float height=rng.range(3.225f,6.813f);
            slab(plum.x,sill+.641f,z,2.96f,.641f,3.527f,F::Salt);
            slab(plum.x,sill+.694f,z,2.732f,.109f,3.231f,F::Leafage);
            site.tree(p(plum+Y*.68f),height,(k+ward.bays)%3==0,dock.b);
            if(!near)continue;
            site.trough(p(-19.72f,y1,z),4.623f,.834f,.49f,dock.b*Basis::along(-X),2.17f,.89f);
            site.trough(p(-15.686f,sill,z),4.172f,.629f,.481f,dock.b*Basis::along(X),2.6f,1.23f);
            site.trough(p(15.873f,0,z),4.912f,.776f,.921f,dock.b*Basis::along(-X),1.38f,1.04f);
            slab(-15.992f,1.181f,z,1.62f,1.181f,4.37f,F::Wood);
            site.prop(Monument::Cuttings,p(-15.992f,1.183f,z),dock.b*Basis::along(X),1.f,{4.371f,0,0});
        }
        // A siphon runs underneath the broken floor, out into the brook.
        // The waterway stays open beneath both the roof and the pots.
        for(float s:{-1.f,1.f}){
            float z=s*(ward.gap+.51f);
            pipe({-5.163f,-.81f,z},{8.55f,-.81f,z},.174f);
            if(near)site.trough(p(-4.47f,.019f,z),2.762f,.633f,.746f,dock.b*Basis::along(-Z*s),.884f,.761f);
        }
        site.ch.halls.push_back({p(1.147f,5.345f,0),{19.096f,8.169f,14.334f},{.164f,.403f,.235f},.569f});
    }
    // The hoist never looks for a rider. The loading end clears even
    // the bottom of its descending counterweight by more than a metre.
    void cage(V bottom,float high){
        float rise=high-bottom.y;
        LiftCar car{p(bottom),dock.b,rise,rng.range(.2f,12.f),(u32(ward.key)&0xffffff00u)|24u};
        site.ch.lifts.push_back(car);
        float lintel=high+5.824f;
        for(float s:{-1.f,1.f}){
            float z=bottom.z+2.336f*s;
            slab(bottom.x,lintel,z,.466f,lintel+ward.deck+.85f,.313f,F::CastIron);
            slab(bottom.x+1.471f*s,lintel,bottom.z+3.887f,.3f,lintel+ward.deck+.92f,.361f,F::Shale);
            for(float y:{bottom.y,high}){
                spar({bottom.x,y-3.381f,z},{bottom.x-3.775f,y-.591f,z},.31f,.469f,F::Zinc);
                if(near)slab(bottom.x,y,z,.608f,.356f,.456f,F::Copper);
            }
        }
        slab(bottom.x,lintel+.827f,bottom.z+.553f,4.625f,.834f,7.385f,F::Zinc);
        slab(bottom.x,lintel+2.952f,bottom.z-.384f,3.581f,2.132f,4.472f,F::Tile);
        pipe({bottom.x-1.84f,lintel+1.763f,bottom.z+2.851f},
             {bottom.x+1.84f,lintel+1.763f,bottom.z+2.851f},.966f);
        for(float s:{-1.f,1.f})
            screen({bottom.x+s*1.803f,lintel+.969f,bottom.z-.484f},X*s,3.81f,1.874f);
    }
    void grain(){
        site.ch.name="Hanging Granary";
        float high=16.083f+3.986f*ward.storeys;
        constexpr float centre=-15.69f,ring=5.83f;
        foundation(-22.66f,-2.32f,-18.724f,18.513f,F::Tile,true);
        foundation(15.388f,23.56f,-16.487f,16.771f,F::Zinc,true);
        // A former drying silo has been opened at the bottom to admit
        // wind from the valley. The top of the throat is an open ring.
        int n=near?24:16;
        float half=pi/n;
        for(int i=0;i<n;i++){
            float angle=2*half*i;
            V radial{cosf(angle),0,sinf(angle)};
            V edge=V{centre,0,0}+radial*(ring*cosf(half));
            float low=radial.x>.751f?5.484f:0.f;
            float cap=high-.12f;
            Basis b=dock.b*Basis::along(radial);
            float width=ring*2*sinf(half)+.083f;
            site.clad(p(edge+Y*low),{width,cap-low,.515f},i%4?F::Stucco:F::Warm,b);
            for(float y:{high-1.643f,6.755f}){
                site.clad(p(edge+Y*y),{width+.152f,.502f,.764f},F::Copper,b);
            }
            if(!near||i%2)continue;
            pipe(edge+radial*.323f+Y*(low+.11f),edge+radial*.323f+Y*(cap-.417f),.115f);
        }
        site.blower(p(centre,.203f,0),3.851f,high+3.7f,.809f);
        for(float s:{-1.f,1.f}){
            float z=12.43f*s;
            float top=s<0?high-2.43f:high+2.163f;
            V start{centre,0,z};
            site.tube(p(start),p(start+Y*(top-.62f)),5.473f,Kind::Tank,Steam);
            site.tube(p(start+Y*(top-.62f)),p(start+Y*top),5.912f,Kind::Tank,Intake);
            for(int j=0;j<12;j++){
                float theta=tau*j/12.f;
                V out=X*cosf(theta)+Z*sinf(theta);
                auto b=dock.b*Basis::along(out);
                V q=start+out*5.486f;
                site.clad(p(q),{.532f,top-.534f,.422f},F::Fired,b);
                if(j%2==1&&near){
                    site.trough(p(start+out*5.145f+Y*top),2.711f,.962f,.581f,b,1.742f,.853f);
                    if(j%3==0)site.tree(p(start+out*3.217f+Y*top),rng.range(3.5f,7.774f),s>0,dock.b);
                }
            }
            // Two external links to the tree caps flank the opening of
            // the middle silo, leaving the rising air column unobstructed.
            V a{-9.443f,high,s*2.681f},b{-11.061f,top,s*10.289f};
            auto slope=Basis::along(b-a);
            site.box(p((a+b)*.5f-slope.y*.211f),{3.317f,.422f,len(b-a)},Kind::Cladding,unsigned(F::Wood),dock.b*slope);
            rail(a+X*1.411f,b+X*1.411f);
            for(int i=0;i<3;i++){
                float h=(i+.4f)*.29f*top;
                site.tube(p(start+Y*h),p(start+Y*(h+.263f)),5.641f,Kind::Pipe,i%2?Steam:Reverse);
            }
        }
        // Both a wind-assisted way up and a delivery cage feed this
        // gantry. A gantry roof can be reached from either tree crown.
        constexpr float load=5.841f;
        cage({20.814f,load,0},high);
        mass({-11.133f,high-.543f,-3.14f},{18.937f,high,3.14f},F::Copper);
        mass({15.483f,load-.628f,-3.275f},{18.943f,load,3.273f},F::Terrazzo);
        for(float s:{-1.f,1.f}){
            float z=s*2.814f;
            rail({-7.28f,high,z},{18.746f,high,z});
            climb({17.234f,0,s*16.244f},{17.234f,load,s*3.275f},3.28f,3);
            climb({-6.852f,.126f-ward.deck,s*24.91f},{-6.852f,0,s*(s>0?18.513f:18.724f)},4.26f,1);
            for(float x:{-7.944f,16.149f}){
                slab(x,high-.486f,z,.75f,high-.486f,.911f,F::CastIron);
                spar({x,high-6.823f,z},{x-sign(x)*5.73f,high-.71f,z},.578f,.514f,F::Zinc);
            }
            // The overhead flour pipe doubles as a rail on the return.
            slab(3.74f,high-.491f,z,28.472f,.728f,.519f,F::Indigo);
            pipe({-8.622f,high-1.56f,z},{16.22f,high-1.56f,z},.553f);
            if(near)for(int i=0;i<8;i++){
                float x=-8.23f+3*i;
                spar({x,high-1.079f,z},{x+2.96f,high-2.592f,z},.187f,.17f,F::Copper);
            }
            slab(3.748f,high-2.388f,z,24.914f,.273f,.254f,F::CastIron);
        }
        // Millers cross from the drying floor to the freight cage above
        // the flood door. Either stair cuts straight up from the valley.
        mass({-9.83f,load-.483f,-2.492f},{15.483f,load,2.492f},F::Plank);
        for(float s:{-1.f,1.f}){
            climb({-5.373f,0,s*15.631f},{-5.373f,load,s*2.492f},3.556f,3);
            rail({6.952f,load,s*2.273f},{15.386f,load,s*2.273f});
            rail({-9.611f,load,s*2.288f},{-7.392f,load,s*2.288f});
            slab(2.788f,load-.454f,2.211f*s,24.918f,.564f,.396f,F::CastIron);
            // The canopy shelters the weighing screens and upper queue.
            float at=2.312f*s;
            for(float x:{-2.817f,1.425f,6.632f}){
                bool mullion=x>0&&x<2.32f;
                slab(x,10.456f,at,.466f,mullion?10.456f-load:10.456f+ward.deck+.87f,.38f,F::Zinc);
                if(!mullion)slab(x,1.168f,at,.753f,ward.deck+1.843f,.813f,F::StoneCap);
                spar({x,8.673f,at},{x+1.57f,10.131f,at},.253f,.26f,F::Wood);
                if(near)slab(x,9.949f,at,.684f,.27f,.62f,F::Copper);
            }
            slab(1.892f,10.416f,at,14.773f,.436f,.595f,F::Wood);
            slab(-.648f,9.994f,at,3.874f,4.162f,.237f,F::Fired);
            screen({-.708f,6.454f,2.441f*s},Z*s,3.484f,3.091f);
            slab(3.953f,6.788f,at,4.766f,.958f,.477f,F::Plaster);
            if(near)herb({3.874f,6.788f,at},4.146f,s,.941f);
            // The shutter runs up into a roller, with a hopper above it.
            float h=load-.551f;
            pipe({-2.393f,4.158f,.454f*s},{2.393f,4.158f,.454f*s},.294f,Intake);
            spar({s*2.189f,3.927f,0},{s*3.461f,h,0},1.436f,.282f,F::CastIron);
            for(float x:{-2.83f,6.61f})
                spar({x,2.843f,at},{x+1.826f,h-.353f,at},.343f,.314f,F::Fired);
            if(!near)continue;
            for(float x:{-2.156f,2.156f}){
                pipe({x,4.05f,.458f*s},{x,h,.458f*s},.113f);
                pipe({x-.141f,4.159f,.454f*s},{x+.136f,4.159f,.454f*s},.368f,Reverse);
            }
        }
        slab(0,load-.403f,0,4.215f,1.395f,.683f,F::Wood);
        slab(1.614f,10.641f,0,16.382f,.424f,6.374f,F::Zinc);
        for(float s:{-1.f,1.f}){
            spar({1.614f,12.831f,0},{1.614f,10.542f,s*3.54f},16.774f,.314f,F::Glazed);
            slab(1.612f,10.617f,s*3.526f,17.116f,.392f,.428f,F::Copper);
        }
        slab(1.612f,13.053f,0,17.014f,.42f,.522f,F::CastIron);
        // Two bent chutes tie the low building to the overhead conveyors.
        for(float x:{-.542f,4.825f}){
            pipe({x,12.931f,0},{x,high-1.954f,0},.739f,Intake);
            pipe({x,high-2.44f,0},{x+2.314f,high-.716f,0},.77f);
            for(float h=13.118f;h<high-1.921f;h+=3.472f){
                pipe({x,h,0},{x,h+.189f,0},.833f,Reverse);
                if(near&&h+3.472f>high-1.921f)
                    spar({x,h+.127f,.72f},{x,high-1.653f,2.814f},.127f,.115f,F::CastIron);
            }
        }
        site.ch.halls.push_back({p(.79f,5.19f,0),{8.327f,6.83f,3.331f},{.322f,.194f,.103f},.445f});
        site.ch.halls.push_back({p(centre,high*.5f,0),{6.021f,high*.5f+.5f,6.034f},{.475f,.351f,.208f},.939f});
    }
    // Both sides of a fanlight have a physical face. Its outline follows
    // the same ellipse as the barrel vault at each viewing distance.
    void fanlight(float z,float spring,float r,float h){
        int n=site.level<2?14:8;
        V mid{0,spring,z};
        auto rim=[&](int i){
            float a=pi*i/n;
            return V{r*cosf(a),h*sinf(a),0};
        };
        for(float side:{-1.f,1.f}){
            V origin=mid+Z*(side*.251f);
            for(int i=0;i<n;++i){
                int j=side>0?i:n-i;
                V a=rim(j),b=rim(j+int(side));
                auto face=[&](V l,V m,V r,F f){
                    site.ch.shapes.push_back(Solid::face(p(origin+l),p(origin+m),p(origin+r),Kind::Cladding,unsigned(f)));
                };
                face(zero,a*.63f,b*.63f,F::Opal);
                face(a*.63f,a,b,F::Glazed);
                face(a*.63f,b,b*.63f,F::Glazed);
                if(!near)continue;
                V c=origin+Z*(side*.061f);
                spar(c,c+a,.163f,.164f,F::Copper);
                spar(c+a*.63f,c+b*.63f,.232f,.265f,F::CastIron);
            }
        }
    }
    void settlingHall(){
        site.ch.name="Sediment Hall";
        float high=13.161f+ward.storeys*2.18f;
        float rise=rng.range(9.33f,13.97f);
        constexpr float half=21.34f,front=18.934f;
        foundation(-21.327f,-2.32f,-18.84f,18.84f,F::Tile,true);
        foundation(15.487f,21.32f,-18.88f,18.88f,F::Shale,true);
        vault(0,high,0,half,rise,2*front+1.337f,F::Plaster);
        for(float sign:{-1.f,1.f}){
            float z=front*sign;
            fanlight(z,high,half,rise);
            slab(0,high,z,2*half,.693f,1.214f,F::Copper);
            slab(0,high-.626f,z,2*half,high-10.73f,.819f,F::Basalt);
            for(float x:{-19.32f,-13.38f,-7.449f,-1.548f,4.357f,10.268f,16.178f}){
                slab(x,high-.767f,z,3.171f,high-11.611f,1.024f,F::Opal);
                if(near)slab(x,high-1.124f,z,.317f,high-11.775f,1.071f,F::Mullion);
            }
            slab(0,10.281f,z,42.562f,2.275f,.847f,F::Indigo);
            for(float face:{-1.f,1.f})site.prop(Monument::Watermark,p(0,9.144f,z+face*.425f),
                dock.b*Basis::along(face*Z),1.179f,{42.11f,float(ward.bays),0});
            // There is a separate mouth for the bypass stream. The
            // outer flanks stay open to the bridle paths behind the wall.
            slab(-4.034f,8.119f,z,2.093f,11.42f+ward.deck,1.737f,F::Basalt);
            slab(-12.962f,8.16f,z,14.667f,1.878f,1.47f,F::Fired);
            slab(2.737f,8.19f,z,.799f,12.f+ward.deck,1.564f,F::Zinc);
            slab(14.183f,8.24f,z,1.829f,13.76f,1.62f,F::Basalt);
            for(float x:{-12.582f,-18.61f}){
                slab(x,6.63f,z,1.482f,9.7f+ward.deck,1.371f,F::Glazed);
                slab(x,6.233f,z,2.12f,.476f,1.943f,F::Copper);
            }
            slab(-12.902f,8.149f,z,16.927f,.943f,2.486f,F::StoneCap);
            slab(8.979f,8.157f,z,24.724f,.868f,2.429f,F::StoneCap);
            slab(.114f,7.445f,z,7.218f,1.878f,1.829f,F::CastIron);
            for(float x:{-4.12f,2.817f,14.37f})
                slab(x,7.763f,z,x>4?2.331f:2.004f,.732f,2.393f,F::Warm);
            // A deep pier wall, broken for the elevated inspection walks.
            float x=sign*half;
            slab(x,high,0,1.278f,high+ward.deck+4.8f,38.877f,F::Basalt);
            for(int k=-2;k<=2;k++){
                float q=k*7.82f;
                slab(x,high-.154f,q,2.58f,high+.7f,2.392f,F::StoneCap);
                slab(x,high-.483f,q,3.011f,.982f,3.278f,F::CastIron);
                if(!near)continue;
                pipe({x-sign*1.241f,.79f,q},{x-sign*1.241f,high-1.431f,q},.377f);
                for(float y:{2.671f,8.483f,14.77f}){
                    V a{x-sign*1.241f,y,q};
                    pipe(a,a+Y*.236f,.492f,Reverse);
                }
            }
            climb({-8.631f,-ward.deck-.19f,sign*23.841f},{-8.631f,0,sign*18.84f},4.448f,1);
            climb({17.093f,-ward.deck-.076f,sign*23.662f},{17.093f,0,sign*18.88f},3.877f,2);
        }
        for(int j=-2;j<=2;j++){
            float z=j*7.82f;
            vault(0,high-.291f,z,half-.78f,rise-.54f,1.348f,F::CastIron);
        }
        // The baffle is the wall run. It continues below the low water
        // line, and a pair of steps alongside the rill lead back out.
        float lip=ward.gap;
        mass({-4.648f,-ward.deck-.74f,-lip-.314f},{ward.sluice,5.792f,lip+.314f},F::Gauge);
        slab(-3.322f,6.071f,0,2.917f,.295f,2*lip+1.279f,F::Copper);
        for(float sign:{-1.f,1.f}){
            float z=sign*(lip+.091f);
            slab(-2.918f,5.681f,z,1.424f,6.28f,.737f,F::Fired);
            // Level access from the open channel if a crossing is short.
            climb({5.922f,-ward.deck+.083f,sign*.29f},{5.922f,0,sign*lip},3.423f,0);
            mass({2.32f,-.41f,sign>0?lip:-11.37f},{7.746f,0,sign>0?11.37f:-lip},F::Glazed);
            for(float x:{2.876f,7.141f})for(float t:{lip+.61f,10.778f})mooring(x,t*sign,-.362f,.52f);
            rail({7.449f,0,sign*(lip+.441f)},{7.449f,0,sign*11.211f});
            for(int i=0;i<3;i++){
                float y=1.294f+.766f*i;
                pipe({-4.429f,y,z+sign*.313f},{-2.863f,y,z+sign*.313f},.148f);
            }
            // Overflow at the downstream foot of the baffle.
            site.box(p(-1.874f,-.549f,sign*.93f),{.497f,.521f,1.436f},Kind::Channel,Steam,dock.b);
            site.box(p(-1.668f,-.521f-ward.deck*.5f,sign*.93f),{.23f,ward.deck-.35f,1.413f},Kind::Channel,0,dock.b);
        }
        // Clear-span catwalk on the filter bed. A zigzag of public
        // galleries runs high up both side walls, behind the ribs.
        constexpr float y=7.943f;
        climb({-8.54f,0,10.654f},{-8.54f,y,-6.627f},4.221f,3);
        climb({17.862f,0,10.654f},{17.862f,y,-6.627f},3.883f,3);
        mass({-20.771f,y-.648f,-11.438f},{20.716f,y,-6.627f},F::Zinc);
        rail({-20.183f,y,-11.186f},{19.938f,y,-11.186f});
        rail({-6.2f,y,-6.811f},{15.703f,y,-6.811f});
        climb({-14.657f,y,-6.627f},{-14.657f,y*2,10.554f},4.245f,3);
        mass({-20.711f,2*y-.639f,10.554f},{20.594f,2*y,14.83f},F::Glazed);
        rail({-20.184f,2*y,14.619f},{20.071f,2*y,14.619f});
        rail({-12.34f,2*y,10.783f},{15.42f,2*y,10.783f});
        for(float x:{-18.36f,18.317f}){
            slab(x,2*y,.118f,3.49f,.623f,20.872f,F::Zinc);
            rail({x-sign(x)*1.523f,2*y,-10.f},{x-sign(x)*1.523f,2*y,10.354f});
        }
        for(int j=0;j<2;j++){
            float h=(j+1)*y;
            float z=j?12.71f:-9.074f;
            for(float s:{1.f,-1.f}){
                slab(-.031f,h-.599f,z+s*1.878f,41.72f,.779f,.398f,F::CastIron);
                spar({17.223f*s,h-6.974f,z},{10.133f*s,h-.743f,z},.631f,.746f,F::CastIron);
                slab(17.792f*s,h-.574f,z,1.426f,h-.574f,1.672f,F::Basalt);
            }
        }
        for(int k=-1;k<=1;k++){
            float z=k*5.943f;
            site.tube(p(-16.13f,0,z),p(-16.13f,1.21f,z),2.613f,Kind::Tank,Steam);
            site.tube(p(-16.13f,1.21f,z),p(-16.13f,1.284f,z),2.29f,Kind::Channel,Steam);
        }
        Enclosure room{p(0,high*.468f,0),{half+.211f,high*.563f+4.77f,front+.49f},{.066f,.184f,.239f},.982f};
        room.settling=true;
        room.outlet=p(-16.13f,1.284f,0);
        site.ch.halls.push_back(room);
    }
    void cooperage(){
        site.ch.name="Stave Water";
        // Ten moving buckets feed the mash tuns. The inlet and the wet
        // passage are open at all times, even with the wheel stopped.
        constexpr float axle=4.221f;
        float radius=5.727f+.153f*ward.bays;
        float top=radius*2-ward.deck+Noria::offset;
        float mid=top-radius-.5f*Noria::tray.y;
        int hand=int(ward.bank);
        V boss=p(axle,mid,0);
        site.ch.wheels.push_back({boss,radius,-hand,hand,
                                  (u32(ward.key)&0xffffff00u)|128u});
        site.tube(boss-dock.b.x*1.13f,boss+dock.b.x*.336f,1.053f,Kind::Power,Intake);
        for(float s:{-1.f,1.f}){
            V cap{3.371f,mid,0},foot{3.371f,-ward.deck-.941f,4.725f*s};
            spar(cap,foot,.612f,.85f,F::CastIron);
            spar(cap,{3.371f,top-.7f,s*3.284f},.438f,.614f,F::Copper);
            pipe({3.369f,top,s*4.997f},{3.369f,-ward.deck-.132f,s*4.997f},.27f);
        }
        slab(3.371f,top-.332f,0,.751f,.316f,11.81f,F::Zinc);
        site.box(p(3.376f,top-.198f,0),{.694f,.296f,11.562f},Kind::Channel,0,dock.b);
        for(float s:{-1.f,1.f})slab(3.364f+s*.37f,top+.067f,0,.094f,.426f,11.871f,F::Copper);
        foundation(-22.48f,-2.32f,-17.627f,17.626f,F::Fired,true);
        foundation(15.646f,21.639f,-15.037f,15.3f,F::Wood);
        // One bank contains the vat house. Short, full-width stairs
        // rise through the gaps between the vessels and the barrel racks.
        float y=top*.5f;
        for(float s:{-1.f,1.f}){
            float z=s*11.549f;
            V start{-15.941f,0,z};
            float size=s>0?4.91f:4.384f;
            float h=s>0?top+2.282f:top;
            site.tube(p(start),p(start+Y*h),size,Kind::Cask,1);
            site.tube(p(start+Y*h),p(start+Y*(h+.13f)),size-.491f,Kind::Channel,Steam);
            for(int i=0;i<3;i++){
                V ring=start+Y*lerp(.723f,h-.766f,.5f*i);
                site.tube(p(ring),p(ring+Y*.308f),size+.171f,Kind::Pipe,Intake);
            }
            for(float x:{-10.462f,-2.956f,17.223f}){
                float floor=x>0?-.26f:0;
                slab(x,top-.49f,z,.691f,top-.49f-floor,.723f,F::CastIron);
                for(float t:{-.29f,.29f}){
                    if(near)pipe({x+t,.027f,z+.441f},{x+t,top-.583f,z+.441f},.096f);
                }
            }
            mass({-12.68f,top-.54f,z-1.979f},{19.859f,top,z+1.979f},F::Plank);
            // The open side of the receiving deck faces the wheel.
            rail({-11.881f,top,z+s*1.817f},{19.583f,top,z+s*1.817f});
            rail({-2.376f,top,z-s*1.801f},{4.511f,top,z-s*1.801f});
            rail({9.111f,top,z-s*1.801f},{15.744f,top,z-s*1.801f});
            for(float k:{1.f,-1.f}){
                float depth=z+k*1.63f;
                slab(3.52f,top-.478f,depth,31.481f,.69f,.479f,F::CastIron);
                for(float x:{-2.847f,17.035f})
                    spar({x,top-4.478f,z},{x-sign(x)*4.166f,top-.732f,depth},.366f,.444f,F::Copper);
            }
            climb({-5.333f,-ward.deck-.14f,s*23.264f},{-5.333f,0,s*17.626f},3.968f,2);
        }
        // A broad landing between the return flights connects to the
        // racks even when the buckets are half way between floors.
        float z=11.549f;
        slab(-6.871f,y,z,7.956f,.536f,4.516f,F::Tile);
        rail({-10.21f,y,z+2.081f},{-3.137f,y,z+2.081f});
        climb({-4.808f,0,-4.804f},{-4.808f,y,z-2.258f},3.372f,3);
        climb({-8.181f,y,z-2.258f},{-8.181f,top,-z+1.979f},3.372f,3);
        // The long face of the cooperage doubles as a wall-run above the
        // staves. The waterwheel serves both unloading aprons.
        mass({-21.977f,0,-5.461f},{-18.524f,top+1.833f,5.491f},F::Plank);
        mass({-18.524f,y-.511f,-5.828f},{-10.033f,y,5.691f},F::Warm);
        mass({-18.524f,top-.523f,-5.841f},{-10.151f,top,5.681f},F::Zinc);
        mass({-12.63f,top-.514f,-9.57f},{-10.15f,top,-5.841f},F::Zinc);
        mass({-12.63f,top-.494f,5.681f},{-10.15f,top,9.57f},F::Zinc);
        for(float d:{-5.314f,0.f,5.317f}){
            slab(-10.863f,top-.421f,d,.412f,top-.421f,.427f,F::Copper);
            if(near)spar({-10.773f,y-2.831f,d},{-13.048f,y-.427f,d},.183f,.226f,F::Wood);
        }
        int rows=near?2:1;
        for(int floor=0;floor<2;floor++){
            screen({-18.51f,floor*y+.212f,0},X,9.263f,y-.964f);
            for(int j=0;j<7;j++){
                float z=(j-3)*1.468f;
                if((j+floor+ward.bays)%6==0)continue;
                for(int k=0;k<rows;k++){
                    V a{-17.223f,floor*y+k*1.584f,z};
                    site.tube(p(a),p(a+Y*1.584f),.668f,Kind::Cask,j%2);
                }
            }
        }
        // Twin tubes lead to the narrow side of the shutter housing.
        for(float s:{-1.f,1.f}){
            float z=s*.427f;
            pipe({-17.862f,4.531f,z},{3.531f,4.531f,z},.356f);
            for(int k=0;k<5;k++){
                V a{-17.764f+k*4.883f,4.531f,z};
                pipe(a,a+X*.261f,.429f,Reverse);
            }
        }
        slab(17.867f,top,0,4.352f,.451f,19.14f,F::Wood);
        rail({19.791f,top,-9.725f},{19.791f,top,9.725f});
        for(int k=0;k<4;k++){
            float z=-7.011f+k*4.87f;
            slab(19.842f,top-.398f,z,.631f,top-.398f,.522f,F::CastIron);
            if(near)screen({20.182f,.228f,z-.211f},X,3.442f,3.163f);
        }
        mass({19.633f,0,-9.53f},{20.178f,top-.414f,9.486f},F::Stucco);
        for(float z:{-12.541f,12.541f}){
            float side=sign(z);
            climb({17.791f,-ward.deck-.134f,19.15f*side},{17.791f,0,z+side*2.71f},3.383f,1);
        }
        site.ch.halls.push_back({p(-14.34f,top*.416f,0),{7.918f,top*.629f,6.4f},{.468f,.235f,.107f},.686f});
    }
    void build(){
        quay();
        switch(ward.trade){
            case Ward::Fish:crossing(F::Plank);iceHouse();break;
            case Ward::Vats:cooperage();break;
            case Ward::Paper:pressHouse();break;
            case Ward::Nursery:hotHouse();break;
            case Ward::Granary:grain();break;
            case Ward::Filter:settlingHall();break;
            default:break;
        }
    }
};
} // namespace gs
