#pragma once
#include "stonework.hpp"
namespace gs {

// The post building is a cross-dock. The west cage serves the roof, the
// chain runs continuously from the lower delivery hall, and the sorting
// desks sit on the wide return landings of the public stairs.
struct PostHouse:Stonework {
    static constexpr float ground=3.42f,high=31.82f;
    static constexpr float x=22.48f,z=15.62f;
    static constexpr float bend=4.272f,span=4.8f,width=3.24f;
    static constexpr float rise=(high-ground)/6.f;
    static constexpr float north=z-span,south=z+span;
    static constexpr float pavement=Borough::street+.13f;
    void pad(float l,float r,float n,float s,float level,float depth,Finish ink){
        b.clad({.5f*(l+r),level-depth,.5f*(n+s)},{r-l,depth,s-n},ink);
    }
    void freight(){
        if(b.level<3)b.volume(15.86f,29.1f,3.7f,27.6f,Borough::base,pavement-2.7f,Kind::Workshop,Spine);
        // Leave a through opening over the drum. Both sides of the shaft
        // are accessible from the street, with headroom under the return.
        pad(15.86f,29.1f,3.7f,12.24f,ground,.782f,Finish::Stucco);
        pad(15.86f,29.1f,19.f,27.6f,ground,.782f,Finish::Stucco);
        pad(15.86f,20.32f,12.24f,19.f,ground,.782f,Finish::Stucco);
        pad(24.64f,29.1f,12.24f,19.f,ground,.782f,Finish::Stucco);
        pad(15.86f,20.31f,27.6f,29.38f,ground,.783f,Finish::Stucco);
        b.sweep({10.26f,1.8f,28.22f},{11.62f,1.8f,28.22f},{14.25f,ground,28.22f},
                {15.86f,ground,28.22f},2.32f,.38f,Side,0,10);
        for(float side:{-1.f,1.f}){
            float cx=x+side*6.159f;
            for(float q:{4.44f,12.74f,18.7f,26.98f}){
                b.clad({cx,pavement,q},{.716f,ground-pavement-.782f,.651f},Finish::Glazed);
                b.clad({cx,pavement,q},{.96f,1.42f,.894f},Finish::Warm);
            }
            float edge=z+side*9.788f;
            for(float upper:{pavement,pavement+6.19f,pavement+12.38f}){
                b.clad({x,upper,edge},{9.53f,5.81f,3.83f},Finish::Indigo);
                b.clad({x,upper+5.81f,edge-side*1.39f},{10.4f,.374f,6.62f},Finish::Wood);
                if(b.broad())continue;
                b.prop(Monument::Shutter,{x,upper,edge+side*1.921f},Basis::along(Z*side),5.77f,{9.32f,0,0});
                for(float k:{1.f,-1.f})b.unit({x+k*3.84f,upper,edge-side*3.7f},
                    {1.47f,1.01f,1.52f},Kind::Load,side<0?Plain:Steam);
            }
        }
        if(b.broad())return;
        b.railing({16.09f,ground,8.84f},{16.09f,ground,12.74f},.817f);
        b.railing({28.86f,ground,13.44f},{28.86f,ground,22.64f},.817f);
        // The swing from dispatch lands at the mouth of the counter hall.
        b.trough({27.32f,ground,4.31f},3.33f,1.061f,.713f,Basis::along(-Z),2.761f,.73f);
    }

