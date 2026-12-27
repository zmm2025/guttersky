#pragma once
#include "drydock.hpp"

namespace gs {

// Water from the tide gate runs alongside the old rope walk. A continuous
// wooden towpath sits below the masonry wharf, with steps at each crossing.
struct Chandlers:Drydock {
    static constexpr float water=-19.21f, tow=-18.636f;
    static constexpr float quay=-7.226f, shop=2.274f, walk=11.774f;
    Rng stores;
    explicit Chandlers(Borough& block):Drydock{block},stores{block.ch.key+21771}{}
    void post(V foot,float w,float high,F color){
        b.clad(foot,{w,high-foot.y,w},color);
    }
    void hoop(V a,float w,float h){
        b.tube(a,a+Y*h,w,Kind::Pipe,Reverse);
        b.tube(a+Y*(h-.159f),a+Y*(h+.028f),w+.091f,Kind::Pipe,Steam|Branch);
    }
    static float bend(float x){
        return 2.671f*sinf(.0431f*x)+1.176f*sinf(.083f*x+.893f);
    }
    float bank(float x,float k)const{
        float u=x+bay*80.f;
        return bend(u)+k*(7.369f+1.688f*cosf(.0615f*u+1.871f)+2.128f*ease(32.f,5.f,fabsf(u-78.314f)));
    }
    void canal(){
        int parts=20;
        for(float k:{-1.f,1.f}){
            auto stairs=[&](int i){
                if(bay<0)return k<0?(i==1||i==12):(i==5||i==14);
                if(!bay)return k<0?(i==6||i==15):(i==5||i==15);
                return k<0?(i==2||i==15):(i==7||i==14);
            };
            // Recess the stairs into the retaining wall. The towpath runs
            // unbroken below them and the lower step starts clear of boats.
            auto mouth=[&](float x){return bank(x,k)+k*2.688f;};
            auto coast=[&](int first,int n,float back=0.f){
                if(!n)return;
                gallery(n,[&](float t){
                    float x=(first+n*t)*4.f-40.f;
                    return std::pair{V{x,street,back?back:mouth(x)},V{x,street,40*k}};
                },street,6.211f,bay<0?F::Shale:bay>0&&k>0?F::Warm:F::Terrazzo,F::Fired);
            };
            int first=0;
            for(int j=0;j<parts;j++)if(stairs(j)){
                float x=j*4.f-38.f;
                float z=(mouth(x-2)+mouth(x+2))*.5f;
                float lip=z+k*5.482f;
                coast(first,j-first);
                coast(j,1,lip);
                first=j+1;
                slab(x-2,x+2,k<0?lip:z-1.01f,k<0?z+1.01f:lip,tow-.086f,2.773f,F::Basalt);
                b.steps({x,tow,z},{x,street,lip},4.004f);
                if(close()){
                    V face={x-1.941f,tow+.942f,z+k*.62f};
                    lamp(face,{.234f,.342f,.35f},true);
                }
            }
            coast(first,parts-first);
            gallery(parts,[&](float t){
                float x=t*80-40.f;
                return std::pair{V{x,tow,bank(x,k)},V{x,tow,mouth(x)}};
            },tow,.723f,F::Plank,F::Wood);
            for(int j=0;j<parts;j++){
                if(stairs(j))continue;
                float x=4.f*j-40.f;
                V a={x,street,mouth(x)};
                V d={x+4.f,street,mouth(x+4)};
                float dx=bay==0?-7.f:bay<0?9.f:-15.f;
                if(close()){
                    truss(lerp(a,d,.013f)+Y*.073f,lerp(a,d,.987f)+Y*.073f,.447f,.146f,F::StoneCap);
                    if(imod(j+bay,4)==0&&!stairs(j-1)){
                        V root={x,water-.613f,bank(x,k)+k*.426f};
                        hoop(root,.217f,2.085f);
                        if(j%3==0)b.lamp(a+Z*(2.39f*k),-k*Z,4.844f,4.914f);
                    }
                }
                if(fabsf(x-dx)<6||fabsf(x+26.5f)<6||fabsf(x-24)<6)continue;
                if((j+bay)%3==0)rail(lerp(a,d,.051f)+Z*(.224f*k),lerp(a,d,.949f)+Z*(.224f*k),.819f);
            }
        }
        for(int j=0;j<parts;j++){
            float x=j*4.f-40;
            auto q=[&](float u,float k){return V{u,water,bank(u,k)};};
            V a=q(x,-1),c=q(x+4,1);
            for(auto f:{Solid::face(a,q(x,1),c,Kind::Channel,Plain),
                        Solid::face(a,c,q(x+4,-1),Kind::Channel,Plain)})
                b.ch.shapes.push_back(f);
        }
        for(float k:{-1.f,1.f})for(float j:{-1.f,1.f}){
            post({j*24.381f,-123.f,k*24.249f},4.972f,street-6.211f,F::Basalt);
            if(b.level<3)truss({j*24.381f,-39.031f,k*24.249f},{j*10.312f,-22.6f,k*24.249f},2.266f,2.617f,F::CastIron);
        }
    }
    void bow(float x,float wide,float high,float rise,bool main){
        float lo=bank(x,-1)-4.29f,hi=bank(x,1)+4.29f;
        if(main){lo=-16.81f;hi=16.81f;}
        auto deck=[&](float t){return V{x,high,lerp(lo,hi,t)};};
        slab(x-.5f*wide,x+.5f*wide,lo,hi,high,.766f,F::Zinc);
        int n=b.level>=2?10:20;
        for(float k:{-1.f,1.f}){
            auto q=[&](float t){
                V edge=deck(t)+X*(k*(wide*.5f-.19f));
                return edge+Y*(rise*t*(1-t)*4.f+.58f);
            };
            for(int i=0;i<n;i++){
                float t=float(i)/n,u=float(i+1)/n;
                V a=q(t),c=q(u);
                truss(a,c,.397f,.452f,main?F::Fired:F::CastIron);
                if(b.level>1)continue;
                V btm={a.x,high-.178f,a.z};
                if(i%2==0){
                    truss(btm,a,.219f,.202f,F::Copper);
                    if(i>0)truss(a,V{a.x,high,q(float(i+(i<10?2:-2))/n).z},.121f,.116f,F::CastIron);
                }
            }
            if(main){
                V a=deck(k<0?0:1),c=a+Z*(k*14.315f);
                b.clad(c-Y*1.441f,{wide-.772f,1.423f,1.496f},F::CastIron);
                if(close()){
                    b.box(a+Y*3.514f,{wide-.541f,1.514f,.329f},Kind::Cladding,unsigned(F::CastIron));
                    b.prop(Monument::Registry,a+Y*3.384f+Z*.189f*k,Basis::along(k*Z),.864f,{0,3});
                }
            }else{
                // The masonry feet sit under the two arch ribs. Leave
                // a straight opening between them at each end.
                for(float t:{.048f,.952f}){
                    V end=deck(t)+X*(k*(wide*.5f-.137f));
                    post(end-Y*3.607f,.819f,high+.992f,F::Fired);
                }
                rail(q(.126f)-Y*(rise*.392f),q(.874f)-Y*(rise*.392f),.446f);
            }
        }
        if(!main)return;
        for(int i=0;i<5;i++){
            V a=deck(i*.25f);
            for(float k:{-1.f,1.f}){
                V p=a+X*(k*(wide*.5f-.19f));
                b.tube(p-Y*.078f,p+Y*4.783f,.177f,Kind::Pipe,Steam|Branch);
            }
            truss(a+Y*4.753f-X*(wide*.5f),a+Y*4.753f+X*(wide*.5f),.319f,.272f,F::Wood);
            if(i%2==1)b.box(a+Y*4.256f,{1.847f,.349f,.461f},Kind::Lamp,Shelter|Branch);
        }
        for(float k:{-1.f,1.f}){
            V a=deck(0)+X*(wide*.418f*k),q=deck(1)+X*(wide*.418f*k);
            rail(a,q,.981f);
        }
    }
    void spire(V base,float r,float height,bool chimney){
        int n=b.level>=2?8:14;
        V top=base+Y*height;
        auto ring=[&](int i){return rotate(X,Y,tau*i/n);};
        b.tube(base-Y*.427f,base+Y*.437f,r+.268f,Kind::Pipe,Steam|Branch);
        for(int j=0;j<n;j++){
            V a=ring(j),d=ring(j+1);
            V u=base+a*r,v=base+d*r;
            if(chimney){
                quad(u,v,top+d*r*.682f,top+a*r*.682f,F::Fired);
                if(b.level<2)truss(u,top+a*r*.682f,.182f,.264f,F::Zinc);
            }else{
                facet(u,v,top,j%4==1?F::Zinc:F::Copper);
                if(close())truss(u,top,.185f,.163f,F::CastIron);
            }
        }
        if(chimney){
            b.tube(top-Y*1.384f,top,r*.787f,Kind::Pipe,Reverse);
            if(b.level<3)b.turbine(top+Y*.035f,Y,r*.71f);
        }else{
            b.tube(top-Y*1.79f,top+Y*3.511f,.211f,Kind::Pipe,Steam|Branch);
            b.box(top+Y*2.793f,{.437f,.719f,.511f},Kind::Lamp,Shelter|Branch);
        }
    }
    // A recessed row of freight doors, rather than a flat ribbon of
    // glazing. The brick webs take the projecting iron loading rails.
    void loft(float l,float r,float k,float frontZ,float back,int tiers,int tint,bool high){
        float depth=back-frontZ,width=r-l;
        float height=shop-quay;
        V face=-k*Z;
        Basis f=Basis::along(face);
        float top=quay+height*tiers,foot=street+5.114f;
        V base={(l+r)*.5f,street,frontZ*k};
        V mid=base-face*(depth*.5f);
        // Open work bays below the loading floor.
        b.clad(base-face*(depth*.5f+1.789f),{width,5.114f,depth-3.578f},F::Fired);
        for(int j=0;j<3;j++){
            float span=width/3;
            V door=base+X*((j-1)*span);
            b.clad(door-X*(span*.5f-.516f)-face*1.34f,{.926f,5.114f,2.68f},F::Fired);
            if(close()){
                V p=door-face*3.578f+X*.296f;
                if(j==1)stall(p,face,span-1.423f,4.897f,tint==2?7:20,tint);
                else b.prop(Monument::Shutter,p,f,4.981f,{span-1.412f,0,0});
            }
        }
        b.clad(base+X*(width*.5f-.421f)-face*1.34f,{.842f,5.114f,2.681f},F::Fired);
        b.clad(mid+Y*5.114f,{width,top-foot,depth},F::Fired);
        V upper=mid+Y*5.114f;
        if(b.level<3){
            front(upper-face*depth*.5f,Basis::along(-face),width,top-foot,2*tiers+1,tint+3,false);
            for(float side:{-1.f,1.f})
                front(upper+X*(width*.5f*side),Basis::along(side*X),depth,top-foot,2*tiers+1,tint+2,false);
        }
        int count=std::max(3,int(width/5.71f));
        float span=width/count;
        for(int i=0;i<count;i++){
            float x=l+(i+.5f)*span;
            V q={x,foot,k*frontZ};
            b.clad(q+face*.237f-X*(span*.5f-.342f),{.624f,top-foot,.592f},F::Fired);
            if(b.level>=2){
                b.clad(q+face*.127f+X*.263f+Y*1.275f,{span-1.431f,top-foot-2.244f,.148f},F::Mullion);
                continue;
            }
            b.prop(Monument::Loft,q+X*.236f,f,top-foot,{span-.617f,float(2*tiers+1),float(tint+i)});
        }
        for(int j=0;j<=tiers;j++){
            float y=quay+height*j;
            V rim=base+Y*(y-street);
            float balcony=j==tiers?.793f:high?2.687f:1.514f;
            b.clad(rim-Y*.382f+face*balcony*.5f,{width+.148f,.382f,balcony},j%2?F::Copper:F::Zinc);
            if(!close()||j==tiers)continue;
            for(float t:{1.f,-1.f}){
                V edge=rim+face*(balcony-.144f);
                rail(edge+X*(width*t*.069f),edge+X*(width*t*.31f));
            }
            for(int i=0;i<count;i++){
                V a=rim+X*((i+.5f)*span-width*.5f);
                truss(a-Y*1.887f,a+face*(balcony-.114f)-Y*.489f,.252f,.252f,F::CastIron);
            }
        }
        b.clad({mid.x,top-.427f,mid.z},{width+.382f,.452f,depth+.262f},F::Zinc);
        float x=(k<0?l+5.47f:r-5.47f);
        if(high){
            V turret={x,top,k*(frontZ+4.893f)};
            b.clad(turret,{7.746f,5.644f,7.478f},F::Fired);
            b.clad(turret+Y*5.644f,{8.252f,.559f,7.936f},F::Copper);
            spire(turret+Y*6.203f,5.735f,15.703f,false);
            if(close())for(float side:{-1.f,1.f}){
                b.clad(turret+face*3.787f+X*(2.487f*side)+Y*.644f,{1.143f,3.973f,.182f},F::Mullion);
            }
        }else{
            spire({x,top,k*(back-4.763f)},2.994f,14.184f,true);
        }
    }
    // Rising around the air well, the inside rail always faces the core.
    // A flat sector in each turn connects to the respective warehouse.
    void coil(float x,float k,int count){
        constexpr float radius=5.167f;
        V axis={x,0,k*29.072f};
        int n=b.level>=2?24:48;
        float top=quay+(count-1)*(shop-quay);
        b.tube(axis+Y*street,axis+Y*(top+.961f),1.678f,Kind::Pipe,Steam|Branch);
        Road road;
        road.marks=Laundry|Shop|Shelter;
        road.kind=Kind::Bend;road.half=1.937f;road.thick=.469f;
        for(int i=0;i<=count*n;i++){
            int r=std::min(count-1,i/n);
            float t=float(i-r*n)/n;
            float base=r==0?street:quay+(shop-quay)*(r-1);
            float h=quay+(shop-quay)*r;
            float y=lerp(base,h,sat((t-.092f)/.816f));
            V away=-k*Z*cosf(tau*t)+X*sinf(tau*t);
            V tangent=norm(X*cosf(tau*t)+k*Z*sinf(tau*t));
            if(t>.092f&&t<.908f)tangent+=Y*((h-base)/(tau*radius*.816f));
            Section node{axis+Y*y+away*radius,Basis::along(tangent)};
            road.points.push_back(node);
            if(i==n*count||b.level>=3)continue;
            if(i%(n/8)==0){
                V joint=axis+Y*(y-1.775f);
                truss(joint+away*1.445f,node.p+away*1.617f-Y*.714f,.373f,.319f,F::Copper);
                b.tube(joint,joint+Y*.471f,1.842f,Kind::Pipe);
            }
            if(!close()||i<2||i%2)continue;
            auto& prev=road.points[i-2];
            V a=prev.point(-k*1.755f,0),u=node.point(-k*1.755f,0);
            truss(a+Y*.917f,u+Y*.917f,.118f,.156f,F::Copper);
            if(i%4==0)post(a,.124f,a.y+.914f,F::CastIron);
        }
        road.finish();
        b.ch.roads.push_back(std::move(road));
        for(int i=0;i<count;i++){
            float y=quay+(shop-quay)*i;
            float l=-15.978f,r=4.922f;
            if(i>(k>0?2:3))l=-11.362f;
            if(i>(k>0?4:2))r=2.854f;
            slab(l,r,k>0?16.81f:-22.683f,k>0?22.683f:-16.81f,y+.094f,.551f,i?F::Plank:F::Zinc);
            if(i==0)continue;
            rail({l+.572f,y,17.f*k},{r-.5f,y,17.f*k},1.009f);
            for(float sign:{-1.f,1.f}){
                V p={x+sign*6.431f,y,21.47f*k};
                truss(p-Y*3.469f-Z*(.132f*k),p-Y*.614f-Z*(4.352f*k),.431f,.543f,F::Wood);
            }
        }
    }
    // The dye house hauled the heavy rolls up an incline from the
    // water. The cast-iron head frame spans the wide turning bay behind
    // the shop, one floor below the rope walk.
    void incline(){
        constexpr float apron=-3.614f,top=2.929f;
        V foot={36.658f,street,14.528f},crown={36.658f,apron,33.614f};
        slab(34.363f,43.629f,33.614f,38.781f,apron,.728f,F::Plank);
        V across=X*2.295f;
        V heel=foot+Z*2.594f+Y*.832f;
        auto bed=[&](V a,V b){
            V l=a-across,r=a+across,s=b-across,t=b+across;
            V depth=Y*.646f;
            quad(l,s,t,r,F::Plank);
            quad(l-depth,r-depth,t-depth,s-depth,F::Wood);
            quad(l,l-depth,s-depth,s,F::Fired);
            quad(r,t,t-depth,r-depth,F::Fired);
        };
        bed(foot,heel);
        bed(heel,crown);
        for(float sign:{-1.f,1.f}){
            V edge=X*(sign*2.161f);
            truss(heel+edge-Y*.36f,crown+edge-Y*.36f,.44f,.53f,F::CastIron);
            V shoe=crown+edge+Z*1.113f;
            V girder=shoe+Y*5.391f;
            post(shoe,.433f,girder.y,F::CastIron);
            truss(girder-Y*.468f,girder-Z*2.783f,.396f,.418f,F::Copper);
            truss(girder-Y*2.44f,girder-Z*2.117f-Y*.148f,.32f,.334f,F::CastIron);
            V toe=shoe+X*(sign*.397f);
            truss(toe-Y*.716f,toe-Z*4.76f-Y*2.777f,.541f,.481f,F::Wood);
            if(close()){
                V rail=X*(sign*2.067f);
                b.tube(heel+rail-Y*.176f,crown+rail-Y*.097f,.115f,Kind::Pipe,Reverse);
                for(int j=1;j<=6;j++){
                    V p=lerp(heel,crown,j/7.f)+edge;
                    post({p.x,street,p.z},.316f,p.y-.395f,F::CastIron);
                }
            }
        }
        V pivot={36.658f,apron+5.412f,32.344f};
        b.tube(pivot-X*2.413f,pivot+X*2.413f,.235f,Kind::Pipe,Steam);
        b.tube(pivot-X*1.356f,pivot+X*1.356f,.749f,Kind::Pipe,Reverse);
        for(float side:{-1.f,1.f}){
            V jaw=pivot+X*(side*1.357f);
            b.tube(jaw,jaw+X*(.249f*side),.981f,Kind::Pipe,Steam);
            V leg={side<0?34.95f:42.992f,street,37.967f};
            post(leg,.671f,apron-.705f,F::Zinc);
            if(close()){
                V hook=pivot+X*side+Z*.651f;
                b.tube(hook,hook-Y*1.987f,.081f,Kind::Pipe);
                lamp(hook-Y*2.106f,{1.f,.625f,.265f},true);
            }
        }
        rail({34.593f,apron,38.555f},{43.428f,apron,38.555f});
        flight({41.682f,apron,33.614f},{41.682f,top,21.765f},3.863f,X);
        // Walk out above the door and straight through to the long
        // balcony on the canal side of the next warehouse.
        slab(38.773f,46.089f,16.786f,21.765f,top,.508f,F::Zinc);
        slab(46.089f,51.781f,16.786f,21.783f,top,.531f,F::Zinc);
        flight({33.193f,shop,18.389f},{38.773f,top,18.389f},2.675f,-Z);
        rail({38.968f,top,16.998f},{51.52f,top,16.998f});
        for(float x:{44.729f,51.348f}){
            post({x,street,19.022f},.42f,top-.492f,F::Fired);
            truss({x,top-3.324f,19.022f},{x,top-.587f,17.11f},.386f,.377f,F::Copper);
        }
    }
    void warehouses(){
        loft(-32.674f,-15.978f,-1,19.53f,35.061f,3,2,true);
        loft(4.922f,35.122f,-1,21.103f,34.379f,2,6,false);
        loft(-38.322f,-15.978f,1,21.556f,37.731f,2,4,false);
        loft(4.922f,33.119f,1,19.765f,35.269f,4,7,true);
        // A walk around the office links the chamber floor back to
        // the south side of the slip, with a view aft over the dry dock.
        slab(-36.685f,-16.137f,-39.466f,-35.071f,shop,.559f,F::Plank);
        slab(-36.685f,-32.674f,-35.071f,-16.843f,shop,.661f,F::Plank);

        for(float x:{-34.632f,-18.026f}){
            post({x,street,-36.479f},.747f,shop-.556f,F::CastIron);
        }
        post({-34.632f,street,-18.015f},.747f,shop-.659f,F::CastIron);
        flight({-19.476f,shop,-39.466f},{-19.476f,ledge,-41.779f},4.516f,X);
        rail({-36.546f,shop,-35.243f},{-36.546f,shop,-17.343f});
        bow(-7.136f,6.847f,quay,6.89f,true);
        bow(29.475f,3.749f,street+.106f,1.422f,false);
        for(float k:{-1.f,1.f}){
            coil(-6.894f,k,k>0?5:4);
            for(float sign:{-1.f,1.f}){
                post({-6.837f+sign*8.024f,street,20.826f*k},.611f,quay+9.5f*(k>0?4:3)-.577f,F::CastIron);
            }
            slab(-3.7125f,2.283f,k<0?-16.81f:12.029f,k<0?-12.029f:16.81f,quay,.624f,F::CastIron);
            flight({18.639f,street,13.417f*k},{2.283f,quay,14.361f*k},4.205f,-k*Z);
            V a={-7.326f,street,20.473f*k};
            if(close())for(float t:{-1.f,1.f}){
                V root=a+X*t*5.174f;
                b.trough(root,2.491f,1.199f,.724f);
                b.tree(root+Y*.718f,5.911f,t==k);
            }
        }
        slab(35.122f,40,-33.441f,-27.721f,walk,.771f,F::Zinc);
        // A belt-driven crane rail and a second crossing seven storeys
        // above the inlet connect both rooftops.
        slab(6.869f,11.781f,-19.589f,17.078f,walk,.687f,F::Zinc);
        for(float t:{-1.f,1.f}){
            float x=9.325f+2.233f*t;
            rail({x,walk,-18.522f},{x,walk,16.771f});
            truss({x,walk-.863f,-21.168f},{x,walk-.863f,19.071f},.717f,.533f,F::Fired);
            for(float k:{-1.f,1.f}){
                truss({x,walk-6.018f,k*19.327f},{x,walk-.753f,k*11.621f},.439f,.485f,F::Copper);
            }
        }
        incline();
        for(float k:{-1.f,1.f}){
            float x=k>0?26.192f:-32.633f;
            V low={x,street,15.517f*k};
            b.trough(low,3.617f,2.638f,1.131f);
            b.tree(low+Y*1.131f,9.824f,k<0);
        }
    }
    // The moored lighters carry small parcels up to the countinghouse.
    // Give the boat a hull below the waterline and a gunwale to vault.
    void lighter(V base,V dir,bool loaded){
        Basis axes=Basis::along(dir);
        auto p=[&](float x,float y,float z){return base+axes*V{x,y,z};};
        constexpr float end=5.767f,w=1.523f;
        b.clad(p(0,-.956f,0),{w*2,.956f,end*2},F::Plank,axes);
        for(float k:{-1.f,1.f}){
            V a=p(w*k,0,-end),c=p(w*k,0,end),q=p(0,.128f,7.881f);
            truss(a+Y*.109f,c+Y*.109f,.197f,.268f,F::Copper);
            truss(c+Y*.109f,q+Y*.109f,.18f,.262f,F::Copper);
            facet(q,c,p(0,0,end),F::Wood);
            facet(q,p(0,0,end),c,F::Wood);
            quad(c,q,q-Y*1.119f,c-Y*1.119f,F::Fired);
            quad(q,c,c-Y*1.119f,q-Y*1.119f,F::Fired);
            if(close())for(float z:{-2.667f,3.526f}){
                V tyre=p(1.691f*k,.026f,z);
                b.tube(tyre,tyre+axes.x*k*.244f,.493f,Kind::Pipe,Reverse);
            }
        }
        b.clad(p(0,0,-4.195f),{2.318f,1.319f,2.974f},F::Stucco,axes);
        b.clad(p(0,1.319f,-4.195f),{2.535f,.276f,3.189f},F::Zinc,axes);
        b.clad(p(0,.52f,-2.711f),{1.727f,.513f,.067f},F::Mullion,axes);
        b.tube(p(-.629f,1.579f,-4.754f),p(-.629f,2.443f,-4.754f),.178f,Kind::Pipe,Steam|Branch);
        if(loaded){
            for(int j=0;j<3;j++){
                V tub=p(-.323f+.265f*j,0,-.736f+j*2.121f);
                float top=stores.range(.966f,1.538f);
                b.tube(tub,tub+Y*top,.948f,Kind::Pipe,Steam);
                if(b.level<2)b.tube(tub+Y*(top-.294f),tub+Y*(top-.184f),.965f,Kind::Pipe);
            }
        }else{
            for(int i=0;i<5;i++)
                truss(p(-1.417f,.214f,-1.641f+i*1.41f),p(1.417f,.214f,-1.641f+i*1.41f),
                      .439f,.135f,F::Plank);
        }
        bitt(p(0,.038f,5.456f),.193f);
    }
    // Louvered drying houses with a raised central hoist. The ridge is
    // wide enough to run along, with a change of height at the end.
    void gable(float x,float k,float mouth,float width,float end,float base,float top,int label,int tint){
        float depth=end-mouth;
        V out=-k*Z,foot={x,base,mouth*k};
        Basis f=Basis::along(out);
        float rise=top-base,bay=width*.5f,center=width*.131f;
        F wall=paint(tint);
        V back=foot-out*depth;
        b.clad(foot-out*(depth*.5f),{width,rise,depth},wall);
        int levels=std::max(1,int(rise/3.56f));
        if(b.level<3){
            b.prop(Monument::Loft,foot,f,rise,{width*.81f,float(levels),float(tint)});
            front(back,Basis::along(-out),width,rise,levels,tint+2,false);
            for(float side:{-1.f,1.f}){
                V a=foot+X*(side*(bay-.443f));
                b.clad(a+out*.279f,{.708f,rise,.577f},F::Fired);
                if(close())front(foot+X*(side*bay)-out*(.5f*depth),
                    Basis::along(X*side),depth,rise,levels,tint+1,false);
            }
        }
        float roof=top+width*.267f;
        slab(x-center,x+center,k>0?mouth:-end,k>0?end:-mouth,roof,roof-top,F::Zinc);
        for(float t:{-1.f,1.f}){
            auto roofEnd=[&](V edge,float u,float y){return V{edge.x+t*u,y,edge.z};};
            V a=roofEnd(foot,bay,top),q=roofEnd(foot,center,roof);
            V right=out*depth;
            if(k*t>0)quad(q,q-right,a-right,a,tint%2?F::Copper:F::Zinc);
            else quad(q,a,a-right,q-right,tint%2?F::Copper:F::Zinc);
            V corner=roofEnd(foot,center,top);
            if(k*t>0){
                facet(a,corner,q,wall);facet(a-right,q-right,corner-right,wall);
            }else{
                facet(a,q,corner,wall);facet(a-right,corner-right,q-right,wall);
            }
            truss(a+out*.162f,q+out*.162f,.362f,.416f,F::Stucco);
            if(b.level>1)continue;
            for(int j=0;j<5;j++){
                float z=(j+.5f)/5;
                V offset=Y*.077f-right*z;
                truss(a+offset,q+offset,.146f,.172f,F::CastIron);
            }
            truss(a-out*(depth-.1f),q-out*(depth-.1f),.257f,.356f,F::CastIron);
        }
        V boom=foot+Y*(roof-base-.382f);
        truss(boom-out*.33f,boom+out*3.718f,.391f,.425f,F::Wood);
        truss(boom-Y*1.593f,boom+out*2.296f,.294f,.283f,F::Wood);
        if(close()){
            V c=boom+out*3.207f;
            b.tube(c-X*.21f,c+X*.21f,.488f,Kind::Pipe,Steam|Branch);
            b.tube(c-Y*(roof-top+2.264f),c,.055f);
            b.tube(c-Y*(roof-top+2.514f),c-Y*(roof-top+2.165f),.243f,Kind::Pipe,Reverse);
            sign(foot+out*.397f+Y*(top-base-.256f),out,std::min(6.389f,width-.56f),label,tint);
        }
    }
    void countinghouse(){
        // At the west bend the customs hall comes almost to the water.
        // Packets change hands at the covered jetty below the tally rooms.
        constexpr float store=1.464f;
        bow(-31.258f,4.866f,street+.118f,2.317f,false);
        bow(27.164f,5.091f,street+.113f,2.441f,false);
        lighter({-12.61f,tow+.217f,1.186f},X,true);
        V ring={-12.42f,street,-12.631f};
        for(float k:{-1.f,1.f}){
            V mid=ring+X*(k*12.512f);
            pier(mid,5.733f,8.218f,quay,F::Fired);
            b.clad(mid+Y*6.817f,{6.214f,.388f,8.638f},F::Plaster);
            if(close())stall(mid+Z*4.116f,Z,4.633f,5.448f,k<0?21:19,k<0?6:7);
        }
        // One broad lintel unites the two warehouses. Behind them are
        // the passing stairs to the dock, under the weighing gallery.
        slab(-28.873f,4.114f,-19.616f,-8.213f,quay,.991f,F::Basalt);
        for(float z:{-17.427f,-9.627f}){
            for(float k:{-1.f,1.f})
                truss({-12.417f+k*5.991f,quay-1.33f,z},{-12.417f+k*10.317f,street+2.148f,z},
                       1.027f,.816f,F::Zinc);
            truss({-23.941f,quay-1.294f,z},{-.853f,quay-1.294f,z},.819f,.625f,F::Wood);
        }
        gable(-20.342f,-1,12.867f,14.178f,19.251f,quay,10.279f,7,2);
        gable(-4.243f,-1,12.643f,13.871f,19.275f,quay,store,21,3);
        slab(-29.438f,12.518f,-39.266f,-34.599f,quay,.691f,F::Plank);
        slab(4.114f,12.518f,-34.599f,-11.845f,quay,.887f,F::Zinc);
        slab(5.114f,10.887f,-40.f,-39.266f,quay,.823f,F::Plank);
        slab(-33.137f,-28.873f,-34.599f,-28.912f,quay,.612f,F::Zinc);
        slab(-33.137f,-29.438f,-39.266f,-34.599f,quay,.527f,F::Zinc);
        flight({-30.873f,street,-10.496f},{-30.873f,quay,-28.912f},3.864f,-X);
        slab(-32.644f,-29.161f,-21.806f,-16.338f,street+1.544f,1.544f,F::Fired);
        // The ascending street stair meets the outside of the gallery.
        flight({31.129f,street,-16.221f},{12.518f,quay,-16.221f},4.563f,-Z);
        flight({-28.313f,street,-25.244f},{-9.624f,quay,-25.244f},4.698f,-Z);
        slab(-9.624f,4.114f,-27.627f,-19.616f,quay,.626f,F::Zinc);
        flight({8.346f,quay,-15.546f},{8.346f,store,-32.808f},4.782f,X);
        slab(-4.211f,12.448f,-39.142f,-32.808f,store,.713f,F::Plank);
        flight({-20.473f,quay,-36.381f},{-4.211f,store,-36.381f},4.423f,Z);
        flight({-4.211f,store,-27.482f},{-21.813f,10.886f,-27.482f},4.427f,Z);
        slab(-4.211f,.716f,-32.808f,-22.971f,store,.752f,F::Plank);
        slab(-28.211f,-21.813f,-30.123f,-25.218f,10.886f,.544f,F::Zinc);
        slab(-28.211f,-17.772f,-25.218f,-23.157f,10.886f,.662f,F::Zinc);
        slab(-28.211f,-22.173f,-23.157f,-19.251f,10.886f,.621f,F::Zinc);
        float pitch=10.279f+14.178f*.267f;
        flight({-20.342f,10.886f,-23.157f},{-20.342f,pitch,-19.251f},3.663f,X);
        rail({-27.984f,10.886f,-29.836f},{-27.984f,10.886f,-19.438f});
        flight({-3.686f,store,-23.382f},{-3.686f,5.168f,-17.925f},3.543f,X);
        post({-26.723f,street,-28.651f},.842f,10.341f,F::CastIron);
        rail({-28.758f,quay,-19.451f},{-28.758f,quay,-8.536f});
        // Connect the tally desk to the head of the next stair. This
        // alley remains open below the narrow walk.
        slab(-28.873f,-25.751f,-34.599f,-19.616f,quay+.139f,.555f,F::Zinc);
        truss({-26.6f,street+1.514f,-19.021f},{-26.6f,quay-.46f,-23.548f},.504f,.581f,F::Copper);
        // An inclined cut crosses the alley into the south drying houses.
        flight({1.209f,quay,-8.213f},{1.209f,-.417f,9.842f},4.026f,-X);
        slab(-1.211f,3.846f,9.842f,14.209f,-.417f,.664f,F::Zinc);
        flight({1.209f,-.417f,14.209f},{1.209f,store,19.614f},3.922f,X);
        for(float x:{-31.157f,9.841f,-8.745f}){
            for(float z:{-35.332f,-18.069f}){
                if(x< -30.f&&z> -30.f)continue;
                V q={x,street,z};
                float top=z< -30.f&&x>0?store-.711f:quay-.713f;
                post(q,.793f,top,F::CastIron);
                if(x<0)continue;
                truss(q+Y*4.41f,q-X*4.614f+Y*7.876f,.449f,.491f,F::Copper);
            }
        }
        rail({-29.201f,quay,-38.988f},{3.272f,quay,-38.988f});
        rail({12.225f,store,-38.932f},{-3.934f,store,-38.932f});
        rail({-28.468f,quay,-8.442f},{-13.371f,quay,-8.442f});
        // A counting table and the balance on the blind side of the quay.
        V scale={-10.374f,street,-15.049f};
        b.clad(scale,{5.846f,.782f,1.431f},F::Wood);
        b.clad(scale+Y*.782f,{6.208f,.166f,1.838f},F::Zinc);
        if(close()){
            V mast=scale+X*1.136f;
            b.tube(mast+Y*.946f,mast+Y*3.473f,.132f,Kind::Pipe,Steam|Branch);
            V hinge=mast+Y*3.338f;
            V arm={1.511f,.106f,0};
            truss(hinge-arm,hinge+arm,.151f,.214f,F::Copper);
            for(float t:{-1.f,1.f}){
                V cup=hinge+arm*t-Y*1.619f;
                for(float side:{-1.f,1.f})truss(hinge+arm*t,cup+Z*(side*.499f),.054f,.047f,F::Wood);
                b.tube(cup,cup+Y*.163f,.573f,Kind::Pipe,Steam|Branch);
            }
            b.clad(scale+Z*6.934f+Y*5.459f,{7.914f,2.683f,.334f},F::CastIron);
            plate(scale+Y*6.716f+Z*7.102f,Z,7,.908f);
        }
    }
    void sailmakers(){
        // Stretch canvas between two timber eaves. Close to the water the
        // ground floor is a deep, cool arcade with a spine of workbenches.
        constexpr float store=1.464f;
        slab(-28.672f,27.159f,19.614f,34.345f,store,1.477f,F::Wood);
        slab(-29.248f,27.741f,15.083f,19.614f,quay,.59f,F::Zinc);
        for(float x:{-25.881f,-9.764f,10.043f,24.114f}){
            for(float z:{21.074f,32.226f}){
                V q={x,street,z};
                pier(q,1.647f,1.515f,store-1.477f,F::Plaster);
                truss(q+Y*6.74f,q-Z*5.619f+Y*8.372f,.738f,.678f,F::CastIron);
                if(close())lamp(q+Y*5.183f-Z*.873f,{.416f,1.973f,.541f});
            }
        }
        for(int i=0;i<3;i++){
            float l=i==0?-25.06f:i==1?-8.92f:10.862f;
            float r=i==0?-10.586f:i==1?9.219f:23.291f;
            for(float z:{21.581f,32.711f}){
                vault({{(l+r)*.5f,street+4.362f,z},{}},(r-l)*.5f,store-1.477f-street-4.362f,1.411f,
                      i==1?F::Fired:F::Glazed,F::Plaster);
            }
            if(i==1)continue;
            float x=.5f*(l+r);
            b.clad({x,street,25.131f},{5.709f,1.06f,2.668f},F::Plank);
            if(close()){
                for(int n=0;n<6;n++){
                    V bolt={x-.193f,street+1.426f+n%2*.303f,24.127f+.395f*n};
                    b.tube(bolt-X*2.474f,bolt+X*2.474f,.241f,Kind::Pipe,n%2?Reverse:Steam|Branch);
                }
                b.prop(Monument::Drying,{x,street+5.114f,27.814f},Basis::along(-Z),4.146f,{r-l-2,0,0});
                truss({l,street+8.877f,27.991f},{r,street+8.877f,27.991f},.241f,.291f,F::Copper);
            }
        }
        flight({-7.613f,street,12.243f},{-24.756f,quay,12.243f},3.745f,-Z);
        slab(-29.248f,-24.756f,10.011f,15.083f,quay,.638f,F::Zinc);
        flight({32.247f,street,13.736f},{14.727f,quay,13.736f},3.638f,-Z);
        slab(10.284f,14.727f,11.741f,15.083f,quay,.584f,F::Zinc);
        flight({6.563f,quay,17.326f},{23.665f,store,17.326f},4.172f,-Z);
        slab(23.665f,27.691f,15.206f,19.614f,store,.651f,F::Zinc);
        gable(-20.62f,1,21.764f,12.983f,31.184f,store,15.846f,23,2);
        gable(-7.114f,1,23.774f,11.681f,30.118f,store,10.753f,20,6);
        gable(14.763f,1,22.561f,15.736f,31.715f,store,store+18.532f,26,8);
        // The high rigging is strung between real posts, above the lane.
        for(float x:{-32.114f,35.812f}){
            V base={x,street,29.951f};
            post(base,1.183f,23.193f,F::Wood);
            for(int j=0;j<2;j++){
                V yard=base+Y*(27.413f-j*11.52f);
                b.tube(yard-Z*6.481f,yard+Z*6.481f,.258f,Kind::Pipe);
                truss(yard+Y*5.114f,yard-Z*6.413f,.138f,.126f,F::CastIron);
                truss(yard+Y*5.114f,yard+Z*6.413f,.138f,.126f,F::CastIron);
                V off=X*(x>0?-.093f:.093f);
                if(!close())continue;
                for(int i=0;i<10;i++){
                    auto node=[&](int r){
                        float t=r*.1f;
                        return yard+off*(1+18.4f*sinf(t*pi))-Y*(9.908f*t+.417f);
                    };
                    V a=node(i),c=node(i+1);
                    V tip=Z*5.911f,toe=Z*5.883f;
                    F ink=i==6||i==7?F::RedCanvas:F::Plaster;
                    quad(a-tip,a+tip,c+toe,c-toe,ink);
                    quad(a+tip,a-tip,c-toe,c+toe,ink);
                }
            }
        }
        // A bank of bonded stores with a small court at the bend.
        house({24.836f,street,-23.524f},Z,20.546f,11.362f,4,4.366f,4,19);
        slab(12.448f,18.166f,-38.373f,-34.886f,store,.724f,F::Copper);
        slab(12.448f,14.562f,-34.886f,-32.808f,store,.623f,F::Copper);
        for(float x:{-35.711f,36.241f}){
            V root={x,street,x<0?-22.337f:-17.548f};
            b.trough(root,3.113f,2.425f,.862f);
            b.tree(root+Y*.812f,9.116f,x>0);
        }
    }
    void rope(V a,V u,float sag,float radius){
        int n=close()?12:6;
        auto node=[&](int j){
            float t=float(j)/n;
            return lerp(a,u,t)-Y*(4*sag*t*(1-t));
        };
        for(int i=0;i<n;i++)b.tube(node(i),node(i+1),radius,Kind::Pipe,Reverse);
    }
    void drum(V foot,V out,float r,float w,int color){
        Basis f=Basis::along(out);
        V hub=foot+Y*(r+.255f);
        b.tube(hub-out*(.5f*w),hub+out*(.5f*w),r*.832f,Kind::Pipe,Steam|Branch);
        for(float k:{-1.f,1.f}){
            V a=hub+out*(.5f*w*k);
            b.tube(a,a+out*(.331f*k),r,Kind::Pipe,Reverse);
            b.tube(a+out*(.296f*k),a+out*(.961f*k),r*.198f,Kind::Pipe,Steam);
            b.clad(foot+out*(.5f*w+.714f)*k,{.542f,r+.148f,.429f},F::CastIron,f);
            if(close())for(int j=0;j<6;j++){
                V line=rotate(Y,out,tau*j/6.f);
                V crown=a+out*(k*.379f);
                truss(crown+line*(r*.129f),crown+line*(r*.841f),.142f,.162f,paint(color));
            }
        }
        if(close())for(int j=0;j<9;j++){
            V q=hub+out*w*(j/9.f-.5f);
            b.tube(q,q+out*(w*.078f),r*(.852f+.018f*(j%2)),Kind::Pipe,Steam);
        }
    }
    void ponds(){
        // The last reach of the canal is quieter. Growing beds catch
        // runoff beside the sloping towpath, with clear paths between.
        for(int i=0;i<13;i++){
            V q={stores.range(26.851f,39.63f),water,stores.range(-7.84f,-2.388f)};
            if(i%3==0)b.clad(q-Y*.738f,{2.552f,1.818f,1.186f},F::Leafage);
            if(!close())continue;
            for(int j=0;j<4;j++){
                V stem=q+X*stores.range(-.897f,.831f)+Z*stores.range(-.284f,.611f);
                b.prop(Monument::Reed,stem,{},stores.range(1.042f,2.476f));
            }
        }
        V end={35.562f,water+.228f,-3.308f};
        b.clad(end-Y*1.08f,{7.362f,1.08f,5.411f},F::Plank);
        for(int i=0;i<5;i++){
            float x=29.925f+i*2.121f;
            b.clad({x,street,19.12f+.782f*i},{1.374f,.717f,12.116f-.768f*i},F::Leafage);
            if(b.level<2)for(int j=0;j<6;j++){
                V q={x,street+.711f,14.413f+1.211f*i+j*(1.864f-.129f*i)};
                b.prop(Monument::Reed,q,{},stores.range(1.652f,2.124f));
            }
        }
        flight({35.784f,water+.228f,-2.18f},{35.784f,street,5.449f},3.419f,-X);
        for(float z:{-27.472f,4.781f,31.334f}){
            V a={34.334f,street,z};
            if(fabsf(z)<6){a.x-=5.368f;a.z+=3.426f;}
            b.trough(a,4.437f,2.942f,.985f);
            b.tree(a+Y*.961f,stores.range(8.27f,14.931f),z<0);
        }
    }
    // Wound strands pass over a rising drying bridge between the two
    // headstocks. A suspended cloth roof hangs from the same four masts.
    void ropeWalk(){
        constexpr float radius=23.147f,high=12.476f;
        b.sweep({5.841f,quay,-radius},{5.841f,2.411f,-8.142f},
                {-6.971f,2.411f,8.142f},{-6.971f,quay,radius},
                6.072f,.721f,Laundry|Shop|Shelter,0,b.level>1?12:24);
        auto& ribbon=b.ch.roads.back();
        int n=int(ribbon.points.size())-1;
        for(float t:{1.f,-1.f}){
            for(int j=0;j<n;j++){
                V a=ribbon.points[j].point(t*2.943f,-.256f);
                V u=ribbon.points[j+1].point(t*2.943f,-.256f);
                truss(a,u,.383f,.687f,F::Fired);
                if(j%2)continue;
                if(close()){
                    V front=ribbon.points[j+2].point(t*2.943f,-.256f);
                    b.tube(a+Y*1.214f,front+Y*1.214f,.081f,Kind::Pipe,Steam|Branch);
                    b.tube(a,a+Y*1.25f,.093f,Kind::Pipe);
                }
            }
        }
        for(float k:{-1.f,1.f}){
            float x=k>0?-6.971f:5.841f;
            slab(x-7.204f,x+7.204f,k<0?-31.715f:radius,k<0?-radius:31.715f,quay,.837f,F::Zinc);
            // Both stairs climb in the direction the rope is wound.
            float slope=x+7.204f*k;
            flight({slope+k*17.426f,street,k*26.394f},{slope,quay,k*26.394f},4.736f,k*Z);
            flight({x+k*4.722f,quay,k*29.245f},{x-k*14.43f,2.929f,k*29.245f},4.388f,-k*Z);
            float edge=x-k*14.43f;
            slab(std::min(edge,edge-k*12.51f),std::max(edge,edge-k*12.51f),
                  k<0?-36.378f:21.783f,k<0?-21.783f:36.378f,2.929f,.797f,F::Plank);
            V tower={edge-k*7.469f,street,k*34.931f};
            pier(tower,6.554f,2.271f,high-.639f,F::Stucco);
            b.clad(tower+Y*(high-.639f-street),{7.131f,.731f,3.163f},F::Copper);
            b.turbine(tower+Y*23.044f-Z*(k*1.181f),-k*Z,2.267f);
            b.tube(tower+Y*22.966f-Z*(k*1.141f),tower+Y*22.931f-Z*(k*4.173f),.389f,Kind::Pipe,Steam|Branch);
            if(close()){
                plate(tower+Y*8.117f-Z*(1.138f*k),-k*Z,5,.864f);
                b.prop(Monument::Shutter,tower-Z*(1.139f*k),Basis::along(-k*Z),5.485f,{4.83f,0,0});
            }
            // A level length between the two stair mouths keeps a
            // fast return from catching the side of the first riser.
            float step=edge+k*3.418f;
            slab(std::min(edge,step),std::max(edge,step),k<0?-27.048f:21.783f,
                 k<0?-21.783f:27.048f,2.929f,.825f,F::Plank);
            flight({step,2.929f,k*23.983f},{edge+k*17.062f,high,k*23.983f},4.127f,-k*Z);
            float end=edge+k*17.062f;
            slab(std::min(end,end+k*9.823f),std::max(end,end+k*9.823f),
                 k<0?-37.461f:21.186f,k<0?-21.186f:37.461f,high,.718f,F::Copper);
            rail({end+.218f*k,high,37.169f*k},{end+9.512f*k,high,37.169f*k});
            truss({end+k*7.459f,high-6.411f,k*30.883f},
                  {end+k*7.459f,high-.729f,k*36.27f},.721f,.694f,F::Copper);
            for(float side:{-1.f,1.f}){
                V root={x+side*12.288f,street,k*21.124f};
                b.tube(root,root+Y*35.134f,.764f,Kind::Pipe,Steam|Branch);
                b.tube(root+Y*35.134f,root+Y*37.114f,.528f,Kind::Pipe);
                truss(root+Y*30.91f,root+Y*35.134f-X*(side*3.881f),.448f,.421f,F::Zinc);
                V foot={x+side*5.316f,street,k*30.437f};
                post(foot,1.074f,quay-.837f,F::CastIron);
                truss(foot+Y*5.823f,foot+Y*7.94f-Z*(6.627f*k),.717f,.752f,F::CastIron);
                V pivot={x+side*7.769f,street,k*21.124f};
                drum(pivot,Z,2.497f,2.873f,side>0?0:6);
                if(close()){
                    V pulley={pivot.x,-4.315f,pivot.z};
                    for(float flange:{-1.f,1.f}){
                        V seat=pulley+X*(flange*1.314f);
                        b.tube(seat,seat+Y*23.47f,.118f,Kind::Pipe);
                    }
                    b.tube(pulley-X*1.546f,pulley+X*1.546f,.428f,Kind::Pipe,Steam);
                    b.tube(pulley,pivot+Y*4.658f,.117f,Kind::Pipe);
                }
                if(side==k){
                    V support={end+side*7.459f,street,k*30.883f};
                    post(support,.98f,high-.71f,F::Zinc);
                    truss(support+Y*19.876f,support+Y*27.873f-Z*k*8.11f,.871f,.706f,F::Wood);
                }
            }
            // Keep the ridge beam on the flat side of the seam. On the
            // inside the canvas falls by almost a metre in the first stride.
            V head={x,19.134f-.573f-1.114f*.5f,k*21.588f};
            truss(head-X*13.776f,head+X*13.776f,.922f,1.114f,F::Plank);
            if(close())for(int j=-2;j<=2;j++){
                V link=head+X*(j*4.83f)-Y*.544f;
                b.tube(link,link-Y*2.476f,.114f,Kind::Pipe);
                lamp(link-Y*2.376f,{.566f,.961f,.444f},true);
            }
        }
        auto sail=[](float t,float v){
            float z=lerp(-21.124f,21.124f,t);
            float y=19.134f-4.f*t*(1.f-t)*(7.67f+1.614f*(1-v*v));
            return V{lerp(5.841f,-6.971f,t)+v*11.434f,y,z};
        };
        int joints=b.level<2?16:8;
        for(int i=0;i<joints;i++){
            float t=float(i)/joints,r=float(i+1)/joints;
            for(int j=0;j<8;j++){
                float v=j*.25f-1.f;
                V a=sail(t,v),c=sail(t,v+.25f),q=sail(r,v),d=sail(r,v+.25f);
                F tint=j==0||j==7?F::GreenCanvas:j==4||j==3?F::Skylight:F::Plaster;
                quad(a,q,d,c,tint);
                V low=Y*.141f;
                quad(a-low,c-low,d-low,q-low,tint);
                if(b.level<2&&j%2==0)truss(a-low,q-low,.143f,.254f,F::Copper);
            }
        }
        for(float side:{-1.f,1.f}){
            rope(sail(0,side),sail(1,side),7.731f,.179f);
            if(close())for(int j=0;j<4;j++){
                float x=side*(6.84f+j*.683f);
                rope({5.841f+x,-4.315f,-21.124f},{-6.971f+x,-4.315f,21.124f},4.221f+j*.432f,.073f);
            }
        }
        // Step off the high landing onto the outer seam of the canvas.
        for(float k:{-1.f,1.f}){
            float x=k>0?-6.971f:5.841f;
            float mid=x+k*5.274f;
            slab(x-11.43f,x+11.43f,k<0?-24.628f:21.124f,k<0?-21.124f:24.628f,
                 19.134f,.573f,F::Zinc);
            flight({mid,high,k*34.497f},{mid,19.134f,k*24.628f},4.117f,k*X);
            for(float t:{-1.f,1.f}){
                V knee={x+t*11.965f,14.563f,21.124f*k};
                truss(knee,{x+t*10.42f,18.713f,24.217f*k},.61f,.474f,F::Wood);
            }
        }
    }
    void basin(){
        bow(-23.757f,4.512f,street+.135f,2.771f,false);
        bow(22.531f,4.173f,street+.119f,1.853f,false);
        lighter({11.613f,tow+.211f,-1.835f},Z,false);
        ropeWalk();
        ponds();
        slab(-40,-22.873f,-33.441f,-27.721f,walk,.771f,F::Zinc);
        slab(-22.873f,-8.62f,-32.44f,-27.72f,walk,.632f,F::Plank);
        flight({-8.62f,walk,-29.853f},{-6.614f,12.476f,-29.853f},4.433f,-Z);
        for(float x:{-37.098f,-24.218f}){
            post({x,street,-29.36f},.977f,walk-.771f,F::Zinc);
            truss({x,walk-5.781f,-29.36f},{x,walk-.898f,-32.935f},.543f,.554f,F::CastIron);
        }
        house({-30.173f,street,-17.142f},Z,13.217f,8.561f,3,4.512f,3,24);
        house({-29.114f,street,19.961f},-Z,13.391f,9.348f,3,4.362f,1,22);
        for(float k:{-1.f,1.f}){
            V root={-35.773f,street,k*12.117f};
            b.trough(root,3.731f,1.927f,.741f);
            b.tree(root+Y*.725f,stores.range(6.617f,9.074f),k>0);
        }
    }
    void build(){
        if(b.ch.id.z==2){make();return;}
        b.ch.hub={0,street,38.074f};
        b.ch.name="Chandlers";
        canal();
        if(bay<0){countinghouse();sailmakers();}
        else if(bay>0)basin();
        else warehouses();
    }
};
} // namespace gs
