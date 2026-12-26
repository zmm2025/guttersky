#pragma once
#include "render.hpp"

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
            {a(-.066f),.08f,.085f,Uniform},
            {a(.12f),.09f,.094f,Uniform},
            {a(.31f),.081f,.086f,Cloth},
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
        m.bar(at(.149f,.087f,-.022f),at(.149f,.087f,.022f),.013f,.004f,Vermilion,1,up);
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
        V stripe=outer*.096f;
        m.bar(a(.19f)+stripe,a(.57f)+stripe*.935f,.026f,.006f,Steel,1,outer);
    }
    void legs(const Runner& r,Scene scene,V hip,V f,V x,V y,float run,float fly,float crouch,float slide){
        V travel=norm(reject(r.gait,y),f);
        float airborne=sat(.51f+dot(r.v,y)*.062f);
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            float t=r.footPhase(side);
            float vault=r.vaultPose;
            V joint=hip+x*side*.097f;
            float cycle=t<.17f?1.f-t/.085f:-1.f- .44f*ease(.17f,.32f,t)+2.45f*ease(.36f,.94f,t);
            float heel=ease(.158f,.426f,t)*ease(.853f,.394f,t);
            float lift=heel*.317f+ease(.41f,.72f,t)*ease(.99f,.712f,t)*.189f;
            float reach=r.plantReach()*cycle;
            V stance=r.p+x*side*(.116f+crouch*.036f)+f*(side*.032f-.038f*crouch);
            V stride=r.p+x*side*.109f+travel*reach;
            V flat=lerp(stance,stride,run);
            V ground=y;
            if(r.grounded&&!r.slide){
                auto floor=ray(flat+y*.42f,-y,.74f,scene);
                if(floor&&dot(floor.normal,y)>.68f){flat=floor.hit->treadAt(floor.point);ground=floor.hit->stairs()?floor.hit->localUp:floor.normal;}
                auto step=r.soles[i];
                if(step.weight>.001f){
                    flat=lerp(flat,step.at,step.weight);
                    ground=norm(lerp(ground,step.normal,step.weight),ground);
                }
            }
            V ankle=flat+ground*.094f+y*(lift*run);
            V foot=norm(lerp(f,travel,.24f*run)+x*(side*(.109f+.17f*crouch)),f);
            float pitch=(-.92f*heel+.21f*ease(.74f,.91f,t)*ease(1.f,.93f,t))*run;
            V legInAir=r.p+y*(.251f+.22f*airborne+side*.078f)+f*(side*.31f+.047f*(1-airborne))+x*side*.157f;
            ankle=lerp(ankle,legInAir,fly);
            pitch=lerp(pitch,-.42f+side*.23f,fly);
            if(vault>.001f){
                float lead=r.reach.lead;
                float landing=ease(.66f,1.f,r.reach.phase());
                float outward=r.reach.high?.031f:.39f;
                V tucked=r.p+x*(side*.116f-lead*outward)+f*(side*lead*.192f+.28f*landing-.084f)
                    +y*(.164f+.054f*side*lead);
                ankle=lerp(ankle,tucked,vault);
                pitch=lerp(pitch,-.25f,vault);
            }
            if(slide>.01f){
                V skidding=r.p+y*(.104f+(side>0?.038f:0))+f*(side>0?.714f:.54f)+x*side*.18f;
                ankle=lerp(ankle,skidding,slide);pitch=lerp(pitch,1.08f,slide);
            }
            if(r.lean*side>0){
                V contact=joint-y*.41f+f*(cycle*.24f);
                contact+=r.wallN*(.095f-dot(contact-r.wallPoint,r.wallN));
                float touch=sat(fabsf(r.lean)*1.28f);
                ankle=lerp(ankle,contact,touch);ground=norm(lerp(ground,r.wallN,touch),y);
                pitch*=1.f-touch;
            }
            if(r.ascent>.01f){
                float press=r.ascent*ease(.15f,.73f,side*cosf(r.scramble.age*17.7f)+.64f);
                V toe=joint-y*(.461f+.137f*side*sinf(r.scramble.age*17.7f));
                toe+=r.scramble.out*(.093f-dot(toe-r.scramble.contact,r.scramble.out));
                ankle=lerp(ankle,toe,press);
                ground=norm(lerp(ground,r.scramble.out,press),y);
                foot=norm(lerp(foot,y,press),f);pitch*=1.f-press;
            }
            if(r.swing>.001f){
                V sweep=r.grip.overhead?r.grip.along:f;
                float extend=r.grip.overhead?ease(-.57f,.51f,r.grip.angle):.2f;
                V tuck=joint+x*side*.119f+sweep*(.31f*extend+.123f*side+.113f)-y*(.401f-.04f*side);
                ankle=lerp(ankle,tuck,r.swing);pitch=lerp(pitch,-.36f,r.swing);
            }
            if(r.spring>0&&side!=r.reach.lead){
                float pressure=ease(.183f,.287f,r.spring);
                ankle=lerp(ankle,r.reach.hand+y*.105f+x*side*.11f,pressure);pitch=lerp(pitch,.136f,pressure);
            }
            V pole=f+x*side*(.152f+.37f*crouch+r.ascent*.79f);
            if(!r.reach.high)pole-=x*(r.reach.lead*vault*1.64f);
            V knee=hinge(joint,ankle,pole,.451f,.443f);
            foot=norm(reject(foot,ground),f);
            V axis=norm(cross(foot,ground),x);
            trouser(joint,knee,ankle,x,side);
            shoes(ankle,rotate(foot,axis,pitch),rotate(ground,axis,pitch),side);
        }
    }
    void draw(const Runner& r,Scene scene,float clock,float motion){
        V f=r.forward,x=r.right(),y=r.up;
        float run=r.runTime,fly=r.airPose,duck=r.compression;
        float slide=(r.slide||r.roll>0)?duck:0.f;
        float look=ease(.41f,1.5f,-r.pitch);
        float sway=sinf(r.stride)*run;
        float breathing=.006f*sinf(2.17f*clock);
        float vault=r.reachArm;
        float tilt=r.vaultPose;
        float hipHeight=.951f-.437f*duck-.174f*slide-.089f*run+.025f*run*cosf(2*r.stride)-.075f*r.landing;
        V hip=r.p+y*hipHeight-f*(.076f+.042f*look+.078f*duck)+x*(sway*.016f);
        V high=r.p+y*(r.eye-.236f+r.recoil*.53f+breathing)-f*(.099f+.099f*look+.059f*slide);
        if(tilt>.001f){
            float side=r.reach.high?0.f:r.reach.lead;
            hip-=x*(side*.198f*tilt)+y*(.117f*tilt);
            high+=x*(side*.024f*tilt)+f*(.121f*tilt)-y*(.156f*tilt);
        }
        if(r.swing>.01f){
            V tug=norm(r.grip.pivot-high,y);
            high+=tug*(.162f*r.swing);
            hip+=r.grip.along*((r.grip.overhead?.127f:-.103f)*r.swing);
        }
        V chest=high-hip;
        // The collar and shoulder yoke sweep behind the eye when the runner
        // looks down. A single jacket shell covers the waist and hip seams.
        auto cut=[&](float t,float d=0.f){return hip+chest*t+f*d;};
        loft(x,{
            {cut(-.202f,-.02f),.136f,.095f,Carbon},
            {cut(-.033f,-.024f),.181f,.124f,Carbon},
            {cut(.046f,-.022f),.175f,.122f,Rubber},
            {cut(.093f,-.021f),.174f,.122f,Deep},
            {cut(.126f,-.018f),.187f,.128f,Cloth},
            {cut(.221f,-.018f),.183f,.123f,Cloth},
            {cut(.319f,-.017f),.179f,.119f,Uniform},
            {cut(.637f,-.033f),.185f,.122f,Uniform},
            {cut(.868f,-.04f),.196f,.128f,Cloth},
            {cut(.991f,-.042f),.183f,.113f,Cloth},
            {cut(1.073f,-.05f),.119f,.09f,Rubber},
            {cut(1.126f,-.069f),.085f,.074f,Carbon}
        },16);
        V belt=cut(.062f,.099f);
        m.casing(belt,{.071f,.039f,.019f},.008f,Steel,{x,y,-f});
        m.box(belt+f*.011f,{.047f,.02f,.006f},Black,{x,y,-f});
        m.bar(cut(.106f,.108f),cut(.429f,.105f),.014f,.006f,Deep,1,f);
        legs(r,scene,hip,f,x,y,run,fly,duck,slide);
        for(float side:{-1.f,1.f}){
            float cycle=r.stride+.34f;
            float pump=-cosf(cycle)*side;
            float lift=std::max(0.f,pump);
            float breath=breathing+.006f*sinf(2.31f*clock+side*.7f);
            V shoulder=high+x*(side*.194f)+f*(pump*run*.043f)+y*(breath+.025f*run*lift);
            // At rest the palm faces the thigh. Let the elbow and fingertips
            // dangle in a slightly asymmetrical, relaxed posture.
            V still=shoulder+f*(.161f+.017f*side+breath)+x*side*(.081f+breath)-y*(.565f-.009f*side);
            // The elbow drives back while the forearm folds towards the
            // ribs. Keep the leading wrist inside the outline of the shoulder.
            V sprint=shoulder+x*side*(.077f-.107f*lift)+f*(.122f+.288f*pump)
                     +y*(-.337f+.238f*lift-.059f*std::max(-pump,0.f));
            V wrist=lerp(still,sprint,run);
            V palm=norm(lerp(-y+f*.273f-x*side*.086f,f*.65f+y*(.077f+.448f*lift)-x*side*.207f,run),-y);
            V back=norm(x*side+y*(.27f*run)+f*(.109f-.29f*run),x*side);
            float open=.59f-.125f*run;
            if(fly>.001f){
                float apex=sat(.55f+dot(r.v,y)*.047f);
                float lead=apex*(side>0?1.f:.54f);
                V air=shoulder+x*side*(.21f+.055f*lead)+f*(.397f+.105f*lead)+y*(-.29f+.14f*lead-.05f*side);
                wrist=lerp(wrist,air,fly);
                palm=norm(lerp(palm,f-x*side*.41f+y*(.38f*lead-.28f),fly),f);
                back=norm(lerp(back,y+x*side*.34f,fly),y);
                open=lerp(open,.95f,fly);
            }
            if(duck>.01f){
                V low=shoulder+f*(.342f+side*.061f)+x*side*.263f-y*.275f;
                if(side<0&&slide>.01f)low+=(-y*.14f-f*.23f)*slide;
                wrist=lerp(wrist,low,duck);
                palm=norm(lerp(palm,f-x*side*.21f-y*.28f,duck),f);
                back=norm(lerp(back,y+x*side*.31f,duck),y);open=lerp(open,.65f,duck);
            }
            if(r.lean*side>.001f){
                float a=sat(fabsf(r.lean)*1.29f);
                V contact=shoulder+f*(.361f-.069f*pump)-y*(.063f+.058f*cosf(cycle));
                contact+=r.wallN*(.031f-dot(contact-r.wallPoint,r.wallN));
                wrist=lerp(wrist,contact,a);
                back=norm(lerp(back,r.wallN,a),r.wallN);
                palm=norm(lerp(palm,norm(reject(f+y*.43f,r.wallN)),a),f);open=lerp(open,1,a);
            }
            if(vault>.01f){
                float t=r.reach.phase();
                bool helping=r.reach.high||side==r.reach.lead;
                float a=vault;
                if(helping){
                    float release=ease(.901f,1.f,t);
                    V grip=r.reach.hand+x*side*.226f+y*(.035f+.167f*release)-r.reach.dir*.054f;
                    float plant=ease(.17f,.67f,t);
                    shoulder+=(f*.037f-y*.126f)*(a*plant);
                    wrist=lerp(wrist,grip,a);
                    back=norm(lerp(back,y,a),y);
                    palm=norm(lerp(palm,r.reach.dir+y*.015f,a),f);
                    open=lerp(open,1,a);
                }else{
                    V balance=shoulder+x*side*.352f+f*.322f-y*.124f;
                    wrist=lerp(wrist,balance,a);
                    palm=norm(lerp(palm,f-x*side*.34f-y*.42f,a),f);
                    open=lerp(open,.78f,a);
                }
            }
            if(r.ascent>.01f){
                V wall=r.scramble.out;
                float step=sinf(r.scramble.age*17.7f)*side;
                V touch=shoulder+y*(.231f+.192f*step)+x*side*.094f;
                touch+=wall*(.04f-dot(touch-r.scramble.contact,wall));
                float a=r.ascent;
                wrist=lerp(wrist,touch,a);
                palm=norm(lerp(palm,y+x*side*.231f,a),y);
                back=norm(lerp(back,wall,a),wall);
                open=lerp(open,.95f,a);
            }
            if(r.swing>.01f&&(r.grip.overhead||side==r.grip.hand)){
                float a=r.swing;
                V hold=r.grip.pivot;
                if(r.grip.overhead)hold+=r.grip.pole*(side*.218f);
                V reach=norm(hold-shoulder,y);
                float extended=r.grip.active?0.f:ease(.758f,1.31f,len(hold-shoulder));
                V hook=r.grip.overhead?norm(reject(r.grip.along,r.grip.pole),f):
                    norm(cross(y,reach)*side,f);
                V gripFace=norm(reject(reach,hook),y);
                hook=norm(lerp(hook,reach,extended),y);
                V catchAt=hold+gripFace*.043f-hook*.08f;
                shoulder+=limit(catchAt-shoulder,.1f)*a;
                wrist=lerp(wrist,catchAt,a);
                palm=norm(lerp(palm,hook,a),f);
                back=norm(lerp(back,gripFace,a),y);
                open=lerp(open,.09f+.83f*extended,a);
            }
            V to=wrist-shoulder;
            wrist=shoulder+limit(to,.621f);
            V pole=-f*(.94f-.385f*run)+x*side*.45f-y*(.58f+.42f*run);
            V elbow=hinge(shoulder,wrist,pole,.323f,.309f);
            // Keep the wrist within a natural range when the free arm
            // swings out to balance a vault. A planted palm can bend farther.
            V axis=norm(wrist-elbow,-y);
            float allowed=(r.swing>.21f||r.ascent>.26f||r.lean*side>.36f||((r.reach.high||side==r.reach.lead)&&vault>.46f))?1.45f:.72f;
            float angle=acosf(std::clamp(dot(axis,palm),-1.f,1.f));
            if(angle>allowed)palm=rotate(axis,norm(cross(axis,palm),x),allowed);
            sleeve(shoulder,elbow,wrist,x,side);
            hand(wrist,palm,back,side,open);
        }
        (void)motion;
    }
};
} // namespace gs
