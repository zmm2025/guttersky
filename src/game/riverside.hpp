#pragma once
#include "stonework.hpp"
#include "weir.hpp"

namespace gs {

// The quay is surveyed in metres inland from the water line, not from
// the centre of a city block. The same entrance works at either end of
// the climb and on either side of the service railway.
struct Quay:Stonework {
    Weir::Landing port;
    V inland() const{return X*float(-port.side);}
    V at(float run,float rise,float z) const{
        return {port.side*(40.f-run),Borough::street+rise,z};
    }
    void deck(float from,float to,float a,float c,float top,float h,Finish ink){
        if(c-a<.001f)return;
        b.clad(at((from+to)*.5f,top-h,(a+c)*.5f),{to-from,h,c-a},ink);
    }
    void flight(V low,V high,float w,V edge){
        b.steps(low,high,w);
        if(b.broad())return;
        V rail=edge*(w*.5f-.086f);
        b.railing(low+rail,high+rail,.91f);
        b.plank(low-Y*.62f,high-Y*.62f,w-.42f,.55f,Kind::Plate,Spine);
    }
    void apron(){
        // Hands and feet meet the exact same height on both sides of
        // the stream. A shallow intake runs into the roofed wash house.
        float a=-Borough::streetEdge(b.ch.id,-1);
        float c=Borough::streetEdge(b.ch.id,1);
        for(int end:{-1,1})if(Fold::turn(b.ch.id,end)){
            float trim=Borough::aisle(end<0?b.ch.id:b.ch.id+CZ,b.seed);
            if(end<0)a+=trim;else c-=trim;
            b.roundEdge(end,0,40.f,2.63f,Laundry|Bay);
        }
        float lo=std::clamp(port.river-5.f,a,c);
        float hi=std::clamp(port.river+5.f,a,c);
        if(hi-lo>.134f){
            deck(0,30.51f,a,lo,0,2.63f,Finish::Warm);
            deck(0,30.51f,hi,c,0,2.63f,Finish::Warm);
            deck(0,30.51f,lo,hi,-.617f,2.013f,Finish::Basalt);
            b.box(at(15.255f,-.3085f,(lo+hi)*.5f),{30.51f,.617f,hi-lo},Kind::Channel);
            deck(30.51f,80,a,c,0,2.63f,Finish::Stucco);
        }else deck(0,80,a,c,0,2.63f,port.upper?Finish::Stucco:Finish::Warm);
        for(float d:{8.42f,33.6f,61.4f})for(float z:{-30.51f,.39f,28.62f}){
            V p=at(d,-2.63f,z);
            b.pier(p.x,p.z,-153.8f,p.y,6.38f,8.92f);
            if(!b.broad())
                b.bar(p-Y*16.f,p+inland()*10.75f-Y*.481f,1.61f,2.13f,Kind::Girder,Spine);
        }
        if(b.broad())return;
        for(float z:{-32.57f,32.57f}){
            V post=at(40.92f,0,z);
            b.lamp(post,Z*(-sign(z)),4.27f,3.77f);
            b.trough(post+Z*sign(z)*2.51f,4.22f,1.38f,.68f,Basis::along(-inland()),0,.82f);
            b.tree(post+Z*sign(z)*2.57f+Y*.63f,7.68f,z>0&&port.upper);
        }
    }
    // Fruit arrives under the arches and is graded on the mezzanine.
    void shed(){
        float station=std::clamp(port.river,-23.49f,23.49f);
        float side=sign(station);
        Basis face=Basis::along(inland());
        constexpr float radius=8.76f,top=16.66f;
        for(float run:{14.82f,28.47f}){
            vault({at(run+1.54f,5.81f,station),face},radius,top-5.81f,3.08f,
                  port.upper?Finish::Indigo:Finish::Warm,Finish::Stucco);
            for(float sign:{-1.f,1.f}){
                V foot=at(run,0,station+sign*(radius+1.24f));
                b.clad(foot,{3.08f,top,2.48f},Finish::Basalt);
                if(b.broad())continue;
                b.clad(foot+Y*4.72f,{3.57f,.857f,2.88f},Finish::Glazed);
                b.clad(foot,{3.47f,.77f,2.785f},Finish::Warm);
            }
        }
        deck(16.36f,26.93f,station-11.24f,station+11.24f,top,1.36f,Finish::Stucco);
        for(float k:{1.f,-1.f}){
            float z=station+10.16f*k;
            deck(16.36f,26.93f,z-1.86f,z+1.86f,4.662f,.68f,Finish::Wood);
            b.clad(at(21.645f,0,z+k*1.33f),{10.57f,3.982f,.27f},Finish::Tile);
            b.clad(at(21.645f,0,z-k*.348f),{7.14f,1.03f,.864f},Finish::Glazed);
            b.clad(at(21.645f,1.03f,z-k*.348f),{7.38f,.127f,1.12f},Finish::Wood);
            if(b.broad())continue;
            b.prop(Monument::FishShop,at(21.645f,.012f,z+k*1.18f),Basis::along(Z*(-k)),3.92f,{9.82f,0,2.51f});
            b.trough(at(21.645f,4.662f,z+k*1.39f),10.55f,.956f,.66f,Basis::along(Z*k),2.97f,.68f);
            b.railing(at(16.52f,4.662f,z-k*1.73f),at(26.77f,4.662f,z-k*1.73f),.783f);
        }
        // The return stair rounds the end wall clear of the intake.
        float q=station-side*14.53f;
        flight(at(34.08f,0,q),at(24.03f,4.662f,q),3.72f,-Z*side);
        auto slab=[&](float from,float to,float a,float c,float h){
            deck(from,to,std::min(a,c),std::max(a,c),h,.69f,Finish::Wood);
        };
        float u=q-side*4.43f,v=u-side*4.28f;
        slab(19.26f,24.03f,q+side*2.51f,u-side*2.05f,4.662f);
        flight(at(24.03f,4.662f,u),at(40.11f,12.078f,u),3.783f,Z*side);
        slab(40.11f,44.32f,u+side*2.02f,v-side*2.02f,12.078f);
        flight(at(40.11f,12.078f,v),at(26.34f,top,v),3.838f,-Z*side);
        slab(20.87f,26.34f,v-side*2.02f,station-side*11.24f,top);
        for(float k:{1.f,-1.f}){
            b.clad(at(42.48f,0,(v+u)*.5f+k*3.41f),{.843f,11.388f,.743f},Finish::Glazed);
            b.clad(at(19.94f,0,q+k*1.72f),{.443f,3.972f,.473f},Finish::Indigo);
        }
        if(!b.broad()){
            b.railing(at(44.126f,12.078f,u+side*1.896f),at(44.126f,12.078f,v-side*1.82f),.84f);
            b.railing(at(21.06f,top,v-side*1.841f),at(21.06f,top,station-side*11.24f),.892f);
            b.trough(at(23.62f,top,v-side*1.51f),4.87f,.92f,.63f,Basis::along(-Z*side),2.74f,.681f);
        }
        glasshouse(21.36f,station+side*3.31f,top);
    }
    void glasshouse(float run,float z,float floor){
        // A glazed propagation house. The gables are open and each plant
        // table is separate, leaving a lane down the middle of the room.
        constexpr float rise=4.27f;
        for(float s:{-1.f,1.f}){
            float edge=z+s*5.81f;
            b.clad(at(run,floor,edge),{14.08f,rise,.35f},Finish::Clear);
            V hip=at(run,floor+rise,edge),crown=at(run,floor+rise+2.68f,z);
            Basis f=Basis::along(crown-hip);
            b.clad((crown+hip)*.5f-f.y*.197f,{14.41f,.197f,len(crown-hip)},Finish::Clear,f);
            if(b.broad())continue;
            for(int i=-2;i<=2;++i){
                float d=i*3.42f;
                V root=at(run+d,floor,edge+s*.234f);
                b.clad(root,{.184f,rise+.13f,.224f},Finish::Warm);
                b.bar(root+Y*(rise+.096f),crown+inland()*d+Y*.136f,.186f,.19f,Kind::Girder,Steam);
            }
            b.trough(at(run-.12f,floor,z+s*3.52f),10.41f,1.86f,.88f,{},0,1.327f);
        }
        b.bar(at(run-7.31f,floor+rise+2.68f,z),at(run+7.31f,floor+rise+2.68f,z),.383f,.52f,Kind::Girder,Steam);
        b.bar(at(run-7.09f,floor+rise,z-5.87f),at(run-7.09f,floor+rise,z+5.87f),.327f,.38f,Kind::Girder,Steam);
        if(!b.broad())
            b.prop(Monument::OrchardSign,at(run-7.27f,floor+4.48f,z),Basis::along(-inland()),1.36f,{7.18f,0,0});
    }
    void rooms(float run,float z,int levels,float storey,bool high){
        Basis front=Basis::along(-inland());
        for(int i=0;i<levels;++i){
            float deckY=i*storey;
            float step=run+(i>5?1.33f:0.f);
            float hall=step-4.82f;
            float half=i>5?7.48f:8.98f;
            float distance=half+((i+1)%3?1.41f:3.383f);
            float lip=i%3==1?hall-4.3f:hall-2.76f;
            Finish core=i%4==3?Finish::Indigo:high?Finish::Glazed:Finish::Warm;
            b.clad(at(step,deckY,z),{9.64f,storey-.52f,half*2.f},core);
            deck(lip,step+6.43f,z-distance,z+distance,deckY+storey,.52f,
                 i%4==3?Finish::Wood:Finish::Stucco);
            if(b.broad())continue;
            for(float side:{-1.f,1.f}){
                V panel=at(hall-.012f,deckY,z+side*half*.49f);
                b.prop(Monument::Shutter,panel,front,storey-.518f,{half-.168f,0,.23f});
                V end=at(step,deckY,z+side*(half+.013f));
                if((i>0&&i%3)||side>0)
                    b.prop(Monument::Drying,end,Basis::along(Z*side),storey-.518f,{6.293f,0,.43f});
                else b.prop(Monument::Shutter,end,Basis::along(Z*side),storey-.518f,{8.27f,0,.23f});
            }
            if(i%3!=0){
                float where=z+(i%2?-1.f:1.f)*4.31f;
                V box=at(lip+.627f,deckY+storey,where);
                b.trough(box,6.53f,1.13f,.626f,front,2.78f,.52f);
                if(i%3==1)b.tree(box+Y*.611f,i==levels-1?7.87f:2.77f,high);
            }
            if(i>1&&i%3!=2){
                float atZ=z+sign(z)*(distance-.58f);
                b.trough(at(step,deckY+storey,atZ),8.29f,.936f,.59f,Basis::along(Z*sign(z)),1.64f,.76f);
            }
        }
        float top=levels*storey;
        V cap=at(run,top,z);
        if(high){
            b.tube(cap,cap+Y*5.42f,3.42f,Kind::Tank,Steam);
            b.tube(cap+Y*5.42f,cap+Y*11.11f,2.43f,Kind::Pipe);
            V head=at(run+3.37f,top,z+4.26f);
            b.tube(head,head+Y*17.41f,.73f,Kind::Pipe,Steam);
        }else{
            b.trough(cap,11.15f,4.143f,.633f,front,0,.948f);
            b.tree(cap+Y*.56f+Z*3.241f,9.11f,true);
            b.tree(cap+Y*.56f-Z*3.083f,11.58f,false);
        }
        // Each pair of flights has a wide deck between it and the flats.
        for(int i=0;i<std::min(levels,high?6:4);++i){
            float d=run-(i%2?10.955f:14.5f);
            float start=(i%2?-1.f:1.f);
            float h=i*storey;
            V a=at(d,h,z+start*4.376f);
            V c=at(d,h+storey,z-start*4.376f);
            flight(a,c,3.24f,i%2?inland():-inland());
            float lo=z-start*4.376f,hi=z-start*8.193f;
            float lip=run-4.82f-(i%3==1?4.3f:2.76f);
            // Leave space at the inner edge of the alternating flight.
            deck(run-16.24f,lip,std::min(lo,hi),std::max(lo,hi),h+storey,.529f,Finish::Wood);
            if(i==0||i==1){
                V base=at(run-16.05f,0,z-start*8.023f);
                b.clad(base,{.28f,storey*std::min(levels,high?6:4)-.52f,.31f},Finish::Indigo);
            }
        }
    }
    void planting(float z,float shift){
        // Measure the gardens from the quay. Only the exposed bench
        // between two retaining walls is tiled. Interior caps would show
        // through the tier above them from the opposite bank.
        float side=sign(z);
        Rng garden{b.ch.key+73843};
        int levels=garden.chance(.31f)?2:3;
        float lift=garden.range(.87f,1.176f);
        float retreat=garden.range(2.31f,2.674f);
        float width=garden.range(18.37f,19.31f);
        float half=1.437f;
        float path=z+side*(width*.5f+garden.range(-.257f,.215f));
        float phase=garden.range(-.87f,.87f);
        float rise=levels*lift;
        int segments=b.broad()?9:18;
        auto lip=[&](int tier,float d,float flank){
            float u=(d-11.32f)/22.97f;
            float wave=flank>0?1.68f*sinf(1.45f*pi*u+shift):1.13f*cosf(pi*u+phase);
            float halfSpan=width*.5f-tier*retreat;
            return z+side*(width*.5f+flank*halfSpan+wave);
        };
        auto bed=[&](V a,V c,V d,V e,F finish){
            if(dot(cross(c-a,d-a),Y)>0)quad(a,c,d,e,finish);
            else quad(e,d,c,a,finish);
        };
        auto face=[&](V a,V c,V outward,F skin){
            V step=Y*lift;
            if(dot(cross(c-a,Y),outward)<0)std::swap(a,c);
            quad(a-step,c-step,c,a,skin);
        };
        auto end=[&](int tier,int k){return k>0?34.29f-retreat*tier:11.32f+retreat*tier;};
        for(int i=0;i<levels;i++){
            float h=(i+1)*lift;
            bool last=i==levels-1;
            auto edge=[&](int t,int j,float flank){
                float d=lerp(end(t,-1),end(t,1),float(j)/segments);
                return at(d,h,lip(t,d,flank));
            };
            F trim=i==0?F::Warm:port.upper?F::Glazed:F::Plaster;
            for(int j=0;j<segments;j++){
                for(float flank:{-1.f,1.f}){
                    V a=edge(i,j,flank),c=edge(i,j+1,flank);
                    face(a,c,Z*(flank*side),trim);
                    if(!last)bed(a,c,edge(i+1,j+1,flank),edge(i+1,j,flank),
                                  i?F::Leafage:F::Terrazzo);
                }
                if(last)bed(edge(i,j,1),edge(i,j+1,1),edge(i,j+1,-1),edge(i,j,-1),F::Leafage);
            }
            // The two continuous stair flights occupy their own cuts
            // through the ledges, with a clear crossing over the crest.
            for(int k:{-1,1})for(float flank:{-1.f,1.f}){
                int j=k>0?segments:0;
                V a=edge(i,j,flank);
                V c=at(end(i,k),h,path+side*flank*half);
                face(a,c,inland()*float(k),trim);
                if(last)continue;
                V foot=at(end(i+1,k),h,c.z);
                bed(a,c,foot,edge(i+1,j,flank),F::Terrazzo);
                face(foot,c,-Z*(side*flank),trim);
            }
        }
        for(int k:{-1,1}){
            V a=at(end(-1,k),0,path),c=at(end(levels-1,k),rise,path);
            b.steps(a,c,2.f*half);
            if(!b.broad()){
                V offset=Z*(side*k*(half-.078f));
                b.railing(a+offset,c+offset,.861f);
            }
        }
        for(int i=0;i<3;++i){
            float d=lerp(end(levels-1,-1),end(levels-1,1),.134f+i*.359f)+garden.range(-.362f,.324f);
            float offset=i==1?-1.f:1.f;
            float room=(lip(levels-1,d,offset)-path)*side*offset;
            float center=path+side*offset*std::clamp(room-.718f,1.24f,2.527f);
            V tree=at(d,rise-.027f,center);
            b.tree(tree,garden.range(6.79f,9.141f)+(i==1?3.83f:0),i==0);
            if(!b.broad()){
                b.prop(Monument::Reed,tree-inland()*.918f,{},1.17f);
                b.prop(Monument::Reed,tree+inland()*.953f,{},.94f);
            }
        }
    }
    void make(){
        Rng plan{b.ch.key+4728};
        apron();
        bool store=fabsf(port.river)<35.4f;
        bool high=!store&&(fabsf(port.section(11.f))<37.f||plan.chance(.52f));
        float side=store?sign(port.river):sign(port.centre);
        if(store)shed();
        else{
            planting(side*plan.range(7.14f,12.76f),plan.range(-1.36f,1.41f));
            if(high)glasshouse(29.87f,-side*18.41f,0);
            else{
                V housing=at(29.17f,0,-side*20.53f);
                b.tube(housing,housing+Y*7.12f,6.54f,Kind::Tank,Intake);
                b.turbine(housing+Y*7.82f,Y,4.71f);
                b.tube(at(37.62f,0,-side*17.41f),at(37.62f,19.4f,-side*17.41f),1.82f,Kind::Pipe,Steam);
            }
        }
        int count=high?plan.integer(11,18):plan.integer(4,7);
        // Leave a landing between the garden stair and the first
        // switchback up the flats, including on the narrowest bank.
        float run=store?61.21f:plan.range(59.16f,62.14f);
        float z=side*plan.range(14.62f,21.11f);
        rooms(run,z,count,plan.range(4.26f,4.71f),high);
        if(!b.broad()&&!store)b.lamp(at(53.12f,0,-side*10.259f),inland(),4.33f,7.84f);
    }
};
} // namespace gs
