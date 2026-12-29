#pragma once
#include "tenements.hpp"

namespace gs {

// Local +Z follows the working lane. Keep the turn, door spacing and
// stair landings independent of how much detail a distant tile requests.
struct Quarter : Houses {
    static constexpr float grade=Borough::street+.137f;
    Frame3 lane;
    Rng lots;
    float left,right,north,south;
    int tint;
    explicit Quarter(Borough& place):Houses{place},lots{b.ch.key+43121}{
        Cell id=b.ch.id;
        left=-40+b.avenueWidth(id-CX);right=40-b.avenueWidth(id);
        north=-b.streetEdge(id,-1)+b.aisle(id,b.seed);
        south=b.streetEdge(id,1)-b.aisle(id+CZ,b.seed);
        constexpr V faces[]={X,-Z,-X,Z};
        lane={V{lots.range(-1.73f,1.73f),grade,lots.range(-1.63f,1.63f)},
              Basis::along(faces[lots.pick(4)])};
        tint=lots.pick(12);
    }
    V at(float x,float y,float z)const{return lane.point({x,y,z});}
    V dir(V u)const{return lane.b*u;}
    Basis look(V out)const{return Basis::along(dir(out));}
    void bed(float l,float r,float n,float s,float roof,float depth,F coat){
        b.clad(at((l+r)*.5f,roof-depth,(n+s)*.5f),{fabsf(r-l),depth,fabsf(s-n)},coat,lane.b);
    }
    void post(float x,float y,float z,float h,float w,F coat){
        b.clad(at(x,y,z),{w,h,w},coat,lane.b);
    }
    void counter(V foot,V out,float span,float height,int craft,int hue){
        if(!close())return;
        stall(foot,dir(out),span,height,craft,hue);
    }
    void hedge(V foot,V out,float width,float fall=0){
        if(!close())return;
        b.trough(foot,width,.824f,.691f,look(out),fall,.736f);
    }
    void orchard(float x,float y,float z,float h,bool spring){
        V q=at(x,y,z);
        b.clad(q,{3.54f,.591f,3.34f},F::Terrazzo,lane.b);
        b.clad(q+Y*.591f,{3.181f,.099f,3.024f},F::Leafage,lane.b);
        b.tree(q+Y*.688f,h,spring,lane.b);
        if(close())b.prop(Monument::HerbBox,q+Y*.672f,lane.b,.612f,{2.984f,0,2.855f});
    }
    void street(F paving,float opening=0){
        if(opening==0)slab(left,right,north,south,grade,2.821f,paving);
        else{
            slab(left,-opening,north,south,grade,2.821f,paving);
            slab(opening,right,north,south,grade,2.821f,paving);
            slab(-opening,opening,north,-opening,grade,2.821f,paving);
            slab(-opening,opening,opening,south,grade,2.821f,paving);
        }
        for(float side:{-1.f,1.f}){
            float edge=side<0?left:right;
            float z=side<0?north:south;
            for(float k:{-1.f,1.f}){
                b.pier(edge-side*6.91f,k*17.293f,Borough::base,grade-2.81f,5.354f,4.675f);
            }
            if(b.level>2)continue;
            // Stone kerbs and scuppers follow the actual bends in the road.
            b.clad({edge-side*.193f,grade-.251f,(north+south)*.5f},{.386f,.267f,south-north},F::StoneCap);
            b.clad({(left+right)*.5f,grade-.251f,z-side*.214f},{right-left-.772f,.267f,.428f},F::StoneCap);
            for(int i:{-1,1}){
                float x=i<0?left:right;
                V root={x-i*2.151f,grade,z-side*2.276f};
                if(i==side)b.lamp(root,-X*i,4.553f,3.712f);
                else{
                    b.trough(root,4.002f,1.152f,.799f,Basis::along(i*X),0,.717f);
                    b.tree(root+Y*.797f,7.27f+.132f*tint,side>0);
                }
            }
        }
    }
    // The lower cross-street continues under a stone bridge. Two pairs
    // of stepped alleys lead up to the trades on the bridge itself.
    void stepside(){
        b.ch.name="Coppersmith Steps";
        street(F::Shale);
        lane.p.x=std::clamp(lane.p.x,-.57f,.57f);
        lane.p.z=std::clamp(lane.p.z,-.54f,.54f);
        float mid=lots.range(4.525f,5.24f);
        float top=mid+lots.range(4.13f,4.916f);
        float run=lots.range(8.01f,9.363f),width=lots.range(5.311f,7.246f);
        float h=.5f*width,land=11.789f;
        b.ch.hub=at(0,top,0);
        b.ch.halls.push_back({at(0,top*.5f,0),abs3(dir({24.231f,top*.525f,4.68f})),
                              {.924f,.716f,.643f},.853f});
        // The tunnel carries a full floor above its keystone.
        float spring=top-4.953f;
        for(float i:{-1.f,1.f}){
            float face=i*5.812f;
            vault({at(face,spring,0),look(X*i)},3.509f,4.227f,1.268f,F::Fired,F::Plaster);
            for(float k:{-1.f,1.f}){
                V pier=at(i*5.178f,0,k*4.133f);
                b.clad(pier,{1.268f,top-.726f,1.248f},F::Glazed,lane.b);
                b.clad(pier,{1.522f,.81f,1.47f},F::CastIron,lane.b);
                if(close()){
                    b.clad(pier+Y*(spring-.51f),{1.623f,.488f,1.568f},F::StoneCap,lane.b);
                    b.prop(Monument::Lantern,pier-dir(Z*k)*.954f+Y*3.286f,look(-Z*k),1.083f);
                }
            }
        }
        // One continuous market from east to west, with through doors at
        // both ends and benches set back under the cantilevered roof.
        bed(-24.81f,24.81f,-4.31f,4.31f,top,.726f,F::Plaster);
        for(float i:{-1.f,1.f}){
            float x=i*lots.range(.447f,.851f);
            float landing=land+4.814f;
            V low=at(x,0,i*(landing+run));
            V high=at(x,mid,i*landing);
            flight(low,high,width,dir(X*i));
            bed(-11.974f,11.974f,i*land,i*landing,mid,.652f,F::Terrazzo);
            flight(at(x,mid,i*land),at(x,top,i*4.31f),width,dir(-X*i));
            float door=i*lots.range(4.011f,4.201f);
            // Recessed entrance to the workshops under the landing.
            bed(-11.545f,11.545f,i*12.149f,i*15.777f,mid-.652f,mid-.652f,F::Indigo);
            if(close()){
                counter(at(-5.78f,0,i*12.149f),-Z*i,9.612f,mid-.653f,9,tint+1);
                counter(at(5.78f,0,i*12.149f),-Z*i,9.612f,mid-.653f,14,tint);
                hedge(at(x-i*(h+2.524f),mid,landing*i-i*.482f),i*Z,3.978f,2.17f);
            }
            for(float k:{-1.f,1.f}){
                float foot=lots.range(21.198f,22.906f);
                float center=(land+landing)*.5f*i;
                flight(at(foot*k,0,center),at(11.974f*k,mid,center),3.841f,dir(Z*i));
                // The upper houses have shops on both sides of their block,
                // a lane of their own and no inaccessible outer wall of towers.
                float start=6.244f,end=24.281f,split=lots.range(14.497f,16.119f);
                for(int j:{0,1}){
                    float l=j?split+.246f:start,r=j?end:split-.246f;
                    float u=.5f*(l+r)*k,w=r-l;
                    float back=lots.range(10.328f,11.321f)*i;
                    bed(l*k,r*k,door,back,top-.756f,top-.756f,j?F::Warm:F::Basalt);
                    bed(l*k,r*k,i*4.31f,back,top,.756f,F::Zinc);
                    V shop=at(u,0,door);
                    if(close()){
                        counter(shop,-Z*i,w-1.f,4.481f,imod(tint+j+(k<0?1:3),16),tint+j);
                        b.clad(shop+Y*4.274f-dir(Z*i)*1.283f,{w-.21f,.237f,2.648f},F::Copper,lane.b);
                        b.prop(Monument::Shutter,shop+Y*4.682f,look(-Z*i),top-5.497f,{w-.346f,0,0});
                        V rear=at(u,0,back);
                        V face=dir(Z*i);
                        b.prop(Monument::Shutter,rear+Y*.123f,look(Z*i),4.077f,{w-.727f,0,0});
                        b.clad(rear+Y*4.131f+face*.421f,{w+.213f,.284f,.842f},F::Zinc,lane.b);
                        if(j){
                            V beam=rear+Y*(top-1.169f)+face*.345f;
                            b.clad(beam,{w-.377f,.167f,.758f},F::Wood,lane.b);
                            b.prop(Monument::Bunting,beam+face*.379f,look(Z*i),
                                top-5.959f,{w*.76f,0,0});
                        }else{
                            b.prop(Monument::Shutter,rear+Y*4.424f,look(Z*i),top-5.157f,{w-.419f,0,0});
                        }
                        if(j){
                            V side=at(end*k,0,.5f*(door+back));
                            b.prop(Monument::Shutter,side,look(k*X),3.825f,{fabsf(door-back)-.524f,0,0});
                            b.prop(Monument::Shutter,side+Y*4.334f,look(k*X),top-5.11f,{fabsf(door-back)-.734f,0,0});
                            b.clad(side+Y*3.833f+dir(X*k)*.287f,{.614f,.352f,fabsf(door-back)},F::Copper,lane.b);
                        }
                    }
                    int floors=j?lots.integer(1,3):lots.integer(3,6);
                    int shade=imod(tint+int(i*3+k*2)+j*5,12);
                    house(at(u,top,door),dir(-i*Z),w,fabsf(back-door),floors,lots.range(3.98f,4.264f),
                          shade,imod(tint+int(k+i*4)+j*5,16));
                    if(j&&close())hedge(at(u,top,back),Z*i,w-.438f,4.46f);
                }
                // Smaller cottages shoulder the low ends of the steps.
                float front=lots.range(6.756f,8.64f);
                float rear=lots.range(14.22f,17.23f);
                V cottage=at(front*k,0,i*21.771f);
                house(cottage,dir(-k*X),lots.range(8.12f,9.523f),rear-front,
                      lots.integer(1,3),mid,imod(tint+int(i+k*4),12),-1);
                orchard(22.641f*k,0,21.429f*i,lots.range(6.546f,10.81f),i+k>-.5f);
            }
            // The outer pair of stairs bypass both switchbacks for runners
            // arriving from the neighbouring roof or the tram stop.
            float reach=i*26.521f;
            V base=at(reach,0,i*23.984f),summit=at(reach,top,i*2.612f);
            flight(base,summit,3.639f,dir(X*i));
            bed(i*24.81f,i*28.395f,i*2.612f,-i*3.06f,top,.819f,F::Terrazzo);
            post(i*26.971f,0,-i*1.689f,top-.815f,.772f,F::CastIron);
            truss(at(i*26.971f,top-6.233f,-i*1.689f),at(reach,top-1.054f,i*2.528f),.612f,.625f,F::Zinc);
            if(close()){
                b.railing(at(28.221f*i,top,2.456f*i),at(28.221f*i,top,-3.013f*i),.879f);
                hedge(at(26.327f*i,top,-2.611f*i),-i*Z,2.475f,3.493f);
                // Stacked sheet copper and open hoops on the drying beam.
                V a=at(9.12f*i,top+7.692f,-4.75f),q=at(9.12f*i,top+7.692f,4.75f);
                truss(a,q,.361f,.467f,F::Wood);
                for(int n=-1;n<2;n++){
                    V hub=(a+q)*.5f+dir(Z)*(n*2.164f)-Y*(2.061f+.383f*n);
                    V from=hub+Y*(2.061f+.383f*n);
                    for(float side:{-1.f,1.f})
                        b.tube(from+dir(Z)*(.627f*side),hub+dir(Z)*(.592f*side),.049f,Kind::Pipe);
                    for(int j=0;j<12;j++){
                        auto edge=[&](int k){return hub+(Y*cosf(k*pi/6.f)+dir(Z)*sinf(k*pi/6.f))*.732f;};
                        b.tube(edge(j),edge(j+1),.156f,Kind::Pipe,Steam);
                    }
                }
            }
        }
    }
    // The propagating house is a shortcut in three directions. The
    // irrigation channel stays at grade, a hanging walk joins both
    // galleries, and the shallow outer glass can be crossed on foot.
    void glasshouse(){
        b.ch.name="Palm House";
        street(F::Terrazzo);
        float mid=lots.range(5.618f,6.361f);
        float eaves=mid+lots.range(5.778f,6.681f);
        float ridge=lots.range(5.119f,7.114f);
        float half=lots.range(19.142f,20.459f);
        float edge=lots.range(11.312f,13.187f);
        b.ch.hub=at(0,mid,0);
        b.ch.halls.push_back({at(0,(eaves+ridge)*.496f,0),abs3(dir({edge+3.f,(eaves+ridge)*.51f,half+1.5f})),
                              {.622f,.947f,.886f},.932f});
        auto curve=[&](float t,float z){
            return at(edge*t,eaves+ridge*(1-t*t),z);
        };
        // The fluted vault steps down to a zinc gutter on both galleries.
        int strips=b.level>1?10:20;
        for(int i=0;i<strips;i++){
            float lo=2.f*i/strips-1,hi=2.f*(i+1)/strips-1;
            V a=curve(lo,0),q=curve(hi,0);
            truss(a,q,2*half,.247f,(i+1)%5?F::Skylight:F::Clear);
            if(b.level<3)truss(a-dir(Z)*(half+.169f),a+dir(Z)*(half+.169f),.164f,.419f,F::CastIron);
            if(!close())continue;
            for(int k=-3;k<=3;k++){
                V offset=dir(Z)*(k*half/3);
                truss(a+offset-Y*.089f,q+offset-Y*.089f,.414f,.496f,F::Copper);
            }
        }
        // The service wing has a public lower market. Its roof is the
        // landing at mid-height between the two flights on that side.
        for(float k:{-1.f,1.f}){
            float x=k*edge,outer=x+4.773f*k,stair=x+7.161f*k;
            bed(x,outer,-half,half,mid,.67f,F::Plank);
            bed(x,outer,-half,half,eaves,.611f,F::Zinc);
            for(int j=-3;j<=3;j++){
                float z=float(j)*half/3;
                post(x,0,z,eaves-.08f,.561f,F::CastIron);
                if(j%2)post(outer-k*.346f,0,z,eaves-.046f,.523f,F::Glazed);
                if(!close())continue;
                b.clad(at(x,0,z),{1.182f,1.073f,1.178f},F::Tile,lane.b);
                V p=at(x,eaves-.184f,z);
                truss(p-Y*3.4f,curve(.767f*k,z)-Y*.473f,.389f,.348f,F::Copper);
                if(j%2)b.prop(Monument::Lantern,at(x-1.182f*k,eaves-2.646f,z),lane.b,1.793f);
                if(j!=0&&std::abs(j)!=3&&(j<0)!=(k<0)){
                    hedge(at(x-k*.38f,mid,z-1.068f),-k*X,4.312f,2.773f);
                    b.prop(Monument::Bunting,at(x-k*.24f,eaves-.732f,z),look(-k*X),
                           3.781f,{1.581f,0,0});
                }
            }
            float step=lots.range(13.738f,14.942f);
            float turn=lots.range(2.551f,3.518f);
            bed(outer,stair+k*2.165f,-turn,turn,mid,.792f,F::Terrazzo);
            flight(at(stair,0,(step+turn)*k),at(stair,mid,turn*k),4.123f,dir(k*X));
            flight(at(stair,mid,-turn*k),at(stair,eaves,-(step+turn)*k),4.123f,dir(k*X));
            bed(outer,stair+k*2.133f,-(step+turn)*k,-(step+turn+4.697f)*k,eaves,.753f,F::Warm);
            for(float side:{-1.f,1.f}){
                post(stair+1.655f*k,0,.843f*turn*side,mid-.76f,.681f,F::CastIron);
                post(stair+side*1.348f,0,-(step+turn+3.93f)*k,eaves-.743f,.644f,F::Zinc);
                // A pair of pharmacists' kiosks below each wing.
                float z=side*half*.657f;
                float width=half*.429f;
                V foot=at(outer-k*.807f,0,z);
                b.clad(foot,{width,mid-.669f,.613f},F::Wood,look(-k*X));
                counter(foot-dir(k*X)*.307f,-k*X,width-.316f,mid-1.119f,
                        side>0?14:5,imod(tint+int(side+k),12));
                if(close())hedge(at(outer-k*.563f,eaves,side*half*.274f),k*X,6.773f,2.981f);
            }
            // Long raised beds alternate with stone seats and shallow
            // reflecting pools so there are diagonal jumps at ground level.
            for(int j=-2;j<=2;j++){
                float z=j*(half*.386f)+k*.581f;
                if(j%2==0){
                    float x=k*lots.range(7.84f,8.958f);
                    float height=lots.range(8.761f,11.447f);
                    if(j)orchard(x,0,z,height,j==2*k);
                    else{
                        // Keep the sightline and the path over the water clear.
                        b.trough(at(x,0,z),3.543f,2.09f,.684f,lane.b,0,1.617f);
                        if(close())b.prop(Monument::Reed,at(x,.643f,z),lane.b,2.527f);
                    }
                    if(close()){
                        V head=at(x,0,z+2.917f*k);
                        b.trough(head,3.62f,1.172f,.731f,lane.b,0,1.254f);
                        b.clad(head-dir(X*k)*2.112f,{.756f,.512f,2.672f},F::Wood,lane.b);
                    }
                }else{
                    float x=7.563f*k;
                    bed(x-2.216f,x+2.216f,z-1.337f,z+1.337f,.391f,.391f,F::Plaster);
                    b.box(at(x,.462f,z),{4.194f,.154f,2.466f},Kind::Channel,0,lane.b);
                    if(close())for(float u:{-1.f,1.f})
                        b.prop(Monument::Reed,at(x+1.616f*u,.53f,z-.24f*u),lane.b,1.379f+.191f*u);
                }
            }
            // A potting yard opens behind the terraces. Its tall retaining
            // wall follows the stairs and catches overspill from the eaves.
            float yard=stair+k*2.571f;
            float lengthwise=lots.range(7.165f,10.853f);
            V wall=at(yard,0,-3.81f*k);
            float high=mid-.711f;
            b.clad(wall,{lengthwise,high,.671f},F::Fired,look(k*X));
            b.clad(wall+Y*high+dir(k*X)*1.578f,{lengthwise+.621f,.435f,3.952f},F::Leafage,look(k*X));
            for(float end:{-1.f,1.f}){
                V q=wall+dir(k*X)*3.071f+dir(Z)*(end*(lengthwise*.5f-.116f));
                b.clad(q,{.289f,high,.316f},F::CastIron,lane.b);
                if(close())truss(q+Y*(high-1.452f),q-dir(k*X)*1.628f+Y*high,.268f,.219f,F::Wood);
            }
            if(close()){
                b.prop(Monument::Shutter,wall+dir(k*X)*.341f,look(k*X),high,{lengthwise-.436f,0,0});
                V q=wall+dir(k*X)*1.068f;
                b.clad(q,{lengthwise*.762f,1.067f,1.426f},F::Tile,look(k*X));
                b.prop(Monument::Cuttings,q+Y*1.061f,look(k*X),1.523f,{lengthwise*.748f,0,1.177f});
                hedge(wall+Y*(high+.431f)+dir(k*X)*3.283f,k*X,lengthwise-.302f,3.561f);
            }
            // Tea rooms and seed stores face the two entrances.
            float length=lots.range(6.532f,7.094f);
            V foot=at(-k*7.384f,0,(half+.452f)*k);
            house(foot,dir(-k*Z),length,5.53f,lots.integer(1,3),mid*.765f,
                  imod(tint+int(2*k),12),k>0?5:11);
            if(close()){
                V post=at(k*3.339f,0,k*(half+.861f));
                b.clad(post,{.351f,5.286f,.364f},F::Copper,lane.b);
                V beam=at(-k*5.836f,4.775f,k*(half+.861f));
                truss(beam,post+Y*4.775f,.369f,.262f,F::Copper);
                V sign=(beam+post+Y*4.775f)*.5f-Y*1.063f;
                for(float grip:{-1.f,1.f}){
                    V pin=sign+dir(X)*(grip*2.783f);
                    b.tube(pin+Y*.612f,pin+Y*.939f,.047f,Kind::Pipe);
                }
                b.prop(Monument::OrchardSign,sign,look(k*Z),1.448f,{6.763f,0,0});
            }
        }
        b.box(at(0,.048f,0),{4.260f,.11f,2*half+.598f},Kind::Channel,0,lane.b);
        for(float k:{-1.f,1.f}){
            V a=at(-edge,mid,k*3.857f),q=at(edge,mid,-k*3.857f);
            if(k<0){
                b.sweep(a,a+dir(X)*9.54f,q-dir(X)*9.54f,q,3.934f,.643f,Side|Bay,0,b.broad()?10:24);
                if(close())for(int n:{-1,1}){
                    const auto& sample=b.ch.roads.back().points[12+n*6];
                    for(float side:{1.f,-1.f}){
                        V cable=sample.point(1.818f*side,0);
                        V local=lane.local(cable);
                        float height=eaves-mid+ridge*(1-sq(local.x/edge));
                        b.tube(cable-Y*.391f,cable+Y*height,.061f,Kind::Pipe);
                    }
                }
            }
            bed(2.131f*k,2.693f*k,-half-.3f,half+.3f,.208f,.216f,F::Glazed);
            b.plank(at(-3.082f*k,.256f,half*.54f*k),at(3.082f*k,.256f,(half*.54f+3.036f)*k),
                    3.62f,.117f,Kind::Plate,Side);
        }
    }
    // The feed pipes carry river water through the street into settling
    // tanks two storeys down. The two turns of the towpath leave a flat
    // landing opposite each valve. A bridge over the machinery stays open
    // when the pressure below is too high to cross the central jet.
    void settling(){
        b.ch.name="Sounding Well";
        lane.p={0,grade,0};
        constexpr float rim=23.342f;
        street(F::Shale,rim);
        float fall=lots.range(11.728f,15.346f);
        float sump=-fall*2.f;
        float radius=lots.range(15.07f,16.23f);
        b.ch.hub=at(-radius,-fall,0);
        auto drum=[&](float angle){return dir(X)*cosf(angle)+dir(Z)*sinf(angle);};
        int count=b.broad()?24:48;
        // Each plate shares the edge of the straight paving at the rim.
        gallery(count,[&](float t){
            V n=drum(tau*t);
            return std::pair{n*20.306f,n*(rim/std::max(fabsf(n.x),fabsf(n.z)))};
        },grade,1.207f,F::Terrazzo,F::CastIron);
        bed(-rim,rim,-rim,rim,sump,1.717f,F::Zinc);
        b.ch.halls.push_back({at(0,-fall,0),{rim,fall+.781f,rim},{.501f,.659f,.927f},.971f,
                             at(0,-.037f,0),21.263f});
        float balcony=lots.range(4.791f,5.311f);
        // The front doors share one service balcony at the level of the
        // clerestory. Leave the two street approaches open underneath.
        gallery(count,[&](float t){
            V n=drum(tau*t);
            float angle=8.f*pi*t;
            float spread=.5f+.5f*cosf(angle);
            float out=22.94f+2.73f*spread;
            return std::pair{n*(19.43f-.865f*spread),n*out};
        },grade+balcony,.663f,F::Plank,F::Copper);
        for(int i=0;i<4;i++){
            float angle=pi*.25f+i*pi*.5f;
            V n=drum(angle);
            float depth=lots.range(6.82f,7.218f);
            int hue=imod(tint+i*3,12);
            // The corner rooms are rotated toward the water. The short
            // ends of the balconies sit below the roofline on both sides.
            V entry=lane.p+n*22.839f;
            house(entry,-n,lots.range(11.28f,13.57f),depth,lots.integer(2,6),
                  balcony,hue,i==1?12:i==3?5:9);
            V footing=lane.p+n*23.442f;
            for(float flank:{-1.f,1.f}){
                float az=angle+flank*.443f;
                V normal=drum(az),x=cross(Y,normal);
                V column=lane.p+normal*22.791f;
                b.clad(column,{.725f,balcony-.625f,.89f},F::CastIron,Basis::along(normal));
                if(close()){
                    b.clad(column,{1.262f,.902f,1.08f},F::Plaster,Basis::along(normal));
                    V collar=column+Y*(balcony-2.08f);
                    for(float side:{-1.f,1.f})
                        truss(collar,collar+x*(2.035f*side)+Y*1.629f,.489f,.561f,F::Warm);
                    V seat=lane.p+normal*19.427f+Y*balcony;
                    hedge(seat,lane.b.local(-normal),3.436f,2.451f);
                    b.prop(Monument::Lantern,column-normal*.797f+Y*3.215f,Basis::along(-normal),1.358f);
                }
            }
            b.clad(footing+Y*sump,{10.184f,-sump-1.217f,2.892f},F::Basalt,Basis::along(n));
            if(close()){
                b.clad(footing+Y*(sump+.012f)-n*1.633f,{10.266f,1.114f,.673f},F::Glazed,Basis::along(n));
                V shutter=footing-n*1.459f;
                for(int j=0;j<4;j++){
                    V level=shutter+Y*(sump+.52f-(sump+1.761f)*j*.25f);
                    b.prop(Monument::Shutter,level,Basis::along(-n),4.522f,{8.78f,0,0});
                    b.clad(level+Y*4.533f-n*.274f,{9.822f,.378f,.758f},F::Copper,Basis::along(n));
                }
            }
            V inlet=lane.p+drum(angle+.339f)*22.67f;
            b.tube(inlet+Y*sump,inlet+Y*.912f,.714f,Kind::Pipe,Steam);
            if(close()){
                for(int j=0;j<7;j++){
                    V p=inlet+Y*(sump*(.97f-.155f*j));
                    b.tube(p,p+Y*.289f,.841f,Kind::Pipe);
                }
                b.conduit({inlet+Y*.894f,inlet+Y*3.812f,entry+drum(angle+pi*.5f)*5.657f+n*3.236f+Y*3.812f},.268f);
            }
        }
        for(float k:{1.f,-1.f}){
            // Public stairs from the outside lane to the ring.
            V low=at(k*27.092f,0,k*10.492f),high=at(k*27.092f,balcony,k*.221f);
            flight(low,high,3.672f,dir(X*k));
            bed(24.937f*k,28.976f*k,.221f*k,-4.723f*k,balcony+.036f,.772f,F::Zinc);
            post(28.311f*k,0,-3.816f*k,balcony-.734f,.637f,F::Copper);
            if(close()){
                b.railing(at(k*28.795f,balcony,k*.172f),at(k*28.795f,balcony,-4.617f*k),.891f);
                hedge(at(k*26.921f,balcony+.031f,-4.355f*k),-k*Z,3.556f,2.461f);
            }
        }
        // Extend the outside corner of the approach to meet the
        // first curved tread. The inside edge of a running turn
        // otherwise clips across the opening between wood and stone.
        bed(11.921f,23.51f,-4.58f,5.104f,.068f,.863f,F::Copper);
        bed(17.774f,21.36f,5.104f,8.119f,.052f,.866f,F::Copper);
        bed(17.784f,21.36f,-8.119f,-4.58f,.052f,.866f,F::Copper);
        bed(-22.927f,-11.685f,-3,3,-fall,.866f,F::CastIron);
        bed(-4.263f,4.483f,-23.668f,-19.384f,.103f,.821f,F::Plaster);
        bed(-23.42f,-14.81f,-7.536f,7.536f,.076f,.861f,F::Copper);
        // A shorter climb follows the inclined penstock from the lower
        // valve room to the south entrance without a blind turn.
        V take=at(-11.685f,-fall,0),lip=at(.166f,.103f,-19.384f);
        b.sweep(take,take+dir(X)*7.994f+Y*3.833f,lip+dir(Z)*9.135f-Y*4.321f,
                lip,5.968f,.712f,Laundry|Shelter|Shop,0,b.broad()?12:28);
        auto& ramp=b.ch.roads.back();
        for(int side:{-1,1}){
            V prev{};
            for(int j=0;j<int(ramp.points.size());j+=2){
                auto& node=ramp.points[j];
                V pipe=node.point(1.643f*side,-1.741f);
                if(j)b.tube(prev,pipe,.938f,Kind::Pipe,Reverse|Branch);
                prev=pipe;
                if(close()&&j%6==2&&j>3&&j<24){
                    V curb=node.point(side*2.814f,0);
                    V tip=ramp.points[j+2].point(side*2.814f,0);
                    b.railing(curb,tip,.853f);
                }
            }
        }
        for(float k:{-1.f,1.f}){
            float high=k>0?.068f:-fall;
            float low=k>0?-fall:sump+.049f;
            Road loop;
            loop.half=2.366f;loop.thick=.751f;loop.marks=Laundry|Shelter|Intake;
            int n=b.broad()?12:36;
            for(int j=0;j<=n;j++){
                float t=float(j)/n,u=k>0?pi*t:pi*(1+t);
                float rate=std::clamp(4*t,0.f,1.f)*std::clamp(4-4*t,0.f,1.f);
                float run=t<.25f?2*t*t:t>.75f?.75f-2*sq(1-t):t-.125f;
                V point=at(0,lerp(high,low,run/.75f),3*k)+drum(u)*radius;
                V slope=drum(u+pi*.5f)*(pi*radius)+Y*((low-high)*rate/.75f);
                loop.points.push_back({point,Basis::along(slope)});
                if(!b.broad()&&j&&j<n&&j%3==0){
                    auto& c=loop.points.back();
                    V inner=c.point(-2.137f,-1.37f),outer=c.point(2.134f,-1.37f);
                    V socket=lane.p+drum(u)*22.811f;
                    V shoe=socket+Y*(point.y-grade-2.112f);
                    b.tube(socket-Y*1.117f,socket+Y*sump,.334f,Kind::Pipe);
                    truss(inner,outer,.426f,.531f,F::Zinc);
                    truss(outer,shoe,.421f,.598f,F::CastIron);
                    b.tube(c.point(-2.04f,-.608f),inner,.168f,Kind::Pipe);
                    b.tube(c.point(2.04f,-.608f),outer,.168f,Kind::Pipe);
                }
            }
            loop.finish();
            b.ch.roads.push_back(std::move(loop));
            // Hopper and balancing cylinders at the rim.
            V tank=at(k*6.826f,0,k*25.31f);
            float h=lots.range(9.822f,20.731f);
            b.tube(tank,tank+Y*h,2.954f,Kind::Tank,Reverse);
            V conduit=tank+dir(X)*k*3.646f;
            b.conduit({tank+Y*(h-.923f),conduit+Y*(h-.923f),conduit-dir(Z)*k*1.174f+Y*(sump+1.023f),conduit-dir(Z)*k*4.71f+Y*(sump+1.023f),conduit-dir(Z)*k*4.71f+Y*sump},.428f);
            V foot=at(0,sump,k*6.917f);
            b.tube(foot,foot+Y*.321f,5.996f,Kind::Pipe,Branch);
            b.tube(foot+Y*.319f,foot+Y*.427f,5.608f,Kind::Channel);
            b.tube(foot+Y*.404f,foot+Y*3.37f,1.457f,Kind::Tank);
            for(int j=0;j<6;j++){
                V jet=foot+drum(pi*j/3.f)*1.717f;
                b.tube(jet+Y*.391f,jet+Y*2.188f,.471f,Kind::Channel,Steam);
            }
        }
        // A crosshead between the tanks feeds the street-level race. It
        // passes above the descending road and leaves the lower landing clear.
        V start=at(-14.81f,.076f,-.053f),end=at(11.921f,.068f,-.053f);
        b.sweep(start,at(-9.711f,2.294f,-.053f),at(7.617f,2.054f,-.053f),end,
                5.931f,.663f,Laundry|Shelter|Drum,0,b.broad()?10:22);
        auto& crossing=b.ch.roads.back();
        for(int k:{-1,1}){
            V prior{};
            for(int j=0;j<int(crossing.points.size());j+=2){
                auto& s=crossing.points[j];
                float t=float(j)/(crossing.points.size()-1);
                V low=s.point(2.869f*k,-.97f);
                V arch=low+Y*(7.65f*sinf(pi*t)-.411f);
                if(j)b.tube(prior,arch,.223f,Kind::Pipe);
                if(close()&&t>.045f&&t<.951f)b.tube(low,arch,.051f,Kind::Pipe,Steam);
                prior=arch;
            }
        }
        // The pressure relief vent beside the foot of the ramp lets a
        // runner regain the street without having to retrace the descent.
        b.blower(at(8.413f,sump+.213f,5.772f),3.573f,3.621f-sump,.637f);
    }
    // Receiving yard for the morning edition. The presses and drying
    // racks occupy different sides of an open street under north lights.
    void roller(V base,Basis f,float height){
        constexpr float roll=.916f,axle=3.067f,lower=1.614f;
        b.clad(base,{7.44f,.526f,3.113f},F::CastIron,f);
        b.clad(base+Y*lower,{axle*1.631f,height-lower,2.f*roll},F::Onyx,f);
        for(float h:{lower,height}){
            V a=base+Y*h;
            b.tube(a-f.x*axle,a+f.x*axle,roll,Kind::Tank,Branch);
            b.tube(a-f.x*4.048f,a+f.x*4.048f,.293f,Kind::Pipe,Steam|Branch);
        }
        for(float k:{-1.f,1.f}){
            V q=base+f.x*(k*3.452f);
            b.clad(q+Y*.526f,{.709f,height+.236f,1.21f},F::Tile,f);
            b.clad(q+Y*(height+.762f),{.994f,.317f,2.116f},F::Straw,f);
            if(close()){
                b.clad(q+Y*(lower-.622f),{.793f,1.251f,1.721f},F::Basalt,f);
                b.clad(q+Y*(height-.622f),{.793f,1.251f,1.748f},F::Basalt,f);
                b.tube(q+Y*lower+f.z*.999f,q+Y*height+f.z*.999f,.184f,Kind::Pipe,Steam);
            }
        }
        if(close()){
            b.prop(Monument::Letterpress,base,f,height,{axle,lower,roll});
            V table=base+f.z*2.087f;
            b.clad(table,{6.749f,.936f,1.067f},F::Wood,f);
            b.clad(table+Y*.936f,{6.782f,.119f,1.149f},F::Warm,f);
            for(int j:{-2,-1,0,1,2}){
                V pile=table+f.x*(j*1.281f)+Y*1.055f;
                for(int k=0;k<3+imod(tint+j,5);k++)
                    b.clad(pile+Y*(k*.064f),{.799f,.064f,.624f},k%3?F::Plaster:F::Shale,
                           f.turn(Y,.07f*sinf(k*2.6f+j)));
            }
        }
    }
    V car{};
    float travel=0;
    void gazette(){
        b.ch.name="Paper Arcade";
        street(F::Plaster);
        float dock=lots.range(5.617f,6.236f);
        float roof=dock+lots.range(5.782f,6.395f);
        float top=roof+lots.range(15.134f,26.418f);
        b.ch.hub=at(-2.974f,dock,11.921f);
        b.ch.halls.push_back({at(0,roof*.49f,-6.7f),abs3(dir({19.3f,roof*.54f,14.613f})),
                               {.798f,.607f,.485f},.744f});
        // A freight cage runs between the dispatch room and the upper
        // bridge. Do not close the gap with the canopy when far away.
        car=at(-11.43f,dock,11.962f);
        travel=top-dock;
        bed(-9.482f,23.033f,8.927f,15.18f,dock,.807f,F::Fired);
        flight(at(1.187f,0,26.852f),at(1.187f,dock,15.18f),5.622f,dir(-X));
        flight(at(7.982f,dock,11.921f),at(20.316f,roof,11.921f),5.165f,dir(Z));
        bed(20.316f,26.847f,7.611f,15.683f,roof,.921f,F::Terrazzo);
        bed(21.847f,26.847f,-19.677f,7.611f,roof,.921f,F::Terrazzo);
        bed(-9.482f,23.146f,8.927f,15.18f,top,.844f,F::Glazed);
        for(float k:{-1.f,1.f}){
            for(float x:{-7.671f,6.514f,21.418f}){
                V base=at(x,0,11.973f+2.642f*k);
                b.clad(base,{1.091f,dock-.807f,.832f},F::CastIron,lane.b);
                if(x<10)continue;
                b.clad(base+Y*dock,{.829f,top-dock-.844f,.773f},F::CastIron,lane.b);
                truss(base+Y*(top-8.111f),base+Y*(top-1.172f)-dir(X)*6.41f,.688f,.693f,F::Zinc);
            }
            V a=at(-9.359f,top,11.983f+2.882f*k),q=at(22.949f,top,11.983f+2.882f*k);
            V low=lerp(a,q,.53f)-Y*4.285f;
            truss(a-Y*.951f,low,.613f,.55f,F::Copper);
            truss(q-Y*.951f,low,.613f,.55f,F::Copper);
            for(int j=1;j<8;j++){
                float f=j*.125f;
                V from=lerp(a,q,f)-Y*.486f;
                V under=f<.53f?lerp(a-Y*.951f,low,f/.53f):lerp(low,q-Y*.951f,(f-.53f)/.47f);
                b.tube(from,under,.121f,Kind::Pipe);
            }
            if(close()){
                b.railing(a,lerp(a,q,.37f),.998f);
                b.railing(lerp(a,q,.683f),lerp(a,q,.834f),.998f);
            }
        }
        if(close()){
            V sign=at(-3.241f,dock+3.962f,14.881f);
            for(float k:{-1.f,1.f})post(-3.241f+k*4.136f,dock,14.662f,4.788f,.211f,F::Zinc);
            b.clad(sign-Y*.969f,{8.667f,1.96f,.387f},F::Onyx,lane.b);
            b.prop(Monument::Gazette,sign+dir(Z)*.163f,lane.b,1.893f,{8.317f,0,0});
            hedge(at(6.056f,dock,14.679f),Z,4.459f,4.307f);
        }
        // Some editions run off the shallow press. The rest dry below
        // the taller north lights. Rollers and tables take the runner's weight.
        for(float k:{-1.f,1.f}){
            roller(at(8.211f*k,0,-14.282f),look(Z),lots.range(7.811f,9.832f));
            V root=at(k*8.562f,0,2.331f);
            if(k>0)roller(root,look(-Z),8.678f);
            else{
                b.clad(root,{9.24f,4.325f,1.431f},F::CastIron,lane.b);
                if(close())for(int j=-1;j<=1;j++){
                    V q=root+dir(X)*(j*3.072f)-dir(Z)*.723f;
                    b.prop(Monument::TypeCase,q,look(-Z),3.994f,{2.964f,0,0});
                }
            }
        }
        float start=-19.662f,end=6.691f;
        int teeth=lots.integer(3,5);
        for(int i=0;i<teeth;i++){
            float z=lerp(start,end,float(i)/teeth),next=lerp(start,end,float(i+1)/teeth);
            float high=roof+lots.range(1.58f,2.014f);
            V a=at(0,roof-.215f,z),q=at(0,high-.215f,next-.424f),d=at(0,roof-.215f,next);
            truss(a,q,28.953f,.426f,i%2?F::Zinc:F::Shale);
            truss(q,d,28.913f,.293f,F::Opal);
            truss(a-dir(X)*14.717f-Y*.393f,a+dir(X)*14.717f-Y*.393f,.463f,.724f,F::Copper);
            for(float k:{-1.f,1.f}){
                post(k*13.816f,0,z,roof-.772f,.596f,F::Copper);
                if(!close())continue;
                V corner=at(k*13.816f,roof-.764f,z);
                truss(corner-Y*4.155f,corner-dir(X*k)*3.835f,.389f,.616f,F::Wood);
                truss(a+dir(X*k)*8.135f-Y*.44f,q+dir(X*k)*8.135f-Y*.44f,.281f,.341f,F::CastIron);
            }
        }
        // A narrow office on each side, with a cut-through at rooftop
        // level. The west walk climbs straight from the next block.
        for(float k:{-1.f,1.f}){
            float x=k*18.152f;
            bed(k*14.468f,k*21.847f,start,7.611f,roof,roof,F::Tile);
            for(int j=0;j<3;j++){
                float z=start+4.592f+j*8.973f;
                if(close()){
                    V front=at(14.468f*k,0,z),back=at(21.847f*k,0,z);
                    counter(front,-k*X,7.79f,4.832f,imod(2*j+int(k)+6,16),tint+j);
                    b.prop(Monument::Shutter,back,look(k*X),4.071f,{7.773f,0,0});
                    b.prop(Monument::Shutter,front+Y*5.068f,look(-k*X),roof-5.416f,{7.813f,0,0});
                    b.prop(Monument::Shutter,back+Y*4.092f,look(k*X),roof-4.631f,{8.272f,0,0});
                }
            }
            V face=dir(Z*k);
            int count=lots.integer(5,9);
            house(at(x,roof,-6.953f),-face,7.026f,12.156f,count,4.533f,tint+int(k),
                  k>0?15:6);
            if(close()){
                V tip=at(k*15.248f,roof,4.726f);
                hedge(tip,-k*X,2.668f,3.841f);
            }
        }
        bed(-26.938f,-21.847f,-4.741f,7.611f,roof,.83f,F::Fired);
        flight(at(-24.393f,0,-26.713f),at(-24.393f,roof,-4.741f),4.592f,dir(-X));
        for(float k:{-1.f,1.f}){
            float x=k*25.912f;
            for(float z:{-3.106f,5.546f})post(x,0,z,roof-.823f,.628f,F::Zinc);
            orchard(k*18.761f,0,22.117f,lots.range(8.423f,13.581f),k>0);
        }
        // The raised copy room terminates the suspension bridge.
        bed(-23.966f,-14.153f,8.263f,16.641f,top,top,F::Fired);
        house(at(-19.022f,top,8.563f),dir(-Z),9.489f,7.887f,3,4.746f,
              imod(tint+3,12),6);
        front(at(-23.966f,0,12.452f),look(-X),8.37f,top,6,tint+5,false);
        front(at(-19.081f,0,8.263f),look(-Z),9.661f,top,6,tint+1,false);
        front(at(-14.153f,0,12.452f),look(X),8.37f,top,6,tint+2,false);
        if(close()){
            for(int j=0;j<5;j++){
                float h=top*.193f;
                b.prop(Monument::Shutter,at(-19.081f,.384f+j*h,16.641f),lane.b,h-.276f,{8.621f,0,0});
            }
        }
    }
    enum Trade {Steps,Planting,Water,News,Other};
    static Trade trade(Cell id,u64 seed){
        // Keep noisy trades across the alley from the lower courtyards,
        // with independent uses and orientations within each family.
        bool water=hashCell(id,seed+107)&1;
        if(imod(id.x+id.z,2))return water?Planting:News;
        return water?Water:Steps;
    }
    void make(){
        switch(trade(b.ch.id,b.seed)){
            case Steps:stepside();break;
            case Planting:glasshouse();break;
            case Water:settling();break;
            case News:gazette();break;
            case Other:break;
        }
    }
};
} // namespace gs
