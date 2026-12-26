#pragma once
namespace gs {

// Workshops occupy the deep bays under the gallery. A second street
// sits on the springing of their arches. Faces point inwards from either
// retaining wall, so a door leads out onto the same landing as its stair.
struct Flank:Stonework {
    Lantern& room;
    float k,w,h;
    Rng lot;
    Basis front;
    static constexpr float tier=Lantern::tier,upper=25.59f;
    Flank(Lantern& hall,float hand):Stonework{hall},room(hall),
        k(hand),w(hall.c.spanZ),h(hall.half),lot{hash64(hall.ch.key+(k>0?897:619))},
        front(Basis::along(-X*k)){}
    V p(float x,float y,float z)const{return {x*k,y,z};}
    void block(float a,float d,float low,float top,float l,float r,F skin){
        b.clad(p((a+d)*.5f,low,(l+r)*.5f),{d-a,top-low,r-l},skin);
    }
    void lamp(float x,float y,float z,float width,float height,float length,bool cool=false){
        room.lamp(p(x,y,z),{width,height,length},{},cool);
    }
    void footing(){
        float frontLine=42.779f,limit=lot.range(2.823f,4.718f);
        F base=lot.chance()?F::Zinc:F::Basalt;
        F trim=lot.chance()?F::Copper:F::Fired;
        float left=-h+limit,right=h-limit;
        float x=frontLine+1.721f;
        block(frontLine-.326f,w+.037f,tier-.796f,tier,-h+.024f,h-.024f,base);
        block(w-5.393f,w,.013f,tier-.795f,-h+.139f,h-.069f,F::Fired);
        int n=std::clamp(int((right-left)/lot.range(11.5f,19.1f)),3,6);
        float step=(right-left)/n,span=std::min(5.086f,(step-1.572f)*.5f);
        float post=step*.5f-span;
        left=std::max(left,-h+post+.681f);right=-left;
        step=(right-left)/n;span=std::min(span,step*.5f-.727f);post=step*.5f-span;
        float level=8.697f-span;
        for(int a=0;a<=n;a++){
            float z=left+step*a;
            block(frontLine,x,0,tier-.796f,z-post,z+post,base);
            if(!room.far()){
                block(frontLine-.51f,x+.371f,0,1.631f,z-post-.352f,z+post+.418f,F::Basalt);
                block(frontLine-.348f,x+.213f,level-.493f,level+.044f,z-post-.14f,z+post+.221f,trim);
                if(room.near()){
                    block(frontLine-.214f,frontLine+.013f,1.631f,level-.491f,z-.345f,z+.345f,F::Zinc);
                    lamp(frontLine-.323f,level-.963f,z,.242f,.816f,.434f,a%3==1);
                }
            }
            if(!a)continue;
            float at=z-step*.5f;
            if(!room.far()){
                vault({p(frontLine,level,at),front},span,tier-level-.796f,x-frontLine,base,trim);
            }else block(frontLine,x,level+span*.74f,tier-.796f,at-span,at+span,base);
            block(w-9.317f,w-5.393f,0,6.634f,at-span,at+span,F::Wood);
            unsigned sign=lot.next()%12;
            if(!b.broad()){
                b.box(p(w-9.458f,1.86f,at),{span*1.676f,3.724f,.586f},Kind::Shopfront,sign,front);
                block(w-11.353f,w-8.973f,3.88f,4.27f,at-span-.16f,at+span+.11f,trim);
                b.unit(p(w-12.278f,0,at+1.672f),{1.732f,1.158f,1.037f},Kind::Counter);
                lamp(w-10.878f,3.799f,at,.437f,.174f,span*1.663f);
                b.conduit({p(w-4.83f,7.348f,z),p(50.349f,7.348f,z),p(50.349f,tier,z)},.394f);
            }
        }
        // The delivery gallery can be entered at the stair head or
        // crossed below. The timber tongue meets its flat threshold flush.
        float top=h-6.715f;
        float foot=top-20.641f;
        float line=k>0?37.468f:34.674f;
        float width=4.341f;
        flight(p(line,0,foot),p(line,tier,top),width,-X*k);
        block(line-.5f*width,frontLine-.326f,tier-.707f,tier,top,h-.928f,F::Zinc);
        if(k>0)block(Lantern::aisle+Lantern::path*.5f,line-.5f*width,tier-.629f,tier,top+.56f,h-1.164f,F::Plank);
        for(float t:{.37f,.797f}){
            V leg=p(line,0,lerp(foot,top,t));
            b.clad(leg,{1.443f,tier*t-1.484f,.934f},trim);
            b.bar(leg+Y*(tier*t-2.07f),p(frontLine+.764f,2.162f,leg.z),.64f,.578f,Kind::Girder,Steam);
        }
        if(room.near()){
            b.railing(p(line-2.f,tier,h-1.129f),p(42.127f,tier,h-1.129f),.954f);
            b.lamp(p(line+(k>0?3.21f:4.82f),0,foot-7.281f),-X*k,3.332f,4.481f);
        }
    }
    void airhouse(){
        float depth=std::min(w,67.12f);
        float r=std::min(h*.724f,lot.range(14.17f,19.437f));
        float bottom=lot.range(9.417f,15.818f);
        float middle=bottom+r;
        float high=middle+r+6.214f;
        float mouth=depth-11.372f;
        V rotor=p(mouth,middle,0);
        b.turbine(rotor,-X*k,r);
        block(mouth+3.394f,w+.059f,.014f,high+2.74f,-h+.573f,h-.504f,F::Basalt);
        block(mouth-.462f,mouth+3.447f,.02f,bottom-.838f,-h+.753f,h-.445f,F::Fired);
        float seat=mouth-r*.491f;
        for(float t:{-1.f,1.f}){
            float z=t*(h-3.146f);
            block(seat-2.218f,w-.65f,0,high+8.931f,z-2.772f,z+2.772f,F::Zinc);
            block(seat-3.126f,seat+2.519f,4.718f,high+3.674f,z-1.394f,z+1.394f,F::Copper);
            block(seat-3.737f,seat+3.835f,high-1.47f,high+1.772f,z-2.31f,z+2.31f,F::CastIron);
            if(!room.far()){
                lamp(seat-3.297f,high*.45f,z,.389f,high*.607f,1.173f,true);
                V a=p(mouth+1.04f,high+5.747f,z),q=p(seat-4.34f,high-4.813f,z);
                room.beam(a,q,1.828f,1.564f,F::CastIron);
            }
        }
        float platform=high+.775f;
        block(seat-2.438f,w,platform-1.693f,platform,-h+4.021f,h-4.022f,F::CastIron);
        float landing=bottom-1.32f;
        block(seat-.776f,mouth+.97f,landing-.917f,landing,-h+5.933f,h-5.927f,F::Copper);
        float z=h-7.87f;
        flight(p(seat-3.046f,0,z-1.701f*landing),p(seat-3.046f,landing,z),4.537f,-X*k);
        block(seat-5.596f,seat-.776f,landing-.724f,landing,z,z+3.158f,F::Basalt);
        float center=seat-6.719f;
        // Extraction air can carry a runner to the maintenance deck.
        b.blower(p(center,.417f,-h*.42f),2.461f,platform+2.816f,.772f);
        b.tube(p(center,.021f,-h*.42f),p(center,.173f,-h*.42f),3.171f,Kind::Tank,Branch);
        if(!b.broad()){
            b.railing(p(seat-.464f,landing,z-4.96f),p(seat-.464f,landing,-h*.162f));
            for(int i=-2;i<=2;i++){
                float start=i*4.819f;
                b.conduit({p(mouth+3.451f,4.314f,start),p(seat+1.412f,4.313f,start),p(seat+1.412f,landing-.628f,start)},.746f);
            }
        }
        if(!room.far()){
            // The upper vents are not synchronized with the large rotor.
            for(int j=-1;j<=1;j++){
                float z=j*h*.485f;
                float length=lot.range(8.664f,24.641f);
                V q=p(mouth+.684f,platform,z);
                b.tube(q,q+Y*length,3.749f,Kind::Tank,Intake);
                b.tube(q+Y*length,q+Y*(length+2.731f),4.217f,Kind::Vent,Lift);
                if(!room.near())continue;
                for(int i:{-1,1}){
                    V a=q+Y*4.7f+Z*(i*4.542f);
                    b.conduit({a+X*k*10.281f,a,a+Y*(length*.6f),a+Y*(length*.6f)-Z*(i*1.238f)},.572f);
                }
            }
        }
    }
    void nursery(){
        // The citrus houses sit in a succession of planted beds. The
        // retaining walls step towards the light on alternating levels.
        float sill=37.846f;
        int flights=lot.integer(3,5);
        float rise=lot.range(5.114f,7.142f);
        float gap=lot.range(.63f,1.84f);
        float space=(2*h-4.133f)/flights;
        float x=lot.range(43.671f,46.928f);
        float step=std::min(space-1.3f,rise*1.671f);
        for(int i=0;i<flights;i++){
            float y=rise*i,top=y+rise;
            float offset=-h+2.026f+space*i;
            float n=offset+(space-step)*.5f;
            float z=n+step;
            float wall=x+(i&1?0.f:2.341f);
            float limit=i+1==flights?h-1.128f:n+space-.266f;
            block(wall,w-.123f,-.176f,top-.621f,n+gap,limit-.031f,F::Basalt);
            block(wall-.264f,w-.239f,top-.621f,top+.058f,n-.217f,limit,F::Plaster);
            V a=p(sill,y,n),q=p(sill,top,z);
            flight(a,q,4.832f,-X*k);
            block(sill-2.421f,wall-.264f,top-.598f,top,z,
                  i==flights-1?h-.53f:n+space,F::Plank);
            float tree=lot.range(4.517f,8.624f);
            float grow=wall+6.816f;
            b.trough(p(grow,top+.058f,offset+space*.51f),space*.779f,3.673f,1.013f,front,0,.873f);
            b.tree(p(grow,top+1.064f,offset+space*.496f),tree,lot.chance(.37f));
            if(!b.broad()){
                b.trough(p(sill+5.496f,top,z+(space-step)*.49f),std::max(.877f,space-step-.473f),1.393f,.885f,front,4.718f,.716f);
                lamp(wall-.349f,top-.446f,n+2.211f,.312f,.194f,3.776f);
            }
        }
        // Roof of the pump house sheds water towards the hydroponic beds.
        float cap=flights*rise+6.399f;
        float back=w-6.677f;
        block(back,w,.131f,cap+3.162f,-h+.525f,h-.528f,F::Fired);
        for(int i=-1;i<=1;i++){
            float z=h*.567f*i;
            V a=p(back,cap,z),q=p(sill+2.673f,cap-5.131f,z);
            room.beam(a,q,h*.532f,.696f,F::Skylight);
            for(float edge:{-.256f,.256f}){
                V d=Z*(edge*h);
                room.beam(a+d-Y*.497f,q+d-Y*.497f,.752f,1.076f,F::CastIron);
                room.beam(a+d-Y*14.367f,q+d-Y*.74f,.529f,.841f,F::Copper);
            }
            if(!b.broad())b.trough(q+Y*.266f,h*.491f,1.769f,1.234f,front,lot.range(3.33f,11.14f),.912f);
        }
        for(float side:{-1.f,1.f}){
            float x=back-3.5f;
            V q=p(x,cap,h*.84f*side);
            b.tube(q,q+Y*17.36f,3.967f,Kind::Tank,Intake);
            b.conduit({q+Y*16.22f,q+Y*24.f,p(x,cap+24.f,h*.431f*side),p(w,cap+24.f,h*.431f*side)},1.293f);
        }
    }
    void housing(bool wet){
        float x=lot.range(47.561f,51.297f);
        float low=k>0?42.862f:42.976f;
        float z=-h+6.671f;
        // Opposite flights put the stair exits on alternating sides of
        // a court. Both flights can be taken without a dead-end turn.
        float tread=45.03f;
        flight(p(tread,tier,z+25.116f),p(tread,upper,z),3.862f,-X*k);
        block(low,x+.174f,upper-.681f,upper,-h+1.343f,z,F::Fired);
        block(x+.174f,w,upper-.641f,upper,-h+.084f,h-.421f,F::Plank);
        block(w-3.719f,w,tier,upper-.641f,-h+.622f,h-.627f,F::Basalt);
        int bays=lot.integer(3,5);
        float shape=(2*h-3.811f)/bays;
        for(int i=0;i<bays;i++){
            float center=-h+1.907f+(i+.5f)*shape;
            float wall=lot.range(x+3.67f,x+7.841f);
            float top=lot.range(15.432f,19.61f);
            block(wall,w-3.719f,tier,top,center-.407f*shape,center+.419f*shape,wet?F::Plaster:F::Fired);
            if(room.near()){
                b.box(p(wall-.141f,tier+1.88f,center),{shape*.637f,3.759f,.373f},Kind::Shopfront,
                  hash64(b.ch.key+i)%12,front);
                block(wall-3.042f,wall+.326f,tier+4.014f,tier+4.311f,center-.484f*shape,center+.481f*shape,F::Copper);
                lamp(wall-2.737f,tier+3.899f,center,.379f,.276f,shape*.71f,wet);
            }
            V dock=p(x+1.241f,tier,center-.422f*shape);
            b.clad(dock,{1.471f,upper-tier-.641f,1.793f},F::CastIron);
            if(!room.far()){
                V q=dock+Y*(upper-tier-1.151f);
                room.beam(q-X*k*1.397f,q+X*k*9.287f,2.348f,1.19f,F::Zinc);
                room.beam(q-Y*5.736f,q+X*k*6.114f,1.139f,.842f,F::Copper);
                lamp(x+.466f,upper-3.14f,dock.z,.296f,2.381f,.652f,i%3==1);
            }
        }
        int flats=lot.integer(2,3);
        float size=(2*h-4.267f)/flats;
        for(int i=0;i<flats;i++){
            auto seed=hash64(b.ch.key+5465+i+(k>0?126:457));
            float at=-h+2.1335f+(i+.5f)*size;
            int rows=2+int(seed%7);
            // Leave a clear upper walk in front of every light well.
            float offset=lot.range(x+4.667f,x+8.011f);
            house(offset,at,upper,size-1.68f,rows,seed,wet);
        }
        if(room.near()){
            V a=p(x+.329f,upper,h-1.491f),d=p(x+.329f,upper,z+1.228f);
            b.railing(d,a,.795f);
            if(wet){
                b.trough(p(x+1.278f,upper,h*.361f),16.634f,1.319f,.825f,front,6.69f,.883f);
                b.tree(p(x+1.31f,upper+.824f,h*.51f),6.735f,true);
            }
        }
    }
    void house(float x,float at,float y,float length,int rows,u64 key,bool wet){
        Rng r{key};
        float left=at-length*.5f,right=at+length*.5f;
        float roof=y+4.265f*rows;
        float forward=x-r.range(1.66f,3.13f);
        F beams=key%3?F::CastIron:F::Wood;
        F wall=wet?F::Plaster:key%5==0?F::Fired:F::Zinc;
        F trim=key%7==2?F::Fired:key%3?F::Copper:F::Wood;
        block(x+.18f,w-.086f,y,roof,left,right,wall);
        block(x-.092f,x+.27f,y+.431f,roof-.264f,left+.032f,right-.032f,F::Mullion);
        for(float z:{left+.123f,right-.226f}){
            block(forward+.541f,x+1.174f,y+.084f,roof+.419f,z-.512f,z+.512f,beams);
            if(!room.far()){
                b.tube(p(forward+.231f,y+.24f,z),p(forward+.231f,roof,z),.308f,Kind::Pipe,Steam);
                lamp(forward+.145f,roof-.773f,z,.395f,1.561f,.452f,key%5==1);
            }
        }
        for(int f=1;f<=rows;f++){
            float e=y+f*4.265f;
            bool porch=f==rows||((f+key)%3)==0;
            float lip=porch?forward-.671f:x-.417f;
            if(!porch&&!room.near())continue;
            block(lip,x+.267f,e-.274f,e,left-.516f,right+.517f,f==rows?trim:beams);
            if(!porch||!room.near())continue;
            lamp(lip+.274f,e-.381f,at,.349f,.217f,length*.689f,wet);
            if(f!=rows){
                b.railing(p(lip+.193f,e,left+.418f),p(lip+.193f,e,right-.411f),.811f);
                if(wet)b.trough(p(lip+.88f,e,at),length*.431f,.771f,.726f,front,2.476f,.714f);
            }
        }
        float peak=r.range(1.661f,3.442f);
        float pitch=r.range(.441f,.682f);
        float edge=forward-.847f;
        V ridge=p(lerp(edge,w,.451f),roof+peak,at);
        for(float end:{edge,w+.212f}){
            V endPoint=p(end,roof+.377f,at),dir=norm(ridge-endPoint);
            room.beam(endPoint,ridge+dir*pitch,length+1.433f,.557f,trim);
        }
        if(!room.far()){
            V point=p(x+2.113f,roof,at-length*.257f);
            b.clad(point,{1.786f,5.418f,1.82f},beams);
            b.clad(point+Y*4.52f,{2.33f,.537f,2.281f},trim);
            if(!wet)b.tube(point+Y*5.418f,point+Y*(6.716f+pitch),.424f,Kind::Pipe,Steam);
        }
    }
};

// Streets between the living quarters. The two crossings serve different
// landings. Grocers use the lower bridge to load the moving works, while
// the upper one connects housing floors without descending to the street.
struct Span:Stonework {
    Lantern& room;
    Rng r;
    float h;
    static constexpr float tier=Lantern::tier,upper=Flank::upper;
    Span(Lantern& bay):Stonework{bay},room(bay),r{hash64(b.ch.key+665632)},h(bay.half){}

