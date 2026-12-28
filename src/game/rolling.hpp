#pragma once
#include "anatomy.hpp"
#include "locomotion.hpp"

namespace gs {

// Shoulder roll after a drop. Use one support frame from first
// toe contact through to the step out. The two sides exchange
// jobs if the other leg led the approach.
struct RollMotion : Anatomy {
    V origin,n,f,right,mark,along;
    float t,side,weight,carry,brake,drive,heel,extension;
    static constexpr float rad=pi/180.f;
    explicit RollMotion(const Runner& r){
        bool down=r.roll>0;
        t=down?r.rollAge():-std::max(.0f,r.leap.remaining);
        weight=down?lerp(r.landingRoll.entry,1.f,ease(0,.121f,t))*ease(Runner::rollTime,1.211f,t):
                  r.landingRoll.prepare*(r.grounded?ease(.065f,.161f,r.strike):
                        r.leap.active?ease(-.29f,-.054f,t):0.f);
        side=r.kickOff;
        n=down?r.floorN:r.up;
        f=norm(reject(r.v,n),r.torso);
        right=cross(f,n)*side;
        along=down?norm(reject(r.landingRoll.direction,n),f):f;
        mark=r.landingRoll.mark;
        carry=down?r.landingRoll.load():Runner::Roll::approachLoad(r.speed());
        heel=r.landingRoll.heel();
        extension=down?r.landingRoll.rise():0;
        brake=down?r.landingRoll.stop(t):0.f;
        drive=down?r.landingRoll.push(t):0.f;
        origin=r.p+(r.up-n)*radius+f*(.114f-(down?Runner::Roll::distance(t):0.f));
    }
    V point(V u)const{return origin+f*u.x+n*u.y+right*u.z;}
    V axis(float angle)const{return f*cosf(angle*rad)+n*sinf(angle*rad);}
    struct Frame {
        float t;
        V hip;     // Position relative to the first two toes.
        V turn;    // Pitch, inclination toward the free side, axial turn.
        V bend;    // Trunk length, pelvic tilt, tuck.
    };
    static constexpr Frame path[]={
        {-.32f,{-.14f,.885f,0},{12,-1,0},{.506f,4,0}},
        {-.16f,{-.13f,.921f,0},{16,-3,2},{.509f,6,0}},
        {-.053f,{-.12f,.966f,0},{24,-3,4},{.506f,9,0}},
        {0,{-.105f,.947f,0},{30,-2,4},{.501f,11,0}},
        {.067f,{-.112f,.774f,0},{49,0,4},{.487f,16,0}},
        {.15f,{-.061f,.668f,.013f},{68,0,5},{.488f,17,.02f}},
        {.23f,{.078f,.65f,.028f},{90,-2,7},{.487f,19,.15f}},
        {.318f,{.354f,.703f,.077f},{118,-11,15},{.493f,18,.73f}},
        {.407f,{.756f,.691f,.112f},{147,-19,20},{.497f,22,1}},
        {.484f,{1.029f,.631f,.112f},{171,-23,22},{.466f,24,1}},
        {.55f,{1.231f,.528f,.074f},{201,-20,19},{.421f,27,1}},
        {.651f,{1.507f,.305f,.017f},{249,-11,10},{.384f,31,1}},
        {.779f,{1.776f,.167f,-.021f},{301,-2,3},{.412f,29,.89f}},
        {.889f,{1.938f,.183f,-.028f},{347,4,2},{.435f,27,.62f}},
        {.983f,{2.081f,.246f,-.007f},{375,3,8},{.448f,18,.351f}},
        {1.10f,{2.249f,.352f,.028f},{392,1,13},{.461f,13,.126f}},
        {1.249f,{2.465f,.589f,.021f},{393,0,10},{.472f,13,.05f}},
        {1.368f,{2.657f,.781f,-.016f},{381,2,4},{.492f,6,0}},
        {1.465f,{2.849f,.902f,-.024f},{369,2,-1},{.505f,2,0}}
    };
    template<class P> void apply(P& p)const{
        if(weight<=0)return;
        V hip=MotionKey::read(path,t,&Frame::hip);
        // On a slower exit, get the weight above the ball of the
        // back foot and stay flexed there before taking a stride.
        float stand=ease(1.019f,1.179f,t)*ease(1.395f,1.241f,t);
        hip.y+=.331f*extension*stand;
        V angle=MotionKey::read(path,t,&Frame::turn);
        V bend=MotionKey::read(path,t,&Frame::bend);
        V top=axis(90-angle.x),face=axis(-angle.x);
        V up=top*cosf(angle.y*rad)+right*sinf(angle.y*rad);
        V across=right*cosf(angle.y*rad)-top*sinf(angle.y*rad);
        V clavicle=across*cosf(angle.z*rad)+face*sinf(angle.z*rad);
        V waist=norm(right+face*(.118f-.196f*ease(.174f,.641f,t))+top*(.097f*ease(.226f,.592f,t)));
        float height=bend.x;
        V rib=point(hip)+up*height;
        // Give the outside deltoid room before passing over the bag.
        float floor=.111f+.198f*fabsf(dot(clavicle,n));
        floor+=.034f*ease(.374f,.525f,t)*ease(.721f,.574f,t);
        float over=floor-dot(rib-origin,n);
        rib+=n*(.5f*(over+sqrtf(over*over+.0009f)));
        float overArm=ease(.288f,.467f,t)*ease(.599f,.472f,t);
        // The forearm rolls down first. Let the elbow bend under
        // load before transferring the weight to the shoulder.
        float brace=ease(.196f,.33f,t)*ease(.463f,.381f,t);
        V press=point({1.067f,.079f+.126f*brace,.102f});
        // Let the rib cage roll with the weighted shoulder. Only
        // the last few centimetres come from the collarbone.
        V yield=(press-rib-clavicle*.19f)*overArm;
        V share=yield-limit(yield,.043f);
        rib+=share+n*(.024f*brace+.029f*ease(.346f,.457f,t)*ease(.537f,.481f,t));
        p.pelvis=lerp(p.pelvis,point(hip),weight);
        p.chest=lerp(p.chest,rib,weight);
        p.balance=norm(lerp(p.balance,axis(90-angle.x+bend.y),weight),n);
        p.shoulders=norm(lerp(p.shoulders,clavicle*side,weight),p.x);
        p.waist=norm(lerp(p.waist,waist*side,weight),p.x);
        p.carriage=lerp(p.carriage,zero,weight);
        p.tuck=weight*bend.z;
        for(int i=0;i<2;i++){
            float flank=i?1.f:-1.f;
            auto& l=p.legs[i];
            auto& a=p.arms[i];
            l.root=lerp(l.root,p.pelvis+p.waist*(.1f*flank),weight);
            a.root=lerp(a.root,p.chest+p.shoulders*(.19f*flank),weight);
            if(flank==side)a.root+=limit(press-a.root,.065f)*overArm;
            foot(l,flank*side);
            hand(a,flank*side);
        }
    }
    struct Legs {float t;V fold,reach;};
    // Carry the ankle around the outside of the arc. Interpolating
    // between the two ground contacts pulls it through the hips.
    static constexpr Legs swing[]={
        {.262f,{-98,-193,-69},{-83,-195,-65}},
        {.357f,{-124,-181,-86},{-119,-170,-78}},
        {.416f,{-143,-194,-112},{-141,-170,-84}},
        {.482f,{-167,-239,-165},{-164,-206,-129}},
        {.551f,{-186,-286,-215},{-186,-257,-179}},
        {.65f,{-226,-341,-278},{-214,-287,-199}},
        {.734f,{-271,-394,-334},{-275,-319,-238}},
        {.797f,{-301,-424,-359},{-317,-343,-264}},
        {.891f,{-308,-438,-360},{-329,-373,-287}},
        {1.001f,{-319,-449,-372},{-346,-389,-301}},
        {1.141f,{-348,-478,-395},{-367,-417,-327}},
        {1.286f,{-384,-491,-410},{-391,-439,-345}}
    };
    // A late roll can start with the long landing leg already down
    // and the other shoe still tucked. Keep the actual contact instead
    // of sliding the first shoe back to a symmetrical pair.
    struct Catch {
        float ahead=0,out=0,pitch=0,delay=0;
        void plant(const RollMotion& roll,Limb& l,const Limb& last,V velocity,float flank) {
            float sign=flank*roll.side;
            V front=roll.f,n=roll.n;
            V home=roll.toeMark(sign);
            if(roll.t<=0){
                V at=last.end+last.along*.193f-last.normal*sole;
                float high=dot(at-home,n);
                float wait=ease(.114f,.306f,high);
                at+=reject(velocity,n)*ease(.074f,.239f,high);
                float dx=dot(at-home,front),dz=dot(at-home,roll.right);
                ahead=std::clamp(dx,-.097f,.127f)*(1.f-wait);
                out=std::clamp(dz*sign,-.047f,.117f)*sign*(1.f-wait);
                pitch=std::clamp(asinf(std::clamp(dot(last.along,n),-1.f,1.f))/rad,-37.f,0.f);
                delay=.119f*wait;
            }
            float ground=delay>0?ease(0,delay,roll.t):1.f;
            float transfer=ground*ease(.398f,.282f,roll.t);
            if(transfer<=0)return;
            float rock=lerp(pitch,roll.toePitch(sign),ease(0,.097f,roll.t));
            V toe=roll.axis(rock),soleUp=roll.axis(90+rock);
            V anchor=home+front*ahead+roll.right*out;
            l.toward(anchor-toe*.193f+soleUp*sole,toe,soleUp,transfer);
            // Preserve a channel for the outside elbow between
            // the forward knee and the palm carrying the load.
            float fan=sign>0?.237f:.363f;
            V hint=norm(front+roll.right*sign*(.211f+fan*ease(.034f,.212f,roll.t)));
            l.bend(lerp(l.joint-l.root,hint,transfer),thigh,shin);
        }
    };
    V toeMark(float sign)const{
        return point({sign>0?-.028f:.047f,0,sign>0?.159f:-.129f})+f*(.034f*carry-brake);
    }
    float toePitch(float sign)const{
        return -(sign>0?44:38)*ease(.081f,-.032f,t)-(sign>0?76:69)*ease(.072f,.359f,t);
    }
    void foot(Limb& l,float sign)const{
        bool fold=sign>0;
        V out=right*sign;
        // The forefeet roll over fixed toes as the trunk travels
        // past. On a fast approach they reach out before the catch.
        V base=toeMark(sign);
        float rock=toePitch(sign);
        V toe=axis(rock);
        V up=axis(90+rock);
        V anchor=base-toe*.193f+up*sole;
        V pole=norm(f+out*(.211f+.237f*ease(.034f,.212f,t)));
        V angle=MotionKey::read(swing,t,fold?&Legs::fold:&Legs::reach);
        V thighDir=norm(axis(angle.x)+out*(.105f+.072f*ease(.555f,.892f,t)+
                   (fold?0.f:.126f*ease(.48f,.622f,t)*ease(.831f,.669f,t))));
        V free=l.root+thighDir*thigh+norm(axis(angle.y)-out*.048f)*shin;
        float start=t+.014f*carry+.014f;
        float release=fold?ease(.306f,.422f,start):ease(.34f,.449f,start);
        V goal=lerp(anchor,free,release);
        toe=norm(lerp(toe,axis(angle.z),release),toe);
        up=norm(lerp(up,axis(90+angle.z),release),up);
        pole=norm(lerp(pole,thighDir,release),pole);
        float plant=fold?ease(.716f,.797f,t):ease(.96f,1.156f,t);
        float slow=extension/Runner::Roll::walkRise;
        if(plant>0){
            float pitch=fold?-(58.f+31.f*extension)*ease(.993f,1.257f,t):15.f*ease(1.314f,1.117f,t);
            V front=along*cosf(rad*pitch)+n*sinf(rad*pitch);
            V rise=n*cosf(rad*pitch)-along*sinf(rad*pitch);
            float pivot=fold?.193f:-.058f;
            V pad=mark+along*(fold?2.473f:heel)+cross(along,n)*(side*(fold?.124f:-.116f));
            V foot=pad-front*pivot+rise*sole;
            if(fold){
                // Peel the toe up first, then bring the heel through
                // under the thigh without dragging it along the floor.
                float roll=ease(1.203f,1.456f,t);
                float lift=ease(1.208f,1.329f,t);
                float swing=ease(1.224f,1.447f,t);
                foot+=n*lerp(.191f*roll,.085f*lift,slow)+
                      f*lerp((.262f+drive)*roll,.644f*swing,slow);
            }
            goal=lerp(goal,foot,plant);
            toe=norm(lerp(toe,front,plant),front);
            up=norm(lerp(up,rise,plant),rise);
            V shinPole=norm(f+n*(fold?.877f:.686f)+out*(fold?.229f:.396f));
            pole=norm(lerp(pole,shinPole,plant));
        }
        V old=l.joint-l.root;
        // The heel is down before the stance clock takes over.
        // Hold it while the back toe finishes its push instead of
        // sliding both shoes toward the advancing hip.
        float releaseAt=fold?1.355f:1.333f;
        float load=std::max(weight,slow*plant*ease(1.439f,releaseAt,t));
        l.toward(goal,toe,up,load);
        if(fold&&t>.823f&&t<1.371f){
            V d=l.end-l.root;
            float delta=thigh*.523f-len(d);
            l.root-=norm(d,-n)*(.5f*(delta+sqrtf(delta*delta+.000081f)));
        }
        l.bend(lerp(old,pole,load),thigh,shin);
    }
    struct Hands {float t;V inside,free;};
    static constexpr Hands catchAt[]={
        {.106f,{.572f,.496f,.131f},{.556f,.514f,-.145f}},
        {.17f,{.754f,.293f,.151f},{.764f,.296f,-.228f}},
        {.213f,{.816f,.091f,.108f},{.846f,.121f,-.274f}},
        {.24f,{.824f,.043f,.079f},{.861f,.06f,-.279f}},
        {.264f,{.814f,.041f,.048f},{.861f,.041f,-.279f}},
        {.304f,{.777f,.041f,-.029f},{.861f,.041f,-.279f}},
        {.348f,{.732f,.043f,-.047f},{.836f,.067f,-.37f}},
        {.41f,{.716f,.05f,-.016f},{.756f,.164f,-.508f}},
        {.506f,{.729f,.059f,.046f},{.783f,.273f,-.526f}},
        {.564f,{.751f,.091f,.114f},{.865f,.402f,-.561f}},
        {.631f,{.811f,.268f,.31f},{1.018f,.494f,-.619f}},
        {.703f,{1.151f,.55f,.443f},{1.536f,.598f,-.522f}},
        {.779f,{1.675f,.761f,.311f},{1.934f,.658f,-.307f}},
        {.877f,{2.286f,.811f,.227f},{2.367f,.631f,-.216f}},
        {.992f,{2.692f,.776f,.197f},{2.776f,.567f,-.218f}},
        {1.112f,{2.89f,.657f,.194f},{2.868f,.475f,-.241f}},
        {1.238f,{2.918f,.58f,.203f},{2.879f,.485f,-.249f}},
        {1.395f,{2.914f,.731f,.235f},{2.781f,.648f,-.291f}}
    };
    static float brace(float t){return ease(.173f,.247f,t)*ease(.358f,.301f,t);}
    void hand(Limb& a,float sign)const{
        V out=right*sign;
        bool inside=sign>0;
        V target=point(MotionKey::read(catchAt,t,inside?&Hands::inside:&Hands::free));
        if(!inside){
            // Lower the clavicle toward the bracing hand until the
            // other shoulder takes over. The palm stays on one spot.
            float catchLoad=brace(t);
            V pad=point({.864f,palm,-.316f});
            target=lerp(target,pad,catchLoad);
            a.root+=(f*.018f-n*.032f)*(weight*catchLoad);
        }
        V high=a.root-f*.102f-n*.311f+out*.125f;
        high+=(f*.279f-n*.051f)*ease(-.165f,.078f,t);
        V reach=lerp(high,target,ease(-.014f,.124f,t));
        V old=a.joint-a.root;
        float hook=ease(.193f,.363f,t)*ease(.677f,.503f,t);
        V elbow=point(inside?V{.785f,.035f,.258f}:V{.79f,.181f,-.614f});
        V hint=lerp(-f+out*.67f,elbow-a.root,hook);
        hint=lerp(hint,out*.561f-n-f*.19f,ease(.466f,.741f,t));
        float open=ease(.751f,.94f,t)*ease(1.424f,1.173f,t);
        reach+=out*((inside?.066f:.081f)*open);
        if(inside){
            // The counterbalance sweeps back alongside the knee
            // on the way up, in opposition to the swinging leg.
            float tuck=extension/Runner::Roll::walkRise*ease(.887f,1.173f,t);
            reach+=(n*.035f+f*.049f)*open;
            reach+=(-f*.133f+n*.034f+out*.046f)*tuck;
            hint-=f*(.238f*tuck);
        }else reach+=out*(.063f*(ease(-.16f,.017f,t)*ease(.196f,.062f,t)+ease(1.137f,1.293f,t)));
        float release=ease(1.184f,1.286f,t)*ease(1.435f,1.341f,t);
        reach+=out*(.046f*release);
        hint+=out*(.518f*open+.13f*release);
        if(inside)hint+=(out*.921f+n*.697f-f*.294f)*ease(.799f,1.044f,t)*ease(1.351f,1.218f,t);
        a.end=lerp(a.end,reach,weight);
        a.bend(lerp(old,hint,weight),humerus,forearm);
        float load=palmLoad(t,inside);
        V front=norm(f-out*(.358f+(inside?1.923f*hook:.119f)));
        V fore=norm(a.end-a.joint,-n);
        V thumb=lerp(out,n,.451f+.369f*ease(-.062f,.124f,t));
        V tangent=norm(reject(fore,n),front);
        front=norm(lerp(front,tangent,.986f*hook),front);
        V fingers=lerp(fore,front,load);
        a.aim(lerp(a.along,fingers,weight),lerp(a.normal,lerp(thumb,n,load),weight));
        float grasp=inside?ease(.966f,1.111f,t)*ease(1.439f,1.336f,t):0.f;
        a.open=lerp(a.open,.692f+.297f*load-.467f*grasp,weight);
    }
    static float support(const Runner& r,int foot){
        if(r.roll<=0)return 0;
        float t=r.rollAge();
        bool fold=foot==(r.kickOff>0);
        float catchLoad=lerp(r.landingRoll.entry,1.f,ease(0,.124f,t))*ease(.347f,.267f,t);
        float rise=fold?ease(.72f,.8f,t)*ease(1.261f,1.192f,t):
                        ease(.97f,1.15f,t)*ease(1.376f,1.213f,t);
        float slow=r.landingRoll.rise()/Runner::Roll::walkRise;
        rise=std::max(rise,slow*ease(1.064f,1.189f,t)*ease(1.374f,fold?1.267f:1.333f,t));
        return catchLoad+rise;
    }
    static float palmLoad(float t,bool inside){
        return ease(.106f,.234f,t)*(inside?ease(.61f,.451f,t):ease(.439f,.313f,t));
    }
};

} // namespace gs
