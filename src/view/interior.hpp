#pragma once
namespace gs {

// Coordinates of the shelves and shutters are relative to their back wall.
// A panel's normal points into the public part of the room.
struct Interior {
    Batch& m;
    const Site& site;
    int lod;
    V p,x,y,z;
    float w,h;
    Rng rng;
    Interior(Batch& batch,const Site& ref,int level):m(batch),site(ref),lod(level),
        p(ref.at),x(ref.frame.x),y(ref.frame.y),z(ref.frame.z),
        w(ref.dims.x),h(ref.size),rng{ref.key}{}
    V at(float u,float v,float d)const{return p+x*u+y*v+z*d;}
    void cut(float u,float v,float d,float a,float b,float c,Ink k,float gain=1.f){
        m.box(at(u,v,d),{a,b,c},k,site.frame,gain);
    }
    void tile(float u,float v,float d,float a,float b,Ink k,float tone=1.f){
        m.rect(at(u,v,d),x*(a*.5f),y*(b*.5f),k,tone);
    }
    // Vitreous enamel survives even where the winter flood has stripped
    // the limewash. Everything on a runnable face stays in the glaze.
    void watermark(){
        if(lod>2)return;
        auto wave=[&](float u,float v,float width,float d,int turns,float amplitude,Ink paint){
            int n=(lod?5:11)*turns;
            V half=y*(.053f*h);
            auto point=[&](int j){
                float t=float(j)/n;
                return at(u+width*(t-.5f),v+amplitude*sinf(t*tau*turns),d);
            };
            V a=point(0);
            for(int j=1;j<=n;j++){
                V b=point(j);
                m.quad(a-half,b-half,b+half,a+half,paint);
                a=b;
            }
        };
        lettering(m,at(0,0,.032f),x,y,h,"SEDIMENT HALL",Lime);
        for(float k:{-1.f,1.f}){
            float u=(w*.5f-2.14f)*k;
            tile(0,k*h*.822f,.023f,w,.049f,SeaGlass);
            tile(0,k*h*.738f,.023f,w,.026f,SeaGlass);
            float x0=6.4f*h,x1=fabsf(u)-1.7f;
            for(int j:{0,1})wave((x0+x1)*.5f*k,(j-.5f)*.47f,x1-x0,.04f,4,.139f,j?SeaGlass:Suncloth);
            numeral(m,at(u,0,.032f),x,y,h,int(site.dims.y),Suncloth);
            for(float s:{-1.f,1.f})tile(u+s*.711f,0,.033f,.064f,.93f,SeaGlass);
        }
    }
    void doors(){
        // The window lives behind the timber screens, with a transom,
        // reveal, stone sill, two rails and an offset sliding sash.
        if(lod>=2)return;
        auto kind=rng.pick(4);
        Ink accent=kind<2?Fir:kind==2?Hibiscus:Enamel;
        float span=w-.37f;
        float high=h-.64f;
        int leaves=std::max(2,int(span/1.271f));
        float pitch=span/leaves;
        cut(0,h*.493f,.039f,w-.218f,h-.38f,.075f,Cinder);
        for(int i=0;i<leaves;++i){
            float center=(i+.5f)*pitch-span*.5f;
            // The mullions share the same room behind the glass. Preserve
            // the address as shutters and rails drop out in the distance.
            float u0=center-pitch*.5f+.0345f,u1=center+pitch*.5f-.0345f;
            m.mapped(Transom,at(u0,.216f,.084f),at(u1,.216f,.084f),
                     at(u1,high+.164f,.084f),at(u0,high+.164f,.084f),
                     u0/span+.5f,u1/span+.5f,0,1,u8(site.key>>19));
            if(lod)continue;
            cut(center-.5f*pitch,high*.5f+.19f,.118f,.055f,high,.076f,Fir);
            cut(center,high*.74f+.19f,.122f,pitch-.045f,.037f,.052f,Fir);
            if(i==0||i+1==leaves){
                float shutter=center+(pitch*.125f-.068f)*(i?-1.f:1.f);
                float tall=high*.731f;
                cut(shutter,.21f+tall*.5f,.162f,pitch*.75f,tall,.091f,accent);
                for(float k=.299f;k<tall+.16f;k+=.161f)
                    tile(shutter,k,.214f,pitch*.698f,.038f,Cinder);
                cut(shutter+(i?-.295f:.295f)*pitch,1.036f,.223f,.036f,.367f,.044f,Suncloth);
            }else if(rng.chance(.34f)){
                // Blinds are drawn to different positions.
                float count=rng.range(3,11);
                for(int k=0;k<count;++k)tile(center,high+.044f-k*.111f,.11f,pitch-.078f,.095f,Lime);
            }
        }
        cut(0,.132f,.154f,span+.264f,.14f,.338f,Lime);
        cut(0,h-.391f,.122f,span+.27f,.172f,.262f,Fir);
        for(int i:{-1,1})cut((span+.049f)*.5f*i,h*.447f,.153f,.123f,high+.089f,.193f,Lime);
        if(!lod){
            cut(w*.37f,h-.225f,.281f,.73f,.121f,.096f,Cinder);
            tile(w*.37f,h-.235f,.342f,.581f,.058f,Light);
        }
    }
    void washing(){
        if(lod>=2)return;
        // A pole with wall sockets carries the pegs. The cloth is drawn
        // with the moving objects, so it casts the same folds it shows.
        float y0=h*.767f;
        cut(0,y0,.178f,w-.097f,.046f,.056f,Cinder);
        if(lod)return;
        for(float side:{-1.f,1.f}){
            float edge=side*(.5f*w-.064f);
            cut(edge,y0,.086f,.062f,.078f,.227f,Bronze);
            cut(edge,y0,.027f,.137f,.206f,.059f,Fir);
        }
        int n=std::max(1,int(w/.762f));
        float step=(w-.277f)/n;
        for(int i=0;i<n;i++)for(float side:{-1.f,1.f}){
            float u=(i+.5f-.5f*n+side*.314f)*step;
            cut(u,y0+.012f,.222f,.038f,.158f,.041f,Fir);
            cut(u,y0+.023f,.227f,.045f,.025f,.048f,Bronze);
        }
    }
    void crock(float u,float v,float d,float scale,int tint){
        V base=at(u,v,d);
        constexpr Ink glass[]={Enamel,SlateGlass,Lime,Hibiscus,Suncloth};
        Ink color=glass[tint%5];
        V r=y*scale;
        m.pipe(base,base+r*.64f,.171f*scale,.19f*scale,color,6);
        m.pipe(base+r*.64f,base+r*.82f,.19f*scale,.093f*scale,color,6);
        m.pipe(base+r*.82f,base+r,.091f*scale,.097f*scale,Fir,6);
        m.pipe(base+r*.131f,base+r*.413f,.199f*scale,.203f*scale,tint==2?Enamel:Lime,6,false);
    }
    void counter(){
        if(lod>1)return;
        cut(0,.49f,.301f,w,.98f,.613f,Fir);
        cut(0,1.043f,.316f,w+.028f,.126f,.66f,Lime);
        for(int i=0;i<4;++i){
            float u=w*((i+.5f)*.25f-.5f);
            tile(u,.497f,.614f,w*.239f,.811f,Enamel);
            tile(u+w*.064f,.704f,.62f,.185f,.042f,Suncloth);
        }
        cut(0,2.41f,.128f,w,1.628f,.26f,Fir);
        tile(0,2.406f,.269f,w-.15f,1.54f,Cinder);
        for(int i=-1;i<=1;++i){
            float u=w*i*.314f;
            tile(u,2.52f,.275f,w*.289f,1.24f,SlateGlass);
            for(int j=0;j<3;j++){
                float h=2.685f-.338f*j;
                tile(u-.16f,h,.286f,w*.138f,.075f,Lime);
                tile(u+.594f,h,.286f,.211f,.078f,Suncloth);
            }
        }
        if(lod)return;
        for(float dir:{-1.f,1.f}){
            float u=dir*w*.342f;
            cut(u,2.8f,.493f,.049f,1.37f,.054f,Cinder);
            m.pipe(at(u,2.691f,.493f),at(u,2.91f,.493f),.367f,.118f,Suncloth,9);
            m.pipe(at(u,2.642f,.493f),at(u,2.687f,.493f),.284f,.296f,Light,10);
        }
        for(int i=0;i<12;++i)
            crock(w*((.5f+i)/12.f-.5f),1.109f,.348f,rng.range(.24f,.448f),i);
    }
    void emblem(bool bath){
        Ink tint=bath?Enamel:Hibiscus;
        float r=h*.5f;
        const char* msg=bath?"BATHS":"PANTRY";
        // Enamel fascia with a ceramic medallion and stencilled wordmark.
        cut(0,0,.066f,w,h,.19f,Cinder);
        cut(0,0,.168f,w-.046f,h-.046f,.038f,tint);
        tile(0,0,.192f,w-.081f,h*.816f,bath?Enamel:Cinder);
        float span=std::min(.64f*h,w/(.9f*std::strlen(msg)));
        float label=bath?w*.69f:w*.93f;
        lettering(m,at(bath?w*.134f:0.f,0,.216f),x,y,std::min(span,label/(.81f*std::strlen(msg))),msg,Lime);
        if(bath){
            V center=at(-w*.318f,0,.224f);
            m.band(center,x,y,r*.627f,r*.043f,SeaGlass,28);
            m.band(center+z*.006f,x,y,r*.444f,r*.106f,Suncloth,18,pi,pi);
            for(float t:{-1.f,0.f,1.f}){
                V base=center+x*r*.231f*t+z*.01f;
                for(int i=0;i<5;++i){
                    auto steam=[&](int j){return base+x*r*(.052f*sinf(1.34f*j))+y*r*(.079f*j+.037f);};
                    m.bar(steam(i),steam(i+1),r*.044f,r*.028f,Lime,1,z);
                }
            }
        }
    }
    void seedSign(){
        cut(0,0,.052f,w,h,.14f,Cinder);
        cut(0,0,.136f,w-.08f,h-.08f,.041f,Fir);
        tile(0,0,.161f,w-.154f,h-.137f,Enamel);
        lettering(m,at(w*.079f,0,.181f),x,y,h*.53f,"SEED BANK",Lime);
        V bud=at(-w*.391f,-.247f*h,.194f);
        m.bar(bud,bud+y*(.523f*h),.051f,.034f,Suncloth,1,z);
        for(float side:{1.f,-1.f}){
            V a=bud+y*(.118f*h);
            V c=a+x*(h*side*.269f)+y*(h*(side<0?.218f:.13f));
            m.tri(a,c,a+y*.144f,Batch::mat(SeaGlass));
            m.tri(a,a+x*side*.19f,c,Batch::mat(Lime));
        }
    }
    void fish(float u,float v,float d,float len,float angle){
        V atFish=at(u,v,d);
        V head=(x*cosf(angle)+z*sinf(angle))*len;
        V across=norm(cross(y,head))*len;
        V ridge=atFish+y*(.064f*len);
        V nose=atFish+head*.483f;
        V root=atFish-head*.271f;
        Color dark=Batch::mat(Enamel),silver=Batch::mat(SeaGlass);
        auto face=[&](V a,V b,V c,Color tint){
            if(dot(cross(b-a,c-a),y)<0)std::swap(b,c);
            m.tri(a,b,c,tint);
        };
        for(float side:{-1.f,1.f}){
            V fin=atFish+across*(side*.172f);
            face(nose,fin,ridge,side>0?dark:silver);
            face(root,ridge,fin,side>0?dark:silver);
            face(root,atFish-head*.46f,atFish-head*.526f+across*side*.148f,silver);
        }
        V eye=atFish+head*.3f+y*.036f;
        m.pipe(eye,eye+y*.017f,.022f,.021f,Cinder,5);
    }
    void market(){
        // Slatted ice trays sit on the actual counter. The narrow boards
        // above the shutters hang individually from a single timber rail.
        cut(0,1.96f,.081f,w-.2f,3.63f,.147f,Fir);
        for(int i=-3;i<=3;++i){
            float u=i*1.33f;
            cut(u,1.81f,.162f,1.26f,3.18f,.073f,Cinder);
            tile(u,1.895f,.205f,1.203f,2.91f,i%3?SlateGlass:SeaGlass);
            cut(u,2.318f,.245f,1.21f,.068f,.088f,Lime);
            cut(u,1.782f,.244f,.04f,2.96f,.08f,Lime);
        }
        for(float k:{-1.f,1.f}){
            cut(k*3.071f,3.558f,1.69f,.042f,.792f,.041f,Fir);
            cut(k*3.071f,3.558f,.451f,.05f,.792f,.049f,Fir);
        }
        cut(0,3.264f,1.081f,7.38f,.116f,1.36f,Fir);
        for(int i=0;i<9;i++){
            float u=(i-4)*.807f;
            float h=.728f+.036f*cosf(1.382f*i);
            Ink tint=i==4?Hibiscus:Ultramarine;
            cut(u,3.23f-h*.5f,1.802f,.762f,h,.047f,tint);
            tile(u,3.295f-h,1.83f,.751f,.041f,SeaGlass);
            if(i>=2&&i<7){
                const char* letter[]={"S","H","O","A","L"};
                lettering(m,at(u,2.919f,1.836f),x,y,.411f,letter[i-2],Lime);
            }
        }
        if(lod)return;
        for(int j=-2;j<=2;++j){
            float d=1.481f,u=1.391f*j;
            cut(u,1.19f,d,1.329f,.09f,.963f,Fir);
            cut(u,1.258f,d,1.263f,.084f,.857f,j==1?Evergreen:China);
            for(float k:{-1.f,1.f}){
                cut(u,1.238f,d+k*.456f,1.34f,.18f,.063f,Fir);
                cut(u+k*.639f,1.238f,d,.047f,.184f,.855f,Fir);
            }
            if(j!=1){
                for(int i=-1;i<=1;++i)
                    fish(u+i*.341f,1.311f,d,.711f+rng.range(-.048f,.073f),1.39f+.22f*j);
            }else{
                for(int i=-2;i<=2;++i)crock(u+i*.231f,1.311f,d,rng.range(.364f,.61f),i+2);
            }
        }
    }
    void boxes(){
        if(lod>1)return;
        int floor=int(site.dims.y);
        cut(0,1.947f,.057f,w-.06f,3.743f,.094f,Cinder);
        const int n=floor==4?13:10;
        float pitch=(w-.29f)/n;
        float start=-(n-1)*pitch*.5f;
        cut(0,2.144f,.214f,w-.132f,1.968f,.26f,Fir);
        for(int i=0;i<=n;i++)cut(start+(i-.5f)*pitch,2.16f,.422f,.038f,1.914f,.286f,Sandstone);
        for(int j=0;j<=5;j++){
            float base=1.221f+j*.374f;
            cut(0,base,.434f,w-.23f,.037f,.343f,Lime);
            if(j==5||lod)continue;
            for(int i=0;i<n;i++){
                float a=start+pitch*i;
                if(rng.chance(.17f))continue;
                if(rng.chance(.31f)){
                    cut(a,base+.154f,.518f,pitch-.077f,.263f,.287f,rng.chance()?Enamel:Hibiscus);
                    tile(a,base+.179f,.668f,pitch*.593f,.102f,Lime);
                    tile(a,base+.179f,.681f,pitch*.352f,.036f,Cinder);
                }else{
                    float v=base+.019f;
                    for(int k=0,n=rng.pick(4)+1;k<n;k++){
                        Ink ink=rng.chance(.28f)?Suncloth:rng.chance()?Sandstone:Lime;
                        cut(a+rng.range(-.011f,.011f),v+.031f,.474f,pitch-.087f,.058f,rng.range(.22f,.47f),ink);
                        v+=.063f;
                    }
                }
            }
        }
        cut(0,3.473f,.229f,w+.188f,.623f,.471f,floor==4?Hibiscus:Enamel);
        const char* label=floor==2?"OUTBOUND":floor==3?"RETURNS":"SORT";
        lettering(m,at(0,3.47f,.476f),x,y,.37f,label,Lime);
        if(lod)return;
        for(int i=0;i<4;i++){
            float u=-1.904f+i*1.016f;
            float base=1.114f;
            int pieces=1+rng.pick(3);
            for(int j=0;j<pieces;++j){
                float h=rng.range(.068f,.216f);
                float d=1.141f+rng.range(-.072f,.123f);
                cut(u,base+.5f*h,d,.736f,h,.442f,i%3?Sandstone:Lime);
                cut(u-.186f,base+.5f*h,d,.061f,h+.008f,.455f,Hibiscus);
                base+=h+.009f;
            }
        }
    }
    void express(){
        cut(0,0,0,w,h,.16f,Cinder);
        cut(0,0,.11f,w-.087f,h-.087f,.071f,Hibiscus);
        lettering(m,at(.52f,-.012f,.152f),x,y,.716f,"POST",Lime);
        V a=at(-2.244f,0,.191f);
        m.rect(a,x*.588f,y*.321f,Lime);
        for(float k:{-1.f,1.f}){
            V start=a+x*k*.596f+y*.324f+z*.009f;
            m.bar(start,a-y*.148f+z*.007f,.052f,.016f,Enamel,1,z);
        }
    }
    void cuttings(){
        if(lod>1)return;
        cut(-.42f,.051f,0,w*.641f,.097f,.746f,Fir);
        cut(-.42f,.107f,0,w*.605f,.026f,.69f,Cinder);
        for(int j=-1;j<=1;j+=2)for(int i=-2;i<=2;i++){
            float u=-.427f+i*.398f;
            V earth=at(u,.118f,j*.167f);
            Ink terra=i%3?Hibiscus:Sandstone;
            m.pipe(earth,earth+y*.245f,.116f,.144f,terra,7,false);
            m.pipe(earth+y*.196f,earth+y*.252f,.149f,.15f,terra,7,false);
            m.pipe(earth+y*.218f,earth+y*.233f,.135f,.135f,Bark,7);
            float scale=rng.range(.184f,.396f);
            V plant=earth+y*.233f;
            Site s{Monument::Reed,plant,site.frame,scale,rng.next()};
            Botany(m,s,lod).reeds();
            if(!lod&&j==-1){
                V mark=earth+y*.397f+z*.124f;
                m.bar(mark,earth+y*.229f+z*.084f,.036f,.014f,Suncloth,1,z);
                m.rect(mark+z*.013f,x*.073f,y*.047f,Lime);
                m.rect(mark+z*.014f,x*.052f,y*.012f,i%2?Fir:Hibiscus);
            }
        }
        crock(.961f,.004f,-.11f,.788f,0);
        crock(1.317f,.004f,-.117f,.619f,4);
        if(lod)return;
        // Folded seed packets and an open ledger on the dry end.
        for(int j=0;j<3;j++){
            float u=.911f+.068f*j;
            cut(u,.017f+.032f*j,.241f,.317f,.032f,.201f,j==0?Hibiscus:Lime);
        }
        m.rect(at(1.047f,.101f,.255f),x*.118f,-z*.014f,Enamel);
        m.rect(at(1.047f,.101f,.21f),x*.118f,-z*.011f,Cinder);
    }
    void intake(){
        // The removable filter sits almost flush with the wall, leaving
        // a broad surface for a foot plant on either side of its latch.
        cut(0,1.878f,.018f,w-.39f,3.69f,.028f,Lime);
        cut(0,1.606f,.039f,w-.771f,2.86f,.037f,Cinder);
        for(int i=-1;i<=1;++i){
            float a=i*1.391f;
            cut(a,1.636f,.058f,1.326f,2.74f,.027f,Enamel);
            if(lod)continue;
            tile(a,1.593f,.079f,1.221f,2.493f,Cinder);
            for(int j=0;j<25;j++){
                float y=.399f+j*.098f;
                cut(a,y,.091f,1.161f,.051f,.034f,j%3?SlateGlass:Enamel);
                tile(a,y+.016f,.114f,1.161f,.011f,SeaGlass);
            }
            for(float h:{.33f,2.883f})cut(a,h,.074f,1.281f,.032f,.044f,Cinder);
            cut(a+.441f,1.42f,.111f,.121f,.39f,.023f,Suncloth);
        }
        cut(0,3.43f,.058f,4.51f,.78f,.071f,Hibiscus);
        tile(0,3.414f,.098f,4.41f,.679f,Cinder);
        lettering(m,at(-1.383f,3.402f,.106f),x,y,.479f,"AIR",Lime);
        for(float d:{1.07f,1.51f,1.95f}){
            V q=at(d,3.431f,.111f);
            m.bar(q-x*.107f-y*.21f,q+x*.107f+y*.21f,.102f,.021f,Suncloth,1,z);
        }
    }
    // A stoneware dial records the water level, with three indigo waves
    // beneath a brass shuttle. Its face sits proud of the brickwork.
    void exchange(){
        V c=at(0,0,.698f);
        int n=lod?18:38;
        m.pipe(c-z*.69f,c-z*.14f,h,h,Cinder,n);
        m.pipe(c-z*.12f,c,h*.95f,h*.93f,Enamel,n);
        m.band(c+z*.018f,x,y,h*.887f,h*.021f,Lime,n);
        m.band(c+z*.024f,x,y,h*.811f,h*.042f,Suncloth,n);
        V center=c+z*.056f;
        for(int i=-4;i<=4;i++){
            float a=1.12f*float(i)/4.f;
            V dir=y*cosf(a)+x*sinf(a);
            float step=i%2?.075f:.142f;
            m.rect(center+dir*(h*(.69f-step*.5f)),(x*cosf(a)-y*sinf(a))*(h*.021f),dir*(h*step*.5f),Lime);
        }
        m.quad(center-x*.14f*h,center-y*.106f*h,center+(y*.371f+x*.53f)*h,center+y*h*.1f,Suncloth);
        for(int i=-1;i<2;i++){
            V q=c+z*.064f-y*h*(.377f+i*.128f);
            float a=(.222f-.025f*i)*h;
            for(int j=-1;j<=1;j++){
                float scale=1-j*j*.09f;
                m.band(q+x*(a*j*1.653f),x,y,scale*a,h*.053f,SeaGlass,8,.68f,pi-1.36f);
            }
        }
        for(float s:{-1.f,1.f}){
            V anchor=at(s*5.543f,0,.247f);
            m.casing(anchor,{7.181f,1.714f,.48f},.468f,Fir,site.frame);
            m.casing(anchor+z*.256f,{6.96f,1.495f,.066f},.374f,Cinder,site.frame);
            lettering(m,anchor+z*.312f,x,y,1.012f,s<0?"DYE":"WORKS",Lime);
        }
    }
    // Cloth hangs in shallow pleats from a pole under the galleries.
    // Build both sides in physical folds so they read from the floor too.
    void bunting(){
        if(lod>=2)return;
        float depth=.078f*w;
        auto point=[&](float u,float v){
            float a=u*tau*2.5f;
            float sag=h*(.95f+.047f*cosf(u*tau));
            float zoff=sinf(a)*depth*(.26f+.74f*v)+.337f*v*v;
            return at((u-.5f)*w+.053f*w*sinf(v*3.61f),-sag*v,zoff);
        };
        constexpr float rows[]={0,.04f,.084f,.646f,.688f,.719f,.925f,.958f,1};
        int n=lod?7:14;
        Ink field=site.key%3==0?Hibiscus:site.key%3==1?Ultramarine:Enamel;
        for(int i=0;i<n;++i){
            float t=i/float(n),u=(i+1)/float(n);
            for(int j=0;j<8;++j){
                Ink ink=j==1||j==4||j==6?(j==4?Suncloth:Lime):field;
                V a=point(t,rows[j]),b=point(t,rows[j+1]);
                V c=point(u,rows[j+1]),d=point(u,rows[j]);
                ink=Ink(flexible|ink);
                m.mapped(ink,b,c,d,a,t,u,rows[j],rows[j+1]);
                m.mapped(ink,c,b,a,d,u,t,rows[j],rows[j+1],142);
            }
        }
    }
    void cataract(){
        // Broken falls frame the hollow eye of the tower. The individual
        // strands stay open between them, including from inside the shaft.
        int pieces=lod>1?12:lod?23:39;
        int sections=lod>1?3:lod?6:10;
        float offset=rng.range(.3f,.73f);
        for(int j=0;j<pieces;j++){
            float a=(j+offset)*tau/pieces;
            float delta=tau/pieces*rng.range(.38f,.98f);
            float pull=rng.range(-.29f,.29f);
            float ring=w-rng.range(.027f,.53f);
            float size=rng.range(.712f,1.18f);
            auto point=[&](float u,float v){
                float angle=a+pull*v+delta*u;
                V normal=x*cosf(angle)+z*sinf(angle);
                float r=ring-.481f*std::min(1.f,5.21f*v)+.36f*v*v+.019f*sinf(17.f*v+a);
                return p+y*h*(1.f-v)+normal*r;
            };
            V left=point(0,0),right=point(1,0);
            for(int i=1;i<=sections;i++){
                float v=i/float(sections);
                V c=point(1,v),d=point(0,v);
                m.quad(left,right,c,d,Runoff,size);m.quad(d,c,right,left,Runoff,size*.864f);
                left=d;right=c;
            }
        }
        // Copper lip under the catch basin. The recess stays open all
        // the way through for cooling air to rise between the curtains.
        m.pipe(p+y*(h-2.31f),p+y*(h-1.33f),4.62f,4.97f,Oxide,36,false);
        m.pipe(p+y*(h-1.33f),p+y*(h-2.31f),4.94f,4.58f,Cinder,36,false);
        m.band(p+y*(h-2.36f),x,z,4.68f,.682f,Ice,36);
        if(lod>1)return;
        for(int i=0;i<13;i++){
            float a=tau*i/13;
            m.band(p+y*(.028f+.016f*(i%3)),x,-z,5.46f+(i%4)*.473f,.117f,SeaGlass,6,a,.368f);
        }
    }
    void intakeSign(){
        m.casing(at(0,0,.23f),{w,h,.457f},.38f,Fir,site.frame);
        m.casing(at(0,0,.468f),{w-.34f,h-.272f,.12f},.33f,Enamel,site.frame);
        lettering(m,at(0,0,.553f),x,y,h*.59f,"RAINWELL",Light);
        for(float s:{-1.f,1.f}){
            for(int i=0;i<3;i++){
                V q=at(s*(4.68f+i*.497f),0,.553f);
                m.band(q,x,y,.267f,.094f,SeaGlass,13);
            }
        }
    }
    void saltSign(){
        m.casing(at(0,0,.142f),{w,h,.295f},h*.142f,Ultramarine,site.frame);
        m.casing(at(0,0,.306f),{w-.22f,h-.235f,.086f},h*.107f,Cinder,site.frame);
        static constexpr const char *mines[]={"SALT CUT","WHITE VEIN","BRINE GAP","ROSE PIT","LIME CUT","ASH SEAM"};
        const char *name=mines[int(site.dims.y)];
        lettering(m,at(0,0,.372f),x,y,std::min(h*.51f,w*.852f/std::strlen(name)),name,Light);
        for(float side:{-1.f,1.f}){
            V q=at(.406f*w*side,0,.374f);
            for(int i=-1;i<=1;i++){
                V c=q+y*(h*.183f*i);
                V u=x*(h*(.191f-.037f*i)),v=y*(.049f*h);
                m.quad(c-u+v,c-v,c,c-u+v*2,i==0?SeaGlass:Apricot);
                m.quad(c-v,c+u+v,c+u+v*2,c,i==0?SeaGlass:Apricot);
            }
        }
    }
    void gazette(){
        m.casing(at(0,0,.052f),{w-.131f,h-.146f,.094f},.247f,Hibiscus,site.frame);
        m.casing(at(0,0,.108f),{w-.293f,h-.292f,.053f},.193f,Cinder,site.frame);
        // A folded broadsheet beneath the sun of the masthead.
        V q=at(-3.071f,0,.147f);
        m.band(q+y*.104f,x,y,.471f,.436f,Suncloth,18,.017f,pi-.034f);
        float aspect=.539f;
        for(float k:{0.f,-.197f}){
            V c=q+y*k;
            m.quad(c-x*aspect-y*.106f,c-y*.261f,c-y*.109f,c-x*aspect+y*.04f,Enamel);
            m.quad(c-y*.261f,c+x*aspect-y*.106f,c+x*aspect+y*.04f,c-y*.109f,Lime);
        }
        lettering(m,at(.738f,0,.15f),x,y,.931f,"THE FOLD",Lime);
    }
    void typeCase(){
        // Trays of type, pulled out to different depths. The narrow
        // brass strips and label slots are visible from the stairs.
        if(lod>1)return;
        cut(0,h*.5f,.11f,w,h,.202f,Cinder);
        for(int j=0;j<6;j++){
            float v=(j+.5f)*(h/6.f);
            for(int s:{-1,1}){
                float u=s*w*.245f;
                float depth=rng.chance(.111f)?.433f:.17f;
                cut(u,v,.21f+depth*.5f,w*.467f,h*.148f,depth,j==5?Enamel:Fir,rng.range(.78f,1.21f));
                if(lod)continue;
                cut(u,v,.227f+depth,.523f,.197f,.039f,Oxide);
                tile(u,v,.249f+depth,.384f,.121f,Lime);
                tile(u-.043f,v,.253f+depth,.195f,.039f,Cinder);
                cut(u,v-.171f,.256f+depth,.276f,.044f,.078f,Suncloth);
                if(depth>.4f)for(int k=-3;k<=3;k++)
                    cut(u+k*.152f,v+.287f,.43f,.132f,.228f,.348f,k%3?Hibiscus:Slate);
            }
        }
    }
    void letterpress(){
        float lo=site.dims.y,r=site.dims.z+.059f;
        // Map both faces to the same uninterrupted web. The two spare
        // pigment channels hold distance along it and across it.
        int count=lod?9:22;
        float span=h-lo,total=2*span+tau*r;
        V last=at(0,lo,-r);
        u8 start=0;
        auto advance=[&](V next,float along){
            u8 finish=u8(255.f*sat(along/total)+.5f);
            auto paper=[&](V p,bool right,u8 at){
                return Vertex{p+x*(right?w*.816f:-w*.816f),{},Color{180,u8(right?255:0),at,Newsprint}};
            };
            Vertex a=paper(last,false,start),b=paper(last,true,start);
            Vertex c=paper(next,true,finish),d=paper(next,false,finish);
            V normal=norm(cross(b.pos-a.pos,d.pos-a.pos));
            for(float side:{1.f,-1.f}){
                a.normal=b.normal=c.normal=d.normal=normal*side;
                for(auto vertex:{a,b,c,c,d,a})m.data.push_back(vertex);
                std::swap(a,d);std::swap(b,c);
            }
            last=next;start=finish;
        };
        advance(at(0,h,-r),span);
        for(int i=1;i<=count;i++){
            float a=i*pi/count;
            advance(at(0,h+r*sinf(a),-r*cosf(a)),span+r*a);
        }
        advance(at(0,lo,r),2*span+pi*r);
        for(int i=1;i<=count;i++){
            float a=pi+i*pi/count;
            advance(at(0,lo+r*sinf(a),-r*cosf(a)),2*span+r*a);
        }
        if(lod>1)return;
        for(float side:{-1.f,1.f}){
            V dir=x*side;
            for(float center:{h,lo}){
                V q=at(side*4.108f,center,0);
                m.pipe(q,q+dir*.194f,.946f,.716f,Enamel,20);
                m.band(q+dir*.206f,y*side,z,.651f,.067f,Suncloth,21);
                if(lod)continue;
                for(int k=0;k<8;k++){
                    V point=q+dir*.212f+(y*cosf(tau*k/8)+z*sinf(tau*k/8))*.482f;
                    m.pipe(point-dir*.051f,point+dir*.087f,.061f,.078f,Cinder,6);
                }
            }
            cut(side*3.631f,5.368f,.57f,.483f,2.34f,.197f,Fir);
            for(int i=-2;i<=2;i++)
                cut(side*3.631f,5.368f+i*.398f,.681f,.223f,.16f,.057f,i==0?Light:Enamel);
        }
    }
    void decorate(){
        switch(site.type){
            case Monument::Gazette:gazette();break;
            case Monument::TypeCase:typeCase();break;
            case Monument::Letterpress:letterpress();break;
            case Monument::SaltSign:saltSign();break;
            case Monument::Cataract:cataract();break;
            case Monument::IntakeHall:intakeSign();break;
            case Monument::DyeWorks:exchange();break;
            case Monument::Bunting:bunting();break;
            case Monument::PostBoxes:boxes();break;
            case Monument::Express:express();break;
            case Monument::Cuttings:cuttings();break;
            case Monument::Aperture:intake();break;
            case Monument::Shutter:doors();break;
            case Monument::Drying:washing();break;
            case Monument::Pantry:counter();break;
            case Monument::FishShop:market();break;
            case Monument::Watermark:watermark();break;
            case Monument::OrchardSign:seedSign();break;
            case Monument::PantrySign:emblem(false);break;
            case Monument::BathSign:emblem(true);break;
            default:break;
        }
    }
};
} // namespace gs