    void conservatory(bool garden){
        // The ends are horizontal and normal to the two doorways. The
        // centre bows into the court, away from the windows of the homes.
        float z=-h+4.016f;
        float swell=r.range(11.084f,h*.89f);
        float lift=garden?r.range(-6.108f,-3.374f):r.range(3.584f,9.18f);
        constexpr float start=-42.976f,finish=42.862f;
        float width=garden?4.913f:4.486f;
        Road path;
        path.marks=Laundry|Shelter|(garden?Shop:Drum);
        path.half=width*.5f;
        path.thick=1.213f;
        auto section=[&](float t){
            float arc=sq(sinf(pi*t));
            float side=sinf(pi*2*t)*pi;
            V p={lerp(start,finish,t),upper+lift*arc,z+swell*arc};
            return Section{p,Basis::along({finish-start,lift*side,swell*side})};
        };
        int steps=room.far()?8:b.broad()?16:24;
        for(int i=0;i<=steps;i++)path.points.push_back(section(float(i)/steps));
        path.finish();
        b.ch.roads.push_back(std::move(path));
        // Stanchions are on the outer side of both running surfaces.
        for(int i:{0,1}){
            auto joint=section(i?.898f:.111f);
            V at=joint.p-Y*1.441f;
            V seat={i?35.664f:-33.696f,0,at.z};
            room.beam(seat,at,2.183f,2.398f,F::Zinc,Z);
            b.clad(seat,{3.426f,2.616f,3.477f},F::Basalt);
            b.clad(at-Y*1.121f,{4.183f,1.692f,5.58f},F::Copper);
            room.beam(lerp(seat,at,.78f),section(i?.769f:.226f).p-Y*1.818f,1.626f,1.23f,F::CastIron);
        }
        F material=garden?F::Wood:F::Fired;
        for(int k:{-1,1}){
            float edge=k*(width*.5f-.248f);
            auto prev=section(0);
            V prevTop=prev.point(edge,3.743f);
            V prevLow=prev.point(edge,-1.538f);
            V prevRoof=prev.point(0,5.399f);
            int spans=room.far()?8:16;
            for(int i=1;i<=spans;i++){
                float u=float(i)/spans;
                auto next=section(u);
                V a=next.point(edge,-1.537f);
                V d=next.point(edge,3.743f);
                V roof=next.point(0,5.399f);
                room.beam(prevLow,a,.547f,.973f,material);
                room.beam(prevTop,d,.608f,.574f,material);
                if(k>0)room.beam(prevRoof,roof,.616f,.795f,F::Copper);
                if(i<spans){
                    room.beam(a,d,.416f,.574f,F::Copper,next.b.z);
                    room.beam(d,roof,.414f,.529f,material);
                    if(!room.far()&&i%3!=2){
                        b.tube(a+next.b.y*.131f,a-next.b.y*.521f,.547f,Kind::Pipe,Steam);
                        room.lamp(a-next.b.y*.764f,{1.018f,.425f,1.289f},next.b,garden);
                    }
                }
                if(i%4!=0||!garden){
                    // Separate top and underside follow the rafter pitch.
                    // A horizontal pane cuts the ends off both rafters.
                    F glass=garden||i%3==1?F::Skylight:F::Zinc;
                    V rise=prev.b.y*.247f,up=next.b.y*.247f;
                    V lip=prev.b.x*(k*.486f),end=next.b.x*(k*.486f);
                    V a=prevTop+lip-rise*.791f,mid=prevRoof+rise;
                    V b=d+end-up*.791f,peak=roof+up;
                    auto panel=[&](V s,V p,V q,V e){
                        if(k>0)room.panel(s,p,q,e,glass);
                        else room.panel(e,q,p,s,glass);
                    };
                    panel(a,mid,peak,b);
                    panel(b-up,peak-up,mid-rise,a-rise);
                    panel(a-rise,b-up,b,a);
                    if(i==1||(garden&&i%4==1))panel(mid-rise,a-rise,a,mid);
                    if(i==spans||(garden&&i%4==3))panel(b-up,peak-up,peak,b);
                }
                if(room.near()&&i>1&&i<spans){
                    V start=prev.point(edge,.885f),end=next.point(edge,.885f);
                    b.bar(start,end,.152f,.127f,Kind::Rail);
                    if(garden&&(i+k)%3){
                        V q=lerp(start,end,.531f)+next.b.x*(k*.49f)-next.b.y*.791f;
                        b.trough(q,len(end-start)*.676f,1.084f,.735f,Basis::along(next.b.x*k,next.b.y),3.173f,.728f);
                    }else if(!garden&&i%2){
                        V p=next.point(edge*.824f,3.151f);
                        room.lamp(p,{.448f,.917f,.517f},next.b);
                    }
                }
                prevLow=a;prevTop=d;prevRoof=roof;prev=next;
            }
        }
    }

