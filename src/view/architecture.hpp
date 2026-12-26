#pragma once
#include "landmarks.hpp"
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
struct Architecture {
    Batch &m;
    Rng rng;
    int lod;
    int ward;
    void deck(const Solid& s){
        const auto &[u,v,w]=s.b;
        float a=s.r.x,b=s.r.y,c=s.r.z;
        V top=s.c+v*b;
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
                m.rect(edge,u*(a-.21f),-w*.42f,Carbon);
                int n=int(a/.5f);
                for(int i=-n+1;i<n;i++){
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
                m.rect(p+v*.016f,u*.092f,w*-.11f,Steel);
                if(i%3==0&&width){
                    m.rect(p+v*.017f,u*.065f,w*-.44f,side?Yellow:Light);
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
            for(int j=-4;j<=4;j++)m.rect(patch+v*.003f+w*(j*.15f),u*.412f,-w*.037f,Slate);
        }
        if(s.key&Lane && !side && c>4.5f){
            V p=top+v*.02f+w*(c-2.45f);
            for(int i=0;i<2;i++)
                arrow(m,p-w*(i*.52f),-u,w,.56f,Route);
        }
    }
    void tower(const Solid &s){
        float a=s.r.x,b=s.r.y,c=s.r.z;
        if(s.key&Pylon){
            m.box(s.c,s.r*2,Stone,s.b);
            if(lod<2)for(float k:{-1.f,1.f}){
                m.box(s.c+s.b.y*(b-.86f)*k,{2*a+.55f,1.7f,2*c+.55f},Deep,s.b);
                m.box(s.c+s.b.y*(b-1.52f)*k,{2*a+.62f,.16f,2*c+.62f},Yellow,s.b);
                for(float j:{-1.f,1.f})
                    m.box(s.c+s.b.z*(k*c)+s.b.x*(j*a*.76f),{.18f,b*2,.16f},Slate,s.b);
            }
            return;
        }
        if(std::min(a,c)<.36f){
            m.box(s.c,s.r*2,Deep,s.b);
            m.box(s.c+s.b.y*(b*.12f),{2*a+.025f,.18f,2*c+.035f},Route,s.b);
            return;
        }
        int type=rng.pick(5);
        Ink coat=type==3?Panel:type==1?Deep:DarkPlate;
        m.box(s.c,s.r*2,coat,s.b,rng.range(.78f,1.22f));
        if(lod>1)return;
        bool spine=s.key&Spine;
        float sill=std::min(b*.25f,1.15f);
        for(float edge:{-1.f,1.f}){
            m.box(s.c+Y*(edge*(b-sill)),{a*2+.72f,sill,c*2+.72f},type==2?Steel:Carbon);
        }
        if(!spine&&lod==1)return;
        int levels=std::clamp(int(b/rng.range(1.65f,3)),1,14);
        for(int i=0;i<4;i++){
            V n=i==0?X:i==1?Z:i==2?-X:-Z;
            V u=cross(Y,n);
            Basis basis{u,Y,n};
            float w=i%2? a:c;
            V p=s.c+n*(i%2? c:a);
            int fins=rng.integer(1,4);
            float phase=rng.range(-.75f,.75f);
            for(int j=0;j<fins;j++){
                float dx=lerp(-w+.35f,w-.35f,(j+.5f)/fins);
                V q=p+u*dx;
                float thick=rng.range(.18f,1.05f);
                m.box(q+n*.28f,{thick,2*b,.69f},rng.chance(.4f)?Slate:Carbon,basis);
                if(rng.chance(.18f))m.rect(q+n*.634f+Y*(b*phase),u*(thick*.23f),Y*(b*.21f),rng.chance()?Ice:Yellow);
            }
            for(int k=1;k<levels;k++){
                float y=lerp(-b,b,float(k)/levels);
                V q=p+Y*y;
                if(type==2 || type==3 || k%3==1){
                    float extent=rng.range(.55f,1.0f)*w;
                    m.box(q,{extent*2,.33f,(type==3?3.6f:1.7f)},type==3?Steel:Deep,basis);
                    if(lod==0 && rng.chance(.55f)){
                        m.rect(q+n*(type==3?1.805f:.858f)+u*(extent*.48f),
                               u*(extent*.35f),Y*.057f,rng.chance()?Light:Coral);
                    }
                }
            }
            if(lod==1)continue;
            int strips=rng.integer(1,4);
            for(int j=0;j<strips;j++){
                float thick=rng.range(.08f,.4f);
                V anchor=p+u*rng.range(-w,w)+n*rng.range(.48f,1.6f);
                float low=-b*rng.range(.35f,1),high=b*rng.range(.6f,1);
                Ink col=rng.chance(.15f)?Vermilion:rng.chance()?Steel:Carbon;
                m.pipe(anchor+Y*low,anchor+Y*high,thick,thick,col,6);
                for(int k=0;k<3;k++){
                    V q=anchor+Y*lerp(low,high,(k+.25f)/3.15f);
                    m.box(q,{2*thick+.24f,.24f,2*thick+.22f},Carbon,basis);
                }
            }
            if(spine&&b>6.f&&rng.chance(.7f)){
                float width=std::min(4.7f,w*.95f);
                float high=std::min(10.f,b);
                V q=p+n*1.5f+u*(-w*.47f)+Y*(b*.15f);
                m.box(q,{width,high,.75f},Carbon,basis);
                V f=q+n*.39f;
                m.rect(f,u*(width*.47f),Y*(high*.475f),rng.chance()?Vermilion:Slate);
                int num=rng.pick(100);
                float ht=std::min(width*.68f,high*.32f);
                for(int k=0;k<2;k++)numeral(m,f+n*.02f+u*((k-.5f)*ht*.65f)+Y*(high*.22f),u,Y,ht,k?num%10:num/10,China);
                for(int j=0;j<8;j++)
                    m.rect(f+n*.025f+u*((j-3.5f)*width*.09f)-Y*(high*.27f),u*(width*rng.range(.012f,.037f)),Y*(high*.11f),Deep);
                m.box(q+Y*(high*.51f),{width+.43f,.17f,1.4f},Light,basis);
            }
            for(int k=0;k<(spine?9:3);k++){
                float ext=rng.range(.3f,w*.53f);
                V q=p+Y*rng.range(-b*.9f,b*.9f)+u*rng.range(-w+ext,w-ext);
                m.box(q,{2*ext,rng.range(.6f,2.9f),rng.range(.5f,2.6f)},rng.chance()?Deep:Panel,basis);
            }
        }
    }
    void equipment(const Solid& s){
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
    void lift(const Field& f){
        if(f.type!=0)return;
        V p=f.at+Y*.04f;
        m.band(p,X,-Z,2.1f,.36f,Carbon,24);
        m.band(p+Y*.006f,X,-Z,2.f,.095f,Ice,24);
        m.band(p+Y*.006f,X,-Z,1.64f,.055f,Carbon,24);
        for(int i=0;i<3;i++)arrow(m,p+Z*((i-1)*.58f)+Y*.009f,X,-Z,.66f,Ice);
        if(lod>1)return;
        for(int j=0;j<6;j++){
            float a=j*tau/6;
            V axis=X*cosf(a)+Z*sinf(a);
            V q=p+axis*2.14f;
            m.box(q+Y*.15f,{.34f,.32f,.31f},Deep);
            m.box(q+Y*.24f,{.36f,.087f,.34f},Ice);
        }
    }
    void rig(const Chunk& ch){
        if(lod>1)return;
        V p=ch.hub;
        if(rng.chance(.65f)){
            V a=p+V{rng.range(14.f,23.f),rng.range(8,18),rng.range(23.f,32.f)};
            V b=p+V{rng.range(-19,-10),rng.range(12,21),rng.range(-32,-18)};
            int count=lod?2:rng.integer(3,8);
            float sag=rng.range(2.1f,5.2f);
            for(int j=0;j<count;j++){
                V shift=X*(j*.33f);
                m.cable(a+shift,b+shift,sag+j*.14f,rng.range(.065f,.17f),Carbon,lod?5:11);
            }
            for(auto tip:{a,b})m.bar(tip-Y,tip+Y*31,.64f,.72f,Deep);
        }
        if(lod==0){
            V a=p+V{-6,-2,-6},b=p+V{-7,-14,6};
            for(int j=0;j<4;j++)
                m.bar(a+X*(4.f*j),b+X*(4.f*j),.31f,.66f,Carbon);
        }
    }
    void build(const Chunk &ch){
        for(const Solid &s:ch.shapes){
            if(lod>1&&s.kind!=Kind::Hull&&s.kind!=Kind::Floor&&s.kind!=Kind::Plate&&s.kind!=Kind::Concrete)continue;
            switch(s.kind){
                case Kind::Wall:case Kind::Gate:case Kind::Vault:case Kind::Signal:equipment(s);break;
                case Kind::Hull:tower(s);break;
                default:deck(s);
            }
        }
        for(auto f:ch.fields)lift(f);
        for(const Site& s:ch.sites)if(lod<2||(s.type==Monument::Turbine&&s.size>10))
            Landmark(m,s,lod).bake();
        rig(ch);
        if(ch.id==Cell{} && lod<2){
            // A painted apron at the first gap. It stays readable without the HUD.
            for(int i=0;i<3;i++)arrow(m,{0,.022f,-10.6f-.78f*i},X,-Z,.87f,Route);
            for(int i=0;i<6;i++)m.rect({2.12f+.165f*i,.023f,-14.02f},X*.046f,-Z*.54f+X*.144f,Carbon);
            for(int j=0;j<2;j++){
                V p={-6.484f,4.18f,-9.f-1.68f*j};
                numeral(m,p,-Z,Y,2.07f,j?9:0,China);
            }
            for(int i=0;i<3;i++)arrow(m,V{-3.88f-1.21f*i,.084f,.63f},Z,-X,.71f,Ice);
            m.rect({-6.481f,5.55f,-10},-Z*2.9f,Y*.07f,Yellow);
            for(float side:{1.f,-1.f}){
                V p={3.42f*side,.006f,-14.84f};
                m.box(p+Y*.44f,{.17f,.87f,.32f},Carbon);
                m.box(p+Y*.69f,{.18f,.26f,.345f},Route);
                m.box(p+Y*.88f,{.18f,.054f,.35f},Light);
            }
            m.rect({0,.036f,-14.75f},X*3.36f,-Z*.21f,Route);
            m.rect({0,.043f,-14.37f},X*3.36f,-Z*.069f,Carbon);
        }
    }
};
} // namespace gs
