#pragma once
#include "stonework.hpp"

namespace gs {

// The hot water leaves the baths on a raised aqueduct. Filters and three
// open settling pools take it down to the lower irrigation channel.
struct Headgate:Stonework {
    static constexpr float gate=11.68f,lane=-6.32f;
    static constexpr float pitch=11.7f,r=4.957f;
    static constexpr float span=5.41f,flow=span*.829f;
    void floor(float a,float c,float d,float e,float top,float depth,Finish ink){
        b.clad({(a+c)*.5f,top-depth,(d+e)*.5f},{c-a,depth,e-d},ink);
    }
    void cascade(float lo,float hi,float lower,float upper,int n){
        // Each lip is a foothold. The moving skin on the riser is distinct
        // from the shallow tread so it also works as a descending staircase.
        constexpr float near=-.23f,far=10.f;
        float width=(hi-lo)/n;
        float rise=(upper-lower)/n;
        for(int i=0;i<n;++i){
            float h=lower+rise*(i+1);
            V q={lo+width*(i+.5f),h-.38f,.5f*(near+far)};
            b.box(q,{width,.76f,far-near},Kind::Channel);
        }
        for(float z:{-.644f,10.42f}){
            V a={lo,lower+.357f,z},c={hi,upper+.357f,z};
            Basis f=Basis::along(c-a);
            b.clad((a+c)*.5f-f.y*.993f,{.826f,.993f,len(c-a)},Finish::Basalt,f);
        }
        b.plank({lo,lower-.72f,4.876f},{hi,upper-.72f,4.876f},10.23f,.491f,Kind::Plate,Spine);
    }
    void levels(){
        // The landing is at the end of the kitchen. The second set of
        // stairs is exposed under it, with a way out to the service street.
        floor(26.6f,38.31f,-11.18f,10.84f,0,.68f,Finish::Stucco);
        floor(26.6f,33.48f,-27.63f,-11.18f,0,.68f,Finish::Stucco);
        floor(36.34f,38.31f,-27.63f,-11.18f,0,.68f,Finish::Stucco);
        floor(33.48f,36.34f,-27.63f,-24.89f,0,.68f,Finish::Stucco);
        floor(38.31f,45.10f,-9.21f,-1.01f,0,.629f,Finish::Wood);
        floor(38.31f,40.f,-7.82f,3.85f,-15.952f,.89f,Finish::Basalt);
        floor(25.42f,38.31f,-28.17f,10.84f,-15.952f,1.74f,Finish::Basalt);
        floor(5.97f,15.2f,-24.f,-.994f,-5.17f,1.27f,Finish::Stucco);
        floor(-11.92f,-5.55f,-23.f,-.994f,-10.71f,1.62f,Finish::Stucco);
        outfall();
        constexpr float sX[]={26.6f,15.2f,5.97f,-5.55f,-11.92f,-23.8f};
        constexpr float sY[]={0,-5.17f,-5.17f,-10.71f,-10.71f,-16.f};
        for(int k=0;k<6;k+=2){
            float a=sX[k],c=sX[k+1],top=sY[k],low=sY[k+1];
            b.steps({c,low,lane},{a,top,lane},6.68f);
            b.plank({c,low-.756f,lane},{a,top-.756f,lane},6.82f,1.07f,Kind::Plate,Spine);
            cascade(c,a,low,top,b.broad()?6:26);
            if(k>0){
                float length=sX[k-1]-sX[k];
                V pond={(sX[k-1]+a)*.5f,top-.593f,4.885f};
                b.box(pond,{length,1.25f,10.23f},Kind::Channel);
                floor(a,sX[k-1],-.994f,-.23f,top+.38f,1.8f,Finish::Basalt);
                floor(a,sX[k-1],10.f,10.84f,top+.38f,1.8f,Finish::Basalt);
            }
            V foot={c,low,-1.924f},head={a,top,-1.924f};
            b.plank(foot,head,2.117f,.813f,Kind::Grate,Side);
            if(!b.broad()){
                for(float side:{-1.f,1.f}){
                    float z=lane+side*3.26f;
                    b.railing({a,top,z},{c,low,z},.812f);
                }
            }
        }
        // A planted bank beside the steps makes a long oblique descent
        // beneath the outer arch. Its crest has no directional markings.
        for(int k=0;k<6;k+=2){
            float a=sX[k],c=sX[k+1],top=sY[k],low=sY[k+1];
            V from={c,low,-17.31f},to={a,top,-17.31f};
            Basis f=Basis::along(to-from);
            b.clad((from+to)*.5f-f.y*1.09f,{15.284f,1.09f,len(to-from)},Finish::Leafage,f);
            if(b.broad())continue;
            b.trough({lerp(c,a,.68f),lerp(low,top,.68f)-.49f,-21.24f},2.15f,1.68f,1.06f,{},0,.594f);
            b.tree({lerp(c,a,.68f),lerp(low,top,.68f)+.45f,-21.24f},7.34f,k==2);
        }
        // The return staircase passes beneath the kitchen landing.
        b.steps({29.24f,-15.952f,-11.57f},{29.24f,-8.11f,-24.89f},2.83f);
        floor(27.764f,36.46f,-28.01f,-24.89f,-8.11f,.61f,Finish::Stucco);
        b.steps({34.91f,-8.11f,-24.89f},{34.91f,0,-11.18f},2.74f);
    }
    void aqueduct(){
        // Five vaults, with different rooms on the two sides. Seats on the
        // long roof can also be reached from the western greenhouse.
        constexpr float high=6.41f,hip=-.521f;
        constexpr float depth=span;
        Basis f=Basis::along(X);
        for(int i=-1;i<=3;++i){
            float z=lane+pitch*i;
            vault({{gate+depth*.5f,hip,z},f},r,high-hip,depth,Finish::Warm,Finish::Stucco);
            for(float side:{-1.f,1.f}){
                float middle=z+side*pitch*.5f;
                if(i!=-1&&side<0)continue;
                b.clad({gate,-37.71f,middle},{depth,high+37.71f,pitch-2*r},Finish::Basalt);
                if(!b.broad()){
                    b.clad({gate,-1.23f,middle},{depth+.53f,.72f,pitch-2*r+.43f},Finish::Stucco);
                    b.clad({gate,4.73f,middle},{depth+.311f,.302f,pitch-2*r+.184f},Finish::Stucco);
                }
            }
        }
        float z0=lane-1.5f*pitch,z1=lane+3.5f*pitch;
        float z=(z0+z1)*.5f;
        auto rim=[&](float sign,float a,float c){
            float x=gate+sign*depth*.45f;
            b.clad({x,high,(a+c)*.5f},{.384f,.741f,c-a},Finish::Glazed);
            b.clad({x,high+.741f,(a+c)*.5f},{.514f,.122f,c-a},Finish::Stucco);
        };
        rim(-1,z0,12.87f);
        rim(-1,17.17f,z1);
        rim(1,z0,26.14f);
        rim(1,31.12f,z1);
        b.box({gate,high+.061f,z},{flow,.122f,z1-z0},Kind::Channel);
        if(b.broad())return;
        for(int i=-1;i<=3;++i){
            if(i==3)continue;
            float center=lane+pitch*i;
            float side=i%2==0?1.f:-1.f;
            V base={gate+side*(depth*.5f+.332f),high-.43f,center};
            b.clad(base,{.81f,.966f,5.87f},Finish::Stucco);
            b.trough(base+Y*.966f,5.67f,.778f,.43f,Basis::along(X*side),2.43f,.568f);
        }
        // A steel light arm at the top of the first bank.
        b.lamp({28.24f,0,-10.73f},Z,4.331f,8.91f);
    }

