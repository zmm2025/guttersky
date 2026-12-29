#pragma once
#include "landmarks.hpp"
#include "flora.hpp"
namespace gs {
// Stencils are built in the plane of each surface, including skewed ramps.
inline void numeral(Batch &m,V p,V u,V v,float h,int digit,Ink ink){
    constexpr int shape[]={0x3f,6,0x5b,0x4f,0x66,0x6d,0x7d,7,0x7f,0x6f};
    auto part=[&](int bit,float x,float y,float w,float d){
        if(shape[digit%10]&(1<<bit))m.rect(p+u*(x*h)+v*(y*h),u*(w*h*.5f),v*(d*h*.5f),ink);
    };
    part(0,0,.439f,.54f,.122f);part(1,.209f,.22f,.122f,.44f);
    part(2,.209f,-.22f,.122f,.44f);part(3,0,-.439f,.54f,.122f);
    part(4,-.209f,-.22f,.122f,.44f);part(5,-.209f,.22f,.122f,.44f);
    part(6,0,0,.54f,.118f);
}
inline void arrow(Batch &m,V p,V u,V v,float scale,Ink k){
    V a=u*scale,b=v*scale;
    m.quad(p-a-b*.46f,p+b*.21f,p+b*.64f,p-a-b*.03f,k);
    m.quad(p+b*.21f,p+a-b*.46f,p+a-b*.03f,p+b*.64f,k);
}
// Single-stroke lettering for enamel signs and facade markings. Coordinates
// are read in the local surface plane so a sign can follow a tilted bracket.
inline void lettering(Batch& m,V p,V u,V v,float h,const char* word,Ink ink){
    static constexpr const char* glyphs[]={
        "00163640 1232","00063645433403 033342413000","4536160501103041","00063645413000","46060040 0333","000646 0333",
        "45361605011030414323","0006 4046 0343","0646 2620 0040","4641301001","0006 460340","060040",
        "0006234640","00064046","010516364541300001","00063645433303","010516364541300001 2240","00063645433303 2340",
        "4536160504143241301001","0646 2620","060110304146","062046","0600234046","0640 0046","062346 2320","06460040"
    };
    float width=h*.78f;
    p-=u*(width*.5f*float(std::strlen(word))-h*.142f);
    float scale=h/6.f,thickness=h*.07f;
    for(auto s=word;*s;s++,p+=u*width){
        if(*s<'A'||*s>'Z')continue;
        V last{};bool join=false;
        for(const char* q=glyphs[*s-'A'];*q;){
            if(*q==' '){q++;join=false;continue;}
            auto x=*q++-'0',y=*q++-'0';
            V end=p+u*(x*scale*.84f)+v*((y-3)*scale);
            if(join){
                V d=norm(end-last);
                V w=(u*dot(v,d)-v*dot(u,d))*thickness;
                V a=last-d*(thickness*.84f),b=end+d*(thickness*.84f);
                m.quad(a-w,a+w,b+w,b-w,ink);
            }
            last=end;join=true;
        }
    }
}
} // namespace gs
#include "textile.hpp"
#include "market.hpp"
#include "dwellings.hpp"
#include "laundry.hpp"
#include "parcels.hpp"
#include "condensation.hpp"

