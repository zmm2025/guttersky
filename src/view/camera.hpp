#pragma once
#include "game/run.hpp"
#include "game/airborne.hpp"
#include "game/sliding.hpp"
#include "game/rolling.hpp"
#define RAYMATH_DISABLE_CPP_OPERATORS
#include "raymath.h"

namespace gs {
struct Lens {
    V p{},dir=-Z,up=Y;
    float fov=74;
    Camera3D camera() const{return {p,p+dir,up,fov,CAMERA_PERSPECTIVE};}
    Matrix vp(int w,int h,float nearClip,float farClip,bool reversed) const{
        auto proj=MatrixPerspective(double(fov*rad),double(w)/h,nearClip,farClip);
        if(reversed){proj.m10=0.f;proj.m14=nearClip;}
        return MatrixMultiply(MatrixLookAt(zero,dir,up),proj);
    }
    V right()const{return norm(cross(dir,up));}
};
inline Runner tween(const Runner& prev,const Runner& next,float f){
    // Keep live mouse aim. Present translation and gait between the two fixed
    // physics states without interpolating a respawn or a change of frame.
    if(len2(prev.p-next.p)>4.f||dot(prev.up,next.up)<.999f)return next;
    Runner r=next;
    r.p=lerp(prev.p,next.p,f);
    r.v=lerp(prev.v,next.v,f);
    r.gait=norm(lerp(prev.gait,next.gait,f),next.gait);
    r.torso=norm(lerp(prev.torso,next.torso,f),next.torso);
    r.seated=lerp(prev.seated,next.seated,f);
    if(next.seat.active&&prev.seat.active){
        r.seat.bank=lerp(prev.seat.bank,next.seat.bank,f);
        r.seat.age=lerp(prev.seat.age,next.seat.age,f);
        r.seat.release=lerp(prev.seat.release,next.seat.release,f);
        r.seat.steer=lerp(prev.seat.steer,next.seat.steer,f);
        r.seat.load=lerp(prev.seat.load,next.seat.load,f);
        r.seat.balance=lerp(prev.seat.balance,next.seat.balance,f);
        r.seat.incline=lerp(prev.seat.incline,next.seat.incline,f);
        r.seat.tangent=norm(lerp(prev.seat.tangent,next.seat.tangent,f),next.seat.tangent);
        r.seat.line+=dot(r.p-next.p,r.seat.axis);
    }
    auto pad=[&](Footprint& p,const Footprint& old){
        if(p.surface==old.surface&&p.carrier==old.carrier&&len2(p.at-old.at)<.18f){
            p.at=lerp(old.at,p.at,f);
            p.normal=norm(lerp(old.normal,p.normal,f),p.normal);
            p.along=norm(lerp(old.along,p.along,f),p.along);
            p.weight=lerp(old.weight,p.weight,f);
        }else p.weight*=f;
    };
    for(int i=0;i<2;i++){
        pad(r.soles[i],prev.soles[i]);
        pad(r.palms[i],prev.palms[i]);
    }
    if(next.reach.duration==prev.reach.duration){
        r.reach.left=lerp(prev.reach.left,next.reach.left,f);
        r.reach.hand=lerp(prev.reach.hand,next.reach.hand,f);
        r.reach.runOut=lerp(prev.reach.runOut,next.reach.runOut,f);
        r.reach.gather=lerp(prev.reach.gather,next.reach.gather,f);
    }
    if(next.wallTime>prev.wallTime)r.wallTime=lerp(prev.wallTime,next.wallTime,f);
    if(next.wallFollow>prev.wallFollow)r.wallFollow=lerp(prev.wallFollow,next.wallFollow,f);
    if(next.scramble.age>prev.scramble.age)r.scramble.age=lerp(prev.scramble.age,next.scramble.age,f);
    if(next.slideTime>prev.slideTime)r.slideTime=lerp(prev.slideTime,next.slideTime,f);
    if((next.grip.overhead&&prev.grip.overhead)||(next.grip.active&&prev.grip.active)){
        r.grip.angle=lerp(prev.grip.angle,next.grip.angle,f);
        r.grip.length=lerp(prev.grip.length,next.grip.length,f);
    }
    if(next.grip.lock>0&&prev.grip.lock>0)r.grip.lock=lerp(prev.grip.lock,next.grip.lock,f);
    auto step=[&](Runner::RunningStep& current,const Runner::RunningStep& before){
        if(current.active&&before.active&&current.age>=before.age&&len2(current.origin-before.origin)<.0001f){
            current.distance=lerp(before.distance,current.distance,f);
            current.age=lerp(before.age,current.age,f);
        }
    };
    step(r.step,prev.step);
    if(r.step.tail>0&&prev.step.tail>0){
        r.step.tail=lerp(prev.step.tail,r.step.tail,f);
        r.step.distance=lerp(prev.step.distance,r.step.distance,f);
    }
    step(r.previousStep,prev.previousStep.active?prev.previousStep:prev.step);
    for(size_t i=0;i<r.wakes.size();i++){
        auto& now=r.wakes[i];
        const auto& past=prev.wakes[i];
        if(now.seed==past.seed&&now.age<=Runner::Wake::life)
            now.age=lerp(past.age,now.age,f);
    }
    r.verticalJump.weight=lerp(prev.verticalJump.weight,next.verticalJump.weight,f);
    if(prev.verticalJump.weight>0&&next.verticalJump.weight>0&&
       fabsf(next.verticalJump.time-prev.verticalJump.time)<.1f){
        r.verticalJump.time=lerp(prev.verticalJump.time,next.verticalJump.time,f);
        r.verticalJump.prior=lerp(prev.verticalJump.prior,next.verticalJump.prior,f);
        r.verticalJump.overlap=lerp(prev.verticalJump.overlap,next.verticalJump.overlap,f);
    }
    r.takeoff.lower=lerp(prev.takeoff.lower,next.takeoff.lower,f);
    r.absorption.head=lerp(prev.absorption.head,next.absorption.head,f);
    if(prev.leap.active&&next.leap.active&&next.jumpAge>=prev.jumpAge){
        r.jumpAge=lerp(prev.jumpAge,next.jumpAge,f);
        r.leap.remaining=lerp(prev.leap.remaining,next.leap.remaining,f);
        if(prev.takeoff.sole.fixed&&next.takeoff.sole.fixed)
            r.takeoff.age=lerp(prev.takeoff.age,next.takeoff.age,f);
    }
    if(prev.roll>0&&next.roll>0)r.roll=lerp(prev.roll,next.roll,f);
    r.landingRoll.prepare=lerp(prev.landingRoll.prepare,next.landingRoll.prepare,f);
    float delta=next.stride-prev.stride;
    if(delta<-pi)delta+=tau;
    if(fabsf(delta)<.56f)r.stride=prev.stride+delta*f;
    for(auto member:{&Runner::eye,&Runner::h,&Runner::bob,&Runner::twist,&Runner::turnLean,
            &Runner::lean,&Runner::recoil,&Runner::landing,&Runner::reachArm,&Runner::compression,
            &Runner::airPose,&Runner::vaultPose,&Runner::fovSpeed,&Runner::runTime,&Runner::swing,&Runner::ascent,&Runner::clearance,
            &Runner::skid,&Runner::slideDepth,&Runner::slideCrouch,&Runner::slideHold,&Runner::brakeLoad,&Runner::seated,&Runner::stepping,&Runner::pushOff,&Runner::landingSoon,&Runner::wallSoon})
        r.*member=lerp(prev.*member,next.*member,f);
    if(len2(prev.up-next.up)>1.e-12f){
        r.up=norm(lerp(prev.up,next.up,f),next.up);
        r.forward=norm(reject(lerp(prev.forward,next.forward,f),r.up),next.forward);
    }
    r.gravity.mix=lerp(prev.gravity.mix,next.gravity.mix,f);
    return r;
}
inline Lens eyes(const Runner& r,float fov,float motion,bool fullRoll=Options{}.fullRoll){
    float sway=cosf(r.stride-.837f)*(.014f*r.runTime+.005f*r.stepping);
    float brace=r.reach.high?r.reachArm*r.reach.lead*ease(.217f,.513f,r.reach.phase())*ease(.912f,.577f,r.reach.phase()):0;
    float support=r.reach.high?0.f:r.vaultPose*.184f;
    if(r.reach.crossing>0){
        float t=r.reach.vaultTime();
        support=.153f*ease(-.237f,.144f,t)*(r.reach.fast()?ease(.513f,.229f,t):ease(.782f,.413f,t));
        support*=r.reach.crossingWeight();
    }
    float bank=(brace*.053f-r.twist*.041f-r.lean*.151f-r.swing*r.grip.hand*.11f+r.compression*.052f+sway*.53f+support*r.reach.lead)*motion;
    V p=r.p+r.up*std::min(r.clearance-.075f,r.eye+(r.bob+r.recoil)*motion)+r.right()*((sway-.016f*brace)*motion-.052f*r.lean);
    p-=r.up*(r.takeoff.lower+.617f*motion*r.absorption.head);
    if(r.step.active||r.step.tail>0){
        auto follow=[&](const Runner::RunningStep& s){
            float lift=s.hipHeight()-.934f-dot(r.p-s.origin,r.up);
            return lift;
        };
        float rise=lerp(r.previousStep.active?follow(r.previousStep):0.f,follow(r.step),r.step.weight());
        p+=r.up*(rise*motion*.74f);
    }
    // Roll the eye forward about the base of the skull as the gaze lowers.
    // Keep it inside the horizontal radius used by the collision capsule.
    float down=ease(.35f,1.38f,-r.pitch);
    p+=r.forward*(.079f+.187f*down+.034f*r.vaultPose+.121f*r.pushOff*(1.f-down));
    // Gait may reverse in a single tick when starting backwards.
    // At rest there is no forward momentum to carry into a landing.
    float carry=ease(.207f,2.93f,r.speed());
    p+=r.gait*((.141f*r.landing+.073f*r.landingSoon-.116f*r.brakeLoad)*(1.f-down)*motion*carry);
    V standing=p;
    if(r.skid>0){
        float drive=r.slideDrive(),sit=r.slideSeat(),load=r.slideLoad();
        V n=r.floorN;
        V along=norm(reject(r.torso,n),r.forward);
        V across=norm(cross(along,n),r.right());
        V spine=rotate(n,across,r.slideTilt());
        V low=r.p+(r.up-n)*radius+n*.298f+spine*.445f;
        low+=along*(.048f+.066f*load+.146f*drive);
        low-=across*(r.slideLead*(.146f+.08f*load+.077f*drive));
        low+=r.forward*(.121f+.186f*down);
        float crouch=std::max(r.slideCrouch,ease(.15f,.862f,r.compression-smooth(r.skid)));
        V high=r.p+r.up*(1.626f-.168f*smooth(r.skid)-.714f*crouch)+r.forward*(.089f+.16f*down);
        float tip=r.slideLean();
        high+=(spine-r.up)*(.435f*tip)-across*(.102f*r.slideLead*tip);
        high-=r.up*(.045f*tip);
        V roll=lerp(high,low,sit);
        roll+=along*(.099f*drive);
        roll-=r.up*(.119f*drive+r.takeoff.lower);
        if(float stop=r.slideStop();stop>0){
            SlideStop rise(r);
            V path=rise.center+rise.shoulder*.632f;
            V at=r.p+(r.up-n)*radius+n*(path.y+.071f);
            at+=along*path.x+across*(path.z*r.slideLead);
            at+=r.forward*(.109f+.18f*down);
            roll=lerp(roll,at,stop);
        }
        p=lerp(p,roll,ease(.0f,.251f,r.skid));
        p-=r.up*std::max(0.f,dot(p-r.p,r.up)-r.clearance+.084f);
        bank+=(sit*(.076f+.055f*load)-drive*.041f)*motion*r.slideLead;
    }
    float vault=0;
    if(r.reach.crossing>0){
        float t=r.reach.vaultTime();
        vault=r.reach.crossingWeight()*ease(-.193f,.239f,t)*(r.reach.fast()?ease(.529f,.277f,t):ease(.704f,.32f,t));
        p+=r.reach.dir*(vault*.216f)+r.right()*(vault*r.reach.lead*.08f);
    }else if(!r.reach.high&&r.reachArm>.001f){
        // The feet tuck over a rail well above the initial floor. The
        // eye travels with the weight on the supporting hand instead.
        float gap=dot(r.reach.hand-r.p,r.reach.dir);
        vault=r.vaultLoad(gap);
        float step=r.spring>0?1.f:(r.reach.spring?ease(.035f,.076f,r.held):0.f);
        float neck=.678f-.205f*vault;
        if(r.spring>0){
            // The foot has already left the lip. Measure from the rising
            // body until the leg straightens, as in the outside pose.
            float above=r.springHips()+neck;
            p+=r.up*((above-dot(p-r.p,r.up))*r.springLoad());
        }else{
            float over=std::min(r.vaultHips(gap)+neck+.061f*step,1.239f+.093f*step);
            V n=r.reach.normal;
            float lower=(dot(p-r.reach.hand,n)-over)/std::max(.7f,dot(n,r.up));
            p-=r.up*(std::clamp(lower,-.072f,.716f)*r.vaultSupport(gap));
        }
        p+=r.right()*(-.066f*r.reach.lead*vault);
        p+=r.reach.dir*((.111f-.082f*down)*vault*ease(.395f,-.287f,gap));
    }
    if(r.grip.overhead&&(r.swing>.001f||r.grip.lock>0)){
        // As the feet come through, the head is still behind the bar.
        auto arc=r.grip.hangPose(r.p,r.up);
        V collar=arc.hips-arc.down*.488f;
        V eye=collar+r.up*.176f+r.forward*(.121f+.137f*down);
        p=lerp(p,eye,r.grip.hang(r.swing));
    }
    p+=r.up*(r.reach.impactRise()*.729f);
    float set=r.reach.high?r.reachArm*ease(.0f,.163f,r.reach.phase()):0.f;
    float press=r.reach.high?ease(.363f,.715f,r.reach.phase()):0.f;
    if(set>0){
        // The brow crosses the sill ahead of the shoulders. Carrying the
        // view back with the hips can put the sleeve inside the lens.
        V out=norm(cross(r.reach.edge,r.up),-r.reach.dir);
        p+=r.reach.transfer(r.p,r.up)-r.p;
        float turn=ease(.967f,.718f,r.reach.phase());
        p+=r.reach.dir*(set*lerp(-.039f,.357f,press)*(1.f-down)*turn);
        p+=out*(.086f*set*ease(.592f,.354f,r.reach.phase()));
        float lead=ease(.294f,.531f,r.reach.phase())*ease(.897f,.756f,r.reach.phase())*set;
        float offset=r.reach.chestGap()-.137f-dot(p-r.reach.lip(),r.reach.out());
        p+=out*(offset*lead*ease(.605f,.164f,down));
        V delta=p-r.reach.lip();
        float keep=ease(.173f,.044f,dot(delta,r.up))*set*turn;
        p+=out*std::max(0.f,.113f-dot(delta,out))*keep;
    }
    p-=r.forward*(r.ascent*.107f*(1.f-down));
    // With the eyes already level with the lip a second upward nod
    // loses both gloves. A high catch still leads with the eyes.
    float tilt=(r.ascent*.329f*(1-set)+set*r.reach.gaze())*
               ease(1.12f,.29f,fabsf(r.pitch));
    if(vault>0){
        float gap=dot(r.reach.hand-r.p,r.reach.dir);
        float glance=ease(.028f,.761f,r.reachArm)*ease(2.354f,.942f,gap)*ease(-.681f,.605f,gap);
        if(r.reach.crossing>0){
            float t=r.reach.vaultTime();
            glance=ease(-.259f,.025f,t)*(r.reach.fast()?ease(.494f,.186f,t):ease(.678f,.247f,t))*r.reach.crossingWeight();
        }
        tilt-=(.108f*vault+.29f*glance)*ease(.894f,.149f,fabsf(r.pitch));
    }
    // Nod about the player's right axis, even at the pitch limits. Projecting
    // gravity into the image flips both axes as a nod passes through vertical.
    V right=r.right();
    float nod=r.brakeLoad*.033f-r.slideDrive()*.068f+r.recoil*.135f-r.landing*.063f-r.pushOff*.066f
              -(r.reach.high?.019f:.063f)*r.vaultPose+tilt+(r.grip.overhead?.119f:0.f)*r.swing;
    if(r.leap.active){
        float t=r.followThrough().age-r.leap.release;
        float push=ease(-r.leap.release,.073f,t);
        float land=ease(-.108f,.104f,r.leap.remaining);
        float shift=push*land*r.kickOff*ease(.54f,4.17f,r.leap.pace);
        float balance=cosf(5.78f*t-.364f);
        bank+=shift*balance*.017f*motion;
        p+=right*(shift*balance*.012f*motion);
        nod+=push*land*(.012f*cosf(5.37f*t)-.007f);
        if(r.takeoff.other.fixed){
            float load=r.takeoff.age/r.takeoff.lift;
            float wind=ease(0,.46f,load)*ease(1.f,.46f,load)*sat(r.takeoff.lift/.21f);
            nod-=wind*.034f;
            p+=(r.forward*.047f-r.up*.046f)*(wind*motion);
        }
    }
    if(r.verticalJump.weight>0){
        VerticalStroke stroke(r);
        // Preserve mouse aim as the rib cage folds. Let the viewpoint
        // follow the height and some of the forward motion of the brow.
        float pitch=stroke.bend.x;
        float dip=stroke.hip.x-.994f;
        float lead=stroke.hip.y+.029f+.416f*sinf(pitch);
        float high=dip+.428f*(cosf(pitch)-1.f);
        float w=stroke.weight;
        float altitude=std::min(r.clearance-.075f,1.626f+high)-r.takeoff.lower;
        V body=norm(reject(r.torso,r.up),r.forward);
        p+=r.up*(w*(altitude-dot(p-r.p,r.up)))+body*(lead*w);
        V sideShift=cross(body,r.up)*((stroke.load.x+.27f*stroke.load.y)*motion);
        p+=sideShift*w;
        const auto& jump=r.verticalJump;
        if(jump.heelStart>0){
            // The shoulders are still over the planted heel when a
            // jump starts. Carry the eye from that position
            // over the same interval as the ribs. Adding the full
            // backswing to the rolling view doubles the forward dip.
            float elapsed=stroke.t+Runner::StandingJump::fromHip;
            float gather=ease(0.f,Runner::StandingJump::transfer,elapsed);
            if(gather<1.f){
                float phase=1.f-jump.heelStart+.042f*(1.f-expf(-17.f*elapsed));
                SlideStop start(r,phase);
                V path=start.center+start.shoulder*.632f;
                V at=r.p+r.up*(path.y+.071f)+body*path.x+
                     cross(body,r.up)*(path.z*r.slideLead)+r.forward*(.109f+.18f*down);
                V target=r.p+reject(standing-r.p,r.up)+body*lead+r.up*altitude+sideShift;
                V prior=lerp(standing,at,ease(0.f,.251f,jump.heelStart));
                V transfer=lerp(prior,target,gather);
                float stay=jump.phase==Runner::StandingJump::Loading?ease(0,.061f,elapsed):w;
                p=lerp(p,transfer,stay);
                p-=r.up*std::max(0.f,dot(p-r.p,r.up)-r.clearance+.075f);
            }
        }
        // Looking at a shoe during the dip still has to leave room
        // for the near plane when looking toward a close partition.
        float narrow=std::max({stroke.tight,stroke.sideRoom[0],stroke.sideRoom[1]});
        V flat=reject(p-r.p,r.up);
        p+=(limit(flat,.234f)-flat)*(w*narrow);
        bank+=stroke.roll.z*(.48f*w*motion);
        nod-=w*(.106f*pitch+.165f*stroke.bend.y);
    }
    if(r.roll>0||r.landingRoll.prepare>0){
        // Follow the brow down to the catch, then look past the
        // supporting shoulder. The player keeps control of the aim
        // as the rest of the skeleton passes the eye.
        RollMotion body(r);
        static constexpr MotionKey brow[]={
            {-.297f,{.129f,1.479f,0}}, {-.097f,{.138f,1.509f,-.008f}}, {0,{.214f,1.516f,-.03f}},
            {.085f,{.307f,1.236f,-.028f}}, {.179f,{.474f,.851f,-.069f}}, {.236f,{.465f,.619f,-.063f}},
            {.29f,{.392f,.402f,-.081f}}, {.35f,{.266f,.247f,-.092f}}, {.423f,{-.097f,.173f,-.107f}},
            {.498f,{-.384f,.166f,-.147f}}, {.584f,{-.528f,.205f,-.132f}},
            {.663f,{-.611f,.326f,-.087f}}, {.756f,{-.482f,.556f,-.033f}},
            {.848f,{-.228f,.749f,-.022f}}, {.952f,{.055f,.873f,0}}, {1.139f,{.214f,1.057f,.027f}},
            {1.39f,{.109f,1.423f,.032f}}, {1.456f,{.126f,1.514f,0}}
        };
        // With the horizon upright, look from over the supporting
        // shoulder until the other boot has cleared the sight line.
        static constexpr MotionKey steady[]={
            {-.297f,{.129f,1.479f,0}}, {-.091f,{.138f,1.509f,-.008f}}, {0,{.214f,1.516f,-.03f}},
            {.085f,{.307f,1.236f,-.028f}}, {.179f,{.474f,.884f,-.043f}}, {.253f,{.468f,.725f,-.056f}},
            {.343f,{.455f,.68f,-.051f}}, {.466f,{.455f,.771f,-.012f}}, {.589f,{.448f,.993f,.051f}},
            {.721f,{.428f,1.207f,.102f}}, {.837f,{.367f,1.174f,.105f}}, {.964f,{.265f,1.063f,.05f}},
            {1.162f,{.176f,1.097f,.014f}}, {1.31f,{.172f,1.296f,.028f}}, {1.456f,{.126f,1.514f,0}}
        };
        bool follow=fullRoll&&motion>0;
        V at=follow?MotionKey::sample(brow,body.t):MotionKey::sample(steady,body.t);
        at.y+=.316f*body.extension*ease(1.019f,1.179f,body.t)*ease(1.395f,1.241f,body.t);
        V head=r.p+body.f*at.x+body.right*at.z+
               r.up*std::min(r.clearance-.081f,at.y);
        float w=body.weight;
        p=lerp(p,head,w);
        if(follow){
            static constexpr MotionKey turn[]={
                {-.226f,{}}, {-.063f,{1,1,.01f}}, {0,{5,2,.041f}},
                {.086f,{19,3,.154f}}, {.215f,{53,8,.576f}},
                {.318f,{83,13,.879f}}, {.423f,{123,15,1}},
                {.527f,{196,12,1}}, {.643f,{276,6,1}},
                {.728f,{320,2,1}}, {.835f,{347,-3,.863f}},
                {.963f,{361,-5,.611f}}, {1.103f,{365,-2,.204f}},
                {1.354f,{360,0,0}},{1.456f,{360,0,0}}
            };
            V arc=MotionKey::sample(turn,body.t);
            float bend=arc.x*rad*(body.t<.144f?w:1.f);
            float extra=nod*motion*ease(1.546f,1.149f,nod<0?-r.pitch:r.pitch);
            float look=lerp(extra,-r.pitch*arc.z,w);
            V dir=rotate(r.facing(),right,look-bend);
            V up=rotate(norm(cross(right,dir),r.up),dir,lerp(bank,-body.side*rad*arc.y,w));
            return {p,dir,up,fov+(r.fovSpeed*8.5f+1.8f*r.landing)*motion};
        }
        static constexpr MotionKey watch[]={
            {-.3f,{}}, {-.052f,{.12f,.011f,0}}, {.089f,{.336f,.041f,0}},
            {.249f,{.69f,.232f,0}}, {.411f,{.813f,.603f,0}},
            {.527f,{.462f,.698f,0}}, {.714f,{-.071f,.268f,0}},
            {.927f,{-.141f,.058f,0}}, {1.129f,{.074f,-.051f,0}},
            {1.456f,{}}
        };
        V look=MotionKey::sample(watch,body.t);
        float quiet=.524f;
        nod=lerp(nod,-look.x*quiet,w);
        bank=lerp(bank,-look.y*quiet*motion*body.side,w);
    }
    float angle=nod*motion*ease(1.546f,1.149f,nod<0?-r.pitch:r.pitch);
    V dir=rotate(r.facing(),right,angle);
    V up=rotate(norm(cross(right,dir),r.up),dir,bank);
    return {p,dir,up,fov+(r.fovSpeed*8.5f+1.8f*r.landing)*motion};
}

// An orbit belongs to the viewer. It never changes the direction used by
// movement, the hand probes or the listener.
struct Chase {
    float distance=0,azimuth=0,elevation=0,drop=0,duck=0,bank=0;
    V before{};
    bool valid=false,external=false,orbit=false;
    void drag(float dx,float dy,float pitch){
        azimuth=remainderf(azimuth-dx,tau);
        elevation=std::clamp(elevation-dy,-1.19f-pitch,1.27f-pitch);
    }
    // Sweep the entire near plane with a capsule. The same shape queries
    // used by the runner handle thin awnings, curving ramps and handrails.
    static float boom(V pivot,V dir,float length,float radius,Scene scene){
        V foot=pivot-dir*radius;
        for(auto& s:scene){
            auto touches=[&](float reach){
                return collide(foot,dir,reach+radius*2,radius,s).hit!=nullptr;
            };
            if(!s.near(pivot,length+radius)||!touches(length))continue;
            float a=0,b=length;
            for(int i=0;i<11;i++){
                float m=(a+b)*.5f;
                if(touches(m))b=m;else a=m;
            }
            length=a;
        }
        return length;
    }
    Lens view(const Runner& r,Scene scene,float aspect,float fov,float motion,float dt){
        if(!orbit){
            azimuth=damp(azimuth,0,12,dt);
            elevation=damp(elevation,0,12,dt);
        }
        // During a slide the eyes are driven by the reclining spine, not
        // the standing spring. Keep the boom below the shutter until the
        // *camera* has cleared its far edge, even on a very short slide.
        float low=ease(.035f,.728f,std::max(r.skid,r.slideCrouch));
        bool cut=!valid||len2(r.p+r.up*1.02f-before)>sq(2.5f);
        if(!cut&&duck>0.f){
            V feet=r.p-r.forward*1.915f;
            for(const auto& s:scene){
                if(s.kind!=Kind::Gate||!s.near(feet,4.7f))continue;
                V q=s.b.local(feet-s.c);
                V d=abs3(q)-s.r;
                if(d.y<.5f||d.y>1.75f||d.x>.26f)continue;
                low=std::max(low,duck*ease(3.272f,2.31f,d.z));
            }
        }
        duck=cut?low:std::max(low,damp(duck,low,9.5f,dt));
        float pitch=std::clamp(r.pitch+elevation-.163f,-1.389f,1.24f);
        if(!orbit)pitch=lerp(pitch,std::clamp(pitch,-.084f,.062f),duck);
        V heading=rotate(r.forward,r.up,azimuth);
        // The runner turns away from a wall before the trailing lens
        // clears the end of it. Follow the tangent until there is space
        // for the rear of the boom to swing through the same turn.
        float wall=r.wall?r.wallSide:r.lean;
        bank=cut?wall:damp(bank,wall,fabsf(wall)>fabsf(bank)?15.42f:3.09f,dt);
        if(!orbit&&fabsf(bank)>.024f){
            V n=norm(reject(r.wallN,r.up));
            float turn=dot(n,heading);
            float gap=dot(r.p-r.wallPoint,n);
            float swing=.034f+std::max(0.f,gap-.45f)*.234f;
            if(turn>swing){
                float hold=ease(.024f,.464f,fabsf(bank))*ease(.968f,.643f,turn);
                heading=norm(heading-n*((turn-swing)*hold),heading);
            }
        }
        V right=norm(cross(heading,r.up),r.right());
        V aim=rotate(heading,right,pitch);
        V high=norm(cross(right,aim),r.up);
        // Keep the feet in shot without aiming the screen centre at them.
        // At a vault keep the pivot near the much smoother eye trajectory.
        float target=lerp(std::clamp(r.eye-.189f,.56f,1.48f),.586f,duck);
        V pivot=r.p+r.up*target;
        if(cut)drop=0;
        else{
            float rise=dot(pivot-before,r.up);
            drop=std::clamp(damp(drop+rise,0,18,dt),-.186f,.233f);
        }
        before=pivot;valid=true;
        float viewAngle=std::clamp(62.f+(fov-74.f)*.59f+4.f*r.fovSpeed*motion,50.f,82.f);
        float cone=tanf(viewAngle*.5f*rad);
        float pad=std::clamp(.058f*sqrtf(1.f+cone*cone*(1.f+aspect*aspect)),.123f,.24f);
        float shoulder=lerp(.367f,-.377f*bank,smooth(fabsf(bank)));
        V offset=-aim*(3.49f+.24f*r.fovSpeed*motion)+right*shoulder+
                 high*((.122f-drop)*(1.f-duck)+.205f*r.seated);
        V dir=norm(offset,-aim);
        float room=boom(pivot,dir,len(offset),pad,scene);
        distance=cut?room:std::min(room,damp(distance,room,7.4f,dt));
        // If the whole body would fill the frame, ease into the runner's
        // line of sight. Keep the head in the world shadow throughout.
        external=distance>.825f;
        float blend=ease(.295f,1.031f,distance);
        // A shortened chase boom should never blend opposing sight lines.
        Lens first=eyes(r,fov,motion,false);
        V eye=orbit?pivot:first.p;
        V pos=lerp(eye,pivot+dir*distance,blend);
        V gaze=norm(lerp(orbit?aim:first.dir,aim,blend),aim);
        V zenith=norm(reject(r.up,gaze),high);
        return {pos,gaze,zenith,lerp(first.fov,viewAngle,blend)};
    }
};

} // namespace gs