    void outfall(){
        // A shallow S bend lines up with the river on the folded bank.
        // Split the floor at both waterlines so the wet and dry surfaces
        // never compete for the same depth value.
        auto point=[](float t,float k){
            float half=lerp(5.115f,5.f,smooth(t));
            return V{lerp(-23.8f,-40.f,t),-16.f,lerp(4.885f,1.f,smooth(t))+k*half};
        };
        const int n=b.broad()?5:14;
        gallery(n,[&](float t){
            V rim=point(t,-1);
            return std::pair{V{rim.x,0,-40.f},rim};
        },-16.f,2.74f,Finish::Warm,Finish::Basalt);
        gallery(n,[&](float t){
            V rim=point(t,1);
            return std::pair{rim,V{rim.x,0,40.f}};
        },-16.f,2.74f,Finish::Warm,Finish::Basalt);
        V low=point(0,-1),high=point(0,1);
        for(int i=1;i<=n;i++){
            V a=point(float(i)/n,-1),c=point(float(i)/n,1);
            b.ch.shapes.push_back(Solid::face(low,a,c,Kind::Channel,0));
            b.ch.shapes.push_back(Solid::face(c,high,low,Kind::Channel,0));
            if(!b.broad()){
                // Short gaps in the coping lead out to the bank.
                if(i<4||i>=10){
                    b.bar(low+Y*.088f,a+Y*.088f,.498f,.251f,Kind::Curb);
                    b.bar(high+Y*.088f,c+Y*.088f,.498f,.251f,Kind::Curb);
                }
                if(i%3==1){
                    V roots=i%2?a+Z*.48f:c-Z*.54f;
                    b.prop(Monument::Reed,roots-Y*.12f,{},1.27f+(i%5)*.074f);
                }
            }
            low=a;high=c;
        }
        floor(-40.f,-23.8f,-4.39f,10.3f,-16.59f,2.28f,Finish::Basalt);
        for(float z:{-29.36f,-9.718f,16.68f,31.22f}){
            b.pier(-31.61f,z,-92.f,-18.74f,6.48f,6.47f);
            b.bar({-31.61f,-29.65f,z},{-24.51f,-18.97f,z},2.2f,1.35f,Kind::Girder,Spine);
        }
        if(b.broad())return;
        for(int i=0;i<4;++i){
            V foot={-32.21f-2.9f*(i%2),-16.f,-15.7f-i*4.61f};
            b.trough(foot,4.58f,2.19f,.637f,{},0,.674f);
            b.tree(foot+Y*.576f,i==2?11.f:7.41f,i==1);
        }
        b.trough({-28.67f,-16,10.19f},7.62f,1.17f,.587f,{},2.47f,.78f);
        b.tree({-29.86f,-15.41f,10.13f},6.95f,false);
        b.lamp({-33.81f,-16.f,-9.62f},X,4.31f,4.18f);
    }
    // A continuous concourse around the open draft well. It lands at
    // the same level as the top of the aqueduct, between two spill gates.
    static V sweepPoint(float t,float shoulder){
        constexpr float cx=-7.4125f,outer=16.3875f;
        float a=t*pi;
        float u=outer-shoulder;
        float x=cx-u*cosf(a);
        float z=17.08f+1.138f*u*sinf(a);
        float y=lerp(-16.f,6.532f,t)-.221f*sinf(a*6.f);
        return {x,y,z};
    }
    void concourse(){
        constexpr float band=6.184f;
        constexpr float level=6.532f;
        floor(-23.8f,29.6f,10.84f,36.64f,-16,2.17f,Finish::Basalt);
        V at=sweepPoint(1,band);
        floor(at.x,8.975f,12.811f,17.08f,level,1.023f,Finish::Stucco);
        floor(gate-span*.5f,gate-flow*.5f,12.877f,17.08f,level,.122f,Finish::Stucco);
        int n=b.level==3?12:b.broad()?18:36;
        V drop=Y*1.024f;
        auto edge=[&](float t){
            float swelling=1.87f*sq(sinf(3*pi*t))*sinf(pi*t);
            return sweepPoint(t,band+swelling*.54f);
        };
        V low=sweepPoint(0,0),inner=edge(0),strip=sweepPoint(0,1.21f);
        for(int k=1;k<=n;k++){
            float t=float(k)/n;
            V a=sweepPoint(t,0),c=edge(t),e=sweepPoint(t,1.21f);
            quad(low,a,e,strip,Finish::Glazed);
            quad(strip,e,c,inner,Finish::Stucco);
            quad(low-drop,inner-drop,c-drop,a-drop,Finish::Warm);
            quad(low,low-drop,a-drop,a,Finish::Tile);
            quad(inner,c,c-drop,inner-drop,Finish::Wood);
            if(k%(n/6)==0&&k!=n){
                V upper=sweepPoint(t,.82f)-drop;
                V foot={upper.x,-16.f,upper.z};
                b.tube(foot,upper,.568f,Kind::Pipe,Steam);
                b.bar(upper-Y*3.25f,sweepPoint(t,band-.611f)-drop,.511f,.431f,Kind::Girder,Steam);
            }
            if(!b.broad()){
                float mid=(k-.5f)/n;
                V out=norm(reject(a-c,Y));
                if(k%9>2){
                    b.bar(low+Y*.86f,a+Y*.86f,.124f,.121f,Kind::Rail);
                    if(k%2==1||k%9==8)b.tube(a,a+Y*.86f,.076f,Kind::Pipe,Steam);
                }
                if(k%6==4&&k>4){
                    V planter=sweepPoint(mid,.621f);
                    Basis f=Basis::along(out);
                    b.trough(planter-Y*.572f,2.95f,1.25f,1.48f,f,2.87f,.76f);
                    b.tree(planter+Y*.83f,5.48f+.046f*k,k%12==4);
                }
                b.bar(inner-Y*.17f,c-Y*.17f,.163f,.208f,Kind::Girder,Steam);
            }
            low=a;inner=c;strip=e;
        }
        // Louvres protect the heat exchanger. Its exhaust is strong
        // enough to carry a runner back to the upper gallery.
        V center={-7.4125f,-15.882f,21.49f};
        b.blower(center,3.67f,24.34f);
        b.tube({-7.4125f,-54.82f,21.49f},center-Y*.195f,4.64f,Kind::Tank,Steam);
        if(b.broad())return;
        for(int i=0;i<8;++i){
            float angle=tau*i/8.f;
            V out=Z*cosf(angle)+X*sinf(angle);
            V p=center+out*5.72f-Y*.118f;
            Basis f=Basis::along(out);
            if(i%2==0){
                b.trough(p,3.11f,.978f,.548f,f,0,.58f);
                if(i==0||i==6)b.tree(p+Y*.496f,5.38f,false);
            }else{
                b.clad(p+Y*.475f,{3.35f,.138f,.932f},Finish::Wood,f);
                for(float side:{-1.f,1.f})b.clad(p+f.x*side*1.247f,{.26f,.475f,.74f},Finish::Onyx,f);
            }
        }
    }
    void wheels(){
        // The north filter hall takes in water from the street pump. A
        // passage beneath the rotors leads back to the middle settling tank.
        constexpr float cap=6.532f;
        floor(-23.8f,26.6f,-38.48f,-24.98f,-16.f,2.16f,Finish::Basalt);
        floor(-18.91f,-5.55f,-31.28f,-24.98f,-10.71f,.674f,Finish::Stucco);
        floor(-11.92f,-5.55f,-24.98f,-23.f,-10.71f,.674f,Finish::Warm);
        b.steps({-17.22f,-16.f,-37.81f},{-17.22f,-10.71f,-31.28f},2.962f);
        for(float x:{-14.62f,-2.81f}){
            b.clad({x,-16,-34.411f},{1.34f,30.25f,6.25f},Finish::Warm);
            b.clad({x,-10.71f,-30.72f},{1.04f,24.67f,1.36f},Finish::Glazed);
        }
        b.clad({-8.73f,-16,-36.48f},{10.47f,28.21f,2.04f},Finish::Indigo);
        b.turbine({-8.73f,3.528f,-31.743f},Z,5.16f);
        floor(-16.34f,-1.33f,-38.47f,-27.92f,14.637f,1.375f,Finish::Stucco);
        // The valve tower empties into the aqueduct through an open spout.
        constexpr V wheel={3.37f,0,-32.29f};
        b.tube(wheel-Y*16.5f,wheel+Y*18.66f,4.364f,Kind::Tank,Intake);
        b.tube(wheel+Y*18.66f,wheel+Y*20.75f,5.8f,Kind::Tank,Steam);
        b.tube(wheel+Y*20.75f,wheel+Y*21.03f,5.32f,Kind::Channel);
        for(float side:{-1.f,1.f}){
            V axis=wheel+X*side*2.35f;
            b.tube(axis+Y*20.66f,axis+Y*(side<0?29.41f:25.31f),1.21f,Kind::Pipe,Steam);
        }
        floor(7.45f,15.54f,-38.47f,-23.87f,cap,1.235f,Finish::Stucco);
        b.steps({29.32f,0,-27.63f},{29.32f,3.971f,-34.98f},4.63f);
        floor(25.92f,33.22f,-38.47f,-34.98f,3.971f,.947f,Finish::Wood);
        b.steps({25.92f,3.971f,-36.68f},{15.54f,cap,-36.68f},3.361f);
        for(float x:{9.16f,14.59f,29.85f}){
            float hi=x>25?3.051f:5.33f;
            b.pier(x,-36.87f,-37.71f,hi,1.386f,1.713f);
        }
        b.conduit({wheel+Y*10.9f,{gate,10.9f,-32.29f},{gate,8.58f,-32.29f}},.881f);
        b.tube({gate,cap,-32.29f},{gate,8.68f,-32.29f},.589f,Kind::Channel);
        b.box({gate,cap+.062f,-28.085f},{3.41f,.124f,8.43f},Kind::Channel);
        if(b.broad())return;
        b.trough({-8.99f,14.637f,-28.63f},12.61f,1.262f,.664f,{},3.47f,.77f);
        b.tree({-11.72f,15.21f,-28.71f},7.73f,true);
        b.tree({-4.44f,15.19f,-28.69f},6.43f,false);
        b.railing({31.49f,0,-27.63f},{31.49f,3.971f,-34.98f},.873f);
        b.railing({33.01f,3.971f,-38.26f},{25.92f,3.971f,-38.26f},.873f);
        b.railing({25.92f,3.971f,-38.26f},{15.54f,cap,-38.26f},.873f);
        b.railing({15.54f,cap,-38.26f},{7.59f,cap,-38.26f},.873f);
        b.railing({-18.713f,-10.71f,-25.24f},{-11.93f,-10.71f,-25.24f},.841f);
        b.tube({-8.73f,-16.f,-32.33f},{-8.73f,-1.32f,-32.33f},1.473f,Kind::Pipe,Steam);
        for(float side:{-1.f,1.f}){
            float x=gate+side*1.832f;
            b.clad({x,cap,-28.085f},{.26f,.443f,8.43f},Finish::Glazed);
            b.clad({x,cap+.443f,-28.085f},{.291f,.089f,8.43f},Finish::Warm);
        }
        for(float x:{-14.62f,-2.81f}){
            b.tube({x,-9.93f,-29.82f},{x,12.86f,-29.82f},.377f,Kind::Pipe,Steam);
        }
    }
    void condenser(){
        // The service stair behind the panes reaches the draft well below,
        // while the broad stairs turn toward the afternoon side of the roof.
        constexpr float top=6.532f;
        floor(16.12f,31.3f,10.84f,15.14f,0,.74f,Finish::Stucco);
        floor(14.912f,20.852f,30.51f,34.28f,-7.93f,.789f,Finish::Wood);
        b.steps({16.329f,-16.f,15.14f},{16.329f,-7.93f,30.51f},2.748f);
        b.steps({19.334f,-7.93f,30.51f},{19.334f,0,15.14f},2.758f);
        b.steps({23.71f,0,15.14f},{23.71f,top,26.46f},4.682f);
        floor(14.385f,26.13f,26.46f,32.73f,top,.899f,Finish::Stucco);
        floor(gate+flow*.5f,gate+span*.5f,26.46f,31.11f,top,.122f,Finish::Stucco);
        for(float x:{21.397f,25.997f}){
            b.clad({x,-16,27.84f},{.75f,21.677f,.827f},Finish::Glazed);
            b.clad({x,-16,14.21f},{.611f,15.28f,.663f},Finish::Glazed);
        }
        V core={32.19f,0,30.82f};
        b.tube(core-Y*40.31f,core+Y*26.53f,5.33f,Kind::Tank);
        b.tube(core+Y*25.19f,core+Y*27.74f,6.71f,Kind::Tank,Steam);
        b.tube(core+Y*27.74f,core+Y*39.27f,3.715f,Kind::Pipe,Steam);
        b.turbine({32.19f,12.24f,24.638f},-Z,4.165f);
        for(int i=-1;i<=1;++i){
            float x=32.19f+i*2.96f;
            b.conduit({{x,-35.17f,8.17f},{x,-4.84f,8.17f},{x,-4.84f,30.82f}},.697f);
        }
        if(b.broad())return;
        b.railing({15.096f,-16.f,15.14f},{15.096f,-7.93f,30.51f},.82f);
        b.railing({20.58f,-7.93f,30.51f},{20.58f,0,15.14f},.82f);
        b.railing({21.49f,0,15.14f},{21.49f,top,26.46f},.897f);
        b.trough({19.4f,top,32.09f},9.51f,1.14f,.735f,{},3.13f,.683f);
        b.tree({21.73f,top+.677f,32.22f},6.28f,false);
        b.lamp({25.93f,top,26.94f},-X,3.953f,7.42f);
        for(float sign:{-1.f,1.f}){
            V node=core+X*sign*4.54f-Z*3.72f;
            b.clad(node-Y*16.68f,{1.28f,42.73f,1.174f},Finish::Indigo);
            b.tube(node-Z*.78f-Y*12.f,node-Z*.78f+Y*24.69f,.54f,Kind::Pipe,Steam);
        }
    }
    void piers(){
        // Open crypt with reservoirs underneath the pool floors. Each
        // retaining pier continues past the underside of the promenade.
        floor(-38.73f,38.31f,-38.531f,36.74f,-37.71f,3.42f,Finish::Basalt);
        for(float x:{-31.61f,-9.32f,gate,28.33f})for(float z:{-32.44f,-5.86f,25.66f}){
            b.pier(x,z,-157.42f,-41.13f,7.81f,7.51f);
        }
        for(float z:{-21.f,-5.94f,6.21f}){
            b.pier(-8.65f,z,-37.71f,-12.33f,4.21f,4.27f);
            b.pier(8.15f,z,-37.71f,-6.44f,3.24f,4.44f);
            b.pier(28.17f,z,-37.71f,-17.69f,4.41f,4.37f);
        }
        for(float z:{-20.13f,8.47f}){
            b.pier(27.16f,z,-15.952f,-.68f,1.031f,1.84f);
            b.pier(37.14f,z,-15.952f,-.68f,1.1f,1.84f);
        }
        for(float x:{-21.73f,-.25f,23.32f})
            b.pier(x,31.12f,-37.71f,-18.17f,3.23f,4.26f);
    }
    void make(){
        levels();
        aqueduct();
        wheels();
        concourse();
        condenser();
        piers();
    }
};
} // namespace gs
