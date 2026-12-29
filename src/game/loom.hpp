#pragma once
#include "stonework.hpp"

namespace gs {

// Two blocks share a spinning shed. Raw fibre comes in at the tram level.
// The buying floor faces the old loading roof. The post loft supplies
// paper patterns to the cards along the highest public gallery.
struct Loom:Stonework {
    static constexpr float street=Borough::street,market=1.8f,loft=31.82f;
    static constexpr float north=-31.f,west=-33.8f,east=29.6f;
    static constexpr float floor=-126.75f,eaves=84.125f;
    static constexpr float left=-29.2f,right=25.76f;
    static bool ward(Cell c){return c==CZ||c==CZ+CZ;}
    bool rear()const{return b.ch.id==CZ+CZ;}
    bool close()const{return !b.broad();}
    bool distant()const{return b.level>=3;}
    void strut(V a,V q,float w,float h,F ink,V up=Y){
        Basis face=Basis::along(q-a,up);
        b.box((a+q)*.5f,{w,h,len(q-a)},Kind::Cladding,unsigned(ink),face);
    }
    void lamp(V at,V size,bool cool=false){
        b.box(at,size,Kind::Lamp,Shelter|Branch|(cool?Reverse:Plain));
    }
    void hang(V p,float width,float drop,bool cool=false){
        V q=p-Y*drop;
        b.box(q,{width,.31f,.612f},Kind::Lamp,Shelter|(cool?Reverse:Plain));
        for(float k:{-1.f,1.f}){
            V n=X*(k*(width*.5f-.229f));
            b.tube(p+n,q+n,.052f,Kind::Pipe,Branch);
        }
    }
    // A lintel meets the paired shop walls. Its outer face is also the
    // narrow walk that runs off the drying yard above.
    void entry(){
        constexpr float r=10.65f,inside=-27.24f;
        room(left,right,north,inside,floor,market-.78f,F::Basalt);
        slab(left,right,north,inside,market,.78f,F::Warm);
        room(left,-r,north,inside,market,loft-.842f,F::CastIron);
        room(r,right,north,inside,market,loft-.842f,F::CastIron);
        vault({{0,11.81f,inside},{}},r,loft-.842f-11.81f,inside-north,F::CastIron,F::Straw);
        slab(left,right,north,inside,loft,.842f,F::Warm);
        // Turn the fire door through the end of the bearing wall.
        room(left,17.24f,north,inside,loft+3.826f,eaves,F::CastIron);
        room(left,-25.41f,north,-29.109f,loft,loft+3.826f,F::CastIron);
        room(-25.41f,17.24f,north,inside,loft,loft+3.826f,F::CastIron);
        room(24.56f,right,north,inside,loft,43.18f,F::Copper);
        room(17.24f,right,north,inside,43.18f,eaves,F::Copper);
        // The retaining piers are occupied. Small balconies open toward
        // the baths. The loom floor looks out through the middle arch.
        for(int side:{-1,1}){
            float outer=side>0?right:left;
            float x=side*14.456f;
            float inner=x-side*3.031f;
            float end=side<0?outer:16.881f;
            float p=std::min(inner,end),q=std::max(inner,end);
            for(int i=0;i<5;i++){
                float y=2.733f+i*5.337f;
                slab(p,q,-32.532f,north,y,.42f,i==1?F::Warm:F::Copper);
                if(!close())continue;
                int stalls=side<0?4:1;
                float span=(q-p)/stalls;
                for(int j=0;j<stalls;j++){
                    V point={p+span*(j+.5f),y,north};
                    b.prop(Monument::Shutter,point,Basis::along(-Z),3.99f,{span-.129f,0,0});
                }
                b.railing({p+.218f,y,-32.368f},{q-.218f,y,-32.368f},.93f);
                if((i+side)%3==0)b.trough({x,y,-31.96f},3.36f,.58f,.54f,Basis::along(-Z),3.08f,.49f);
            }
            if(distant())continue;
            V foot={side*10.907f,market-41.f,-31.464f};
            b.clad(foot,{.766f,67.2f,.927f},F::Copper);
            b.clad(foot-Z*.49f+Y*37.941f,{.434f,13.48f,.48f},F::Straw);
            float height=side>0?91.3f:102.8f;
            b.clad({outer-side*.983f,floor,-32.71f},{2.442f,height-floor,3.42f},F::Basalt);
            b.tube({outer-side*2.3f,-96.f,-32.942f},{outer-side*2.3f,height+5.f,-32.942f},1.119f,Kind::Pipe,Steam);
            if(close()){
                for(int i=0;i<11;i++){
                    V center={outer-side*2.3f,-89.6f+i*17.71f,-32.942f};
                    b.tube(center,center+Y*.964f,1.433f,Kind::Pipe,Branch);
                }
            }
        }
        if(distant())return;
        // Counterweights leave slots of sunlight through the lettered
        // fascia. The same mechanism can be seen inside the threshold.
        for(int i=0;i<5;i++){
            float x=i*7.59f-20.368f;
            float bottom=33.66f+((i+1)%3)*3.63f;
            b.clad({x,bottom,north-1.27f},{6.12f,76.f-bottom,2.54f},F::Glazed);
            for(float sign:{1.f,-1.f}){
                b.clad({x+sign*2.421f,bottom+.78f,-33.83f},{.718f,75.16f-bottom,.586f},F::Warm);
            }
            if(close())for(int j=0;j<9;j++){
                float y=bottom+1.74f+j*3.927f;
                if(y>75.f)break;
                b.prop(Monument::Shutter,{x,y,-33.54f},Basis::along(-Z),3.48f,{4.07f,0,0});
            }
        }
        room(-9.75f,9.75f,-31.796f,north,24.217f,30.014f,F::Onyx);
        b.prop(Monument::Selvedge,{0,27.1155f,-31.796f},Basis::along(-Z),5.797f,{19.5f,0,0});
        if(close()){
            hang({0,21.948f,-28.993f},7.35f,7.34f);
            for(float sign:{1.f,-1.f}){
                V p={sign*9.774f,market,-29.384f};
                b.tube(p,p+Y*5.f,.634f,Kind::Pipe,Steam);
                lamp(p+Y*5.763f,{.77f,1.526f,.76f});
            }
        }
    }
    void approach(){
        // The lower flight has a clear run-up from the roof. The open gap
        // alongside it remains short enough to jump.
        flight({.65f,0,-64.28f},{.65f,market,-60.4f},4.41f,-X);
        receiving();
        V a={20.9f,loft,-53.69f},q={20.9f,loft,north};
        constexpr float w=5.19f;
        b.sweep(a,a+Z*7.4f,q-Z*6.47f,q,w,.617f,Laundry,0,distant()?4:12);
        for(float side:{-1.f,1.f}){
            V off=X*(side*(w*.5f-.246f));
            V start=a+off,end=q+off;
            V p=start-Y*1.1f,u=end-Y*1.1f;
            strut(p,u,.397f,1.01f,F::Glazed);
            V prev=p;
            for(int i=1;i<=6;i++){
                float f=i/6.f;
                V now=lerp(p,u,f)-Y*(4.83f*sinf(pi*f));
                strut(prev,now,.356f,.563f,F::Wood);
                if(i<6)b.tube(now,lerp(p,u,f),.113f,Kind::Pipe,Branch);
                prev=now;
            }
            if(!close())continue;
            b.railing(start+Z*.342f,end-Z*.294f,.89f);
            for(float k:{.09f,.91f}){
                V v=lerp(start,end,k);
                b.clad(v,{.318f,2.739f,.35f},F::Onyx);
                lamp(v+Y*3.23f,{.261f,.982f,.298f});
            }
        }
    }
    // Bolts come up through the buying floor from the street. The
    // carrying lane goes round the drum, the short line clears the well.
    static constexpr float spindleX=-2.193f,slot=-38.293f;
    static constexpr float mouth=-39.122f,lip=2.613f;
    static constexpr float sump=street-4.182f;
    static constexpr V pitFoot{4.73f,sump,-32.714f},pitHead{4.73f,street,-38.872f};
    void pumpRoom(float edge){
        constexpr float width=2.326f,l=pitHead.x-.5f*width,r=l+width;
        constexpr float a=pitHead.z,bottom=pitFoot.z;
        // Below the pallet there's room to stand even at its lowest stop.
        // A return stair to the tramway opens on the other side of the bay.
        slab(edge,l,-40,north,street,.813f,F::Terrazzo);
        slab(r,8.96f,-40,north,street,.813f,F::Terrazzo);
        slab(l,r,-40,a,street,.821f,F::Straw);
        slab(l,r,bottom,north,street,.813f,F::Terrazzo);
        room(l-.312f,l,a,bottom-.163f,sump,street-.813f,F::Glazed);
        room(r,r+.293f,a,bottom-.163f,sump,street-.813f,F::Glazed);
        flight(pitFoot,pitHead,width,X);
        room(-12.13f,-9.874f,-40,north,sump,street-.813f,F::Basalt);
        if(distant())return;
        for(float x:{l-.142f,r+.157f})
            b.railing({x,street,a+.115f},{x,street,bottom+.129f},.923f);
        b.railing({l+.041f,street,bottom+.129f},{r-.046f,street,bottom+.129f},.928f);
        b.railing({-9.781f,sump,-39.883f},{8.83f,sump,-39.883f},.956f);
        b.railing({8.83f,sump,-39.608f},{8.83f,sump,north-.108f},.956f);
        for(float z:{-38.172f,-35.714f,-33.271f}){
            V foot={-8.875f,sump,z};
            b.tube(foot,foot+Y*2.361f,.526f,Kind::Pipe,Steam);
            b.tube(foot+Y*2.087f,foot+Y*3.421f,.274f,Kind::Pipe,Intake);
            b.tube(foot+Y*.418f,foot+Y*.694f,.589f,Kind::Pipe,Branch);
            lamp({-6.412f,street-.89f,z},{1.219f,.182f,.266f},true);
        }
        lamp({1.327f,street-.909f,-32.144f},{4.039f,.214f,.372f});
        lamp({1.267f,street-.909f,-38.893f},{2.804f,.214f,.372f});
        lamp({4.74f,street-.925f,-32.401f},{1.613f,.245f,.327f});
    }
    void receiving(){
        constexpr float a=-49.4f,l=-3.776f,r=6.884f,inside=3.019f;
        constexpr float off=mouth-lip,on=mouth+lip,rail=inside+.21f;
        constexpr float ax=spindleX,tower=market+5.55f;
        // The opening stays open on the skyline silhouette as well.
        slab(l,r,a,off-.342f,market,.683f,F::Plank);
        slab(l,inside,off-.342f,off,market,.682f,F::Straw);
        slab(inside,r,off-.342f,on+.342f,market,.704f,F::Fired);
        slab(l,inside,on,on+.342f,market,.682f,F::Straw);
        slab(l,r,on+.342f,north,market,.683f,F::Plank);
        b.ch.shortcuts.push_back({{{.568f,market,mouth},{}},4.174f,2*lip,0,Shortcut::Gap});

        // A receiving dock fills the recess under the market, flush with
        // the public street. Leave the full travel of the pallet clear.
        constexpr float pit=sump,cap=market+.027f;
        constexpr float front=slot-1.493f,back=slot+1.493f;
        constexpr float west=ax-.899f,east=ax+.899f;
        slab(-12.13f,8.96f,-40,north,pit,.92f,F::Basalt);
        slab(-12.13f,west,-40,north,street,.813f,F::Fired);
        pumpRoom(east);
        slab(west,east,-40,front,street,.73f,F::Straw);
        slab(west,east,back,north,street,.73f,F::Straw);
        if(!distant()){
            u32 tag=(u32(hash64(b.ch.key+13577))&0xffffff00u)|52u;
            b.ch.bales.push_back({{ax,street+.031f,slot},cap-street-.031f,
                                  2.794+(b.ch.key%105)*.047,tag,true});
        }
        for(float side:{-1.f,1.f}){
            float x=side<0?l+.245f:r-.263f;
            float z=side<0?off-.518f:on+.518f;
            room(x-.236f,x+.236f,-39.856f,-39.396f,pit,market-.683f,F::Glazed);
            room(x-.274f,x+.274f,-35.208f,-34.596f,pit,market-.683f,F::Zinc);
            strut({x,market-1.302f,a},{x,market-1.302f,north},.453f,1.238f,F::Indigo);
            strut({x,street+6.357f,-39.631f},{x,market-1.238f,a+1.253f},.429f,.527f,F::Zinc);
            strut({x,pit-.18f,-39.786f},{x,pit-8.894f,north},.624f,.894f,F::CastIron);
            room(l+.074f,l+.38f,z-.22f,z+.22f,market,tower+.656f,F::Indigo);
            room(inside+.092f,inside+.431f,z-.18f,z+.18f,market,tower+.471f,F::Copper);
            slab(l-.166f,inside+.586f,z-.221f,z+.221f,tower+.633f,.533f,F::Zinc);
            if(distant())continue;
            // Load strips and axle brackets share the post spacing.
            float end=slot+side*.836f;
            for(float s:{-1.f,1.f}){
                float u=ax+s*.806f;
                room(u-.082f,u+.082f,end-.128f,end+.128f,tower-.264f,tower+.967f,F::Copper);
            }
            b.tube({ax-.93f,tower+.004f,end},{ax+.93f,tower+.004f,end},.094f,Kind::Pipe,Bay);
            b.railing({x,market,a+.29f},{x,market,north-.17f},1.034f);
            b.railing({side<0?-11.96f:8.79f,street,-39.886f},
                      {side<0?-11.96f:8.79f,street,north-.106f},.963f);
            if(!close())continue;
            V beam={l+.245f,tower+.15f,z};
            strut(beam-Y*1.782f,beam+X*1.96f,.196f,.204f,F::Copper);
            strut(beam+X*6.782f-Y*1.541f,beam+X*5.73f,.178f,.205f,F::Copper);
            V endCap={.62f,market-.414f,z+side*.481f};
            b.bar(endCap-X*3.872f,endCap+X*3.872f,.442f,.466f,Kind::Girder,Steam);
            lamp({.194f,tower+.01f,z},{3.943f,.189f,.338f});
        }
        slab(l-.394f,-.842f,off-1.226f,on+1.381f,tower+1.036f,.381f,F::Glazed);
        if(distant())return;
        b.railing({rail,market,off-.23f},{rail,market,on+.23f},.927f);
        b.trough({5.973f,market,mouth+.27f},5.837f,.858f,.689f,Basis::along(X),3.35f,.82f);
        // The fabric shade and rack face the deliveries on the lower road.
        room(-10.92f,-4.998f,-33.24f,-31.08f,street,street+7.756f,F::Glazed);
        slab(-11.138f,-4.851f,-36.29f,-31.01f,street+7.94f,.318f,F::Copper);
        if(!close())return;
        b.prop(Monument::Creel,{-7.96f,street+.284f,-33.245f},Basis::along(-Z),5.894f,{5.61f,0,0});
        b.prop(Monument::Skein,{-8.053f,street+7.42f,-35.649f},Basis::along(-Z),2.337f,{5.562f,0,0});
        b.prop(Monument::Skein,{l-.271f,tower-.146f,mouth},Basis::along(-X),4.534f,{5.198f,0,0});
        for(float z:{off-.864f,on+.817f}){
            float side=z<mouth?-1.f:1.f;
            V at={ax,tower-.979f,z};
            b.box(at,{2.73f,.765f,.132f},Kind::Cladding,unsigned(F::Onyx));
            b.trim(Monument::ServicePlate,at+Z*(side*.067f),Basis::along(Z*side),.765f,
                   {2.73f,float(MillLabel::Dock),0});
            for(float x:{ax-1.19f,ax+1.19f})b.tube({x,at.y+.373f,z},{x,tower+.231f,z},.049f);
        }
    }
    // Both roofs spring from the same columns. Above the reeling hall a
    // glazed monitor faces west. The wet end has the steeper tiled pitch.
    void roof(float a,float d){
        float start=rear()?4.22f:-8.1f;
        float crest=rear()?109.62f:99.19f;
        auto panel=[&](V p,V q,F mat){
            strut(p,q,d-a,.832f,mat);
        };
        float mid=(a+d)*.5f;
        V p={west,eaves,mid},q={start,crest,mid},u={east,eaves,mid};
        panel(p,q,F::Glazed);panel(q,u,F::CastIron);
        // The spandrels close the roof up to its raking edges.
        for(float end:{a+.183f,d-.183f}){
            V k={west,eaves,end},l={east,eaves,end},m={start,crest,end};
            facet(k,l,m,F::Wood);facet(k,m,l,F::Basalt);
        }
        int parts=rear()?5:6;
        for(int j=0;j<parts;j++){
            float z=lerp(a,d,float(j+.5f)/parts);
            V beam={start,eaves-.67f,z};
            V top={start,crest-.48f,z};
            V lo={left-.14f,eaves-.67f,z},hi={right+.14f,eaves-.67f,z};
            strut(lo,hi,.784f,1.29f,F::Wood);
            strut(beam,top,.48f,.49f,F::Warm,Z);
            for(V point:{lo,hi}){
                strut(point,top,.725f,.78f,F::Warm);
                if(!distant()){
                    V centre=lerp(point,top,.47f);
                    strut(centre,beam,.47f,.49f,F::Glazed);
                    strut(centre,lerp(point,beam,.47f),.39f,.41f,F::Copper,Z);
                }
            }
            if(!distant())hang(beam,9.33f,3.481f,j%3==2);
        }
        if(!distant()){
            for(float x:{-17.f,9.f,18.f}){
                float y=lerp(eaves,crest,(x<start?(x-west)/(start-west):(east-x)/(east-start)));
                strut({x,y+.567f,a+.36f},{x,y+.567f,d-.36f},1.372f,.683f,F::Warm);
            }
        }
    }
    // Dyestuffs come down the quay. Split both western bearing walls
    // at dock height so the boat door also serves as a public passage.
    void riverDoor(float a,float d){
        constexpr float half=4.931f;
        room(west,left,a,d,floor,street,F::CastIron);
        room(west,left,a,-half,street,street+10.573f,F::Glazed);
        room(west,left,half,d,street,street+10.573f,F::Glazed);
        if(rear())room(west,left,a,d,street+10.573f,eaves,F::CastIron);
        else{
            // The fire door opens onto the pattern loft. The full depth
            // of the jamb is walkable, including the step round the corner.
            room(west,left,a,d,street+10.573f,loft,F::CastIron);
            room(west-.064f,left+.064f,a,-29.047f,loft,loft+3.826f,F::Glazed);
            room(west-.064f,left+.064f,-25.49f,d,loft,loft+3.826f,F::Glazed);
            room(west,left,a,d,loft+3.826f,eaves,F::CastIron);
            if(close())lamp({west-.257f,loft+4.051f,-27.24f},{.406f,.206f,2.75f},true);
        }
        vault({{west,street+4.585f,0},Basis::along(-X)},half,5.988f,left-west,F::Warm,F::Glazed);
        if(rear()){
            // Leave the loading well open down to the machinery floor.
            slab(-40,west,-40,17.094f,street,1.213f,F::Fired);
            slab(-40,west,20.806f,40,street,1.213f,F::Fired);
            slab(-40,west,17.094f,20.806f,street-5.316f,.753f,F::Basalt);
            room(-40,west,16.646f,17.094f,street-5.316f,street-1.213f,F::CastIron);
            room(-40,west,20.806f,21.225f,street-5.316f,street-1.213f,F::CastIron);
            if(close())b.railing({-39.717f,street,21.021f},{-34.84f,street,21.021f});
        }else slab(-40,west,-40,40,street,1.213f,F::Fired);
        if(distant())return;
        for(float k:{-1.f,1.f}){
            V p={west-.384f,street+3.8f,k*5.61f};
            lamp(p,{.536f,2.112f,.452f},k>0);
            V q={-37.263f,street-1.873f,k*38.98f};
            if(rear()&&k>0){
                strut(q,{q.x,q.y,21.287f},1.46f,1.32f,F::CastIron);
                q.z=16.547f;
            }
            strut(q,{q.x,q.y,k*.319f},1.46f,1.32f,F::CastIron);
            for(int j=0;j<3;j++){
                V foot={-39.24f,street,k*(9.611f+j*11.31f)};
                if(rear()&&j==1&&k>0)continue;
                strut(foot-Y*1.317f,{west+.574f,street-9.96f,foot.z},1.227f,.734f,F::Copper);
                V joint={west+.124f,street+6.47f,foot.z};
                b.tube(joint,joint-X*5.257f,.37f,Kind::Pipe,Steam);
                if(!close())continue;
                lamp(joint-X*4.112f-Y*.416f,{1.451f,.158f,.183f},j==1);
                b.prop(Monument::Drying,joint-X*2.916f-Y*2.79f,
                       Basis::along(-Z*k),2.26f,{4.121f,0,0});
            }
        }
        V flow={-38.721f,street+6.84f,0};
        b.tube(flow-Z*40,flow+Z*(rear()?14.213f:40.f),.577f,Kind::Pipe,Reverse);
        if(rear()){
            b.tube(flow+Z*23.681f,flow+Z*40,.577f,Kind::Pipe,Reverse);
            for(float z:{14.213f,23.681f})
                b.tube(flow+Z*z,{west,flow.y,z},.577f,Kind::Pipe,Steam);
        }
        if(close())b.prop(Monument::Lantern,{west-1.137f,street+7.133f,0},Basis::along(-X),1.268f);
    }
    void housing(float a,float d){
        // The lower mill is fed through the tram arcade. Above it the
        // thick wall is cut into pressure ducts, offices and repair bays.
        riverDoor(a,d);
        room(right,east,a,d,floor,supply-.875f,F::Basalt);
        room(right,east,a,-4.92f,supply-.875f,-19.5f,F::Basalt);
        room(right,east,4.92f,d,supply-.875f,-19.5f,F::Basalt);
        room(right,east,a,d,-19.5f,street-.625f,F::Basalt);
        slab(right,30.9f,-6.81f,6.81f,street,.625f,F::Warm);
        room(right,east,a,-6.81f,street-.625f,street+9.75f,F::Glazed);
        room(right,east,6.81f,d,street-.625f,street+9.75f,F::Glazed);
        room(right,east,a,d,street+9.75f,eaves,F::CastIron);
        slab(left,right,a,d,floor+1.81f,1.81f,F::Basalt);
        roof(a,d);
        int parts=rear()?5:4;
        for(int k=0;k<parts;k++){
            float z=lerp(a,d,float(k+.5f)/parts);
            for(int s:{-1,1}){
                bool outer=s>0;
                float edge=outer?right:left;
                V base={edge-.687f*s,floor+1.81f,z};
                if(fabsf(z)>7.9f){
                    b.clad(base,{1.424f,eaves-base.y,2.425f},k%2?F::Wood:F::Basalt);
                    b.clad(base-X*(.944f*s),{.618f,eaves-base.y-.41f,.624f},F::Warm);
                }
                if(distant())continue;
                float boundary=outer?east:west;
                float rise=fabsf(z)<8.03f?-6.12f:-90.41f;
                float height=eaves+(k%3==1?7.71f:-3.937f);
                b.clad({boundary+s*.47f,rise,z},{.932f,height-rise,5.632f},k%3==0?F::Glazed:F::Copper);
                if(z< -8.4f||z>8.4f){
                    float x=boundary+s*.745f;
                    b.tube({x,rise-8,z+3.542f},{x,height+2.1f,z+3.542f},.689f,Kind::Pipe,Steam);
                }
                if(close()){
                    for(int j=0;j<14;j++){
                        V p={boundary+s*.936f,4.57f+j*5.26f,z};
                        b.prop(Monument::Shutter,p,Basis::along(X*s),4.277f,{5.249f,0,0});
                    }
                }
            }
        }
        if(!distant()){
            for(float side:{-1.f,1.f}){
                V p={right+.72f,street+9.742f,side*5.921f};
                lamp(p-Y*.107f,{2.06f,.236f,.493f},true);
            }
        }
        float mid=.5f*(a+d);
        // The two light volumes overlap across the open seam of the shed.
        b.ch.halls.push_back({{-2.12f,(eaves+floor)*.5f,mid+(rear()?-2.6f:2.6f)},
            {32.36f,(eaves-floor)*.5f,2.6f+.5f*(d-a)},{.175f,.21f,.264f},.95f,rear()?-Z*80.f:zero,0,false,true});
    }
    // The service hole down the middle stays open below the buying floor.
    void dock(float a,float d){
        slab(left,right,a,-10.61f,street,.82f,F::Warm);
        slab(left,-18.181f,-10.61f,24.81f,street,.82f,F::Warm);
        slab(12.317f,right,-10.61f,24.81f,street,.82f,F::Warm);
        slab(left,right,24.81f,d,street,.82f,F::Warm);
        if(distant())return;
        for(float x:{-18.66f,12.971f}){
            strut({x,street-1.36f,a},{x,street-1.36f,d},1.318f,1.082f,F::Wood);
            for(float z:{-8.42f,7.7f,22.141f}){
                V p={x,street-1.37f,z};
                V wall={x<0?left:right,street-12.976f,z};
                strut(p,wall,1.294f,1.477f,F::Glazed);
            }
        }
        if(close()){
            for(float x:{-24.54f,22.339f}){
                for(int k=0;k<4;k++){
                    float z=-23.25f+k*2.847f;
                    b.unit({x,street,z},{2.113f,1.329f,2.364f},Kind::Load,Station);
                    if(k==1||k==3)b.unit({x+.82f,street+1.329f,z},{1.95f,.821f,1.976f},Kind::Load);
                }
            }
            for(float x:{-18.461f,12.647f}){
                for(float z:{-10.387f,14.2f})b.railing({x,street,z},{x,street,z+10.33f},.844f);
            }
            for(float z:{-10.915f,25.26f}){
                if(rear()&&z>0)b.railing({-9.493f,street,z},{-5.31f,street,z},.8f);
                else b.railing({-17.383f,street,z},{-5.31f,street,z},.8f);
                float east=rear()||z<0?11.417f:6.429f;
                b.railing({1.911f,street,z},{east,street,z},.8f);
            }
        }
    }
    static constexpr V winding={-10.025f,-88.76f,7.32f};
    static constexpr float travel=153.34f;
    static constexpr double beat=60./128.;
    static float cycle(double t,double beats){return float(fmod(t/(beats*beat),1.));}
    void warp(){
        WarpHoist chain{winding,travel,(u32(hash64(b.ch.key+90179))&0xffffffc0u)|0x20u};
        if(!distant())b.ch.spindles.push_back(chain);
        for(float x:{-1.f,1.f}){
            V p=winding+X*(x*chain.gauge);
            V top=p+Y*travel;
            for(float z:{-1.f,1.f}){
                V guide=Z*(z*chain.radius);
                b.tube(p+guide,top+guide,.091f,Kind::Pipe,Branch);
            }
            V foot={p.x+x*.718f,floor+1.81f,p.z};
            b.clad(foot,{.758f,top.y-foot.y+.113f,1.467f},F::CastIron);
            V ul={foot.x,79.14f,p.z};
            // The ropes at the crown clear the arc of the moving bolts.
            V ear=p+X*(x*.718f);
            for(float h:{0.f,travel}){
                V q=ear+Y*h;
                b.tube(q-X*(x*.477f),q+X*(x*.41f),.657f,Kind::Pipe,Steam);
            }
            V bearing={left,top.y,p.z};
            if(x<0){
                // The bearing is serviced from the middle gallery. End
                // the timber at the edge of the walk, level with its floor.
                constexpr float landing=64.145f,edge=-23.449f;
                slab(edge,ear.x-.279f,p.z-.963f,p.z+.963f,landing,.881f,F::Wood);
                for(float sign:{-1.f,1.f}){
                    V foot={edge-.48f,landing-1.223f,p.z+sign*.577f};
                    strut(foot,{ear.x-.25f,landing-1.067f,foot.z},.321f,.412f,F::Copper);
                }
                strut(bearing+Y*7.86f,ul,1.02f,1.13f,F::Glazed);
            }else strut(ear+Y*travel,ul,.684f,.757f,F::Wood,Z);
            strut(ul,{ul.x,83.68f,ul.z},1.018f,.982f,F::CastIron,Z);
        }
    }
    void buyingFloor(){
        constexpr float entry=-27.24f;
        slab(left,right,entry,-13.f,market,.783f,F::Warm);
        // The outside stairs serve each landing on the way to the loft.
        // The pallet line climbs more gently along the middle of the room.
        constexpr float landing=11.81f,printing=21.815f;
        flight({-21.47f,market,-13},{-21.47f,landing,4.46f},6.33f,-X);
        slab(left,-13.47f,4.46f,10.46f,landing,.786f,F::Warm);
        flight({-21.47f,landing,10.46f},{-21.47f,printing,27.92f},6.33f,X);
        slab(left,-15.68f,27.92f,40,printing,.827f,F::Warm);
        flight({-15.68f,printing,31.62f},{2.17f,loft,31.62f},6.52f,-Z);
        slab(2.17f,right,25.19f,40,loft,.863f,F::Stucco);
        slab(12.341f,right,entry,-15.17f,loft,.842f,F::Warm);
        gallery(14,[](float t){
            float z=lerp(-15.17f,25.19f,t);
            return std::pair{V{right,0,z},V{12.341f+4.135f*sinf(t*pi),0,z}};
        },loft,.842f,F::Warm,F::Copper);
        slab(left,12.341f,entry,-18.387f,loft,.842f,F::Stucco);
        // Landing steps to the bales, then to the tram side entrance.
        flight({19.79f,-7.1f,3.2f},{19.79f,market,-13},5.01f,X);
        slab(13.89f,right,3.2f,9.8f,-7.1f,.734f,F::Warm);
        flight({19.79f,street,26.f},{19.79f,-7.1f,9.8f},5.01f,-X);
        constexpr float conveyor=6.64f;
        b.sweep({.65f,market,-13},{.65f,market,.781f},{9.6f,conveyor,13.392f},{9.6f,conveyor,25},
                6.38f,.784f,Laundry,-.091f,distant()?8:22);
        gallery(12,[](float t){
            float z=lerp(25.f,40.f,t);
            return std::pair{V{-4.84f+3.77f*sinf(t*pi),0,z},V{right,0,z}};
        },conveyor,.817f,F::Warm,F::Glazed);
        // The return line stops at the loading tongue beside the chain.
        slab(-18.181f,-13.46f,-1.47f,5.316f,street,.82f,F::Wood);
        slab(-18.181f,-13.46f,9.f,14.71f,street,.82f,F::Wood);
        slab(-18.42f,-13.46f,-1.47f,4.46f,landing,.786f,F::Warm);
        if(distant())return;
        // The arch under the gently banked line crosses the lower warehouse.
        auto& line=b.ch.roads.back();
        for(float sign:{-1.f,1.f}){
            V prior{};
            int count=int(line.points.size())-1;
            for(int j=0;j<=count;j++){
                auto& node=line.points[j];
                float bow=6.44f*sinf(j*pi/count);
                V p=node.point(sign*2.961f,-1.07f-bow);
                if(j)strut(prior,p,.49f,.58f,F::Copper);
                if(j%3==1)b.tube(p,node.point(sign*2.961f,-.48f),.087f,Kind::Pipe,Branch);
                if(close()&&j<count&&(sign>0?j<6||j>14:j>6&&j<13)){
                    V a=node.point(sign*3.034f,0),q=line.points[j+1].point(sign*3.034f,0);
                    strut(a+Y*.373f,q+Y*.373f,.222f,.763f,F::Glazed);
                }
                prior=p;
            }
        }
        for(float y:{landing,printing,loft,conveyor}){
            V corner=y==landing?V{-14.373f,y,9.13f}:y==printing?V{-16.38f,y,36.52f}:
                     y==loft?V{2.95f,y,26.457f}:V{2.319f,y,26.788f};
            float x=corner.x>0?right:left;
            strut(corner-Y*1.15f,{x,y-1.15f,corner.z},.83f,.734f,F::Wood);
            strut(corner-Y*1.17f,{x,y-9.34f,corner.z},.84f,.904f,F::Glazed);
            hang(corner-Y*1.561f,3.860f,.55f,true);
        }
        if(!close())return;
        b.railing({-17.47f,market,-13.22f},{-5.3f,market,-13.22f},.88f);
        b.railing({5.92f,market,-13.22f},{15.68f,market,-13.22f},.88f);
        b.railing({-24.53f,landing,4.625f},{-24.53f,landing,10.177f},.85f);
        b.railing({-15.926f,printing,35.64f},{-15.926f,printing,39.36f},.8f);
        b.railing({3.19f,loft,25.48f},{10.942f,loft,25.48f},.91f);
        b.railing({-20.42f,loft,-18.764f},{9.74f,loft,-18.764f},.89f);
        b.railing({13.43f,conveyor,25.23f},{22.14f,conveyor,25.23f},.88f);
        for(float z:{-25.741f,-15.518f}){
            b.trough({-14.84f,market,z},4.76f,1.57f,.71f,{},0,.563f);
            b.trough({13.69f,market,z},4.87f,1.12f,.77f,{},0,.71f);
        }
        b.tree({13.61f,market+.76f,-15.474f},6.38f,true);
        b.tree({-14.68f,market+.696f,-15.49f},8.26f,false);
    }
    static constexpr V drum={-1.74f,0,2.34f};
    // Above an air intake, cloth travels around the rim to dry. The ends
    // line up with two different landings in the adjacent building.
    void rotary(){
        constexpr float deck=6.64f,edge=21.815f,dryer=14.22f;
        slab(-4.84f,right,-40,-31.34f,deck,.82f,F::Warm);
        slab(left,-15.68f,-40,-25.48f,edge,.827f,F::Warm);
        slab(2.17f,right,-40,-25.17f,loft,.863f,F::Stucco);
        flight({-15.68f,edge,-33.618f},{2.17f,loft,-33.618f},6.571f,Z);
        // The two sides of the ramp straddle the descending warp line.
        constexpr float r=16.015f;
        V start=drum+X*r+Y*dryer;
        V end=drum-X*r+Y*edge;
        b.sweep({9.6f,deck,-31.34f},{9.6f,deck,-21.481f},start-Z*14.654f,start,6.21f,.866f,Laundry,.148f,distant()?8:26);
        Road turn;
        turn.half=3.105f;turn.thick=.866f;turn.marks=Laundry;
        int n=distant()?12:b.broad()?22:42;
        for(int j=0;j<=n;j++){
            float t=float(j)/n,theta=pi*t;
            V advance=-X*sinf(theta)+Z*cosf(theta);
            V normal=X*cosf(theta)+Z*sinf(theta);
            float rise=(edge-dryer)*(1.f-cosf(2*theta));
            V tangent=advance+Y*(rise/(pi*r));
            Basis face=Basis::along(tangent,rotate(Y,norm(tangent),-.195f*sinf(theta)));
            turn.points.push_back({drum+normal*r+Y*lerp(dryer,edge,t-sinf(2*theta)/tau),face});
        }
        turn.finish();b.ch.roads.push_back(std::move(turn));
        b.sweep(end,end-Z*9.731f,{-21.47f,edge,-17.12f},{-21.47f,edge,-25.48f},6.21f,.866f,Laundry,0,distant()?7:17);
        for(size_t i=b.ch.roads.size()-3;i<b.ch.roads.size();i++){
            auto &road=b.ch.roads[i];
            for(int s:{1,-1}){
                V prior{};
                for(size_t j=0;j<road.points.size();j++){
                    auto& node=road.points[j];
                    V p=node.point(2.77f*s,-1.173f);
                    if(j)strut(prior,p,.394f,.661f,F::Glazed);
                    if((j%6)==3){
                        V q=node.point(2.81f*s,0);
                        b.clad(q,{.325f,1.162f,.292f},F::Wood);
                        lamp(q+Y*1.371f,{.311f,.418f,.311f},true);
                        if(close()&&j+3<road.points.size()){
                            for(int l=0;l<3;l++){
                                V head=road.points[j+l].point(2.81f*s,0);
                                V tail=road.points[j+l+1].point(2.81f*s,0);
                                strut(head+Y*.866f,tail+Y*.866f,.123f,.137f,F::Wood);
                                if(l==2)b.clad(tail,{.165f,.954f,.163f},F::Glazed);
                            }
                        }
                    }
                    prior=p;
                }
            }
        }
        for(auto [anchor,x]:{std::pair{start,right},std::pair{end,left}}){
            V p=anchor-Y*1.433f;
            strut(p,{x,p.y-8.742f,p.z},1.377f,1.32f,F::Copper);
            strut(p,{x,p.y,p.z},1.32f,1.43f,F::Wood);
        }
        b.sweep({-.98f,deck,-31.34f},{-.98f,deck,-19.246f},{-11.65f,-3.13f,-18.92f},
                {-11.65f,-3.13f,-9.16f},5.784f,.798f,Laundry,.07f,distant()?7:22);
        slab(-19.29f,-8.652f,-9.16f,-3.27f,-3.13f,.792f,F::Glazed);
        flight({-13.47f,street,20.26f},{-13.47f,-3.13f,-3.27f},5.921f,-X);
        slab(-18.181f,-9.71f,20.26f,24.81f,street,.816f,F::Warm);
        strut({left,-4.373f,-5.961f},{-9.421f,-4.373f,-5.961f},1.25f,.91f,F::Copper);
        // A piece of the drying floor can be reached from almost every
        // point of the radial walk. The stack continues down into the sump.
        b.blower(drum-Y*86.63f,5.47f,148.6f,.841f);
        b.ch.fields.back().silk=true;
        b.tube(drum+Y*(floor+1.81f),drum-Y*88.83f,5.47f,Kind::Tank,Intake);
    }
    void rose(){
        constexpr float a=27.26f;
        room(left,right,a,31.f,floor,street-.82f,F::Basalt);
        room(left,-16.14f,a,31.f,street,-4.68f,F::Glazed);
        room(6.14f,right,a,31.f,street,-4.68f,F::Glazed);
        room(left,right,a,31.f,-4.68f,eaves,F::CastIron);
        room(left,right,31.f,33.89f,street-.81f,street,F::Warm);
        // The horizontal drum drives the overhead spindles. A large
        // inspection walk folds over the top of the transmission case.
        V p={drum.x,25.62f,28.38f};
        b.turbine(p,-Z,16.925f);
        slab(left,right,17.13f,a,50.71f,1.691f,F::Warm);
        for(float x:{-24.4f,20.4f}){
            V root={x,street,25.39f};
            b.clad(root,{3.61f,65.019f,3.74f},F::Copper);
            b.clad(root-Z*2.565f+Y*11.46f,{1.63f,46.371f,1.4f},F::Wood);
            if(!distant()){
                lamp(root-Z*3.397f+Y*31.93f,{.717f,37.71f,.264f});
                strut(root-Z*1.38f+Y*41.36f,root-Z*7.612f+Y*49.21f,1.184f,1.479f,F::Glazed);
            }
        }
        if(!distant()){
            for(int j=0;j<6;j++){
                float x=-24.6f+9.32f*j;
                b.trough({x,50.71f,22.167f},5.954f,3.91f,.847f,Basis::along(-Z),0,.95f);
                b.tree({x,51.53f,22.68f},8.07f+2.174f*(j%3),j%3==0);
            }
        }
    }
    void banner(V top,V outward,float w,float h,int ink){
        if(distant())return;
        auto face=Basis::along(outward);
        b.prop(Monument::Banner,top,face,h,{w,float(ink),0});
        for(float k:{-1.f,1.f}){
            V c=top+face.x*(k*.559f*w);
            strut(c,c-outward*1.294f,.182f,.274f,F::Copper);
        }
    }
    void stall(V foot,V normal,float w,float h,bool desk,bool proof=false){
        auto face=Basis::along(normal);
        V side=face.x;
        b.clad(foot-normal*.27f,{w,h,.54f},F::CastIron,face);
        b.clad(foot+Y*h+normal*.731f,{w+.16f,.371f,2.923f},F::Copper,face);
        if(!close())return;
        b.prop(Monument::WeaveShop,foot,face,h,{w,proof?1.f:0.f,0});
        for(float sign:{-1.f,1.f}){
            V edge=foot+side*(sign*(w*.5f-.115f));
            b.clad(edge+normal*.466f,{.221f,h,.891f},F::Wood,face);
            strut(edge+normal*.627f+Y*(h-1.39f),edge+normal*2.072f+Y*h,.162f,.168f,F::Copper);
        }
        if(desk){
            V c=foot+normal*1.317f;
            b.clad(c,{w-.87f,.845f,.817f},F::Copper,face);
            b.clad(c+Y*.845f,{w-.67f,.16f,1.027f},F::Warm,face);
            for(float sign:{-1.f,1.f}){
                V q=c+Y*.499f+normal*.431f+side*(sign*w*.199f);
                b.box(q,{w*.314f,.51f,.121f},Kind::Cladding,unsigned(F::Wood),face);
            }
        }
    }
    void marketBays(){
        for(float k:{-1.f,1.f}){
            for(int s=0;s<(k<0?3:2);s++){
                float x=k*(13.81f+5.562f*s);
                stall({x,market,-26.7f},Z,5.34f,4.427f,s!=1);
            }
            if(!distant()){
                float l=k<0?-27.179f:10.823f,h=k<0?-10.823f:24.86f;
                slab(l,h,-27.24f,-22.341f,7.04f,.437f,F::Glazed);
                slab(l,h,-27.24f,-22.341f,15.134f,.458f,F::Wood);
                for(int i=0;i<4;i++){
                    float a=lerp(l,h,float(i+.5f)/4);
                    V p={a,7.04f,-27.24f};
                    b.prop(Monument::Shutter,p,{},5.82f,{(h-l)*.25f-.116f,0,0});
                    if(!close())continue;
                    b.prop(Monument::Skein,{a,13.935f,-22.728f},{},3.7f+.67f*(i%2),{(h-l)*.25f-.242f,0,0});
                    b.clad({a,7.04f,-22.611f},{.187f,7.636f,.221f},F::Copper);
                }
                b.railing({l+.13f,7.04f,-22.589f},{h-.13f,7.04f,-22.589f},.95f);
                banner({k*16.88f,29.37f,-26.019f},Z,6.079f,12.96f,k>0?1:0);
            }
        }
        if(!distant()){
            // Old signs mark the high pattern library and its night stalls.
            for(int j=0;j<5;j++){
                float x=-23.17f+7.579f*j;
                // The first stall has a shorter counter beside the fire door.
                float inset=j==0?.81f:0.f;
                stall({x+inset,loft,-26.70f},Z,7.28f-2*inset,5.52f,j!=2);
                b.prop(Monument::Pattern,{x,42.64f,-27.24f},{},9.363f,{5.1f,0,0});
            }
            stall({-28.66f,market,-17.914f},X,5.731f,5.66f,true);
            stall({25.22f,market,-17.93f},-X,5.276f,4.87f,false);
        }
        if(close()){
            // The selling floor has an unobstructed crossing between
            // both stairs. All cabinets and planters face away from it.
            for(int k:{1,-1}){
                V normal=k<0?X:-X;
                float x=k<0?-26.82f:23.43f;
                b.box({x,market+4.55f,-15.32f},{.511f,.26f,3.54f},Kind::Lamp,Shelter);
                b.clad({x,market,-13.481f},{.403f,4.68f,.412f},F::Copper);
                V p={x,market+4.52f,-15.21f};
                b.prop(Monument::Skein,p,Basis::along(normal),2.96f,{3.639f,0,0});
            }
            b.trough({-26.327f,21.815f,33.73f},8.764f,1.61f,.87f,Basis::along(X),0,.76f);
            b.tree({-26.367f,21.815f+.846f,33.76f},10.2f,true);
            b.lamp({-11.325f,market,-13.631f},Z,4.782f,5.52f);
            b.lamp({11.438f,loft,25.683f},-Z,4.271f,5.934f);
        }
        // The fan room and the buying floor are joined by a high, wide
        // ledge, where the pattern clerks can watch the rolls pass below.
        if(!distant()){
            for(int j=0;j<4;j++){
                V p={right-.54f,loft,-9.14f+9.1f*j};
                if(j==1){
                    b.prop(Monument::Creel,p,Basis::along(-X),6.757f,{6.364f,0,0});
                    b.clad(p+X*.217f,{.438f,6.765f,6.421f},F::Basalt);
                }else stall(p,-X,7.48f,5.16f,j!=2);
            }
            for(int j=0;j<3;j++){
                V p={right-.54f,6.64f,27.91f+j*4.608f};
                stall(p,-X,4.268f,4.21f,j!=1);
            }
            b.trough({19.56f,6.64f,26.36f},4.24f,1.71f,.764f,Basis::along(-Z),4.2f,.84f);
            b.tree({18.66f,7.38f,26.77f},7.34f,false);
        }
    }
    void balcony(V seat,V normal,float width,float depth,float tall,int levels,int type,bool openEnd=false){
        const Basis face=Basis::along(normal);
        auto pt=[&](float x,float y,float z){return seat+face*V{x,y,z};};
        const float spine=std::min(depth*.42f,3.9f);
        // The deep creels are recessed so their guard and the neighbouring
        // shutters form a single wall all the way along the gallery.
        const float back=spine-(close()?Site::guard-Site::sash:0.f);
        b.clad(pt(0,0,.5f*back),{width-.133f,tall*levels-.529f,back},F::CastIron,face);
        for(int j=0;j<=levels;j++){
            float y=j*tall;
            const float reach=depth-(j%3==1?.589f:.03f);
            if(openEnd&&j==0){
                // Recess the last two bays to leave room for the return
                // turn around the back of the press.
                float reachBack=loftRim-left;
                b.clad(pt(0,y-.527f,.5f*reachBack),{width,.527f,reachBack},F::Wood,face);
                const float lip=reach-reachBack;
                b.clad(pt(4.3f,y-.527f,reachBack+.5f*lip),{width-8.6f,.527f,lip},F::Wood,face);
            }else b.clad(pt(0,y-.527f,.5f*reach),{width,.527f,reach},j%3==0?F::Wood:F::Copper,face);
            if(openEnd&&j==levels){
                // A landing for rolls coming off the hoist. Leave the
                // middle clear so a handcart can swing in either direction.
                float edge=left+reach;
                slab(edge,edge+2.31f,winding.z-4.255f,winding.z+4.255f,ridge,.469f,F::Plank);
                if(!distant())for(int end:{-1,1}){
                    float z=winding.z+end*3.858f;
                    strut({edge+2.05f,ridge-.623f,z},{edge-3.75f,ridge-4.133f,z},.282f,.318f,F::Copper);
                    lamp({edge+2.209f,ridge-.236f,z},{.257f,.104f,.652f});
                }
            }
            if(distant())continue;
            if(j==0)for(int k:{-1,1}){
                V p=pt(k*width*.415f,0,reach*.86f);
                strut(p-Y*.445f,p-normal*(reach*.86f)-Y*4.68f,.465f,.571f,F::Glazed);
            }
            if(j==levels)continue;
            if(!close())continue;
            int count=std::max(2,int(width/4.323f));
            float bay=width/count;
            b.panel(pt(0,y,back),face,width-.145f,tall-.615f,Site::guard);
            for(int i=0;i<count;i++){
                float u=bay*(i+.5f)-.5f*width;
                V p=pt(u,y,spine);
                if((i+type+2*j)%7==1){
                    b.trim(Monument::Creel,pt(u,y,back),face,tall-.72f,{bay-.23f,0,0});
                }else{
                    b.clad(pt(u,y,(back+spine)*.5f),{bay-.043f,tall-.534f,spine-back},F::CastIron,face);
                    b.trim(Monument::Shutter,p,face,tall-.67f,{bay-.19f,0,0});
                }
            }
            V lo=pt(-width*.5f+.31f,y,reach-.23f),hi=pt(width*.5f-.31f,y,reach-.23f);
            if(openEnd&&j==0)lo+=face.x*2.893f;
            if(openEnd&&j==1){
                hi-=face.x*3.663f;
                b.railing(lo,{lo.x,lo.y,winding.z+1.104f},.727f);
                b.railing({hi.x,hi.y,winding.z-1.104f},hi,.727f);
            }else if(openEnd&&j==0){
                V turn=pt(-width*.5f+8.767f,y,reach-.23f);
                V delta=normal*(loftRim-left-reach);
                b.railing(lo+delta,turn+delta,.727f);
                b.railing(turn,hi,.727f);
            }else if(type%2||j%2)b.railing(lo,hi,.727f);
            if(j==0&&type%3==1)b.trough(pt(.16f*width,y,reach-(openEnd?.743f:.921f)),
                                      width*.412f,openEnd?.856f:1.173f,.647f,face,3.04f,.665f);
            if((j+type)%3==0){
                b.prop(Monument::Skein,pt(-.113f*width,y+tall-.83f,reach-.246f),face,tall*.582f,{width*.625f,0,0});
                b.box(pt(0,y+tall-.7f,reach-.841f),{width*.76f,.265f,.421f},Kind::Lamp,Shelter,face);
            }
            for(float side:{-1.f,1.f}){
                if(openEnd&&side>0)continue;
                b.clad(pt(side*(width*.5f-.219f),y,depth-1.283f),{.294f,tall-.527f,.331f},F::Copper,face);
            }
        }
    }
    void wings(){
        if(rear()){
            balcony({right,27.88f,-11.34f},-X,19.51f,8.22f,5.916f,4,1);
            balcony({left,35.82f,-8.293f},X,27.83f,9.376f,6.217f,3,2);
            balcony({right,-1.683f,15.32f},-X,11.447f,6.124f,4.753f,2,0);
            banner({-18.f,68.42f,26.04f},-Z,6.77f,15.77f,2);
            banner({15.4f,74.6f,26.04f},-Z,6.64f,21.17f,0);
            banner({right-9.442f,50.792f,-13.721f},-X,8.41f,21.33f,0);
            banner({left+10.422f,54.468f,-5.673f},X,10.43f,22.78f,1);
        }else{
            balcony({right,9.13f,7.32f},-X,30.534f,7.521f,5.12f,3,3);
            balcony({right,44.97f,8.931f},-X,24.463f,13.02f,6.419f,3,0);
            balcony({left,25.89f,-3.961f},X,19.517f,10.38f,4.84f,4,5);
            balcony({left,36.07f,25.41f},X,23.86f,11.664f,5.51f,3,4);
            balcony({left,58.12f,6.6f},X,47.17f,6.34f,6.025f,2,1,true);
            for(int k=0;k<3;k++){
                float y=24.234f;
                V p={right-8.741f,y,-4.19f+k*9.63f};
                banner(p,-X,5.16f,13.51f+k*2.673f,(k+1)%4);
            }
            banner({left+11.57f,44.68f,-7.43f},X,8.99f,25.77f,0);
            banner({left+12.71f,51.421f,20.28f},X,10.73f,19.161f,2);
            if(close()){
                b.prop(Monument::Pattern,{left+1.791f,8.17f,-3.62f},Basis::along(X),17.91f,{7.981f,0,0});
                b.prop(Monument::Creel,{left+1.699f,8.771f,19.61f},Basis::along(X),14.237f,{12.61f,0,0});
                b.clad({left+.835f,-1.482f,-3.62f},{1.676f,18.837f,8.094f},F::Copper);
                b.clad({left+.841f,7.87f,19.61f},{1.707f,15.611f,12.91f},F::CastIron);
            }
        }
    }
    // Main transmission shafts run across the shed on cradles below
    // the rafters. The drooping bundles are supported at both ends.
    void crossDrive(float z,float y,float drop,float radius,int index){
        int n=b.broad()?8:21;
        V from={left,y,z},to={right,y-2.891f,z+index*1.73f};
        if(!distant())for(float sign:{-1.f,1.f}){
            V p=sign>0?to:from;
            b.box(p-X*sign*1.276f,{2.63f,4.83f,5.2f},Kind::Cladding,unsigned(F::CastIron));
            b.tube(p-X*sign*2.581f,p-X*sign*3.336f,1.583f*radius,Kind::Pipe,Steam|Branch);
        }
        V prev=from;
        for(int j=1;j<=n;j++){
            float t=float(j)/n;
            V p=lerp(from,to,t)-Y*(4*drop*t*(1-t))+Z*(.78f*sinf(t*pi));
            V axis=norm(p-prev);
            b.tube(prev,p+axis*.048f,radius,Kind::Pipe,Branch|(index%2?Steam:Plain));
            if(close()&&j%4==3)b.tube(p-axis*.338f,p+axis*.288f,radius+.192f,Kind::Pipe,Branch|Reverse);
            prev=p;
        }
    }
    void overhead(){
        if(rear()){
            // Keep the walk out of the jet clear even at the top of a leap.
            crossDrive(-12.98f,78.83f,5.17f,.866f,2);
            crossDrive(17.88f,78.342f,4.51f,.634f,-1);
            crossDrive(13.17f,80.13f,6.02f,1.06f,-1);
        }else{
            // Keep both bearings below the gallery slab and the return
            // shaft clear of the uppermost shops.
            crossDrive(-9.16f,54.93f,5.08f,1.145f,0);
            crossDrive(-16.24f,53.67f,5.34f,.573f,1);
            crossDrive(24.72f,77.78f,9.12f,1.78f,1);
        }
    }
    void lines(){
        if(distant())return;
        for(int k=0;k<7;k++){
            V u={left+2.176f,75.126f+k*1.163f,-24.832f+2.882f*k};
            V v={right-2.157f,78.53f+k*.621f,-22.116f+2.371f*k};
            float width=.136f+.012f*k;
            auto before=b.ch.cables.size();
            b.serviceLine(u,v,8.42f+k*.681f,width);
            if(before==b.ch.cables.size())continue;
            for(float side:{-1.f,1.f}){
                V anchor=side<0?u:v;
                b.tube(anchor+X*side*2.141f,anchor-X*side*.018f,.31f,Kind::Pipe,Steam|Branch);
                b.tube(anchor+X*side*.693f,anchor+X*side*.062f,.462f,Kind::Pipe,Reverse);
            }
        }
    }
    static constexpr float supply=-27.5f,well=-65.875f,pump=-81.875f;
    // A duct runs between the two rows of viaduct piers, directly under
    // the running rails. One flight connects it to each side of the mill.
    void underpass(){
        constexpr float width=2.039f;
        slab(13.87f,40+width,-4.92f,4.92f,supply,.875f,F::Warm);
        float a=rear()?-40.f:4.92f,q=rear()?-4.92f:40.f;
        slab(40-width,40+width,a,q,supply,.875f,F::Glazed);
        if(!distant()){
            for(float sign:{1.f,-1.f}){
                float x=40+(width-.197f)*sign;
                strut({x,supply-1.229f,a},{x,supply-1.229f,q},.465f,.711f,F::Copper);
                for(int i=0;i<6;i++){
                    float z=lerp(a,q,(i+.5f)/6.f);
                    V v={x,supply,z};
                    b.clad(v,{.226f,9.53f,.324f},F::CastIron);
                    strut(v+Y*4.39f,{40,-18.233f,z},.521f,.451f,F::Copper);
                    if(sign<0&&i%2==0)hang({40,-18.247f,z},2.411f,2.92f,true);
                }
                strut({40+sign*1.73f,-22.35f,a},{40+sign*1.73f,-22.35f,q},.319f,.357f,F::Basalt);
                if(close()){
                    b.railing({x,supply,a+.15f},{x,supply,q-.15f},.917f);
                    b.railing({13.99f,supply,4.717f*sign},{37.653f,supply,4.717f*sign},.87f);
                }
            }
            for(float x:{19.76f,31.62f}){
                hang({x,-16.982f,0},3.36f,5.87f);
                for(int k:{-1,1})
                    strut({x,supply-.85f,k*4.38f},{x,-17.75f,k*4.38f},.307f,.341f,F::Wood,Z);
            }
        }
        if(rear()){
            // Feed water arrives beside the open fan. Jumping toward its
            // centre puts the runner into the same flow as the loose fibre.
            slab(4.065f,13.87f,-4.92f,4.92f,supply,.875f,F::Warm);
            strut({4.78f,supply-1.364f,0},{right,supply-1.364f,0},1.729f,.983f,F::CastIron);
            for(int k:{1,-1}){
                V v={4.33f,supply+.242f,k*4.531f};
                lamp(v,{.319f,.484f,.416f},true);
            }
        }else{
            slab(left,-13.46f,-9.13f,14.344f,supply,.887f,F::Warm);
            b.sweep({-13.46f,supply,-5.32f},{-4.23f,supply,-5.32f},{.441f,supply,0},
                    {6.12f,supply,0},5.97f,.801f,Laundry,.052f,b.broad()?6:16);
            slab(6.12f,13.87f,-4.92f,4.92f,supply,.875f,F::Warm);
            // A street stair joins the underside of the delivery dock
            // through the same hole used by the braked pallet carts.
            flight({9.287f,supply,4.92f},{9.287f,street,24.81f},4.587f,X);
            if(!distant()){
                stall({left+.54f,supply,6.712f},X,6.226f,4.346f,true);
                hang({-6.47f,street-.94f,-11.82f},5.82f,4.845f,true);
            }
        }
    }
    void dip(){
        if(!rear()){
            // Full-width landings at both chains. One meets the intake
            // arcade. The other follows the dye pipes into the wet end.
            slab(left,-13.46f,-3.54f,18.62f,well,.916f,F::Glazed);
            slab(left,-15.627f,18.62f,40.f,well,.916f,F::Glazed);
            slab(left,-13.46f,-6.761f,16.81f,-87.947f,.763f,F::Warm);
            slab(left,-13.46f,-2.46f,14.61f,-46.757f,.763f,F::Warm);
            flight({-19.81f,-87.947f,-6.761f},{-19.81f,-77.763f,-23.2f},4.254f,X);
            slab(left,-17.341f,-27.24f,-23.2f,-77.763f,.764f,F::Warm);
            flight({-24.638f,-77.763f,-23.2f},{-24.638f,well,-3.54f},4.472f,X);
            for(float y:{-87.947f,-46.757f,well}){
                for(float z:{1.26f,13.41f}){
                    V p={-14.462f,y-1.38f,z};
                    strut(p,{left,y-1.38f,z},.941f,.933f,F::Wood);
                    strut(p,{left,y-10.39f,z},.818f,.715f,F::CastIron);
                    if(!distant())hang(p-Y*.469f,2.44f,.62f,true);
                }
            }
        }else{
            slab(left,-15.627f,-40.f,-26.88f,well,.916f,F::Glazed);
            flight({-19.821f,pump,2.83f},{-19.821f,well,-26.88f},5.733f,-X);
            slab(left,-7.429f,2.83f,13.53f,pump,.918f,F::Warm);
            for(float z:{3.87f,12.45f}){
                V p={-8.47f,pump-1.385f,z};
                strut(p,{left,pump-1.385f,z},.918f,.944f,F::Wood);
                strut(p,{left,pump-18.68f,z},1.244f,1.239f,F::CastIron);
            }
            if(close()){
                b.railing({-26.7f,pump,13.22f},{-8.26f,pump,13.22f},.78f);
                b.railing({-16.47f,pump,3.061f},{-7.653f,pump,3.061f},.866f);
                b.lamp({-9.35f,pump,9.7f},-Z,5.13f,6.956f);
            }
        }
    }
    static constexpr float crown=50.71f,library=45.25f;
    // The tracing room takes natural light from the west monitor. The
    // pattern is stretched over one tilted frame, with the operator's
    // stair behind it and the inspection bench on the high side.
    static constexpr float tracing=52.6f,clerks=58.12f,loftRim=-23.39f;
    static constexpr V atPlate={-18.486f,tracing+.015f,36.238f};
    static constexpr V byPlate={-.064f,0,-1.f};
    static bool inLoft(V p){return p.x< -12.f&&p.y>51.8f&&p.z> -17.3f&&p.z<38.f;}
    void sunLoft(){
        constexpr float lip=-17.566f,rim=loftRim,edge=-20.943f;
        // A cart can turn off the winding ramp before the common landing.
        slab(-4.8765f,1.3965f,35.85f,40.f,crown,.734f,F::Warm);
        b.sweep({-4.8765f,crown,37.916f},{-9.317f,crown,37.916f},
                {-11.83f,tracing,34.993f},{lip,tracing,34.993f},
                3.812f,.562f,Laundry,0,distant()?6:19);
        if(!distant()){
            const auto& path=b.ch.roads.back();
            for(int sign:{-1,1})for(size_t j=0;j+3<path.points.size();j+=3){
                const auto &a=path.points[j],&q=path.points[j+3];
                strut(a.point(sign*1.713f,-.83f),q.point(sign*1.713f,-.83f),.421f,.582f,F::Copper);
                if(close())b.railing(a.point(sign*1.772f,0),q.point(sign*1.772f,0),.819f);
            }
            for(float z:{33.293f,36.632f}){
                strut({lip-.14f,tracing-5.36f,z},{-12.46f,tracing-1.42f,z+.496f},.294f,.412f,F::Wood);
            }
        }
        // The landing fits the gap between the old timber deck and the
        // back of the frame. Keep this end of the gallery open to it.
        constexpr float stairX=(rim+edge)*.5f;
        flight({stairX,tracing,17.367f},{stairX,clerks,27.223f},edge-rim,-X);
        slab(rim,edge,27.223f,30.185f,clerks,.476f,F::Wood);

        constexpr float lo=13.687f,hi=30.158f;
        Basis face=Basis::along({1,.257f,0});
        V base={-19.201f,tracing,.5f*(lo+hi)};
        float height=(clerks-tracing+.443f)/face.y.y;
        b.clad(base-face.z*.144f,{hi-lo,height,.288f},F::BlueCanvas,face);
        V cap=base+face.y*height;
        b.box(cap+face.y*.106f-face.z*.18f,{hi-lo+.154f,.212f,.367f},
              Kind::Cladding,unsigned(F::Copper),face);
        V drum=cap+face.y*.638f+face.z*.398f;
        b.tube(drum-face.x*8.594f,drum+face.x*8.594f,.341f,Kind::Pipe,Branch);
        if(distant())return;
        b.prop(Monument::Proof,base,face,height,{hi-lo,0,0});
        for(float z:{lo+.138f,hi-.164f}){
            strut({-19.616f,tracing,z},{-20.63f,clerks,z},.193f,.254f,F::Copper,Z);
        }
        for(float sign:{-1.f,1.f}){
            V block=cap+face.x*(sign*8.481f);
            strut(block-face.y*.118f-face.z*.093f,block+face.y*.633f+face.z*.398f,.308f,.384f,F::Copper);
        }
        // Lamps under the edge light the little stair behind the frame.
        lamp(cap-face.y*.234f-face.z*.343f,{.129f,.099f,hi-lo-.326f},true);
        b.railing({lip-.171f,tracing,36.986f},{left+.171f,tracing,36.986f},.94f);
        b.railing({-26.202f,tracing,13.692f},{-20.321f,tracing,13.692f},.867f);
        b.railing({-23.156f,clerks,30.032f},{-25.766f,clerks,30.032f},.791f);
        b.trough({-26.451f,tracing,32.178f},5.473f,1.48f,.74f,Basis::along(X),0,.774f);
        b.tree({-26.464f,tracing+.719f,32.519f},6.717f,true);
        // Scalded copper water lines under the bridge feed the dye bench.
        if(close()){
            V work={-27.751f,tracing,20.625f};
            stall(work,X,6.673f,3.681f,true,true);
            b.conduit({{-28.583f,tracing-.46f,21.969f},{-28.583f,tracing+4.513f,21.969f},
                       {-28.583f,tracing+4.513f,17.969f},{-29.14f,tracing+4.513f,17.969f}},.093f);
            b.trough({-27.227f,tracing,15.387f},1.6f,1.32f,.758f,Basis::along(X),0,.712f);
            b.lamp({-23.082f,tracing,24.111f},-X,3.256f,3.618f);
        }
    }
    // The mill sends the cloth down a long inclined stretching bed to
    // dry. One live edge faces the open shed. Below it the harvesters
    // can take the finished rolls across to the drying garden.
    static constexpr float ridge=70.17f,bale=54.471f;
    static constexpr float rimZ=30.185f,tableX=-24.895f,drainX=-22.815f;
    static constexpr float outlet=-22.208f,transfer=-19.854f;
    static constexpr float quay=-11.743f,bay=34.29f/13.f,bridgeZ=-40.f+bay*8;
    // One stair serves all three office floors. A shallow return along
    // the outside of the stairwell opens into the middle gallery.
    void dyeStair(){
        constexpr float door=-16.985f,turn=-24.294f,mid=64.145f;
        flight({-24.717f,clerks,door},{-24.717f,mid,turn},3.47f,-X);
        slab(-26.452f,-16.313f,-27.24f,turn,mid,.538f,F::Plank);
        flight({-21.123f,mid,turn},{-21.123f,ridge,door},3.396f,X);
        slab(-22.89f,-19.425f,door,-12.826f,ridge,.622f,F::Plank);
        slab(-19.158f,-16.313f,turn,door,mid,.538f,F::Plank);
        slab(-23.449f,-16.313f,door,-13.218f,mid,.538f,F::Plank);
        if(distant())return;
        for(float z:{-26.493f,-13.667f}){
            strut({left,mid-.93f,z},{-16.632f,mid-.93f,z},.676f,.837f,F::Wood);
            float seat=z< -20.f?left:-22.904f;
            strut({seat,mid-4.244f,z},{-17.19f,mid-1.097f,z},.485f,.488f,F::Copper);
        }
        if(!close())return;
        for(float x:{-23.86f,-18.79f}){
            V base={x,mid+.588f,-27.236f};
            b.prop(Monument::Pattern,base,{},4.698f,{4.208f,0,0});
            lamp(base+Y*4.967f+Z*.221f,{3.771f,.134f,.309f},true);
        }
        b.railing({-16.44f,mid,-27.08f},{-16.44f,mid,-13.39f},.969f);
        b.railing({-16.67f,mid,-13.35f},{-23.437f,mid,-13.35f},.966f);
        b.railing({-19.277f,mid,-23.994f},{-19.277f,mid,-17.107f},.728f);
        b.railing({-19.531f,ridge,door+.207f},{-19.531f,ridge,-12.984f},.961f);
        b.railing({-19.732f,ridge,-12.946f},{-22.83f,ridge,-12.946f},.958f);
        b.railing({-26.297f,mid,-27.161f},{-26.297f,mid,-24.538f},.86f);
        lamp({-22.211f,ridge-.725f,-14.35f},{3.619f,.17f,.246f});
    }
    void tenter(){
        if(rear()){
            // The side edge of two garden bays has been squared off below.
            // Both skins meet it precisely at the end of this incline.
            b.sweep({transfer,bale,bridgeZ},{transfer+2.517f,bale,bridgeZ},
                    {quay-2.62f,crown,bridgeZ},{quay,crown,bridgeZ},
                    2*bay,.583f,Laundry|Shelter|Shop,0,distant()?6:18);
            // From either end of the shed a worker can reach the top
            // of the screens. The garden path passes below this landing.
            constexpr float gantry=bale+6.118f+.237f;
            flight({-21.934f,bale,-8.899f},{-21.934f,gantry,-20.237f},3.528f,X);
            slab(drainX-2.198f,-20.17f,outlet,-20.237f,gantry,.391f,F::Plank);
            if(distant())return;
            strut({drainX,gantry-.546f,-21.16f},{left,gantry-.548f,-21.16f},.372f,.36f,F::Wood);
            strut({left,bale+1.813f,-21.16f},{-24.19f,gantry-.485f,-21.16f},.253f,.295f,F::Copper);
            const auto &bridge=b.ch.roads.back();
            for(int sign:{-1,1}){
                float edge=sign*(bay-.153f);
                for(size_t j=0;j+3<bridge.points.size();j+=3){
                    const auto &a=bridge.points[j],&d=bridge.points[j+3];
                    strut(a.point(edge,-.91f),d.point(edge,-.91f),.43f,.759f,F::Copper);
                    if(close())b.railing(a.point(edge,0),d.point(edge,0),.824f);
                }
                float z=bridgeZ+sign*(bay-.187f);
                strut({-15.825f,51.671f,z},{-20.08f,47.842f,z},.298f,.433f,F::Wood);
            }
            b.railing({transfer-.174f,bale,bridgeZ+bay+.147f},{transfer-.174f,bale,4.916f},.906f);
            if(close()){
                b.trough({-25.616f,bale,-.776f},8.156f,1.746f,.782f,Basis::along(X),3.805f,.792f);
                b.tree({-25.626f,bale+.758f,-2.767f},6.712f,true);
                b.tree({-25.668f,bale+.758f,.874f},5.57f,false);
            }
            return;
        }
        V a={tableX,ridge,rimZ},d={drainX,bale,80+outlet};
        constexpr float half=2.126f;
        b.sweep(a,a+Z*5.138f,d-Z*5.384f,d,2*half,.493f,Laundry|Band,.081f,distant()?12:36);
        const auto& bed=b.ch.roads.back();
        // Each bay has a tensioned sun screen. Model its upper and
        // lower surfaces so a runner can land on top from the rafters.
        std::array<V,7> nodes;
        for(int k=0;k<=6;k++)nodes[k]=bed.points[k*(bed.points.size()-1)/6].p;
        if(!distant())for(size_t j=0;j+1<bed.points.size();j+=3){
            const auto& p=bed.points[j];const auto& q=bed.points[j+3];
            for(float side:{-1.f,1.f}){
                float u=side*(half-.228f);
                strut(p.point(u,-.723f),q.point(u,-.723f),.44f,.658f,F::Copper);
                if(close()){
                    u=side*(half+.089f);
                    b.tube(p.point(u,.122f),q.point(u,.122f),.109f,Kind::Pipe,Branch|Steam);
                    b.tube(p.point(u,-.411f),p.point(u,.201f),.146f,Kind::Pipe,Branch);
                }
            }
        }
        for(int k=0;k<=6;k++){
            auto head=[&](V base){
                base.y=lerp(ridge,bale,(base.z-rimZ)/(d.z-rimZ))+6.118f;
                return base;
            };
            V root=nodes[k],top=head(root);
            V rightEnd=top+X*2.426f;
            V leftEnd=top-X*2.271f;
            b.tube(leftEnd,rightEnd,.121f,Kind::Pipe,Steam|Branch);
            for(float side:{-1.f,1.f}){
                V q=top+X*(side*2.207f);
                strut(q,q-Y*(top.y-root.y+1.108f),.214f,.182f,F::Wood,Z);
                strut(q-X*(side*.722f),q-Y*1.223f,.115f,.111f,F::Copper,Z);
            }
            if(k==6)continue;
            V next=head(nodes[k+1]);
            unsigned colour=k%3==0?Steam:(k%3==1?Shop:Plain);
            Road shade;
            shade.half=2.198f;shade.thick=.048f;shade.kind=Kind::Awning;
            shade.marks=Laundry|Band|Shelter|colour;
            V chord=next-top;
            int parts=distant()?3:10;
            for(int j=0;j<=parts;j++){
                float t=float(j)/parts;
                float sag=chord.z*.204f;
                V location=lerp(top,next,t)+Y*(.237f-sag*t*(1-t));
                V tangent={0,chord.y-sag*(1-2*t),chord.z};
                shade.points.push_back({location,Basis::along(tangent)});
            }
            shade.finish();
            b.ch.roads.push_back(std::move(shade));
            strut(leftEnd,next-X*2.271f,.145f,.135f,F::Copper);
            strut(rightEnd,next+X*2.426f,.147f,.138f,F::Copper);
            if(close()){
                b.prop(Monument::DryingBed,top,{},float(k),next-top);
                lamp(top-Y*.288f,{2.79f,.107f,.162f},k%3==1);
            }
            if(k%2==0){
                V foot=root-Y*.904f;
                strut({left,foot.y,root.z},foot+X*2.197f,.361f,.399f,F::CastIron);
                strut({left,foot.y-5.16f,root.z},foot+X*1.737f,.418f,.415f,F::Wood);
            }
        }
    }
    void clerestory(){
        if(!rear()){
            // The top of the library meets the winding chain on its west
            // side. The long lintel of the dye house makes a return walk.
            slab(-18.81f,-13.46f,-2.82f,5.798f,library,.67f,F::Warm);
            slab(left,-13.46f,5.798f,13.33f,library,.67f,F::Warm);
            slab(-17.23f,-10.16f,13.33f,17.48f,library,.67f,F::Warm);
            // Printed cards go from the buying gallery to the winding shop.
            // Keep the west stringer clear of the descending roll trays.
            constexpr float landing=38.536f,axis=15.56f,breadth=3.722f;
            flight({15.76f,loft,axis},{4.637f,landing,axis},breadth,-Z);
            slab(.929f,4.637f,axis-.5f*breadth,axis+.5f*breadth,landing,.758f,F::Copper);
            flight({.929f,landing,axis},{-10.16f,library,axis},breadth,-Z,.892f);
            for(float k:{-1.f,1.f}){
                V pier={2.889f,landing-1.015f,axis+k*1.596f};
                strut(pier,V{-9.975f,library-3.923f,pier.z},.53f,.72f,F::Wood);
                strut(pier,V{16.56f,loft-4.142f,pier.z},.53f,.72f,F::Wood);
                if(!distant()){
                    V top=pier+Y*6.432f;
                    b.tube(pier-Y*.273f,top,.113f,Kind::Pipe,Branch);
                    lamp(top-Y*.943f,{.349f,1.662f,.353f},false);
                }
            }
            if(!distant())b.tube({2.889f,landing+5.413f,axis-1.596f},
                {2.889f,landing+5.413f,axis+1.596f},.108f,Kind::Bar);
            b.sweep({-13.87f,library,17.48f},{-13.87f,library,27.38f},
                {-1.74f,crown,28.919f},{-1.74f,crown,35.85f},6.273f,.745f,Laundry,-.125f,distant()?8:23);
            strut({-16.43f,library-1.53f,15.81f},{left,library-8.96f,15.81f},1.23f,1.61f,F::Copper);
            if(!distant()){
                b.railing({-12.17f,library,13.527f},{-10.36f,library,13.527f},.918f);
                b.trough({-23.76f,library,11.667f},5.965f,1.271f,.8f,{},2.6f,.77f);
                b.tree({-24.368f,library+.794f,11.653f},3.973f,true);
                for(int i:{-1,1}){
                    auto &path=b.ch.roads.back();
                    for(size_t j=0;j+2<path.points.size();j+=2){
                        auto p=path.points[j],q=path.points[j+2];
                        strut(p.point(i*2.82f,-1.06f),q.point(i*2.82f,-1.06f),.533f,.677f,F::Wood);
                        if(close()&&(j<6||j>14))b.railing(p.point(i*2.937f,0),q.point(i*2.937f,0),.944f);
                    }
                }
            }
        }else{
            gallery(13,[](float a){
                float z=lerp(-40.f,-5.71f,a);
                float w=3.1365f+8.11f*ease(.35f,.97f,a);
                float edge=a>=6.9f/13&&a<=9.1f/13?quay:drum.x-w;
                return std::pair{V{edge,0,z},V{drum.x+w,0,z}};
            },crown,.745f,F::Warm,F::Wood);
            gallery(15,[](float a){
                float z=lerp(8.52f,17.13f,a);
                float w=4.86f+5.68f*a*a;
                return std::pair{V{drum.x-w,0,z},V{drum.x+w,0,z}};
            },crown,1.41f,F::Warm,F::Copper);
            flight({12.27f,loft,-25.17f},{12.27f,40.68f,-9.35f},5.44f,-X);
            slab(9.44f,16.09f,-9.35f,-3.35f,40.68f,.69f,F::Glazed);
            flight({12.27f,40.68f,-3.35f},{12.27f,crown,13.11f},5.44f,X);
            slab(9.46f,16.387f,13.11f,17.13f,crown,.687f,F::Warm);
            for(float sign:{-1.f,1.f}){
                V p=drum+Y*crown+X*(sign*3.17f);
                strut(p+Z*6.78f-Y*1.89f,p+Z*21.68f-Y*1.89f,.937f,.96f,F::Wood);
                strut(p-Z*8.67f-Y*1.23f,p-Z*22.37f-Y*1.23f,.54f,.974f,F::Wood);
                strut(p-Z*14.21f-Y*1.16f,p-Z*14.21f+Y*32.8f,.277f,.283f,F::Copper,Z);
                b.tube(p+Z*7.94f,p+Z*7.94f+Y*32.76f,.163f,Kind::Pipe,Steam);
            }
            if(!close())return;
            for(float x:{-8.81f,5.33f}){
                b.trough({x,crown,-8.46f},4.42f,1.88f,.83f,{},4.16f,.84f);
                b.tree({x,crown+.81f,-8.41f},10.44f,x<0);
                b.trough({x,crown,15.81f},4.41f,1.64f,.84f,Basis::along(-Z),4.63f,.862f);
                b.tree({x,crown+.81f,15.81f},7.966f,x>0);
            }
            b.railing({-26.51f,crown,17.41f},{-16.43f,crown,17.41f},.96f);
            b.railing({17.12f,crown,17.41f},{23.84f,crown,17.41f},.953f);
        }
    }
    void boil(){
        // The vat lids open onto the darker dye room. Condensate drains
        // into a single basin below the two houses.
        float a=rear()?-40.f:-27.24f,d=rear()?27.26f:40.f;
        b.volume(left+.056f,right-.056f,a+.068f,d-.068f,floor+1.81f,floor+2.536f,Kind::Channel);
        if(!rear()){
            constexpr float roll=-46.757f;
            slab(-24.26f,-13.46f,-13.847f,-2.46f,roll,.763f,F::Warm);
            slab(-13.46f,right,-13.847f,-5.1f,roll,.763f,F::Glazed);
            slab(16.918f,right,-5.1f,31.73f,roll,.763f,F::Warm);
            strut({-13.48f,roll-1.373f,-9.36f},{right,roll-1.373f,-9.36f},1.79f,1.36f,F::Wood);
            for(int j=0;j<3;j++){
                float z=1.95f+j*10.414f;
                V p={7.847f,roll-.227f,z};
                float r=j==1?4.116f:3.682f;
                V base=p-Y*(r+.37f);
                b.tube(base-X*8.77f,base+X*8.77f,r,Kind::Tank,Intake);
                for(float k:{-1.f,1.f}){
                    V q=base+X*(k*8.059f);
                    b.tube(q-X*.318f,q+X*.318f,r+.318f,Kind::Pipe,Steam|Branch);
                    V root={q.x,floor+1.81f,z};
                    b.clad(root,{1.654f,base.y-root.y,2.62f},F::CastIron);
                    b.tube(q-X*1.376f,q+X*1.376f,1.484f,Kind::Pipe,Reverse|Branch);
                    if(!distant())lamp(q+Y*(r+.35f),{.431f,.064f,1.86f},true);
                }
                if(close()){
                    V spool=base+Y*(r+6.814f);
                    b.tube(spool-X*7.64f,spool+X*7.64f,.117f,Kind::Bar);
                    for(int sign:{-1,1}){
                        V end=spool+X*(sign*7.646f);
                        b.tube(end,end-Y*4.941f,.131f,Kind::Pipe,Steam);
                        b.tube(end-Y*4.941f,end-Y*7.741f,.24f,Kind::Pipe);
                    }
                    banner({right-1.19f,roll+13.f,z},-X,6.07f,10.816f,(j+2)%4);
                }
            }
            balcony({right,-85.6f,10.596f},-X,35.692f,7.68f,6.8f,3,4);
            balcony({-17.14f,-56.f,-27.24f},Z,16.48f,5.21f,5.658f,3,1);
            crossDrive(-18.13f,-61.26f,3.87f,.873f,-1);
            crossDrive(21.63f,-78.67f,7.843f,1.31f,2);
        }else{
            balcony({right,-62.419f,3.89f},-X,30.694f,9.421f,5.78f,4,2);
            balcony({left,-55.42f,-4.91f},X,25.46f,6.682f,4.794f,3,3);
            balcony({-2.711f,-79.22f,27.26f},-Z,39.169f,7.91f,7.12f,4,1);
            crossDrive(-17.291f,-83.361f,8.37f,.694f,-2);
            crossDrive(17.26f,-34.11f,11.26f,.79f,1);
            // Expansion vessels pin the intake garden to the floor below.
            for(int j=0;j<4;j++){
                float r=3.61f+(j%2)*1.47f;
                V p={13.669f,floor+1.81f,-29.31f+j*14.064f};
                V top=p+Y*(27.12f+j*2.26f);
                b.tube(p,top,r,Kind::Tank,Intake);
                b.tube(top,top+Y*1.41f,r+.46f,Kind::Pipe,Steam);
                b.tube(top+Y*1.41f,top+Y*17.74f,.88f,Kind::Pipe,Steam);
                b.conduit({top+Y*17.74f,top+Y*18.826f,{right,top.y+18.826f,p.z}},.88f);
            }
        }
        if(distant())return;
        for(int k=0;k<5;k++){
            float z=a+(d-a)*(k+.5f)/5.f;
            float x=k%2?right:left;
            V root={x,floor+1.92f,z};
            V p={x,street-4.721f,z};
            b.tube(root,p,.666f,Kind::Pipe,Steam);
            for(int j=0;j<3;j++){
                float y=-52.17f-j*28.56f;
                V point={x+(k%2?-1.177f:1.177f),y,z};
                lamp(point,{.54f,14.53f,.693f},j%2==0);
                strut(point,point-X*(k%2?-1.28f:1.28f),1.36f,16.348f,F::CastIron);
            }
        }
    }
    // Between the up and down runs, two banks of Jacquard heads share a
    // frame. The shuttles leave room for the cases to round both pulleys.
    static constexpr float frames[]={-65.875f,-46.757f,-27.5f,street,market,11.81f,21.815f,loft,45.25f};
    void weavers(){
        for(float level:frames){
            V frame={winding.x,level,winding.z};
            b.clad(frame,{7.468f,5.614f,1.108f},F::CastIron);
            if(distant())continue;
            for(float sign:{-1.f,1.f}){
                V n=Z*sign,p=frame+n*.553f;
                Basis face=Basis::along(n);
                b.clad(p+n*.384f,{7.331f,.471f,.814f},F::Copper,face);
                b.clad(p+n*.421f+Y*5.21f,{7.426f,.389f,.876f},F::Wood,face);
                lamp(p+n*.724f+Y*5.146f,{5.942f,.13f,.189f});
                if(close())b.prop(Monument::Jacquard,p,face,5.127f,{7.28f,0,0});
            }
        }
    }
    void cardRoom(){
        if(distant())return;
        // This long cupboard continues through the partition. The card
        // library backs onto the upper staircase and its winding shop.
        Basis face=Basis::along(-X);
        for(int j=0;j<2;j++){
            float z=rear()?-36.245f+j*6.924f:29.31f+j*6.925f;
            V p={23.938f,loft,z};
            b.clad(p+X*.917f,{6.89f,9.325f,1.834f},F::Wood,face);
            b.clad(p-X*.438f,{6.835f,.572f,.921f},F::Copper,face);
            b.clad(p-X*.62f+Y*6.414f,{6.858f,.484f,1.356f},F::Copper,face);
            lamp(p-X*.986f+Y*6.336f,{.422f,.166f,5.49f},!rear());
            if(!close())continue;
            if(rear()){
                b.prop(Monument::Pinion,p+Y*.572f,face,5.771f,{6.537f,float(j),0});
                b.prop(Monument::Pattern,p+Y*8.092f,face,2.283f,{6.682f,0,0});
            }else{
                b.prop(Monument::Creel,p+Y*.572f,face,5.801f,{6.633f,0,0});
                b.prop(Monument::Skein,p+Y*9.154f-X*.438f,face,2.114f,{6.527f,0,0});
            }
            for(float sign:{-1.f,1.f}){
                V brace=p-X*.461f+Z*(3.217f*sign);
                b.clad(brace+Y*.572f,{1.01f,5.842f,.304f},F::Wood);
                strut(brace+Y*5.371f,brace-X*.708f+Y*6.439f,.184f,.229f,F::Copper);
            }
        }
    }
    void make(){
        b.ch.name="Selvedge";
        float a=rear()?-40.f:north,d=rear()?31.f:40.f;
        housing(a,d);
        dock(rear()?a:-27.24f,d);
        if(rear()){
            b.ch.hub={-15.83f,street,28.492f};
            rotary();rose();
        }else{
            b.ch.hub={.65f,market,-21.177f};
            entry();approach();buyingFloor();warp();weavers();marketBays();
        }
        wings();overhead();underpass();dip();clerestory();boil();cardRoom();
        if(!rear()){sunLoft();dyeStair();}
        tenter();
        lines();
    }
};
} // namespace gs
