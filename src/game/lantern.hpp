#pragma once
#include "intake.hpp"
#include "weir.hpp"

namespace gs {

// Receiving buildings below each of the two mouths. The outer row has
// its own stair, so the far side of the shaft can be reached on foot.
struct Approach:Stonework {
    Cradle c;
    void make(){
        bool upper=b.ch.id.z<c.foot.z-12;
        Cell bank=upper?c.crown():c.foot;
        Cell d=b.ch.id-bank;
        float h=c.terrace;
        b.ch.name=c.name();b.ch.hub={0,h,0};
        constexpr float street=Borough::street;
        // Keep the crossing under the building open in both directions.
        float end[2];
        for(int t:{-1,1}){
            float edge=b.streetEdge(b.ch.id,t);
            if(Fold::turn(b.ch.id,t)){
                edge-=b.aisle(t<0?b.ch.id:b.ch.id+CZ,b.seed);
                b.roundEdge(t,0,40.f,2.72f,Avenue|Main);
            }
            end[(t+1)/2]=edge;
        }
        slab(-40,40,-end[0],end[1],street,2.72f,F::Basalt);
        AirCourt court{b,c,upper};
        court.filters(d);
        if(!d.x){
            slab(-40,40,-40,40,h,1.53f,F::Zinc);
            if(!d.z){
                court.vestibule();
                for(float t:{-1.f,1.f}){
                    float y=c.floor;
                    V a={0,h,c.datum+t*12.637f},tip={0,y,c.datum+t*56.314f};
                    flight(a,tip,7.812f,X*t);
                    for(float f:{.287f,.745f,.917f}){
                        V rest=lerp(a,tip,f);
                        b.clad({0,h,rest.z},{4.786f,rest.y-h-1.177f,1.714f},F::Copper);
                    }
                }
            }else{
                // A second entrance faces out over the older blocks.
                float t=float(d.z);
                float edge=t*(c.spanZ+1.597f)+c.datum-80*t;
                float top=t*36.287f;
                court.loggia(t,edge,top);
                slab(-28.17f,28.17f,std::min(top,edge),std::max(top,edge),c.floor,1.519f,F::Fired);
                for(float k:{-1.f,1.f}){
                    V seat={k*19.371f,h,edge+t*7.843f};
                    b.clad(seat,{2.72f,c.floor-h-1.519f,2.33f},F::CastIron);
                    V from={k*33.027f,h,edge-t*19.191f};
                    V to={from.x,c.floor,top-t*5.731f};
                    flight(from,to,6.593f,X*k);
                    slab(k<0?-36.3235f:28.17f,k<0?-28.17f:36.3235f,
                         std::min(top,to.z),std::max(top,to.z),c.floor,1.375f,F::Zinc);
                }
            }
        }else{
            float s=float(d.x);
            if(!d.z)court.platform(s);
            else court.yard(float(d.z),s);
            // An inclined warehouse street and two flights occupy one
            // block. The return lane continues to the next loading quay.
            float sign=float(d.z<0?-1:1);
            float tier=(street+h)*.5f;
            auto flat=[&](float l,float r,float a,float z,float y,F f){
                slab(std::min(l*s,r*s),std::max(l*s,r*s),std::min(a*sign,z*sign),
                     std::max(a*sign,z*sign),y,1.53f,f);
            };
            flat(-40,40,-19,40,h,F::Terrazzo);
            flat(-40,-33,-40,-19,h,F::Terrazzo);
            flat(33,40,-40,-19,h,F::Terrazzo);
            flat(26,33,-40,-19,h,F::Terrazzo);
            flat(-33,-25,-38,-19,tier,F::Fired);
            V a={s*26.f,street,-34.f*sign},p={-25.f*s,tier,a.z};
            V q={p.x,tier,-23.456f*sign},e={a.x,h,q.z};
            flight(a,p,6.392f,-Z*sign);
            flight(q,e,6.429f,-Z*sign);
            // Both risers end on the edge of their landings. Give a
            // running turn room to round the inside stringer.
            V lead=X*(s*2.376f);
            b.ch.entrance.up={a+lead,a,p,p-lead,q-lead,q,e,e+lead,
                {s*27.567f,h,-17.815f*sign}};
        }
        float bearing=b.rng.range(2.441f,3.286f);
        float crossarm=b.rng.range(16.843f,20.69f);
        for(float k:{-1.f,1.f})for(float sign:{-1.f,1.f}){
            float z=d.x?(d.z<0?-1.f:1.f)*(k<0?-14.48f:29.1f):k*29.1f;
            V post{sign*29.f,street,z};
            b.clad(post,{2*bearing,h-street-1.53f,4.429f},F::CastIron);
            b.clad(post-Y*144.f,{7.272f,141.28f,7.41f},F::Basalt);
            b.clad(post+Y*8.37f,{6.656f,3.714f,5.714f},F::Copper);
            b.bar(post+Y*22.f,post+Y*(h-street-2.21f)-X*sign*crossarm,2.14f,1.733f,Kind::Girder);
        }
    }
};

// A tile is a short piece of the inhabited perimeter. The centre line,
// the edges of doors and every rail all use the same analytic section.
struct Lantern:Borough {
    using F=Finish;
    Cradle c;
    int j;
    Frame3 origin;
    float lo,hi,half;
    static constexpr float gate=11.379f,portal=56.314f;
    bool near()const{return level<=1;}
    bool far()const{return level==3;}
    Lantern(Cell id,u64 seed,int lod):Borough(id,seed,lod),c(Cradle::from(id,seed)),
        j(Cradle::band(id)),origin(c.face(c.middle(j))),lo(c.start(j)),hi(c.start(j+1)),half(.5f*(hi-lo)){}
    Frame3 at(float s,float x=0,float y=0)const{
        Frame3 f=c.face(s,x,y);
        return {origin.local(f.p),{origin.b.local(f.b.x),origin.b.local(f.b.y),origin.b.local(f.b.z)}};
    }
    void face(V a,V b,V d,F dye){ch.shapes.push_back(Solid::face(a,b,d,Kind::Cladding,unsigned(dye)));}
    void panel(V a,V b,V d,V e,F dye){face(a,b,d,dye);face(d,e,a,dye);}
    void beam(V p,V q,float width,float depth,F dye,V up=Y){
        box((p+q)*.5f,{width,depth,len(q-p)},Kind::Cladding,unsigned(dye),Basis::along(q-p,up));
    }
    void lamp(V p,V size,Basis b={},bool green=false){
        box(p,size,Kind::Lamp,Shelter|Branch|(green?Reverse:Plain),b);
    }
    void fill(float a,float b,float left,float right,float low,float top,F dye){
        // Forward on each straight is local -Z.
        clad({.5f*(left+right),low,-.5f*(a+b)},{right-left,top-low,b-a},dye);
    }
    void apron(){
        float w=c.spanZ;
        float floor=-2.316f;
        F p=F::Shale;
        fill(-half,half,-44.2f,44.2f,floor,0,p);
        for(float k:{-1.f,1.f}){
            auto strip=[&](float a,float d,float u,float t,float y,float h,F f){
                fill(a,d,k<0?-t:u,k<0?-u:t,y,h,f);
            };
            for(int s:{-1,1})
                strip(s<0?-half:3.906f,s<0?-3.906f:half,44.2f,portal,floor,0,p);
            strip(-half,half,portal,w+1.597f,floor,0,p);
            strip(-gate,gate,w,w+1.597f,16.684f,c.radius,F::CastIron);
            strip(-half,-gate,w,w+1.597f,0,c.radius,F::CastIron);
            strip(gate,half,w,w+1.597f,0,c.radius,F::CastIron);
            for(float s:{-1.f,1.f}){
                V p={k*(w-.629f),0,s*(gate+.21f)};
                clad(p,{1.687f,17.236f,1.862f},F::Copper);
                if(near())lamp(p-X*(k*.888f)+Y*7.34f,{.173f,12.371f,.431f},{},j!=0);
            }
            clad({k*(w-.818f),15.779f,0},{2.482f,1.366f,2*gate+6.726f},F::Copper);
            if(!near())continue;
            for(float side:{-1.f,1.f}){
                V q={k*44.2f,0,side*4.104f};
                railing(q,q+X*(k*(portal-44.2f)),.898f);
            }
            railing({k*44.1f,0,-4.108f},{k*44.1f,0,4.108f},.845f);
        }
    }
    void shoulder(){
        // Butt the sweep against the adjacent spans at the same angle.
        // Ribs and ducts sit inside this closed skin.
        float w=c.spanZ,out=w+1.597f,r=c.radius;
        auto a=at(lo+.014f);
        auto pt=[](Frame3 f,float x,float y){return f.point({x,y,0});};
        int n=far()?8:level==2?12:22;
        for(int i=1;i<=n;i++){
            auto b=at(lerp(lo+.014f,hi-.014f,float(i)/n));
            panel(pt(a,-out,0),pt(a,out,0),pt(b,out,0),pt(b,-out,0),F::Shale);
            panel(pt(a,out,-2.316f),pt(a,-out,-2.316f),pt(b,-out,-2.316f),pt(b,out,-2.316f),F::Basalt);
            for(float k:{-1.f,1.f}){
                auto d=a,e=b;
                if(k>0)std::swap(d,e);
                face(pt(d,k*w,0),pt(e,k*w,0),pt(d,k*w,r),F::CastIron);
                face(pt(e,k*out,-2.316f),pt(d,k*out,-2.316f),pt(e,k*out,r),F::Basalt);
                panel(pt(d,k*w,0),pt(d,k*out,-2.316f),pt(e,k*out,-2.316f),pt(e,k*w,0),F::Copper);
            }
            a=b;
        }
    }
    // The service duct is built in short cast sections following the
    // radius. A fitter can take the ramp up, run along its spine or cut
    // across the street between pairs of condensers.
    void recuperator(){
        Rng r{hash64(ch.key+491)};
        int band=j%c.half();
        bool uphill=band<=c.curves;
        bool hood=uphill?band==1:band==c.half()-2;
        float height=r.range(3.146f,4.214f);
        float left=7.217f,right=r.range(13.628f,15.364f);
        int n=far()?6:level==2?9:16;
        float start=lo+1.214f,end=hi-1.142f;
        auto sample=[&](int i,float z){
            float a=float(i)/n;
            float q=height*std::min(1.f,std::min(a,1-a)*4.082f);
            return at(lerp(start,end,a),z,q);
        };
        for(int i=1;i<=n;i++){
            auto a=sample(i-1,left),b=sample(i,left);
            auto d=sample(i-1,right),e=sample(i,right);
            auto u=at(lerp(start,end,float(i-1)/n),left,-.247f);
            auto v=at(lerp(start,end,float(i)/n),left,-.247f);
            V across=X*(right-left);
            panel(a.p,d.p,e.p,b.p,F::Fired);
            panel(a.p,b.p,v.p,u.p,F::CastIron);
            panel(d.p,u.p+across,v.p+across,e.p,F::CastIron);
            if(!far()){
                for(float k:{.513f,right-left-.527f}){
                    V m=a.p+X*k,n=b.p+X*k;
                    tube(m,n,.087f,Kind::Pipe,Steam);
                }
            }
        }
        // Concrete stools and caged pressure vessels sit below the
        // inspection catwalk. Leave a gap for every other stall.
        int count=hood?3:4;
        for(int i=0;i<count;i++){
            float d=lerp(lo,hi,(i+.5f)/count);
            auto f=at(d);
            bool still=hood?i!=1:i%3!=0;
            float x=still?r.range(-44.183f,-39.24f):r.range(-50.261f,-46.48f);
            auto p=[&](float a,float y,float z=0.f){return f.point({x+a,y,z});};
            float high=still?r.range(7.594f,11.573f):6.813f;
            clad(p(0,-.424f),{8.291f,1.675f,7.428f},F::Basalt,f.b);
            clad(p(0,1.223f),{8.748f,.568f,7.687f},F::Copper,f.b);
            if(still){
                tube(p(0,1.724f),p(0,high),3.176f,Kind::Tank,Bay);
                tube(p(0,high-.237f),p(0,high+.461f),3.727f,Kind::Pipe,Steam|Branch);
                tube(p(0,high+.376f),p(0,high+2.764f),1.486f,Kind::Pipe,Reverse);
                tube(p(0,high+2.519f),p(-10.24f,high+2.519f),1.181f,Kind::Pipe,Steam);
                tube(p(-10.211f,high+2.517f),p(-10.211f,-.326f),1.22f);
                if(!near())continue;
                for(int k=-1;k<=1;k++){
                    V a=p(3.497f,1.632f,k*1.455f);
                    tube(a,a+f.b.y*(high-1.436f),.219f,Kind::Pipe,Steam);
                }
                for(int side:{-1,1}){
                    V at=p(3.638f,high*.552f,side*2.219f);
                    lamp(at,{.378f,high*.516f,.595f},f.b,side==(uphill?1:-1));
                }
            }else{
                clad(p(-.627f,1.791f),{7.1f,high-1.789f,6.231f},F::Plaster,f.b);
                clad(p(0,high),{9.453f,.782f,7.241f},F::Zinc,f.b);
                Basis facing{ -f.b.z,f.b.y,f.b.x };
                box(p(2.957f,3.681f),{5.387f,3.727f,.513f},Kind::Shopfront,8,facing);
                if(near()){
                    V a=p(5.397f,.489f);
                    box(a,{2.732f,1.177f,5.745f},Kind::Load,Bay,f.b);
                    lamp(p(4.043f,high-.184f),{.517f,.368f,4.193f},f.b);
                }
            }
        }
        if(!hood)return;
        // The overhead main rises off the top of the ramp. Its lowest
        // point clears the boilers of the moving works on the inside bend.
        auto g=at((lo+hi)*.5f);
        auto pt=[&](float x,float y,float z=0.f){return g.point({x,y,z});};
        float top=16.41f;
        for(float x:{-34.73f,11.572f}){
            bool ramp=x>0;
            V foot=pt(x,ramp?height-.38f:-.237f);
            V socket=pt(x,top);
            beam(foot,socket,3.768f,3.271f,F::CastIron,g.b.z);
            clad(foot,{4.31f,1.213f,3.922f},F::Fired,g.b);
            V root=lerp(foot,socket,.584f);
            beam(root,socket+X*(ramp?-7.f:7.f),2.431f,1.421f,F::Copper,g.b.y);
            if(!far()){
                V edge=g.b.z*1.947f;
                tube(foot+edge,socket+edge,.616f,Kind::Pipe,Steam|Branch);
                lamp(lerp(foot,socket,.45f)-edge,{.53f,5.524f,.215f},g.b,ramp);
            }
        }
        beam(pt(-40.544f,top),pt(15.215f,top),5.812f,1.562f,F::Copper,g.b.y);
        for(float hand:{-1.f,1.f}){
            float z=hand*2.127f;
            V a=pt(-38.564f,top+1.882f,z),b=pt(14.224f,top+1.882f,z);
            tube(a,b,1.268f,Kind::Pipe,Reverse);
            if(!far()){
                for(int k=0;k<6;k++){
                    V p=lerp(a,b,(k+.5f)/6);
                    V along=X*.273f;
                    tube(p-along,p+along,1.489f,Kind::Pipe,Steam);
                    V d=p-g.b.y*2.974f;
                    lamp(d,{5.721f,.613f,.626f},g.b,k%3==0);
                }
            }
        }
    }
    // The surveyed spans can be nearly a kilometre apart. Leave a
    // real expansion joint, with a recessed backing plate wide enough
    // for any round-off in the two independent local coordinate systems.
    void joint(){
        Frame3 f=at(lo);
        float w=c.spanZ;
        box(f.p-f.b.y*1.157f,{2*w+3.101f,2.269f,.357f},Kind::Cladding,unsigned(F::Zinc),f.b);
        bool rib=!c.plaza(j)&&!c.upright(j)&&!c.upright(j-1)&&!c.plaza(j-1);
        float cap=(c.upright(j)&&c.upright(j-1))?c.reach:c.radius;
        for(float k:{-1.f,1.f}){
            V corner=f.p+f.b.x*(k*(w+.7985f));
            box(corner+f.b.y*(cap*.5f-.022f),{rib?1.439f:1.529f,cap+.024f,.453f},Kind::Cladding,unsigned(F::Zinc),f.b);
        }
    }
    // The shaft is built around a suspended heat exchanger. One wall
    // alone owns the shared flue, even when approached from its far side.
    void exchanger(){
        if(j>=c.half())return;
        int bank=j-c.curves-1;
        Rng r{hashCell(ch.id,seed+753)};
        V axis={-3.618f,c.reach,0};
        auto ring=[&](float angle){return V{cosf(angle),sinf(angle),0};};
        int n=far()?10:level==2?16:24;
        auto shell=[&](float z,float r0,float top,float r1,F skin){
            for(int i=0;i<n;i++){
                V a=ring(2*pi*i/n),b=ring(2*pi*(i+1)/n);
                V p=axis+Z*z,q=axis+Z*top;
                panel(p+a*r0,p+b*r0,q+b*r1,q+a*r1,skin);
            }
        };
        float h=half;
        bool first=!bank,last=bank==c.bays-1;
        float from=-h+.04f,to=h-.04f;
        float base=6.186f;
        bool window=bank%3==0||last;
        F skin=window?F::Copper:F::CastIron;
        float wide=r.range(14.26f,24.78f);
        float mid=window?wide:wide*.675f;
        float y=h*r.range(.54f,.81f);
        // Pressure vessel narrows at both couplings. The cast rim joins
        // the glass at an angle, so its pattern holds up at long range.
        shell(from,base,-.86f*h,base,skin);
        shell(-.86f*h,base,-y,mid,skin);
        shell(-y,mid,-y+.958f,mid+.616f,F::Zinc);
        float size=mid+.616f;
        F glass=window?F::Opal:F::CastIron;
        shell(-y+.958f,size,-y*.295f,size*1.265f,glass);
        shell(-y*.295f,size*1.265f,y*.426f,size*1.265f,glass);
        shell(y*.426f,size*1.265f,y-.844f,size,glass);
        shell(y-.844f,size,y,mid,F::Zinc);
        shell(y,mid,.862f*h,base,skin);
        shell(.862f*h,base,to,base,skin);
        if(!last)tube(axis+Z*(from-1.32f),axis+Z*(from+1.561f),base+.667f,Kind::Pipe,Reverse|Branch);
        for(int k:{-1,1}){
            if(k>0?!first:!last)continue;
            V seat=axis+Z*((h-.518f)*k);
            tube(seat-Z*(k*.791f),seat+Z*(k*2.17f),base+.82f,Kind::Pipe,Steam|Branch);
            float R=base+1.491f;
            float v=(h+2.169f)*k;
            for(int l=0;l<6;l++){
                float d=(l+1)*(c.radius*.654f-2.169f)/21.f;
                float t=l==5?1.973f:R+.563f;
                float u=v+k*d;
                if(k>0)shell(v,R,u,t,l==5?F::Opal:l%2?F::Copper:F::CastIron);
                else shell(u,t,v,R,l==5?F::Opal:l%2?F::Copper:F::CastIron);
                R=t;v=u;
            }
            V tip=axis+Z*v;
            tube(tip-Z*(k*1.4f),tip+Z*(k*2.139f),2.294f,Kind::Pipe,Reverse|Branch);
            lamp(tip+Z*(k*2.392f),{2.119f,2.119f,.513f},{},!first);
        }
        for(int i=0;i<10;i++){
            V out=ring((2*pi/10.f)*i);
            auto point=[&](float z,float x){return axis+Z*z+out*x;};
            float w=window?1.428f:r.range(1.512f,3.161f);
            float edge=window?1.283f:r.range(1.38f,1.82f);
            V a=point(-.94f*h,base-.18f),b=point(-y*.31f,size*edge),d=point(y*.453f,size*edge),e=point(.918f*h,base-.113f);
            V u=point(-y,size+.478f),v=point(y,size+.478f);
            beam(a,u,w*.791f,1.457f,F::Zinc,out);
            beam(u,b,w,2.152f,skin,out);
            beam(b,d,w,2.417f,skin,out);
            beam(d,v,w,2.334f,skin,out);
            beam(v,e,w*.843f,1.171f,F::Zinc,out);
            if(!far()){
                V pipe=out*1.664f;
                tube(b+pipe,d+pipe,.552f,Kind::Pipe,Steam);
                if(!window)lamp((b+d)*.5f+out*1.282f,{w*.719f,.158f,len(d-b)*.742f},Basis::along(Z,out),i%3!=1);
            }
        }
        for(float k:{-1.f,1.f}){
            int side=bank%2?-1:1;
            V p=axis+X*(k*(base-.368f))+Z*(h*.939f*side);
            V q={k*(c.spanZ-.716f),c.reach-6.77f*k,p.z-11.627f*side};
            V collar=q-X*(k*13.648f);
            beam(q,p,2.217f,3.997f,F::CastIron);
            beam(q-Y*(k*22.337f),lerp(q,p,.79f),1.367f,1.767f,F::Zinc);
            beam(collar-Z*2.147f*k,collar+Z*2.147f*k,12.267f,6.71f,F::Copper);
            for(int t:{-1,1}){
                V a=p+Y*(1.757f*t),b=q+Y*(15.84f*t);
                tube(a,b,.639f,Kind::Pipe,Steam|Branch);
                if(far())continue;
                V shift=Z*4.216f*t;
                tube(p+shift*.14f,q+shift,.301f,Kind::Pipe,Reverse);
                lamp(q+Y*(t*13.812f)-X*k*1.28f,{2.341f,4.248f,2.618f},{},!window);
            }
        }
    }
    static constexpr float aisle=25.721f,tier=11.437f,path=5.836f;
    // One shared delivery gallery. Its public edge follows the buildings
    // away from the shaft and comes back to the same stair at every joint.
    void gallery(){
        Rng pick{hash64(ch.key+19)};
        bool walls=c.upright(j),bend=!c.plaza(j)&&!walls;
        int n=far()?6:level==2?8:16;
        int mode=pick.pick(7);
        float swing=walls?(mode==2?-4.96f:pick.range(-2.6f,5.372f)):0;
        float h=walls&&mode==6?-3.086f:0.f;
        Road walk;
        walk.marks=Laundry|Shelter|(mode>4?Shop:Intake);
        walk.half=path*.5f;
        walk.thick=1.063f;
        auto section=[&](float t){
            Frame3 f=at(lerp(lo+.012f,hi-.012f,t));
            // A flat landing meets every intersecting stair at the same
            // height. Both doorways survive even at the coarsest spacing.
            float u=walls?sat((t-.204f)/.592f):t;
            float k=sq(sinf(pi*u)),rate=pi*sinf(2*pi*u)/((hi-lo)*.592f);
            V pt=f.point({aisle+swing*k,tier+h*k,0});
            V tangent=f.b*V{swing*rate,h*rate,-1};
            return Section{pt,Basis::along(tangent,f.b.y)};
        };
        for(int i=0;i<=n;i++)walk.points.push_back(section(float(i)/n));
        walk.finish();ch.roads.push_back(std::move(walk));
        auto tongue=at(lo,aisle,tier);
        box(tongue.p-tongue.b.y*.512f,{path-.074f,.954f,.471f},Kind::Cladding,unsigned(F::Copper),tongue.b);
        for(float k:{-1.f,1.f}){
            // A collar spans the two mitred ends. The beam on the other
            // side can have a different slope and tessellation.
            V neck=tongue.point({k*2.278f,-1.376f,0});
            box(neck,{.811f,1.087f,.56f},Kind::Cladding,unsigned(F::Zinc),tongue.b);
        }
        auto previous=section(0);
        for(int i=1;i<=n;i++){
            Section q=section(float(i)/n);
            for(float k:{-1.f,1.f}){
                V a=previous.point(k*2.278f,-1.376f);
                V b=q.point(k*2.278f,-1.376f);
                V d=norm(b-a)*.138f;
                beam(i==1?a+d:a,i==n?b-d:b,.537f,.764f,F::Copper,q.b.y);
                if(near()&&mode!=2){
                    V di=previous.point(k*2.798f,-.722f),dj=q.point(k*2.798f,-.722f);
                    tube(di,dj,.215f,Kind::Pipe,Reverse|Branch);
                }
            }
            previous=q;
        }
        F stone=mode==2?F::Fired:mode<5?F::Zinc:F::Basalt;
        int m=bend?2:c.plaza(j)?4:3;
        for(int k=0;k<m;k++){
            float t=(k+.5f)/m;
            auto shoe=section(t);
            auto f=at(lerp(lo,hi,t));
            V pt=shoe.p-shoe.b.y*1.612f;
            V base=f.p+f.b.x*dot(pt-f.p,f.b.x);
            beam(base-f.b.y*.092f,pt,.996f,1.527f,stone,f.b.z);
            V ab=pt+f.b.y*.152f;
            box(ab,{6.134f,.795f,1.623f},Kind::Cladding,unsigned(F::CastIron),shoe.b);
            for(int hand:{-1,1}){
                V v=shoe.b.z*hand;
                beam(lerp(base,pt,.476f),pt+v*5.623f,1.217f,.617f,stone,shoe.b.y);
                if(near()){
                    V T=pt+shoe.b.x*(2.393f*hand);
                    beam(lerp(base,pt,.571f),T,.672f,.78f,F::Copper,shoe.b.y);
                    lamp(T-shoe.b.y*.543f,{.428f,.243f,1.557f},shoe.b,mode<3);
                }
            }
            V seat=lerp(base,pt,.018f);
            box(seat+f.b.y*.64f,{2.358f,1.781f,2.239f},Kind::Cladding,unsigned(F::Basalt),f.b);
        }
    }
    // Section through one of the four ribbed haunches. The crowns are
    // angular castings braced into the circular end walls.
    void arcade(){
        bool wall=c.upright(j);
        Rng r{hash64(ch.key+361)};
        int count=c.plaza(j)?2:wall?1:2;
        float peak=wall?r.range(26.74f,54.62f):std::min(c.radius*.527f,r.range(24.91f,31.29f));
        bool covered=r.chance(.37f);
        float shelter=covered?r.range(2.543f,3.134f):r.range(.824f,1.781f);
        float width=c.spanZ;
        for(int slot=0;slot<count;++slot){
            float t=(slot+r.range(.469f,.531f))/count;
            float s=lerp(lo,hi,t);
            auto f=at(s);
            auto pt=[&](float x,float y,float z=0){return f.point({x,y,z});};
            for(float k:{-1.f,1.f}){
                float sx=width*k;
                float top=peak+2.38f;
                V foot=pt(sx-6.43f*k,-1.14f);
                V upper=pt(sx-6.43f*k,top);
                beam(foot,upper,6.46f,4.783f,F::Basalt,f.b.z);
                V start=pt(0,peak);
                V prev=start,canopy=start+f.b.y*3.12f;
                int n=far()?4:7;
                for(int u=1;u<=n;u++){
                    float a=(.5f*pi*u)/n;
                    float x=(width-6.43f)*sinf(a)*k;
                    V p=pt(x,peak*(.318f+.682f*cosf(a)));
                    V q=pt(x,top+.762f-6.584f*sinf(a));
                    V d=norm(p-prev);
                    beam(prev-d*.281f,p+d*.303f,2*shelter,2.84f,F::CastIron,f.b.y);
                    beam(canopy,q,shelter*1.62f,1.147f,F::Zinc,f.b.y);
                    beam(p,q,.968f,shelter*1.338f,F::Copper,f.b.z);
                    if(u>=3)beam(p,canopy,.77f,shelter*.776f,F::Zinc,f.b.z);
                    if(!far()&&u%3==1){
                        V m=lerp(prev,p,.53f)-f.b.y*1.551f;
                        lamp(m,{1.072f,.626f,len(p-prev)*.655f},Basis::along(d,f.b.y),k>0);
                    }
                    prev=p;canopy=q;
                }
                beam(canopy,pt(sx,peak),3.165f,3.118f,F::Fired,f.b.y);
                if(near())for(float side:{-1.f,1.f}){
                    V d=f.b.z*3.141f*side;
                    tube(foot+d,upper+d,1.206f,Kind::Pipe,Steam);
                    beam(prev,upper+d*.626f,1.882f,1.807f,F::Basalt,f.b.z);
                }
            }
            box(pt(0,peak+1.086f),{6.316f,5.34f,shelter*2.368f},Kind::Cladding,unsigned(F::Copper),f.b);
            if(!far()){
                V p=pt(0,peak-2.f);
                box(p,{4.774f,.877f,1.827f},Kind::Cladding,unsigned(F::Zinc),f.b);
                lamp(p-f.b.y*.622f,{4.395f,.417f,1.385f},f.b,j%4==0);
            }
        }
    }
    // Follow the cast shell on the outside of the four bends. Return
    // mains are indexed by their distance around the same perimeter as
    // the interior streets, including across a switch in level of detail.
    void jacket(){
        float w=c.spanZ;
        bool wall=c.upright(j),arc=!wall&&!c.plaza(j);
        int pieces=arc?(far()?3:6):1;
        for(float k:{-1.f,1.f}){
            float side=k*(w-9.372f);
            auto a=at(lo,side,-5.937f);
            for(int i=1;i<=pieces;i++){
                auto d=at(lerp(lo,hi,float(i)/pieces),side,-5.937f);
                tube(a.p,d.p,2.634f,Kind::Pipe,Branch|Steam);
                if(!far()){
                    V offset=X*(k*4.337f);
                    tube(a.p+offset,d.p+offset,1.128f,Kind::Pipe,Branch|Reverse);
                }
                a=d;
            }
            for(int i=0;i<(far()?1:3);i++){
                Frame3 f=at(lerp(lo,hi,i/3.f),side,-5.937f);
                V shift=f.b.z*1.124f;
                tube(f.p-shift,f.p+shift,3.068f,Kind::Pipe,Branch|Reverse);
                box(f.p+f.b.y*2.412f,{6.751f,3.71f,2.166f},Kind::Cladding,unsigned(F::Zinc),f.b);
                if(near())lamp(f.p-f.b.y*3.029f,{1.814f,.18f,1.741f},f.b,k<0);
            }
            if(!arc)continue;
            // Between the feet of the ribs a triangular blank on the
            // return wall supports the gutter following the same curve.
            float outside=k*(w+2.897f);
            int n=far()?3:8;
            for(int i=0;i<n;i++){
                // An angled pier projects past the chord. Trim it on both
                // ends, including where two different chord lengths meet.
                auto p=at(lerp(lo,hi,(i+.048f)/n),outside,-2.84f);
                auto q=at(lerp(lo,hi,(i+.952f)/n),outside,-2.84f);
                beam(p.p,q.p,4.727f,5.889f,i%4?F::Copper:F::Fired,p.b.y);
                if(!far()){
                    V out=X*(2.526f*k);
                    beam(p.p+out,q.p+out,.332f,2.17f,F::Opal,p.b.y);
                }
            }
        }
        if(c.plaza(j)){
            // The centre of each stair well is deliberately left open.
            for(float x:{-40.882f,-28.213f,29.146f,40.882f}){
                bool inner=fabsf(x)<34.f;
                float high=half-1.06f;
                clad({x,-3.437f,0},{1.618f,1.354f,2*high},F::CastIron);
                if(!far())for(int i=-3;i<=3;i++){
                    V p={x,-3.462f,i*high*.27f};
                    box(p,{1.162f,.317f,high*.239f},Kind::Cladding,unsigned(inner?F::Zinc:F::Copper));
                    if(!inner&&near())lamp(p-Y*.146f,{.297f,.204f,high*.214f},{},x<0);
                }
            }
            return;
        }
        if(arc){
            int n=far()?1:3;
            for(int i=0;i<n;i++){
                auto f=at(lerp(lo,hi,(i+.5f)/n));
                V p=f.p-f.b.y*3.197f;
                box(p,{2*w-24.38f,2.122f,2.06f},Kind::Cladding,unsigned(F::Zinc),f.b);
                if(far())continue;
                for(float sign:{-1.f,1.f}){
                    V pt=p+X*(sign*(w-14.32f))-f.b.y*1.9f;
                    beam(pt,p+X*sign*13.116f-f.b.y*.76f,1.427f,1.516f,F::Copper,f.b.y);
                    V drop=p+X*(sign*17.18f)-f.b.y*1.117f;
                    lamp(drop,{23.18f,.57f,.604f},f.b,j%2==0);
                }
            }
            return;
        }
        Rng spec{hash64(ch.key+6509)};
        int rank=(j%c.half())-c.curves-1;
        int measure=spec.pick(6);
        F skin=measure<2?F::Fired:measure==2?F::Copper:F::Zinc;
        float face=w-15.659f;
        // Ribbed access shutters alternate with multi-storey fan housings.
        // Neither the blades nor the rear cowls enter the occupied flats.
        for(float k:{-1.f,1.f}){
            float x=(face*.489f+2.143f)*k;
            float depth=spec.range(3.892f,7.761f);
            float r=std::min(half-5.23f,face*.413f);
            bool exhaust=(rank+(k>0?1:2)+j/c.half())%3==0||measure==2;
            clad({x,-depth,0},{2*r+.823f,depth-2.036f,2*half-7.851f},skin);
            for(float t:{-1.f,1.f}){
                V beamFoot={x+t*(r+1.52f),-depth-1.631f,0};
                clad(beamFoot,{3.233f,depth-.273f,half*2-2.067f},F::Copper);
            }
            if(exhaust)turbine({x,-depth-.62f,0},-Y,r*.904f);
            else{
                int n=far()?4:measure%2?8:11;
                float step=(half*2-9.764f)/n;
                for(int i=0;i<n;i++){
                    V p={x,-depth,step*(i-(n-1)*.5f)};
                    F dye=measure<2?F::Mullion:i%3?F::CastIron:F::Opal;
                    box(p-Y*.191f,{r*1.971f,.557f,step*.908f},Kind::Cladding,unsigned(dye));
                    V a=p+Z*(.331f*step)-Y*.733f;
                    box(a,{2*r+.41f,2.374f,.176f*step},Kind::Cladding,
                        unsigned(F::Zinc),Basis{}.turn(X,-.572f*k));
                }
            }
            // On the long side walls, the workshop lights sit behind
            // a frame of chevrons. Decks follow the height of each ward.
            float x0=k*(w+1.597f);
            float span=c.reach;
            float halfbay=span*.5f;
            bool insulated=spec.chance(.37f);
            float depth2=spec.range(3.306f,6.774f);
            for(int i=0;i<2;i++){
                float y0=i*halfbay;
                V plate={x0+k*(depth2*.5f-.035f),y0+.659f,0};
                clad(plate,{depth2,halfbay-1.382f,2*half-4.7f},i?F::Basalt:skin);
                V a={x0+k*depth2,y0+4.719f,-half+3.174f};
                V b={a.x,y0+halfbay-4.238f,half-3.174f};
                if((i+rank)%2)std::swap(a.z,b.z);
                if(insulated&&i==0){
                    float radius=std::min(halfbay*.397f,half-5.227f);
                    turbine((a+b)*.5f+X*(k*.18f),X*k,radius);
                }else{
                    int bands=far()?2:5;
                    float pitch=(half*2-10.f)/bands;
                    for(int m=0;m<bands;m++){
                        V slot={a.x+k*.748f,y0+4.12f,(m-(bands-1)*.5f)*pitch};
                        clad(slot,{2.769f,halfbay-8.24f,.729f*pitch},m==1&&rank%3==0?F::Opal:F::Mullion);
                    }
                    beam(a+X*(k*3.15f),b+X*(k*3.15f),2.07f,3.183f,skin);
                }
                V e={x0+k*(depth2*.5f+1.168f),y0-1.164f,0};
                clad(e,{depth2+3.545f,2.657f,2*half-1.037f},F::Zinc);
            }
            V p={x0+k*3.927f,c.reach*.5f,half-.856f};
            tube(p-Z*1.644f,p+Z*2.901f,5.464f,Kind::Pipe,Steam|Branch);
        }
        for(float s:{-1.f,1.f}){
            V rim={0,-10.772f,s*(half-1.578f)};
            clad(rim,{face*2+5.162f,8.584f,2.468f},F::CastIron);
            if(!far())lamp(rim-Y*.122f,{face*1.517f,.322f,.387f},{},rank%4!=0);
        }
    }
    void district(){
        float w=c.spanZ;
        float seat=half-.015f;
        fill(-seat,seat,-w-1.597f,w+1.597f,-2.316f,0,F::Shale);
        for(float k:{-1.f,1.f}){
            float x=(w+.7985f)*k;
            clad({x,0,0},{1.597f,c.reach,2*seat},F::CastIron);
        }
    }
    // Two loading docks flank a clear vehicle gauge. The tall canopy
    // spans both docks. A return stair meets the high delivery gallery.
    void depot(){
        auto shop=Stonework{*this};
        float out=std::min(half-.915f,35.635f);
        constexpr float height=6.717f,nearLip=-9.684f,edge=-4.687f;
        float head=-4.614f;
        float front=-out+.61f;
        float z=(front+head)*.5f;
        shop.flight({-7.1855f,0,head+12.732f},{-7.1855f,height,head},edge-nearLip,X);
        shop.slab(nearLip,edge,front,head,height,.817f,F::Plank);
        float first=z-4.981f,last=z+4.981f;
        shop.slab(edge,14.764f,first,last,height,.863f,F::Plank);
        shop.flight({14.764f,height,z},{22.803f,tier,z},4.116f,Z);
        shop.slab(-40.162f,-27.718f,front,head,height,1.163f,F::Fired);
        shop.flight({-34.716f,0,head+12.846f},{-34.716f,height,head},6.46f,-X);
        for(int s:{-1,1}){
            float at=z+7.912f*s;
            for(float x:{-34.883f,-7.113f}){
                V q={x,0,at};
                clad(q,{2.117f,5.928f,2.463f},F::Zinc);
                clad(q,{3.199f,.977f,3.681f},F::Basalt);
                for(float side:{-1.f,1.f})beam(q+Y*2.131f,q+Z*side*4.783f+Y*5.604f,.845f,1.092f,F::Copper);
            }
            float cap=z+s*4.349f;
            V p{6.692f,0,cap};
            clad(p,{2.76f,5.893f,1.197f},F::Fired);
            beam(p+Y*3.217f,p-X*4.292f+Y*5.581f,.753f,.889f,F::Zinc);
            beam(p+Y*3.364f,p+X*5.748f+Y*5.52f,.754f,.749f,F::Zinc);
            clad({5.116f,height-1.346f,cap},{18.946f,.541f,.593f},F::Zinc);
            if(near()){
                lamp({-.014f,height-1.397f,cap},{6.398f,.238f,.28f},{},s>0);
                railing({edge+.126f,height,cap},{14.331f,height,cap},.974f);
                lamp({13.84f,height-1.428f,cap},{1.129f,.238f,.191f});
            }
        }
        float rise=15.463f;
        for(int side:{-1,1}){
            float x=side>0?-5.428f:-33.893f;
            for(int sign:{-1,1}){
                V p{x,height,z+sign*7.111f};
                clad(p,{1.084f,rise-height+.184f,1.531f},F::CastIron);
                clad(p,{1.789f,1.196f,1.882f},F::Copper);
                beam(p+Y*4.073f,p+Y*(rise-height)-X*4.18f*side,1.114f,.753f,F::Zinc);
                if(near()){
                    V conduit=p+X*side*.587f;
                    tube(conduit,conduit+Y*(rise-height),.212f,Kind::Pipe,Steam);
                    lamp(p+Y*4.184f+Z*.786f*sign,{.216f,4.785f,.122f});
                }
            }
        }
        for(int i=-2;i<=2;i++){
            float at=z+i*3.563f;
            V a={-38.286f,rise,at},b={-19.623f,rise+2.226f,at},d={-3.49f,rise,at};
            beam(a,b,.854f,1.251f,F::Zinc);
            beam(b,d,.851f,1.254f,F::Zinc);
            if(i<2){
                V r=Z*1.778f+Y*.47f;
                beam(a+r,b+r,3.547f,.261f,i%2?F::Clear:F::Copper);
                beam(b+r,d+r,3.547f,.261f,i%2?F::Clear:F::Copper);
            }
        }
        for(float x:{-28.794f,-9.241f}){
            V q={x,rise+.16f,z};
            clad(q,{1.627f,1.577f,17.816f},F::Copper);
            if(near())for(int sign:{-1,1}){
                V p=q+Z*(sign*5.18f);
                tube(p,p-Y*1.621f,.045f);
                prop(Monument::Lantern,p-Y*2.266f,{},1.631f,{0,0,0});
            }
        }
        for(float x:{nearLip-.07f,-27.694f}){
            V bow={x,height-.573f,z};
            clad(bow-Y*.513f,{.393f,.969f,last-first+17.457f},F::CastIron);
            if(!near())continue;
            for(int i=-4;i<=4;i++){
                V q=bow+Z*(i*3.31f);
                lamp(q,{.479f,.117f,2.496f},{},x< -15.f);
                clad(q-Y*.688f,{.529f,.538f,.401f},F::Copper);
            }
        }
        clad({-36.86f,height,z},{6.177f,4.984f,11.31f},F::Copper);
        box({-33.604f,height+1.883f,z},{8.339f,3.78f,.694f},Kind::Shopfront,5u,Basis::along(X));
        clad({-35.473f,height+4.99f,z},{10.282f,.431f,12.722f},F::Zinc);
        clad({-36.886f,height+5.4f,z},{5.373f,3.168f,10.671f},F::Mullion);
        if(near()){
            for(float k:{-1.f,1.f})for(float x:{-3.24f,-1.46f}){
                V p={-38.335f+k*.438f,height,z+x*k-6.311f*k};
                box(p+Y*.617f,{1.632f,1.234f,1.572f},Kind::Load,Bay);
            }
        }
    }
    void populate();
    Chunk make(){
        ch.name=c.name();
        joint();jacket();
        if(c.plaza(j)){apron();depot();}
        else if(c.upright(j)){district();exchanger();populate();}
        else{shoulder();recuperator();}
        gallery();
        if(!c.upright(j))arcade();
        return std::move(ch);
    }
};
} // namespace gs
#include "terrace.hpp"