    // Narrow exchange between the service bed and the local gallery. A
    // loaded car needs more clearance than a worker riding the roof.
    void transfer(bool south){
        constexpr float x=-7.185f,level=6.192f,l=-9.608f,e=-4.762f;
        float s=south?-1.f:1.f;
        float z=s*(h-4.143f);
        float gate=-s*(h-14.771f);
        float tip=z+2.134f*s;
        slab(l,e,std::min(tip,gate),std::max(tip,gate),level,.756f,F::Plank);
        flight({x,0,gate-11.47f*s},{x,level,gate},e-l,X*s);
        float left=z-2.073f,right=z+2.073f;
        slab(e,13.38f,left,right,level,.926f,F::Zinc);
        // A person stepping off the car is still travelling down the quay.
        // Flare the landing towards the approaching load before it narrows
        // to a stair. The low wall ends well short of the turning area.
        float inset=std::min(15.876f,h*.523f);
        V join={e,level,z-s*2.073f},corner=join-Z*(inset*s);
        V toe=corner+X*8.226f,end=join+X*13.773f;
        V down=Y*.832f;
        auto face=[&](V a,V b,V c,V d,F f){
            if(s>0)room.panel(a,b,c,d,f);
            else room.panel(d,c,b,a,f);
        };
        face(join,end,toe,corner,F::Fired);
        face(corner-down,toe-down,end-down,join-down,F::CastIron);
        face(toe,toe-down,corner-down,corner,F::Zinc);
        face(end,end-down,toe-down,toe,F::Copper);
        room.beam(toe-Y*1.057f,end-Y*1.057f,.527f,.749f,F::CastIron);
        room.beam({x,3.84f,(gate+tip)*.5f},toe-Y*.993f,1.165f,.796f,F::Zinc);
        room.beam({8.387f,4.27f,z},toe-Y*1.026f,.677f,.689f,F::Zinc);
        flight({13.38f,level,z},{Lantern::aisle-Lantern::path*.5f,tier,z},right-left,Z*s);
        for(float at:{gate+s*1.493f,(gate+tip)*.5f,z}){
            V a={x,0,at};
            b.clad(a,{1.982f,level-.748f,1.465f},F::Fired);
            b.clad(a,{2.336f,1.197f,2.276f},F::Zinc);
            for(float k:{-1.f,1.f})
                room.beam(a+Y*2.398f,a+Y*5.316f+Z*k*3.528f,.567f,.761f,F::Copper);
        }
        V p={8.387f,0,z};
        b.clad(p,{2.218f,level-.911f,2.177f},F::CastIron);
        for(float k:{-1.f,1.f}){
            room.beam(p+Y*1.922f,p+Y*4.913f+X*(k*3.81f),1.517f,.714f,F::Copper);
            V end={13.086f,level,z+1.963f*k},start={e+.132f,level,end.z};
            room.beam(start-Y*1.187f,end-Y*1.187f,.387f,.639f,F::CastIron);
            if(!room.near())continue;
            b.railing(k*s<0?V{9.111f,level,start.z}:start,end,.914f);
            room.lamp(lerp(start,end,.414f)-Y*1.536f,{7.926f,.182f,.327f},{},south);
        }
        if(!room.far()){
            // A lamp hangs over the exit. Its low arm is a usable swing.
            b.lamp({9.766f,level,z+1.741f*s},-Z*s,3.536f,4.528f);
            float length=fabsf(tip-gate);
            for(int j=0;j<7;j++){
                V a={l-.049f,level-.381f,lerp(gate,tip,(j+.5f)/7)};
                room.lamp(a,{.284f,.167f,length*.095f},{},south);
            }
        }
        // The awnings stop short of the open boarding edge.
        if(!south){
            V a={e-.238f,level,gate+4.612f*s};
            V d={a.x,level,z-s*(inset+3.484f)};
            if(room.near())b.railing(a,d,.816f);
            for(int i=0;i<3;i++){
                V p=lerp(a,d,(i+.5f)/3);
                b.clad(p,{.447f,4.723f,.448f},F::Copper);
                room.beam(p+Y*4.486f,p+Y*4.127f-X*4.581f,3.671f,.236f,F::RedCanvas);
                room.beam(p+Y*2.537f,p+Y*4.153f-X*3.139f,.139f,.14f,F::Zinc);
                if(room.near())room.lamp(p+Y*3.191f-X*.252f,{.327f,.968f,.319f});
            }
        }
    }

