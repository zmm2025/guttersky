#pragma once
#include "architecture.hpp"
namespace gs {

// The little glazed boilers are serviced from above. The first car
// carries a bank of articulated inspection lenses instead of a cab.
struct LighterArt {
    Batch& m;
    const Lamplighter& worker;
    double time;
    int index;
    Frame3 f;
    int lod;
    Ink color;
    LighterArt(Batch& batch,const Lamplighter& lamp,double t,int i,float range)
        :m(batch),worker(lamp),time(t),index(i),f(lamp.deck(t,i)),
         lod(range<37.f?0:range<84.f?1:range<152.f?2:3),
         color(lamp.train%3==0?Suncloth:lamp.train%3==1?Fired:Enamel){}
    V pt(float x,float y,float z)const{return f.point({x,y,z});}
    void shell(V p,V d,float r,Ink coat,float gain=1.f){
        if(lod>=2)m.box(f.point(p),d,coat,f.b,gain);
        else m.casing(f.point(p),d,r,coat,f.b,gain);
    }
    void leg(int i){
        auto l=worker.leg(time,index,i);
        V hip=l.hip,knee=l.knee,ankle=l.ankle;Frame3 pad=l.pad;bool planted=l.planted;
        V up=pad.b.y,x=pad.b.x,z=pad.b.z;
        V p=pad.p;
        float side=(i&1)?1.f:-1.f;
        if(lod>1){
            m.bar(hip,knee,1.481f,1.156f,Verdigris,1,z);
            m.bar(knee,ankle,.798f,.839f,Bronze,1,z);
            m.box(p+up*.289f,{1.42f,.622f,2.241f},Deep,pad.b);
            return;
        }
        V u=norm(knee-hip),v=norm(ankle-knee);
        V axle=norm(cross(u,v),z);
        if(dot(axle,z)<0)axle=-axle;
        V a=hip+u*.311f,b=knee-u*.36f;
        m.casing((a+b)*.5f,{1.286f,1.47f,len(b-a)},.292f,color,Basis::along(u,axle));
        m.pipe(hip-u*.364f,hip+u*.74f,.953f,.812f,Deep,8);
        m.pipe(knee-axle*.917f,knee+axle*.917f,.844f,.844f,Carbon,10);
        m.pipe(knee+v*.4f,knee+v*2.936f,.574f,.463f,Bronze,8);
        m.pipe(knee+v*2.888f,ankle,.411f,.351f,Steel,8);
        m.casing(p+up*.312f,{1.37f,.62f,2.154f},.141f,Deep,pad.b);
        m.casing(p+up*.123f,{1.449f,.287f,2.318f},.117f,Rubber,pad.b);
        m.casing(p+up*.663f,{1.089f,.497f,1.297f},.156f,Verdigris,pad.b);
        m.box(p+x*side*.691f+up*.445f,{.093f,.122f,1.783f},planted?Yellow:Ice,pad.b);
        if(lod)return;
        for(float t:{-1.f,1.f}){
            V dir=axle*t;
            m.pipe(knee+dir*.883f,knee+dir*1.089f,.644f,.619f,Bronze,10);
            m.pipe(knee+dir*1.079f,knee+dir*1.144f,.391f,.314f,Zinc,9);
            m.pipe(knee+dir*1.14f,knee+dir*1.207f,.219f,.189f,side>0?Light:Yellow,8);
            V rod=knee+v*.787f+dir*.714f,foot=ankle-v*.139f+dir*.478f;
            V pivot=lerp(rod,foot,.62f);
            m.pipe(rod,pivot,.178f,.164f,Deep,7);
            m.pipe(pivot,foot,.084f,.078f,Steel,6);
            m.pipe(pivot-v*.083f,pivot+v*.081f,.184f,.192f,Yellow,7);
            m.bar(knee+dir*.788f,knee+v*.831f+dir*.74f,.296f,.281f,Slate);
            for(int j=0;j<3;j++){
                V at=lerp(a,b,.24f+j*.19f)+dir*.73f;
                m.bar(at-cross(axle,u)*.339f,at+cross(axle,u)*.339f,.143f,.074f,Yellow,1,dir);
            }
        }
    }
    void lantern(){
        V face=pt(0,-1.676f,-4.743f);
        V up=f.b.y,x=f.b.x,n=-f.b.z;
        shell({0,-1.701f,-4.844f},{7.923f,2.31f,.876f},.598f,Bronze);
        shell({0,-1.473f,-5.298f},{7.367f,1.81f,.387f},.715f,Carbon);
        shell({0,-1.394f,-5.518f},{6.944f,.345f,.129f},.092f,Yellow);
        if(lod>1)return;
        for(int i=-2;i<=2;i++){
            float r=i==0?.846f:abs(i)==1?.567f:.344f;
            V p=face+x*(1.41f*i)+n*.747f;
            float t=float(fmod(time,38.))*1.124f+i*.713f;
            V aim=norm(n+up*(.31f+.362f*sinf(t))+x*(.392f*cosf(t*.84f)));
            m.pipe(p-n*.297f,p+n*.217f,r*1.161f,r,Bronze,13);
            m.pipe(p+aim*.057f,p+aim*.473f,r*.946f,r*.791f,Deep,14);
            m.pipe(p+aim*.453f,p+aim*.532f,r*.626f,r*.526f,i?Ice:Light,14);
            m.pipe(p+aim*.528f,p+aim*.571f,r*.326f,r*.316f,Cinder,10);
        }
        for(float k:{-1.f,1.f}){
            V start=face+x*(k*3.427f)+n*.231f;
            V j=start+n*1.785f+up*.543f+x*k*.51f;
            V e=start+n*2.941f+up*(2.f+.179f*sinf(float(time)*3.75f))+x*k*1.47f;
            m.pipe(start,j,.201f,.148f,Bronze,7);
            m.pipe(j,e,.106f,.083f,Carbon,7);
            m.pipe(e-up*.223f,e+up*.169f,.177f,.117f,Light,7);
        }
    }
    void boiler(){
        V y=f.b.y;
        V base=f.p+y*.318f,top=f.p+y*3.68f;
        shell({0,.397f,0},{4.739f,.583f,4.588f},.147f,Bronze);
        shell({0,3.674f,0},{4.472f,.628f,4.379f},.194f,Verdigris);
        m.pipe(base,top,2.039f,1.873f,Opal,lod>1?8:18);
        if(lod>1)return;
        for(int i=0;i<10;i++){
            float a=i*tau*.1f;
            V dir=f.b.x*cosf(a)+f.b.z*sinf(a);
            V u=base+dir*2.117f,v=top+dir*2.01f;
            m.pipe(u,v,.191f,.146f,Cinder,7);
            if(i%2)continue;
            m.pipe(u+y*.465f,u+y*.789f,.26f,.248f,Bronze,7);
            m.pipe(v-y*.714f,v-y*.417f,.24f,.266f,Bronze,7);
        }
        m.pipe(top+y*.27f,top+y*.467f,1.67f,1.53f,Bronze,14);
        m.pipe(top+y*.461f,top+y*.486f,1.176f,1.176f,Deep,14);
        m.band(top+y*.492f,f.b.x,-f.b.z,1.087f,.089f,Ice,16);
    }
    void bake(){
        auto [x,y,z]=f.b;
        V d=worker.size;
        shell({0,-2.157f,0},{8.71f,2.591f,9.247f},.573f,Cinder);
        shell({0,-1.191f,0},{d.x+.218f,1.767f,d.z-.167f},.491f,color);
        shell({0,-.231f,0},{d.x,.462f,d.z},.117f,Metal);
        m.rect(pt(0,.012f,0),x*3.619f,-z*4.764f,index%3?Zinc:Plank);
        if(index==0)lantern();
        if(worker.cargo(index))boiler();
        for(int i=0;i<4;i++)leg(i);
        for(float sign:{-1.f,1.f}){
            shell({4.688f*sign,-1.139f,.175f},{.727f,1.127f,4.187f},.282f,Bronze);
            shell({5.066f*sign,-1.03f,.287f},{.157f,.29f,3.346f},.044f,index%3?Light:Ice);
            if(lod>1)continue;
            shell({4.54f*sign,-2.273f,0},{.515f,.359f,4.867f},.152f,Deep);
            for(int i=0;i<4;i++){
                float at=i*2.322f-3.53f;
                V a=pt(4.031f*sign,.018f,at);
                m.rect(a,x*.263f,-z*1.066f,Carbon);
                m.rect(a+y*.013f,x*.179f,-z*.943f,i%3==0?Ice:Yellow);
            }
            m.rect(pt(3.264f*sign,.029f,0),x*.071f,-z*4.671f,Yellow);
            if(lod)continue;
            for(int i=0;i<10;i++){
                V a=pt(4.821f*sign,-1.686f,(i-4.5f)*.326f);
                m.box(a,{.176f,.521f,.116f},Carbon,f.b.turn(x,.316f));
            }
            for(int i=-3;i<=3;i++){
                V a=pt(3.519f*sign,.039f,float(i)*1.416f);
                m.pipe(a,a+y*.022f,.081f,.079f,Steel,6);
            }
        }
        if(index+1<worker.cars()){
            Frame3 next=worker.deck(time,index+1);
            V a=pt(0,-1.281f,4.347f),b=next.point({0,-1.281f,-4.352f});
            m.bar(a,b,3.691f,1.569f,Deep,1,y);
            for(float k:{-1.f,1.f}){
                m.pipe(a+x*k*2.791f,b+x*k*2.791f,.359f,.342f,Bronze,6);
                if(lod>1)continue;
                V A=a+x*k*3.382f,B=b+x*k*3.382f;
                V q=lerp(A,B,.5f)-y;
                m.pipe(A,q,.191f,.184f,Carbon);
                m.pipe(q,B,.185f,.191f,Carbon);
            }
        }
        if(lod>1)return;
        // The condenser inspection covers open from beneath the train.
        for(float k:{-1.f,1.f}){
            V a=pt(k*2.83f,-3.513f,0);
            m.pipe(a-z*4.338f,a+z*4.338f,.282f,.284f,Bronze,8);
            for(int j=-1;j<=1;j++){
                V b=a+z*(j*2.69f);
                m.pipe(b-z*.078f,b+z*.178f,.418f,.38f,Deep,8);
            }
        }
        m.pipe(pt(0,-3.424f,0),pt(0,-3.72f,0),1.927f,1.723f,Metal,14);
        m.band(pt(0,-3.738f,0),x,z,1.497f,.156f,worker.cargo(index)?Coral:Ice,16);
        if(worker.cargo(index))return;
        m.rect(pt(0,.035f,0),x*2.379f,-z*2.38f,Verdigris);
        for(float k:{-1.f,1.f}){
            m.band(pt(0,.048f,0),x,-z,2.054f,.125f,Yellow,16,k*pi*.5f+.168f,pi-.336f);
        }
        numeral(m,pt(-.472f,.065f,0),x,-z,1.424f,worker.train+1,Light);
        numeral(m,pt(.472f,.066f,0),x,-z,1.424f,index+1,Chalk);
        for(float k:{-1.f,1.f})for(int a=-2;a<=2;a++){
            V p=pt(a*1.221f,.04f,k*3.72f);
            m.rect(p,x*.496f,-z*.742f,Carbon);
            if(!lod)for(int i=-3;i<=3;i++)m.rect(p+y*.011f+z*(i*.207f),x*.455f,-z*.059f,Steel);
        }
    }
};
} // namespace gs
