#pragma once
#include "blocks.hpp"
namespace gs {

// The streets are surveyed against a curved datum. Each lot is built on a
// level footing, like a house cut into a hillside. Neighbours share the same
// bridge seats, even if generated in a different order or detail level.
struct Borough : Planner {
    static constexpr float street=-16.f;
    static constexpr float base=-106.f;
    int level;
    bool home;
    int use;
    Borough(Cell c,u64 s,int detail=0):Planner(c,s),level(detail),home(c==Cell{}){
        use=int(hashCell(c,seed+3154)%8);
    }
    bool broad()const{return level>=2;}
    static float avenueWidth(Cell id){
        return imod(id.x,4)==0?9.1f:imod(id.x,4)==2?6.75f:4.f;
    }
    static float streetEdge(Cell id,int sign){
        return Fold::side(id,sign,street);
    }
    static constexpr int bedSteps=6;
    static float aisle(Cell id,u64 seed){
        // Both tram rails run on the same bend. An independently seeded
        // tangent on the other bank can put its pavement through a rail.
        if(imod(id.x,5)==1)id=id-CX;
        return 5.34f+float(hashCell(id,seed+917)%6)*.42f;
    }
    static float eave(Cell where,u64 seed,int end){
        auto a=end<0?where:where+CZ;
        return std::min(31.f,streetEdge(where,end)-aisle(a,seed)-3.42f);
    }
    static float high(Cell c,u64 seed){
        if(c==Cell{})return 0.f;
        Rng shape{hashCell(c,seed+4011)};
        float f=3.56f*shape.integer(-2,2);
        if(c.x==0&&c.z>=-3&&c.z<0)f=3.56f*(c.z==-2?-1:0);
        return f;
    }
    // The deck on either side of a bend runs to the angle bisector.
    // Rail strips, roads and the quay all use the same tangent and radius.
    void roundEdge(int end,float center,float half,float depth,unsigned flags){
        float width=aisle(end<0?ch.id:ch.id+CZ,seed);
        float near=end*(streetEdge(ch.id,end)-width);
        int bend=Fold::turn(ch.id,end);
        auto grade=Fold::grade(ch.id,end);
        Road strip;
        strip.half=half;strip.thick=depth;strip.marks=flags;
        int n=(broad()&&imod(ch.id.x,5)>1)?2:bedSteps;
        float radius=width/grade.ratio;
        for(int i=0;i<=n;i++){
            float t=fabsf(grade.theta)*.5f*i/n;
            float h=street+2.f*bend*radius*sq(sinf(.5f*t));
            V p={center,h,near+end*radius*sinf(t)};
            strip.points.push_back({p,Basis::along(Z*end).turn(X,-end*bend*t)});
        }
        strip.finish();ch.roads.push_back(std::move(strip));
    }
    // The interior of a fold narrows below street level. Keep the head of
    // each column vertical, then rake its buried leg into its own footing.
    void pier(float x,float z,float base,float roof,float w,float d){
        int side=z<0?-1:1;
        float room=Fold::side(ch.id,side,base)-.5f*d-.45f;
        if(ch.id.y||Fold::turn(ch.id,side)>=0||room>=fabsf(z)){
            Planner::pier(x,z,base,roof,w,d);
            return;
        }
        auto grade=Fold::grade(ch.id,side);
        float end=std::min(roof-1.46f,(fabsf(z)+.5f*d+.45f)/grade.ratio-grade.radius+1.f);
        Planner::pier(x,z,end,roof,w,d);
        bar({x,base,side*std::max(.02f,room)},{x,end+.3f,z},w-.07f,d-.07f,Kind::Support,Pylon);
    }
    float bottomAt(float minimum,int side,float distance)const{
        auto grade=Fold::grade(ch.id,side);
        if(grade.theta>=0)return minimum;
        return std::max(minimum,(distance+.19f)/grade.ratio-grade.radius);
    }
    void carriageway(){
        // The deep footings and service passages continue beneath the bridge.
        float w=avenueWidth(ch.id);
        float front=streetEdge(ch.id,-1);
        float back=streetEdge(ch.id,1);
        float lo=-front+aisle(ch.id,seed),hi=back-aisle(ch.id+CZ,seed);
        auto streetbed=[&](float l,float r,float a,float b,unsigned flags){
            volume(l,r,a,b,street-1.54f,street,Kind::Concrete,Avenue|flags);
        };
        {
            streetbed(40-w,40,lo,hi,Viaduct);
            streetbed(-40,-40+avenueWidth(ch.id-CX),lo,hi,Viaduct|Reverse);
        }
        for(int end:{-1,1}){
            float width=aisle(end<0?ch.id:ch.id+CZ,seed);
            float edge=end*streetEdge(ch.id,end),near=edge-end*width;
            int bend=Fold::turn(ch.id,end);
            unsigned flags=Main|(end<0?Reverse:Plain);
            if(!bend)streetbed(-40.f,40.f,near,edge,flags);
            else roundEdge(end,0,40.f,1.54f,Avenue|flags);
            if(level>=3)continue;
            float z=near+end*1.f;
            bar({-40,street-2.f,z},{40,street-2.f,z},1.86f,1.09f,Kind::Support,Spine);
            for(int j:{-1,1}){
                float x=j*(home?17.f:24.f);
                pier(x,z,base,street-2.2f,2.5f,2.12f);
                if(!broad()){
                    float l=x-(j<0?6.5f:3.f);
                    unit({l,street,near+end*.43f},{.169f,3.68f,.169f},Kind::Lamp,Overlook);
                }
            }
        }
        float left=-40+avenueWidth(ch.id-CX);
        float right=40-w;
        // The sidewalk at the foot of the shopfronts wraps the entire lot.
        if(yard(ch.id,seed)){
            for(auto [a,b]:{std::pair{left,-13.34f},std::pair{13.34f,right}})
                volume(a,b,lo,hi,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
            for(auto [a,b]:{std::pair{lo,-25.8f},std::pair{25.8f,hi}})
                volume(-13.34f,13.34f,a,b,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
            volume(-13.34f,13.34f,-25.8f,25.8f,-31.42f,-30.2f,Kind::Plate,Track);
        }else if(home||use!=7){
            volume(left,right,lo,hi,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
        }else{
            float pitX=-12.5f;
            volume(left,pitX-5.2f,lo,hi,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
            volume(pitX+5.2f,right,lo,hi,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
            for(auto [a,b]:{std::pair{lo,-15.f},std::pair{15.f,hi}})
                volume(pitX-5.2f,pitX+5.2f,a,b,street-2.7f,street+.13f,Kind::Concrete,Avenue|CurbMark);
        }
    }
    static constexpr unsigned CurbMark=Under;
    void cornice(float x,float z,float height,float w,float d,unsigned tag=0){
        box({x,height-.365f,z},{w+.31f,.46f,d+.31f},Kind::Support,tag|Bay);
    }
    struct Parcel{
        float x,z,w,d,y;
        Kind kind;
        int variant;
        V face;
    };
    void mass(Parcel b){
        auto [x,z,w,d,top,k,v,n]=b;
        float ground=street+.13f;
        float baseHeight=std::min(ground+4.23f,top);
        auto shell=[&](float a,float b,Kind k,unsigned tag=0,float dx=0,float dz=0){
            volume(x-w*.5f+dx,x+w*.5f-dx,z-d*.5f+dz,z+d*.5f-dz,a,b,k,tag,n);
        };
        if(level<3){
            shell(base,ground-2.7f,Kind::Workshop,Spine);
            shell(ground,baseHeight,k==Kind::Workshop?Kind::Workshop:Kind::Store,Shop);
        }
        if(top>baseHeight+.02f)shell(level<3?baseHeight:base,top,k,v&1?Steam:Plain);
        if(level>=3)return;
        if(w>4&&d>4){
            cornice(x,z,top,w,d,v&2?Steam:0u);
            if(level<2&&top>baseHeight+.6f)cornice(x,z,baseHeight,w,d);
        }
    }
    void tower(Parcel lot,Rng& r){
        float w=std::min(lot.w-1.7f,r.range(10.6f,20.1f));
        float d=std::min(lot.d-1.7f,r.range(11.4f,19.6f));
        V root={lot.x+r.range(-.25f,.25f)*(lot.w-w),lot.y,lot.z+r.range(-.25f,.25f)*(lot.d-d)};
        float limit=std::clamp((40.f-fabsf(root.z)-.5f*d-2.f)*6.1f,11.f,124.f);
        float high=std::min(r.range(24.3f,117.f),limit);
        int style=r.pick(5);
        bool plant=lot.kind==Kind::Workshop;
        int tiers=style==4?4:r.integer(1,3);
        for(int i=0;i<tiers;i++){
            float h=(high-lot.y)/tiers;
            if(h<2.f)break;
            Kind kind=plant?Kind::Workshop:style==3?Kind::Store:Kind::Housing;
            if(style==1){
                float rad=.487f*std::min(w,d);
                tube(root,root+Y*h,rad,Kind::Tank,plant?Intake:Plain);
                if(!broad())tube(root+Y*(h-.53f),root+Y*(h-.13f),rad+.17f,Kind::Pipe,Steam);
            }else{
                unit(root,{w,h,d},kind,plant?Steam|Spine:Spine);
                if(level<3){
                    float shift=.5f*w-.87f;
                    for(float side:{-1.f,1.f})
                        unit(root+X*(shift*side)+Z*(d*.5f),{.87f,h,.95f},Kind::Support,style==3?Bay:Spine);
                    cornice(root.x,root.z,root.y+h,w,d);
                }
            }
            root+=Y*h;
            w*=.842f;d*=.879f;
        }
        if(plant){
            int count=style?2:1;
            for(int i=0;i<count;i++){
                V p=root+X*((i-.5f*(count-1))*w*.32f);
                float h=r.range(6,31);
                tube(p,p+Y*h,1.03f,Kind::Pipe,Steam);
                if(level<2)tube(p+Y*(h-.64f),p+Y*h,1.14f,Kind::Pipe,Bay);
            }
        }else{
            unit(root,{.59f*w,2.8f,.56f*d},Kind::Cabin);
            if(r.chance(.54f))tube(root+Y*2.8f,root+Y*r.range(7,21),.169f,Kind::Pipe);
        }
    }

    void blocks(){
        // The housing strip and the heavy works share a market street and a
        // different number of party walls in every block.
        Rng plan{ch.key+302};
        const float left=-40+avenueWidth(ch.id-CX)+1.94f;
        const float right=40-avenueWidth(ch.id)-1.94f;
        float front=-eave(ch.id,seed,-1),back=eave(ch.id,seed,1);
        float centre=plan.range(-3.55f,4.43f);
        float alley=plan.range(1.56f,3.41f);
        float y=high(ch.id,seed);
        bool lower=ch.id.x==0&&ch.id.z<=0&&ch.id.z>=-4;
        int index=0;
        for(int side:{-1,1}){
            float l=side<0?left:centre+alley;
            float r=side<0?centre-alley:right;
            int n=plan.integer(2,4);
            if(use==0)n=2;
            if(use==3)n=3;
            float gap=(use==6||use==1)?plan.range(2.57f,4.56f):.18f;
            float last=front;
            for(int j=0;j<n;j++){
                ++index;
                float edge=j==n-1?back:lerp(front,back,(j+1.f)/n)+plan.range(-2.f,2.f);
                float a=last,b=edge;
                last=edge+gap;
                if(b-a<5.5f)continue;
                float x0=l+plan.range(.12f,2.f),x1=r-plan.range(.12f,1.75f);
                float h=y+plan.range(-3.37f,2.36f);
                int pattern=plan.pick(16);
                bool industrial=use==0||use==5||(side>0&&use==3);
                bool tall=!lower&&plan.chance(industrial?.21f:.28f);
                if(lower&&side<0&&ch.id.z==-3&&j==0)tall=true;
                Kind style=industrial?Kind::Workshop:use==6?Kind::Store:Kind::Housing;
                Parcel lot={(x0+x1)*.5f,(a+b)*.5f,x1-x0,b-a,h,style,pattern,X*(-side)};
                mass(lot);
                Rng trim{hash64(ch.key+index+707)};
                if(tall)tower(lot,trim);
                else roof(lot,trim);
            }
        }
        ch.hub={centre,street+.14f,0};
        ch.hasScout=inspected(ch.id,seed);
    }
    void roof(Parcel lot,Rng& detail){
        auto [x,z,w,d,h,style,code,face]=lot;
        float side=x<0?-1.f:1.f;
        V q={x+side*(w*.28f),h,z};
        bool vents=style==Kind::Workshop;
        int type=detail.pick(6);
        if(type==3||vents){
            int n=std::max(1,int(d/6.58f));
            for(int j=0;j<n;j++){
                V center=q+Z*((j-.5f*(n-1))*5.62f);
                float height=detail.range(2.11f,8.6f);
                tube(center,center+Y*height,detail.range(1.38f,2.41f),Kind::Tank,vents?Intake:Plain);
            }
        }else{
            unit(q,{std::min(w*.34f,6.32f),detail.range(2.91f,4.13f),std::min(6.82f,d*.66f)},Kind::Cabin,
                type&1?Steam:Plain,face);
        }
        if(broad())return;
        if(type==0||type==1){
            unit({x,h,z-.25f*d},{w*.35f,1.04f,1.31f},Kind::Vent);
            unit({x,h,z+.25f*d},{w*.35f,.84f,1.31f},Kind::Vent);
        }else if(type==4){
            V v={x,h,z};
            unit(v,{3.1f,.66f,3.1f},Kind::Vent,Steam);
            blower(v+Y*.66f,1.57f,13.3f);
        }else{
            unit({x+side*.7f,h,z+.16f*d},{1.43f,.81f,2.71f},Kind::Vent);
            unit({x+side*.7f,h,z-.18f*d},{1.43f,.81f,2.71f},Kind::Vent);
        }
        V end={x-side*(w*.5f-.12f),h,z};
        if(code&1)railing(end-Z*(d*.46f),end+Z*(d*.46f),.862f);
        else unit(end,{.217f,.44f,d},Kind::Parapet);
    }
    void centre(){
        // The north post office, public baths and water plant surround a
        // lower shopping street. Open-air roofs face the long climb.
        auto built=[&](float l,float r,float a,float b,float h,Kind k,V face,unsigned use=0){
            mass({.5f*(l+r),.5f*(a+b),r-l,b-a,h,k,int(use),face});
        };
        built(-13.2f,10.26f,-11.67f,15.72f,0,Kind::Store,-Z);
        built(-13.2f,10.26f,-31.f,-15.81f,-1.12f,Kind::Housing,Z);
        built(-13.2f,10.26f,19.6f,30.6f,1.8f,Kind::Housing,-Z);
        bathhouse();
        built(15.86f,29.1f,-25.61f,0.2f,.4f,Kind::Workshop,-X,1);
        V tank={22.37f,.4f,-13.37f};
        tube(tank,tank+Y*15.77f,5.62f,Kind::Tank,Intake);
        for(int k:{-1,1})
            tube(tank+Y*15.77f+X*(k*1.74f),tank+Y*(25.f+k*2.16f)+X*(k*1.74f),1.22f,Kind::Pipe,Steam);
        airway();
        unit({7.05f,0,11.68f},{5.25f,5.72f,8.08f},Kind::Cabin,Steam,-Z);
        unit({-6.88f,-1.12f,-24.3f},{8.81f,4.36f,8.79f},Kind::Cabin,Steam,X);
        nursery();
        if(broad())return;
        unit({-6.392f,0,-2.33f},{1.44f,1.14f,2.16f},Kind::Vent);
        unit({-6.77f,0,2.19f},{1.21f,.87f,1.91f},Kind::Vent);
        unit({-10.f,0,-6.82f},{3.63f,.71f,3.24f},Kind::Vent,Steam);
        unit({6.47f,0,-3.7f},{5.72f,.88f,2.1f},Kind::Vent);
        unit({7.9f,0,-8.76f},{2.4f,.71f,2.22f},Kind::Counter);
        unit({8.45f,0,-8.57f},{.81f,.83f,.86f},Kind::Load);
        for(int k=0;k<3;k++)unit({6.28f,-1.12f,-25.6f+k*3.83f},{3.1f,1.15f,2.61f},Kind::Vent,Steam);
        railing({-5.11f,0,-11.49f},{3.6f,0,-11.49f},.87f);
        railing({10.1f,0,-10.27f},{10.1f,0,-2.4f},.84f);
        unit({-8.94f,0,-11.41f},{7.87f,.64f,.49f},Kind::Parapet);
        unit({7.1f,0,-11.41f},{6.12f,.64f,.49f},Kind::Parapet);
        unit({10.1f,0,7.77f},{.25f,.62f,14.8f},Kind::Parapet);
        unit({-13.f,0,-5.521f},{.24f,.62f,4.024f},Kind::Parapet);
        // Warm water and power cross the lane on an accessible service truss.
        for(float z:{-9.97f,-8.69f}){
            conduit({{9.18f,0,z},{9.18f,2.31f,z},{16.41f,2.31f,z},{16.41f,.4f,z}},.446f);
        }
        for(float z:{-22.04f,-30.06f}){
            unit({9.62f,-1.12f,z},{.11f,3.13f,.11f},Kind::Lamp,Overlook);
        }
        lamp({13.17f,street+.13f,1.651f},Z,20.34f,6.125f);
        ch.hub={0,0,3.5f};
    }
    static bool yard(Cell c,u64 seed){
        if(c==-CZ||c==Cell{2,0,-9})return true;
        // Keep both banks of the first stations. A depot on the east
        // bank would displace the opening market on the west as well.
        if(c.x==0||c==-CX||(c.x==1&&(std::abs(c.z)<=5||c.z==-9)))return false;
        return hashCell(c,seed+805)%17==0;
    }
    static Hauler worker(Cell c,u64 seed){
        bool main=c==-CZ;
        Hauler h=hauler(main?Cell{}:c,seed);
        h.shift={-25.6f,0,35.5f};
        h.rise=main?-.71f:high(c,seed)+.4f;
        h.bed=std::max(-23.62f,std::min(-18.5f,h.rise-21.74f));
        return h;
    }
    void refinery(){
        auto h=worker(ch.id,seed);
        ch.activeFreight=true;
        ch.route=h;
        float top=h.rise-.29f;
        ch.hub={-8.f,top,28.f};
        // Both charging houses sit on the same hydraulic main. A worker
        // can turn either end into its intake without swapping the rail bed.
        for(float sign:{-1.f,1.f}){
            float z=sign*15.5f;
            float end=sign*28.9f;
            float sill=bottomAt(base,int(sign),32.02f);
            volume(-18.4f,18.4f,end-3.12f,end+3.12f,sill,top,Kind::Workshop,Bay|Dock,Z*sign);
            if(sill>base+.1f){
                float inner=bottomAt(base,int(sign),24.26f);
                volume(-14.17f,14.17f,z-8.51f,z+8.51f,inner,sill,Kind::Workshop,Bay|Dock,Z*sign);
                bar({0,inner,z},{0,sill+.22f,end},27.4f,1.93f,Kind::Girder,Spine);
            }
            volume(14.56f,28.43f,z-8.76f,z+8.76f,base,top+3.27f,Kind::Workshop,Dock|Steam,-X);
            volume(-28.46f,-15.78f,z-8.76f,z+8.76f,base,top,Kind::Workshop,Dock,X);
            V socket={14.57f,h.rise-3.98f,z};
            tube(socket,socket-X*4.15f,1.84f,Kind::Pipe,Dock);
            tube(socket-X*4.f,socket-X*5.01f,2.14f,Kind::Pipe,Intake);
            for(int j=0;j<2;j++){
                V q={24.27f,top+3.27f,z+sign*(2.64f-5.28f*j)};
                tube(q,q+Y*(j?11.44f:9.1f),2.21f,Kind::Tank,Intake);
            }
            if(!broad()){
                for(float side:{-1.f,1.f})
                    unit({side*6.34f,top,end-sign*2.46f},{.11f,2.42f,.11f},Kind::Lamp,Overlook);
                box({13.24f,h.rise-6.11f,z},{3.6f,.57f,3.71f},Kind::Support);
                unit({-23.f,top,z},{5.12f,4.5f,7.5f},Kind::Cabin,Steam,X);
                unit({ch.id==-CZ?-23.88f:-20.f,top,z+sign*6.37f},{4.21f,.92f,1.64f},Kind::Load);
                steps({15.12f,top,sign*30.1f},{15.12f,top+3.27f,sign*24.26f},2.98f);
                unit({8.1f,top,end},{1.13f,.96f,1.44f},Kind::Load);
                unit({-9.17f,top,ch.id==-CZ?sign*27.58f:end},{1.13f,.73f,2.37f},Kind::Counter);
            }
            float x=sign*h.rail();
            box({x,h.bed-1.71f,0},{3.74f,3.42f,53.7f},Kind::Plate,Track);
            for(float dz:{-21.f,0.f,21.f})pier(x,dz,base,h.bed-3.12f,2.17f,3.7f);
        }
        if(ch.id!=-CZ)sweep({18.36f,top+3.27f,-6.86f},{15.77f,top+4.11f,-1.71f},
            {15.77f,top+4.11f,1.71f},{18.36f,top+3.27f,6.86f},3.11f,.92f,Side|Bay,-.122f,14);
        // The weighbridge projects over the street. It gives a runner a
        // generous landing when leaving a loaded worker at full stride.
        volume(-11.34f,8.6f,-37.81f,-32.02f,top-.96f,top,Kind::Plate,Dock);
        for(float x:{-10.f,-2.6f,6.72f})
            bar({x,top-5.41f,-31.77f},{x,top-.91f,-37.52f},.53f,.71f,Kind::Support,Spine);
        if(!broad())railing({-11.21f,top,-37.61f},{-5.5f,top,-37.61f},.91f);
        // The west shed overhangs a pipe trench. Its roof is uninterrupted.
        volume(-27.46f,-15.89f,-6.74f,6.74f,base,top,Kind::Workshop,Steam,X);
        for(int i=0;i<3;i++){
            V q={ch.id==-CZ?-25.41f+2.6f*i:-24.23f+2.86f*i,top,0};
            tube(q,q+Y*(14.f+i*1.38f),1.06f,Kind::Pipe,Steam);
        }
        if(!broad()){
            for(float k:{-1.f,1.f}){
                V p={k*h.rail(),h.bed,0.f};
                tube(p+X*(2.1f*k)-Y*1.47f-Z*25.8f,p+X*(2.1f*k)-Y*1.47f+Z*25.8f,.36f,Kind::Pipe,Steam);
            }
            for(int j=0;j<5;j++){
                box({0,h.bed-3.6f,-24.f+12*j},{2*h.rail()+6,1.43f,1.7f},Kind::Support,Track);
            }
        }
    }
    void headworks(){
        Frame3 next=Fold::frame({},-CZ);
        V a={1.5f,-1.12f,-30.99f};
        V b=next.point({-.66f,-1.f,32.f});
        V d=a-b;
        // The covered market follows the survey grade and landings. No
        // transport volumes are attached to it.
        Road walk;
        walk.half=3.19f;walk.thick=.74f;walk.marks=Main|Courtyard;
        V p=a;
        for(int i=0;i<=16;i++){
            float t=float(i)/16,curve=4*t*(1.f-t);
            V q=lerp(a,b,t)-Y*(len(d)*.04f*curve)+X*(1.86f*curve);
            V v=norm((a-b)+(Y*(len(d)*.04f)-X*1.86f)*(4-8*t));
            Basis f=Basis::along(v,lerp(Y,next.b.y,t));
            walk.points.push_back({q,f});
            if(i&&level<2){
                for(int side:{-1,1}){
                    V root=q+f.x*(side*3.09f);
                    V prev=walk.points[i-1].point(side*3.09f,0);
                    bar(prev+Y*.77f,root+Y*.77f,.081f,.086f,Kind::Rail);
                    if(i%3==1)unit(root,{.089f,.77f,.083f},Kind::Rail,Pylon);
                }
            }
            if(i%4==0&&i>0&&i<16){
                for(float sign:{1.f,-1.f}){
                    V root=q+f.x*(sign*2.9f);
                    V top=root+Y*3.32f;
                    bar(root-Y*.24f,top,.14f,.18f,Kind::Support,Steam);
                    if(i!=4){
                        bar(top,p+Y*3.32f+walk.points[i-4].b.x*(sign*2.9f),.24f,.38f,Kind::Support,Steam);
                    }
                }
                bar(q+Y*3.32f-f.x*3.38f,q+Y*3.32f+f.x*3.38f,.25f,.48f,Kind::Support);
                if(i!=4)sweep(p+Y*3.59f,p+Y*3.68f+(q-p)*.33f,q+Y*3.68f+(p-q)*.33f,q+Y*3.59f,6.43f,.18f,Courtyard|Shelter,0,4);
                p=q;
            }
        }
        walk.finish();
        ch.roads.push_back(std::move(walk));
    }
    void airway();
    void nursery();
    void bathhouse();
    void access();
    bool clearance(V p,V half,size_t skip)const;
    void facades();
};
} // namespace gs
#include "details.hpp"
#include "nursery.hpp"
#include "baths.hpp"
