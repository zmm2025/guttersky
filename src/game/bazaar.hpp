#pragma once
#include "flumes.hpp"

namespace gs {

// The neighbourhood behind the shop fronts. One set of houses has its
// doors on the market, the other opens half a floor higher. You can walk
// between them across the court, up either flank or on a delivery car.
struct Bazaar:Arcade {
    static constexpr float post=sill+4.767f,back=78.462f,cellar=-33.617f;
    static constexpr float railHeight=.839f;
    float first,last,turn,upper,stairway;
    int hand;
    Bazaar(Borough &town,Concourse plan):Arcade{{town},plan}{
        Rng r{b.ch.key+17201};
        first=r.range(43.361f,45.526f);
        last=r.range(68.981f,71.244f);
        turn=r.range(15.928f,17.421f);
        upper=c.arch+(c.roof==Concourse::Tenement?14.7f:c.roof==Concourse::Court?c.rise*.64f+6.313f:c.rise+1.49f);
        hand=r.chance(.5f)?-1:1;
        stairway=r.range(4.767f,5.72f);
    }
    float street(int n)const{return n<=0?cellar:n==1?ground:n==2?c.deck:n==3?c.arch:upper;}
    float lane(int n)const{return .5f*(street(n)+street(n+1));}
    F tile(int n)const{
        if(n==0)return F::CastIron;
        if(c.trade==Concourse::Water)return n%2?F::Tile:F::Shale;
        if(c.trade==Concourse::Spices)return n%2?F::Warm:F::Plank;
        if(c.trade==Concourse::Foundry)return n%2?F::Zinc:F::Basalt;
        return n==2?F::Terrazzo:n==3?F::Plank:F::Warm;
    }
    void lowtown(){
        // The storm drains and the ferry delivery road pass below the
        // tracks and meet the lower landing through a full-height opening.
        float span=5.719f;
        deck(0,post,-span,span,cellar,1.17f,F::Zinc);
        for(float k:{-1.f,1.f}){
            float z=k*(span-.684f);
            beam(at(0,cellar-1.81f,z),at(post,cellar-1.81f,z),.96f,1.344f,F::Copper);
            V a=at(24.74f,cellar-12.5f,k*11.41f),d=at(11.88f,cellar-1.82f,z);
            beam(a,d,.784f,.98f,F::CastIron);
            // The open gantries are wide enough to cut the corner via
            // the conduit heads or get back up from the cistern floor.
            deck(14.902f,post-4.767f,k*span,k*9.81f,cellar,.733f,F::CastIron);
            V endPipe=at(30.94f,cellar+4.16f,k*7.912f);
            b.tube(at(0,endPipe.y,k*7.912f),endPipe,.653f,Kind::Pipe,Steam);
            b.tube(at(19.57f,cellar-22.3f,k*7.912f),at(19.57f,endPipe.y,k*7.912f),.613f,Kind::Pipe);
            if(far())continue;
            V a0=at(16.347f,cellar+10.78f,z),d0=at(16.347f,ground-1.48f,z);
            beam(a0,d0,.527f,.642f,F::CastIron);
            beam(a0,at(31.56f,cellar+10.78f,z),.581f,.494f,F::CastIron);
            if(!near())continue;
            b.railing(at(.153f,cellar,k*5.45f),at(13.14f,cellar,k*5.45f),.846f);
            b.railing(at(20.851f,cellar,k*9.49f),at(30.646f,cellar,k*9.49f),.892f);
            glow(at(19.371f,cellar+10.44f,z),{4.217f,.316f,.532f},k>0);
            for(float u:{4.253f,12.536f,23.413f,29.36f}){
                V mid=at(u,endPipe.y,k*7.912f);
                b.tube(mid-X*.226f,mid+X*.226f,.788f,Kind::Pipe,Reverse);
            }
        }
        if(c.bank<0)b.ch.halls.push_back({at(0,cellar+7,0),{post,8.97f,12.36f},{.116f,.253f,.286f},.87f});
    }
    bool rampAt(int n)const{return n==0||n==2||(b.ch.key>>(14+2*n))%4!=0;}
    bool goesDown()const{return (b.ch.key>>9)&1;}
    void passage(int n){
        float low=street(n),middle=lane(n),high=street(n+1);
        float z=turn*hand;
        F stone=tile(n+1);
        V a=at(first,low,z),d=at(last,middle,z);
        V q=at(last,middle,-z),r=at(first,high,-z);
        auto slope=[&](V p,V end,V rail,bool smooth){
            if(!smooth)flight(p,end,stairway,rail);
            else{
                V shift=reject(end-p,Y)*.242f;
                b.sweep(p,p+shift,end-shift,end,stairway,.794f,pavingMarks(),0,far()?4:12);
            }
        };
        bool ramp=c.trade==Concourse::Water||(b.ch.key>>(10+n))%5==0;
        slope(a,d,Z*hand,ramp);
        slope(q,r,-Z*hand,((b.ch.key>>(37+2*n))&3)==2);
        // Vary the depth of the turn and leave a long run-up beside each
        // dwelling. The diagonal walk also serves as the shop's awning.
        deck(last,back,-23.582f,23.582f,middle,1.132f,stone);
        bool reverse=goesDown();
        float left=reverse?high:low;
        V begin=at(first,left,0),finish=at(last,middle,0);
        if(rampAt(n)){
            V start=reverse?finish:begin,stop=reverse?begin:finish;
            V dir=reject(stop-start,Y);
            b.sweep(start,start+dir*.242f,stop-dir*.242f,stop,
                    5.336f,.793f,pavingMarks(),.054f*hand,far()?5:15);
        }
        if(!near())return;
        for(float k:{1.f,-1.f}){
            glow(at(72.074f,middle-.982f,k*10.63f),{2.63f,.426f,.741f},n%2!=0);
        }
    }
    void directory(float k){
        if(!near())return;
        Basis face=Basis::along(-Z*k);
        for(int n=0;n<4;n++){
            for(int part:{0,1}){
                float u=part?last+1.63f:post+.475f;
                float v=part?back-1.47f:first-1.1f;
                float level=part?lane(n):street(n);
                float head=part?(n==3?upper+3.152f:lane(n+1)-1.132f):street(n+1)-.881f;
                V root=at((u+v)*.5f,level,k*(part?21.39f:21.292f));
                b.prop(Monument::Landing,root,face,head-level-.073f,{v-u,float(c.trade),float(n*2+part)});
                V canopy=root+Y*3.549f+face.z*.496f;
                b.clad(canopy,{v-u+.133f,.236f,1.152f},F::Copper,face);
                glow(canopy-Y*.068f+face.z*.153f,{v-u-.842f,.154f,.289f},n==0||c.trade==Concourse::Water,face);
                if(n>0&&head-level>7.93f){
                    V ledge=canopy+Y*.239f;
                    b.trough(ledge,v-u-.857f,1.026f,.472f,face,1.546f,.538f);
                    if(head-level>11.46f)
                        b.prop(Monument::Lightwell,root+Y*4.791f,face,head-level-5.346f,{v-u-1.527f,float(c.trade),0});
                }
            }
        }
        // The communal mailboxes are on the residential side of the
        // arch, with their own light and the day's notices under glass.
        for(int i=1;i<=2;i++){
            float y=street(i);
            Basis f=Basis::along(side());
            V wall=at(post,y,k*13.481f);
            b.prop(Monument::PostBoxes,wall,f,4.f,{6.844f,float(i),0});
            b.clad(wall+side()*.397f+Y*3.948f,{7.23f,.281f,.968f},F::Wood,f);
            glow(wall+side()*.674f+Y*3.837f,{4.289f,.221f,.281f},i==1,f);
            b.prop(Monument::Lightwell,wall+Y*4.617f,f,street(i+1)-y-5.817f,{6.757f,float(c.trade),1});
            V bed=wall+f.x*5.621f+side()*.69f;
            b.trough(bed,3.524f,1.184f,.914f,f,1.513f,.744f);
        }
    }
    void steps(){
        for(int n=0;n<=4;n++){
            float y=street(n);
            deck(post,first,-end,end,y,.881f,tile(n));
            if(near()){
                int sign=c.bank;
                b.railing(at(first-.145f,y,-sign*4.167f),at(first-.145f,y,-sign*11.521f),railHeight);
                for(float k:{-1.f,1.f})
                    glow(at(post+1.12f,y-.966f,k*7.61f),{.621f,.372f,3.334f},n<2);
            }
            if(n<4)passage(n);
        }
        for(float k:{1.f,-1.f}){
            directory(k);
            float z=k*22.43f,base=b.bottomAt(-175.18f,int(k),23.641f);
            block(post+.475f,first-1.1f,z-1.138f,z+1.138f,base,upper-.881f,F::Fired);
            block(last+1.63f,back-1.47f,z-1.04f,z+1.04f,base,upper+3.152f,F::Plaster);
            if(!far()){
                for(int n=1;n<5;n++){
                    V seat=at(first-2.38f,street(n)-1.24f,z);
                    beam(seat,at(last+2.3f,street(n)-1.24f,z),1.641f,1.329f,F::Wood);
                    beam(seat+side()*3.493f,at(first-1.817f,street(n)-6.24f,z),.734f,.794f,F::CastIron);
                }
            }
        }
    }
    void dwelling(float k,int n,float root,float inner,float outer,F skin){
        const float y=lane(n),top=n<3?lane(n+1):upper+8.749f;
        const float height=top-y,mid=height*.473f;
        const float width=outer-inner,widthX=last-root;
        float z=(inner+outer)*.5f*k;
        V front=side(),inside=-Z*k;
        Basis door=Basis::along(front),window=Basis::along(inside);
        Rng r{hash64(b.ch.key+181*n+(k>0?31:73))};
        bool open=n>0&&((n+c.bank+(k>0?1:0))%2==0||r.chance(.287f));
        if(open){
            // Two entrances at right angles. The back room opens to the
            // central walk on one side and the stair landing on the other.
            float wall=root+widthX*.436f;
            float ceiling=y+5.749f;
            deck(root,last,k*inner,k*outer,y,.648f,F::Warm);
            block(root,wall,k*inner,k*outer,y,ceiling,skin);
            block(wall,last,k*(outer-.76f),k*outer,y,ceiling,skin);
            block(wall,wall+.828f,k*inner,k*(inner+.891f),y,ceiling,F::Wood);
            block(last-.496f,last,k*inner,k*(inner+.579f),y,ceiling,F::Copper);
            block(root,last,k*inner,k*outer,ceiling,top-.417f,skin);
            if(near()){
                b.prop(Monument::Pantry,at(wall,y,z),door,4.34f,{width-1.97f,0,0});
                b.prop(Monument::Shutter,at((wall+last)*.5f,y,k*(outer-.76f)),
                       window,4.963f,{last-wall-.31f,0,0});
                glow(at(.5f*(wall+last),ceiling-.332f,z),{1.618f,.623f,1.413f},n==1);
            }
        }else{
            block(root,last,k*inner,k*outer,y,top-.417f,skin);
            if(near()){
                b.prop(Monument::Shutter,at(last,y,z),door,5.291f,{width-.445f,0,0});
                b.clad(at(last+.513f,y+5.626f,z),{width+.31f,.423f,1.677f},F::CastIron,door);
                if(r.chance(.72f))
                    b.trough(at(last+.726f,y,z)+door.x*1.983f,2.71f,.939f,.674f,door,.68f,.72f);
            }
        }
        deck(root-.187f,last+.27f,k*(inner-.194f),k*(outer+.228f),top,.417f,F::Wood);
        // A second entrance, under windows and drying racks, faces the
        // other direction. From the ramp a runner can jump its masonry sill.
        float third=widthX/3;
        deck(root,last,k*(inner-1.359f),k*inner,y,.513f,skin);
        if(far())return;
        deck(root-.211f,last+.887f,k*(inner-.969f),k*(outer+.554f),y+mid,.511f,F::Copper);
        for(float e:{root+.244f,last-.267f})
            block(e-.24f,e+.241f,k*(inner-.288f),k*(inner+.239f),y,top,F::Wood);
        if(!near())return;
        b.prop(Monument::Lightwell,at(last,y+mid,z),door,height-mid-1.019f,{4.34f,float(c.trade),1});
        b.prop(Monument::Shutter,at(root,y+mid,z),Basis::along(-front),height-mid-1.24f,{width-.471f,0,0});
        for(int i=0;i<3;i++){
            float u=root+third*(i+.5f);
            V p=at(u,y,k*inner);
            if(!open||!i)b.prop(Monument::Shutter,p,window,mid-.713f,{third-.214f,0,0});
            p+=Y*mid;
            if(r.chance(.483f)){
                b.prop(Monument::Shutter,p,window,height-mid-1.f,{third-.313f,0,0});
                b.trough(p+inside*.632f,third-.61f,.697f,.632f,window,1.725f,.428f);
            }else b.prop(Monument::Drying,p,window,4.847f,{third-.57f,0,0});
        }
        if(n>0){
            V awn=at(root+.691f,y+4.572f,k*(outer+.267f));
            b.prop(Monument::Lightwell,at(.5f*(last+root),y+.45f,k*outer),Basis::along(-inside),
                   mid-1.591f,{4.463f,float(c.trade),1});
            glow(awn,{.612f,1.346f,.633f},false);
        }
    }
    void stairCourt(){
        Rng r{b.ch.key+600451};
        F skin=c.trade==Concourse::Citrus?F::Plaster:c.trade==Concourse::Water?F::Tile:
               c.trade==Concourse::Spices?F::Fired:F::Zinc;
        for(float k:{1.f,-1.f}){
            float u=first+r.range(5.682f,9.423f);
            float base=b.bottomAt(-156.f,int(k),12.847f);
            block(u,last,k*4.627f,k*12.62f,base,lane(0),F::Basalt);
            for(int n=0;n<4;n++){
                float inner=r.range(4.315f,5.077f);
                float outer=std::min(turn-stairway*.5f-.58f,r.range(12.224f,12.921f));
                float low=lane(n);
                float root=u+r.range(-.627f,1.684f);
                dwelling(k,n,root,inner,outer,n==0?F::CastIron:r.chance(.45f)?skin:F::Fired);
                block(back-.724f,back+.655f,k*4.936f,k*20.473f,low,n==3?upper+8.639f:lane(n+1),
                      n%2?F::Zinc:skin);
                if(near()){
                    for(int i=0;i<3;i++){
                        V p=at(back-.724f,low,k*(7.58f+5.184f*i));
                        b.prop(i==1?Monument::Drying:Monument::Shutter,p,Basis::along(-side()),
                               i==1?4.046f:5.173f,{4.932f,0,0});
                    }
                }
                beam(at(last-.31f,low-5.726f,k*7.44f),at(back-.267f,low-1.558f,k*7.44f),.517f,.774f,F::Copper);
                if(!far()&&k>0){
                    V porch=at(.5f*(back+last),low-1.862f,0);
                    // A transverse box truss clears the street below.
                    beam(porch-Z*18.24f,porch+Z*18.24f,1.537f,1.514f,F::CastIron);
                }
            }
            float lintel=turn+stairway*.5f+.547f;
            float ridge=b.bottomAt(-96.817f,int(k),25.616f);
            float reach=last-first;
            float edge=first+reach*r.range(.345f,.627f);
            float high=c.roof==Concourse::Court?r.range(c.deck+5.f,upper-3.f):upper+7.844f;
            float top=c.roof==Concourse::Tenement?upper+12.763f:r.range(c.arch+3.74f,upper+5.713f);
            block(first-.239f,edge,k*lintel,k*24.937f,ridge,high,F::Fired);
            block(edge,last+.367f,k*(lintel+.289f),k*25.212f,ridge,top,skin);
            for(auto [lo,hi,roof]:{V{first,edge,high},V{edge,last,top}}){
                deck(lo-.316f,hi+.419f,k*(lintel-.421f),k*25.493f,roof+.58f,.578f,F::Zinc);
                if(far())continue;
                for(int n=0;n<4;n++){
                    float y=lane(n);
                    if(y+6.17f>=roof)continue;
                    float z=k*(lintel+(lo==edge?.289f:0));
                    V center=at(.5f*(lo+hi),y,z);
                    Basis panel=Basis::along(-Z*k);
                    if(near()){
                        float wide=hi-lo-.771f;
                        for(float m:{-.25f,.25f})
                            b.prop(Monument::Shutter,center+panel.x*(wide*m),panel,5.624f,{wide*.5f-.085f,0,0});
                        if(r.chance(.68f))
                            b.prop(Monument::Drying,center+Y*6.153f,panel,4.29f,{wide-.231f,0,0});
                    }
                    deck(lo+.218f,hi-.214f,k*(lintel-.593f),k*25.672f,y+5.966f,.329f,F::Copper);
                }
            }
        }
        // The roof over the landing hangs from the houses at both ends.
        // There is an open light well over the lift in the garden courts.
        bool garden=c.roof==Concourse::Court;
        float base=upper+10.336f;
        deck(garden?first+7.154f:post,back+.791f,-22.472f,22.472f,base,1.128f,F::Zinc);
        for(int i=0;i<4;i++){
            float y=lane(i);
            if(!far())vault({at(back-.721f,y+3.735f,0),Basis::along(-side())},
                  4.936f,6.791f,1.374f,skin,F::Copper);
            if(!far()){
                float rafter=y+10.526f;
                float top=i==3?base-1.12f:lane(i+1);
                block(back-.721f,back+.653f,-4.936f,4.936f,rafter,top,F::Zinc);
            }
            for(float k:{-1.f,1.f}){
                if(!far())beam(at(last-.26f,y+6.614f,k*4.755f),
                     at(back-.582f,y+6.614f,k*4.755f),.477f,.618f,F::Wood);
                if(near())glow(at(back-1.124f,y+4.137f,k*5.617f),{.571f,1.378f,.634f},i<1);
            }
        }
        float u0=garden?first+7.154f:post-1.522f;
        V p=at((u0+back)*.5f,(base+cellar)*.5f,0);
        V light=c.trade==Concourse::Water?V{.084f,.21f,.288f}:V{.316f,.183f,.132f};
        b.ch.halls.push_back({p,{(back-u0)*.5f,(base-cellar)*.5f+.73f,24.431f},light,.914f,
                              at(56.381f,ground,0),0,false,false,1+int(c.trade)});
    }
    void counter(V foot,V normal,float width,int tag){
        Basis face=Basis::along(normal);
        if(!far()){
            // Counter, produce bins and shade all support the runner.
            b.clad(foot+normal*.357f,{width-.086f,2.639f,.714f},F::Wood,face);
            b.clad(foot+normal*2.612f,{width-.432f,1.07f,.942f},F::CastIron,face);
            b.clad(foot+normal*2.612f+Y*1.07f,{width-.29f,.149f,1.086f},F::Wood,face);
            b.clad(foot+normal*2.612f+Y*1.219f,{width-.577f,.194f,.861f},F::Warm,face);
            beam(foot+normal*.13f+Y*4.957f,foot+normal*3.937f+Y*4.638f,
                 width,.122f,F::Warm);
        }
        if(!near())return;
        for(float k:{-1.f,1.f}){
            V a=foot+face.x*(k*(.5f*width-.092f));
            b.clad(a+normal*.167f,{.169f,5.931f,.341f},F::Copper,face);
            beam(a+normal*.236f+Y*2.613f,a+normal*3.284f+Y*4.628f,.128f,.136f,F::CastIron);
        }
        glow(foot+normal*1.123f+Y*4.293f,{width*.63f,.268f,.316f},c.trade==Concourse::Water,face);
        b.prop(Monument::Grocer,foot,face,5.46f,{width,float(c.trade),float(tag+(c.key>>29)%6)});
    }
    void deliveries(){
        bool upperShop=c.first()||c.bank<0;
        float y=upperShop?c.deck:ground;
        if(c.trade==Concourse::Foundry)return;
        auto add=[&](float h,u64 key){
            float phase=(key%1671)*Porter::period/1671.f;
            u32 id=u32(hash64(key+55726801))|8u;
            b.ch.porters.push_back({at(26.023f,h,0),float(c.bank),phase,id,unsigned(c.trade)});
        };
        add(y,b.ch.key);
        if(c.first()&&!c.bay)add(ground,b.ch.key+758);
    }
    void smithy(V wall,float tall,bool press){
        Basis face=Basis::along(-side());
        V p=wall+face.z*3.769f;
        auto pt=[&](float u,float y,float z){return p+face*V{u,y,z};};
        auto casing=[&](float u,float y,float z,float w,float h,float d,F f){
            b.clad(pt(u,y,z),{w,h,d},f,face);
        };
        // Each pair of work bays shares a chimney. A guarded die is fed
        // from one side, with an elevated walk over the other.
        float span=tall-1.468f;
        casing(0,.038f,-3.643f,12.334f,span-.031f,.261f,F::CastIron);
        casing(0,span,-2.743f,12.481f,.667f,2.046f,F::Copper);
        if(far())return;
        for(float k:{-1.f,1.f}){
            casing(5.948f*k,.027f,-.639f,.68f,span,3.828f,F::Zinc);
            for(float y:{.762f,6.46f,span-.954f})
                casing(5.946f*k,y,-.661f,.846f,.546f,4.215f,F::Copper);
        }
        if(press){
            double shift=c.bank<0?0:2.5;
            u32 tag=u32(hash64(b.ch.key+602837))|32u;
            DropForge tool{p,face,shift,tag};
            b.ch.presses.push_back(tool);
            casing(0,.001f,0,4.464f,1.239f,3.836f,F::Zinc);
            casing(0,1.239f,0,3.048f,.191f,3.118f,F::Copper);
            glow(pt(0,1.522f,.037f),{2.681f,.184f,2.662f},false,face);
            for(float k:{-1.f,1.f}){
                casing(2.342f*k,0,-.073f,.636f,9.736f,2.596f,F::CastIron);
                b.tube(pt(2.311f*k,.053f,1.363f),pt(2.311f*k,9.535f,1.363f),.251f,Kind::Pipe,Steam);
                casing(2.346f*k,6.92f,-.157f,.893f,.682f,3.781f,F::Copper);
            }
            casing(.09f,8.926f,-.214f,6.356f,2.317f,3.938f,F::Copper);
            casing(-4.1f,8.985f,.114f,2.365f,.712f,1.18f,F::CastIron);
            casing(0,11.243f,-.78f,4.853f,span-11.182f,2.744f,F::Zinc);
            casing(0,7.663f,0,2.932f,1.286f,2.756f,F::CastIron);
            constexpr float deck=DropForge::low+DropForge::lift;
            casing(DropForge::foot,deck-.449f,-1.746f,2.497f,.449f,3.491f,F::Zinc);
            casing(3.946f,deck-.449f,-.319f,2.688f,.449f,6.353f,F::Zinc);
            // Walk around the back of the ram from the ballast to the
            // valve bank. Keep the last tread clear of the moving load.
            casing(-.13025f,deck-.461f,-2.593f,5.4645f,.461f,1.798f,F::Plank);
            if(!near())return;
            for(int i=-4;i<=4;i++)
                b.tube(pt(i*.493f,1.183f,1.843f),pt(i*.493f,5.914f,1.843f),.056f,Kind::Pipe);
            casing(0,5.874f,1.854f,4.949f,.187f,.137f,F::Copper);
            casing(0,6.717f,.119f,4.227f,.343f,3.783f,F::CastIron);
            for(float k:{1.f,-1.f}){
                float u=DropForge::foot+k*1.091f;
                b.tube(pt(u,.061f,-.721f),pt(u,6.582f,-.721f),.108f,Kind::Pipe,Steam);
            }
            glow(pt(0,8.294f,1.398f),{2.544f,.336f,.239f},true,face);
        }else{
            // The neighbouring furnace has an arched charging mouth.
            float h=std::min(span-.884f,11.34f);
            casing(0,.024f,-.683f,9.371f,1.159f,4.33f,F::Zinc);
            for(float k:{-1.f,1.f}){
                casing(3.929f*k,1.183f,-1.253f,2.079f,h-1.f,3.279f,F::CastIron);
                b.tube(pt(4.428f*k,1.184f,.971f),pt(4.428f*k,span,.971f),.431f,Kind::Pipe,Steam);
            }
            vault({pt(0,3.133f,.433f),face},2.889f,h-3.133f,3.258f,F::Basalt,F::Copper);
            casing(0,h,-.938f,7.796f,span-h,3.261f,F::CastIron);
            casing(0,h-1.07f,-.317f,9.141f,.694f,4.875f,F::Copper);
            glow(pt(0,2.084f,-2.374f),{5.673f,1.84f,.614f},false,face);
            if(!near())return;
            b.prop(Monument::Furnace,pt(0,1.185f,.457f),face,span-1.45f,{9.77f,float(c.trade),0});
            for(float k:{-1.f,1.f}){
                beam(pt(2.166f*k,h-1.327f,.99f),pt(2.911f*k,h-4.177f,.571f),.286f,.449f,F::Zinc);
                glow(pt(3.748f*k,4.146f,.58f),{.31f,2.223f,.327f},false,face);
            }
        }
    }
    void fronts(){
        V normal=-side();
        Basis face=Basis::along(normal);
        F skin=c.trade==Concourse::Water?F::Zinc:F::Fired;
        Rng r{b.ch.key+23721};
        for(int level:{0,1}){
            float y=level?c.deck:ground;
            float top=level?c.arch:c.deck-.86f;
            // The sign hangs on a solid spandrel above the pass-through.
            vault({at(sill,y+4.946f,0),face},5.719f,6.78f,4.767f,skin,F::Plaster);
            block(sill,post,-5.719f,5.719f,y+11.726f,top,skin);
            for(float k:{-1.f,1.f}){
                float z=k*12.249f;
                if(c.trade==Concourse::Foundry&&!level){
                    smithy(at(sill,y,z),top-y,k*c.sign>0);
                    continue;
                }
                for(int n=0;n<2;n++){
                    V p=at(sill,y,z+(n-.5f)*6.193f);
                    if(c.trade!=Concourse::Foundry&&(r.chance(.74f)||n==level))
                        counter(p,normal,6.114f,n+(k<0?0:2)+level*4);
                    else{
                        b.clad(p+normal*.38f,{5.91f,5.77f,.766f},F::Wood,face);
                        b.prop(Monument::Shutter,p+normal*.763f,face,5.173f,{5.84f,0,0});
                        if(near()){
                            b.trough(p+normal*1.638f+face.x*1.11f,2.76f,1.162f,.816f,face,.834f,.793f);
                            glow(p+normal*1.024f+Y*5.422f,{2.43f,.234f,.437f},true,face);
                        }
                    }
                }
                // A string course and a lodging house sit above the row.
                deck(sill-3.819f,sill,z-6.419f,z+6.419f,y+6.943f,.734f,F::Copper);
                deck(sill-1.724f,sill,z-6.384f,z+6.384f,top-.541f,.857f,F::Plaster);
                if(far())continue;
                for(float u:{sill-1.877f,sill-.18f}){
                    block(u-.324f,u+.317f,k*19.022f,k*20.712f,y,top,F::CastIron);
                    for(float h:{.77f,6.52f,top-y-1.79f})
                        block(u-.64f,u+.671f,k*18.681f,k*21.06f,y+h-.322f,y+h+.368f,F::Plaster);
                }
                V jamb=at(sill-.416f,y,k*5.977f);
                b.clad(jamb,{.716f,6.297f,.916f},F::Plaster);
                b.clad(jamb,{1.12f,1.136f,1.274f},F::CastIron);
                glow(jamb+Y*4.877f+normal*.74f,{.483f,1.13f,.617f},false,face);
                if(!near())continue;
                for(int n=0;n<3;++n){
                    float height=top-y-8.417f;
                    V p=at(sill,y+6.943f,z+(n-1)*4.151f);
                    b.prop(Monument::Lightwell,p,face,height,{4.081f,float(c.trade),float(n)});
                }
                for(float brace:{-6.16f,0.f,6.16f}){
                    V joint=at(sill,y+6.943f,z+brace);
                    beam(joint+normal*.18f-Y*3.18f,joint+normal*3.463f-Y*.724f,.147f,.185f,F::Wood);
                }
                V bed=at(sill-3.143f,y+6.943f,z);
                b.trough(bed,5.647f,1.034f,.863f,face,2.213f,1.059f);
                b.railing(bed+normal*.57f+face.x*3.f,bed+normal*.57f+face.x*6.122f,.967f);
                b.railing(bed+normal*.57f-face.x*3.f,bed+normal*.57f-face.x*6.122f,.967f);
                b.prop(Monument::Shutter,at(sill,y,k*23.196f),face,5.67f,{4.126f,0,0});
                V window=at(sill,y+6.68f,k*23.216f);
                b.prop(Monument::Lightwell,window,face,top-y-7.991f,{4.141f,float(c.trade),float(level)});
            }
            if(!far()){
                V p=at(sill,y+13.49f,0);
                block(sill-.991f,sill,-7.119f,7.119f,p.y-1.678f,p.y+1.68f,F::CastIron);
                b.prop(Monument::Gable,p+normal*.991f,face,3.224f,{14.071f,float(c.trade),float(level)});
            }
            if(near()){
                V sky=at(sill+2.127f,y+10.417f,0);
                glow(sky,{2.442f,.413f,1.04f},false,face);
                for(float k:{-1.f,1.f}){
                    glow(at(sill+2.38f,y+3.45f,k*5.579f),{2.681f,.337f,.473f},true);
                }
            }
        }
    }
    float roofSide()const{return c.first()?-1.f:c.key%2?1.f:-1.f;}
    float roofWidth()const{return std::min(6.714f,depth(upper+2.28f,roofSide())-end-.34f);}
    static constexpr float footway=39.74f;
    void laundryWalk(){
        // The service lane above the lifts carries washing and produce
        // between adjacent courts. Only the south block owns the span.
        if(!goes(-1))return;
        Cell next=b.ch.id-CZ;
        Borough owner{next,b.seed,b.level};
        Bazaar remote(owner,Concourse::plan(next,b.seed));
        Frame3 across=Fold::frame(b.ch.id,next);
        V a=at(footway,upper,-end-(roofSide()<0?roofWidth():0));
        V d=across.point(remote.at(footway,remote.upper,end+(remote.roofSide()>0?remote.roofWidth():0)));
        V normal=norm(Y+across.b.y);
        float run=len(reject(d-a,normal));
        if(fabsf(dot(d-a,normal))>run*.731f)return;
        float arm=run*.186f;
        int n=far()?6:b.broad()?10:20;
        Road lane=Road::curved(a,a-Z*arm,d+across.b.z*arm,d,5.687f,.624f,
                               Kind::Bend,pavingMarks(),n);
        if(!far()){
            for(float k:{-1.f,1.f}){
                float edge=k*(lane.half-.145f);
                V last={},heel={};
                for(int j=0;j<=n;j+=2){
                    auto &axis=lane.points[j];
                    V top=axis.point(edge,.947f);
                    V seat=axis.point(edge,-.927f);
                    if(j>0){
                        beam(heel,seat,.307f,.652f,F::Copper);
                        if(near())beam(last,top,.096f,.127f,F::Wood);
                    }
                    if(near()){
                        beam(axis.point(edge,-.166f),top,.152f,.123f,F::Wood,X);
                        if(j%6==2)glow(top+axis.b.y*.154f,{.193f,.22f,.202f},k<0,axis.b);
                    }
                    last=top;heel=seat;
                }
            }
        }
        b.ch.roads.push_back(std::move(lane));
    }
    // Between the gable and the edge of the terrace, the nursery
    // trains flat trees against wires where they can catch the sun.
    // The returning side of the house keeps a clear path to the lift.
    void orangery(float s,float breadth){
        float mid=s*(end+breadth*.5f),half=breadth*.5f-.424f;
        bool enclosed=c.roof!=Concourse::Court;
        Rng r{c.key+22971};
        int count=4+r.pick(3);
        float pitch=34.78f/count;
        float wall=enclosed?5.816f:4.893f;
        auto root=[&](float u,float k){return at(u,upper,mid+half*k);};
        auto peak=[&](float u){return root(u,0)+Y*(wall+1.764f);};
        for(float k:{1.f,-1.f}){
            V sill=root(.311f,k)+Y*wall;
            beam(sill,root(35.127f,k)+Y*wall,.344f,.482f,F::Wood);
            if(enclosed&&k>0)beam(peak(0),peak(35.211f),.234f,.396f,F::Copper);
            for(int j=0;j<=count;j++){
                float u=.32f+pitch*j;
                V foot=root(u,k);
                V eave=foot+Y*wall;
                block(u-.153f,u+.153f,foot.z-.167f,foot.z+.167f,upper,upper+wall,F::CastIron);
                if(enclosed)beam(eave,peak(u),.291f,.497f,F::Wood);
                else if(k>0)beam(eave,root(u,-1)+Y*wall,.236f,.288f,F::Wood);
                if(j==count)continue;
                float x=u+.5f*pitch;
                if(enclosed&&((j+int(k<0)+int(c.bank<0))%3||j==0))
                    beam(root(x,k)+Y*wall,peak(x),pitch-.071f,.147f,F::Skylight);
                if(far())continue;
                V cap=root(x,k)+Y*wall;
                for(float a:{1.f,-1.f}){
                    V joint=cap+side()*(a*(pitch*.5f-.114f));
                    beam(joint-Y*1.143f,joint-side()*(a*1.542f)-Y*.1f,.169f,.186f,F::Copper);
                }
                if(!near())continue;
                if(k==s&&j%2==0){
                    V p=cap-Z*(k*.777f)-Y*1.711f;
                    beam(cap,p+Y*.693f,.084f,.091f,F::Copper);
                    b.prop(Monument::Lantern,p,{},1.553f,{0,float(c.trade),0});
                    glow(p,{.317f,.732f,.312f});
                }
                if(!enclosed)b.prop(Monument::Vine,cap,Basis::along(-Z*k),1.172f,{pitch-.384f,0,0});
                if(j==0&&k!=s)continue;
                if(j>0&&k*c.bank>0&&j%3==2)continue;
                V box=root(x,k)-Z*(k*.387f);
                Basis face=Basis::along(-Z*k);
                float rise=r.range(.647f,.921f);
                b.trough(box,pitch-1.257f,1.296f,rise,face,0,.311f);
                for(float v:{1.458f,2.384f,3.611f}){
                    V p=cap-Y*(wall-v);
                    b.tube(p-side()*(pitch*.5f),p+side()*(pitch*.5f),.029f,Kind::Pipe,Branch);
                }
                V soil=box+Y*rise;
                float height=r.range(2.814f,3.579f);
                b.tube(soil-Y*.046f,soil+Y*(height*.747f),.114f,Kind::Trunk);
                b.prop(Monument::Citrus,soil,face,height,{pitch-1.1f,0,0});
            }
        }
        if(enclosed){
            b.ch.halls.push_back({at(17.664f,upper+wall*.47f,mid),{17.699f,wall*.59f,half+.4f},
                              {.288f,.219f,.127f},.553f,at(14.77f,upper,mid),0,false,false,1});
        }
    }
    void crest(){
        // A terrace wraps around the outside of the roof. The narrowest
        // inside turn still admits a pedestrian connection above the rails.
        float s=roofSide(),breadth=roofWidth();
        deck(0,first,s*end,s*(end+breadth),upper,1.21f,c.trade==Concourse::Water?F::Shale:F::Plank);
        if(!far()){
            beam(at(0,upper-1.773f,s*(end+breadth*.47f)),at(first,upper-1.773f,s*(end+breadth*.47f)),.841f,1.352f,F::Copper);
            beam(at(35.f,upper-12.24f,s*24.148f),at(21.126f,upper-1.98f,s*(end+breadth*.471f)),.817f,1.136f,F::CastIron);
        }
        if(c.trade==Concourse::Citrus&&breadth>=4.718f){orangery(s,breadth);return;}
        if(near()){
            b.railing(at(.16f,upper,s*(end+breadth-.253f)),at(35.61f,upper,s*(end+breadth-.253f)),.936f);
            b.railing(at(7.617f,upper,s*(end+.179f)),at(31.66f,upper,s*(end+.179f)),.925f);
        }
    }
    // Give someone coming round the leading carriage enough paving to
    // turn off the tram stop onto the neighbouring bank without jumping.
    void curb(int k,bool full){
        auto id=b.ch.id;
        float edge=depth(ground,float(k));
        bool bend=Fold::turn(id,k)!=0;
        float line=bend?edge-b.aisle(k<0?id:id+CZ,b.seed):edge;
        float start=full?rim(float(k)):end;
        float inset=width();
        constexpr float span=15.973f;
        if(line<start)return;
        if(line-start>.002f)deck(inset,inset+span,k*start,k*line,ground,1.342f,F::Fired);
        if(bend)b.roundEdge(k,x(inset+span*.5f),span*.5f,1.342f,Avenue|Main);
        if(!far()&&line-start>.43f){
            V post=at(inset+span-.639f,ground-1.775f,k*(start+.266f));
            V knee=at(inset+.66f,ground-1.772f,k*(line-.174f));
            beam(knee-Y*6.68f,post,.863f,1.527f,F::CastIron);
            beam(post,knee,1.226f,1.216f,F::Copper);
        }
    }
    float rim(float k)const{
        return std::min({31.831f,depth(ground,k)-1.424f,
                         b.streetEdge(b.ch.id,int(k))-b.aisle(k<0?b.ch.id:b.ch.id+CZ,b.seed)});
    }
    // Fresh goods can come in at rail level from the side streets.
    // Leave the quay open at both ends, including the very last bay.
    void deliveryLane(float k,bool through){
        float reach=through?80.f:back;
        float rim=this->rim(k);
        F stone=c.trade==Concourse::Water?F::Warm:c.trade==Concourse::Citrus?F::Terrazzo:F::Zinc;
        deck(width(),reach,k*end,k*rim,ground,1.137f,stone);
        if(far())return;
        float z=(end+rim)*.5f;
        V left=at(width(),ground-1.687f,k*z);
        V right=at(reach,ground-1.687f,k*z);
        beam(left,right,1.122f,1.341f,F::CastIron);
        float bottom=b.bottomAt(-83.783f,int(k),z+1.53f);
        for(float u:{24.617f,47.182f,68.527f}){
            block(u-1.189f,u+1.189f,k*(z-1.216f),k*(z+1.216f),bottom,ground-1.745f,F::Fired);
            for(int j:{-1,1})beam(at(u,ground-7.476f,k*z),at(u+j*6.529f,ground-1.852f,k*z),
                                   .808f,.932f,F::Copper);
        }
        if(!near())return;
        if(!through)b.railing(at(reach-.13f,ground,k*(end+.112f)),at(reach-.13f,ground,k*(rim-.128f)),.917f);
        for(float u:{18.738f,42.671f,62.228f}){
            V p=at(u,ground,k*(rim-.15f));
            b.railing(p-side()*6.518f,p+side()*6.514f,.887f);
            b.lamp(at(u,ground,k*(rim-.574f)),-k*Z,3.305f,5.714f);
        }
        for(int i=0;i<3;i++){
            float x=first+4.37f+i*7.815f;
            V p=at(x,ground,k*25.289f);
            Basis front=Basis::along(k*Z);
            b.prop(Monument::Shutter,p,front,5.615f,{6.725f,0,0});
            b.clad(p+Z*(k*.894f)+Y*5.76f,{7.236f,.237f,2.275f},i==1?F::Copper:F::Wood,front);
            glow(p+Z*(k*1.485f)+Y*5.524f,{3.74f,.164f,.231f},i==1);
            if(i!=1)b.trough(p+Z*k*.718f,4.926f,1.216f,.699f,front,0,.78f);
        }
    }
    template<class Town>void district(Town& land){
        make();
        fronts();
        deliveries();
        lowtown();
        steps();
        stairCourt();
        crest();laundryWalk();
        Waterworks{*this,upper}.build();
        V foot=at(first+LiftCar::width*.5f+.062f,(b.ch.key&8)?cellar:ground,c.bank*8.148f);
        land.elevator(foot,upper-foot.y,Basis::along(-Z*c.bank),float(b.ch.key%132)*.247f,cellar-6.72f);
    }
};
} // namespace gs