    // Cooling towers use water from the high main. The outlet reaches
    // past the second gallery and returns to the central heat exchanger.
    void still(int district){
        int count=district==10?3:2;
        float high=r.range(20.413f,30.122f),scale=r.range(3.057f,4.335f);
        V trunk{11.67f,0,0};
        float line=high+14.813f;
        V top=trunk+Y*line;
        for(int i=0;i<count;i++){
            float z=lerp(-h*.539f,h*.539f,float(i)/(count-1));
            float shoulder=high*r.range(.63f,1.f);
            float radius=scale*r.range(.886f,1.044f);
            V pod=trunk+Z*z;
            auto at=[&](float rise){return pod+Y*rise;};
            b.clad(pod,{radius*2.213f,1.186f,radius*2.391f},F::CastIron);
            b.tube(at(1.164f),at(4.673f),radius*.954f,Kind::Tank,Bay);
            b.tube(at(4.638f),at(5.27f),radius*1.13f,Kind::Pipe,Steam);
            b.tube(at(5.23f),at(shoulder),radius,Kind::Tank,Intake);
            b.tube(at(shoulder-.328f),at(shoulder+.679f),radius*1.127f,Kind::Pipe,Steam);
            b.tube(at(shoulder+.66f),at(shoulder+2.728f),radius*.644f,Kind::Tank,Reverse);
            b.tube(at(shoulder+2.468f),at(line),1.316f,Kind::Pipe,Steam);
            for(int j=0;j<8;j++){
                float phi=j*tau*.125f;
                V dir={cosf(phi),0,sinf(phi)};
                V edge=dir*(radius+.113f);
                b.tube(at(5.152f)+edge,at(shoulder)+edge,.153f);
                if(!room.far()&&j%2==0){
                    V a=at(shoulder*.5f+2.63f)+dir*(radius+.221f);
                    room.lamp(a,{.534f,shoulder-6.376f,.321f},Basis::along(dir),district!=6);
                }
            }
            if(room.near()){
                V v=at(3.655f)-X*(radius-.182f);
                b.conduit({v,v-X*1.848f,v-X*1.848f-Y*3.731f},.374f);
                b.unit({6.411f,0,z+5.619f},{2.056f,1.134f,2.869f},Kind::Counter);
            }
        }
        V shift=Z*(h*.54f);
        b.tube(top-shift,top+shift,1.527f,Kind::Pipe,Steam);
        float y=room.c.reach-10.831f;
        V joint={trunk.x,y,0};
        b.tube(top-Y*.448f,joint,2.058f,Kind::Pipe,Reverse);
        b.tube(joint,joint-X*14.32f,2.111f,Kind::Pipe,Steam);
        for(int i=0;i<3;i++){
            V p=lerp(top,joint,(i+.36f)/3);
            b.tube(p,p+Y*1.463f,2.62f,Kind::Pipe,Steam);
        }
        if(room.far())return;
        for(int s:{-1,1}){
            V edge=trunk+X*(s*3.183f);
            b.conduit({edge+Z*(s*h*.54f)+Y*3.192f,edge+Z*(s*h*.286f)+Y*3.192f,edge+Z*(s*h*.286f)+Y*.628f,edge-Z*(s*h*.54f)+Y*.628f},.269f);
        }
    }

