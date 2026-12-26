#pragma once
#include "architecture.hpp"
namespace gs {
struct TransitArt {
    Batch &m;
    void tracks(Cell id,u64 seed,int lod){
        if(!Land::thoroughfare(id.x)||lod>1)return;
        // Each moulded rail is one continuous extrusion. Use the same six
        // bend samples as the pavement so the head never dives into the bed.
        for(int sign:{-1,1}){
            float trim=Borough::aisle(sign<0?id:id+CZ,seed);
            int bend=Fold::turn(id,sign);
            auto grade=Fold::grade(id,sign);
            float edge=Borough::streetEdge(id,sign);
            float seat=bend?edge-trim:edge;
            V across=X*sign,up=Y;
            V p={40.f,Borough::street,0};
            auto advance=[&](V q,V next){
                for(float side:{-1.f,1.f}){
                    V a=p+across*(side*.837f),b=q+across*(side*.837f);
                    auto strip=[&](float l,float y,float r,float h,Ink ink){
                        m.quad(a+across*l+up*y,b+across*l+next*y,
                               b+across*r+next*h,a+across*r+up*h,ink);
                    };
                    strip(-.17f,0,-.14f,.026f,Deep);
                    strip(-.14f,.026f,-.052f,.026f,Deep);
                    strip(-.052f,.026f,-.052f,.043f,Steel);
                    strip(-.052f,.043f,.052f,.043f,Steel);
                    strip(.052f,.043f,.052f,.026f,Steel);
                    strip(.052f,.026f,.14f,.026f,Deep);
                    strip(.14f,.026f,.17f,0,Deep);
                }
                p=q;up=next;
            };
            advance({40.f,Borough::street,sign*seat},Y);
            if(bend){
                float radius=trim/grade.ratio;
                for(int i=1;i<=6;i++){
                    float a=fabsf(grade.theta)*.5f*i/6;
                    advance({40.f,Borough::street+bend*radius*(1.f-cosf(a)),sign*(seat+radius*sinf(a))},
                            rotate(Y,X,-sign*bend*a));
                }
            }
            if(Tramway::station(id))for(float side:{-1.f,1.f})
                m.rect({40.f+side*1.755f,Borough::street+.043f,sign*9.f},X*.043f,-Z*9.f,Yellow);
        }
    }
    void coach(const Tramway::Car& car,float distance){
        constexpr float a=Tramway::width*.5f,b=Tramway::apron,c=Tramway::length*.5f;
        bool close=distance<78,nearby=distance<159;
        Ink trim=imod(car.line,10)==0?Vermilion:Yellow;
        m.casing(Y*1.64f,{2*a,2.44f,2*c-.12f},.19f,China);
        m.casing(Y*.52f,{2*a-.08f,.73f,2*c-.034f},.13f,Deep);
        m.casing(Y*(b-.13f),{2*a-.16f,.26f,2*c},.1f,trim);
        if(!nearby)return;
        for(int k:{-1,1}){
            V n=X*k,u=-Z*k;
            V p=n*(a+.01f);
            m.rect(p+Y*1.93f,u*(c-.11f),Y*.64f,Carbon);
            m.rect(p+Y*.87f,u*(c-.096f),Y*.184f,trim);
            m.rect(p+Y*2.56f,u*(c-.12f),Y*.047f,trim);
            for(int i=-2;i<=2;i++){
                float z=i*1.476f;
                V glass=p+Y*1.964f+u*z+n*.007f;
                bool door=(std::abs(i)==1);
                if(door){
                    V panel=glass-Y*.33f;
                    m.rect(panel,u*.72f,Y*1.09f,Slate);
                    m.rect(panel+n*.006f,u*.673f,Y*1.04f,trim);
                    m.rect(glass+n*.011f,u*.58f,Y*.475f,Tint);
                    if(close){
                        m.rect(panel+n*.018f,u*.038f,Y*1.04f,Carbon);
                        m.rect(panel+n*.022f+Y*.964f,u*.42f,Y*.056f,car.stopped?Light:Yellow);
                    }
                }else{
                    m.rect(glass,u*.65f,Y*.513f,Tint);
                    m.rect(glass+n*.005f+Y*.368f,u*.6f,Y*.07f,Light);
                    if(close){
                        m.rect(glass+n*.008f+u*.21f,u*.016f,Y*.52f,Deep);
                        m.rect(glass+n*.017f-Y*.35f,u*.57f,Y*.035f,Yellow);
                    }
                }
            }
            if(!close)continue;
            V route=p+Y*1.157f+n*.009f;
            lettering(m,route,u,Y,.168f,car.line?"WEST":"NINE",Deep);
            for(float track:{-1.f,1.f}){
                V wheel=Z*track*2.81f+n*.8f+Y*.299f;
                m.pipe(wheel-n*.21f,wheel+n*.21f,.367f,.367f,Carbon,11);
                m.pipe(wheel+n*.19f,wheel+n*.27f,.192f,.192f,Metal,9);
                V box=p*.84f+Z*track*2.54f+Y*.35f;
                m.box(box,{.15f,.33f,1.77f},Slate);
            }
        }
        for(float k:{-1.f,1.f}){
            V hub=Z*(k*(c-.039f));
            V n=Z*k,x=X*k;
            if((k<0&&car.first)||(k>0&&car.last)){
                V pane=hub+Y*1.923f+n*.02f;
                m.rect(pane,x*1.183f,Y*.74f,Deep);
                m.rect(pane+n*.01f-Y*.09f,x*1.084f,Y*.487f,Glass);
                m.rect(pane+n*.018f+Y*.498f,x*.94f,Y*.151f,Black);
                if(close)lettering(m,pane+n*.027f+Y*.498f,x,Y,.178f,
                    k<0?"RESERVOIR":"FERRY",Yellow);
                for(float edge:{1.f,-1.f}){
                    V foot=hub+x*(edge*.87f)+Y*.864f;
                    m.casing(foot,{.555f,.397f,.127f},.081f,Black);
                    m.casing(foot+n*.065f,{.378f,.12f,.072f},.039f,
                        k*float(imod(car.line,10)==0?1:-1)<0?Light:Vermilion);
                }
                m.box(hub+Y*.352f,{2.21f,.18f,.117f},Metal);
            }else{
                m.casing(hub+Y*1.52f+n*.174f,{2.06f,2.36f,.481f},.148f,Rubber);
                if(close)m.casing(hub+Y*1.52f+n*.182f,{2.15f,2.4f,.065f},.112f,Metal);
            }
        }
        if(!close)return;
        V top=Y*(b+.004f);
        m.rect(top,X*1.041f,-Z*3.89f,Steel);
        m.rect(top+Y*.004f,X*.823f,-Z*2.628f,DarkPlate);
        for(float k:{-1.f,1.f}){
            m.rect(top+Y*.012f+X*.964f*k,X*.047f,-Z*3.84f,Chalk);
            m.rect(top+Y*.009f+Z*1.82f*k,X*.684f,-Z*.687f,Grating);
            m.rect(top+Y*.012f+Z*3.423f*k,X*1.019f,-Z*.061f,Yellow);
        }
        m.rect(top+Y*.012f,X*.685f,-Z*.681f,Deep);
        numeral(m,top+Y*.014f,X,-Z,.795f,car.n+1,Chalk);
    }

