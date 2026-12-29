#pragma once
#include "interior.hpp"

namespace gs {
struct MarketArt:Interior {
    using Interior::Interior;
    int trade()const{return int(site.dims.y);}
    int variation()const{return int(site.dims.z);}
    Ink lacquer(int n)const{
        constexpr Ink dye[][4]={{Enamel,Hibiscus,Suncloth,Zinc},{Ultramarine,Enamel,SeaGlass,Verdigris},
                                {Hibiscus,Bronze,Ultramarine,Enamel},{Zinc,Cinder,Fired,Bronze}};
        return dye[trade()][imod(n,4)];
    }
    void furnace(){
        if(lod>1)return;
        // Refractory bricks, a gas manifold and the charging grate.
        for(int i=-6;i<=6;i++){
            float u=.429f*i;
            float top=1.933f+sqrtf(sq(2.824f)-sq(u));
            cut(u,top*.5f,-1.171f,.417f,top,1.737f,i%2?Vermilion:OchreCanvas,1.18f);
            for(int j=0;j<4;j++){
                float H=top*rng.range(.414f,.956f);
                V a=at(u+.083f*j-.11f,.136f,-.281f);
                m.tri(a-x*.156f,a+x*.117f,a+y*H+x*rng.range(-.35f,.35f)+z*.106f,Batch::mat(j%2?Yellow:Light,.926f));
            }
            m.pipe(at(u,-.09f,.183f),at(u,top,.184f),.079f,.091f,Zinc,6);
        }
        cut(0,.449f,.234f,6.627f,.128f,.192f,Cinder);
        cut(0,1.537f,.218f,6.143f,.117f,.137f,Bronze);
        if(lod)return;
        for(int i=0;i<7;i++){
            float v=5.177f+.448f*i;
            cut(0,v,.15f,6.043f,.384f,.387f,i%2?Zinc:Cinder);
            tile(0,v,.366f,5.646f,.168f,i%3?Vermilion:Light);
            for(int j=-2;j<=2;j++)
                cut(1.02f*j,v,.38f,.137f,.386f,.162f,Bronze);
        }
        for(float k:{-1.f,1.f}){
            V q=at(3.664f*k,1.46f,.417f);
            m.pipe(q-z*.554f,q,.149f,.111f,Steel,7);
            m.band(q+z*.026f,x,y,.477f,.071f,Vermilion,18);
            for(int i=0;i<3;i++){
                float a=2.0944f*i;
                V d=x*cosf(a)+y*sinf(a);
                m.bar(q,q+d*.441f,.053f,.052f,Bronze,1,z);
            }
        }
    }
    void landing(){
        if(lod>1)return;
        int tier=variation()/2;
        bool outer=variation()&1;
        static constexpr const char *levels[][4]={
            {"CELLAR","TRAMS","MARKET","LOFTS"},
            {"DRAINS","TRAMS","CANAL","GARDEN"},
            {"STORES","TRAMS","BAZAAR","HOMES"},
            {"PUMPS","TRAMS","FORGE","STUDIOS"}
        };
        const char *name=outer?(tier<2?"STORES":"FLATS"):levels[trade()][tier];
        Ink enamel=lacquer(tier+outer);
        float span=std::min(w-.93f,5.16f),left=-span*.5f+.729f;
        // A vitreous enamel plate on the riser, with the storey cast
        // into a separate roundel. The pipework continues behind it.
        m.casing(at(0,2.144f,.067f),{span,1.455f,.162f},.23f,Bronze,site.frame);
        m.casing(at(0,2.144f,.147f),{span-.127f,1.327f,.082f},.171f,Cinder,site.frame);
        V boss=at(left,2.144f,.201f);
        m.band(boss,x,y,.545f,.523f,enamel,16);
        m.band(boss+z*.018f,x,y,.548f,.039f,Lime,16);
        numeral(m,boss+z*.041f,x,y,.633f,tier+1,Light);
        float height=std::min(.469f,(span-1.672f)/(.804f*std::strlen(name)));
        lettering(m,at(.563f,2.141f,.231f),x,y,height,name,Light);
        cut(0,1.046f,.069f,w-.073f,.161f,.174f,Bronze);
        cut(0,.797f,.045f,w-.036f,.078f,.098f,enamel);
        cut(0,.293f,.056f,w-.052f,.541f,.125f,Zinc);
        if(lod)return;
        for(float k:{-1.f,1.f}){
            float u=k*(w*.5f-.208f);
            m.pipe(at(u,.062f,.186f),at(u,h,.186f),.104f,.104f,Bronze,7);
            for(float v:{.661f,1.318f,3.173f,h-1.748f}){
                V joint=at(u,v,.185f);
                m.pipe(joint-y*.115f,joint+y*.115f,.159f,.159f,enamel,7);
            }
            for(float j:{-1.f,1.f}){
                V fixing=at((span*.5f-.213f)*k,2.144f+j*.491f,.187f);
                m.pipe(fixing,fixing+z*.038f,.04f,.045f,Lime,6);
            }
        }
        // Timetables clipped to the brass strip below the destination.
        int notes=2+rng.pick(4);
        for(int i=0;i<notes;++i){
            V card=at(.36f*i-w*.344f,1.285f,.195f);
            m.rect(card,x*.151f,y*.184f,i==1?Apricot:Plaster);
            for(int j=0;j<3;j++)m.rect(card+z*.012f+y*(.084f-.054f*j),x*.104f,y*.012f,j?Enamel:Cinder);
            m.rect(card+z*.027f-y*.126f,x*.049f,y*.041f,Hibiscus);
        }
    }
    void glass(){
        if(lod>1)return;
        Ink trim=trade()==Concourse::Water?SeaGlass:Plaster;
        Ink light=rng.chance(.419f)?Light:rng.chance(.54f)?SlateGlass:Enamel;
        float r=w*.416f;
        float leg=h-r-.619f;
        float bottom=.488f;
        V axle=at(0,leg,.411f);
        cut(0,leg*.48f,.122f,r*2.14f,leg*.96f,.245f,Zinc);
        tile(0,(leg+bottom)*.5f,.257f,2*r,leg-bottom,light,.76f);
        m.pipe(axle-z*.39f,axle-z*.154f,r,r,light,lod?12:22,true,.702f,z);
        // Overlap only the glass. The arch projects past the round head.
        m.band(axle,x,y,r+.135f,.234f,trim,lod?9:18,0,pi);
        if(!lod)m.band(axle+z*.039f,x,y,r+.27f,.066f,Bronze,22,0,pi);
        for(float k:{-1.f,1.f}){
            cut(k*(r+.046f),leg*.5f,.241f,.234f,leg,.34f,trim);
            cut(k*(r+.046f),leg-.085f,.274f,.397f,.377f,.5f,Bronze);
        }
        cut(0,leg,.326f,2.01f*r,.218f,.208f,Zinc);
        cut(0,leg*.532f,.311f,1.97f*r,.139f,.161f,Fir);
        cut(0,.386f,.342f,w,.373f,.688f,trim);
        cut(0,leg*.5f,.302f,.138f,leg,.133f,Zinc);
        if(lod)return;
        for(int j=1;j<6;j++){
            float a=pi*j/6.f;
            V q=axle-z*.073f;
            m.bar(q,q+(x*cosf(a)+y*sinf(a))*(r-.062f),.071f,.073f,Zinc,1,z);
        }
        for(float k:{1.f,-1.f})tile(k*r*.5f,leg*.5f+.23f,.31f,.077f,leg-.51f,Fir);
        if(rng.chance(.33f)){
            float dx=.548f*r*(rng.chance(.5f)?1.f:-1.f);
            cut(dx,leg*.299f+.334f,.473f,r*.77f,leg*.522f,.155f,lacquer(rng.pick(4)));
            for(float bp=.684f;bp<leg*.547f;bp+=.271f)tile(dx,bp,.56f,r*.712f,.044f,Zinc);
        }
    }
    void crest(){
        if(lod>2)return;
        Ink dye=lacquer(0);
        m.casing(at(0,0,.16f),{w,h,.373f},.62f,Bronze,site.frame);
        m.casing(at(0,0,.358f),{w-.37f,h-.371f,.124f},.501f,dye,site.frame);
        tile(0,0,.437f,w-1.13f,h-1.035f,Cinder);
        constexpr const char* names[][2]={{"CITRUS","ORANGERIE"},{"CISTERN","WATER HALL"},{"SPICES","MERCHANTS"},{"BRASS","FOUNDRY"}};
        lettering(m,at(0,0,.467f),x,y,1.244f,names[trade()][variation()&1],Light);
        if(lod>1)return;
        for(float k:{-1.f,1.f}){
            V a=at(k*(w*.5f-1.619f),0,.483f);
            m.band(a,x,y,.868f,.121f,Suncloth,18);
            for(int j=0;j<6;j++){
                float a0=tau*j/6.f;
                V d=x*cosf(a0)+y*sinf(a0),v=y*cosf(a0)-x*sinf(a0);
                m.quad(a+d*.084f,a+d*.38f-v*.148f,a+d*.684f,a+d*.38f+v*.148f,Suncloth);
            }
        }
    }
    void produce(float u,float d,Ink dye,float size){
        // Faceted fruit in the open wood bins. Hide bottom facets in the pile.
        V o=at(u,1.442f,d);
        V last=x,last2=x*.627f+y*.744f;
        for(int k=1;k<=6;k++){
            float phase=tau*k/6;
            V edge=x*cosf(phase)-z*sinf(phase);
            V q=edge*.627f+y*.744f;
            m.quad(o+last*size,o+edge*size,o+q*size,o+last2*size,dye);
            m.tri(o+last2*size,o+q*size,o+y*size,Batch::mat(dye,1.06f));
            last=edge;last2=q;
        }
    }
    void grocer(){
        if(lod>1)return;
        int tag=variation();
        Ink stripe=lacquer(tag+rng.pick(3));
        // A canvas awning, painted on both sides, with a scalloped hem.
        int panels=lod?8:13;
        for(int j=0;j<panels;j++){
            float l=w*(float(j)/panels-.5f),r=w*(float(j+1)/panels-.5f);
            Ink dye=j%2?Plaster:stripe;
            for(float sign:{-1.f,1.f}){
                float gap=sign*.082f;
                V a=at(l,4.957f+gap,.129f),b=at(l,4.638f+gap,3.947f);
                V d=x*(r-l);
                if(sign>0)m.quad(a,b,b+d,a+d,dye);
                else m.quad(a,a+d,b+d,b,dye,.864f);
            }
            V root=at(.5f*(l+r),4.726f,3.958f);
            V edge=root-x*(.5f*(r-l))-y*.304f;
            m.quad(root-x*(.5f*(r-l)),edge,edge+x*(r-l),root+x*(.5f*(r-l)),dye);
            for(int i=1;i<=4;i++){
                float a=pi*i/4.f;
                V next=root-x*(.5f*(r-l)*cosf(a))-y*(.304f+.138f*sinf(a));
                m.tri(root-y*.304f,edge,next,Batch::mat(dye));
                edge=next;
            }
        }
        cut(0,5.606f,.334f,w-.276f,1.063f,.538f,Cinder);
        constexpr const char* names[][6]={{"GROVES","YUZU","JUICE","LEMONS","POMELO","PLUMS"},
                                           {"ICE","RAIN","RIVER","REEDS","SALT","PIER"},
                                           {"CLOVE","CHAI","ANISE","TEA","GINGER","CAFE"},
                                           {"LATHE","BRASS","STEEL","MOTOR","LAMPS","GEARS"}};
        lettering(m,at(0,5.601f,.624f),x,y,.71f,names[trade()][tag%6],Light);
        tile(0,.541f,3.109f,w-.692f,.783f,stripe);
        for(float k:{-1.f,1.f})tile(0,.544f+k*.331f,3.132f,w-.835f,.036f,Plaster);
        cut(0,2.097f,.972f,w-.337f,.163f,.664f,Zinc);
        cut(0,2.721f,.638f,w-.191f,.138f,1.274f,Fir);
        cut(0,3.325f,.348f,w-.264f,.901f,.69f,Cinder);
        for(int k=-3;k<=3;++k){
            float u=k*w*.13f;
            tile(u,3.331f,.719f,w*.108f,.74f,rng.chance(.37f)?Light:SlateGlass,.864f);
        }
        float step=(w-.568f)/4.f;
        for(int j=0;j<4;j++){
            float center=(j-1.5f)*step;
            cut(center,1.418f,3.032f,step-.114f,.174f,.086f,Fir);
            cut(center,1.366f,3.087f,.46f,.194f,.044f,Lime);
            tile(center,1.371f,3.121f,.309f,.049f,Cinder);
            if(lod)continue;
            Ink dye=trade()==Concourse::Citrus?(j==0?Hibiscus:Suncloth):lacquer(tag+j);
            if(trade()==Concourse::Spices){
                // Saffron, cinnamon, tea and sumac heaped above the
                // rim of a copper measure. The spoon rests on its lip.
                V pan=at(center,1.415f,2.591f);
                float r=std::min(.416f,step*.41f);
                m.pipe(pan-y*.037f,pan+y*.212f,r*.592f,r,Bronze,10);
                m.pipe(pan+y*.181f,pan+y*.23f,r+.036f,r+.028f,Lime,10);
                Ink ink[]={OchreCanvas,Fir,Herb,RedCanvas};
                V rise=y*rng.range(.39f,.647f);
                m.pipe(pan+y*.219f,pan+rise,r*.968f,.046f,ink[(j+tag)%4],11);
                V grip=pan+z*.218f+y*.396f+x*.173f;
                m.bar(grip-y*.166f-x*.181f,grip+y*.259f+x*.074f,.056f,.043f,Zinc);
            }else if(trade()==Concourse::Water){
                for(int i=0;i<3;i++)crock(center+(i-1)*.316f,1.394f,2.592f,rng.range(.461f,.818f),rng.pick(5));
            }else for(int i=0;i<4;i++)for(float s:{-1.f,1.f}){
                float u=center+(i-1.5f)*step*.231f;
                produce(u,2.609f+s*.182f,dye,rng.range(.141f,.19f));
            }
            for(int i=-1;i<=1;i++){
                float u=center+i*step*.283f;
                if(j%2)crock(u,2.795f,.972f,rng.range(.417f,.739f),rng.pick(5));
                else cut(u,2.396f,.976f,.314f,.429f,.294f,lacquer(rng.pick(4)));
            }
        }
    }
    void bellSign(){
        cut(0,0,.086f,w,h,.184f,Verdigris);
        tile(0,0,.194f,w-.123f,h-.164f,Bronze);
        tile(0,0,.213f,w-.239f,h-.279f,DarkPlate);
        if(lod>1)return;
        lettering(m,at(0,.167f,.235f),x,y,.458f,"BELL COURT",Opal);
        lettering(m,at(0,-.326f,.234f),x,y,.227f,trade()?"WEIGH HOUSE":"CASTING HALL",Marigold);
        for(float s:{-1.f,1.f}){
            cut(w*.383f*s,.833f,.115f,.077f,.662f,.088f,Bronze);
            cut(w*.46f*s,0,.231f,.115f,.593f,.069f,Opal);
        }
    }
    void bell(){
        int n=lod==0?32:lod==1?18:12;
        auto up=[&](float rise){return p+y*(h*rise);};
        auto cast=[&](float low,float high,float a,float b,Ink k,float shade=1){
            m.pipe(up(low),up(high),a*h,b*h,k,n,false,shade,x);
        };
        // Cast rim, sound bow, waist, shoulder, crown. The mouth is open.
        cast(0,.058f,.557f,.582f,Bronze);
        cast(.058f,.121f,.582f,.493f,Marigold,.73f);
        cast(.121f,.214f,.493f,.433f,Bronze);
        cast(.214f,.407f,.433f,.371f,Verdigris);
        cast(.407f,.675f,.371f,.332f,Verdigris,.954f);
        cast(.675f,.792f,.332f,.314f,Bronze);
        cast(.792f,.865f,.314f,.267f,Verdigris);
        cast(.865f,.91f,.267f,.113f,Bronze);
        m.pipe(up(.91f),up(1.f),h*.119f,h*.114f,Bronze,n,true,1,x);
        m.band(p,x,z,h*.558f,h*.074f,Bronze,n);
        cast(.324f,0,.332f,.486f,DarkPlate,.77f);
        m.pipe(up(.326f),up(.342f),h*.339f,h*.328f,Cinder,n,true,.89f,x);
        if(lod>1)return;
        cast(.184f,.202f,.468f,.454f,Marigold);
        cast(.236f,.267f,.436f,.421f,Bronze);
        cast(.643f,.666f,.347f,.345f,Marigold);
        cast(.695f,.725f,.33f,.339f,Marigold,.849f);
        m.pipe(up(.341f),up(-.032f),.022f*h,.024f*h,Bronze,n,true,.847f,x);
        m.pipe(up(-.049f),up(.016f),.059f*h,.083f*h,DarkPlate,n,true,1,x);
        m.pipe(up(.016f),up(.087f),.083f*h,.031f*h,DarkPlate,n,true,.921f,x);
        for(float s:{-1.f,1.f})m.band(up(.919f)+x*(h*s*.126f),x,y,h*.096f,h*.032f,Bronze,10);
        if(!lod)for(int i=0;i<16;i++){
            float a=tau*i/16;
            V n=x*cosf(a)+z*sinf(a),u=cross(y,n);
            V spot=up(.561f)+n*(h*.358f);
            m.rect(spot,u*(.017f*h),(y*.043f-n*.006f)*h,Suncloth);
            m.rect(up(.524f)+n*(h*.365f),u*(.038f*h),y*(.008f*h),Bronze);
        }
    }
    // A face of fired blue enamel. Graduations mark the same time on
    // all four elevations, even as the tower enters a new survey frame.
    void towerDial(){
        float r=h*.5f;
        V c=at(0,r,.157f);
        int n=lod<2?56:24;
        m.pipe(c-z*.261f,c,r*1.08f,r*1.036f,Bronze,n,true,1,y);
        m.pipe(c-z*.071f,c+z*.078f,r*.982f,r*.958f,Ultramarine,n,true,1,y);
        m.band(c+z*.114f,x,y,r*.926f,.078f,Lime,n);
        m.band(c+z*.108f,x,y,r*.604f,.109f,Marigold,n);
        m.band(c+z*.107f,x,y,r*.562f,.044f,Suncloth,n);
        for(int i=0;i<12;i++){
            float t=i*pi/6.f;
            V arm=x*sinf(t)+y*cosf(t),side=cross(arm,z);
            V label=c+arm*(r*.743f)+z*.143f;
            if(lod<2){
                int hour=i?i:12;
                if(hour>9)numeral(m,label-x*.307f,x,y,.831f,1,Opal);
                numeral(m,label+x*(hour>9?.301f:0.f),x,y,.831f,hour%10,Opal);
            }
            m.rect(c+arm*(r*.886f)+z*.126f,side*.058f,arm*.156f,Opal);
            m.rect(c+arm*(r*.44f)+z*.122f,side*.059f,arm*(i%3?.312f:.485f),Suncloth);
            if(!lod)for(int j=1;j<5;j++){
                float a=t+j*tau/60;
                V u=x*sinf(a)+y*cosf(a);
                m.rect(c+u*(r*.884f)+z*.138f,cross(u,z)*.019f,u*.081f,Chalk);
            }
        }
        if(lod<2){
            lettering(m,c+y*.81f+z*.174f,x,y,.386f,"BELL",Opal);
            lettering(m,c-y*.8f+z*.176f,x,y,.334f,"COURT",Chalk);
        }
    }
    void towerHands(double time){
        V c=at(0,h*.5f,.385f);
        for(int i=0;i<3;i++){
            double period=i==0?43200.:i==1?3600.:60.;
            float a=tau*float(fmod(i==2?floor(time):time,period)/period);
            V axis=x*sinf(a)+y*cosf(a);
            float w=i==0?.168f:i==1?.106f:.046f;
            float reach=h*(i==0?.258f:i==1?.39f:.449f);
            m.rect(c+axis*((reach-.688f)*.5f),cross(axis,z)*w,axis*((reach+.688f)*.5f),i==2?Vermilion:Opal);
            c+=z*.056f;
        }
        m.pipe(c-z*.273f,c,.361f,.217f,Bronze,16,true,1,y);
    }
    void dial(){
        // Read seconds until arrival on either side of a cast case.
        int count=lod?36:68;
        m.pipe(p-z*.382f,p+z*.382f,h,h,Zinc,count,true,.853f,y);
        for(float k:{-1.f,1.f}){
            V u=x*k,n=z*k,face=p+n*.557f;
            m.pipe(p+n*.294f,face,h*1.025f,h*.957f,Bronze,count,true,1,y);
            if(lod>1)continue;
            V glass=face+n*.082f;
            m.pipe(face-n*.054f,glass,h*.894f,h*.89f,Lime,count,true,1.19f,y);
            m.band(face+n*.033f,u,y,h*.949f,h*.055f,Cinder,count);
            m.band(glass+n*.031f,u,y,h*.857f,.043f,Bronze,count);
            m.band(glass+n*.037f,u,y,h*.848f,h*.187f,Enamel,11,pi*.5f-float(tau*Tramway::dwell/Tramway::period),
                   float(tau*Tramway::dwell/Tramway::period));
            m.band(glass+n*.029f,u,y,h*.401f,.036f,Bronze,count);
            for(int t=0;t<int(Tramway::period);++t){
                bool major=t%5==0;
                if(!major&&lod)continue;
                float a=float(tau*t/Tramway::period);
                V spoke=y*cosf(a)-u*sinf(a),normal=u*cosf(a)+y*sinf(a);
                V mark=glass+spoke*(h*(major?.754f:.797f));
                m.rect(mark+n*.064f,normal*(major?.071f:.023f),spoke*(major?.292f:.111f),Cinder);
                if(!major)continue;
                V label=glass+n*.072f+spoke*(h*.539f);
                if(t>=10)numeral(m,label-u*.196f,u,y,.473f,t/10,Cinder);
                numeral(m,label+u*(t>=10?.196f:0.f),u,y,.473f,t%10,Cinder);
            }
            lettering(m,glass+n*.061f+y*.783f,u,y,.327f,"NEXT",Cinder);
            lettering(m,glass+n*.062f-y*.619f,u,y,.327f,"TRAM",Cinder);
            if(!lod)for(int i=0;i<16;++i){
                float a=tau*i/16;
                V rivet=face+(u*sinf(a)+y*cosf(a))*(h*.923f);
                m.pipe(rivet+n*.014f,rivet+n*.083f,.064f,.052f,Suncloth,6,true,1,y);
            }
        }
    }
    void hands(float phase){
        float a=phase*tau;
        for(float k:{-1.f,1.f}){
            V n=z*k,u=x*k;
            V axle=p+n*.794f;
            V d=y*cosf(a)+u*sinf(a);
            bool stopped=phase<Tramway::dwell/Tramway::period;
            Ink colour=stopped?Ice:Vermilion;
            m.bar(axle-d*.73f,axle+d*(h*.781f),.157f,.143f,Cinder,1,n);
            m.bar(axle+n*.09f-d*.674f,axle+n*.09f+d*(h*.807f),.106f,.067f,colour,1,n);
            m.pipe(axle-n*.116f,axle+n*.221f,.369f,.269f,Bronze,12,true,1,y);
            m.pipe(axle+n*.207f,axle+n*.257f,.189f,.138f,colour,10,true,1,y);
        }
    }
    void lantern(){
        if(lod>1)return;
        Ink glass=trade()==Concourse::Water?Ice:Light;
        int cuts=lod?6:10;
        float radius=h*.289f;
        auto lathe=[&](float a,float b,float inner,float outer,Ink material,float tone=1.f){
            m.pipe(p+y*(a*h),p+y*(b*h),inner*radius,outer*radius,material,cuts,true,tone,x);
        };
        lathe(.344f,.463f,1.09f,.359f,Bronze);
        lathe(.294f,.386f,1.155f,1.155f,Cinder);
        lathe(-.127f,.31f,.896f,1.014f,glass,.93f);
        lathe(-.387f,-.114f,.354f,.894f,glass,.766f);
        lathe(-.436f,-.32f,.306f,.56f,Bronze);
        lathe(-.543f,-.414f,.044f,.231f,Zinc);
        lathe(-.168f,-.094f,.931f,.949f,Bronze);
        if(lod)return;
        for(int j=0;j<cuts;j++){
            float a=tau*j/cuts;
            V along=(x*sinf(a)+z*cosf(a))*radius;
            V mid=p+along*.908f-y*(.127f*h);
            m.bar(mid,p+y*(.31f*h)+along*1.03f,.064f,.062f,Zinc,1,x);
            m.bar(mid,p-y*(.371f*h)+along*.419f,.054f,.059f,Cinder,1,z);
        }
    }
    // A spillway is porous. These ribbons never create an invisible
    // wall. The lip, pool and coping are solids in the block itself.
    void spill(){
        int strands=lod>1?5:lod?11:19;
        int levels=lod>1?4:lod?7:13;
        for(int i=0;i<strands;i++){
            float shift=w*((i+rng.range(.1f,.34f))/strands-.5f);
            float extent=w*rng.range(.47f,1.27f)/strands;
            float depth=rng.range(-.109f,.17f);
            float spread=rng.range(-.15f,.19f);
            float gain=rng.range(.723f,1.184f);
            auto lip=[&](float t,float d){
                float arc=std::sqrt(t)*site.dims.z;
                float width=extent*d*(1.f+.78f*sq(t));
                return at(shift+width+t*spread,-t*h,depth+arc-.045f*t+sinf(t*15.f+i)*.046f);
            };
            V a=lip(0,0),b=lip(0,1.f);
            for(int j=1;j<=levels;j++){
                float t=float(j)/levels;
                V c=lip(t,1.f),d=lip(t,0);
                m.quad(a,b,c,d,Runoff,gain);
                m.quad(b,a,d,c,Runoff,gain);
                a=d;b=c;
            }
            if(lod)continue;
            V p=lip(1.f,.5f);
            m.pipe(p-y*.19f,p+y*rng.range(.114f,.386f),
                   extent*.706f,extent*.286f,Foam,5,false,.896f);
        }
    }
    void decorate(){
        switch(site.type){
            case Monument::Furnace:furnace();break;
            case Monument::Landing:landing();break;
            case Monument::Lightwell:glass();break;
            case Monument::Grocer:grocer();break;
            case Monument::Gable:crest();break;
            case Monument::Roundel:dial();break;
            case Monument::Lantern:lantern();break;
            case Monument::Spillway:spill();break;
            default:break;
        }
    }
};
} // namespace gs
