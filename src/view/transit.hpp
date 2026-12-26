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
    void miner(const Cutter& rig,double time,V eye){
        auto [x,y,z]=rig.rail;
        V p=rig.at(time),q=rig.tool(time);
        if(len2(p-eye)>sq(172.f))return;
        bool close=len2(p-eye)<sq(68.f);
        float bite=rig.bite(time);
        float angle=rig.phase(time)*tau*9.f;
        m.casing(p-y*1.543f,{6.12f,3.06f,7.376f},.382f,Yellow,rig.rail);
        m.casing(p-y*1.64f,{6.188f,1.846f,7.447f},.39f,Cinder,rig.rail);
        m.casing(p+x*2.161f+y*.562f,{1.782f,1.124f,4.152f},.14f,Vermilion,rig.rail);
        m.rect(p-x*.661f,x*1.86f,-z*3.325f,DarkPlate);
        m.rect(p-x*2.733f+y*.012f,x*.081f,-z*3.36f,Ice);
        m.box(p+x*4.33f-y*1.61f,{2.76f,1.87f,3.14f},Steel,rig.rail);
        m.pipe(q-z*2.54f,q+z*2.54f,1.717f,1.717f,DarkPlate,18);
        for(float side:{-1.f,1.f}){
            V face=p+z*(side*3.746f)-y*1.59f;
            m.rect(face,x*(side*2.751f),y*.662f,Deep);
            for(float u:{-2.18f,2.18f})
                m.rect(face+x*u+z*(side*.029f),x*(side*.283f),y*.228f,Light);
            for(float u:{-2.012f,1.903f}){
                V hub=p-y*2.924f+z*(side*2.527f)+x*u;
                m.pipe(hub-x*.53f,hub+x*.53f,.494f,.494f,Carbon,12);
                m.pipe(hub-x*.54f,hub+x*.54f,.28f,.28f,Enamel,10);
            }
            V pivot=p+x*3.07f-y*1.576f+z*(side*2.94f);
            V wrist=q+z*(side*2.841f);
            m.bar(pivot,wrist,1.047f,.896f,Yellow);
            m.pipe(pivot+y*.62f,wrist+y*.51f,.179f,.146f,Steel,7);
            m.pipe(wrist-z*.413f,wrist+z*.413f,.732f,.732f,Vermilion,12);
            if(close){
                m.band(wrist+z*(side*.422f),x*side,y,.51f,.116f,Chalk,16,angle*side,pi*1.36f);
                lettering(m,face+z*(side*.041f),x*side,y,.682f,"CUT",Suncloth);
                if(side>0)for(int i=-5;i<=5;i++){
                    V g=p+x*1.224f+y*.634f+z*(i*.328f);
                    m.rect(g,z*.064f,y*.367f,Carbon);
                }
                m.rect(p-y*1.641f-x*3.104f+z*(side*2.614f),z*.399f,y*.428f,Ice);
            }
        }
        if(close)lettering(m,p-x*.732f+y*.021f,x,-z,.914f,"SALT",Chalk);
        for(int row=-3;row<=3;row++){
            V at=q+z*(row*.711f);
            m.pipe(at-z*.189f,at+z*.189f,1.952f,1.952f,row%2?Coral:Steel,close?18:9);
            if(!close)continue;
            for(int j=0;j<10;j++){
                float a=angle+j*tau/10.f+row*.258f;
                Basis wheel=rig.rail.turn(z,a);
                m.box(at+wheel.x*2.041f,{.478f,.254f,.382f},j%3?Chalk:Yellow,wheel);
            }
        }
        if(close&&bite>.05f){
            Rng grit{rig.id};
            for(int i=0;i<44;i++){
                float t=fmodf(2.71f*rig.phase(time)*20.4f+grit.uniform(),1.f);
                V along=x*grit.range(.843f,2.26f)+z*grit.range(-1.13f,1.13f);
                V dust=q+x*1.793f+z*grit.range(-2.14f,2.14f)-along*t-y*(.32f+t*(1.271f+6.14f*t));
                float w=grit.range(.021f,.105f)*bite*(1.f-t);
                m.tri(dust+z*w,dust-z*w,dust+y*(w*3.19f),Batch::mat(i%5?Chalk:Light));
            }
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
            m.rect(p+Y*1.9f,u*(c-.11f),Y*.61f,Carbon);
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
            m.rect(top+Y*.012f+Z*3.423f*k,X*.91f,-Z*.061f,Yellow);
        }
        m.rect(top+Y*.012f,X*.685f,-Z*.681f,Deep);
        numeral(m,top+Y*.014f,X,-Z,.795f,car.n+1,Chalk);
    }

    void winder(const WarpHoist& line,double time,V eye){
        // The travelling cases carry a bolt of fabric. The flat lid is
        // supported by the two cheek plates, clear of the turning axle.
        // Each stroke finishes on the impact in the mill recording.
        // A short dwell lets the comb beat the weft down at the selvage.
        float angle=tau*Loom::cycle(time-.087,2);
        float c=cosf(angle),position=c*(1.382f-.382f*c*c);
        float stroke=ease(.74f,1.f,fabsf(c));
        for(float level:Loom::frames){
            V base={line.axle.x,level,line.axle.z};
            if(len2(base-eye)>sq(69.f))continue;
            for(float sign:{-1.f,1.f}){
                V n=Z*sign;
                V p=base+n*1.362f+Y*2.352f;
                V s=p+X*(2.365f*position*sign);
                m.casing(s,{1.22f,.405f,.223f},.098f,Hibiscus);
                m.pipe(s-X*.511f+n*.124f,s+X*.511f+n*.124f,.08f,.08f,Light,6);
                V reed=p+n*.192f+Y*(.936f-.52f*stroke);
                m.box(reed,{6.23f,.182f,.113f},Bronze);
                for(float k:{-1.f,1.f})
                    m.box(reed+X*(2.867f*k)+Y*.299f,{.122f,.617f,.096f},Apricot);
            }
        }
        float phase=line.angle(time);
        for(float sign:{1.f,-1.f}){
            V origin=line.axle+X*(sign*line.gauge);
            for(float h:{0.f,line.rise}){
                V p=origin+Y*h;
                if(len2(p-eye)>sq(131.f))continue;
                V out=X*sign;
                for(int j=0;j<6;j++){
                    float t=phase+j*tau/6;
                    V spoke=Y*sinf(t)-Z*cosf(t);
                    m.bar(p+spoke*.676f,p+spoke*(line.radius-.11f),.286f,.283f,Bronze,.91f,X);
                }
                for(float side:{1.f,-1.f}){
                    V c=p+out*(side*.21f);
                    m.band(c,Y,Z*(side*sign),line.radius+.187f,.649f,Verdigris,26);
                    m.band(c+out*(side*.021f),Y,Z*(side*sign),line.radius-.229f,.062f,Light,26);
                }
                m.pipe(p-out*.327f,p+out*.352f,.914f,.815f,Bronze,14);
            }
        }
        for(int j=0;j<line.slots;j++){
            V p=line.center(time,j);
            float distance=len(p-eye);
            if(distance>154.f)continue;
            Ink dye=j%6==0?Hibiscus:j%6==1?Ultramarine:j%6==2?Enamel:j%6==3?Apricot:j%6==4?SeaGlass:Petal;
            V deck=p+Y*(line.tray.y*.5f),base=p-Y*1.744f;
            m.casing(deck-Y*.226f,{line.tray.x,.452f,line.tray.z},.127f,Verdigris);
            m.casing(base+Y*.14f,{5.971f,.352f,3.428f},.149f,Bronze);
            m.pipe(p-X*2.37f,p+X*2.37f,1.254f,1.254f,dye,distance<50?18:9);
            for(float sign:{-1.f,1.f}){
                V side=X*sign,q=p+side*2.651f;
                m.casing(q-Y*.084f,{.53f,2.893f,3.172f},.132f,Cinder);
                m.pipe(q+side*.219f,q+side*.482f,.84f,.785f,Bronze,10);
                if(distance>=65.f)continue;
                m.pipe(q+side*.484f,q+side*.635f,.584f,.583f,Slate,12);
                V spin=Y*cosf(phase*.582f+j)+Z*sinf(phase*.582f+j);
                m.bar(q+side*.661f-spin*.318f,q+side*.661f+spin*.318f,.073f,.038f,Light,1,side);
                V rim=p+Z*(sign*1.825f)+Y*1.555f;
                m.rect(rim,X*(sign*2.564f),Y*.085f,dye);
                m.rect(rim+Z*(sign*.012f),X*(sign*.73f),Y*.043f,Light);
                m.pipe(p+side*2.199f,p+side*2.31f,1.29f,1.29f,Chalk,18);
            }
            if(distance>=49.f)continue;
            for(int i=-8;i<=8;i++){
                V q=p+X*(i*.24f);
                m.pipe(q-X*.025f,q+X*.025f,1.262f,1.262f,i%5?dye:Suncloth,18,false,i%3?.805f:1.131f);
            }
            m.rect(deck+Y*.006f,X*2.86f,-Z*1.513f,Grating);
            for(float k:{-1.f,1.f}){
                V q=deck+Y*.019f+Z*(k*1.622f);
                m.rect(q,X*2.581f,-Z*.046f,Suncloth);
                m.rect(deck+Y*.013f+X*(k*1.692f),X*.39f,-Z*1.215f,Bronze);
            }
        }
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
        m.casing(mid-y*.052f,{2*a,2*b-.104f,2*c-.065f},.19f,coat,lift.face);
        m.box(base-y*.088f,{2*a,.176f,2*c},Steel,lift.face);
        m.box(mid-y*(b-.17f),{2*a+.072f,.28f,2*c+.09f},Deep,lift.face);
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
                if(k>0)m.pipe(weight+x*j,head+z*3.17f+x*j,.063f,.063f,Carbon,5);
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
