#pragma once
#include "runner.hpp"

namespace gs {

// A physical rig shared by the first-person mesh, its shadow and the
// inspection camera. The camera has its own damped path through a catch.
struct Posture {
    struct Limb {
        V root{},joint{},end{},along{},normal{};
        float open=1;
        void aim(V direction,V back){
            along=norm(direction,along);
            normal=norm(reject(back,along),Basis::along(along).y);
        }
        void toward(V p,V direction,V back,float weight){
            end=lerp(end,p,weight);
            aim(lerp(along,direction,weight),lerp(normal,back,weight));
        }
        void bend(V pole,float upper,float lower){
            // Keep the hinge off the singularity at full extension.
            V d=end-root;
            float span=std::clamp(len(d),fabsf(upper-lower)+.062f,upper+lower-.003f);
            end=root+norm(d,-Y)*span;
            joint=hinge(root,end,pole,upper,lower);
        }
    };
    std::array<Limb,2> arms{},legs{};
    V pelvis{},chest{},waist{},shoulders{},f{},x{},y{};
    static constexpr float thigh=.459f,shin=.452f,humerus=.326f,forearm=.309f;
    static constexpr float sole=.094f,palm=.029f;

    // Normalised time runs from one strike to the next with *the same*
    // foot. After toe-off the heel folds under the thigh before the knee
    // opens. Hermite tangents match the ground speed on both contacts.
    struct Sweep {float t,d,h,pitch,dx,dy,da;};
    static V recovery(float phase,float reach,float back,float length,float stance){
        float u=sat((phase-stance)/(1.f-stance)),slope=-length*(1.f-stance);
        Sweep path[]={
            {0,back,.058f,-.43f,slope,2.5f,-9.4f},
            {.11f,back-.248f,.358f,-1.24f,.11f,3.51f,-5.1f},
            {.254f,-.568f,.593f,-1.43f,2.5f,1.21f,.13f},
            {.383f,-.214f,.622f,-1.05f,2.96f,-.54f,5.25f},
            {.563f,.224f,.476f,-.361f,2.06f,-1.54f,3.29f},
            {.743f,reach+.239f,.236f,.054f,.617f,-1.61f,1.36f},
            {.852f,reach+.256f,.095f,.081f,-.65f,-1.09f,-.84f},
            {1,reach,0,0,slope,0,0}
        };
        for(int i=1;i<int(std::size(path));i++)if(u<=path[i].t){
            auto a=path[i-1],b=path[i];
            float step=b.t-a.t,t=(u-a.t)/step;
            V v{a.d,a.h,a.pitch},w{b.d,b.h,b.pitch};
            V entry{a.dx,a.dy,a.da},exit{b.dx,b.dy,b.da};
            return lerp(v,w,smooth(t))+(entry*(1.f-t)-exit*t)*(t*(1.f-t)*step);
        }
        return {reach,0,0};
    }
    void step(const Runner& r,Scene scene,const Footfall& path,int i,float side,float run,float duck){
        Limb& l=legs[i];
        float t=r.footPhase(side),stride=r.strideLength();
        float pressure=ease(path.stance*.61f,path.stance,t);
        V curve=t<path.stance?V{path.front-t*stride,.058f*pressure,-.43f*pressure}:
            recovery(t,path.front,path.front-stride*path.stance,stride,path.stance);
        float spring=ease(.9f,11.8f,r.speed())*(1.f-.627f*duck);
        float lift=lerp(.235f,1.f,spring)*curve.y;
        float pitch=curve.z*lerp(.41f,1.f,spring);
        V stance=r.p+x*side*(.119f+duck*.058f)+f*(side*.046f-.009f*duck);
        V stepping=path.position(r,(path.front-curve.x)/stride,side);
        V base=lerp(stance,stepping,run);
        V n=y,forward=norm(lerp(f,r.gait,.34f*run)+x*(side*(.106f-.047f*run+.175f*duck)),f);
        if(r.grounded&&!r.slide){
            // Only search for treads close to a touchdown. Traversing the
            // nose of each step must not inject a spike into the free leg.
            float weight=1.f-run*ease(.168f,.312f,t)*ease(.99f,.794f,t);
            auto& lock=r.soles[i];
            bool supporting=lock.surface==Support::Floor&&lock.weight>.001f;
            if(weight>.001f&&(!supporting||lock.weight<.999f)){
                auto hit=Footfall::ground(scene,base,y);
                if(hit){
                    V solePoint=hit.hit->treadAt(hit.point);
                    base+=y*(dot(solePoint-base,y)*weight);
                    V ground=hit.hit->stairs()?hit.hit->localUp:hit.normal;
                    n=norm(lerp(n,ground,weight),y);
                }
            }
            if(supporting){
                base=lerp(base,lock.at,lock.weight);
                n=norm(lerp(n,lock.normal,lock.weight),y);
                forward=norm(lerp(forward,lock.along,lock.weight),f);
            }
        }
        forward=norm(reject(forward,n),f);
        V across=norm(cross(forward,n),x);
        pitch*=run;
        V shoe=rotate(forward,across,pitch),soleN=rotate(n,across,pitch);
        V heel=base+n*sole+y*(lift*run);
        // Push off the rubber under the toes instead of rotating through it.
        if(t<path.stance){
            V pivot=base+forward*.148f;
            heel=pivot-shoe*.148f+soleN*sole;
        }
        // Leave room for the calf even in the tightest part of recovery.
        float d=dot(l.root-heel,y),fold=fabsf(dot(l.root-heel,f));
        float bend=.079f+.167f*ease(.414f,.016f,fold);
        heel-=y*std::max(0.f,bend-d);
        l.end=heel;
        l.aim(shoe,soleN);
    }
    struct Transfer {
        float grip,load,gap,progress,side;
        explicit Transfer(const Runner& r){
            gap=dot(r.reach.hand-r.p,r.reach.dir);
            progress=r.reach.phase();
            grip=r.reachArm;
            load=r.reach.high?grip*ease(.05f,.56f,progress)*ease(1.15f,.67f,progress):
                grip*ease(1.88f,.349f,gap)*ease(-1.19f,-.03f,gap);
            side=r.reach.high?0.f:r.reach.lead;
        }
    };
    void spine(const Runner& r,const Footfall& path,const Transfer& a,float run,float air,float crouch,float clock){
        const float idle=ease(.41f,1.5f,-r.pitch),breath=.005f*sinf(2.26f*clock);
        const float pump=cosf(r.stride+.28f)*run,side=sinf(r.stride)*run;
        const float slope=path.rise*run;
        const float bank=std::clamp(r.turnLean*.58f,-.18f,.18f);
        float h=.971f-.404f*crouch-.191f*r.skid-.103f*r.landing
            +run*(-.069f-.039f*cosf(2.f*r.stride-.91f))-.038f*air;
        pelvis=r.p+y*h-f*(.042f+.105f*idle+.091f*run+.132f*crouch)+x*(.017f*side);
        V spine=y+f*(.292f*run+.274f*slope+.485f*crouch-.84f*r.skid-.048f*idle+.14f*air)+x*bank;
        spine+=r.wallN*(.43f*fabsf(r.lean));
        pelvis+=r.wallN*(.091f*fabsf(r.lean));
        if(r.ascent>.002f){
            pelvis+=r.scramble.out*(.1f*r.ascent);
            spine-=r.scramble.out*(.46f*r.ascent);
        }
        float twist=-.229f*pump+.218f*r.twist+.124f*r.lean;
        if(a.grip>.001f){
            // The trailing hip and the free knee go round the supporting
            // arm. Keep the shoulder less than one arm above the coping.
            V leave=r.reach.dir;
            float k=a.load;
            V anchor=r.reach.hand;
            float rise=dot(anchor-pelvis,y);
            if(r.reach.high){
                float over=ease(.28f,.82f,a.progress);
                V seat=r.p-leave*(.195f+.119f*over);
                seat+=y*std::clamp(.025f+.513f*over+dot(anchor-seat,y),.394f,.853f);
                float pull=a.grip*ease(.01f,.36f,a.progress)*ease(1.13f,.614f,a.progress);
                pelvis=lerp(pelvis,seat,pull);
                spine=lerp(spine,leave*(.51f+.591f*over)+y*.69f,pull);
            }else{
                V seat=pelvis+y*(rise+.388f)-x*(.288f*a.side)+leave*.026f;
                pelvis=lerp(pelvis,seat,k);
                spine=lerp(spine,x*(.525f*a.side)+leave*.658f+y*.593f,k);
                twist-=a.side*.223f*k;
            }
        }
        if(r.swing>.01f){
            V to=r.grip.pivot-pelvis;
            if(r.grip.overhead){
                float k=r.swing;
                V radial=norm(r.grip.along*sinf(r.grip.angle)-y*cosf(r.grip.angle),-y);
                V seat=r.grip.pivot+radial*1.085f;
                if(!r.grip.active)seat=pelvis+limit(seat-pelvis,.175f);
                pelvis=lerp(pelvis,seat,k);
                spine=lerp(spine,-radial,k);
            }else spine=lerp(spine,y+norm(to,y)*.65f,r.swing);
        }
        spine=norm(spine,y);
        chest=pelvis+spine*(.488f+breath-.03f*crouch);
        waist=norm(reject(rotate(x,y,.125f*pump),spine),x);
        shoulders=norm(reject(rotate(x,y,twist),spine),x);
        // The hips fold under the torso during a pull-up. Keep clearance for
        // the jaw and the lower rim of the visor, even under a low soffit.
        float high=std::min(r.eye+std::min(0.f,r.recoil+r.bob),r.clearance-.082f)-.231f;
        float excess=std::max(0.f,dot(chest-r.p,y)-high);
        chest-=y*excess;pelvis-=y*excess;
        V collar=chest+spine*.051f;
        // Set the collar behind the near plane as the player looks down.
        V eye=r.p+y*r.eye+r.forward*((.168f+.114f*r.vaultPose)*idle);
        float back=dot(collar-eye,r.forward);
        if(idle>.01f&&back>-.204f){
            V pull=r.forward*((back+.204f)*idle);
            chest-=pull;pelvis-=pull;
        }
    }
    void leg(const Runner& r,Scene scene,const Footfall& path,const Transfer& a,int i,
             float run,float air,float duck){
        Limb& l=legs[i];
        float side=i?1.f:-1.f,t=r.footPhase(side);
        l.root=pelvis+waist*(side*.095f);
        step(r,scene,path,i,side,run,duck);
        // Keep the ankle target through residual slide, air and vault
        // motion. Only the unloaded leg should follow those poses.
        const V ankle=l.end,shoe=l.along,normal=l.normal;
        V legPole=f+x*side*(.114f+.43f*duck);
        if(air>.001f){
            float rise=ease(-5.f,7.6f,dot(r.v,y));
            float lead=-r.kickOff*side;
            float gather=r.landingSoon;
            float d=lead*(.245f+.101f*rise)+.105f*(1.f-rise);
            float lift=.319f+.156f*rise+lead*.048f;
            d=lerp(d,lead*.185f,gather);
            lift=lerp(lift,lead>0?.106f:.295f,gather);
            V ankle=r.p+y*lift+x*side*.139f+f*d;
            float angle=(-.52f+lead*.365f)*(1.f-gather);
            l.toward(ankle,rotate(f,x,angle),rotate(y,x,angle),air);
        }
        if(a.grip>.001f){
            float ahead=side*r.reach.lead;
            if(r.reach.high){
                float push=ease(.24f,.822f,a.progress);
                V tuck=pelvis+x*side*(.143f+.078f*(1-push))-y*(.593f-.275f*push)
                       +r.reach.dir*(.073f+.165f*ahead+.071f*push);
                V onto=r.reach.hand+r.reach.edge*(side*.157f)+r.reach.normal*.107f+r.reach.dir*.173f;
                float mount=ease(.483f,.79f,a.progress)*(ahead>0?1.f:.39f);
                float limit=dot(r.reach.hand-tuck,r.reach.dir);
                if(dot(tuck-r.reach.hand,y)<.104f&&limit<.32f)tuck-=r.reach.dir*(.32f-limit);
                tuck=lerp(tuck,onto,mount);
                l.toward(tuck,f-y*(.44f*(1-mount)),y,a.grip*ease(1.f,.777f,a.progress));
                legPole+=x*side*(a.grip*.96f);
            }else{
                float spring=(r.reach.spring&&r.held>.036f)?1.f:0.f;
                float tuck=ease(2.23f,.692f,a.gap)*ease(-1.34f,-.16f,a.gap)*a.grip;
                V ankle=pelvis+x*(side*.116f-a.side*.267f)-y*(.133f+.044f*ahead)+f*(.297f*ahead-.047f);
                if(ahead<0&&spring>0){
                    V brace=r.reach.hand+x*side*.197f+y*.099f-r.reach.dir*.059f;
                    ankle=lerp(ankle,brace,ease(1.13f,.29f,a.gap));
                }
                l.toward(ankle,f-y*.29f,y,tuck);
                legPole-=x*(a.side*tuck*1.43f);
            }
        }
        if(r.spring>0&&side!=r.reach.lead){
            float pressure=ease(.207f,.307f,r.spring);
            V pad=r.reach.hand+x*side*.197f+y*.102f-r.reach.dir*.059f;
            l.toward(pad,r.reach.dir,y,pressure);
        }
        if(r.skid>.001f){
            V skid=r.p+y*(.121f+(side>0?.041f:0))+f*(side>0?.547f:.336f)+x*side*.183f;
            l.toward(skid,rotate(f,x,1.04f),rotate(y,x,1.04f),r.skid);
        }
        if(fabsf(r.lean)>.001f){
            V n=r.wallN;
            V high=norm(reject(y,n),y);
            V along=norm(cross(high,n))*sign(dot(cross(high,n),f));
            // Recover behind the hip, drive the knee, then open the lower
            // leg before the next plant. The outside shoe has farther to go.
            float peel=ease(.143f,.47f,t)*ease(1.f,.68f,t);
            float chamber=ease(.22f,.514f,t)*ease(.939f,.615f,t);
            bool inside=r.lean*side>0;
            float forward=.363f-std::min(.996f,t*4.83f)+1.169f*ease(.316f,.833f,t)
                         -.173f*ease(.88f,1.f,t);
            float lift=(inside?.404f:.297f)+.382f*chamber+.071f*ease(.53f,.705f,t)*ease(1,.862f,t);
            V contact=r.p+along*forward+high*lift;
            float clearance=sole+peel*(inside?.284f:.548f);
            contact+=n*(clearance-dot(contact-r.wallPoint,n));
            float w=sat(fabsf(r.lean)*1.32f);
            if(r.grounded)w*=1.f-r.soles[i].weight;
            V toe=norm(along+high*.19f);
            toe=rotate(toe,n,-r.wallSide*.93f*chamber);
            l.toward(contact,toe,lerp(n,high,peel*.67f),w);
            legPole+=n*((.39f+.22f*chamber)*w)+high*(.31f*chamber*w);
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float trail=side*sinf(r.scramble.age*19.51f);
            V toe=l.root-y*(.367f+.195f*trail)+x*side*.103f;
            toe+=out*(.134f+.17f*std::max(-trail,0.f)-dot(toe-r.scramble.contact,out));
            l.toward(toe,y,out,r.ascent);
            legPole+=x*(side*1.82f*r.ascent);
        }
        if(r.swing>.001f){
            V sweep=r.grip.overhead?r.grip.along:f;
            float extend=r.grip.overhead?ease(-.57f,.51f,r.grip.angle):.2f;
            V tuck=l.root+x*side*.085f+sweep*(.67f*extend+.121f*side-.238f)-y*(.448f-.066f*side);
            l.toward(tuck,rotate(f,x,-.38f),rotate(y,x,-.38f),r.swing);
        }
        auto& pad=r.soles[i];
        if(pad.weight>0&&(pad.surface==Support::Wall||pad.surface==Support::Climb)){
            V point=pad.at+pad.normal*sole;
            l.toward(point,pad.along,pad.normal,pad.weight);
        }
        V sagittal=norm(cross(x,l.end-l.root),f);
        float lateral=sat(a.load+r.ascent+fabsf(r.lean));
        V hingePole=norm(lerp(sagittal+x*(side*.084f),legPole,lateral),f);
        if(dot(l.end-l.root,y)>-.14f)
            hingePole+=x*(side*ease(-.14f,.18f,dot(l.end-l.root,y))*.596f);
        if(r.grounded&&pad.surface==Support::Floor&&pad.fixed&&pad.weight>.01f){
            l.toward(ankle,shoe,normal,pad.weight);
            // Follow through to the ground on the landing foot while the
            // free leg is still finishing its flight.
            float load=pad.weight*ease(.061f,.117f,r.strike);
            l.toward(pad.at+pad.normal*sole,pad.along,pad.normal,load);
            // An accelerating stride can reach toe-off before the regular
            // cycle. Roll farther onto the ball until the knee can extend.
            V pivot=pad.at+pad.along*.148f;
            float reach=thigh+shin-.004f;
            if(pad.weight>.999f&&len2(l.end-l.root)>sq(reach)){
                V axis=norm(cross(pad.along,pad.normal),x);
                float lo=0,hi=1.22f;
                for(int k=0;k<8;k++){
                    float angle=(lo+hi)*.5f;
                    V ankle=pivot+rotate(pad.normal*sole-pad.along*.148f,axis,-angle);
                    if(len2(ankle-l.root)>sq(reach))lo=angle;else hi=angle;
                }
                l.aim(rotate(pad.along,axis,-hi),rotate(pad.normal,axis,-hi));
                l.end=pivot+l.normal*sole-l.along*.148f;
            }
        }
        l.bend(hingePole,thigh,shin);
    }
    void arm(const Runner& r,Scene scene,const Transfer& a,int i,float run,float air,float crouch,float clock){
        Limb& l=arms[i];
        float side=i?1.f:-1.f;
        float pump=-cosf(r.stride+.28f)*side,lead=std::max(0.f,pump);
        float breath=.006f*sinf(2.12f*clock+side*.863f);
        l.root=chest+shoulders*(side*.193f)+y*(breath+run*.016f*lead);
        // Lead with the elbow on the backswing. The free wrist follows the
        // forearm with very little flexion during the drive.
        float angle=-.246f+pump*.935f;
        V upper=norm(f*sinf(angle)-y*cosf(angle)+x*side*.137f)*humerus;
        float fold=angle+1.544f+lead*.115f;
        V lower=norm(f*sinf(fold)-y*cosf(fold)-x*side*(.068f+.232f*lead));
        V hang=l.root+f*(.129f+.021f*side+breath)+x*side*(.078f+breath)-y*(.565f-.007f*side);
        l.end=lerp(hang,l.root+upper+lower*forearm,run);
        l.aim(lerp(-y+f*.194f-x*side*.092f,lower-x*side*.063f+f*.107f,run),
              x*side+f*(.112f-.154f*run)+y*(.168f*run));
        l.open=.59f-.147f*run;
        V pole=-f*.91f+x*side*.32f-y*.45f;
        float freeRun=ease(0,.702f,run)*(1-air);
        if(air>.001f){
            float apex=sat(.55f+dot(r.v,y)*.053f);
            float reach=apex*(side==r.kickOff?1.f:.24f);
            V spread=l.root+x*side*(.255f+.072f*(1-reach))+f*(.247f+.23f*reach)
                     +y*(-.232f+.295f*reach-.095f*r.landingSoon);
            l.toward(spread,f-x*side*.41f+y*(.38f*reach-.28f),y+x*side*.34f,air);
            l.open=lerp(l.open,.957f,air);
        }
        if(crouch>.001f){
            V low=l.root+f*(.337f+side*.061f)+x*side*.236f-y*.26f;
            if(side<0)low+=(-y*.223f-f*.24f)*r.skid;
            l.toward(low,f-x*side*.21f-y*.28f,y+x*side*.31f,crouch);
            l.open=lerp(l.open,.73f,crouch);
        }
        // Counterbalance the leg drive with the free arm. The other arm
        // follows the wall and takes weight independently at each push.
        if(r.lean*side<-.001f){
            float w=sat(fabsf(r.lean)*1.27f);
            V n=r.wallN,along=norm(reject(f,n),f);
            float swing=-cosf(r.stride+.72f)*side;
            V balance=l.root+n*(.361f-.078f*swing)+along*(.082f+.38f*swing)
                      -y*(.201f-.166f*swing-.047f*lead);
            l.toward(balance,along*.81f+n*.248f-y*(.681f-.361f*swing),y+n*.35f,w);
            pole=lerp(pole,n*.38f-along*.58f-y*.427f,w);
            l.open=lerp(l.open,.851f,w);
        }
        auto& hand=r.palms[i];
        float press=0;
        if(r.lean*side>.001f){
            float w=sat(fabsf(r.lean)*1.33f);
            V n=r.wallN,along=norm(reject(f,n),f);
            float time=fmodf(r.wallTime,.268f);
            float cycle=ease(.061f,.223f,time);
            float lift=ease(.042f,.113f,time)*ease(.258f,.178f,time);
            V touch=l.root+along*(-.083f+cycle*.448f)-y*(.039f+.148f*lift);
            touch+=n*(.048f+lift*.146f-dot(touch-r.wallPoint,n));
            l.toward(touch,along+y*.45f,n,w);
            l.open=lerp(l.open,1,w);
            pole+=n*(w*.79f);press=w;
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float step=sinf(r.scramble.age*19.51f)*side;
            V touch=l.root+y*(.246f+.19f*step)+x*side*.099f;
            touch+=out*(.056f-dot(touch-r.scramble.contact,out));
            l.toward(touch,y+x*side*.126f,out,r.ascent);
            l.open=lerp(l.open,.98f,r.ascent);
            pole+=x*side*(.617f*r.ascent);
            press=std::max(press,r.ascent);
        }
        if(hand.weight>.001f&&(hand.surface==Support::Climb||hand.surface==Support::Wall)){
            V point=hand.at+hand.normal*palm-hand.along*.061f;
            V d=point-l.root;
            // The collarbone follows a high or receding brace. Keep the
            // palm fixed without lengthening either segment of the arm.
            l.root+=limit(d-limit(d,.607f),.088f)*hand.weight;
            l.toward(point,hand.along,hand.normal,hand.weight);
            l.open=lerp(l.open,1,hand.weight);
            pole=lerp(pole,norm(pole-hand.along*1.84f,pole),hand.weight);
            press=std::max(press,hand.weight);
        }
        if(a.grip>.001f){
            float w=a.grip;
            bool plant=(r.reach.high||side==r.reach.lead)&&hand.surface==Support::Ledge;
            if(plant){
                V at=hand.at+hand.normal*palm-hand.along*.061f;
                float away=r.reach.high?ease(.51f,.914f,a.progress):ease(.075f,-.57f,a.gap);
                V trail=l.root+r.reach.edge*(side*.193f)-r.reach.dir*.337f-y*.369f;
                float pass=away*ease(-1.95f,-.629f,a.gap);
                l.toward(trail,r.reach.dir*.46f-y*.819f,x*side+y*.33f,pass);
                float plantTime=r.reach.high?ease(.0f,.148f,a.progress):ease(2.13f,.611f,a.gap);
                w=ease(.0f,.843f,w)*plantTime*(1.f-away);
                if(r.reach.high){
                    // Reach over the lip before putting weight on it. An
                    // early catch starts with the elbows below the roof.
                    float enter=ease(-.36f,-.173f,dot(l.end-hand.at,hand.along));
                    float lift=dot(l.end-hand.at,hand.normal);
                    l.end+=hand.normal*(std::max(.116f-lift,0.f)*enter);
                    if(enter>0)l.aim(lerp(l.along,hand.along,enter),lerp(l.normal,hand.normal,enter));
                }
                V d=at-l.root;
                l.root+=limit(d-limit(d,.619f),.095f)*w;
                l.toward(at+hand.normal*(away*.096f),hand.along,hand.normal,w);
                l.open=lerp(l.open,1,w);
                pole+=x*side*(.843f*w);
                press=std::max(press,w);
            }else{
                V out=l.root+x*side*.311f+f*(.221f-.49f*a.load)-y*(.061f+.089f*a.load);
                l.toward(out,f-x*side*.273f-y*.65f,y+x*side*.451f,w);
                l.open=lerp(l.open,.848f,w);
            }
        }
        if(r.swing>.001f&&(r.grip.overhead||side==r.grip.hand)){
            float w=r.grip.active?1.f:r.swing;
            V hold=r.grip.pivot;
            if(r.grip.overhead)hold+=r.grip.pole*(side*.218f);
            V reach=norm(hold-l.root,y);
            float extended=r.grip.active?0.f:ease(.664f,1.23f,len(hold-l.root));
            // Wrap around the actual diameter. The hand rolls with the
            // forearm about the bar as the hips pass beneath it.
            V hook,gripFace;
            if(r.grip.overhead){
                float angle=r.grip.angle+.902f;
                hook=rotate(r.grip.along,r.grip.pole,angle);
                gripFace=rotate(y,r.grip.pole,angle);
            }else{
                gripFace=norm(reject(-reach,y),x*-side);
                hook=norm(cross(y,gripFace)*side,f);
            }
            hook=norm(lerp(hook,reach,extended),y);
            V catchAt=hold+gripFace*(r.grip.radius+.027f)-hook*.071f;
            V d=catchAt-l.root;
            l.root+=limit(d-limit(d,.614f),.115f)*w;
            l.toward(catchAt,hook,gripFace,w);
            l.open=lerp(l.open,.081f+.856f*extended,w);
            press=std::max(press,w);
        }
        // A free hand also has to clear the actual wall while skimming a
        // doorway or passing the lip of a roof outside the plant window.
        if(press<.96f&&r.swing<.11f){
            V p=l.end+l.along*.071f;
            V direction=norm(p-l.root,f);
            auto stop=ray(l.root,direction,len(p-l.root)+.062f,scene);
            if(stop){
                float inset=.056f-dot(p-stop.point,stop.normal);
                l.end+=stop.normal*(std::clamp(inset,0.f,.394f)*ease(.986f,.58f,press));
            }
        }
        V direct=l.root+upper;
        float freeSwing=freeRun*(1-crouch)*(1-press)*(1-a.grip);
        V line=norm(l.end-l.root,-y);
        pole=lerp(pole,norm(reject(direct-l.root,line),pole),freeSwing);
        V sidePlane=norm(cross(line,x),-f)+x*side*.316f;
        float slip=ease(.339f,.001f,len(reject(norm(pole),line)));
        pole=lerp(pole,sidePlane,slip);
        l.bend(pole,humerus,forearm);
        // The palm may fold farther when it is carrying weight.
        V axis=norm(l.end-l.joint,-y);
        float allowed=lerp(.62f,1.53f,sat(press));
        float flex=acosf(std::clamp(dot(axis,l.along),-1.f,1.f));
        if(flex>allowed)l.aim(rotate(axis,norm(cross(axis,l.along),x),allowed),l.normal);
    }
    Posture()=default;
    Posture(const Runner& r,Scene scene,float clock){
        y=r.up;
        f=norm(reject(r.torso,y),r.forward);
        x=norm(cross(f,y),r.right());
        float run=r.runTime,air=r.airPose;
        if(r.grounded)air*=1.f-ease(.176f,.106f,r.strike);
        const Transfer a(r);
        float duck=r.compression*(1.f-a.grip)*(1.f-r.swing);
        Footfall path(r);
        spine(r,path,a,run,air,duck,clock);
        for(int i=0;i<2;i++){
            leg(r,scene,path,a,i,run,air,duck);
            arm(r,scene,a,i,run,air,duck,clock);
        }
    }
};

// Work at simulation rate. Shoulder and hip sockets stay attached to the
// trunk. Only unloaded hands, heels and the bend plane have a speed limit.
// This keeps the elbow on one side of a nearly extended arm as its target
// crosses the shoulder. The same solution is sampled at any display rate.
struct PoseTrack {
    using Limb=Posture::Limb;
    Posture last{},now{};
    V previousFoot{};
    bool live=false;
    void rebase(Frame3 m){
        if(!live)return;
        previousFoot=m.point(previousFoot);
        now.chest=m.point(now.chest);now.pelvis=m.point(now.pelvis);
        now.shoulders=m.b*now.shoulders;now.waist=m.b*now.waist;
        now.f=m.b*now.f;now.x=m.b*now.x;now.y=m.b*now.y;
        for(auto* pair:{&now.legs,&now.arms})for(auto& limb:*pair){
            limb.root=m.point(limb.root);limb.joint=m.point(limb.joint);limb.end=m.point(limb.end);
            limb.along=m.b*limb.along;limb.normal=m.b*limb.normal;
        }
    }
    static void settle(Limb& l,const Limb& old,bool leg,float load){
        V before=old.end-old.root,wanted=l.end-l.root;
        V pole=l.joint-l.root;
        V diff=wanted-before;
        float rate=leg?.153f:.138f;
        l.end=l.root+before+lerp(limit(diff,rate),diff,load);
        V line=norm(l.end-l.root,-Y);
        V a=norm(reject(old.joint-old.root,line));
        V b=norm(reject(pole,line));
        if(len2(a)>.9f&&len2(b)>.9f){
            float angle=atan2f(dot(cross(a,b),line),dot(a,b));
            float radius=len(reject(pole,line));
            float turn=std::min(.71f,.103f/std::max(.09f,radius));
            pole=rotate(a,line,std::clamp(angle,-turn,turn));
        }
        if(leg)l.bend(pole,Posture::thigh,Posture::shin);
        else l.bend(pole,Posture::humerus,Posture::forearm);
        float angle=std::max(len(l.along-old.along),len(l.normal-old.normal));
        if(angle>.381f){
            float w=lerp(.381f/angle,1.f,load);
            l.aim(lerp(old.along,l.along,w),lerp(old.normal,l.normal,w));
        }
        if(!leg&&load<.99f){
            V axis=norm(l.end-l.joint,-Y);
            if(dot(axis,l.along)<.001f)l.aim(norm(reject(l.along,axis),l.normal),l.normal);
        }
    }
    // The elbow runs on the circle where the two arm bones meet.
    // Select the nearest point on that circle which clears the wall,
    // keeping a planted hand in place through the first contact.
    static void sleeve(Limb& arm,V point,V n){
        float handGap=dot(arm.end+arm.along*.061f-point,n);
        if(handGap<Posture::palm){
            arm.end+=n*(Posture::palm-handGap);
            arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
        }
        constexpr float cuff=.069f;
        if(dot(arm.joint-point,n)>=cuff)return;
        V axis=norm(arm.end-arm.root);
        V center=arm.root+axis*dot(arm.joint-arm.root,axis);
        V span=reject(n,axis);
        float d=len(span);
        if(d<.0001f)return;
        V out=span/d,across=cross(axis,out);
        float rad=len(arm.joint-center);
        float lift=std::clamp((cuff-dot(center-point,n))/d,-rad,rad);
        float sideways=sqrtf(std::max(0.f,rad*rad-lift*lift));
        if(dot(arm.joint-center,across)<0)sideways=-sideways;
        arm.joint=center+out*lift+across*sideways;
    }
    void advance(const Runner& r,Scene scene,float time){
        last=now;
        now=Posture(r,scene,time);
        if(!live||len2(previousFoot-r.p)>sq(1.08f)||dot(last.y,r.up)<.81f){
            last=now;
            live=true;
        }else{
            for(int i=0;i<2;i++){
                auto& pad=r.palms[i];
                float grip=pad.fixed?pad.weight:0.f;
                if(pad.surface==Support::Ledge)grip*=ease(.13f,.31f,r.reach.phase())*ease(.85f,.68f,r.reach.phase());
                if(r.grip.active)grip=1;
                auto& foot=r.soles[i];
                settle(now.arms[i],last.arms[i],false,grip);
                settle(now.legs[i],last.legs[i],true,foot.fixed?foot.weight:0.f);
            }
        }
        if(r.wall)for(auto& arm:now.arms)sleeve(arm,r.wallPoint,r.wallN);
        previousFoot=r.p;
    }
    Posture sample(float t)const{
        Posture out=now;
        auto axis=[&](V a,V b){return norm(lerp(a,b,t),b);};
        out.pelvis=lerp(last.pelvis,now.pelvis,t);
        out.chest=lerp(last.chest,now.chest,t);
        out.f=axis(last.f,now.f);out.x=axis(last.x,now.x);out.y=axis(last.y,now.y);
        out.waist=axis(last.waist,now.waist);out.shoulders=axis(last.shoulders,now.shoulders);
        auto blend=[&](Limb& l,const Limb& old){
            l.root=lerp(old.root,l.root,t);l.end=lerp(old.end,l.end,t);
            l.joint=lerp(old.joint,l.joint,t);
            l.aim(axis(old.along,l.along),axis(old.normal,l.normal));
            l.open=lerp(old.open,l.open,t);
        };
        for(int i=0;i<2;i++){
            blend(out.arms[i],last.arms[i]);
            blend(out.legs[i],last.legs[i]);
        }
        return out;
    }
};

} // namespace gs