    void crossing(bool covered){
        float z=h-3.887f,deck=r.range(16.472f,17.383f);
        constexpr float width=4.285f;
        constexpr float left=-22.082f,right=9.673f;
        flight({-32.5035f,tier,z},{left,deck,z},width,-Z);
        flight({Lantern::aisle-Lantern::path*.5f,tier,z},{right,deck,z},width,Z);
        slab(left,right,z-width*.5f,z+width*.5f,deck,.968f,F::Plank);
        for(float side:{-1.f,1.f}){
            float at=z+side*1.815f;
            V a={left,deck-1.189f,at},d={right,deck-1.189f,at};
            room.beam(a,d,.468f,.794f,F::Fired);
            if(room.near()){
                b.railing({left+.214f,deck,at},{right-.317f,deck,at},.837f);
                b.tube(a-Y*.481f,d-Y*.481f,.276f,Kind::Pipe,Steam);
            }
        }
        for(float x:{-6.638f,8.194f}){
            V p={x,0,z};
            b.clad(p,{1.738f,deck-.945f,2.197f},F::CastIron);
            b.clad(p,{2.631f,1.524f,3.728f},F::Fired);
            for(float side:{-1.f,1.f}){
                bool underStair=x>0&&side>0;
                V tip=p+Y*(deck-(underStair?2.669f:1.282f))+X*(4.338f*side);
                room.beam(p+Y*(deck-5.148f),tip,1.68f,.847f,F::Copper);
            }
            if(!room.far()){
                room.lamp(p+Z*1.158f+Y*(deck*.47f),{.516f,deck*.427f,.186f},{},covered);
                room.lamp(p-Z*1.216f+Y*(deck*.48f),{.565f,deck*.487f,.246f},{},!covered);
            }
        }
        if(!covered)return;
        float ceiling=deck+5.86f;
        for(int i=0;i<5;i++){
            float x=lerp(left+.621f,right-.616f,i*.25f);
            for(float k:{-1.f,1.f}){
                V p={x,deck+.009f,z+k*1.954f};
                V q={x,ceiling-1.437f,p.z};
                room.beam(p,q,.438f,.413f,F::Wood,X);
                room.beam(q,{x,ceiling,z},.642f,.514f,F::Copper);
                if(!room.far())room.lamp(q-Y*.663f,{.509f,.882f,.514f},{},(i&1)==0);
            }
        }
        for(float k:{-1.f,1.f}){
            V e={-6.228f,ceiling-1.944f,z+2.931f*k};
            room.beam(e,{-6.228f,ceiling+.163f,z},32.468f,.388f,k>0?F::GreenCanvas:F::RedCanvas);
        }
    }
};

inline void Lantern::populate(){
    int slot=j%c.half()-c.curves-1;
    int program=(slot+(j>=c.half()?5:0)+(c.first()?0:int(c.key%11)))%11;
    for(float k:{-1.f,1.f}){
        Flank bay(*this,k);
        int sector=(program+(k<0?4:0))%11;
        if(sector==2||sector==3||sector==10)bay.airhouse();
        else if(sector==6||sector==7)bay.nursery();
        else{
            bay.footing();
            bay.housing(sector==0||sector==5);
        }
    }
    Span link(*this);
    if(program==0||program==4||program==8)link.crossing(program!=4);
    if(program==1||program==4||program==5||program==8)link.conservatory(program==1||program==5);
    if(program==1||program==5||program==9)link.transfer(program==5);
    if(program==2||program==6||program==10)link.still(program);
}
} // namespace gs
