#pragma once
#include "catchment.hpp"
#include "stonework.hpp"

namespace gs {

// The railway crosses a salt seam. Both banks take the same survey from
// the track, even when one half is still outside the detailed neighbourhood.
struct SaltCut:Stonework {
    struct Seam {
        Cell rail{};
        u64 key=0;
        float hand=1,reverse=1,roof=0,deck=0,bay=0;
        bool primary=false;
        explicit operator bool()const{return roof!=0;}
    } seam;
    int works()const{return seam.primary?0:1+int((seam.key>>31)%5);}
    static constexpr float gateLo=23.381f,gateHi=28.557f;
    static Seam measure(Cell id,u64 seed){
        int bank=imod(id.x,5);
        if(bank>1||id.y)return {};
        Cell rail=id-Cell{bank,0,0};
        bool first=rail==Cell{0,0,-2};
        u64 key=hashCell(rail,seed+349164);
        if(!first){
            // Leave air between seams. The river mouth, approach to the
            // baths and the long skyline turn are independent landmarks.
            if(!imod(rail.z,4)||(rail.x==0&&rail.z>=-11&&rail.z<=5))return {};
            if((key%17)>1||hashCell(rail-CZ,seed+349164)%17<2)return {};
            for(Cell c:{rail,rail+CX}){
                if(Catchment::cut(c,seed)||Weir::landing(c,seed)||Borough::yard(c,seed))return {};
            }
            for(int sign:{-1,1})
                if(Fold::side(rail,sign,46.f)<34.61f||Fold::side(rail,sign,-16.f)<32.84f)return {};
        }
        Rng r{key};
        return {rail,key,bank?1.f:-1.f,first||r.chance(.5f)?1.f:-1.f,first?41.36f:r.range(35.74f,43.89f),
            first?16.68f:r.range(14.64f,17.841f),r.range(2.18f,4.61f),first};
    }
    static constexpr float grade=Borough::street,hub=-5.6f,half=4.046f;
    static constexpr float rim=27.78f,outer=29.876f;
    static constexpr float aperture=11.88f,door=-22.356f,crossing=23.41f;
    float x(float u)const{return seam.hand*(u-40);}
    V p(float u,float y,float z)const{return {x(u),y,seam.reverse*z};}
    V in()const{return X*seam.hand;}
    V forward()const{return Z*seam.reverse;}
    bool left()const{return seam.hand<0;}
    void block(float start,float end,float front,float back,float low,float high,F f){
        V a=p(start,low,front),c=p(end,high,back);
        b.clad({(a.x+c.x)*.5f,low,(a.z+c.z)*.5f},{end-start,high-low,back-front},f);
    }
    void floor(float a,float k,float c,float d,float y,float h,F f){
        block(a,k,c,d,y-h,y,f);
    }
    void skin(V a,V q,V r,V s,F ink,bool flip=false){
        if((seam.hand!=seam.reverse)!=flip)quad(a,s,r,q,ink);
        else quad(a,q,r,s,ink);
    }
    // Start at the roof centre, follow the soffit, then follow the seam
    // down to the floor. The end points of the profile are never perturbed.
    static constexpr float station[]={0,6.12f,14.182f,23.871f,30.82f,38.89f,45.76f,52.12f,57.43f,61.58f,65.17f,67.62f};
    static constexpr float cut[]={-rim,-23.931f,-21.574f,-17.041f,-12.619f,-7.613f,-1.593f,3.988f,10.371f,14.226f,19.68f,24.49f,rim};
    static constexpr int last=int(std::size(station))-1,rows=int(std::size(cut))-1;
    V roof(int j,int k)const{
        float u=station[j],z=cut[k],h=seam.roof;
        // Both sides of the hatch have level stone thresholds.
        if(j>3&&k>0&&k<rows){
            float wave=sinf(.18f*u+seam.bay+.121f*z)+.483f*cosf(z*.35f-.165f*u);
            h+=wave*ease(23.f,55.f,u)*2.196f;
        }
        return p(u,h,z);
    }
    V bore(int j,int k)const{
        constexpr float loss[]={5.09f,4.752f,5.092f,5.333f,5.743f,8.172f,12.585f,16.62f,22.494f};
        float z=cut[k],u=station[j];
        float level=j==last?grade:j==10?-3.08f:j==9?8.13f:seam.roof-loss[j];
        float phase=.487f*seam.bay;
        float bend=cosf(z*.168f+u*.28f+phase);
        float scale=ease(0.f,32.f,u);
        float shade=sinf(u*.531f-z*.358f+phase)+.31f*cosf(z*.74f)+.36f*bend;
        if(j>3&&k&&k<rows)u+=seam.hand*scale*bend*.886f;
        if(j<last)level+=.814f*shade*scale+.627f*cosf(.217f*z+phase);
        return p(u,level,z);
    }
    void cavern(){
        // The negative space over the long stair is cut out of both skins
        // of the rock. The rest of the top is a continuous, runnable ridge.
        for(int k=0;k<rows;k++)for(int j=0;j<last;j++){
            bool hatch=j==2&&k>=2&&k<6;
            V a=bore(j,k),q=bore(j+1,k),r=bore(j+1,k+1),s=bore(j,k+1);
            V A=roof(j,k),Q=roof(j+1,k),R=roof(j+1,k+1),S=roof(j,k+1);
            if(!hatch){
                skin(a,q,r,s,F::Halite);
                skin(A,Q,R,S,F::StoneCap,true);
            }else{
                skin(a,A,S,s,F::Halite);
                skin(q,r,R,Q,F::Halite);
                if(k==2)skin(a,q,Q,A,F::Halite);
                if(k==5)skin(s,S,R,r,F::Halite);
            }
        }
        // Fractured outer wall. Keep it shy of the next parcel so two
        // cuts can never leave a double skin at a district seam.
        for(int k=0;k<rows;k++){
            V A=roof(last,k),Q=roof(last,k+1);
            V c=p(73.348f,grade,cut[k]),d=p(73.348f,grade,cut[k+1]);
            V C=p(73.348f,seam.roof-5.47f,cut[k]),D=p(73.348f,seam.roof-5.47f,cut[k+1]);
            skin(A,Q,D,C,F::StoneCap);
            skin(c,C,D,d,F::Halite);
        }
    }
    // End walls close the section right up to the stone lip. There is no
    // second face under them on either end of the irregular shell.
    void portals(){
        for(int s:{-1,1}){
            float a=s<0?-outer:rim,c=s<0?-rim:outer;
            float cap=seam.roof;
            // One continuous semicircle spans the rails. The pedestrian
            // tunnels sit high enough in the abutments to cross a train.
            if(left()){
                V normal=forward()*float(s);
                vault({p(0,-7.38f,outer*s),Basis::along(normal)},aperture,cap+7.38f,outer-rim,F::Halite,F::Salt);
            }
            if(seam.primary&&s==1){
                block(aperture,gateLo,a,c,grade,cap,F::Halite);
                block(gateHi,30.645f,a,c,grade,cap,F::Halite);
                block(gateLo,gateHi,a,c,grade,seam.deck,F::Halite);
                block(gateLo,gateHi,a,c,seam.deck+6.87f,cap,F::Halite);
            }else block(aperture,30.645f,a,c,grade,cap,F::Halite);
            block(30.645f,48.238f,a,c,grade,hub,F::StoneCap);
            block(30.645f,48.238f,a,c,hub+8.151f,cap,F::Halite);
            block(48.238f,73.348f,a,c,grade,cap,F::Halite);
            float lip=a<0?a-3.961f:c;
            floor(30.645f,48.238f,lip,lip+3.961f,hub,1.187f,F::Warm);
            if(b.broad())continue;
            for(float u:{30.981f,47.978f}){
                V jamb=p(u,hub,.5f*(a+c));
                b.clad(jamb,{.778f,8.152f,c-a+.784f},F::Glazed);
                b.bar(jamb+forward()*(s*1.027f)-Y*3.68f,jamb+forward()*(4.869f*s)-Y*1.096f,
                      .528f,.661f,Kind::Girder,Bay);
            }
            b.clad(p(39.419f,hub+7.91f,.5f*(a+c)),{18.418f,.843f,c-a+.832f},F::Glazed);
            // Three offset horizontal cuts, each showing a line of the
            // old survey behind the bright ceramic lintel.
            for(int i=0;i<3;i++){
                float y=6.611f+i*3.34f;
                float length=lerp(34.16f,47.86f,smooth((i+.565f)/3));
                V at=p(36.696f,y,s*(rim-.154f));
                b.clad(at,{length,1.448f,.452f},i==0?F::Onyx:F::Indigo);
                for(int j=-3;j<=3;j++){
                    V q=at+in()*(length/7*j)-forward()*(s*.297f)+Y*.746f;
                    b.box(q,{length/7-.463f,.345f,.167f},Kind::Lamp,Shelter|Branch|(i==0?Plain:Reverse));
                }
            }
        }
    }
    void platforms(){
        float h=seam.deck;
        float start=Borough::avenueWidth(seam.rail);
        // The low concourse starts at the tram shoulder. No pillar or
        // handrail enters the two running lanes beside the vehicles.
        floor(start,73.348f,-outer,outer,grade,4.561f,F::Basalt);
        block(16.35f,73.348f,-outer,outer,-91.47f,grade-4.561f,F::Halite);
        flight(p(12.694f,grade,0),p(31.384f,hub,0),5.839f,forward());
        floor(31.384f,59.27f,-7.56f,4.31f,hub,1.07f,F::Stucco);
        floor(31.384f,48.238f,4.31f,rim,hub,.832f,F::Stucco);
        floor(31.384f,48.238f,-rim,-7.56f,hub,.931f,F::Stucco);
        // Exchange sidings. One crosses just above the train and the
        // other runs high in the salt, looking down through two storeys.
        floor(0,31.384f,door-3.88f,door+3.88f,hub,1.172f,F::Warm);
        floor(0,28.682f,18.926f,rim,h,1.217f,F::Stucco);
        // A five metre inner passage climbs around the perimeter of the
        // old cutting. Each landing is also a destination on its own.
        flight(p(53.684f,hub,4.31f),p(53.684f,half,20.332f),5.63f,in());
        floor(50.834f,58.728f,20.332f,26.882f,half,1.12f,F::Wood);
        flight(p(50.834f,half,crossing),p(28.682f,h,crossing),5.496f,forward());
        flight(p(19.187f,h,18.926f),p(19.187f,seam.roof,-21.574f),5.296f,-in());
        for(float z:{-20.32f,17.478f}){
            block(39.514f,46.314f,z-3.928f,z+4.663f,grade,hub-(z<0?.931f:.832f),F::Basalt);
            V shoulder=p(42.781f,hub-3.31f,z);
            V cap=shoulder+Y*2.72f;
            b.bar(shoulder,cap+forward()*7.04f,.959f,.97f,Kind::Girder,Steam);
            b.bar(shoulder,cap-forward()*7.04f,.959f,.97f,Kind::Girder,Steam);
        }
        block(31.624f,55.171f,-3.239f,3.07f,grade,hub-1.07f,F::Glazed);
        block(52.894f,58.278f,21.52f,25.162f,grade,half-1.12f,F::Basalt);
        for(float z:{crossing,door}){
            float level=z==door?hub:h;
            block(14.351f,17.782f,z-2.34f,z+2.244f,grade,level-(z<0?1.172f:1.217f),F::Indigo);
            for(int side:{-1,1}){
                b.bar(p(16.19f,level-6.39f,z),p(16.19f+side*8.32f,level-1.329f,z),.945f,1.148f,Kind::Girder,Steam);
            }
        }
        // Two long hangers carry the day stair over the lower crossing.
        for(float z:{14.112f,5.48f}){
            float height=lerp(h,seam.roof,(18.926f-z)/40.5f);
            V u=p(15.849f,height-.77f,z),v=p(22.515f,height-.77f,z);
            b.bar(u,v,.611f,.494f,Kind::Girder,Spine);
            b.tube(u,p(15.849f,seam.roof-2.46f,z),.131f,Kind::Pipe,Steam);
            b.tube(v,p(22.515f,seam.roof-2.46f,z),.131f,Kind::Pipe,Steam);
        }
        b.ch.hub=p(43.22f,hub,0);
        if(b.broad())return;
        // Air forced up through the old shaft relieves the runner's
        // weight, with the same source and grate as the street plenums.
        V bleed=b.ch.hub+Y*.034f;
        b.tube(bleed-Y*.42f,bleed,4.17f,Kind::Vent,Lift);
        b.ch.fields.push_back({bleed,4.12f,7.41f,1});
        for(int side:{-1,1}){
            V f=b.ch.hub+forward()*(side*4.624f);
            b.clad(f,{1.13f,.731f,.546f},F::Onyx);
            b.box(f+Y*.778f,{.836f,.093f,.396f},Kind::Lamp,Shelter);
            for(float z:{door+3.713f*side,crossing+3.962f*side}){
                float y=z<0?hub:h;
                b.railing(p(.268f,y,z),p(z>0?15.716f:17.78f,y,z),.913f);
            }
        }
        b.railing(p(14.399f,seam.roof,-21.244f),p(14.399f,seam.roof,-1.99f),.903f);
        b.railing(p(23.672f,seam.roof,-21.244f),p(23.672f,seam.roof,-1.99f),.903f);
        b.railing(p(31.563f,hub,4.624f),p(31.563f,hub,26.977f),.857f);
        b.railing(p(31.563f,hub,-18.071f),p(31.563f,hub,-4.231f),.857f);
        b.railing(p(58.883f,hub,-7.371f),p(58.883f,hub,3.894f),.89f);
    }
    void incline(){
        // Salt carts take the sloping return, which curves behind the
        // lower entrance stair. The turn and the camber vary by bank.
        float a=door+3.88f,d=18.926f;
        float rise=seam.deck-hub;
        float u=25.084f,k=left()?seam.bay:1.61f-.78f*seam.bay;
        V start=p(u,hub,a),finish=p(u,seam.deck,d);
        Road curve;
        curve.half=2.33f;curve.thick=1.09f;
        curve.marks=Side|Bay;
        int n=b.broad()?10:32;
        for(int i=0;i<=n;i++){
            float t=float(i)/n;
            float bow=sinf(t*pi),edge=cosf(t*pi);
            float x=u+k*sq(bow);
            V here=p(x,hub+rise*t,lerp(a,d,t));
            V along=forward()*(d-a)+Y*rise+in()*(tau*k*bow*edge);
            Basis frame=Basis::along(along).turn(norm(along),seam.hand*.082f*bow);
            curve.points.push_back({here,frame});
        }
        curve.points.front().p=start;curve.points.back().p=finish;
        curve.finish();
        // The inclined walk connects to the viewing floor through
        // the open rail at each end, clear of both day stairs.
        for(int i=0;i<n;i+=2){
            V q=curve.points[i].point(1.957f,-.981f);
            V q2=curve.points[i+2].point(1.957f,-.981f);
            b.bar(q,q2,.379f,.511f,Kind::Girder,Steam);
            if(!b.broad()&&i%10!=6){
                V p=curve.points[i].point(-2.163f,0);
                V r=curve.points[i+2].point(-2.163f,0);
                b.bar(p+Y*.831f,r+Y*.831f,.114f,.138f,Kind::Rail);
                b.tube(p,p+Y*.818f,.055f,Kind::Pipe,Branch);
            }
        }
        b.ch.roads.push_back(std::move(curve));
        for(int i:{-1,1}){
            V base=p(31.579f,hub-.78f,i*7.451f);
            V pick=p(u+k*.616f,hub+rise*(i<0?.31f:.69f)-1.146f,i*7.451f);
            b.bar(base,pick,.461f,.715f,Kind::Girder,Spine);
        }
    }
    void lights(){
        if(b.broad())return;
        Rng rng{b.ch.key+19742};
        for(int i=0;i<21;i++){
            float t=(i+.385f)/21.f;
            float z=lerp(-19.36f,17.47f,t);
            float u=7.684f+3.547f*sinf(2*pi*t+seam.bay)+.696f*cosf(t*tau*5.63f);
            float low=lerp(2.41f,21.85f,sq(sinf(t*4.231f+seam.hand*seam.bay)));
            float length=rng.range(1.358f,3.146f);
            V q=p(u,low,z);
            float w=rng.range(.347f,.643f);
            b.tube(q+Y*length,p(u,seam.roof-2.226f,z),.031f,Kind::Pipe,Branch|Reverse);
            b.box(q+Y*(length*.5f),{w,length,w},Kind::Lamp,Shelter|Branch|(i%4?Reverse:Plain));
            b.clad(q+Y*length,{w+.02f,.216f,w+.02f},F::Onyx);
            b.clad(q-Y*.151f,{w+.035f,.151f,w+.035f},F::Glazed);
        }
        // Hooks above the mineral baths double as handholds.
        for(int i=0;i<3;i++){
            if(!gardenBank()&&i==1)continue;
            V q=p(32.571f+5.152f*i,hub,7.86f);
            b.lamp(q,forward(),3.628f,5.764f);
        }
    }
    bool gardenBank()const{return left()==(seam.primary||seam.key%2==0);}
    void cutter(){
        // The gangway widens into a servicing dock part way up the main
        // stair. A second flight climbs from the lower room at the far end.
        float mid=34.176f,w=6.376f;
        auto atStep=[&](float u){
            return lerp(seam.deck,half,(u-28.682f)/(50.834f-28.682f));
        };
        float y=atStep(mid);
        float first=mid-.5f*w,last=mid+.5f*w;
        float far=45.742f;
        float z0=15.119f,z1=crossing-2.748f;
        float low=-20.41f,high=-13.577f;
        floor(first,far,9.024f,z0,y,1.17f,F::Wood);
        floor(31.677f,far,low,high,y,1.17f,F::Wood);
        flight(p(36.86f,hub,16.88f),p(36.86f,y,high),4.617f,-in());
        // Lose the crossfall gradually while turning off the day stair.
        constexpr int n=6;
        for(int i=0;i<n;i++){
            float a=lerp(first,last,float(i)/n),c=lerp(first,last,float(i+1)/n);
            V A=p(a,y,z0),B=p(a,atStep(a),z1);
            V C=p(c,atStep(c),z1),D=p(c,y,z0);
            V v=Y*.917f;
            skin(A,B,C,D,F::Glazed);
            skin(A-v,D-v,C-v,B-v,F::Basalt);
            if(!i)skin(A,A-v,B-v,B,F::Glazed);
            if(i==n-1)skin(C,C-v,D-v,D,F::Glazed);
        }
        for(float z:{-19.84f,14.643f}){
            V a=p(44.16f,hub,z);
            b.bar(a,p(44.16f,y-1.157f,z),1.078f,1.426f,Kind::Girder,Bay);
            b.bar(a+Y*7.08f,p(34.336f,y-1.159f,z),.79f,1.312f,Kind::Girder,Spine);
        }
        // Work face, chain bed and outriggers. The rail ends at a pair of
        // buffers outside the full sweep of the teeth.
        block(59.476f,65.51f,-22.21f,19.494f,y-6.62f,y+1.43f,F::Halite);
        for(float u:{48.358f,52.12f}){
            V a=p(u,y-3.334f,-21.677f),c=p(u,y-3.334f,19.733f);
            b.bar(a,c,.683f,.519f,Kind::Girder,Steam);
            b.bar(a-Y*.746f,c-Y*.746f,.984f,.973f,Kind::Girder,Bay);
        }
        for(int i=0;i<=6;i++){
            float z=-20.534f+i*6.51f;
            V q=p(47.206f,y-5.068f,z);
            b.bar(q,q+in()*12.572f,.973f,1.008f,Kind::Girder,Spine);
            b.bar(q+in()*.89f,p(62.24f,y-10.387f,z),.832f,.947f,Kind::Girder,Steam);
        }
        if(b.broad())return;
        b.railing(p(first,y,9.153f),p(far-.174f,y,9.153f),.89f);
        b.railing(p(last+.1f,y,z0-.141f),p(far-.168f,y,z0-.141f),.947f);
        b.railing(p(31.842f,y,low+.19f),p(far-.187f,y,low+.19f),.962f);
        b.railing(p(39.51f,y,high-.166f),p(far-.184f,y,high-.166f),.875f);
        for(float z:{-16.995f,12.07f}){
            V q=p(far-.283f,y+.009f,z);
            b.box(q,{.263f,.035f,5.184f},Kind::Lamp,Shelter|Branch);
            b.unit(p(41.198f,y,z+1.627f),{2.5f,.862f,1.124f},Kind::Load,Steam);
        }
        Basis axes{in(),Y,Z*seam.hand};
        b.ch.cutters.push_back({p(50.246f,y,-1.37f),axes,
            0x61000000u|(u32(hash64(b.ch.key+9621))&0x00fffff0u),float(b.ch.key%419)*.043f});
    }
    void yard(){
        // Shallow stepped pools on one bank. Timber sorting bins for
        // the recovered salt occupy the same space above the other.
        bool water=gardenBank();
        Rng rng{b.ch.key+26239};
        for(int i=0;i<4;i++){
            float z=-23.118f+5.28f*i;
            float u=rng.range(55.681f,57.428f);
            float width=rng.range(9.78f,12.58f);
            float top=grade+.47f+1.331f*i;
            F cover=water?F::Glazed:F::Wood;
            block(u-.5f*width,u+.5f*width,z-2.626f,z+2.626f,grade,top,cover);
            if(water)b.box(p(u,top+.106f,z),{width-.354f,.212f,4.981f},Kind::Channel);
            else{
                block(u-.5f*width+.292f,u+.5f*width-.292f,z-2.387f,z+2.387f,top,top+.336f,F::StoneCap);
                if(!b.broad()){
                    for(int j=0;j<4;j++){
                        V bin=p(u-.31f*width+width*.197f*j,top+.336f,z);
                        b.clad(bin,{.596f,.137f,4.36f},F::Wood);
                        if(rng.chance(.45f))b.unit(bin+Y*.137f,{1.667f,1.246f,1.531f},Kind::Load);
                    }
                }
            }
            if(b.broad())continue;
            for(float s:{-1.f,1.f}){
                V end=p(u+s*(width*.5f-.182f),top,z);
                b.clad(end,{.383f,.623f,5.229f},F::Stucco);
            }
        }
        for(float z:{-20.471f,.168f,15.371f}){
            V q=p(63.239f,grade,z);
            if(water){
                b.trough(q,7.291f,2.846f,1.081f,Basis::along(-in()),4.183f,1.841f);
                b.tree(q+Y*1.043f,rng.range(10.576f,15.48f),z<1);
            }else{
                // Vertical hoppers seat directly in the rock.
                float top=rng.range(11.4f,16.f);
                b.tube(q,q+Y*top,2.85f,Kind::Tank,Steam);
                b.tube(q+Y*(top-1.434f),q+Y*(top+2.36f),1.914f,Kind::Pipe,Steam);
            }
        }
        if(b.broad())return;
        for(float z:{-20.73f,12.781f}){
            V edge=p(46.872f,hub,z);
            b.trough(edge,z<0?9.462f:8.014f,1.895f,.621f,Basis::along(in()),5.337f,.695f);
            b.tree(edge+Y*.579f,rng.range(6.327f,z<0?10.352f:8.726f),water);
        }
        // Broad landings support the tools that cut the seam.
        for(int i=0;i<2;i++){
            float z=21.743f+i*3.838f;
            b.unit(p(57.112f,half,z),{2.072f,1.424f,1.876f},Kind::Load);
        }
        for(float z:{-19.441f,20.176f}){
            V base=p(10.77f,grade,z);
            b.tube(base,p(10.77f,z<0?hub-1.155f:seam.deck-1.195f,z),.326f,Kind::Pipe,Steam);
        }
    }
    void join(){
        // The works and the rainwell both open onto the upper sampling
        // level. The dye carts transfer below it through a second door.
        float u=.5f*(gateLo+gateHi),width=gateHi-gateLo;
        float end=left()?47.98f:48.75f;
        V start=p(u,seam.deck,outer),finish=p(u,16.64f,end);
        b.plank(start,finish,width,1.138f,Kind::Plate,Side|Bay);
        if(left())flight(p(40.692f,hub,outer+3.961f),p(40.692f,-1.f,42.19f),5.573f,-X);
        else flight(p(40.692f,grade,end),p(40.692f,hub,outer+3.961f),5.573f,X);
        if(b.broad())return;
        for(float side:{-1.f,1.f}){
            V lateral=X*(side*(width*.5f-.157f));
            b.railing(start+lateral,finish+lateral,.938f);
            b.bar(start+lateral-Y*7.883f,lerp(start,finish,.544f)+lateral-Y*1.168f,.583f,.998f,Kind::Girder,Steam);
            b.bar(finish+lateral-Y*5.34f,lerp(start,finish,.544f)+lateral-Y*1.168f,.552f,.873f,Kind::Girder,Bay);
        }
    }
    void ridge(){
        float h=seam.roof;
        Rng rng{b.ch.key+6637};
        // Slabs of the old quarry break the crosswind at the shafts.
        for(int i=0;i<6;i++){
            float z=i*3.391f-18.781f;
            float r=rng.range(1.26f,2.75f);
            float u=left()?10.774f:27.725f;
            V a=p(u,h-1.976f,z);
            float height=rng.range(2.36f,5.189f);
            b.clad(a,{r,2.486f+height,1.512f},F::StoneCap,Basis{}.turn(Y,rng.range(-.211f,.224f)));
            if(b.broad())continue;
            b.bar(a+in()*.562f+Y*(height+1.91f),a-in()*.657f+Y*(height+1.91f),.35f,.21f,Kind::Girder,Bay);
        }
        V foot=p(4.413f,h,7.743f);
        float span=rng.range(6.274f,11.338f);
        b.clad(foot,{4.911f,1.096f,span},F::Glazed);
        b.box(foot+Y*1.131f,{4.331f,.074f,span-.64f},Kind::Channel);
        b.tree(foot+Y*.983f,rng.range(7.397f,12.357f),left());
        if(b.broad())return;
        for(int j=0;j<7;j++){
            V q=foot+Y*1.169f+forward()*rng.range(-.41f*span,.41f*span)+in()*rng.range(-1.976f,1.976f);
            b.prop(Monument::Reed,q,{},rng.range(.879f,2.149f));
        }
        if(left()){
            for(float sign:{-1.f,1.f}){
                V normal=forward()*sign;
                Basis face=Basis::along(normal);
                V entry=p(0,14.78f,sign*outer);
                b.prop(Monument::SaltSign,entry,face,3.435f,{16.818f,float(works()),0});
                b.prop(Monument::SaltSign,p(0,10.367f,sign*rim),Basis::along(-normal),2.251f,{10.852f,float(works()),0});
            }
        }
    }
    void make(){
        if(left()){
            float depth=(seam.roof-grade+1.78f)*.5f;
            b.ch.halls.push_back({p(0,seam.roof-depth,0),{68.81f,depth,rim+1.47f},
                                  {.134f,.205f,.314f},.937f,{},0,true});
        }
        static constexpr const char *places[]={"Salt Cut","White Vein","Brine Gap","Rose Pit","Lime Cut","Ash Seam"};
        b.ch.name=places[works()];
        cavern();portals();platforms();incline();yard();lights();ridge();
        if(!gardenBank())cutter();
        if(seam.primary)join();
    }
};
} // namespace gs