    void mail(const ParcelHoist& chain,double t,V eye){
        V mid=chain.axle+Y*(chain.rise*.5f);
        float d=len(eye-mid);
        if(d>192.f)return;
        const bool close=d<62.f;
        float a=chain.angle(t);
        float r=chain.radius;
        for(float k:{1.f,-1.f}){
            V lower=chain.axle+X*(k*chain.gauge);
            for(V origin:{lower,lower+Y*chain.rise}){
                V pivot=origin+X*k*.151f;
                if(close){
                    m.band(pivot,Z*k,-Y,r+.046f,.283f,Hibiscus,32);
                    m.band(pivot+X*k*.012f,Z*k,-Y,r-.092f,.041f,Suncloth,32);
                }
                for(int j=0;j<8;j++){
                    float theta=a+j*pi*.25f;
                    V h=Z*cosf(theta)-Y*sinf(theta);
                    m.bar(pivot+h*.252f,pivot+h*(r-.26f),.178f,.135f,j?Enamel:Lime,1,X);
                    if(close)m.pipe(pivot+h*r-X*.059f,pivot+h*r+X*.059f,.097f,.089f,Sandstone,6);
                }
                m.pipe(pivot-X*.248f,pivot+X*.248f,.417f,.417f,Steel,12);
            }
        }
        for(int i=0;i<chain.slots;++i){
            V p=chain.center(t,i);
            V top=chain.deck(t,i);
            const Ink livery[]={Ultramarine,Enamel,Fir,Hibiscus,Enamel};
            Ink tint=livery[i%5];
            V r=chain.tray*.5f;
            m.casing(p,chain.tray,.137f,tint);
            if(!close)continue;
            for(float k:{1.f,-1.f}){
                V face=p+Z*(k*(r.z+.009f));
                m.rect(face,X*(k*1.29f),Y*.494f,Cinder);
                V at=face+Z*(k*.01f);
                m.rect(at,X*(k*1.194f),Y*.432f,Enamel);
                for(int box=0;box<3;box++){
                    float x=.781f*(box-1)*k;
                    V parcel=at+X*x-Y*.048f+Z*(k*.016f);
                    m.rect(parcel,X*(k*.363f),Y*.317f,(i+box)%3?Sandstone:Lime);
                    m.rect(parcel+Z*(k*.006f),X*(k*.046f),Y*.316f,Bark);
                    m.rect(parcel+X*(k*.17f)+Z*(k*.011f)+Y*.087f,X*(k*.098f),Y*.066f,Light);
                }
                V pin=p+X*(r.x*k);
                m.pipe(pin,pin+X*(k*(chain.gauge-r.x)),.121f,.159f,Deep,7);
                V label=pin+X*(k*.023f)-Z*.623f;
                m.rect(label,-Z*(k*.248f),Y*.294f,Lime);
                numeral(m,label+X*k*.008f,-Z*k,Y,.472f,(i+1)%10,Deep);
                m.rect(top+X*(k*1.154f)+Y*.012f,X*.072f,-Z*.924f,Suncloth);
            }
            m.rect(top+Y*.006f,X*1.046f,-Z*.971f,Grating);
        }
    }
    void winch(const LiftCar &lift,double t,V eye){
        auto [x,y,z]=lift.face;
        V base=lift.at(t),weight=lift.ballast(t),head=lift.foot+y*(lift.rise+5.92f);
        V mid=base-y*(lift.h*.5f);
        float a=lift.width*.5f,b=lift.h*.5f,c=lift.depth*.5f;
        bool near=len2(base-eye)<sq(71.f);
        bool stopped=lift.still(t);
        Ink coat=lift.phase==0.f?Vermilion:Yellow;
        m.casing(mid,{2*a,2*b,2*c},.19f,coat,lift.face);
        m.box(base-y*.088f,{2*a,.176f,2*c},Steel,lift.face);
        m.box(mid-y*(b-.17f),{2*a,.28f,2*c+.09f},Deep,lift.face);
        m.box(weight,{2.44f,4.21f,.89f},Metal,lift.face);
        for(float k:{-1.f,1.f}){
            V face=mid+x*(k*(a+.018f));
            V u=-z*k;
            m.rect(face,u*(c-.29f),y*1.28f,Deep);
            m.rect(face+x*k*.01f-y*.18f,u*(c-.48f),y*1.05f,Louver);
            m.rect(face+x*k*.027f+y*1.08f,u*(c-.46f),y*.068f,stopped?Light:Yellow);
            if(near){
                V seam=face+x*k*.03f-y*.18f;
                m.rect(seam,u*.049f,y*1.07f,Carbon);
                V sign=seam+x*k*.02f-u*.81f;
                m.rect(sign,u*.57f,y*.235f,Chalk);
                lettering(m,sign+x*k*.009f,u,y,.254f,"POST",Deep);
                for(int side:{-1,1}){
                    V corner=mid+u*(side*(c-.103f))+x*k*(a+.002f);
                    m.box(corner,{.124f,3.16f,.122f},Deep,lift.face);
                    V stripe=base+x*k*(a-.192f)+z*(side*(c-.35f));
                    m.rect(stripe+y*.008f,x*.16f,-z*.28f,coat);
                }
                m.rect(base+x*k*1.59f+y*.003f,x*.03f,-z*1.58f,Chalk);
                m.rect(base+z*k*1.79f+y*.013f,x*1.44f,-z*.06f,Yellow);
            }
            V bottom=base-y*.77f+z*(k*2.22f);
            V up=head+z*(k*2.21f);
            for(float j:{-1.f,1.f}){
                m.pipe(bottom+x*(j*.55f),up+x*(j*.55f),.049f,.049f,Black,5);
                m.pipe(weight+x*j,head+z*3.17f+x*j,.063f,.063f,Carbon,5);
            }
        }
        if(!near)return;
        m.rect(base+y*.002f,x*1.41f,-z*1.61f,Grating);
        m.rect(base+y*.009f,x*1.12f,-z*.47f,Deep);
        lettering(m,base+y*.019f,x,-z,.518f,"MAIL",Chalk);
        for(int j=-3;j<=3;j++)
            m.box(weight+y*(j*.533f),{2.49f,.443f,.94f},j==2?coat:Slate,lift.face);
    }
};
} // namespace gs
