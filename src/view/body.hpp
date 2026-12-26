#pragma once
#include "render.hpp"
#include "game/posture.hpp"

namespace gs {
struct Anatomy {
    Batch &m;
    // Tailor a continuous surface around an articulated centre line. Adjacent
    // sections share their normal, even where the fabric changes colour.
    struct Cut {
        V center;
        float width,depth;
        Ink ink=Cloth;
        float tone=1;
    };
    static constexpr int sides=16;
    struct Loop { V p[sides],n[sides]; };
    void skin(Loop* loops,const Cut* rows,int count,int around){
        for(int j=0;j<count;j++){
            auto &row=loops[j];
            auto &prev=loops[std::max(j-1,0)];
            auto &next=loops[std::min(j+1,count-1)];
            for(int i=0;i<around;i++){
                V across=row.p[(i+1)%around]-row.p[(i+around-1)%around];
                V radial=norm(row.p[i]-rows[j].center);
                row.n[i]=norm(cross(across,next.p[i]-prev.p[i]),radial);
            }
        }
        for(int j=0;j<count-1;j++){
            auto &a=loops[j],&b=loops[j+1];
            Color shade=Batch::mat(rows[j].ink,rows[j].tone);
            for(int i=0;i<around;i++){
                int k=(i+1)%around;
                Vertex a0{a.p[i],a.n[i],shade},a1{a.p[k],a.n[k],shade};
                Vertex b0{b.p[i],b.n[i],shade},b1{b.p[k],b.n[k],shade};
                m.data.insert(m.data.end(),{a0,a1,b1,b1,b0,a0});
            }
        }
        for(int i=0;i<around;i++){
            int k=(i+1)%around;
            auto &a=loops[0],&b=loops[count-1];
            m.tri(rows[0].center,a.p[k],a.p[i],Batch::mat(rows[0].ink));
            m.tri(rows[count-1].center,b.p[i],b.p[k],Batch::mat(rows[count-1].ink));
        }
    }
    void loft(V across,std::initializer_list<Cut> sections,int n=12){
        Loop loops[24];
        const Cut *row=sections.begin();
        int count=int(sections.size());
        V last=across;
        for(int i=0;i<count;i++){
            auto &cut=row[i];
            V a=cut.center-row[std::max(0,i-1)].center;
            V b=row[std::min(count-1,i+1)].center-cut.center;
            V tangent=norm(norm(a)+norm(b),norm(a,-Y));
            V x=norm(reject(last,tangent),Basis::along(tangent).x);
            if(i==0)x=norm(reject(across,tangent),x);
            V y=cross(tangent,x);
            last=x;
            for(int j=0;j<n;j++){
                float angle=tau*j/n;
                loops[i].p[j]=cut.center+x*(cosf(angle)*cut.width)+y*(sinf(angle)*cut.depth);
            }
        }
        skin(loops,row,count,n);
    }
    void hand(V wrist,V along,V back,float side,float open){
        V f=norm(along,-Z),n=norm(reject(back,f),Basis::along(f).y);
        V thumb=norm(cross(n,f))*side;
        auto at=[&](float t,float w=0.f,float h=0.f){return wrist+f*t+thumb*w+n*h;};
        loft(thumb,{
            {at(-.023f),.032f,.024f,Rubber},
            {at(.005f),.034f,.024f,Rubber},
            {at(.028f,0,-.002f),.039f,.025f,Deep},
            {at(.052f,0,-.003f),.045f,.024f,Deep},
            {at(.074f),.045f,.021f,Carbon},
            {at(.088f),.041f,.018f,Carbon},
            {at(.096f),.027f,.009f,Rubber}
        });
        // A soft glove has a pad over each metacarpal. The fingers follow
        // separate arcs at the proximal and distal joints.
        for(int j=0;j<4;j++){
            float offset=(1.5f-j)*.021f;
            float l=j==0?.084f:j==1?.093f:j==2?.087f:.069f;
            float root=.088f-(j==3?.011f:j==1?0:.004f);
            float w=j==3?.0096f:.0114f;
            float curl=(1.f-open)*(.92f+j*.104f);
            float fan=(1.43f-j)*(.053f+.097f*open);
            auto bend=[&](float angle){return norm(f*cosf(angle)-n*sinf(angle)+thumb*fan);};
            V a=at(root,offset);
            V b=a+bend(curl*.67f+.023f)*(.44f*l);
            V c=b+bend(curl*1.76f+.078f)*(.32f*l);
            V d=c+bend(curl*2.57f+.11f)*(.24f*l);
            loft(thumb,{
                {at(root-.022f,offset*.91f,.006f),w,w*1.17f,Deep},
                {a,w,w*1.42f,Carbon},
                {lerp(a,b,.29f),w*1.047f,w*1.13f,Carbon},
                {lerp(a,b,.86f),w,w,Deep},
                {b,w,.99f*w,j==0?Vermilion:Deep},
                {lerp(b,c,.48f),w*.94f,w*.93f,Carbon},
                {c,w*.87f,w*.85f,Rubber},
                {lerp(c,d,.71f),w*.81f,w*.74f,Rubber},
                {d,w*.34f,w*.33f,Rubber}
            },8);
            V seam=at(.049f,offset*.8f,.021f);
            V tip=at(root-.011f,offset*.95f,.0195f);
            m.bar(seam,tip,.0065f,.0028f,j==0?Vermilion:Slate,1,n);
        }
        V base=at(.012f,.021f,-.004f);
        V joint=at(.042f,.043f+.011f*open,-.015f);
        V mid=at(.069f,.049f+.026f*open,-.029f+.013f*open);
        V tip=at(.1f,.035f+.043f*open,-.033f+.017f*open);
        loft(n,{
            {base,.016f,.017f,Deep},
            {joint,.018f,.017f,Deep},
            {mid,.013f,.0128f,Carbon},
            {lerp(mid,tip,.61f),.012f,.011f,Rubber},
            {tip,.006f,.006f,Rubber}
        },9);
        // Back-of-glove reflective seam.
        V stripe=at(.032f,.004f,.0237f);
        m.bar(stripe-thumb*.024f,stripe+thumb*.024f,.005f,.003f,side<0?Chalk:Vermilion,1,n);
    }
    void sleeve(V shoulder,V elbow,V wrist,V x,float side){
        V upper=elbow-shoulder,lower=wrist-elbow;
        auto a=[&](float t){return shoulder+upper*t;};
        auto b=[&](float t){return elbow+lower*t;};
        V across=norm(reject(x,norm(upper)),X);
        loft(across,{
            {a(-.164f),.046f,.052f,Uniform},
            {a(-.066f),.083f,.088f,side<0?Vermilion:Chalk},
            {a(.13f),.092f,.095f,side<0?Vermilion:Chalk},
            {a(.251f),.087f,.089f,Deep},
            {a(.275f),.086f,.087f,side<0?Chalk:Vermilion},
            {a(.332f),.082f,.087f,Uniform},
            {a(.57f),.073f,.076f,Cloth},
            {a(.68f),.076f,.071f,Cloth,.78f},
            {a(.78f),.065f,.065f,Cloth},
            {a(.89f),.066f,.06f,Carbon},
            {elbow,.064f,.059f,Carbon},
            {b(.156f),.062f,.063f,Cloth},
            {b(.298f),.061f,.061f,Cloth,1.14f},
            {b(.399f),.054f,.058f,Cloth,.78f},
            {b(.451f),.058f,.059f,Cloth},
            {b(.56f),.054f,.053f,Cloth},
            {b(.647f),.046f,.044f,Deep},
            {b(.682f),.047f,.046f,Carbon},
            {b(.724f),.046f,.045f,side<0?Route:China},
            {b(.784f),.045f,.044f,Rubber},
            {b(.836f),.043f,.042f,side<0?Vermilion:Steel},
            {b(.862f),.043f,.042f,Carbon},
            {b(.98f),.039f,.036f,Carbon},
            {b(1.026f),.033f,.029f,Carbon}
        });
    }
    void shoes(V ankle,V dir,V up,float side){
        V f=norm(reject(dir,up),-Z),x=norm(cross(f,up),X);
        V heel=ankle-up*.094f;
        auto at=[&](float t,float h,float w=0.f){return heel+f*t+up*h+x*w;};
        struct Profile {float y,toe,back,wide; Ink ink;};
        static constexpr Profile rows[]={
            {.004f,.192f,-.062f,.05f,Rubber},
            {.011f,.208f,-.073f,.057f,Rubber},
            {.024f,.213f,-.074f,.061f,Steel},
            {.034f,.214f,-.074f,.061f,Chalk},
            {.045f,.211f,-.073f,.059f,Carbon},
            {.059f,.203f,-.069f,.057f,Carbon},
            {.074f,.183f,-.065f,.054f,Uniform},
            {.083f,.131f,-.06f,.051f,Deep},
            {.119f,.077f,-.055f,.048f,Deep},
            {.134f,.047f,-.051f,.045f,Rubber},
            {.138f,.024f,-.031f,.028f,Rubber}
        };
        // Heel, waist and toe box follow different profiles. Curve the sole
        // clear of the ground at the toe so the shoe can roll off contact.
        constexpr V2 pattern[sides]={
            {.81f,.0f},{.86f,.24f},{1.f,.52f},{.94f,.78f},{.61f,.947f},{.0f,1.f},
            {-.61f,.947f},{-.94f,.78f},{-1.f,.52f},{-.86f,.24f},{-.81f,.0f},
            {-.855f,-.42f},{-.74f,-.76f},{-.43f,-.947f},{0.f,-1.f},{.59f,-.873f}
        };
        constexpr int n=int(sizeof(rows)/sizeof(*rows));
        Cut cuts[n];
        Loop loops[n];
        for(int j=0;j<n;j++){
            auto &c=rows[j];
            cuts[j]={at(0,c.y),c.wide,c.toe,c.ink};
            for(int i=0;i<sides;i++){
                auto q=pattern[i];
                float l=q.y>=0?c.toe*q.y:-c.back*q.y;
                float bend=ease(.124f,.211f,l);
                float arch=ease(.11f,.054f,l)*ease(.003f,.063f,l);
                float sole=c.y+.024f*bend+.007f*arch*ease(.046f,.011f,c.y);
                loops[j].p[i]=at(l,sole,(q.x-.166f*side*sq(std::max(0.f,q.y)))*c.wide);
            }
        }
        skin(loops,cuts,n,sides);
        for(float k:{-1.f,1.f}){
            float w=side*k;
            V start=at(.015f,.113f,w*.039f);
            V mid=at(.079f,.064f,w*.052f);
            V end=at(.151f,.071f,w*.043f);
            m.bar(start,mid,.018f,.007f,k>0?Route:Chalk,1,x);
            m.bar(mid,end,.011f,.006f,k>0?Route:Chalk,1,x);
        }
        // Woven tongue and crossed laces sit on the sloping instep.
        V a=at(.045f,.144f),b=at(.138f,.088f);
        V nrm=norm(up+f*.52f);
        m.bar(a,b,.062f,.012f,Carbon,1,nrm);
        for(int j=0;j<4;j++){
            float t=.09f+j*.207f;
            V start=lerp(a,b,t)+nrm*.008f;
            V end=lerp(a,b,t+.153f)+nrm*.008f;
            m.bar(start-x*.029f,end+x*.029f,.0041f,.0023f,j?Chalk:Route,1,nrm);
            m.bar(start+x*.029f,end-x*.029f,.0041f,.0023f,j?Chalk:Route,1,nrm);
        }
        m.bar(at(.149f,.087f,-.022f),at(.149f,.087f,.022f),.013f,.005f,Vermilion,1,up);
        V tab=at(-.054f,.122f);
        m.bar(tab,tab+up*.036f-f*.011f,.021f,.008f,Vermilion,1,-f);
    }
    void trouser(V hip,V knee,V ankle,V x,float side){
        V thigh=knee-hip,calf=ankle-knee;
        auto a=[&](float t){return hip+thigh*t;};
        auto b=[&](float t){return knee+calf*t;};
        loft(x,{
            {a(-.108f),.082f,.085f,Cloth},
            {a(.034f),.096f,.121f,Cloth},
            {a(.203f),.099f,.12f,Uniform},
            {a(.46f),.091f,.109f,Uniform},
            {a(.637f),.084f,.092f,Cloth},
            {a(.746f),.078f,.081f,Cloth},
            {a(.84f),.078f,.088f,Carbon},
            {a(.95f),.081f,.088f,Carbon},
            {knee,.081f,.085f,Carbon},
            {b(.132f),.075f,.078f,Cloth},
            {b(.23f),.076f,.084f,Uniform},
            {b(.39f),.077f,.079f,Uniform},
            {b(.594f),.062f,.065f,Cloth},
            {b(.69f),.055f,.057f,Cloth},
            {b(.767f),.054f,.061f,Cloth,.8f},
            {b(.815f),.058f,.058f,Deep},
            {b(.853f),.049f,.047f,side>0?Vermilion:Slate},
            {b(.892f),.045f,.041f,Rubber},
            {b(1.03f),.034f,.036f,Rubber}
        });
        V outer=norm(reject(x*side,norm(thigh)),x*side);
        V stripe=outer*.099f;
        V leg=norm(thigh,-Y);
        V w=norm(cross(outer,leg),X);
        V pocket=a(.411f)+stripe*.948f;
        m.casing(pocket,{.129f,.151f,.033f},.011f,Deep,{w,-leg,outer});
        m.casing(pocket-leg*.051f+outer*.017f,{.127f,.052f,.012f},.005f,Slate,{w,-leg,outer});
        m.bar(pocket-w*.04f+outer*.024f-leg*.05f,pocket+w*.037f+outer*.024f-leg*.05f,
              .009f,.003f,side<0?Chalk:Vermilion,1,outer);
        V outside=norm(reject(x*side,norm(calf)),x*side);
        V shin=b(.49f)+outside*.072f;
        for(int k=0;k<3;k++){
            V mark=shin+norm(calf)*(.023f*k);
            m.bar(mark-w*.028f,mark+w*.028f+norm(calf)*.017f,.009f,.006f,k==2?Vermilion:Steel,1,outside);
        }
    }
    // A textile cowl surrounds a dark wind shield. It casts into the world
    // even when the main view is looking out through it.
    void hood(const Runner& r,const Posture& body){
        V spine=norm(body.chest-body.pelvis,body.y);
        V x=r.right();
        V f=rotate(r.forward,x,std::clamp(r.pitch*.51f,-.76f,.575f));
        V y=norm(cross(x,f),body.y);
        V neck=body.chest+spine*.051f-body.f*.022f;
        V head=neck+body.y*.156f+r.forward*.072f;
        V throat=head-y*.076f-f*.027f;
        loft(body.shoulders,{
            {body.chest-spine*.057f,.135f,.113f,Cloth},
            {neck,.125f,.114f,Deep},
            {lerp(neck,throat,.34f),.108f,.098f,Vermilion},
            {throat,.089f,.08f,Rubber},
            {head,.073f,.069f,Deep}
        });
        auto at=[&](float h,float d,float w=0.f){return head+y*h+f*d+x*w;};
        loft(x,{
            {at(-.123f,-.035f),.081f,.095f,Deep},
            {at(-.105f,-.025f),.098f,.113f,Vermilion,.64f},
            {at(-.071f,-.025f),.109f,.124f,Vermilion,.78f},
            {at(.002f,-.029f),.116f,.131f,Vermilion},
            {at(.068f,-.019f),.113f,.135f,Vermilion},
            {at(.096f,-.017f),.104f,.121f,Vermilion},
            {at(.131f,-.024f),.077f,.091f,Vermilion},
            {at(.148f,-.03f),.036f,.051f,Vermilion},
            {at(.151f,-.031f),.016f,.024f,Vermilion}
        },16);
        loft(x,{
            {at(-.114f,.055f),.053f,.041f,Rubber},
            {at(-.083f,.055f),.082f,.076f,Carbon},
            {at(-.034f,.058f),.096f,.081f,Deep},
            {at(-.027f,.058f),.104f,.082f,Rubber},
            {at(.014f,.054f),.109f,.091f,Black},
            {at(.053f,.051f),.104f,.085f,Carbon},
            {at(.064f,.06f),.096f,.073f,Chalk},
            {at(.076f,.052f),.097f,.07f,Vermilion},
            {at(.082f,.04f),.087f,.06f,Vermilion}
        },16);
        for(float side:{-1.f,1.f}){
            V ear=at(.003f,.004f,side*.109f);
            m.pipe(ear-x*side*.018f,ear+x*side*.014f,.047f,.043f,Rubber,12);
            m.pipe(ear+x*side*.0145f,ear+x*side*.018f,.032f,.03f,Steel,12);
            m.pipe(ear+x*side*.0184f,ear+x*side*.021f,.024f,.022f,Deep,12);
            m.bar(at(.035f,.143f,.009f*side),at(.036f,.126f,.064f*side),.007f,.004f,Ice,1,f);
        }
    }
    void draw(const Posture& body){
        V hip=body.pelvis,high=body.chest;
        V y=norm(high-hip,body.y),x=norm(body.shoulders+body.waist,body.x);
        V f=norm(cross(y,x),body.f);
        V chest=high-hip;
        auto cut=[&](float t,float d=0.f){return hip+chest*t+f*d;};
        loft(x,{
            {cut(-.212f,-.014f),.132f,.103f,Carbon},
            {cut(-.084f,-.011f),.181f,.127f,Cloth},
            {cut(.037f,-.012f),.176f,.132f,Rubber},
            {cut(.098f,-.012f),.175f,.129f,Deep},
            {cut(.133f,-.008f),.188f,.136f,Cloth},
            {cut(.214f,-.009f),.182f,.132f,Cloth},
            {cut(.27f,-.007f),.191f,.129f,Uniform},
            {cut(.347f,-.005f),.175f,.123f,Uniform},
            {cut(.469f,-.006f),.169f,.116f,Cloth},
            {cut(.691f,.001f),.181f,.127f,Uniform},
            {cut(.82f,.002f),.199f,.131f,Uniform},
            {cut(.895f),.196f,.125f,Vermilion},
            {cut(.963f,-.009f),.183f,.116f,Cloth},
            {cut(1.041f,-.023f),.127f,.094f,Carbon},
            {cut(1.077f,-.031f),.077f,.068f,Rubber}
        },16);
        // Canvas dispatch pouch pulled high between the shoulders. Its
        // outside flap repeats the three slashes on the shin and glove.
        V bag=cut(.543f,-.127f);
        Basis back{-x,y,f};
        m.casing(bag,{.324f,.374f,.133f},.039f,Carbon,back);
        m.casing(bag-f*.054f,{.29f,.329f,.082f},.024f,Slate,back);
        V cover=bag+y*.076f-f*.093f;
        m.casing(cover,{.302f,.141f,.031f},.013f,Vermilion,back);
        for(int i=0;i<3;i++){
            V start=cover-f*.018f+x*(.032f*i-.049f)-y*.036f;
            m.bar(start,start+x*.031f+y*.071f,.019f,.003f,China,1,-f);
        }
        for(float side:{-1.f,1.f}){
            V edge=x*side;
            V strap=cut(.89f,.095f)+edge*.118f;
            V top=cut(1.061f,-.023f)+edge*.119f;
            V hook=cut(.652f,.115f)+edge*.083f;
            m.bar(top,cover+edge*.099f,.044f,.024f,Carbon,1,-f);
            m.bar(top,strap,.048f,.023f,Carbon,1,y+f);
            m.bar(strap,hook,.042f,.021f,Rubber,1,f);
            m.bar(hook,cut(.341f,.068f)+edge*.151f,.036f,.019f,Deep,1,f);
            V buckle=lerp(hook,strap,.325f)+f*.011f;
            m.casing(buckle,{.057f,.051f,.013f},.005f,Steel,back);
            m.box(buckle+f*.007f,{.037f,.019f,.004f},Carbon,back);
            V tape=bag+edge*.116f-f*.093f;
            m.bar(tape,tape-y*.133f,.023f,.009f,Rubber,1,-f);
            m.bar(tape-y*.013f,tape-y*.046f,.031f,.014f,Chalk,1,-f);
        }
        V belt=cut(.066f,.124f);
        m.casing(belt,{.066f,.038f,.013f},.006f,Steel,{x,y,-f});
        m.box(belt+f*.008f,{.046f,.019f,.006f},Black,{x,y,-f});
        m.bar(cut(.145f,.131f),cut(.483f,.112f),.011f,.005f,Deep,1,f);
        m.bar(cut(.493f,.112f),cut(.896f,.136f),.011f,.005f,Deep,1,f);
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            auto& leg=body.legs[i];
            trouser(leg.root,leg.joint,leg.end,body.waist,side);
            shoes(leg.end,leg.along,leg.normal,side);
            auto& arm=body.arms[i];
            sleeve(arm.root,arm.joint,arm.end,body.shoulders,side);
            hand(arm.end,arm.along,arm.normal,side,arm.open);
        }
    }
};
} // namespace gs