namespace gs {
struct Architecture {
    Batch &m;
    Rng rng;
    int lod;
    int ward;
    void deck(const Solid& s){
        const auto &[u,v,w]=s.b;
        float a=s.r.x,b=s.r.y,c=s.r.z;
        V top=s.c+v*b;
        if(s.key&Avenue){
            bool walk=s.key&Under;
            m.box(s.c,s.r*2,walk?Stone:Tarmac,s.b,walk?.73f:1.f);
            if(!walk&&lod<2){
                bool across=s.key&Main;
                float extent=across?a:c;
                V dir=across?u:-w,perp=across?-w:u;
                float sign=s.key&Reverse?-1.f:1.f;
                V edge=perp*(sign*((across?c:a)-.28f));
                m.rect(top+v*.014f+edge,dir*extent,perp*.052f,Yellow);
                for(float j=-extent+2.f;j<extent-1.f;j+=4.47f){
                    m.rect(top+v*.018f+dir*j,dir*1.08f,perp*.056f,Chalk);
                }
            }
            return;
        }
        bool side=(s.key&Side)!=0;
        if(s.key&Track){
            m.box(s.c,s.r*2,DarkPlate,s.b);
            if(lod<2&&c>4){
                for(float sign:{1.f,-1.f}){
                    m.box(top+u*(sign*(a-.38f))-v*.24f,{.28f,.58f,2*c},Steel,s.b);
                    for(float z=-c+2;z<c;z+=5.4f){
                        V q=top+w*z+u*(sign*a)-v*.66f;
                        m.box(q,{.16f,.27f,2.1f},Yellow,s.b);
                    }
                }
            }
            return;
        }
        Ink surface=s.kind==Kind::Grate?Grating:s.kind==Kind::Concrete?Stone:Metal;
        m.box(s.c,s.r*2,surface,s.b,rng.range(.91f,1.06f));
        if(lod>1)return;
        if(s.key&Reverse){
            V p=s.c-v*(b+.015f);
            for(float sign:{1.f,-1.f}){
                m.rect(p+u*(sign*(a-.45f)),u*.21f,w*c,Ice);
                m.rect(p+u*(sign*(a-.98f)),u*.091f,w*c,Carbon);
            }
            int n=std::max(1,int(c/2.7f));
            for(int j=0;j<n;j++){
                V q=p+w*(2*c*(j+.5f)/n-c);
                m.band(q,u,w,1.05f,.08f,Carbon,24);
                m.band(q-v*.006f,u,w,.86f,.13f,Ice,26,1.f,4.4f);
            }
        }
        if(s.key&Dock){
            for(float k:{-1.f,1.f}){
                V edge=top+w*k*(c-.6f)+v*.013f;
                m.rect(edge,u*std::max(.1f,a-.321f),-w*.42f,Carbon);
                int n=int(a/.5f);
                for(int i=-n+1;i<n;i++){
                    if(std::abs(i)*.48f+.27f>a-.321f)continue;
                    V p=edge+u*(i*.48f)+v*.006f;
                    m.rect(p,u*.125f,-w*.32f+u*.14f,Yellow);
                }
            }
            if(c>3.4f&&a>3.f)for(int i=-1;i<2;i++){
                m.rect(top+v*.024f+u*(i*.5f),u*.17f,-w*1.22f,Yellow);
            }
        }
        bool width=a>1.5f;
        for(float k:{-1.f,1.f}){
            V p=top+u*(k*(a-.145f));
            if(s.kind!=Kind::Floor)
                m.box(p-v*.07f,{.31f,.155f,2*c+.03f},side?Steel:Carbon,s.b);
            m.box(top+u*(k*(a+.015f))-v*(b*1.38f),{.11f,b*.39f,c*2},DarkPlate,s.b);
            if(width){
                float len=std::min(c*.7f,2.2f);
                for(float end:{-1.f,1.f})
                    m.rect(p+v*.014f+w*(end*(c-len)),u*.098f,-w*len,side?Yellow:Route);
            }
        }
        if(s.key&Lip){
            for(float sideSign:{-1.f,1.f}){
                V p=top+w*(sideSign*(c-.14f))+v*.018f;
                m.rect(p,u*(a-.24f),-w*.126f,side?Yellow:Route);
                if(lod==0&&c>3.5f){
                    for(int i=0;i<5;i++)
                        m.rect(p+u*(a-.57f-.26f*i)-w*(sideSign*.26f),
                            u*.055f,-w*.09f+u*(sideSign*.045f),Carbon);
                }
            }
        }
        if(lod>0)return;
        int n=std::max(1,int(c*.45f));
        for(int i=0;i<n;i++){
            float t=-c+(i+.5f)*(c*2/n);
            for(float edge:{-1.f,1.f}){
                V p=top+w*t+u*((a-.145f)*edge);
                if(i%3!=0||!width)m.rect(p+v*.021f,u*.092f,w*-.11f,Steel);
                if(i%3==0&&width){
                    m.rect(p+v*.026f,u*.065f,w*-.44f,side?Yellow:Light);
                    m.box(p-v*(b*1.86f),{.42f,.16f,1.1f},Deep,s.b);
                }
            }
            if(i%2==1){
                if(s.key&Reverse){
                    m.rect(top+w*t-v*(2*b+.008f),u*(a-.12f),w*.076f,Slate);
                }else{
                    m.box(top+w*t-v*(2*b+.061f),{2*a+.15f,.15f,.47f},Deep,s.b);
                }
            }
        }
        if(c>4.5f && a>2.f&&!(s.key&Station)){
            float sideSign=rng.side();
            V patch=top+v*.013f+u*(sideSign*(a-1.03f))+w*rng.range(-c*.55f,c*.55f);
            m.rect(patch,u*.47f,-w*.76f,Carbon);
            for(int j=-4;j<=4;j++)m.rect(patch+v*.006f+w*(j*.15f),u*.412f,-w*.037f,Slate);
        }
        if(s.key&Lane && !side && c>4.5f){
            V p=top+v*.02f+w*(c-2.45f);
            for(int i=0;i<2;i++)
                arrow(m,p-w*(i*.52f),-u,w,.56f,Route);
        }
    }
    void fittings(const Solid& s){
        auto [u,v,w]=s.b;
        auto [a,b,c]=s.r;
        bool shutter=s.kind==Kind::Gate;
        bool mail=s.key&Station;
        bool flowers=s.key&Shop;
        Ink rim=mail?Hibiscus:flowers?(shutter?Suncloth:Plank):Verdigris;
        Ink body=mail?Enamel:flowers?(shutter?Zinc:Fir):Bronze;
        m.casing(s.c,s.r*2,.036f,body,s.b);
        float edge=shutter?-1.f:1.f;
        m.box(s.c+v*((b-.043f)*edge),{2*a+.028f,.106f,2*c+.027f},rim,s.b);
        if(lod>1)return;
        for(float hand:{1.f,-1.f}){
            V f=w*hand,right=u*hand,p=s.c+f*(c+.008f);
            if(!shutter&&(s.key&Drum)){
                // A beam scale with its dial recessed below the brass top.
                m.rect(p,right*(a-.086f),v*(b-.112f),Verdigris);
                V at=p+f*.012f;
                signboard(at-right*.427f,right,v,1.52f,.384f,"BRASS",DarkPlate,Opal);
                V dial=at+right*.818f;
                m.pipe(dial,dial+f*.037f,.33f,.314f,Bronze,24,true,1,right);
                m.pipe(dial+f*.032f,dial+f*.048f,.286f,.286f,Chalk,24,true,1,right);
                if(!lod){
                    for(int i=-6;i<=6;i++){
                        V d=right*sinf(i*.321f)+v*cosf(i*.321f);
                        m.rect(dial+f*.055f+d*.229f,cross(d,f)*.009f,d*(i%3?.027f:.047f),DarkPlate);
                    }
                    m.rect(dial+f*.06f+v*.087f,right*.013f,v*.113f,Hibiscus);
                    m.pipe(dial+f*.064f,dial+f*.079f,.041f,.041f,Zinc,8,true,1,right);
                }
            }else if(!shutter&&(s.key&Laundry)){
                m.rect(p,right*(a-.109f),v*(b-.116f),Peacock);
                for(float s:{-.18f,.18f})m.rect(p+v*s+f*.008f,right*(a-.179f),v*.036f,Suncloth);
                lettering(m,p+f*.016f,right,v,.183f,"LINEN",Opal);
            }else if(!shutter&&(s.key&Dock)){
                // A covered ice bin or the paper mill's roller case.
                // The stamped face repeats on the loading side.
                m.rect(p,right*(a-.084f),v*(b-.109f),flowers?Enamel:Plank);
                for(int i=-3;i<=3;i++){
                    V strip=p+right*(i*.566f)+f*.011f;
                    m.rect(strip,right*.017f,v*(b-.128f),flowers?SeaGlass:Fir);
                    if(!lod)for(float k:{1.f,-1.f})
                        m.rect(strip+f*.01f+v*(k*(b-.17f)),right*.012f,v*.012f,Deep);
                }
                signboard(p+f*.031f,right,v,1.971f,.357f,flowers?"FRESH ICE":"RAG PAPER",flowers?Ultramarine:Fir,Lime);
                for(float k:{-1.f,1.f}){
                    V handle=p+right*(k*1.454f)+f*.03f;
                    m.rect(handle,right*.271f,v*.075f,Zinc);
                    m.rect(handle+f*.012f,right*.227f,v*.045f,Deep);
                }
            }else if(shutter&&flowers){
                for(int i=-7;i<=7;i++){
                    V rib=p+v*(i*b*.119f);
                    m.rect(rib,right*(a-.017f),v*.009f,Deep);
                    m.rect(rib+v*.018f,right*(a-.017f),v*.008f,Enamel);
                }
                signboard(p+f*.008f+v*.36f,right,v,1.63f,.416f,"GOODS",Cinder,Lime);
                m.rect(p+f*.008f-v*.691f,right*(a-.039f),v*.072f,Hibiscus);
            }else if(shutter){
                for(float d:{-1.f,1.f}){
                    V valve=p+right*(d*.623f);
                    m.rect(valve,right*.457f,v*.243f,Cinder);
                    for(int i=0;i<4;i++)
                        m.rect(valve+right*(i*.211f-.318f)+f*.01f,right*.068f,v*.196f+right*.081f,Suncloth);
                }
            }else if(mail){
                for(int i=-2;i<=2;i++){
                    V hatch=p+right*(i*.474f);
                    m.rect(hatch,right*.218f,v*(b*.739f),i?Hibiscus:Peacock);
                    m.rect(hatch+v*.152f+f*.013f,right*.177f,v*.036f,Deep);
                    numeral(m,hatch-v*.086f+f*.013f,right,v,.174f,3+i,Lime);
                }
            }else{
                m.rect(p,right*(a-.067f),v*(b-.129f),Deep);
                for(int i=-5;i<=5;i++)
                    m.rect(p+f*.008f+right*(i*.217f),right*.092f,v*(b-.153f),Plank);
                signboard(p+f*.014f,right,v,1.622f,.283f,"CUTTINGS",Fir,Lime);
            }
            if(!lod)for(float k:{-1.f,1.f}){
                V end=p+right*(k*(a-.074f));
                m.rect(end+f*.026f,right*.033f,v*(b-.036f),rim);
                for(float y:{-.63f,.63f})m.rect(end+f*.03f+v*(y*b),right*.014f,v*.018f,Zinc);
            }
        }
    }
    void tramMap(const Solid& s){
        const auto& [u,v,n]=s.b;
        Ink glaze=ward%3==1?Peacock:ward%3==0?Madder:Ultramarine;
        m.box(s.c,s.r*2,glaze,s.b);
        if(lod>=2)return;
        V plate=s.c+n*(s.r.z+.011f);
        auto q=[&](float x,float y,float z=0){return plate+u*x+v*y+n*z;};
        m.rect(q(0,.035f),u*1.964f,v*1.228f,China);
        V bar=q(0,1.461f,.012f);
        lettering(m,bar,u,v,.238f,"TRANSIT   AND   QUAYS",Light);
        if(lod)return;
        // The station number is the same from the apron and the quay.
        for(float k:{-1.f,1.f}){
            m.rect(q(k*2.139f,.039f),u*.021f,v*1.589f,Bronze);
            m.rect(q(k*1.792f,1.469f),u*.131f,v*.147f,DarkPlate);
            numeral(m,q(k*1.792f,1.469f,.011f),u,v,.185f,ward%10,Yellow);
        }
        auto trace=[&](std::initializer_list<V> chain,Ink ink){
            auto last=*chain.begin();
            for(V next:chain){
                if(len2(next-last)<.001f)continue;
                V d=norm(next-last);
                m.rect((last+next)*.5f,(next-last)*.5f+d*.007f,cross(n,d)*.036f,ink);
                last=next;
            }
        };
        float sign=ward%2?1.f:-1.f;
        trace({q(-1.813f,.326f*sign,.012f),q(-.672f,.326f*sign,.012f),
               q(.112f,-.458f*sign,.012f),q(1.796f,-.458f*sign,.012f)},Peacock);
        trace({q(-1.448f,-.921f,.016f),q(-.289f,.221f,.016f),
               q(.763f,.221f,.016f),q(1.511f,.963f,.016f)},Vermilion);
        trace({q(.068f,.968f,.022f),q(.068f,-.497f,.022f),q(.514f,-.956f,.022f)},Marigold);
        for(auto p:{q(-1.429f,.326f*sign),q(-.874f,.326f*sign),q(.519f,-.458f*sign),
                    q(1.391f,-.458f*sign),q(-1.156f,-.633f),q(.068f,.221f),q(.691f,.221f)}){
            m.rect(p+n*.028f,u*.074f,v*.077f,Carbon);
            m.rect(p+n*.037f,u*.044f,v*.044f,Light);
        }
        lettering(m,q(-1.247f,.921f,.013f),u,v,.141f,"STREET",Deep);
        lettering(m,q(1.298f,-.847f,.013f),u,v,.141f,"QUAY",Deep);
        m.rect(q(0,-1.371f),u*1.743f,v*.026f,Bronze);
    }
    void equipment(const Solid& s){
        if(s.kind==Kind::Wall&&s.key==(Climb|Station)){tramMap(s);return;}
        const auto &[u,v,w]=s.b;
        float a=s.r.x,b=s.r.y,c=s.r.z;
        bool wall=s.kind==Kind::Wall;
        if(wall){
            m.box(s.c,s.r*2,Panel,s.b);
            if(lod>1)return;
            for(float k:{-1.f,1.f}){
                V plane=s.c+u*((a+.01f)*k);
                V dir=-k*w;
                m.rect(plane+v*(b*.02f),dir*c,v*(b*.14f),s.key&Reverse?Ice:Route);
                for(int j=-2;j<=2;j++){
                    V q=plane+w*(c*j*.34f)+u*(k*.006f);
                    if(s.key&Reverse)arrow(m,q,dir,v,.67f,Carbon);
                    else arrow(m,q,-v,dir,.36f,China);
                }
                m.box(s.c+v*(b*k),{2*a+.25f,.18f,2*c},Deep,s.b);
            }
            return;
        }
        if(s.kind==Kind::Signal){
            m.box(s.c,s.r*2,Carbon,s.b);
            if(lod>1)return;
            m.box(s.c+v*(b-.65f),{1.32f,1.24f,1.32f},Vermilion,s.b);
            for(int i=0;i<3;i++)m.box(s.c+v*(b-1.62f-i*.22f),{1.22f,.098f,1.22f},Light,s.b);
            m.pipe(s.c+v*b,s.c+v*(b+2.5f),.092f,.055f,Carbon);
            m.box(s.c+v*(b+2.58f),{.17f,.29f,.17f},Coral);
            m.box(s.c+v*(b-.65f)+u*.94f,{.5f,1.25f,.16f},Yellow);
            return;
        }
        if(s.key&(Shop|Station|Steam|Bay)){fittings(s);return;}
        m.box(s.c,s.r*2,s.kind==Kind::Vault?Steel:Carbon,s.b);
        if(lod>1)return;
        bool gate=s.kind==Kind::Gate;
        m.box(s.c+v*((b-.075f)*(gate?-1.f:1.f)),{2*a+.025f,.17f,2*c+.02f},Route,s.b);
        for(float side:{1.f,-1.f}){
            V p=s.c+w*(side*(c+.016f));
            m.rect(p,u*(a*side*.915f),v*(b*.58f),Deep);
            int n=std::max(1,int(a*3.1f));
            for(int i=-n/2;i<=n/2;i++){
                V q=p+w*side*.005f+u*(.43f*i);
                if(gate)arrow(m,q,-side*u,-v,.195f,Light);
                else m.rect(q,u*(side*.105f),v*(b*.565f)+u*.121f,Yellow);
            }
        }
    }
    void signboard(V p,V u,V v,float w,float h,const char* words,Ink paint,Ink letters){
        V n=cross(u,v);
        m.rect(p,u*(w*.5f),v*(h*.5f),paint);
        float size=std::min(h*.64f,.89f*w/(std::strlen(words)*.78f));
        lettering(m,p+n*.013f,u,v,size,words,letters);
        for(float k:{1.f,-1.f})m.rect(p+n*.009f+u*k*(w*.5f-.076f),u*.026f,v*(h*.39f),letters);
    }
    void doorway(V p,V u,V n,float width,float h,bool shop,bool orange,int code){
        float w=width*.5f;
        V y=Y;
        Ink edge=orange?Vermilion:Steel;
        m.rect(p+y*(h*.5f),u*w,y*(h*.5f),Carbon);
        m.rect(p+y*(h*.49f)+n*.022f,u*(w*.92f),y*(h*.477f),shop?Glass:Louver);
        m.rect(p+Y*(h*.93f)+n*.032f,u*(w*.91f),y*(h*.046f),Deep);
        m.rect(p+Y*(h*.95f)+n*.038f,u*(w*.71f),y*.026f,orange?Yellow:Light);
        m.rect(p+Y*.16f+n*.038f,u*(w*.96f),y*.157f,Deep);
        for(float k:{1.f,-1.f}){
            V jamb=p+u*(k*w*.964f)+y*(h*.5f)+n*.045f;
            m.box(jamb,{.079f,h,.094f},edge,{u,y,n});
            m.rect(jamb+y*(h*.22f)+n*.055f,u*.046f,y*.19f,Light);
        }
        if(!shop){
            m.rect(p+y*.95f+n*.027f,u*.022f,y*.9f,Carbon);
            for(int i=0;i<2;i++)numeral(m,p+n*.041f+u*(i?.133f:-.133f)+y*1.34f,u,y,.36f,i?code%10:code/10,China);
            m.rect(p+u*(w-.29f)+y*1.13f+n*.051f,u*.072f,y*.18f,Black);
            m.rect(p+u*(w-.29f)+y*1.16f+n*.057f,u*.051f,y*.036f,Ice);
        }else{
            for(int i=-1;i<=1;i++)m.rect(p+u*i*(w*.48f)+y*(h*.48f)+n*.046f,u*.032f,y*(h*.45f),Carbon);
            m.rect(p+y*.78f+n*.049f,u*(w*.96f),y*.094f,edge);
            for(int i=0;i<3;i++)m.rect(p+u*w*(.25f+.14f*i)+y*(h*.467f)+n*.054f,u*.081f,y*.126f,i?China:Yellow);
        }
    }
    void building(const Solid& s){
        const auto &[u,v,w]=s.b;
        const float a=s.r.x,b=s.r.y,c=s.r.z;
        bool flats=s.kind==Kind::Housing,shop=s.kind==Kind::Store,cabin=s.kind==Kind::Cabin;
        bool climb=s.key&Rail,plant=s.key&Steam,wharf=s.key&Dock;
        Ink coat=flats?Flats:shop?Offices:cabin?Porcelain:Kiln;
        Ink trim=climb?Vermilion:wharf?Yellow:flats?Chalk:ward==1?Oxide:Deep;
        Ink roof=cabin?DarkPlate:wharf?Metal:Stone;
        V top=s.c+v*b,base=s.c-v*b;
        float tone=.8f+.24f*float((s.key+int(fabsf(s.c.z*7)+fabsf(s.c.x*3)))%9)/8;
        m.rect(top,w*c,u*a,roof);
        m.rect(base,u*a,w*c,DarkPlate);
        for(int k=0;k<4;k++){
            V n=k==0?w:k==1?u:k==2?-w:-u;
            V x=cross(v,n);
            float half=(k&1)?c:a;
            V p=s.c+n*((k&1)?a:c);
            if((s.key&Courtyard)&&(flats||shop)&&!(k&1)){
                m.rect(p,x*half,v*b,shop?Peacock:ward%2?Fired:Plaster,tone);
                continue;
            }
            m.rect(p,x*half,v*b,climb&&!k?Stone:coat,tone);
            if(lod>1||b<.6f||half<.49f)continue;
            V q=p+v*b+n*.018f;
            m.rect(q-v*.135f,x*half,v*.135f,trim);
            m.rect(q-v*.398f,x*half,v*.118f,Carbon);
            if(b>3.36f){
                m.rect(p-v*(b-.41f)+n*.01f,x*half,v*.42f,Deep);
                for(float side:{-1.f,1.f}){
                    V corner=p+x*(side*(half-.15f))+n*.034f;
                    m.rect(corner,x*.146f,v*b,cabin?Deep:Steel);
                    m.rect(corner+n*.013f-x*(side*.075f),x*.033f,v*b,Carbon);
                }
            }
            if(climb&&!k){
                V band=p+Y*(1.32f-p.y)+n*.046f;
                m.rect(band,x*half,v*.64f,Route);
                m.rect(band-Y*.79f,x*half,v*.043f,Deep);
                if(!lod){
                    lettering(m,band+Y*2.77f+n*.017f,x,v,1.61f,"COMPRESSOR",Carbon);
                    for(int j=-3;j<=3;j++)arrow(m,band+x*(j*2.52f)+n*.014f,-v,x,.368f,Chalk);
                }
                continue;
            }
            if(lod||half<1.59f||b<1.4f)continue;
            // Recesses are kept inside the envelope. Walkable ledges, ducts,
            // pipes and stairs are generated by the plan as separate solids.
            if(!cabin&&b>4.7f){
                float interval=flats?3.23f:4.48f;
                for(float dy=interval;dy<2*b-.64f;dy+=interval){
                    m.rect(q-v*dy+n*.005f,x*(half-.27f),v*.052f,flats?Chalk:Deep);
                    if(plant||flats)m.rect(q-v*(dy+.116f)+n*.005f,x*(half-.27f),v*.062f,Carbon);
                }
            }
            if(k>0)continue;
            V foot=q-v*(2*b)+n*.036f;
            if(shop&&(s.key&Shop))continue;
            if(cabin||shop){
                bool retail=shop||((s.key&Shop)&&!(s.key&Station));
                float h=std::min(2.76f,b*1.55f);
                float l=std::min(half*.93f,retail?4.4f:2.43f);
                V door=foot+x*(half>3.69f?-.24f*half:0.f);
                doorway(door,x,n,l,h,retail,wharf||plant,ward+9);
                if(b*2>h+1.04f){
                    V label=door+v*(h+.51f)+n*.017f;
                    const char* trade[]={"AIR","HEAT","ICE","DYE","KILN","FERRY"};
                    signboard(label,x,v,std::min(half*1.65f,l*1.48f),.85f,
                        wharf?"DISPATCH":s.key&Reverse?"GRID":s.key&Station?"INTAKE":plant?"STEAM":trade[ward],
                        wharf?Yellow:retail?Vermilion:Deep,wharf?Black:Light);
                }
                if(half>3.41f){
                    V tap=foot+x*(half-.79f)+v*1.42f;
                    m.rect(tap,x*.39f,v*.65f,DarkPlate);
                    m.rect(tap+v*.38f+n*.013f,x*.25f,v*.125f,Glass);
                    for(int i=-1;i<=1;i++)m.rect(tap+x*(.16f*i)+n*.017f,x*.052f,v*.045f,i?Yellow:Ice);
                    m.rect(tap-v*.32f+n*.013f,x*.25f,v*.11f,Black);
                }
            }else if(b>4.4f&&half>3.1f&&b<18.f&&(!flats||int(fabsf(s.c.x+2*s.c.z+s.c.y))%11==1)){
                float h=std::min(half*.45f,2.34f);
                const char* names[]={"HOUSE","CANTEEN","CHILL","ARCHIVE","KILN","FERRY"};
                const char* yards[]={"WATER","LACQUER","PUMPS","STACKS","ORE","NORTH"};
                signboard(q-v*(1.02f+h*.53f)+n*.032f,x,v,half*1.49f,h,
                    wharf?(s.key&Steam?(s.c.z>0?"FILL":"RETURN"):s.key&Bay?(s.c.z>0?"INTAKE":"SCALE"):(s.c.z>0?"HOIST":s.c.z<0?"CRANE":"SERVICE")):plant?"BOILER":s.key&Intake?"INTAKE":flats?names[ward]:yards[ward],flats?Deep:wharf?Yellow:Chalk,flats?Light:Carbon);
            }
        }
        if(lod<2&&a>1.81f&&c>1.36f){
            for(float k:{-1.f,1.f}){
                m.rect(top+u*(k*(a-.29f))+v*.013f,-w*(c-.15f),-u*.058f,wharf?Yellow:Deep);
                m.rect(top+w*(k*(c-.29f))+v*.014f,u*(a-.348f),-w*.048f,s.key&Lip?Route:Steel);
            }
        }
    }
    void road(const Road& path){
        bool highway=path.marks&Viaduct;
        bool pavement=(path.marks&(Avenue|Under))==(Avenue|Under);
        Ink surface=(path.marks&Block)?DarkPlate:pavement?Stone:
            (highway||(path.marks&Avenue))?Tarmac:(path.marks&Side)?Grating:Stone;
        for(size_t i=0;i+1<path.points.size();i++){
            auto &a=path.points[i],&b=path.points[i+1];
            float h=path.half;
            auto ribbon=[&](float pos,float width,float lift,Ink k){
                V p=a.point(pos-width*.5f,lift);
                m.quad(p,b.point(pos-width*.5f,lift),b.point(pos+width*.5f,lift),a.point(pos+width*.5f,lift),k);
            };
            bool span=(path.marks&Footbridge::spanTag)==Footbridge::spanTag;
            bool shelter=(path.marks&Footbridge::shadeTag)==Footbridge::shadeTag;
            if(span||shelter){
                bool market=path.marks&Shop,station=path.marks&Station;
                bool homes=path.marks&Overlook,works=path.marks&Steam;
                Ink floor=market?Plank:homes?Terrazzo:works?Grating:station?Opal:Steel;
                Ink edge=market?Bronze:homes?Verdigris:station?Enamel:works?Oxide:Deep;
                Ink strip=market?Chalk:homes?Marigold:works?Yellow:Ice;
                if(shelter)floor=station?(i%5==2?Zinc:SeaGlass):homes?Zinc:path.marks&Reverse?OchreCanvas:BlueCanvas;
                path.walls(int(i),[&](V p,V q,V r,V s,int wall){
                    Ink color=wall==0?floor:wall==1?shelter?floor:Carbon:edge;
                    m.quad(p,q,r,s,color);
                });
                if(lod>=2)continue;
                auto bar=[&](float at,float dy,float width,Ink ink){
                    V x=lerp(a.point(.32f-h,dy),b.point(.32f-h,dy),at);
                    V y=lerp(a.point(h-.32f,dy),b.point(h-.32f,dy),at);
                    V f=norm(b.p-a.p)*(width*.5f);
                    m.quad(x-f,x+f,y+f,y-f,ink);
                };
                for(float k:{-1.f,1.f}){
                    ribbon(k*(h-.15f),.284f,.012f,edge);
                    ribbon(k*(h-.271f),.031f,.022f,strip);
                    if(lod)continue;
                    V p=a.point(k*(h+.009f),-.43f*path.thick);
                    V q=b.point(k*(h+.009f),-.43f*path.thick);
                    V rise=a.b.y*(path.thick*.084f),far=b.b.y*(path.thick*.084f);
                    if(k>0)m.quad(p+rise,q+far,q-far,p-rise,strip);
                    else m.quad(p-rise,q-far,q+far,p+rise,strip);
                }
                if(shelter){
                    if(!lod&&market)for(float k:{-1.f,1.f}){
                        // Stitched, double-sided valance with a pale selvedge.
                        V p=a.point(k*(h-.048f),-path.thick),q=b.point(k*(h-.048f),-path.thick);
                        V mid=lerp(p,q,.5f),v=norm(a.b.y+b.b.y);
                        V low=mid-v*.27f,from=p-a.b.y*.164f,to=q-b.b.y*.164f;
                        auto panel=[&](V a,V b,V c,V d){
                            V e=lerp(a,d,.817f),f=lerp(b,c,.817f);
                            m.quad(a,b,f,e,floor);m.quad(e,f,b,a,floor);
                            m.quad(e,f,c,d,Chalk);m.quad(d,c,f,e,Chalk);
                        };
                        panel(p,mid,low,from);panel(mid,q,to,low);
                    }
                    if(i%2==0)bar(.48f,.033f,.081f,market?Chalk:edge);
                }else if(!lod){
                    bool landing=i==0||i+2==path.points.size();
                    if(landing||i%(station?5:3)==1)bar(.5f,.018f,landing?.084f:.025f,landing?strip:Deep);
                }
                continue;
            }
            if((path.marks&(Laundry|Band))==(Laundry|Band)){
                // Print repeated lengths on the actual collision skin.
                // Measure across the entire sheet, including any diagonal
                // subdivision into narrower strips on banked spans.
                bool shade=path.marks&Shelter;
                Ink cloth=shade?(path.marks&Steam?Madder:path.marks&Shop?Marigold:Peacock):SwiftSilk;
                int parts=int(path.points.size()-1)/(shade?1:3);
                float lo=float(i%parts)/parts,hi=float(i%parts+1)/parts;
                auto edge=[&](V pos){
                    return .5f-.5f*dot(pos-a.p,a.b.x)/h;
                };
                path.walls(int(i),[&](V p,V q,V r,V s,int wall){
                    if(!wall)m.mapped(cloth,p,q,r,s,lo,hi,edge(s),edge(p),149);
                    else if(shade&&wall==1)m.mapped(cloth,q,r,s,p,lo,hi,edge(p),edge(q),172);
                    else m.quad(p,q,r,s,wall==1?Fir:Bronze);
                });
                if(!shade&&lod<2)for(float side:{-1.f,1.f}){
                    ribbon(side*(h-.062f),.121f,.013f,Lime);
                    ribbon(side*(h-.151f),.041f,.011f,Vermilion);
                }
                continue;
            }
            if(path.marks&Laundry){
                Ink paving=!(path.marks&Shelter)?Sandstone:path.marks&Intake?Shale:
                           path.marks&Shop?Plank:path.marks&Drum?Grating:Terrazzo;
                path.walls(int(i),[&](V p,V q,V r,V s,int wall){
                    m.quad(p,q,r,s,wall==0?paving:wall==1?Cinder:Enamel);
                });
                if(lod<2){
                    for(float side:{-1.f,1.f}){
                        ribbon(side*(h-.162f),.317f,.016f,paving==Shale?Verdigris:Enamel);
                        ribbon(side*(h-.421f),.069f,.021f,paving==Shale?Lime:Hibiscus);
                    }
                }
                continue;
            }
            if((path.marks&(Roof|Courtyard))==(Roof|Courtyard)){
                path.walls(int(i),[&](V p,V q,V r,V s,int wall){
                    Ink color=wall==0?(path.marks&Shelter?SeaGlass:Moss):wall==1?Fir:Enamel;
                    m.tri(p,q,r,Batch::mat(color));m.tri(r,s,p,Batch::mat(color));
                });
                if(lod<2){
                    for(float side:{-1.f,1.f})ribbon(side*(h-.616f),.22f,.023f,Lime);
                    if(path.marks&Shelter){
                        for(float k=-h+.955f;k<h-1.f;k+=2.74f)ribbon(k,.087f,.026f,Enamel);
                    }
                }
                continue;
            }
            path.walls(int(i),[&](V a,V b,V c,V d,int wall){
                Ink color=wall==0?surface:wall==1?DarkPlate:(path.marks&Block)?Kiln:highway?Steel:Slate;
                m.tri(a,b,c,Batch::mat(color));m.tri(c,d,a,Batch::mat(color));
            });
            if(lod>=2)continue;
            if(path.marks&Block){
                for(float side:{-1.f,1.f})ribbon((h-1.95f)*side,.23f,.04f,DarkPlate);
                continue;
            }
            if(path.marks&Avenue){
                if(pavement)continue;
                if(i==0||i+2==path.points.size()){
                    float offset=i==0?.24f:.78f;
                    V p=lerp(a.p,b.p,offset)+a.b.y*.023f;
                    m.rect(p,a.b.x*h,-a.b.z*.057f,i==0?Chalk:Yellow);
                }
                continue;
            }
            for(float side:{-1.f,1.f}){
                ribbon(side*(h-.27f),.52f,.013f,highway?Chalk:Deep);
                ribbon(side*(h-.264f),.123f,.025f,highway?Deep:Yellow);
                if(!lod){
                    V edge=a.point(side*(h+.021f),-.2f),end=b.point(side*(h+.021f),-.2f);
                    V dh=a.b.y*.074f,dh2=b.b.y*.074f;
                    if(side>0)m.quad(edge+dh,end+dh2,end-dh2,edge-dh,Yellow);
                    else m.quad(edge-dh,end-dh2,end+dh2,edge+dh,Yellow);
                }
            }
            if(highway&&i%3==0)ribbon(0,.142f,.022f,Chalk);
        }
    }
    static Ink cover(const Solid& s){
        constexpr Ink treatments[]={Lime,Enamel,Ultramarine,Fir,Cinder,Sandstone,Suncloth,SeaGlass,Hibiscus,Moss,Mosaic,SlateGlass,Fieldstone,SaltVein,Crust,Verdigris,Bronze,
                                    Skylight,Terrazzo,Fired,Plaster,Zinc,Shale,Plank,
                                     RedCanvas, GreenCanvas, OchreCanvas, BlueCanvas, Opal, Mullion, Enamel,RedBrick};
        static_assert(std::size(treatments)==int(Finish::RedBrick)+1);
        return treatments[s.key];
    }
    void planted(const Solid& s){
        auto [u,v,w]=s.b;
        V p=s.c,r=s.r,top=p+v*r.y;
        if(s.kind==Kind::Cladding){
            Ink coat=cover(s);
            if(s.key!=unsigned(Finish::Gauge))m.box(p,r*2,coat,s.b);
            else{
                // The scale fills a strip of the actual running face.
                // Projected trim here used to hide the planted fingers.
                V a=u*r.x,d=v*r.y,c=w*r.z;
                m.rect(p-a,c,d,coat);
                m.rect(p+d,c,a,coat);m.rect(p-d,a,c,coat);
                m.rect(p+c,a,d,coat);m.rect(p-c,d,a,coat);
                V start=top+a,high=start-v*1.732f,low=high-v*3.14f;
                V end=p+a-d;
                m.rect((start+high)*.5f,-c,(start-high)*.5f,coat);
                m.mapped(FloodMark,low+c,low-c,high-c,high+c);
                m.rect((low+end)*.5f,-c,(low-end)*.5f,coat);
            }
        }else if(s.kind==Kind::Channel){
            m.box(p,r*2,(s.key&Steam)?Foam:Lagoon,s.b);
        }else{
            m.box(p,r*2,Lime,s.b);
            m.rect(top+v*.011f,-w*(r.z-.079f),-u*(r.x-.074f),Evergreen);
            if(lod||r.y<.13f)return;
            for(float k:{1.f,-1.f}){
                m.rect(top-v*.082f+w*(k*(r.z+.005f)),u*(r.x*k),v*.032f,Enamel);
                m.rect(top-v*.082f+u*(k*(r.x+.005f)),w*(-r.z*k),v*.032f,Enamel);
            }
        }
    }
    // A cooper's cask is solid right out to its binding hoops. Taper
    // the ends of the staves and keep the head at the exact contact height.
    void cask(const Solid& s){
        auto [x,y,f]=s.b;
        float r=s.r.x,h=s.r.z;
        int n=lod>1?8:lod?12:18;
        V head=s.c+f*h,heel=s.c-f*h;
        V d=x;
        for(int i=1;i<=n;i++){
            V a=d;
            d=rotate(x,f,tau*i/n);
            float tone=.92f+.056f*((i*3+s.key)%4);
            Ink tint=i%5==0?Fir:Plank;
            V l=s.c-f*h*.614f,u=s.c+f*h*.614f;
            m.quad(heel+a*r*.902f,heel+d*r*.902f,l+d*r*.973f,l+a*r*.973f,tint,tone);
            m.quad(l+a*r*.973f,l+d*r*.973f,u+d*r*.973f,u+a*r*.973f,tint,tone);
            m.quad(u+a*r*.973f,u+d*r*.973f,head+d*r*.902f,head+a*r*.902f,tint,tone);
            m.tri(head,head+a*r*.902f,head+d*r*.902f,Batch::mat(Plank));
            m.tri(heel,heel+d*r*.902f,heel+a*r*.902f,Batch::mat(Fir));
        }
        if(lod>=2)return;
        for(float k:{-1.f,1.f}){
            V cap=s.c+f*(k*h);
            V hoop=s.c+f*(h*k*.538f);
            m.pipe(hoop-f*(h*.084f),hoop+f*(h*.084f),r,r,s.key?Bronze:Deep,n);
            m.pipe(cap-f*(h*k*.119f),cap-f*(h*k*.019f),r*.96f,r*.926f,Steel,n);
            if(!lod){
                V plane=cap+f*(k*.009f);
                m.band(plane,x*k,y,r*.794f,r*.031f,Carbon,n);
                m.band(plane,x*k,y,r*.387f,r*.093f,s.key?Chalk:Vermilion,n);
                V plug=plane+y*r*.591f;
                m.pipe(plug,plug+f*(k*.031f),r*.102f,r*.102f,Fir,8);
            }
        }
    }
    void round(const Solid& s){
        if(s.kind==Kind::Cask){cask(s);return;}
        if((s.key&Intake)&&s.kind==Kind::Power)return;
        float r=s.r.x,b=s.r.z;
        bool tank=s.kind==Kind::Tank,fan=s.key&Lift;
        auto [x,y,f]=s.b;
        V start=s.c-f*b,top=s.c+f*b;
        int count=lod>1?8:tank||fan?24:r>.7f?14:8;
        if(s.kind==Kind::Channel){
            m.pipe(start,top,r,r,Lagoon,lod<2?32:14);
            return;
        }
        if(s.kind==Kind::Trunk){
            m.pipe(start,top,r*1.21f,r*.75f,Bark,lod?5:8);
            return;
        }
        if(s.kind==Kind::Bar){
            m.pipe(start,top,r,r,Vermilion,12);
            for(int j:{-1,1}){
                V stem=s.c+f*j*(b-.28f);
                m.pipe(stem-f*.24f,stem+f*.24f,r+.034f,r+.034f,Deep,10);
                m.pipe(stem-f*.09f,stem+f*.09f,r+.038f,r+.038f,Light,10);
                V tip=stem-f*j*.417f;
                m.pipe(tip-f*.043f,tip+f*.043f,r+.009f,r+.009f,Chalk,10);
            }
            return;
        }
        Ink color=tank?(s.key&Intake?Metal:Chalk):fan?DarkPlate:(s.key&Steam)?Oxide:s.key&Reverse?Deep:Steel;
        m.pipe(start,fan?top-f*.27f:top,r,r,color,count);
        if(lod>1||s.key&Branch)return;
        if(fan){
            m.band(top,x,y,r,r*.17f,Carbon,count);
            m.band(top+f*.009f,x,y,r*.92f,.093f,Ice,count);
            for(int j=-11;j<=11;j++){
                float u=j*r*.07f,l=sqrtf(sq(r*.83f)-u*u);
                m.rect(top+x*u,x*(r*.009f),y*l,Deep);
                m.rect(top-f*.016f+y*u,x*l,y*(r*.009f),Steel);
            }
            return;
        }
        float lip=std::min(r*.12f,.135f);
        for(float side:{-1.f,1.f}){
            V a=s.c+f*(b-std::min(.31f,b*.29f))*side;
            m.pipe(a-f*lip,a+f*lip,r+.054f,r+.054f,Deep,count);
        }
        if(!tank){
            if(!lod&&b>.81f&&r>.36f){
                int n=int(b/2.69f);
                for(int i=1;i<=n;i++){
                    V q=start+f*(2*b*i/(n+1));
                    m.pipe(q-f*.065f,q+f*.065f,r+.026f,r+.026f,s.key&Reverse?Ice:Deep,count);
                }
            }
            return;
        }
        m.band(top+f*.012f,x,y,r*.97f,.18f,Yellow,count);
        m.band(top+f*.016f,x,y,r*.75f,r*.18f,Carbon,count);
        int ribs=int(b/2.45f);
        for(int i=1;i<=ribs;i++){
            V p=start+f*(2*b*i/(ribs+1));
            m.pipe(p-f*.18f,p+f*.18f,r+.056f,r+.056f,i%3==1?Deep:Steel,count);
            if(i%3==1)m.pipe(p+f*.24f,p+f*.71f,r+.021f,r+.021f,Oxide,count,false);
        }
        if(lod)return;
        for(int i=0;i<6;i++){
            V axis=x*cosf(i*tau/6)+y*sinf(i*tau/6);
            m.bar(start+axis*r+f*.071f,top+axis*r-f*.071f,.129f,.114f,Deep,1,axis);
        }
        if(b>2.2f&&r>3.2f){
            V visible=-X,along=Z;
            V panel=s.c+visible*(r+.082f);
            m.rect(panel,along*std::min(1.91f,r*.67f),Y*1.61f,Deep);
            for(int i=0;i<2;i++)numeral(m,panel+visible*.015f+along*((i?1.f:-1.f)*std::min(.61f,r*.28f)),along,Y,std::min(1.7f,r*.91f),i?ward+3:0,Yellow);
        }
    }
    void frontage(const Solid& s){
        auto [x,y,n]=s.b;
        V p=s.c+n*s.r.z;
        float w=s.r.x;
        int code=s.key%13;
        Ink enamel=code%5==0?Vermilion:code%4==0?Yellow:code%3==1?Tint:Deep;
        Ink label=code%4==0&&code%5?Carbon:Light;
        m.box(s.c,s.r*2,DarkPlate,s.b);
        m.rect(p+n*.005f+y*1.289f,x*(w-.054f),y*.486f,enamel);
        m.rect(p+n*.012f-y*.491f,x*(w-.13f),y*1.291f,code==12?Louver:Glass);
        if(lod)return;
        const char* name[]={"SOUP","BATHS","TAPE","RELAY","TEA","PUMPS","POST","FLOUR","REPAIR","SALT","ROOMS","CINEMA","NIGHT BUS"};
        signboard(p+n*.027f+y*1.32f,x,y,2*w-.11f,.89f,name[code],enamel,label);
        for(float sign:{-1.f,1.f}){
            m.box(p+sign*x*(w-.113f),{.21f,3.7f,.104f},code%2?Deep:Steel,s.b);
            m.rect(p+sign*x*(w-.11f)+n*.055f+y*.34f,x*.035f,y*.33f,code%3?Yellow:Ice);
        }
        V foot=p-y*1.832f+n*.017f;
        float part=w-.175f;
        m.rect(foot+y*.188f,x*part,y*.188f,Steel);
        m.rect(foot+y*2.626f,x*part,y*.086f,Carbon);
        m.rect(foot+y*2.551f+n*.01f,x*(part*.91f),y*.043f,code==12?Deep:Light);
        if(code!=12){
            int count=std::clamp(int(w*1.9f),3,7);
            float pitch=2.f*part/count;
            for(int i=0;i<count;i++){
                V at=foot+x*(pitch*(i+.5f)-part);
                if(i==count/2){
                    doorway(at+n*.053f,x,n,pitch,2.48f,true,false,code);
                    continue;
                }
                m.rect(at+n*.004f+y*1.396f,x*(pitch*.49f),y*.973f,code%4?Carbon:Deep);
                for(int j=0;j<3;j++){
                    V shelf=at+y*(.624f+j*.58f)+n*.011f;
                    m.rect(shelf,x*(pitch*.46f),y*.028f,Slate);
                    int units=3+(code+i+j)%2;
                    for(int k=0;k<units;k++){
                        int sample=i*12+j*5+k*3+code;
                        if(sample%7==0)continue;
                        float h=.138f+.048f*(sample%6);
                        V q=shelf+x*pitch*((k+.5f)/units-.5f);
                        m.rect(q+n*.004f+y*(h*.5f),x*(pitch*.34f/units),y*(h*.5f),
                            sample%4==0?Yellow:sample%7==1?Vermilion:sample%3==0?Chalk:Slate);
                    }
                }
                m.rect(at+n*.032f+y*1.458f-x*pitch*.44f,x*(pitch*.048f),y*1.06f,Steel);
                m.rect(at+n*.047f+y*2.014f,x*pitch*.46f,y*.041f,Deep);
            }
        }
    }
    template<class F>static void blowers(const Solid& s,F emit){
        float radius=std::min(s.r.x,s.r.z)*.77f;
        int count=std::max(1,int(s.r.z/(radius*1.32f)));
        for(int i=0;i<count;i++){
            V p=s.c+s.b.y*(s.r.y+.008f)+s.b.z*(s.r.z*((i+.5f)*2/count-1));
            emit(p,radius);
        }
    }
    static void rotor(Batch& m,const Site& s,double t){
        V u=s.frame.x,w=s.frame.z;
        V center=s.at+s.frame.y*.043f;
        float rate=1.17f+.0081f*float(s.key%276);
        float phase=float(fmod(t*rate,1.))*tau*float(s.key&1024?1:-1);
        int n=6+int(s.key%3);
        for(int j=0;j<n;j++){
            float angle=phase+tau*j/n;
            V d=(u*cosf(angle)-w*sinf(angle))*s.size;
            V crossway=cross(s.frame.y,d);
            m.quad(center+d*.137f-crossway*.053f,center+d*.863f-crossway*.184f,
                   center+d*.934f+crossway*.041f,center+d*.15f+crossway*.066f,
                   j==0?Metal:Steel,.86f);
        }
    }
    void asset(const Solid& s){
        auto [u,v,w]=s.b;
        V r=s.r,p=s.c,top=p+v*r.y;
        if(Footbridge::fixture(s)){
            Ink base=s.key&Steam?Oxide:s.key&Station?Enamel:s.key&Shop?Bronze:s.key&Overlook?Verdigris:Deep;
            Ink topcoat=s.key&(Steam|Drum)?Yellow:s.key&Station?Light:Chalk;
            bool rail=s.kind==Kind::Rail;
            Ink color=rail?((s.key&(Under|Pylon))?s.key&Lip?base:Deep:topcoat):
                      (s.key&Spine)?base:s.key&Bay?Steel:Carbon;
            m.box(p,r*2,color,s.b);
            if(!lod&&rail&&(s.key&Pylon)&&r.y>.399f){
                V socket=p-v*(r.y-.138f);
                m.box(socket,{r.x*2+.071f,.183f,r.z*2+.071f},base,s.b);
                if(r.y>1.21f){
                    V bracket=p+v*(r.y-.424f);
                    m.box(bracket,{r.x*2+.036f,.382f,r.z*2+.021f},base,s.b);
                    m.box(bracket,{r.x*2+.05f,.139f,r.z*2+.043f},Light,s.b);
                }
            }
            return;
        }
        if(s.kind==Kind::Masonry){
            m.box(p,r*2,s.key&Steam?Oxide:s.key&Relief?Panel:s.key&Bay?Stone:DarkPlate,s.b);
            if(lod>1)return;
            for(float k:{-1.f,1.f}){
                V plane=p+w*((r.z+.018f)*k);
                m.rect(plane-u*(r.x*.74f),u*(k*.094f),v*r.y,s.key&Relief?Vermilion:Slate);
                for(float f=-r.y+3.2f;f<r.y-.46f;f+=6.77f){
                    m.rect(plane+v*f+w*(k*.008f),u*(k*r.x*.98f),v*.25f,Carbon);
                    m.rect(plane+v*f+w*k*.018f,u*(k*r.x*.39f),v*.06f,s.key&Bay?Ice:Yellow);
                }
            }
        }else if(s.kind==Kind::Cornice){
            m.box(p,r*2,s.key&Bay?Stone:s.key&Steam?Oxide:Metal,s.b);
            if(lod<2)for(float k:{-1.f,1.f}){
                m.rect(p+w*(k*(r.z+.014f)),u*(k*r.x),v*(r.y*.59f),Deep);
                m.rect(p+u*(k*(r.x+.014f)),w*(-k*r.z),v*(r.y*.59f),Deep);
            }
        }else if(s.kind==Kind::Glazing){
            m.box(p,r*2,s.key&Main?Glass:s.key&Reverse?Louver:Tint,s.b);
            if(lod<2){
                for(float side:{-1.f,1.f})
                    m.rect(top+v*.012f+w*((r.z-.055f)*side),u*r.x,-w*.062f,Deep);
                for(float at=-r.x+.42f;at<r.x;at+=2.13f)
                    m.rect(top+v*.018f+u*at,u*.046f,-w*r.z,Steel);
            }
        }else if(s.kind==Kind::Girder){
            m.box(p,r*2,s.key&Steam?Oxide:s.key&Bay?Metal:DarkPlate,s.b);
            if(lod<2&&r.z>1.2f){
                for(float side:{1.f,-1.f}){
                    V a=p+u*(r.x+.01f)*side;
                    m.rect(a,w*(-r.z*side),v*(.54f*r.y),Deep);
                }
            }
        }else if(s.kind==Kind::Vent){
            m.casing(p,r*2,.082f,Steel,s.b);
            if(lod==0){
                for(float k:{-1.f,1.f}){
                    V face=p+w*(k*(r.z+.007f));
                    m.rect(face,u*(k*r.x*.88f),v*(r.y*.7f),Louver);
                    m.rect(face+v*(r.y*.78f),u*(k*r.x*.63f),v*.044f,Yellow);
                    m.rect(p+u*(k*(r.x+.012f)),-w*(k*r.z*.85f),v*(r.y*.73f),Louver);
                }
                blowers(s,[&](V q,float rad){
                    m.pipe(q,q+v*.033f,rad,rad,Carbon,16);
                    m.pipe(q+v*.034f,q+v*.058f,rad*.176f,rad*.151f,Deep,12);
                    for(float l:{.46f,.69f,.89f})m.band(q+v*.054f,u,-w,rad*l,.019f,Deep,16);
                });
            }
        }else if(s.kind==Kind::Load&&(s.key&Band)){
            // Tied parcels fill the drop cages. The twine wraps the
            // side as well, visible when running the transverse stair.
            Ink paper=s.key&Bay?GreenCanvas:s.key&Steam?Fired:Plank;
            m.casing(p,r*2,.039f,paper,s.b);
            if(lod>1)return;
            for(float k:{-1.f,1.f}){
                V front=p+w*((r.z+.008f)*k);
                m.rect(front+u*(r.x*.223f*k),u*(k*.028f),v*(r.y-.023f),Suncloth);
                m.rect(p+u*((r.x+.008f)*k)+w*(r.z*.349f),-w*(k*.027f),v*(r.y-.021f),Suncloth);
                m.rect(front-u*(r.x*.35f*k)+v*.059f,u*(k*.149f),v*.091f,Newsprint);
                if(!lod)for(int j=0;j<3;j++){
                    m.rect(front-u*(r.x*.35f*k)+v*(.091f-.037f*j)+w*(k*.01f),u*(k*(j==1?.067f:.099f)),v*.009f,DarkPlate);
                }
                m.rect(top+v*(k<0?.011f:.018f)+u*(r.x*.223f*k),u*.028f,-w*(r.z-.02f),Suncloth);
            }
            m.rect(top+v*.025f+w*(r.z*.349f),u*(r.x-.02f),-w*.027f,Suncloth);
        }else if(s.kind==Kind::Load||s.kind==Kind::Counter){
            bool load=s.kind==Kind::Load;
            m.casing(p,r*2,.08f,load?(s.key?Oxide:Steel):DarkPlate,s.b);
            if(!lod&&r.x>.24f){
                for(float side:{-1.f,1.f}){
                    V f=p+w*((r.z+.018f)*side);
                    m.rect(f,u*(r.x*.84f*side),v*(r.y*.64f),Deep);
                    m.rect(f+v*(.31f*r.y)+w*(.009f*side),u*(r.x*.52f*side),v*.067f,load?Chalk:Ice);
                    m.rect(top+v*.011f+u*(r.x*.68f*side),u*.041f,-w*r.z,load?Yellow:Steel);
                }
            }
        }else if(s.kind==Kind::Hatch){
            if(!(s.key&Overlook)){
                m.box(p,r*2,Glass,s.b);
                if(!lod)for(float dx=-r.x+.11f;dx<r.x;dx+=1.47f)
                    m.rect(p+w*(r.z+.016f)+u*dx,u*.038f,v*r.y,Deep);
                return;
            }
            Ink enamel=(s.key&Steam)?Oxide:(s.key&Bay)?Tint:Chalk;
            m.box(p,r*2,enamel,s.b);
            if(lod>0)return;
            V face=p+w*(r.z+.009f);
            m.rect(face+v*.26f,u*(r.x-.087f),v*.876f,Deep);
            int panes=std::max(2,int(r.x*2.72f));
            float width=(r.x-.136f)/panes;
            for(int i=0;i<panes;i++){
                V q=face+u*(width*(2*i+1-panes))+w*.012f;
                m.rect(q+v*.156f,u*(width-.031f),v*.712f,(i==0&&s.key&Bay)?Light:Glass);
                m.rect(q+v*.994f,u*(width-.031f),v*.092f,Slate);
                m.rect(q+w*.006f+v*.479f,u*(width-.031f),v*.021f,Deep);
                if(i==panes-1&&s.key&Steam)m.rect(q+w*.016f,u*(width-.044f),v*.46f,Louver);
            }
            m.rect(face-v*.78f,u*r.x,v*.062f,Carbon);
            m.rect(face-v*1.21f,u*r.x,v*.032f,Deep);
        }else if(s.kind==Kind::Parapet){
            Ink shade=s.key&Steam?Vermilion:s.key&Bay?Steel:Chalk;
            m.box(p,r*2,shade,s.b);
            if(lod)return;
            V face=p+w*(r.z+.022f);
            m.rect(face+v*(r.y-.03f),u*r.x,v*.036f,Deep);
            if(r.x>.57f){
                for(float dx=-r.x+.106f;dx<r.x;dx+=.24f)
                    m.rect(face+u*dx,u*.057f,v*(r.y*.68f),Carbon);
                if(s.key&Laundry){
                    for(int i=0;i<3;i++){
                        V q=face+u*(i*.61f-.68f)+w*.038f;
                        V end=q-v*(.51f+i*.11f)+w*.088f;
                        Ink fabric=Ink(flexible|(i==0?Canvas:i==1?Tint:Chalk));
                        m.mapped(fabric,end-u*.239f,end+u*.239f,q+v*r.y+u*.26f,q+v*r.y-u*.26f);
                    }
                }
            }
        }else if(s.kind==Kind::Duct){
            m.casing(p,r*2,.096f,Oxide,s.b);
            if(!lod){
                for(float k=-r.z+.2f;k<r.z;k+=1.64f)m.box(p+w*k,{r.x*2+.07f,r.y*2+.07f,.11f},Carbon,s.b);
            }
        }else if(s.kind==Kind::Lamp&&(s.key&Shelter)){
            if(s.key&Branch){m.box(p,r*2,s.key&Reverse?Ice:Light,s.b);return;}
            m.casing(p,r*2,.115f,Deep,s.b);
            m.box(p-v*(r.y*.78f),{2*r.x-.35f,.123f,2*r.z-.061f},s.key&Reverse?Ice:Light,s.b);
            if(!lod)for(float side:{-1.f,1.f})
                m.box(p+u*(side*(r.x-.113f)),{.114f,2*r.y+.024f,2*r.z+.031f},Yellow,s.b);
        }else if(s.kind==Kind::Lamp&&s.key&Overlook){
            m.pipe(p-v*r.y,top,r.x,r.x,Deep,7);
            m.casing(top+v*.08f,{.401f,.22f,.406f},.064f,Vermilion,s.b);
            m.pipe(top-v*.271f,top,.116f,.186f,Light,8);
            m.pipe(top-v*.32f,top-v*.27f,.138f,.14f,Deep,8);
        }else if(s.kind==Kind::Lamp){
            m.box(p,r*2,Carbon,s.b);
            if(!lod){
                m.box(p+v*(r.y*.32f),V{2*r.x+.014f,r.y,2*r.z+.014f},Route,s.b);
                m.box(top-v*.054f,{2*r.x+.026f,.108f,2*r.z+.024f},Light,s.b);
            }
        }else if(s.kind==Kind::Power&&(s.key&Station)){
            m.box(p,r*2,Deep,s.b);
            if(lod<2)for(float k:{-1.f,1.f}){
                V face=p+w*((r.z+.016f)*k);
                m.rect(face,u*(k*(r.x-.03f)),v*(r.y-.047f),Oxide);
                lettering(m,face+w*k*.011f,u*k,v,.671f,"RESERVOIR",Chalk);
                for(float end:{-1.f,1.f})
                    m.rect(face+u*(end*(r.x-.67f))+w*k*.013f,u*(k*.34f),v*.19f,Ice);
            }
        }else if(s.kind==Kind::Power){
            m.box(p,r*2,s.key&Spine?Oxide:DarkPlate,s.b);
            if(lod<2){
                if(s.key&Drum){
                    V base=p-v*(r.y+.02f);
                    m.rect(base,u*(r.x*.87f),w*(r.z*.59f),s.key&Spine?Ice:Carbon);
                    for(float k:{-1.f,1.f}){
                        V q=p+w*(k*(r.z+.032f));
                        m.rect(q,u*(r.x*k*.94f),v*(r.y*.43f),s.key&Spine?Ice:Chalk);
                        m.rect(q+w*(k*.008f),u*(r.x*k*.72f),v*(r.y*.18f),Carbon);
                    }
                }else{
                    for(float k:{-1.f,1.f}){
                        m.rect(p+w*(k*(r.z+.012f)),u*(r.x*.46f*k),v*(r.y*.83f),Ice);
                        m.rect(p+u*(k*(r.x+.012f)),-w*(r.z*.28f*k),v*(r.y*.78f),Ice);
                    }
                }
            }
        }else if(s.stairs()){
            m.box(p-v*.147f,{r.x*1.95f,r.y*1.19f,r.z*2},Deep,s.b);
            V z=norm(reject(w,Y));
            Basis flat=Basis::along(z);
            int n=s.risers();
            V delta=w*(r.z*2/n);
            V start=top-w*r.z;
            float depth=dot(delta,z);
            for(int i=0;i<n;i++){
                V center=start+delta*(i+.5f)+Y*(delta.y*.5f);
                // The first riser stops at its landing. A skirt below the
                // floor duplicates the lip of stairs in the next parcel.
                float riser=i==0?delta.y:.308f;
                m.box(center-Y*(riser*.5f),{2*r.x,riser,depth},i%2?Steel:Slate,flat);
                m.rect(center+Y*.006f-z*(depth*.5f-.044f),flat.x*r.x,-z*.035f,i==n-1?Yellow:Chalk);
            }
        }else if(s.kind==Kind::Stair){
            m.box(p,r*2,Slate,s.b);m.rect(top+v*.008f-w*(r.z-.034f),u*r.x,-w*.035f,(s.key&Lip)?Yellow:Chalk);
        }else if(s.kind==Kind::Rail){
            m.box(p,r*2,s.key&(Under|Pylon)?Deep:Yellow,s.b);
        }else if(s.kind==Kind::Awning){
            Ink color=s.key&Bay?Metal:s.key&Shop?Canvas:Grating;
            if(s.key&Shelter){
                color=s.key&Steam?Yellow:s.key&Shop?Canvas:Tint;
                m.box(p,r*2,color,s.b);
                int strips=std::max(2,int(r.x*3.7f));
                for(int i=0;i<strips;i+=2)
                    m.rect(top+v*.005f+u*(r.x*((i+.5f)*2/strips-1)),u*(r.x/strips),-w*r.z,Chalk);
                m.box(p+w*(r.z-.03f)-v*.074f,{2*r.x,.19f,.061f},color,s.b);
            }else m.box(p,r*2,color,s.b);
        }else{
            m.box(p,r*2,s.key&Spine?DarkPlate:s.key&Bay?Steel:Slate,s.b);
        }
    }
    // Thin planter boxes often drop below the distant size threshold
    // before the tree does. Keep the paving and soil directly below a
    // surviving trunk, including on the inverted gardens.
    static bool supportsTree(const Solid& s,std::span<const V> roots){
        for(V p:roots){
            V d=abs3(s.b.local(p-s.c))-s.r;
            if(s.form==Solid::Form::Cylinder){
                if(d.x<.04f&&d.y<.04f&&d.z<.08f)return true;
            }else if(d.x<.06f&&d.z<.06f&&d.y<1.34f)return true;
        }
        return false;
    }
    static bool retained(const Solid& s,std::span<const V> roots,int level){
        return level<2||Footbridge::fixture(s)||s.kind==Kind::Trunk||s.form==Solid::Form::Face||
               std::max({s.r.x,s.r.y,s.r.z})>=(level>2?3.71f:1.85f)||supportsTree(s,roots);
    }
    void build(const Chunk &ch){
        std::vector<V> roots;
        if(lod>1)for(auto& s:ch.shapes)if(s.kind==Kind::Trunk)roots.push_back(s.c-s.b.z*s.r.z);
        size_t wash=0;
        for(const Solid &s:ch.shapes){
            if(s.form==Solid::Form::Face){
                Ink ink=s.kind==Kind::Channel?Lagoon:cover(s);
                m.tri(s.c+s.b.x,s.c+s.b.y,s.c+s.b.z,Batch::mat(ink));
                // The water also uses the tone channel for distance
                // around the weir. The shader restores unit brightness.
                if(wash<ch.washes.size()&&ch.washes[wash].index==size_t(&s-ch.shapes.data())){
                    auto& marks=ch.washes[wash++].corners;
                    for(int j=0;j<3;j++){
                        auto& rgba=m.data[m.data.size()-3+j].rgba;
                        rgba.g=marks[j].value;
                        rgba.b=marks[j].edge;
                        if(ink==Lagoon){rgba.a=Current;rgba.r=marks[j].reach;}
                    }
                }
                continue;
            }
            if(!retained(s,roots,lod))continue;
            if(s.form==Solid::Form::Cylinder){round(s);continue;}
            switch(s.kind){
                case Kind::Cladding:case Kind::Garden:case Kind::Channel:planted(s);break;
                case Kind::Shopfront:frontage(s);break;
                case Kind::Wall:case Kind::Gate:case Kind::Vault:case Kind::Signal:equipment(s);break;
                case Kind::Housing:case Kind::Workshop:case Kind::Cabin:case Kind::Store:building(s);break;
                case Kind::Floor:case Kind::Grate:case Kind::Concrete:case Kind::Plate:deck(s);break;
                default:asset(s);break;
            }
        }
        for(auto &path:ch.roads)road(path);
        for(const Site& s:ch.sites){
            if(s.type==Monument::Turbine)Landmark(m,s,lod).bake();
            else if(s.type<=Monument::HerbBox)Botany(m,s,lod).grow();
            else if(s.type==Monument::WashSign)WashArt(m,s,lod).plate();
            else if(s.type==Monument::LaundryWall)WashArt(m,s,lod).wall();
            else if(s.type==Monument::Cleaners)WashArt(m,s,lod).runner();
            else if(s.type==Monument::Condenser)CondensingRoom(m,s,lod).bank();
            else if(s.type==Monument::StillSign)CondensingRoom(m,s,lod).lintel();
            else if(s.type==Monument::ClockFace)MarketArt(m,s,lod).towerDial();
            else if(s.type==Monument::FoundryBell)MarketArt(m,s,lod).bell();
            else if(s.type==Monument::BellSign)MarketArt(m,s,lod).bellSign();
            else if(s.type==Monument::SluiceDial)CondensingRoom(m,s,lod).registerPlate();
            else if(s.type==Monument::Clerestory)CondensingRoom(m,s,lod).canopy();
            else if(s.type==Monument::SortingLip)CondensingRoom(m,s,lod).loading();
            else if(s.type==Monument::Dispatch)ParcelRoom(m,s,lod).mail();
            else if(s.type==Monument::Postmark)ParcelRoom(m,s,lod).postmark();
            else if(s.type==Monument::BeltPost)ParcelRoom(m,s,lod).drum();
            else if(s.type>=Monument::Kite)Dwelling(m,s,lod).decorate();
            else if(s.type>=Monument::Grocer)MarketArt(m,s,lod).decorate();
            else if(s.type>=Monument::Selvedge)Textile(m,s,lod).decorate();
            else Interior(m,s,lod).decorate();
        }
        if(lod<2){
            for(auto &line:ch.cables)m.cable(line.a,line.b,line.sag,line.width,Carbon,16);
        }
    }
};
} // namespace gs
