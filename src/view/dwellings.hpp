#pragma once
#include "interior.hpp"
namespace gs {

struct Dwelling:Interior {
    using Interior::Interior;
    static Ink dye(int index){
        constexpr Ink palette[]={Vermilion,Enamel,Zinc,Suncloth,Ultramarine,Hibiscus,
            Verdigris,Fir,Plank,Apricot,Coral,Peacock};
        return palette[imod(index,12)];
    }
    void rooms(){
        int rows=int(site.dims.y),hue=int(site.dims.z);
        int style=imod(hue,5);
        int count=std::max(1,int((w+.132f)/(style==2?2.881f:4.178f)));
        float span=(w-.752f)/count,step=h/rows;
        Ink trim=dye(hue+2);
        for(int j=0;j<rows;j++){
            float foot=step*j;
            if(lod>2){
                tile(0,foot+.554f*step,.075f,w*.883f,step*.417f,SlateGlass);
                continue;
            }
            bool deep=imod(j+hue,4)==1;
            bool drawn=rng.chance(.31f);
            float sill=foot+step*(deep?.113f:.23f);
            float above=foot+step*(style==1?.777f:.814f);
            if(lod<2)cut(0,foot+.141f,.06f,w-.068f,.192f,.128f,style==4?Bronze:Zinc);
            for(int i=0;i<count;i++){
                float u=span*(i+.5f-.5f*count);
                float width=span*(style==0?.62f:deep?.912f:.753f);
                float hw=width*.5f,ht=above-sill,v=(above+sill)*.5f;
                if(lod<2){
                    tile(u,v,.012f,width+.225f,ht+.221f,Cinder);
                    cut(u,sill-.063f,.153f,width+.342f,.147f,.341f,style==1?Bronze:Lime);
                }
                m.mapped(Transom,at(u-hw,sill,.035f),at(u+hw,sill,.035f),
                    at(u+hw,above,.035f),at(u-hw,above,.035f),0,1,0,1,u8(rng.next()));
                if(lod>=2)continue;
                if(drawn&&i%2==0)tile(u,above-ht*.219f,.054f,width,.438f*ht,Mullion);
                for(float sign:{-1.f,1.f}){
                    if(style==0||style==3){
                        float wing=sign*(hw+.126f);
                        cut(u+wing,v,.085f,.217f,ht,.158f,trim);
                        if(!lod)tile(u+wing,v,.172f,.122f,ht*.82f,Louver);
                    }else cut(u+sign*hw,v,.082f,.077f,ht,.124f,Fir);
                }
                if(lod==1)continue;
                cut(u,v,.086f,.066f,ht,.106f,trim);
                cut(u,above-.568f,.088f,width,.073f,.122f,trim);
                cut(u,above+.069f,.15f,width+.37f,.208f,.319f,style==1?Bronze:Zinc);
                if(style==2||style==4){
                    float d=.594f;
                    V a=at(u,above+.146f,.071f),end=at(u,above-.075f,d);
                    m.box((a+end)*.5f,{width+.436f,.068f,len(a-end)},trim,Basis::along(end-a));
                }else if(i%2==0&&j%3==2){
                    cut(u+.14f*width,sill+.117f,.173f,width*.578f,.213f,.234f,Fir);
                    for(int t=0;t<7;t++){
                        V a=at(u+width*(.079f*t-.119f),sill+.21f,.167f);
                        V tip=a+y*rng.range(.096f,.323f)+x*rng.range(-.108f,.126f);
                        m.tri(a-x*.092f,a+x*.092f,tip,Batch::mat(t%2?Moss:Evergreen));
                    }
                }
            }
        }
    }
    void sign(){
        constexpr const char* trade[]={"KITES","SILK","TAILORS","FRAMES","BAMBOO","CHAI",
            "PAPER","STRING","PIGMENT","TOOLS","BREAD","MELONS","SALT","FINCH","LIMES","PRINTS",
            "SIPHON","WEIGH HOUSE","COLD BATHS","CASKS","OILSKINS","BARGES","TALLOW","SAILS","COPPER","ANCHORS","TEA"};
        auto title=trade[imod(int(site.dims.y),int(std::size(trade)))];
        auto ink=dye(int(site.dims.z));
        cut(0,h*.5f,.086f,w,h,.172f,ink);
        Ink letteringInk=ink==Suncloth||ink==Apricot?Carbon:Chalk;
        for(float k:{-1.f,1.f}){
            float u=(w*.5f-.152f)*k;
            tile(u,h*.5f,.185f,.056f,h*.723f,letteringInk);
        }
        if(lod==0)lettering(m,at(0,h*.495f,.196f),x,y,std::min(h*.576f,w*.817f/(std::strlen(title)*.78f)),title,letteringInk);
    }
    // Laminate split bamboo over a curved sail. Both faces are printed,
    // so the colour pattern still reads when seen from the high landing.
    void kite(){
        int kind=imod(int(site.dims.y),3);
        Ink a=kind?Vermilion:Enamel,b=kind==2?Peacock:Ultramarine;
        V top=at(0,h*.41f,0),root=at(0,-h*.439f,-h*.024f);
        auto patch=[&](V p0,V p1,V p2,V p3,Ink ink,float tone){
            if(len2(p0-p3)<1.e-10f){
                m.tri(p0,p1,p2,Batch::mat(ink,tone));
                m.tri(p2,p1,p0,Batch::mat(ink,tone*.864f));return;
            }
            if(len2(p0-p1)<1.e-10f){
                m.tri(p0,p2,p3,Batch::mat(ink,tone));
                m.tri(p3,p2,p0,Batch::mat(ink,tone*.864f));return;
            }
            m.quad(p0,p1,p2,p3,ink,tone);
            m.quad(p3,p2,p1,p0,ink,tone*.85f);
        };
        for(float k:{-1.f,1.f}){
            V elbow=at(k*w*.367f,h*.153f,h*.047f);
            V tip=at(k*w*.5f,h*.024f,-h*.065f);
            V tail=at(k*w*.271f,-h*.233f,h*.056f);
            V edges[]={top,elbow,tip,tail,root};
            V c=at(k*w*.186f,h*.024f,h*.109f);
            constexpr float bands[]={0,.162f,.231f,.312f,.535f,.839f,.915f,1.f};
            for(int q=0;q<4;q++){
                V l=edges[q],r=edges[q+1];
                Ink inks[]={Cinder,Suncloth,Chalk,q%2?b:a,q<2?a:b,Lime,Cinder};
                for(int i=0;i<7;i++){
                    patch(lerp(c,l,bands[i]),lerp(c,r,bands[i]),lerp(c,r,bands[i+1]),
                        lerp(c,l,bands[i+1]),inks[i],q%2?.931f:1.046f);
                }
            }
            // Inner triangles meet along a flexed spine.
            V middle=at(0,h*.038f,h*.181f);
            patch(top,c,middle,top,b,.924f);
            patch(root,middle,c,root,a,.893f);
            if(lod>=2)continue;
            float radius=w*.00469f;
            m.pipe(middle+z*radius,tip,radius,radius*.78f,Fir,5);
            m.pipe(c+z*radius,root,radius*.681f,radius*.782f,Fir,5);
            V base=tail;
            V ribbon=x*(w*.037f);
            float t=kind==0?.236f:.486f;
            for(int i=1;i<=13;i++){
                float f=i/13.f;
                V end=tail-y*(t*h*f)+x*(k*(.074f*sinf(6.76f*f)+.19f*f)*w)+z*(h*.102f*cosf(6.25f*f+.417f*k));
                V wide=(x*cosf(4.17f*f)+z*sinf(4.17f*f))*(w*(.037f-.022f*f));
                patch(base-ribbon,base+ribbon,end+wide,end-wide,i%4==2?Lime:a,.96f);
                base=end;ribbon=wide;
            }
        }
    }
    void workshop(){
        if(lod>1)return;
        int craft=int(site.dims.y);
        Ink trim=dye(int(site.dims.z));
        tile(0,h*.364f,.033f,w+.773f,h*.669f,Cinder);
        if(craft==0||craft==3){
            for(int i=-1;i<=1;i++){
                V center=at(i*w*.283f,1.833f,.252f);
                float height=std::min(w*.293f,1.918f);
                Site item{Monument::Kite,center,site.frame,height,site.key,{height*.843f,float(i+1),0}};
                Dwelling{m,item,lod}.kite();
            }
        }else{
            int n=std::max(4,int(w/.596f));
            for(int i=0;i<2;i++){
                float v=1.317f+.767f*i;
                cut(0,v,.279f,w+.472f,.089f,.558f,Fir);
                if(lod)continue;
                for(int j=0;j<n;j++){
                    int shade=rng.pick(9);
                    float width=w/n;
                    float u=width*(j+.5f-.5f*n);
                    V q=at(u,v+.052f,.303f);
                    if(craft==5||craft==8||craft==11)crock(u,v+.047f,.317f,rng.range(.342f,.613f),shade);
                    else if(craft==7||craft==1||craft==4){
                        m.pipe(q,q+y*.562f,width*.321f,width*.321f,dye(shade),7);
                        m.pipe(q+y*.223f,q+y*.277f,width*.337f,width*.337f,Lime,7,false);
                    }else for(int piece=0;piece<shade/2+1;piece++){
                        cut(u,v+.106f+piece*.122f,.267f,width*rng.range(.703f,.964f),.112f,.416f,
                            dye(shade+piece));
                    }
                }
            }
        }
        cut(0,.521f,1.344f,w-.241f,.631f,.061f,trim);
        if(lod)return;
        for(int i:{-1,1}){
            float u=w*.372f*i;
            cut(u,1.121f,.931f,.905f,.107f,.621f,Plank);
            for(int j=-2;j<=2;j++){
                V q=at(u+j*.153f,1.25f,1.016f);
                m.pipe(q-z*.26f,q+z*.203f,.071f,.075f,dye(i*craft+j),6);
            }
        }
        for(float k:{-.31f,0.f,.31f}){
            m.band(at(w*k,.535f,1.392f),x,y,.215f,.032f,Lime,12);
            m.band(at(w*k,.535f,1.397f),x,y,.133f,.067f,Suncloth,8);
        }
    }
    void loft(){
        int rows=int(site.dims.y),hue=int(site.dims.z);
        float span=w*.721f;
        float bay=h/float(rows);
        for(int j=0;j<rows;j++){
            float step=j*bay,base=step+bay*.197f;
            float top=step+bay*.902f;
            float radius=span*.5f,centre=top-.556f*radius;
            bool work=imod(j+hue,5)==0;
            bool lit=imod(j*11+hue,7)==1||imod(j+hue*5,5)==1;
            float glow=rng.range(.57f,1.08f);
            Ink pane=lit?(j%3?Sandstone:Opal):Mullion;
            tile(0,(base+centre)*.5f,.033f,span,centre-base,pane,glow);
            if(work){
                cut(0,(base+centre)*.5f,.09f,span*.961f,centre-base,.122f,Plank);
                if(!lod)for(float t:{1.f,-1.f}){
                    V a=at(t*span*.423f,base+.096f,.178f);
                    V q=at(t*span*.018f,centre-.174f,.178f);
                    m.bar(a,q,.105f,.146f,Bronze);
                }
            }
            for(float k:{1.f,-1.f}){
                cut(k*radius,(base+centre)*.5f,.193f,.253f,centre-base,.393f,Plaster);
                if(!lod)cut(k*radius*.472f,(base+centre)*.5f,.112f,.068f,centre-base,.058f,work?Bronze:Fir);
            }
            cut(0,(base+centre)*.5f,.162f,.114f,centre-base,.094f,Cinder);
            cut(0,base-.072f,.263f,span+.367f,.204f,.542f,Zinc);
            cut(0,centre-.071f,.164f,span,.154f,.279f,Fir);
            auto point=[&](int i,float side,float depth){
                float a=i*pi/10.f;
                return at(side*radius*cosf(a),centre+radius*.556f*side*sinf(a),depth);
            };
            for(int i=0;i<10;i++){
                V u=point(i,1,.042f),v=point(i+1,1,.042f);
                m.tri(at(0,centre,.042f),u,v,Batch::mat(pane));
                m.quad(point(i,1,.292f),point(i,1.141f,.292f),point(i+1,1.141f,.292f),
                       point(i+1,1,.292f),i%2?Plaster:Zinc);
                if(lod)continue;
                m.quad(u,point(i,1,.292f),point(i+1,1,.292f),v,Plaster);
                if(i&&i%2==1)m.bar(at(0,centre,.077f),point(i,1,.077f),.083f,.078f,Fir);
            }
        }
    }
    void registry(){
        int i=int(site.dims.y);
        if(i>=8){
            // Brass rim, wooden grips, hub and dial markings.
            bool helm=i==9;
            if(!helm){
                m.pipe(p-z*.02f,p+z*.035f,h,h,Plaster,24);
                m.band(p+z*.04f,x,y,h*.911f,h*.209f,Vermilion,20,.54f,1.79f);
                m.bar(p+z*.073f,p+(x*.501f+y*.56f)*h+z*.073f,h*.065f,h*.057f,Carbon);
            }
            int count=helm?10:20;
            for(int j=0;j<count;++j){
                V n=x*cosf(j*tau/count)+y*sinf(j*tau/count);
                if(helm){
                    m.pipe(p+n*.086f,p+n*h*.8f,.034f,.044f,Plank,6);
                    m.pipe(p+n*h*.79f,p+n*h*.988f,.041f,.046f,Bronze,6);
                    m.pipe(p+n*h*.98f,p+n*h*1.078f,.057f,.043f,Plank,6);
                }else m.bar(p+n*h*.749f+z*.066f,p+n*h*.89f+z*.066f,.018f,.016f,Cinder);
            }
            m.band(p+z*.085f,x,y,h*(helm?.867f:.999f),h*.068f,Bronze,32);
            m.band(p+z*.086f,x,y,h*(helm?.792f:.694f),h*.031f,Cinder,32);
            m.pipe(p-z*.022f,p+z*.125f,h*.175f,h*.114f,Bronze,12);
            return;
        }
        const char* labels[]={"EIDER","DOCK  03","SALT  LINE","CHANDLERS","NORTH  BATHS","ROPE  WALK","FERRY","SCALES"};
        const char* name=labels[i];
        float span=.842f*h*std::strlen(name);
        lettering(m,p+z*.077f,x,y,h,name,i==1?Opal:Lime);
        if(i==0){
            for(float k:{-1.f,1.f})for(int j=0;j<3;j++)
                tile(k*(span*.5f+h*.544f),h*(.15f-j*.13f),.085f,h*(.67f-j*.161f),h*.077f,Suncloth);
        }
    }
    void passage(){
        int kind=std::clamp(int(site.dims.y),0,6),serial=int(site.dims.z);
        constexpr const char* board[][3]={
            {"STREET","ARCADE","ROW"},
            {"ROOMS","WALK UPS","TENEMENTS"},
            {"WATER HALL","INTAKE","FILTERS"},
            {"SUBSTATION","DYNAMOS","POWER HOUSE"},
            {"BOAT SHED","MOORINGS","FERRY"},
            {"DEPOT","SWITCHES","DISPATCH"},
            {"GLASS WORKS","FOUNDRY","KILNS"}
        };
        Ink ink[]={Carbon,Peacock,Ultramarine,Evergreen,Madder,Enamel,Oxide};
        tile(0,h*.5f,0,w,h,ink[kind]);
        for(float k:{-1.f,1.f})tile(0,h*(.5f+k*.423f),.006f,w*.973f,.017f,Opal);
        const char* label=board[kind][serial%3];
        lettering(m,at(.118f,h*.494f,.013f),x,y,std::min(.392f,3.186f/(.78f*std::strlen(label))),label,Opal);
        m.band(at(-1.814f,h*.50f,.011f),x,y,.157f,.031f,Suncloth,14);
        for(int i=0;i<3;i++)tile(-1.859f+i*.052f,h*.407f+.028f*i,.024f,.047f,.053f,Chalk);
    }
    void roofSign(){
        static constexpr const char* names[]={"CITRUS","WASH HOUSE","RELAY","TEA ROOM","RAIN TANKS","ROOF LIFT","ROOF STAIR"};
        static constexpr Ink enamel[]={Evergreen,Ultramarine,Madder,Peacock,Enamel,Carbon,Carbon};
        int i=std::clamp(int(site.dims.y),0,6);
        tile(0,h*.5f,0,w,h,enamel[i]);
        for(float s:{-1.f,1.f}){
            tile(0,h*(.5f+s*.419f),.009f,w-.086f,.027f,Opal);
            tile((w*.5f-.073f)*s,h*.5f,.011f,.025f,h*.82f,Opal);
        }
        if(lod>1)return;
        auto name=names[i];
        float em=std::min(h*.578f,w*.856f/(.78f*std::strlen(name)));
        lettering(m,at(0,h*.49f,.022f),x,y,em,name,Opal);
    }
    void stoop(){
        Ink ink=dye(int(site.dims.z));
        tile(0,h*.5f,0,w,h,Cinder);
        cut(0,h*.468f,.034f,w-.216f,h*.909f,.063f,ink);
        float sash=w*.371f;
        for(float s:{-1.f,1.f}){
            float u=s*w*.208f;
            tile(u,h*.602f,.071f,sash,h*.443f,SlateGlass);
            cut(u,h*.236f,.069f,sash,h*.197f,.039f,Plank);
            if(!lod){
                tile(u,h*.729f,.081f,sash,.063f,Mullion);
                cut(s*.108f,h*.415f,.114f,.037f,.391f,.084f,Bronze);
                for(int i=0;i<4;i++)tile(u,h*(.175f+i*.041f),.093f,sash*.89f,.024f,Fir);
            }
        }
        tile(0,h*.864f,.076f,w*.843f,.095f,Bronze);
        cut(0,h-.102f,.148f,w+.136f,.168f,.34f,Cinder);
        tile(0,h-.101f,.321f,w*.914f,.079f,Opal);
        if(lod)return;
        char number[12];
        std::snprintf(number,sizeof(number),"%02d",int(site.dims.y));
        cut(w*.307f,h*.525f,.106f,.391f,.317f,.052f,Cinder);
        lettering(m,at(w*.307f,h*.527f,.143f),x,y,.163f,number,Chalk);
        tile(-w*.209f,h*.368f,.094f,.373f,.066f,Bronze);
    }
    void hoistLip(){
        if(lod>2)return;
        // Renew the stripes across the top as well as the drop face.
        // Keep the break legible along the grain in either direction.
        float pitch=(w-.851f)/9;
        for(int i=-4;i<=4;i++){
            float u=i*pitch;
            V a=at(u-.133f,.011f,-.5f*h),b=at(u+.132f,.011f,.5f*h);
            V half=x*(.279f*pitch);
            m.quad(a-half,b-half,b+half,a+half,Suncloth);
            m.rect(at(u,-.143f,-.5f*h-.012f),-half,y*.106f,Suncloth);
            if(lod)continue;
            for(float s:{-1.f,1.f})m.rect(at(u+s*.17f,.018f,.37f*h),x*.019f,-z*.019f,Zinc);
        }
        for(float s:{-1.f,1.f}){
            tile(s*(w*.5f-.23f),-.126f,-.5f*h-.016f,.342f,.17f,Opal);
            m.rect(at(s*1.822f,-.009f,.864f),x*.065f,-z*.47f,Suncloth);
        }
    }
    void ropeSign(){
        int k=std::clamp(int(site.dims.y),0,7);
        constexpr const char* names[]={"ROPERS","CABLE LOFT","SLIP","WASHHOUSE",
                                      "TWINE","DRYING GREEN","LAMPS","TRELLIS"};
        constexpr Ink paints[]={Ultramarine,Madder,Enamel,Peacock,Evergreen,Carbon,Madder,Fir};
        tile(0,0,.013f,w-.056f,h-.052f,paints[k]);
        float em=std::min(.513f*h,.722f*w/(.812f*std::strlen(names[k])));
        lettering(m,at(0,0,.037f),x,y,em,names[k],Opal);
        if(lod>1)return;
        for(float s:{-1.f,1.f}){
            tile(0,s*.409f*h,.031f,w-.155f,.027f*h,Suncloth);
            // A rope eye picked out in enamel at both ends of the plate.
            float u=.427f*w*s;
            float r=std::min(.167f*h,.039f*w);
            m.band(at(u,0,.041f),x,y,r,.274f*r,Suncloth,16);
            for(int j=-1;j<2;j++)tile(u-.88f*s*r,.466f*j*r,.057f,1.924f*r,.153f*r,Opal);
        }
    }
    void decorate(){
        switch(site.type){
            case Monument::Ropery:ropeSign();break;
            case Monument::HoistLip:hoistLip();break;
            case Monument::Kite:kite();break;
            case Monument::Tenement:rooms();break;
            case Monument::Chase:sign();break;
            case Monument::Passage:passage();break;
            case Monument::CourtSign:roofSign();break;
            case Monument::CourtDoor:stoop();break;
            case Monument::Counter:workshop();break;
            case Monument::Registry:registry();break;
            case Monument::Loft:loft();break;
            default:break;
        }
    }
};
} // namespace gs
