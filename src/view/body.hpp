#pragma once
#include "render.hpp"

namespace gs {
inline V hinge(V root,V target,V pole,float a,float b){
    V d=target-root;
    V axis=norm(d,-Y);
    V swing=norm(reject(pole,axis),norm(cross(axis,X),Z));
    float r=std::clamp(len(d),fabsf(a-b)+.001f,a+b-.0005f);
    float w=(a*a-b*b+r*r)/(2*r);
    return root+w*axis+sqrtf(std::max(0.f,a*a-w*w))*swing;
}
struct Anatomy {
    Batch &m;
    void cuff(V a,V b,float r,float end,Ink k,float q=1){
        m.pipe(a,b,r,end,k,10,true,q);
    }
    void hand(V wrist,V forward,V back,float side,float open){
        // The thumb lies on the inside of the palm for both hands.
        V f=norm(forward,-Z);
        V n=norm(reject(back,f),Y);
        V x=norm(cross(f,n),X);
        V root=wrist+f*.012f;
        Basis b{x,-n,f};
        m.box(root+f*.042f,{.088f,.044f,.092f},Rubber,b);
        cuff(wrist-f*.019f,root+f*.02f,.036f,.042f,Carbon);
        m.box(root+f*.052f+n*.022f,{.077f,.012f,.066f},Deep,b);
        m.box(root+f*.033f+n*.029f,{.058f,.003f,.009f},Route,b);
        for(int j=0;j<4;j++){
            float at=(j-1.5f)*.0215f;
            V p=root+f*(.086f-.005f*fabsf(float(j)-1.4f))+x*(side*at);
            float l=(j==3?.068f:j==1?.093f:.085f);
            float r=j==3?.009f:.0106f;
            float curl=1-open;
            V spread=x*side*((j-1.4f)*.082f*open);
            V a=norm(f+spread-n*(.13f+curl*.82f));
            V b0=p+a*(l*.47f);
            V c0=b0+norm(f*(.92f-curl*1.81f)+spread-n*(.24f+curl*.64f))*(l*.31f);
            V d0=c0+norm(f*(.95f-curl*2.08f)+spread-n*(.28f-curl*.33f))*(l*.22f);
            m.pipe(p,b0,r*1.04f,r,Carbon,7);
            m.pipe(b0,c0,r,r*.92f,j<2?Vermilion:Deep,7);
            m.pipe(c0,d0,r*.94f,r*.76f,Rubber,7);
            m.box(p+n*.016f,{.017f,.012f,.023f},j==0?Steel:Slate,b);
        }
        V a=root+f*.023f-x*side*.032f;
        V b0=a+f*.04f-x*side*(.02f+.024f*open)-n*.018f;
        V c=b0+f*.043f+x*side*(.015f-.026f*open)-n*.016f;
        cuff(a,b0,.021f,.015f,Deep);cuff(b0,c,.015f,.011f,Rubber);
    }
    void sleeve(V shoulder,V elbow,V wrist,float side){
        V f=norm(wrist-elbow);
        cuff(shoulder,lerp(shoulder,elbow,.7f),.09f,.067f,Cloth);
        cuff(lerp(shoulder,elbow,.64f),elbow+f*.032f,.069f,.062f,Deep);
        cuff(elbow-f*.035f,elbow+f*.096f,.067f,.064f,Carbon);
        cuff(elbow+f*.074f,wrist,.065f,.037f,Cloth);
        for(int i=0;i<4;i++){
            V p=lerp(elbow,wrist,.27f+i*.065f);
            float r=.068f-i*.002f;
            V tilt=norm(f+X*(side*.12f*(i%2?1:-1)));
            cuff(p-tilt*.014f,p+tilt*.011f,r,r*.944f,i%2?Deep:Cloth,1+i*.05f);
        }
        V p=wrist-f*.078f;
        cuff(p-f*.037f,p+f*.069f,.055f,.042f,Rubber);
        cuff(p-f*.032f,p-f*.012f,.056f,.055f,side<0?Route:China);
        cuff(p+f*.009f,p+f*.019f,.052f,.051f,Route);
        cuff(wrist-f*.016f,wrist,.044f,.041f,Steel);
    }
    void shoes(V ankle,V dir,V up,float side){
        V x=norm(cross(dir,up));
        Basis b{x,up,-dir};
        V p=ankle+dir*.052f-up*.068f;
        m.box(p,{.118f,.032f,.291f},Carbon,b);
        m.box(p+up*.017f,{.119f,.023f,.283f},Chalk,b);
        m.box(p+up*.042f-dir*.024f,{.117f,.073f,.207f},Deep,b);
        m.box(p+up*.035f+dir*.095f,{.114f,.042f,.106f},Rubber,b);
        cuff(ankle-up*.037f,ankle+up*.053f,.067f,.061f,Carbon);
        cuff(ankle+up*.046f,ankle+up*.069f,.062f,.058f,Vermilion);
        for(int i=0;i<4;i++){
            V q=ankle+dir*(.053f+.016f*i)+up*(.033f-.007f*i);
            m.bar(q-x*.038f,q+x*.038f,.006f,.005f,i==1?Route:Chalk);
        }
        m.bar(p+x*.06f*side+up*.038f-dir*.064f,p+x*.06f*side+up*.053f+dir*.081f,.012f,.012f,Route);
    }
    void draw(const Runner& r,Scene scene,float clock,float motion){
        const auto first=m.data.size();
        V x=r.right(),y=r.up,f=r.forward;
        float run=r.runTime,fly=r.airPose,duck=r.compression;
        float sliding=r.slide||r.roll>0?duck:duck*.38f;
        float apex=sat(.56f+dot(r.v,y)*.057f);
        float drive=r.stride;
        V core=r.p+y*(r.eye-.255f+r.recoil*.38f)-f*.13f;
        V hip=r.p+y*(.96f-.43f*duck-.21f*sliding)-f*.16f;
        if(r.reach.left>0)hip-=f*.08f;
        if(r.pitch<-.43f||sliding>.1f||fly>.03f){
            cuff(hip-y*.05f,core-y*.115f,.16f,.186f,Cloth);
            cuff(hip-y*.048f,hip+y*.034f,.168f,.167f,Carbon);
        }
        for(float side:{-1.f,1.f}){
            float step=sinf(drive)*side, cycle=cosf(drive)*side;
            V joint=hip+x*side*.104f;
            if(r.pitch<-.43f||sliding>.1f||fly>.03f){
                V sole=r.p+x*side*.12f+f*(run*step*.415f-.016f-.084f*duck);
                V plane=y;
                if(r.grounded&&!r.slide){
                    auto floor=ray(sole+y*.44f,-y,.85f,scene);
                    if(floor&&dot(floor.normal,y)>.64f){sole=floor.point;plane=floor.normal;}
                }
                V ankle=sole+plane*.099f+y*(run*std::max(.0f,cycle)*.3f);
                V air=r.p+y*(.27f+side*.17f*(apex-.33f)+.24f*apex)+f*(side*.255f+.11f*(1-apex))+x*side*.17f;
                ankle=lerp(ankle,air,fly);
                ankle=lerp(ankle,r.p+y*(.11f+(side>0?.055f:0))+f*(side>0?.73f:.49f)+x*side*.18f,sliding);
                if(r.wall&&side*r.lean>0){
                    V target=joint-y*.45f+f*(step*.28f);
                    V onWall=target-r.wallN*(dot(target-r.wallPoint,r.wallN)-.11f);
                    float touch=sat(fabsf(r.lean)*1.4f);
                    ankle=lerp(ankle,onWall,touch);plane=norm(lerp(y,r.wallN,touch),y);
                }
                V knee=hinge(joint,ankle,f+x*side*.21f,.465f,.465f);
                cuff(joint,knee,.101f,.078f,Deep);
                cuff(knee-(knee-joint)*.12f,knee+(ankle-knee)*.19f,.089f,.077f,Carbon);
                cuff(lerp(knee,ankle,.18f),ankle,.082f,.056f,Cloth);
                cuff(lerp(knee,ankle,.65f),lerp(knee,ankle,.716f),.067f,.065f,Vermilion);
                shoes(ankle,norm(reject(f+x*side*.065f,plane),f),plane,side);
            }
            float pump=-step*run;
            float swing=std::max(0.f,pump);
            float breathe=.009f*sinf(2.44f*clock+side*.37f);
            V shoulder=core+x*side*.192f+f*(pump*.049f)+y*(breathe+.022f*swing);
            float open=.11f;
            V wrist=shoulder+x*(side*(.095f+.036f*run-.078f*swing))
                +f*(.195f+.073f*run+.304f*pump)
                +y*(-.49f+.149f*run+.248f*swing-.077f*std::max(-pump,0.f)+breathe);
            V palmDir=norm(f*.8f+y*(.53f+.02f*pump)-x*side*.56f);
            V palmBack=norm(x*side*.84f+y*.39f);
            if(fly>.001f){
                float out=apex*(side>0?1.f:.6f);
                V a=shoulder+x*side*(.188f+.044f*out)+f*(.42f+.085f*out)+y*(-.24f+.17f*out-.078f*side);
                wrist=lerp(wrist,a,fly);
                palmDir=norm(lerp(palmDir,f-x*side*.37f+y*(.44f*out-.2f),fly));
                palmBack=norm(lerp(palmBack,y+x*side*.45f,fly));open=lerp(open,.91f,fly);
            }
            if(sliding>.01f){
                V slideHand=shoulder+f*(.38f+.10f*side)+x*side*.24f-y*.24f;
                wrist=lerp(wrist,slideHand,sliding);
                palmDir=norm(lerp(palmDir,f-x*side*.22f,sliding));open=lerp(open,.38f,sliding);
            }
            if(r.lean*side>.002f){
                float a=sat(fabsf(r.lean)*1.25f);
                V contact=shoulder+f*(.37f-.055f*step)-y*(.092f+.051f*cycle);
                contact+=r.wallN*(.047f-dot(contact-r.wallPoint,r.wallN));
                wrist=lerp(wrist,contact,a);palmBack=norm(lerp(palmBack,r.wallN,a));
                palmDir=norm(lerp(palmDir,norm(reject(f+y*.42f,r.wallN)),a));open=lerp(open,1,a);
            }
            if(r.reachArm>.01f){
                float t=r.reach.phase();
                float factor=r.reachArm*(r.reach.high||side<0?1.f:.47f);
                V target=r.reach.hand+x*side*.238f+y*.045f-f*.087f;
                shoulder+=f*factor*.084f-y*factor*.075f;
                wrist=lerp(wrist,target,factor);
                palmDir=norm(lerp(palmDir,f-y*.14f,factor));
                palmBack=norm(lerp(palmBack,y,factor));open=lerp(open,1,factor);
                if(t>.68f)wrist+=y*(.07f*factor);
            }
            V reach=wrist-shoulder;
            wrist=shoulder+limit(reach,.616f);
            V elbow=hinge(shoulder,wrist,-y+side*x*.6f-f*.56f,.315f,.31f);
            sleeve(shoulder,elbow,wrist,side);
            hand(wrist,palmDir,palmBack,side,open);
        }
        if(r.gravity.left>0){
            // Transform limbs around the same moving eye pivot as the camera.
            V eye=r.p+y*(r.eye+r.recoil*motion);
            V turn=eye+r.gravity.eyeOffset*r.gravity.blend();
            for(size_t i=first;i<m.data.size();i++){
                auto &v=m.data[i];
                v.pos=turn+r.gravity.view(v.pos-eye);
                v.normal=r.gravity.view(v.normal);
            }
        }
    }
};
} // namespace gs