    void sorter(){
        ParcelHoist mail{{x,-9.27f,z},44.59f,(u32(hash64(b.ch.key+45641))&0xfffffff0u)|0x10u};
        b.ch.sorters.push_back(mail);
        float h=mail.axle.y+mail.rise;
        // The paired vertical belts bear the weight of each tray at its
        // sides. No shaft or support crosses the moving part of a bin.
        for(float side:{1.f,-1.f}){
            V root=mail.axle+X*(side*mail.gauge);
            b.clad({x+side*1.98f,pavement,z},{.292f,h-pavement+5.351f,1.123f},Finish::Indigo);
            for(float k:{-1.f,1.f}){
                V a=root+Z*(mail.radius*k);
                b.clad(a,{.231f,mail.rise,.173f},Finish::Onyx);
                if(!b.broad())b.tube(a+X*side*.155f,a+X*side*.155f+Y*mail.rise,.051f,Kind::Pipe,Steam);
            }
            for(float y:{0.f,mail.rise}){
                V p=root+Y*y;
                b.tube(p-X*.131f,p+X*.131f,mail.radius,Kind::Pipe,Reverse|Branch);
            }
        }
        b.clad({x,h+5.35f,z},{4.57f,.64f,1.54f},Finish::Wood);
        if(b.broad())return;
        for(int i=0;i<3;++i){
            float y=pavement+5.65f*i;
            for(float k:{1.f,-1.f}){
                float q=z+k*4.917f;
                b.clad({x,y+3.981f,q},{10.63f,.567f,.782f},Finish::Glazed);
            }
        }
    }
    // The inner radius is wide enough to steer through a complete landing.
    // On some levels it expands into a working room with a separate exit.
    static V curve(int i,float t,float across){
        float end=i%2?-1.f:1.f;
        V radial={cosf(pi*t)*end,0,sinf(pi*t)*end};
        return V{x,ground+i*rise,z+end*span}+radial*(bend+across);
    }
    void landing(int i){
        int n=b.broad()?10:20;
        bool desks=i==2||i==3||i==4;
        float edge=width*.5f;
        float y=ground+i*rise;
        float end=i%2?-1.f:1.f;
        auto terrace=[&](float t){return curve(i,t,edge+(desks?2.93f:.56f)*sq(sinf(t*pi)));};
        gallery(n,[&](float t){
            return std::pair{curve(i,t,-edge),terrace(t)};
        },y,.561f,i%2?Finish::Warm:Finish::Stucco,Finish::Brick);
        if(b.broad())return;
        for(int j=0;j<n;++j){
            float t=float(j)/n,s=float(j+1)/n;
            V a=terrace(t),q=terrace(s);
            if(!desks||j<5||j>=15){
                b.bar(a+Y*.927f,q+Y*.927f,.151f,.112f,Kind::Rail);
                b.bar(a+Y*.447f,q+Y*.447f,.064f,.078f,Kind::Rail,Under);
                if(j%2==0)b.clad(a,{.102f,.937f,.118f},Finish::Onyx);
            }
            if(j>=6&&j<14){
                V p=curve(i,t,-edge),h=curve(i,s,-edge);
                b.bar(p+Y*.132f,h+Y*.132f,.152f,.254f,Kind::Parapet);
            }
        }
        if(desks)counter(y,end,i);
        else{
            V p=curve(i,.5f,edge-.584f);
            b.trough(p,4.42f,1.292f,.76f,Basis::along(Z*end),2.63f,.481f);
            if(i==5)b.tree(p+Y*.73f,5.774f,false);
        }
    }
    void counter(float y,float end,int floor){
        V wall={x,y,z+end*(span+7.57f)};
        Basis into=Basis::along(-Z*end);
        b.clad(wall,{5.41f,3.87f,.237f},Finish::Indigo);
        V bench=wall+into.z*1.242f;
        b.clad(bench,{5.58f,.991f,.645f},Finish::Wood);
        b.clad(bench+Y*.991f,{5.733f,.118f,.837f},Finish::Stucco);
        b.prop(Monument::PostBoxes,wall+into.z*.133f,into,3.79f,{5.39f,float(floor),1.242f});
        V eave=wall+into.z*.667f;
        b.clad(eave+Y*3.87f,{6.32f,.25f,2.71f},floor==2?Finish::Glazed:Finish::Brick);
        for(float k:{1.f,-1.f}){
            V stand=wall+X*(k*2.931f)+into.z*.639f;
            b.clad(stand,{.168f,3.87f,.168f},Finish::Onyx);
            b.bar(stand+Y*2.914f,stand+Y*3.86f+into.z*1.27f,.142f,.179f,Kind::Girder,Steam);
        }
    }
    void stairs(){
        for(int i=0;i<6;i++){
            float side=i%2?1.f:-1.f;
            V foot={x+side*bend,ground+i*rise,z-side*span};
            V head=foot+Z*(2*side*span)+Y*rise;
            b.steps(foot,head,width,25);
            V outer=X*(side*(width*.5f-.091f));
            b.bar(foot-outer-Y*.249f,head-outer-Y*.249f,.251f,.517f,Kind::Girder,Steam);
            b.bar(foot+outer-Y*.249f,head+outer-Y*.249f,.251f,.517f,Kind::Girder,Steam);
            if(i!=5)landing(i+1);
            if(b.broad())continue;
            b.railing(foot+outer,head+outer,.851f);
            b.bar(foot-outer+Y*.083f,head-outer+Y*.083f,.172f,.211f,Kind::Parapet);
        }
        for(float k:{-1.f,1.f}){
            float outer=x+k*6.131f;
            for(float t:{-1.f,1.f}){
                float edge=z+(span+.081f)*t;
                V base={outer,ground,edge};
                float height=t<0?rise*5-.18f:high-ground;
                b.clad(base,{.428f,height,.782f},Finish::Brick);
                for(int i=t<0?1:2;i<=5;i+=2){
                    V cap=base+Y*(i*rise-.647f);
                    b.bar(cap,cap-X*(k*1.73f),.59f,.582f,Kind::Girder,Spine);
                    b.bar(cap-Y*2.851f,cap-X*(k*3.531f)+Z*(4.731f*t),.473f,.44f,Kind::Girder,Steam);
                }
            }
            if(!b.broad()){
                // Spare parcel chutes branch from the main compressed-air feed.
                V pipe={outer+k*.473f,ground,z-.695f*k};
                b.tube(pipe,pipe+Y*rise*5,.374f,Kind::Pipe,Steam);
                for(int i=1;i<=5;++i){
                    V connection=pipe+Y*(i*rise-.944f);
                    V port=connection+Z*((i%2?-1.f:1.f)*span+.695f*k);
                    b.conduit({connection,port,port-X*(k*.33f)},.147f);
                }
            }
        }
    }
    void dispatch(){
        // A single deck with a notch for the final flight. Its edges meet
        // the west lift and the first section of the suspension bridge.
        pad(15.02f,30.22f,south,26.31f,high,.58f,Finish::Stucco);
        pad(15.02f,20.28f,18.27f,south,high,.58f,Finish::Stucco);
        pad(16.35f,20.28f,10.82f,18.27f,high,.58f,Finish::Stucco);
        pad(28.372f,30.22f,12.46f,south,high,.58f,Finish::Stucco);
        for(float v:{16.34f,28.61f}){
            float side=v<x?-1.f:1.f;
            b.bar({v,26.81f,20.62f},{v,31.481f,25.41f},.572f,.681f,Kind::Girder,Steam);
            b.bar({v,26.81f,20.62f},{v-side*.06f,31.38f,13.26f},.482f,.453f,Kind::Girder,Spine);
        }
        // The roof folds like the flap of an envelope. Its eaves are far
        // enough apart for the mail cage to pass the ends of the awning.
        for(float k:{1.f,-1.f}){
            V p={x,36.123f,23.526f},q=p+X*(k>0?7.721f:-6.913f)+Y*(k>0?3.23f:1.751f);
            Basis face=Basis::along(q-p);
            b.clad((p+q)*.5f-face.y*.437f,{6.94f,.437f,len(q-p)},k>0?Finish::Brick:Finish::Glazed,face);
            for(float end:{1.f,-1.f}){
                V mount={x+(k<0?-5.53f:3.331f),high,p.z+end*2.384f};
                V hinge=mount+Y*3.78f;
                b.clad(mount,{.27f,3.789f,.27f},Finish::Onyx);
                b.bar(hinge,p+Z*(end*2.384f)-Y*.51f,.233f,.235f,Kind::Girder);
                b.bar(hinge-Y*.71f,lerp(p,q,.892f)+Z*(end*2.384f)-Y*.474f,.248f,.283f,Kind::Girder);
            }
        }
        if(b.broad())return;
        b.prop(Monument::Express,{x,35.21f,27.03f},{},1.166f,{6.48f,0,0});
        b.trough({16.937f,high,14.41f},5.05f,.886f,.76f,Basis::along(-X),2.98f,.713f);
        b.tree({16.86f,high+.71f,13.884f},5.09f,false);
        b.railing({15.32f,high,18.48f},{18.133f,high,18.48f},.82f);
        b.railing({15.32f,high,26.11f},{18.25f,high,26.11f},.82f);
        b.railing({23.536f,high,26.19f},{28.44f,high,26.19f},.96f);
        b.railing({30.071f,high,17.14f},{30.071f,high,25.72f},.96f);
        b.unit({16.22f,high,25.67f},{.154f,3.15f,.154f},Kind::Lamp,Overlook);
    }
    void make(){freight();sorter();stairs();dispatch();}
};
} // namespace gs
