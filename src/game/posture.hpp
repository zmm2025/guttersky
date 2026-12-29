#pragma once
#include "airborne.hpp"
#include "vault.hpp"
#include "sliding.hpp"
#include "rolling.hpp"

namespace gs {

// A physical rig shared by the first-person mesh, its shadow and the
// inspection camera. The camera has its own damped path through a catch.
struct Posture : Anatomy {
    std::array<Limb,2> arms{},legs{};
    V pelvis{},chest{},waist{},shoulders{},f{},x{},y{},balance{};
    float tuck=0,headTurn=0,armSwing=0;
    V carriage{}; // Neck flexion, head roll, pelvic counter-tilt.
    static Basis ribFrame(V spine,V shoulders){
        V up=norm(spine,Y);
        V forward=norm(cross(up,shoulders),-Z);
        return {forward,up,cross(forward,up)};
    }
    Basis ribFrame()const{return ribFrame(chest-pelvis,shoulders);}
    V chestFacing() const{return norm(cross(y,shoulders),f);}
    V headFacing() const{return rotate(chestFacing(),y,headTurn);}
    // Keep the view free. The runner can glance over one shoulder
    // and wait for the hips to turn instead of twisting the neck around.
    V gaze(const Runner& r)const{
        if(r.skid>0){
            // Track the leading boot, then look up into the recovery.
            // Keep a deliberate turn from the player in charge.
            float stop=r.slideStop(),t=1.f-r.skid;
            float turn=r.slideSeat()*(.081f-.208f*r.slideLoad());
            turn=lerp(turn,(-.336f+.164f*ease(.344f,.698f,t))*ease(.953f,.572f,t),stop);
            float check=ease(.518f,.977f,dot(r.torso,r.forward));
            return rotate(r.forward,y,r.slideLead*turn*check);
        }
        auto& path=r.reach;
        if(path.crossing<=0)return r.forward;
        float look=path.crossingWeight()*ease(-.167f,.079f,path.vaultTime());
        look*=ease(.78f,.984f,dot(path.dir,r.forward))*ease(.447f,.174f,path.runOut);
        // Check the far foothold without turning the aim or steering.
        return norm(lerp(r.forward,-path.out()+path.edge*(.09f*path.lead),look),r.forward);
    }
    void glance(V look,const Posture* old=nullptr){
        V front=chestFacing();
        float target=Limb::yaw(front,look,y);
        if(old&&fabsf(target)>2.54f&&fabsf(old->headTurn)>.28f)
            target=copysignf(target,old->headTurn);
        float excess=std::max(0.f,fabsf(target)-.851f);
        float reach=.851f+.356f*tanhf(excess/.356f);
        target=std::clamp(target,-reach,reach);
        if(old){
            float from=Limb::yaw(front,old->headFacing(),y);
            float delta=target-from;
            target=from+std::clamp(delta*.336f,-.112f,.112f);
        }
        headTurn=std::clamp(target,-1.207f,1.207f);
    }
    Runner::Flight flight{};
    JumpMotion bound{};
    VerticalStroke vertical{};
    // During recovery the thigh starts coming forward while the heel is
    // still rising. Interpolate the two bone angles independently, then
    // meet the stance at its true speed and height on the next tread.
    static V recovery(float u){
        constexpr MotionKey gait[]={
            {-.10f,{ 12, -20,-15}},
            {0,    {-23, -47,-48}},
            {.094f,{-26, -72,-63}},
            {.188f,{-18,-100,-78}},
            {.282f,{ -1,-118,-82}},
            {.356f,{ 16,-113,-74}},
            {.458f,{ 38, -90,-59}},
            {.56f, { 58, -62,-39}},
            {.673f,{ 68, -27,-17}},
            {.764f,{ 67,  -3, -7}},
            {.846f,{ 59,  14,  0}},
            {.912f,{ 49,  19,  4}},
            {1,    { 31,   6,  0}},
            {1.12f,{  7, -29, -4}}
        };
        return MotionKey::sample(gait,u)*rad;
    }
    void step(const Runner& r,Scene scene,const Footfall& path,int i,float side,float run,float duck){
        Limb& l=legs[i];
        float t=r.footPhase(side),stride=path.span;
        float start=r.soles[i].first;
        float stanceTime=std::max(start,path.stance);
        float u=sat((t-stanceTime)/(1.f-stanceTime));
        float power=ease(.86f,11.8f,r.speed())*(1.f-.64f*duck);
        float pressure=sat(t/stanceTime);
        float flow=path.running*(1.f-duck)*ease(.42f,.0f,start);
        float reach=path.front-stride*(u>.58f?t-1.f:t);
        float height=0, pitch=-.812f*sq(pressure);
        // For short steps keep the swing low. At speed the free ankle
        // passes under the hip, then reaches before sweeping back to land.
        if(t>=stanceTime&&flow<1.f){
            V angles=recovery(u);
            float travel=thigh*sinf(angles.x)+shin*sinf(angles.y);
            float rise=.858f-thigh*cosf(angles.x)-shin*cosf(angles.y);
            float pace=lerp(.614f,1.f,power);
            float toe=-.812f*lerp(.47f,1.f,power);
            float offset=.148f*(1.f-cosf(toe))-sole*sinf(toe);
            float toeHeight=.148f*-sinf(toe)+sole*(cosf(toe)-1.f);
            float release=ease(0,.131f,u);
            float plant=ease(.886f,1.f,u);
            V horizontal=norm(reject(path.travel,y),f);
            float drive=dot(l.root-r.p,horizontal)+travel*pace;
            float heel=path.front-stride*path.stance+offset;
            reach=lerp(heel-stride*std::min(u,.074f)*.514f,drive,release);
            float above=(dot(l.root-r.p,y)-sole-.858f+rise)*lerp(.356f,1.f,power);
            height=lerp(toeHeight+u*1.72f,above,release);
            float toGround=(1.f-u)*(1.f-path.stance);
            reach=lerp(reach,path.front+stride*toGround,plant);
            height=lerp(height,.251f*toGround,plant);
            // The shin comes through before the foot falls. Bring the
            // ball down on a curved path whose final horizontal speed
            // cancels the runner's travel at contact.
            float running=ease(4.5f,10.5f,r.speed())*(1-duck);
            if(u>.842f&&running>0){
                float k=sat((u-.842f)/.158f);
                float trail=k*(1.f-k);
                float span=.158f*(1-path.stance)*stride;
                float mark=path.front+.213f;
                float sweep=lerp(mark,path.front,smooth(k))+trail*(.151f*(1.f-k)+span*k);
                float drop=lerp(.195f,0.f,smooth(k))+trail*(-.128f*(1.f-k)+.237f*k);
                float follow=running*ease(.842f,.905f,u);
                reach=lerp(reach,sweep,follow);
                height=lerp(height,drop,follow);
            }
            pitch=angles.z;
            if(r.brakeLoad>0){
                // Sweep the shin forward low and reach for the ground
                // earlier than on the long, high sprint recovery.
                float weight=r.brakeLoad;
                float step=ease(.084f,.809f,u);
                float check=lerp(heel,path.front+.067f*ease(1.f,.676f,u),step);
                reach=lerp(reach,check,weight);
                float sink=ease(.0f,.281f,u)*ease(1.f,.629f,u);
                height=lerp(height,toeHeight*(1.f-step)+.107f*sink,weight);
                pitch=lerp(pitch,toe*(1.f-step)+.159f*step*ease(.996f,.762f,u),weight);
            }
        }
        // Work in the direction of travel until the knee passes under
        // the belt. Only the heel rises behind a loaded stance.
        if(t>=stanceTime&&flow<1.f&&path.back<.014f&&r.brakeLoad<1.f&&r.speed()<7.44f){
            float running=ease(1.04f,3.26f,r.speed()+.841f*r.pushOff);
            float fast=ease(4.3f,7.44f,r.speed());
            constexpr MotionKey pass[]={
                {0,{-.52f,.106f,-45}}, {.108f,{-.55f,.237f,-65}},
                {.247f,{-.419f,.349f,-82}}, {.37f,{-.232f,.326f,-68}},
                {.49f,{.012f,.232f,-41}}, {.662f,{.32f,.133f,-7}},
                {.803f,{.426f,.082f,8}}, {.92f,{.329f,.04f,4}},
                {1.f,{.246f,0,0}}
            };
            float takeoff=-.812f*lerp(.47f,1.f,power);
            float offset=.148f*(1.f-cosf(takeoff))-sole*sinf(takeoff);
            float heel=path.front-stride*path.stance+offset;
            float above=.148f*-sinf(takeoff)+sole*(cosf(takeoff)-1.f);
            // During acceleration the hip advances over the foot
            // while the heel is still coming up. Most of the forward
            // travel happens late, as the shin unfolds under the knee.
            float lag=r.pushOff*ease(5.84f,2.13f,r.speed());
            float swing=u-(.089f+.121f*lag)*sinf(pi*u);
            float rollOff=lerp(u,swing,running);
            V recovery=MotionKey::sample(pass,rollOff);
            float release=ease(0,.287f,rollOff);
            float plant=ease(.756f,1.f,rollOff);
            float check=path.front+stride*(1.f-t);
            float forward=lerp(heel-stride*std::min(u,.095f)*.41f,recovery.x-.06f,release);
            float rise=lerp(above+u*.936f,recovery.y,release);
            float walk=lerp(heel,path.front+.063f*ease(1.f,.723f,u),smooth(swing));
            float pitchUp=lerp(takeoff*(1.f-smooth(u))+.143f*sinf(pi*u),recovery.z*rad, running);
            float step=lerp(walk,forward,running);
            float high=lerp(above*(1.f-smooth(u))+.044f*sinf(pi*u),rise,running);
            if(start>0){
                float pull=dot(r.p-r.soles[i].at,path.travel);
                float roll=-.926f*ease(.194f,.672f,pull);
                float hold=ease(.558f,.0f,u);
                float stepOff=-pull+.148f*(1.f-cosf(roll))-sole*sinf(roll);
                step=lerp(step,stepOff,hold);
                float peel=.148f*-sinf(roll)+sole*(cosf(roll)-1.f);
                high=lerp(high,peel+.11f*u,hold);
            }
            high*=1.f-.26f*r.pushOff*ease(4.59f,1.69f,r.speed())*sinf(pi*u);
            float weight=(1.f-fast)*(1.f-r.brakeLoad)*ease(.65f,.15f,fabsf(path.rise));
            reach=lerp(reach,lerp(step,check,plant),weight);
            height=lerp(height,lerp(high,.249f*(1.f-t),plant),weight);
            pitch=lerp(pitch,lerp(-.812f,pitchUp/lerp(.47f,1.f,power),ease(0,.149f,u)),weight);
        }
        float roll=-Footfall::heelRoll(pressure);
        if(flow>0&&t>=stanceTime){
            float hip=dot(l.root-r.p,norm(reject(path.travel,y),f));
            auto swing=RunningCycle(r).swing(path,u,hip,sole);
            reach=lerp(reach,swing.reach,flow);
            height=lerp(height,swing.rise,flow);
            roll=swing.angle;
        }
        if(path.back>0){
            // Recover under the seat, toe down for contact and heel
            // settling early, before the runner moves past the ball.
            float lift=ease(.0f,.44f,u)*ease(1.f,.47f,u);
            float sweep=smooth(u);
            float d=t<path.stance?reach:lerp(path.front-stride*path.stance,path.front,sweep);
            float toe=-.453f*(t<path.stance?ease(.682f,.0f,pressure):ease(.39f,.912f,u));
            reach=lerp(reach,d,path.back);
            pitch=lerp(pitch,toe,path.back);
            float above=.123f*lift-.156f*sinf(toe);
            height=lerp(height,above,path.back);
        }
        V stance=r.p+Runner::stanceOffset(f,x,side,duck);
        V stepping=path.position(r,(path.front-reach)/stride,side);
        // Crossing a slope boundary changes the predicted tread instantly.
        // The raised heel travels relative to the hip until the next strike.
        float free=ease(0,.147f,u)*ease(1.f,.559f,u);
        stepping+=(norm(reject(path.travel,y),f)-path.travel)*(reach*free);
        // Open the hip slightly before the free shoe passes the
        // loaded calf. Do this on the swing arc so the planted foot
        // never has to move to make room for the other one.
        float passing=ease(.296f,.542f,u)*ease(.801f,.554f,u);
        stepping+=path.across*(side*.032f*flow*passing);
        if(r.shorten[i]>0){
            float load=t>.5f?ease(.719f,.973f,t):ease(.17f,.019f,t);
            stepping-=path.travel*(load*r.shorten[i]);
        }
        V base=lerp(stance,stepping,run);
        V n=y,forward=norm(lerp(f,r.gait,.17f*run)+x*(side*(.114f-.062f*run+.158f*duck)),f);
        if(r.grounded&&(!r.slide||r.slidingStep())){
            float weight=1.f-run*ease(stanceTime,stanceTime+.087f,t)*ease(.995f,.833f,t);
            auto& lock=r.soles[i];
            bool trail=!lock.fixed&&lock.weight>.001f&&r.brakeLoad>.17f&&t>.092f&&
                       side*dot(lock.at-r.p,x)>.076f&&
                        len2(lock.at-base)<sq(.53f);
            bool supporting=lock.surface==Support::Floor&&(lock.fixed||trail)&&lock.weight>.001f;
            if(weight>.001f&&(!supporting||lock.weight<.999f)){
                auto hit=Footfall::tread(scene,base,y);
                if(hit){
                    V surface=hit.hit->treadAt(hit.point);
                    base+=y*(dot(surface-base,y)*weight);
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
        pitch=lerp(pitch*lerp(.47f,1.f,power),roll,flow)*run;
        if(start>0){
            float pull=dot(r.p-r.soles[i].at,path.travel);
            float fade=ease(.32f,.0f,u);
            pitch=lerp(pitch,-.926f*ease(.194f,.672f,pull),fade);
        }
        if(r.reach.high&&side==r.reach.lead&&r.reach.left<=0&&r.reachArm>.01f){
            auto& pad=r.soles[i];
            if(pad.fixed&&pad.surface==Support::Floor)
                pitch=lerp(pitch,r.reach.roll(l.root,pad.at),ease(.085f,.363f,r.reachArm));
        }
        V shoe=rotate(forward,across,pitch),soleN=rotate(n,across,pitch);
        V heel=base+n*sole+y*(height*run);
        if(t<stanceTime){
            V pivot=base+forward*.148f;
            heel=pivot-shoe*.148f+soleN*sole;
        }
        if(duck>.53f&&!r.soles[i].fixed){
            float low=ease(.53f,.937f,duck)*ease(.35f,0.f,r.skid);
            float behind=dot(l.root-heel,f)-.158f;
            heel+=f*(low*.5f*(behind+sqrtf(sq(behind)+.0025f)));
        }
        float d=dot(l.root-heel,y),fold=fabsf(dot(l.root-heel,f));
        float bend=.064f+.171f*ease(.411f,.016f,fold);
        heel-=y*std::max(0.f,bend-d);
        // The leading ankle moves faster than the belt at the end
        // of swing. Take up the last few degrees of knee extension
        // gradually and finish flexing before load comes on the shoe.
        if(flow>0&&t>=stanceTime){
            V v=heel-l.root;
            float extra=len(v)-(thigh+shin-.006f-.006f*path.sprint);
            float soften=.5f*(extra+sqrtf(sq(extra)+.000081f));
            float free=flow*ease(0,.095f-.03f*path.sprint,u)*ease(1.f,.955f,u);
            heel-=norm(v,-y)*(free*soften);
        }
        // On a braking step the capsule can overtake the loaded shoe
        // before the usual toe-off. Unwind the knee on a soft limit
        // instead of locking the leg straight for a frame.
        if(r.grounded&&!r.soles[i].fixed&&r.brakeLoad>.03f&&t>.105f&&t<.597f){
            V d=heel-l.root;
            float trail=ease(.176f,.497f,-dot(d,f));
            float drive=ease(.03f,.515f,r.brakeLoad)*trail;
            float reach=thigh+shin-.027f;
            float excess=len(d)-reach;
            float spring=.5f*(excess+sqrtf(sq(excess)+.00046f));
            heel-=norm(d,-y)*(spring*drive);
        }
        l.end=heel;
        l.aim(shoe,soleN);
    }
    struct Transfer {
        float grip,load,gap,progress,side,step;
        explicit Transfer(const Runner& r){
            gap=dot(r.reach.hand-r.p,r.reach.dir);
            progress=r.reach.phase();
            grip=r.reach.crossing>0?0.f:r.reachArm;
            load=r.reach.high?grip*ease(.05f,.56f,progress)*ease(1.15f,.67f,progress):
                r.reach.crossing>0?0.f:r.vaultLoad(gap);
            side=r.reach.high?0.f:r.reach.lead;
            step=r.spring>0?1.f:(r.reach.spring?ease(.035f,.076f,r.held):0.f);
        }
    };
    // Use the rib cage as the elbow reference. The plane of flexion
    // swings with the reach. Carry a high reach out past its
    // own shoulder. Going through the front alone makes the neutral
    // bend whip round as a raised hand sweeps behind the head.
    V elbowRest(V line,float side)const{
        V up=norm(chest-pelvis,y);
        V back=norm(cross(shoulders,up),-f);
        float high=ease(.47f,.9f,dot(line,up));
        if(high<=0)return Limb::carry(back,-up,line);
        V out=norm(cross(up,back),x)*side;
        float open=ease(-.145f,.341f,dot(line,out))*ease(-.399f,.094f,dot(line,back));
        V through=norm(-up+(out*open-back*(.639f-.473f*open))*high);
        return Limb::carry(Limb::carry(back,-up,through),through,line);
    }
    V elbowPlane(const Limb& a,float side,float angle)const{
        V line=norm(a.end-a.root,-y);
        return rotate(elbowRest(line,side),line,-side*angle);
    }
    void elbow(Limb& a,float side,V hint,const Limb* last=nullptr)const{
        V line=norm(a.end-a.root,-y);
        V rest=elbowRest(line,side);
        V pole=norm(reject(hint,line),rest);
        float angle=-side*Limb::yaw(rest,pole,line);
        float behind=ease(.26f,.84f,-dot(line,f));
        float low=-.913f+.416f*behind,high=1.355f;
        // Settle into the end of the range instead of locking at the
        // stop, keeping the bend inside the cone even under load.
        float center=std::clamp(angle,low+.214f,high-.214f);
        float d=angle-center;
        float swivel=center+d/(1.f+fabsf(d)/.214f);
        // A free arm can turn out further overhead. Below shoulder
        // height the bend must still face away from the front of the
        // ribs, even during the blend out of a reach.
        float overhead=armSwing*ease(.46f,.80f,dot(line,norm(chest-pelvis,y)));
        swivel=lerp(swivel,angle,overhead);
        if(last){
            V previous=norm(last->end-last->root,-y);
            V prior=Limb::carry(last->joint-last->root,previous,line);
            float before=-side*Limb::yaw(rest,prior,line);
            float turn=std::remainder(swivel-before,tau);
            swivel=before+std::clamp(turn,-.153f,.153f);
            swivel=lerp(std::clamp(swivel,low,high),swivel,overhead);
        }
        a.bend(rotate(rest,line,-side*swivel),humerus,forearm);
    }
    void spine(const Runner& r,const Footfall& path,const Transfer& a,float run,float air,float crouch,float clock){
        const float idle=ease(.41f,1.5f,-r.pitch),breath=.005f*sinf(2.26f*clock);
        float effort=.63f*r.stepping+.37f*run;
        const float pump=cosf(r.stride+.26f)*effort,side=cosf(r.stride-.73f)*effort;
        const float slope=path.rise*run;
        const float bank=std::clamp(r.turnLean*.58f,-.18f,.18f);
        float h=.994f-.419f*crouch-.173f*r.landing-.027f*r.pushOff-.028f*r.stepping*(1.f-run)
            -.046f*run-.023f*effort*cosf(2.f*r.stride-1.016f)-.056f*air-.053f*ease(.014f,.43f,slope);
        // The free hip falls as the other leg takes weight, then
        // rises through push-off. The rib cage counters the pelvis
        // and continues forward as the loaded leg starts to extend.
        float cycle=path.running*effort*(1.f-air)*(1.f-crouch);
        float sweep=2.f*r.stride-1.219f;
        float tilt=cosf(sweep);
        float sprint=ease(5.17f,8.06f,r.speed());
        h+=cycle*(.023f*cosf(2.f*r.stride-1.016f)-(.034f-.011f*sprint)*tilt-.007f);
        // Start compressing before contact. A straight knee has almost
        // no leverage, so a few millimetres at the sole can otherwise
        // hurl the knee back just before the other leg takes the load.
        float strike=cycle*(.028f+.005f*ease(8.31f,11.74f,r.speed()));
        h+=cycle*(.011f-.008f*tilt)*(1-sprint);
        h-=strike*sq(sq(.5f+.5f*cosf(2.f*r.stride+.75f)));
        float shift=.013f*(1.f-run)*sinf(.88f*clock+.75f)+.014f*side;
        shift+=cycle*(.017f*cosf(r.stride-.386f)+.005f*sinf(3*r.stride+.116f));
        pelvis=r.p+y*h-f*(.029f+.025f*idle+.038f*run+(.129f-.076f*ease(1.87f,3.78f,r.speed()))*r.pushOff+.156f*crouch)+x*shift;
        V spine=y+f*(.048f+.169f*run+.091f*effort+(.194f+.422f*ease(.63f,1.87f,r.speed())*ease(4.175f,2.07f,r.speed()))*r.pushOff+.267f*slope+.507f*crouch+.019f*idle+.116f*air)+x*(bank-.66f*shift);
        pelvis+=f*(cycle*(.024f+.015f*tilt));
        float middle=1.f-ease(4.87f,7.6f,r.speed());
        spine+=f*(cycle*(-.202f+.144f*middle+(.059f+.032f*middle)*tilt+.091f*r.pushOff));
        spine+=x*(cycle*.038f*cosf(r.stride-.526f));
        if(r.brakeLoad>0){
            float k=r.brakeLoad*(1-crouch);
            float down=.107f-.065f*r.landing;
            pelvis-=(r.gait*.065f+y*down)*k;
            spine-=r.gait*(k*(.018f+.309f*run));
        }
        if(r.takeoff.lower>0){
            pelvis-=y*r.takeoff.lower;
            if(r.takeoff.other.fixed){
                float u=r.takeoff.age/r.takeoff.lift;
                float rock=ease(0,.46f,u)*ease(1.f,.46f,u);
                pelvis-=f*(.119f*rock*sat(r.takeoff.lift/.21f));
            }
            float step=r.takeoff.contact()*(r.takeoff.pressSpeed>0?ease(.0f,.046f,r.takeoff.age):1.f);
            if(r.leap.active)step*=ease(.0f,.057f,r.takeoff.age);
            spine+=f*(.186f*step)-x*(r.kickOff*.064f*step);
        }
        float launch=r.kickOff*air*(1.f-r.swing)*ease(.834f,.075f,flight.age);
        // Bring the chest over the landing knee before touchdown. It
        // continues forwards as the heel comes down and the knee folds.
        float fold=air*ease(.137f,.39f,flight.age)*(1.f-r.swing)*
                   ease(.633f,.028f,fabsf(r.lean))*(1.f-r.ascent);
        float catchStep=flight.gather*(1-crouch);
        spine+=f*(.155f*fold+.12f*catchStep+.617f*r.landing);
        spine-=x*r.kickOff*(.064f*fold+.045f*catchStep);
        if(fabsf(r.lean)>.001f){
            float time=r.wallStroke();
            float push=1-ease(.022f,.119f,std::min(fabsf(time-.029f),Runner::wallCycle+.029f-time));
            float slope=std::max(0.f,dot(r.wallN,y));
            float weight=fabsf(r.lean);
            spine+=r.wallN*weight*(.742f-.031f*push-.916f*slope);
            pelvis+=r.wallN*weight*(.091f-.023f*push-.28f*slope);
        }
        if(r.skid>.001f){
            SlideMotion ramp(r,f);
            float sit=r.slideSeat(),load=r.slideLoad(),drive=r.slideDrive();
            float roll=.049f+.057f*load;
            float pitch=r.slideTilt();
            float bank=r.slideLead;
            pelvis+=y*(.268f*crouch*ease(.029f,.364f,r.skid)*(1-r.slideCrouch)-.082f*drive);
            V seat=ramp.point(.048f+.066f*load,.124f+.007f*(1.f-load),-roll*bank);
            pelvis=lerp(pelvis,seat,sit);
            // The hip drops first. The ribs then settle over the outside
            // hip, keeping the shoulder low while the hand is loaded.
            V recline=rotate(ramp.n,ramp.across,pitch);
            float tip=r.slideLean();
            // Hips run on in front of the head. The lean starts on
            // the last push, before the leg takes the body's weight.
            spine=lerp(spine,recline-ramp.across*((.214f+.069f*load+.291f*drive)*bank),sat(sit+tip*(1.f-sit)));
            pelvis+=ramp.along*(.081f*drive)-ramp.across*(.063f*drive*bank);
            pelvis-=y*(r.takeoff.lower*sit);
            spine+=ramp.along*(.224f*drive);
            if(float stop=r.slideStop();stop>0){
                SlideStop rise(r);
                pelvis=lerp(pelvis,ramp.at+ramp.span(rise.center,bank),stop);
                spine=lerp(spine,ramp.span(rise.shoulder,bank),stop);
            }
        }
        if(r.ascent>.002f){
            pelvis+=r.scramble.out*(.156f*r.ascent);
            spine-=r.scramble.out*(.46f*r.ascent);
        }
        float swing=cosf(r.stride+.95f);
        float twist=lerp(-.292f*pump,-(.132f+.019f*middle)*swing,cycle)+.263f*launch+.218f*r.twist+.018f*(1-run)*sinf(1.22f*clock);
        if(fabsf(r.lean)>.001f){
            float shoulder=-.034f+.338f*cosf(tau*(r.wallStroke()+.076f)/Runner::wallCycle);
            twist=lerp(twist,sign(r.lean)*shoulder,ease(.03f,.686f,fabsf(r.lean)));
        }
        if(r.skid>.001f){
            float lead=lerp(-.161f+.849f*r.slideLoad()-.351f*r.slideDrive(),
                            (.83f-.258f*ease(.117f,.426f,1-r.skid))*ease(.042f,.324f,r.skid),r.slideStop());
            twist=lerp(twist,r.slideLead*lead,r.slideSeat());
        }
        if(a.grip>.001f){
            // The trailing hip and the free knee go round the supporting
            // arm. Keep the shoulder less than one arm above the coping.
            V leave=r.reach.dir;
            float k=a.load;
            V anchor=r.reach.hand;

            if(r.reach.high){
                // The collision capsule clears the lip early. While the
                // hands are loaded the sternum travels around the edge.
                float over=ease(.242f,.785f,a.progress);
                float lift=dot(r.p-anchor,y);
                float t=a.progress;
                float above=r.reach.hips(t);
                V out=-norm(reject(cross(y,r.reach.edge),y),leave);
                float brace=ease(.857f,.389f,t);
                V seat=r.reach.transfer(r.p,y)-leave*(.137f+.044f*over)+y*(above-lift-r.takeoff.lower);
                seat+=out*(.087f*ease(.4f,.575f,t)*ease(.794f,.609f,t)+.039f*brace-.148f*ease(.666f,.861f,t)*ease(.953f,.844f,t));
                seat+=x*(.047f*r.reach.lead*ease(.43f,.735f,t)*ease(1.f,.761f,t));
                float pull=ease(.02f,.883f,a.grip);
                float rise=ease(.758f,1.037f,t);
                pelvis=lerp(pelvis,seat,pull);
                spine=lerp(spine,leave*(.261f+1.097f*over)+y*(.785f-.601f*over),pull*(1-rise));
                twist-=r.reach.lead*.236f*pull*ease(.19f,.806f,t);
            }else{
                // Shift the centre of mass across the outside of the hand.
                // The arm takes the load as the chest rolls onto its side.
                float arc=r.vaultHips(a.gap);
                arc+=.081f*a.step*ease(.08f,.69f,a.progress);
                float push=r.vaultSupport(a.gap);
                if(r.spring>0){
                    // Once the takeoff foot extends, the hip rises with
                    // the body. Reusing the rail height pins it in place.
                    arc=dot(r.p-anchor,y)+r.springHips();
                    push=r.springLoad();
                }
                V n=r.spring>0?y:r.reach.normal;
                pelvis+=n*((arc+dot(anchor-pelvis,n))*push);
                pelvis+=(-x*(lerp(.352f,.237f,a.step)*a.side)-leave*.036f)*k;
                spine=lerp(spine,x*((.614f-.116f*a.step)*a.side)+leave*(.562f+.133f*a.step)+y*.483f,k);
                twist-=a.side*.131f*k;
            }
        }
        if(r.seated>.001f){
            // Sit on the crown, hips in line with the sloping rail.
            // The free shoulder stays forward to balance the trailing hand.
            V top=r.p-y*r.seat.clearance(y);
            auto& rail=r.seat;
            float spread=rail.spread(-.089f);
            float lean=.101f+.271f*rail.incline+.132f*spread-.129f*rail.load-.284f*rail.release;
            V anchor=top+r.seat.facing(y)*.129f+r.seat.heading()*.019f;
            // On the long descending rail the outer hip takes the
            // weight. Turn the pelvis across the crown, keeping the
            // gaze along the flight and both shoes over the stairs.
            float swing=rail.stair()?1.f:0.f;
            anchor-=x*((.082f+.028f*rail.release)*swing);
            pelvis=lerp(pelvis,anchor,r.seated);
            float side=.182f*rail.bank-.137f+.051f*spread-.199f*rail.steer;
            side+=swing*(.237f+.105f*rail.incline-.196f*rail.release);
            spine=lerp(spine,y-f*lean+x*side,r.seated);
            float turn=.294f-.168f*rail.bank-.141f*spread+.266f*rail.steer-.062f*rail.load;
            twist=lerp(twist,turn+swing*(.29f+.228f*spread-.34f*rail.release),r.seated);
        }
        if(r.swing>.01f||(r.grip.overhead&&r.grip.lock>0)){
            if(r.grip.overhead){
                float k=r.grip.hang(r.swing);
                auto arc=r.grip.hangPose(r.p,y);
                pelvis=lerp(pelvis,arc.hips,k);
                spine=lerp(spine,-arc.down,k);
            }else{
                V to=r.grip.pivot-pelvis;
                V inner=r.grip.lock>0?r.grip.inward():norm(reject(to,y),x*r.grip.hand);
                if(r.grip.lock>0)to=inner*r.grip.length;
                float wind=ease(.03f,.184f,r.grip.age);
                float pull=ease(1.41f,.71f,len(to));
                // The hips take the outside line. The near shoulder
                // reaches ahead of the chest and carries the turn.
                pelvis-=inner*(.017f*wind*r.swing);
                spine=lerp(spine,y+inner*(.64f-.419f*pull)+f*.032f,r.swing);
                float face=Limb::yaw(f,inner,y)+r.grip.hand*.839f;
                twist=lerp(twist,std::clamp(face,-1.412f,1.412f),r.swing);
            }
        }
        if(r.gatherLow>.004f&&r.grounded&&r.reach.left<=0){
            float anticipate=r.gatherLow*ease(.178f,0,r.skid);
            // A start already pitches the torso forward. Carry that
            // weight into the reach instead of folding at the waist twice.
            float lean=dot(spine,f);
            float steer=ease(.003f,.37f,anticipate);
            float set=.298f+.166f*anticipate;
            spine+=f*((set-lean)*steer*.93f);
            pelvis-=y*(.051f*anticipate)+f*(.026f*anticipate-.064f*r.pushOff*steer);
            twist+=r.gatherHand*(.327f*anticipate);
        }
        spine=norm(spine,y);
        chest=pelvis+spine*(.488f+breath-.03f*crouch);
        float hipTurn=lerp(.145f*pump,-(.119f-.037f*middle)*cosf(r.stride-.508f),cycle)-.114f*launch;
        if(r.skid>.001f)hipTurn+=r.slideLead*r.slideSeat()*(.316f+.123f*r.slideLoad());
        if(!r.grip.overhead)hipTurn=lerp(hipTurn,twist*.29f,r.swing);
        if(r.seated>0){
            float turn=.081f-.036f*r.seat.bank+.167f*r.seat.steer;
            if(r.seat.stair())turn+=.893f-.263f*r.seat.release+.081f*r.seat.incline;
            hipTurn=lerp(hipTurn,turn,r.seated);
        }
        waist=norm(reject(rotate(x,y,hipTurn),spine),x);
        shoulders=norm(reject(rotate(x,y,twist),spine),x);
        float free=1.f-sat(std::max({r.skid,r.seated,r.swing,r.reachArm,r.ascent,fabsf(r.lean),crouch}));
        float sway=free*effort*(1.f-air);
        // Let the unsupported hip settle. The head follows the contact
        // after the pelvis and anticipates the next change of level.
        float load=sinf(r.stride-.41f);
        waist=norm(waist+y*(sway*(.086f*load-.033f*pump)+free*.111f*launch),x);
        // The hip on the swing side first drops, then lifts as the
        // other leg pushes off. The loaded shoulder dips a little later.
        // Resolve roll in the support frame so leaning into a stride
        // cannot flatten it against the forward-tilted chest.
        float running=sway*path.running;
        float bankHips=(.112f+.025f*middle)*tanhf(2.41f*cosf(r.stride+.612f));
        float bankRibs=-(.066f+.012f*middle)*cosf(r.stride-.966f);
        waist=norm(waist+y*((bankHips-dot(waist,y))*running),x);
        shoulders=norm(shoulders+y*((bankRibs-dot(shoulders,y))*running),x);
        carriage=V{.058f*run+.043f*effort*cosf(r.stride*2.f-.18f)-.067f*r.pushOff
                   +.275f*fold+.253f*catchStep+.357f*r.landing+.14f*r.brakeLoad,
                   lerp(-.047f*load*effort,.049f*cosf(r.stride-1.257f),running)+.059f*launch+.53f*bank,
                   .093f*effort+.209f*fold+.15f*r.landing}*free;
        if(r.seated>0){
            auto& rail=r.seat;
            carriage+=V{.079f+.117f*rail.incline+.052f*rail.load,.113f*rail.bank-.082f*rail.steer,.077f}*r.seated;
        }
        if(bound.weight>0){
            auto body=bound.body();
            float side=r.kickOff,w=bound.weight;
            V onLine=norm(y+f*tanf(body.tilt.y)+x*(bank+side*tanf(body.tilt.x)));
            V belt=rotate(x,y,side*body.turn.y)+y*(side*tanf(body.turn.x));
            V rib=rotate(x,y,side*body.tilt.z+.184f*r.twist)+y*(side*tanf(body.turn.z));
            V look=body.gaze;look.y=side*look.y+.531f*bank;
            if(bound.hang>0){
                // The belt moves back as the knees tuck. The pelvis
                // and the centre of mass have different trajectories.
                float wrap=sinf(bound.aloft*3.86f+.257f);
                float depth=.026f+.023f*wrap;
                pelvis-=(f*depth+y*(.024f+.013f*wrap))*bound.hang*w;
            }
            V axis=norm(lerp(spine,onLine,w),y);
            chest=pelvis+axis*(.488f+breath);
            shoulders=norm(lerp(shoulders,norm(rib,x),w),x);
            waist=norm(lerp(waist,norm(belt,x),w),x);
            carriage=lerp(carriage,look,w);
        }
        if(vertical.weight>0){
            const V angle=vertical.bend;
            float w=vertical.weight;
            const auto& load=vertical.load;
            const auto& roll=vertical.roll;
            V target=r.p+y*(vertical.hip.x-r.takeoff.lower)+f*vertical.hip.y+x*load.x;
            V high=norm(rotate(y,x,-angle.x)+x*load.y,y);
            V rise=norm(lerp(norm(chest-pelvis,y),high,w),y);
            pelvis=lerp(pelvis,target,w);
            chest=pelvis+rise*(.488f+breath);
            shoulders=norm(lerp(shoulders,x+y*roll.y-f*(.63f*load.z),w),x);
            waist=norm(lerp(waist,x+y*roll.x+f*load.z,w),x);
            carriage=lerp(carriage,{angle.y,roll.z,angle.z},w);
            armSwing=std::max(armSwing,w);
        }
        if(r.absorption.depth>0){
            float load=r.absorption.depth*free;
            V axis=norm(chest-pelvis,y);
            float length=len(chest-pelvis);
            pelvis-=(y+f*.516f)*load;
            chest=pelvis+norm(axis+f*(load*1.355f),axis)*length;
            carriage.x+=load*.617f;
        }
        if(r.skid>.001f&&vertical.weight<1.f){
            // Turn the loaded shoulder toward the floor. This both
            // shortens its reach and lets the chest open to the side.
            float roll=r.slideSeat()*(.356f+.143f*r.slideLoad()+.153f*r.slideDrive())*(1.f-vertical.weight);
            waist=rotate(waist,spine,r.slideLead*r.slideSeat()*.183f*(1.f-vertical.weight));
            // Open the ribs as the high arm spreads. Keeping the
            // loaded twist through the rebound puts the elbow
            // behind the shoulder blade while the hand is overhead.
            float spread=ease(.026f,.234f,1-r.skid)*ease(.065f,.42f,r.skid);
            roll=lerp(roll,(.357f*ease(.048f,.27f,r.skid)-.713f*spread)*(1.f-vertical.weight),r.slideStop());
            shoulders=rotate(shoulders,spine,r.slideLead*roll);
            // Flex with the jolt in the ribs. The eyes rise before
            // the last step, while the chest is still pitched over.
            float stop=r.slideStop(),t=1.f-r.skid;
            float gather=ease(.071f,.292f,t)*ease(.658f,.37f,t);
            float angle=lerp(.218f*r.slideLoad()-.091f*r.slideDrive(),-.071f+.184f*gather,stop);
            carriage.x+=(angle*std::max(stop,r.slideSeat())-.103f*r.slideLean()*(1.f-r.slideSeat()))*(1.f-vertical.weight);
            carriage.y+=r.slideLead*(.116f*stop*ease(.877f,.471f,t)-.057f*r.slideLoad()*r.slideSeat())*(1.f-vertical.weight);
        }
        // Share an overextended stance with the pelvis. This occurs when
        // the toe is still one riser below us or on the outside of a turn.
        for(int i=0;i<2;i++){
            const auto& lock=r.soles[i];
            if(!lock.fixed||lock.surface!=Support::Floor)continue;
            V hip=pelvis+waist*(i?.095f:-.095f);
            V to=hip-lock.at;
            float press=ease(.27f,.47f,dot(to,lock.along));
            V axis=norm(cross(lock.along,lock.normal),x);
            V ankle=lock.along*.148f+rotate(lock.normal*sole-lock.along*.148f,axis,-1.148f*press);
            V excess=to-ankle;
            float take=std::min(.161f,std::max(0.f,len(excess)-(thigh+shin-.012f)));
            V adjust=norm(excess,y)*(take*lock.weight);
            pelvis-=adjust;
            chest-=adjust*.62f;
        }
        // Keep the upper body clear until the chin has passed the edge.
        // A runner can pivot about the feet and move the hips backwards
        // before loading a hand. Translating the head alone breaks the neck.
        if(r.scramble.active||(r.reach.high&&r.reach.left>0)){
            V out=r.scramble.active?r.scramble.out:norm(cross(r.reach.edge,r.reach.normal),-f);
            V lip=r.scramble.active?r.scramble.contact:r.reach.lip();
            float gap=r.scramble.active?.301f:r.reach.chestGap();
            float push=gap-dot(chest-lip,out);
            V away=out*(std::max(0.f,push)*(r.scramble.active?1.f:ease(1.f,.786f,a.progress)));
            chest+=away;
            pelvis+=away;
        }
        // Only an actual roof constrains the crown. Eye height includes
        // camera damping and must not drive the hips down on every stride.
        if(r.clearance<height-.003f){
            // Include the raised seam on the hood when the runner is
            // still crouching at the end of a long passage.
            float excess=std::max(0.f,dot(chest-r.p,y)+.35f-r.clearance);
            chest-=y*excess;pelvis-=y*excess;
        }
    }
    void clamber(const Runner& r,const Transfer& a,Limb& l,float side,V& knee){
        const auto& sill=r.reach;
        int i=side>0;
        bool first=side==sill.lead;
        float t=a.progress;
        V out=sill.out(),along=-out,up=sill.normal;
        V across=sill.edge*side;
        V lip=sill.lip()+across*.128f;
        float low=ease(1.58f,.84f,sill.rise);

        // Drive up the face, leaving one knee low until the hands
        // have turned the pull into a press. Swing the free heel back.
        float tuck=first?ease(.554f-.189f*low,.718f-.096f*low,t):
                         ease(.692f-.169f*low,.881f-.095f*low,t);
        float place=first?ease(.704f-.068f*low,sill.plantTime(),t):
                          ease(.831f-.101f*low,1.014f,t);
        float swing=ease(.186f,.423f,t)*ease(.709f,.508f,t);
        float free=first?.129f:.264f;
        V foot=l.root+across*.033f+out*((first?-.104f:-.036f)+free*swing)-up*(.658f+.079f*swing);
        float toe=-.233f-.273f*swing;
        float drive=sill.drive(i);
        if(drive>0){
            float roll=.563f-.25f*ease(.23f,.461f,t);
            // Use the rubber toe, which curves up ahead of the ball.
            V shoe=sill.hand+sill.foothold[i]+rotate(up*.078f-along*.217f,sill.edge,roll);
            foot=lerp(foot,shoe,drive);
            toe=lerp(toe,roll,drive);
        }
        V tucked=lip+out*(first?.258f:.349f)+up*(first?.182f:.217f);
        foot=lerp(foot,tucked,tuck);
        toe=lerp(toe,first?-.067f:-.33f,tuck);
        if(first){
            V pad=len2(sill.stepOn)>.001f?sill.hand+sill.stepOn:lip+along*.224f;
            float roll=sill.roll(l.root,pad);
            V plant=pad+along*.148f+rotate(up*sole-along*.148f,sill.edge,roll);
            if(sill.left<=0){
                // Let the heel follow through behind the runner as the
                // knee swings into the next step.
                auto& contact=r.soles[i];
                if(contact.surface==Support::Floor&&!contact.fixed){
                    float swing=sat(1.f-contact.weight);
                    float peel=ease(.522f,.184f,a.grip);
                    plant+=up*(.092f*swing+.051f*peel)+along*(.124f*sq(swing)+.081f*peel);
                }
            }
            foot=lerp(foot,plant,place);
            toe=lerp(toe,roll,place);
        }else{
            V forward=l.root+across*.018f-up*.56f+along*.242f;
            forward+=up*std::max(0.f,.195f-dot(forward-lip,up));
            foot=lerp(foot,forward,place);
            toe=lerp(toe,-.252f,place);
        }
        // Keep the knee pointing over the instep. Only the driving
        // knee clears the elbow, the other foot is still below the lip.
        float force=ease(.0f,.879f,a.grip);
        if(first&&sill.left<=0&&r.grounded&&r.soles[i].surface==Support::Floor)
            force=std::max(force,ease(.05f,.553f,a.grip));
        l.toward(foot,rotate(along,sill.edge,toe),rotate(up,sill.edge,toe),force);
        V ahead=norm(cross(sill.edge,l.end-l.root),along);
        knee=lerp(knee,ahead+across*(.059f+.266f*drive+.014f*tuck*(1.f-place)),force);
    }
    // Plant the outside shoe on the lip. Drive the free knee through
    // the space between the bracing hand and the planted foot.
    void stepVault(const Runner& r,const Transfer& a,Limb& l,V& knee,float side)const{
        const auto& rim=r.reach;
        bool free=side==rim.lead;
        float pass=ease(.399f,-.946f,a.gap);
        float gather=ease(1.76f,.447f,a.gap)*a.step;
        float out=free?.365f:.505f;
        float kick=free?lerp(-.566f,.392f,pass):lerp(.185f,-.524f,pass);
        float drop=free?lerp(.211f,.355f,pass):lerp(.034f,.184f,pass);
        V ankle=l.root-x*(a.side*out*(1.f-.64f*pass))-y*drop+rim.dir*kick;
        V toe=f-y*(free?.418f:.243f)-x*(.392f*a.side);
        V soleUp=y-x*(a.side*(free?.675f:.978f)*(1-pass));
        if(free){
            float drive=ease(.72f,-.578f,a.gap);
            V swing=l.root-y*.258f+x*(side*.128f)+rim.dir*lerp(-.42f,.376f,drive);
            float through=ease(.973f,.042f,a.gap)*ease(-1.584f,-.686f,a.gap);
            ankle=lerp(ankle,swing,gather)-x*(a.side*.021f*through);
            toe=lerp(toe,f-y*.38f,through);
        }else{
            V brace=rim.hand+rim.stepOn+y*.099f-rim.dir*.148f;
            brace+=y*(.133f*ease(.319f,.882f,a.gap));
            ankle=lerp(ankle,brace,gather);
            toe=lerp(toe,rim.dir,gather);
            soleUp=lerp(soleUp,y,gather);
        }
        float fly=ease(2.12f,.614f,a.gap)*ease(-1.84f,-.538f,a.gap)*ease(.0f,.83f,a.grip)*a.step;
        l.toward(ankle,toe,soleUp,fly);
        V front=norm(cross(waist,l.end-l.root),f);
        V guide=norm(front+waist*side*(free?.291f:.167f));
        if(free){
            float fold=ease(1.381f,.503f,a.gap)*ease(-1.196f,-.195f,a.gap);
            guide=lerp(guide,norm(f*.891f+x*(a.side*.697f)+y*.453f),fold*(1.f-a.step));
        }
        knee=lerp(knee,guide,fly);
    }
    // A speed vault starts with the outside knee. Carry both legs
    // around the planted hand on a banked arc. Let the trailing knee
    // swing underneath for the first step on the far side.
    void sweepRail(const Transfer& a,Limb& l,V& knee,float side,float weight)const{
        bool outside=side!=a.side;
        float rise=ease(2.411f,.531f,a.gap);
        float change=ease(.607f,-1.083f,a.gap);
        float over=rise*ease(-1.437f,.118f,a.gap);
        float lag=outside?1.f:ease(.25f,.861f,a.grip);
        float bank=a.side*(outside?1.467f:.991f)*over*lag;
        V down=rotate(-y,f,bank);
        V lateral=rotate(x,f,bank);
        float hip=outside?lerp(1.212f-.271f*rise,.126f,change):lerp(.133f+.729f*rise,1.49f,change);
        float calf=outside?lerp(.074f-1.078f*rise,-1.408f,change):lerp(-1.279f,.037f,change);
        float pitch=calf+.281f-(outside?.032f:.332f)*change;
        V across=norm(x+waist);
        float open=outside?.092f+.201f*over:.131f+.45f*over;
        V upper=norm(rotate(down,lateral,hip)+(outside?lateral:across)*(open*side));
        V lower=rotate(down,lateral,calf);
        V shoe=l.root+upper*thigh+lower*shin;
        l.toward(shoe,rotate(f,lateral,pitch),rotate(-down,lateral,pitch),weight);
        V axis=norm(l.end-l.root,down);
        knee=lerp(knee,norm(reject(upper,axis),f),weight);
    }
    void leg(const Runner& r,Scene scene,const Footfall& path,const Transfer& a,int i,
             float run,float air,float duck){
        Limb& l=legs[i];
        float side=i?1.f:-1.f,t=r.footPhase(side);
        l.root=pelvis+waist*(side*.095f);
        l.root+=y*r.takeoff.lower;
        // With a planted landing leg, start its next ground cycle at
        // impact. Only the other leg keeps finishing the airborne arc.
        bool landed=r.leap.active&&r.grounded;
        bool contact=landed&&(side!=r.kickOff||r.speed()<Runner::Landing::paired);
        float stride=std::max(run,r.stepping);
        if(landed)stride=std::max(stride,ease(.123f,1.6f,r.speed()));
        if(contact)air=0;
        if(r.plantedPair())stride=0;
        step(r,scene,path,i,side,stride,duck);
        l.root-=y*r.takeoff.lower;
        // Keep the ankle target through residual slide, air and vault
        // motion. Only the unloaded leg should follow those poses.
        l.end-=y*r.takeoff.lower;
        const V ankle=l.end,shoe=l.along,normal=l.normal;
        V legPole=f+x*side*(.114f+.43f*duck);
        if(air>.001f){
            // A running jump opens from one knee. The second heel stays
            // high, comes through at the apex and unfolds before impact.
            float liftOff=ease(-3.8f,7.6f,flight.rise);
            float lead=-r.kickOff*side;
            if(!r.reach.high&&r.reach.left>0)lead*=1.f-2.f*ease(-.453f,.544f,a.gap);
            float gather=std::max(flight.gather,.644f*ease(-7,-19,flight.rise));
            float swing=ease(.094f,.549f,flight.age);
            float wind=ease(.021f,.196f,flight.age)*ease(.545f,.193f,flight.age)*
                       ease(-.89f,4.23f,flight.rise);
            float split=lerp(.375f,.203f,swing)*lerp(.22f,1.f,ease(0,7,r.speed()));
            float d=lead*split+.192f*swing-.093f*liftOff;
            float lift=.265f+.192f*liftOff+lead*.071f+.061f*sinf(6*flight.age+lead);
            // Recover the trailing heel first, then bring both feet
            // through under the pelvis to prepare for the landing.
            d+=lead*.113f*wind;
            lift+=wind*(lead>0?.061f:.157f);
            d=lerp(d,lead*.165f+.057f,gather);
            lift=lerp(lift,lead>0?.105f:.267f,gather);
            V ankle=r.p+y*(lift-r.takeoff.lower)+x*side*(.129f+.039f*swing)+f*d;
            float angle=(-.648f+lead*.433f+.282f*swing+(lead<0?-.397f:.192f)*wind)*(1.f-gather);
            l.toward(ankle,rotate(f,x,angle),rotate(y,x,angle),air);
            if(r.takeoff.sole.fixed&&lead>0){
                // Drive the free knee through without dropping its heel
                // next to the loaded shoe first.
                const auto& jump=r.takeoff;
                float meet=ease(.216f,.901f,r.wallSoon);
                float step=ease(.006f,jump.lift+.036f-.051f*meet,jump.age);
                float ahead=jump.age-jump.lift;
                float stroke=ease(-.046f-.044f*meet,.048f-.052f*meet,ahead);
                float support=ease(.0f,.052f,jump.age)*ease(.229f,.116f,ahead);
                float arc=ease(.014f,.142f,ahead)*ease(.252f,.153f,ahead);
                float a=lerp(.36f,1.206f+.263f*meet,step)+.162f*arc;
                float b=lerp(-1.836f,-.401f+.264f*meet,stroke)+.179f*arc;
                V shoe=l.root+rotate(-y,x,a)*thigh+rotate(-y,x,b)*shin;
                // A diagonal push carries the standing shoe under the
                // hip. Open the free knee around it while the toe is down.
                float crossStep=dot(jump.sole.at-r.p,x)*side;
                shoe+=x*(side*.104f*ease(-.124f,.041f,crossStep)*jump.contact());
                float ankle=lerp(-1.176f,-.206f,stroke)+.833f*meet*stroke;
                l.toward(shoe,rotate(f,x,ankle),rotate(y,x,ankle),support*ease(.075f,.962f,jump.approach));
            }
        }
        if(bound.weight>0&&!contact){
            bool pushing=side==r.kickOff;
            V angle=bound.leg(pushing);
            V origin=r.p-y*r.takeoff.lower;
            V top=rotate(-y,x,angle.x);
            V calf=rotate(-y,x,angle.x-angle.y);
            V foot=l.root+top*thigh+calf*shin+x*(side*.019f);
            float press=bound.arrive*(pushing?1.f-bound.carry:1.f);
            if(press>0){
                // Sweep the shoe back before contact. Its speed relative
                // to the ground should approach zero at the actual plant.
                float eta=std::max(0.f,bound.remaining);
                float k=sat((eta-(bound.stepOff?.881f:.5f)*tick)/.064f);
                float reach=.139f*smooth(k)+.064f*r.speed()*k*sq(1.f-k);
                V mark=path.position(r,0,side)+path.travel*reach;
                V stay=origin+Runner::stanceOffset(f,x,side);
                float moving=ease(.57f,1.44f,r.speed());
                V target=lerp(stay,mark,moving)+y*(sole+std::min(.109f,eta)*.417f);
                // Soft extension keeps the leg off the straight-knee
                // singularity while the shin swings ahead of the hip.
                V d=target-l.root;
                float over=len(d)-.888f;
                target-=norm(d,-y)*(.5f*(over+sqrtf(sq(over)+.000041f)));
                foot=lerp(foot,target,press);
                angle.z*=1.f-press;
            }
            l.toward(foot,rotate(f,x,angle.z),rotate(y,x,angle.z),bound.weight);
        }
        if(r.takeoff.sole.fixed&&r.takeoff.carries(i,r.kickOff)){
            const auto& jump=r.takeoff;
            const auto& pad=side==r.kickOff?jump.sole:jump.other;
            float release=jump.other.fixed?sat(jump.lift/.21f)*ease(.55f*jump.lift,jump.lift,jump.age):
                                            jump.extend();
            V axis=norm(cross(pad.along,pad.normal),x);
            V pivot=pad.at+pad.along*.148f;
            float trail=dot(l.root-pivot,pad.along);
            float roll=lerp(jump.roll,std::max(jump.roll,.957f),release);
            // A late jump can begin halfway through heel lift.
            // Spread the extra roll over the hip's remaining travel.
            if(!r.leap.stepOff)roll=std::max(roll,1.143f*ease(.063f,.568f,trail));
            V along=rotate(pad.along,axis,-roll);
            V soleN=rotate(pad.normal,axis,-roll);
            float leave=std::max(0.f,jump.age-jump.lift);
            V heel=pivot-along*.148f+soleN*sole;
            heel+=pad.normal*(leave*(3.87f+ease(0,.032f,leave)*2.713f));
            heel+=pad.along*(leave*ease(.0f,.066f,leave)*3.36f);
            if(leave>0){
                V d=heel-l.root;
                float length=lerp(.889f,.792f,ease(0,.064f,leave));
                heel=l.root+limit(d,length);
            }
            float crossed=side*dot(heel-r.p,x);
            float leaveSide=ease(.105f,-.031f,crossed);
            if(leaveSide>0&&leave>0){
                float release=leaveSide*ease(0,.021f,leave);
                heel+=x*(side*(.102f-crossed)*release);
            }
            l.toward(heel,along,soleN,jump.contact());
        }
        float sweep=0;
        if(a.grip>.001f){
            if(r.reach.high){
                clamber(r,a,l,side,legPole);
            }else{
                if(a.step>0)stepVault(r,a,l,legPole,side);
                float carry=r.reach.left>0?ease(.0f,.817f,a.grip):r.vaultSupport(a.gap);
                sweep=carry*(1.f-a.step);
                if(sweep>0)sweepRail(a,l,legPole,side,sweep);
            }
        }
        if(r.spring>0&&side!=r.reach.lead){
            float pressure=ease(.208f,.281f,r.spring);
            float tip=-1.133f*ease(.308f,.251f,r.spring);
            V pivot=r.reach.hand+r.reach.stepOn;
            V toe=rotate(r.reach.dir,r.reach.edge,tip);
            V n=rotate(y,r.reach.edge,tip);
            l.toward(pivot+n*sole-toe*.148f,toe,n,pressure);
        }
        if(r.skid>.001f)SlideMotion(r,f).leg(r,l,side,legPole);
        if(r.seated>.001f&&r.seat.stair()){
            auto& rail=r.seat;
            bool lead=side>0;
            V away=norm(cross(y,rail.heading()),-x);
            float load=rail.spread(.109f)+rail.load*.592f;
            float leave=rail.release;
            float cast=(lead?.864f:1.17f)+.109f*rail.bank-.386f*leave;
            V toe=rotate(f,y,cast);
            V lateral=norm(cross(toe,y),x);
            float forward=lead?.382f:.089f;
            float over=lead?.518f:.433f;
            float down=(lead?.372f:.584f)+.121f*rail.incline;
            forward+=load*(lead?.061f:-.021f)+rail.bank*.063f;
            down-=load*(lead?.131f:.082f);
            V boot=l.root+f*forward+away*over-y*down;
            V exit=l.root+away*(lead?.342f:.311f)+f*(lead?.287f:-.134f)-y*(lead?.611f:.716f);
            float pitch=lerp((lead?.178f:.067f)+.111f*load,-.223f,leave);
            l.toward(lerp(boot,exit,leave),rotate(toe,lateral,pitch),rotate(y,lateral,pitch),r.seated);
            legPole=lerp(legPole,toe+lateral*(side*.127f)+y*.438f,r.seated);
        }else if(r.seated>.001f){
            V across=norm(cross(r.seat.heading(),y),x);
            // Keep a foot each side. The low foot leads, the other
            // knee stays bent ready for the push off the end.
            float load=side*r.seat.bank;
            V boot=l.root+r.seat.heading()*((side>0?.622f:.327f)-.111f*load)
                   -y*((side>0?.218f:.401f)-.063f*load)+across*((.143f+.049f*load)*side);
            auto& rail=r.seat;
            float lift=rail.spread(.098f)+rail.load*.763f;
            boot+=f*(side>0?.065f:-.036f)*lift+y*(side>0?.095f:.057f)*lift;
            // Bring the feet back beneath the hips before the drop to
            // the street. Keep each boot clear of its side of the post.
            V exit=l.root+rotate(f,y,rail.steer)*(side>0?.27f:-.016f)
                +across*(side*.174f)-y*(side>0?.573f:.702f);
            boot=lerp(boot,exit,rail.release);
            float toe=lerp((side>0?.24f:.019f)+.113f*lift,-.147f,rail.release);
            l.toward(boot,rotate(f,x,toe),rotate(y,x,toe),r.seated);
            legPole=lerp(legPole,f+across*(side*.411f)+y*.418f,r.seated);
        }
        if(fabsf(r.lean)>.001f){
            V n=r.wallN;
            V high=norm(reject(y,n),y);
            V along=norm(cross(high,n))*sign(dot(cross(high,n),f));
            // The inside knee folds high, close to the wall. Let the
            // outside leg recover below it, clear of the loaded thigh.
            bool inside=r.lean*side>0;
            float peel=ease(.151f,.464f,t)*ease(.976f,.662f,t);
            float chamber=ease(.173f,.382f,t)*ease(.862f,.53f,t);
            float forward=.363f-std::min(.985f,t*4.83f)+1.169f*ease(.312f,.831f,t)
                         -.184f*ease(.875f,1.f,t);
            float lift=(inside?.448f:.241f)+(inside?.124f:.098f)*chamber;
            V contact=r.p-y*r.takeoff.lower+along*forward+high*lift;
            float clearance=sole+peel*(inside?.136f:.404f);
            contact+=n*(clearance-dot(contact-r.wallPoint,n));
            float w=ease(.076f,.754f,fabsf(r.lean));
            if(!r.wall&&!inside)w*=ease(.44f,.891f,fabsf(r.lean));
            if(r.grounded)w*=(1.f-r.soles[i].weight)*ease(.43f,.917f,fabsf(r.lean));
            V toe=norm(along+high*.19f);
            toe=rotate(toe,n,-r.wallSide*.928f*chamber);
            l.toward(contact,toe,lerp(n,high,peel*.67f),w);
            V lane=along+(inside?high*.18f-n*.291f:n*.546f-high*.227f);
            legPole=lerp(legPole,lane,w);
        }
        if(!r.scramble.active&&len2(wallOut)>.9f&&side!=r.kickOff&&r.wallSoon>.32f){
            // Raise the free knee into the pressure step before the
            // palm lands. Keep the outgoing shoe on the pavement.
            float gap=dot(l.root-wallAt,wallOut);
            float gather=ease(1.092f,.56f,gap)*ease(.32f,.87f,r.wallSoon);
            V toe=norm(reject(-wallOut,y),f);
            V across=norm(cross(toe,y),x);
            V point=l.root+toe*.341f-y*.39f+across*(side*.066f);
            l.toward(point,rotate(toe,across,.627f),rotate(y,across,.627f),gather);
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float trail=-side*r.kickOff*sinf(r.scramble.age*19.51f);
            V toe=l.root-y*(.523f+.116f*trail)+x*side*.071f;
            toe+=out*(.181f+.186f*std::max(-trail,0.f)-dot(toe-r.scramble.contact,out));
            float roll=.731f-.155f*trail;
            V along=norm(reject(-out,y),f);
            V across=norm(cross(along,y),x);
            float wall=r.ascent*(1.f-ease(.029f,.811f,a.grip));
            l.toward(toe,rotate(along,across,roll),rotate(y,across,roll),wall);
            legPole+=x*(side*.327f*wall);
        }
        if(r.swing>.001f||(r.grip.overhead&&r.grip.lock>0)){
            const auto& g=r.grip;
            float lead=-r.kickOff*side;
            float bend,shinAngle,pitch,weight;
            V sweep,drift{};
            if(g.overhead){
                // Fold the heels under the bar. The thighs lead the
                // kick and the shins open as the hips pass the bottom.
                weight=g.hang(r.swing);
                float pump=ease(-.448f,.521f,g.angle);
                float whip=ease(-.202f,.786f,g.angle);
                bend=lerp(.579f+.679f*lead,1.336f+.084f*lead,pump);
                shinAngle=lerp(-1.003f+.423f*lead,.713f+.129f*lead,whip);
                pitch=lerp(-.986f+.297f*lead,-.149f+.039f*lead,whip);
                sweep=g.along;
            }else{
                // Keep the knee that led the jump in front. The heel
                // of the takeoff foot floats wide of the upright.
                weight=r.swing;
                float turn=ease(.0f,.196f,g.age);
                V away=g.lock>0?-g.inward():norm(reject(r.p-g.pivot,y),x*-g.hand);
                sweep=norm(cross(y,waist),f);
                bend=lead>0?1.246f+.252f*turn:.047f+.564f*turn;
                shinAngle=lead>0?-.38f+.096f*turn:-1.224f+.471f*turn;
                drift=away*(turn*(.211f-.062f*lead));
                pitch=-.768f+.417f*lead+.163f*turn;
            }
            V axis=norm(cross(sweep,y),x);
            V reach=rotate(-y,axis,bend)*thigh+rotate(-y,axis,shinAngle)*shin;
            V tuck=l.root+reach+axis*(side*.048f)+drift;
            legPole=lerp(legPole,rotate(-y,axis,bend),weight);
            l.toward(tuck,rotate(sweep,axis,pitch),rotate(y,axis,pitch),weight);
        }
        auto& pad=r.soles[i];
        if(pad.weight>0&&(pad.surface==Support::Wall||pad.surface==Support::Climb)){
            V point=pad.at+pad.normal*sole;
            if(pad.surface==Support::Climb){
                V ahead=-pad.normal;
                V across=norm(cross(ahead,pad.along),x);
                float force=ease(.513f,.847f,dot(l.root-pad.at,y));
                float pitch=.743f-.381f*force;
                V toe=rotate(ahead,across,pitch),soleN=rotate(pad.along,across,pitch);
                point=pad.at+soleN*sole-toe*.216f;
                float touch=pad.weight*ease(.894f,.786f,len(l.root-point));
                l.toward(point,toe,soleN,touch);
            }else{
                float plant=pad.weight;
                if(!r.wall)plant*=ease(.64f,.993f,fabsf(r.lean));
                l.toward(point,pad.along,pad.normal,plant);
            }
        }
        V sagittal=norm(cross(x,l.end-l.root),f);
        float lateral=sat(a.load+r.ascent+fabsf(r.lean)+r.skid);
        if(r.reach.high)lateral=std::max(lateral,ease(.0f,.879f,a.grip));
        V hingePole=norm(lerp(sagittal+x*(side*.084f),legPole,lateral),f);
        if(dot(l.end-l.root,y)>-.14f)
            hingePole+=x*(side*ease(-.14f,.18f,dot(l.end-l.root,y))*(r.reach.high?.022f:.596f));
        hingePole=lerp(hingePole,legPole,sweep);
        if(side!=r.slideLead&&r.skid>.351f){
            float fold=ease(.458f,.705f,r.skid)*(1.f-r.slideRise()*(1.f-r.slideStop()));
            hingePole=lerp(hingePole,legPole,fold);
        }
        if(side!=r.slideLead&&r.slideStop()>0)
            hingePole=lerp(hingePole,legPole,r.slideStop());
        if(side==r.slideLead&&r.skid>.339f){
            // Let the thigh turn with the rolled heel. The knee
            // must open in the plane in which the shoe points.
            V axle=cross(l.along,l.normal);
            V aim=norm(cross(axle,l.end-l.root),hingePole);
            float roll=ease(.36f,.636f,r.skid);
            hingePole=lerp(hingePole,aim,roll*.89f);
        }
        if(r.grounded&&pad.surface==Support::Floor&&pad.fixed&&pad.weight>.01f){
            l.toward(ankle,shoe,normal,pad.weight);
            // Follow through to the ground on the landing foot while the
            // free leg is still finishing its flight.
            float load=pad.weight*ease(.061f,.117f,r.strike)*ease(.148f,.039f,t);
            l.toward(pad.at+pad.normal*sole,pad.along,pad.normal,load);
            // An accelerating stride can reach toe-off before the regular
            // cycle. Roll farther onto the ball until the knee can extend.
            V pivot=pad.at+pad.along*.148f;
            if((r.slideDepth>.421f||r.slide)&&side!=r.slideLead){
                // Roll onto the ball as the chest passes over this foot.
                // Hips are still low here, so a flat heel would force
                // the ankle to take the full bend of the knee.
                float pivotLoad=(r.slide?ease(.06f,.365f,r.skid):ease(.38f,.763f,r.slideDepth))*pad.weight;
                V axis=norm(cross(pad.along,pad.normal),x);
                float pitch=-.943f*ease(-.585f,.125f,dot(l.root-pivot,pad.along));
                V toe=rotate(pad.along,axis,pitch),n=rotate(pad.normal,axis,pitch);
                if(!r.slide||dot(l.along,pad.normal)>dot(toe,pad.normal)){
                    V old=l.end+l.along*.148f-l.normal*sole;
                    l.aim(lerp(l.along,toe,pivotLoad),lerp(l.normal,n,pivotLoad));
                    l.end=lerp(old,pivot,pivotLoad)-l.along*.148f+l.normal*sole;
                }
            }
            rockHeel(l,pad,thigh+shin-.004f);
        }
        if(r.leap.active&&!r.grounded&&duck>0){
            // A tucked jump still has to unfold onto both shoes. Meet
            // the wider squat stance while the legs are unloaded.
            float brake=duck*ease(.186f,.013f,r.leap.remaining)*ease(2.73f,.364f,r.speed());
            V place=r.p+Runner::stanceOffset(f,x,side,duck);
            V toe=norm(f+x*(side*(.114f+.158f*duck)),f);
            l.toward(place+y*sole,toe,y,brake);
        }
        if(vertical.weight>0){
            float air=ease(.0f,.131f,vertical.t)*ease(.622f,.512f,vertical.t);
            float point=ease(-.053f,.006f,vertical.t)*ease(.687f,.588f,vertical.t);
            float roll=vertical.hip.z+point*side*.041f;
            V face=norm(f+x*(side*.114f),f);
            V axis=norm(cross(face,y),x);
            V pivot=r.p-y*r.takeoff.lower+Runner::stanceOffset(f,x,side)+face*.148f;
            V toe=rotate(face,axis,roll),n=rotate(y,axis,roll);
            V target=pivot-toe*.148f+n*sole;
            // Carry the ankle out of the push. Blending positions
            // directly would shorten the leg, then re-extend it as the
            // toe clears the floor.
            V lift=l.root-y*.898f-f*(.119f-.018f*side)+x*(side*.062f-.034f);
            V axisToFoot=lerp(target,lift,air)-l.root;
            float extend=ease(-.001f,.011f,vertical.t);
            float settle=ease(.436f,.627f,vertical.t);
            float reach=thigh+shin-.0034f-(.018f+.003f*side)*sq(settle);
            float keep=lerp(len(axisToFoot),reach,extend*ease(.625f,.593f,vertical.t));
            V ankleGoal=l.root+norm(axisToFoot,-y)*keep;
            float span=r.verticalJump.duration/Runner::StandingJump::air;
            if(span<1&&vertical.t>0&&vertical.t<Runner::StandingJump::air){
                float rise=Runner::StandingJump::arc(vertical.t)*sq(span);
                float lift=std::max(0.f,dot(target-ankleGoal,y)-rise*.56f);
                ankleGoal+=y*lift;
            }
            // A turn in the air first changes which shoe reaches for
            // the floor. Keep the arms in their arc through touchdown.
            float split=ease(.135f,3.39f,r.speed());
            if(r.verticalJump.airborne)split*=ease(.049f,.224f,vertical.t);
            float w=vertical.weight*(1.f-split);
            if(r.takeoff.sole.fixed)w*=1-r.takeoff.contact();
            if(pad.fixed)w*=1-pad.weight;
            l.toward(ankleGoal,toe,n,w);
            hingePole=lerp(hingePole,f+x*(.119f*side),w);
        }
        l.bend(hingePole,thigh,shin);
    }
    void arm(const Runner& r,Scene scene,const Transfer& a,int i,float run,float air,float crouch,float clock){
        Limb& l=arms[i];
        float side=i?1.f:-1.f;
        float jump=r.jumpDrive();
        run=std::max({run,r.stepping,ease(0.f,.175f,jump)});
        V spine=norm(chest-pelvis,y);
        V down=norm(reject(spine,f),y);
        V across=norm(cross(f,down),x);
        auto stroke=ArmStroke::run(r,f,down,side,clock);
        float shoulder=dot(stroke.upper,f)*run;
        float breath=.005f*sinf(2.12f*clock+side*.863f);
        l.root=chest+shoulders*(side*.193f)+y*(breath+.017f*shoulder)+f*(.019f*shoulder);
        V upper=stroke.upper*humerus;
        V lower=stroke.lower;
        float coast=r.brakeLoad*ease(4.76f,.21f,r.speed());
        float follow=coast*ease(.83f,.079f,r.stepping);
        float drift=follow*(.086f*side*sinf(r.stride+.41f)-.049f);
        V hang=l.root+f*(.045f+.014f*side+breath+drift)+x*side*(.081f+breath+.073f*follow)
             -down*(.614f-.002f*side-.047f*follow);
        l.end=lerp(hang,l.root+upper+lower*forearm,run);
        // Let the forearm swing out a little as it passes the belt.
        // The hand can cross towards the centre again in front.
        V out=across*side;
        float through=ease(.426f,.105f,fabsf(dot(l.end-pelvis,f)))*ease(.176f,.431f,dot(l.root-l.end,y));
        float free=std::max(0.f,.253f+.058f*run-dot(l.end-pelvis,out));
        l.end+=out*(through*free);
        // On a short backswing the elbow passes close to the belt.
        // Give the free arm room for the sleeve, on both sides of
        // the hanging position, before solving for its bend plane.
        if(!r.wall&&r.reach.left<=0&&r.skid<=0&&r.grounded&&!r.palms[i].fixed){
            float low=ease(.238f,.53f,dot(l.root-l.end,y));
            float drift=ease(.31f,.072f,fabsf(dot(l.end-pelvis,f)));
            l.end+=out*(.036f*low*drift);
        }
        // A runner close to a wall shortens the backswing and keeps
        // the hand above the leg as the outside knee comes through.
        if(through>0&&r.grounded&&crouch<.4f){
            auto wall=ray(l.root,out,.302f,scene);
            if(wall&&dot(wall.normal,out)<-.71f){
                float tuck=ease(.292f,.139f,wall.t)*through*ease(.39f,.06f,crouch);
                l.end+=(y*.275f+f*.037f)*tuck;
            }
        }
        l.aim(lerp(-y+f*.093f+x*side*.04f,stroke.fingers,run),lerp(x*side+f*.19f,stroke.back,run));
        l.open=lerp(.769f+breath*2.1f,stroke.open,run);
        V pole=-f*.91f+x*side*.32f-y*.45f;
        float press=0;
        air*=1.f-jump;
        float freeRun=ease(0,.963f,run)*(1-air);
        if(air>.001f){
            float rise=ease(-4.6f,7.4f,flight.rise);
            float split=r.kickOff*side;
            float fall=ease(-3.f,-13.f,flight.rise);
            float gather=flight.gather;
            float lead=split*lerp(.277f,.404f,rise)*ease(.98f,.239f,flight.age);
            float push=ease(.023f,.162f,flight.age)*ease(.521f,.237f,flight.age)*flight.spread;
            float fan=.113f+.216f*(1.f-rise)+.139f*fall+push*(.181f-.047f*split);
            float surge=ease(.019f,.163f,flight.age)*ease(.414f,.189f,flight.age)*rise;
            surge*=.62f;
            float fore=.061f+lead+.062f*fall+(split>0?-.082f:-.123f)*surge;
            float high=-.305f+.223f*rise+.165f*split*rise+.32f*fall;
            high+=surge*(split>0?.128f:-.034f)+push*(.081f+.062f*split);
            // Unfold the trailing arm behind the hip, then let it
            // sweep low on the way back towards the landing.
            float trail=std::max(0.f,-split)*ease(.244f,.382f,flight.age)*ease(.789f,.48f,flight.age);
            high-=.162f*trail;
            fore+=.071f*trail;
            V spread=l.root+x*side*fan+f*fore+y*high;
            V arrive=l.root+x*side*(.273f-split*.077f)+f*(.094f+.176f*split)-y*(.267f-.071f*split);
            V reach=lerp(spread,arrive,gather);
            V fingers=f*(.46f+lead)+x*side*(fan-.27f)+y*(high+lead-.088f+surge*.168f);
            V n=lerp(x*side+y*.116f,y+x*side*.412f,sat(1.f-rise+gather));
            l.toward(reach,fingers,n,air);
            l.open=lerp(l.open,.734f+.141f*fall+.106f*gather,air);
            pole=lerp(pole,-f*.78f-y*.744f+x*side*.374f,air);
        }
        bool steer=r.verticalJump.airborne&&bound.weight>0&&vertical.weight>0;
        if(bound.weight>0){
            float w=bound.weight;
            V high=norm(chest-pelvis,y);
            V facing=norm(cross(high,shoulders),f);
            bool drive=side==r.kickOff;
            JumpArm swing=bound.arm(drive);
            if(steer){
                swing.leave(vertical.arm(side),vertical.weight,drive);
                w=lerp(w,1.f,vertical.weight);
            }
            auto reach=swing.solve(facing,high,side);
            V socket=chest+reach.socket(facing,high,side);
            V arm=reach.upper*humerus;
            l.root=lerp(l.root,socket,w);
            l.toward(socket+arm+reach.lower*forearm,reach.fingers,reach.back,w);
            l.open=lerp(l.open,reach.open,w);
            upper=lerp(upper,arm,w);
            freeRun=lerp(freeRun,1.f,w);
        }
        // Open the elbow before the rising thigh passes the fingers.
        // The free wrist follows the upper arm around the knee instead
        // of relying on a separation impulse inside the backswing.
        if(r.leap.active&&bound.run>0&&r.takeoff.sole.fixed){
            V outside=x*side;
            float lane=side==r.kickOff?.253f:.378f;
            float wide=ease(.0f,.056f,r.takeoff.age)*ease(.149f,.003f,bound.time);
            float pass=ease(.586f,.291f,fabsf(dot(l.end-pelvis,f)));
            float margin=std::max(0.f,lane-dot(l.end-pelvis,outside));
            float pivot=margin*bound.run*wide*pass;
            l.end+=outside*pivot;
            upper=norm(upper+outside*(pivot*.462f))*humerus;
        }
        if(crouch>.001f){
            SlideMotion(r,f).arm(r,l,side,f,x,crouch,pole,press);
            if(r.skid>.238f&&side==r.slideLead){
                // Reach over the outstretched leg as the opposite
                // palm loads. Open the elbow before the shoulder
                // rolls into the heel-first catch.
                float arc=ease(.551f,.855f,r.skid)*ease(1.075f,.916f,r.skid);
                // On the way back up the ribs are still turned
                // toward the ground. Keep reaching over the thigh
                // until the chest starts to face down the track.
                float carry=ease(.66f,.921f,r.slideDepth)*ease(.24f,.583f,r.skid);
                arc=lerp(arc,std::max(arc,carry),ease(.904f,.686f,r.skid))*(1.f-r.slideStop());
                l.end+=(f*.124f+x*(side*.041f))*arc;
                pole=lerp(pole,norm(shoulders*side-spine*.61f)*.844f,arc*.573f);
            }
        }
        if(vertical.weight>0&&!steer){
            float w=vertical.weight;
            V high=norm(chest-pelvis,y);
            V facing=norm(cross(high,shoulders),f);
            auto reach=vertical.arm(side).solve(facing,high,side);
            V socket=chest+reach.socket(facing,high,side);
            V arm=reach.upper*humerus;
            l.root=lerp(l.root,socket,w);
            l.toward(socket+arm+reach.lower*forearm,reach.fingers,reach.back,w);
            l.open=lerp(l.open,reach.open,w);
            upper=lerp(upper,arm,w);
            freeRun=lerp(freeRun,1.f,w);
        }
        // The outside arm opens once over several footfalls. The hand
        // trails the elbow as the shoulders turn out from the wall, then
        // leads back towards the first step on the far side.
        if(r.lean*side<-.001f){
            static constexpr MotionKey sweep[]={
                {0,     {.163f, .049f, .411f}}, {.106f,{.239f,-.105f, .424f}},
                {.211f, {.314f,-.343f, .189f}}, {.334f,{.422f,-.351f,-.142f}},
                {.506f, {.481f,-.135f,-.332f}}, {.672f,{.519f,-.034f,-.314f}},
                {.855f, {.584f, .006f,-.156f}}, {1.033f,{.553f, .067f, .143f}},
                {1.208f,{.427f, .084f, .327f}}, {1.532f,{.415f,-.169f, .312f}}
            };
            float w=ease(.021f,.747f,fabsf(r.lean));
            float t=r.wallAge();
            V n=norm(reject(r.wallN,y),x*side),along=norm(cross(n,y),f)*-side;
            V arc=MotionKey::sample(sweep,t);
            float wide=ease(.14f,.517f,t)*ease(1.389f,.921f,t);
            V reach=n*arc.x+y*arc.y+along*arc.z;
            V fingers=norm(reach+along*.235f+y*(.217f-.131f*wide));
            l.toward(l.root+reach,fingers,y+along*.153f+n*(.831f-.674f*wide),w);
            pole=lerp(pole,elbowPlane(l,side,.315f+.34f*wide),w);
            freeRun*=1.f-w;
            l.open=lerp(l.open,.621f+.259f*wide,w);
        }
        // Uncurl the inside hand before the first stride on a wall.
        // At running speed a palm plant lasts only a few ticks.
        if(!r.grounded&&!r.wall&&(flight.age<.87f||dot(r.v,y)<-.41f)&&r.wallLock<=0.f&&r.reach.left<=0&&!r.grip.active&&!r.scramble.active&&r.speed()>3.2f){
            V run=norm(reject(r.v,y),f);
            V cast=norm(x*side+run*.763f,x*side);
            auto sideWall=ray(l.root,cast,1.574f,scene);
            // A wall can come up under a falling hand. Gather the
            // sleeve while the hip is passing the lip so the elbow
            // is still free to flex when the shoulder arrives.
            bool falling=false;
            if(dot(r.v,y)<-.41f){
                V hip=r.p+y*.638f;
                auto lip=ray(hip,x*side,.829f,scene);
                if(lip&&dot(lip.normal,x)*side<-.636f&&fabsf(dot(lip.normal,y))<.31f&&
                   lip.hit->kind!=Kind::Rail&&lip.hit->kind!=Kind::Lamp){
                    sideWall=lip;falling=true;
                }
            }
            if(sideWall&&(falling||dot(sideWall.normal,x)*side<-.766f)&&fabsf(dot(sideWall.normal,y))<.31f){
                V n=sideWall.normal;
                // A jump past a second wall can end beside it. Release
                // the reaching arm into the landing before touchdown.
                float weight=ease(1.574f,.693f,sideWall.t)*ease(.87f,.653f,flight.age)*
                             ease(.816f,.029f,flight.gather);
                if(falling)weight=std::max(weight,ease(.826f,.446f,sideWall.t));
                V along=norm(reject(run,n),f);
                V touch=l.root+along*.342f-y*.084f;
                float gap=dot(touch-sideWall.point,n);
                touch+=n*std::max(-.234f,.124f-gap);
                l.toward(touch,along*.33f+y,n,weight);
                l.open=lerp(l.open,.95f,weight);
                pole=lerp(pole,n*.211f-y*.875f-along*.906f,weight);
                press=std::max(press,weight);
            }
        }
        auto& hand=r.palms[i];
        if(r.lean*side>.001f){
            float w=r.wall?1.f:sat(fabsf(r.lean));
            Runner::WallStroke stroke(r);
            float t=stroke.time,off=t-stroke.span;
            V n=r.wallN,along=stroke.along;
            // Plant before the shoulder passes the wrist. Push away from
            // the wall and swing the bent arm forward for the next catch.
            float sweep=ease(.031f,Runner::wallCycle-.021f-stroke.span,off);
            float lift=ease(.0f,.108f,off)*ease(Runner::wallCycle,Runner::wallCycle-.116f,t);
            float reach=ease(-.012f,.057f,t)*ease(.26f,.098f,t);
            float wind=ease(.244f,.387f,t)+ease(.094f,.016f,t);
            // Draw the shoulder blade back as the hand takes a rising
            // catch. Otherwise the upper arm is forced against the wall.
            float brace=ease(.0f,.028f,t)*ease(.116f,.049f,t);
            l.root+=(along*(.026f*wind-.108f*reach)+n*(.052f*brace*r.takeoff.lower))*w;
            V handAt=stroke.reach(r)+n*palm;
            V through=r.p-y*r.takeoff.lower+stroke.high*(1.377f-.127f*lift)
                     +along*(.078f+.379f*sweep-.048f*lift*(1.f-sweep));
            through+=n*(palm+.17f*lift-dot(through-r.wallPoint,n));
            handAt=lerp(handAt,through,ease(-.012f,.009f,off));
            V fingers=norm(lerp(stroke.fingers(),along*.661f+stroke.high*.778f,lift));
            l.toward(handAt-fingers*.061f,fingers,n,w);
            l.open=lerp(l.open,1,w);
            pole=lerp(pole,n*.19f-y*.662f-along*1.69f,w);press=w;
        }
        if(r.gatherLow>.004f&&r.grounded&&r.reach.left<=0){
            float lead=r.gatherHand*side;
            float gather=r.gatherLow*(.83f+.122f*lead)*ease(.178f,.0f,r.skid);
            V across=x*side;
            V loose=l.root+f*(.449f+.075f*lead)+across*.093f-y*(.292f+.078f*lead);
            l.toward(loose,f-y*(.14f+.063f*lead),across*.43f+y,gather);
            l.open=lerp(l.open,.803f,gather);
            pole=lerp(pole,across*.439f-y*.627f-f*.265f,gather);
        }
        if(r.wallSoon>.005f){
            // Drive the trailing arm through first. Let the elbow hang
            // below the wrist while the fingers reach for the wall.
            float k=r.wallSoon;
            float sideBeat=side*r.kickOff;
            V at=l.root+f*(.457f-.115f*k)+y*(.214f+.048f*sideBeat)+x*(.098f*side);
            V reach=y*.936f+f*.317f+x*(side*.13f);
            if(r.seekingLip()||(r.scramble.used&&r.reach.high&&r.reach.left>0)){
                float lift=ease(.248f,.489f,r.scramble.age);
                at+=y*((.197f-.037f*sideBeat)*lift);
            }
            if(r.grounded&&r.reach.left<=0&&r.held<=0&&r.buffer<=0){
                at=l.root+f*(.387f-.097f*k)+y*(.079f*side-.109f)-x*(.061f*side);
                reach=y+f*.317f;
            }
            l.toward(at,reach,-f+y*.147f,k);
            l.open=lerp(l.open,.972f,k);
            pole=lerp(pole,-y*.752f-f*.416f+x*(side*.404f),k);
            press=std::max(press,k*.47f);
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float step=sinf(r.scramble.age*19.51f)*(-r.kickOff*side);
            float lift=ease(.247f,.447f,r.scramble.age);
            V touch=l.root+y*lerp(.246f+.19f*step,.409f+.054f*side,lift)+x*side*.099f;
            touch+=out*(.056f-dot(touch-r.scramble.contact,out));
            if(r.scramble.active){
                auto face=ray(r.p+y*.29f,-out,.829f,scene);
                auto pad=fitPad(face,touch,.056f);
                if(pad&&len2(touch-pad.point)<sq(.43f))touch=pad.point+pad.normal*.074f;
                else touch+=out*.112f;
            }
            l.toward(touch,y+x*side*.126f,out,r.ascent);
            l.open=lerp(l.open,.98f,r.ascent);
            pole+=x*side*(.617f*r.ascent);
            press=std::max(press,r.ascent);
        }
        if(hand.weight>.001f&&(hand.surface==Support::Climb||(hand.surface==Support::Wall&&hand.fixed))){
            // On narrow posts the palms are staggered. Roll the
            // knuckles round each side rather than stacking the wrists.
            V across=norm(cross(y,hand.normal),x)*side;
            float wrap=hand.surface==Support::Climb&&(r.grounded||(r.reach.high&&r.reach.left>0))?
                        ease(.215f,.035f,dot(hand.at-r.p,across)):0.f;
            V back=norm(hand.normal+across*(.69f*wrap));
            V point=hand.at+back*palm-hand.along*.061f;
            if(r.scramble.active&&hand.surface==Support::Climb){
                V spine=norm(chest-pelvis,y),front=norm(cross(spine,shoulders),f);
                float high=ease(.213f,.394f,dot(point-l.root,spine));
                l.root-=front*(.057f*high*hand.weight);
            }
            if(r.grounded&&hand.surface==Support::Climb){
                // Meet a wall with some space in front of each shoulder.
                // A compressed landing can otherwise carry the shoulder
                // under and beyond its wrist as the upper body straightens.
                float gap=dot(l.root-point,hand.normal);
                l.root+=hand.normal*(std::clamp(.239f-gap,0.f,.176f)*hand.weight);
            }
            V d=point-l.root;
            // The collarbone follows a high or receding brace. Keep the
            // palm fixed without lengthening either segment of the arm.
            l.root+=limit(d-limit(d,.607f),.088f)*hand.weight;
            l.toward(point,hand.along,back,hand.weight);
            if(hand.fixed&&(hand.surface==Support::Wall||r.grounded))l.aim(hand.along,back);
            l.open=lerp(l.open,1-.319f*wrap,hand.weight);
            pole=lerp(pole,norm(pole-hand.along*1.84f,pole),hand.weight);
            press=std::max(press,hand.weight);
        }
        if(a.grip>.001f){
            float w=a.grip;
            bool plant=(r.reach.high||side==r.reach.lead)&&hand.surface==Support::Ledge;
            if(plant){
                V at=hand.at+hand.normal*palm-hand.along*.061f;
                bool lead=side==r.reach.lead;
                float t=a.progress;
                float away=r.reach.high?r.reach.release(i):ease(.118f,-.251f,a.gap);
                V trail=l.root+r.reach.edge*(side*.193f)-r.reach.dir*.337f-y*.369f;
                float pass=away*ease(-1.95f,-.629f,a.gap);
                if(r.reach.high){
                    // A high catch lands on the fingertips. Walk each
                    // hand onto its palm in turn as the chest goes over.
                    at+=r.reach.rollPalm(i,hand.normal);
                    if(r.palms[1-i].surface==Support::Climb){
                        float post=ease(.0f,.073f,t)*ease(.496f,.203f,t);
                        l.root+=(r.reach.out()*.068f-r.reach.edge*(side*.04f))*post;
                    }
                    V forward=-r.reach.out();
                    V sideward=r.reach.edge*side;
                    // Clear the shin before the first shoe crosses
                    // the rim. The other palm carries the last press.
                    float beat=ease(.754f,1.027f,t);
                    float swing=lead?lerp(-.083f,.338f,beat):lerp(.196f,-.236f,beat);
                    float wide=lerp(.235f,.116f,beat);
                    trail=l.root+forward*swing+sideward*wide-y*(.268f+.148f*beat);
                    at+=sideward*(.146f*away);
                    pass=away*ease(1.124f,.979f,t);
                }
                if(r.spring>0){
                    pass*=ease(.208f,.312f,r.spring);
                    away=ease(.316f,.259f,r.spring);
                }
                V relax=r.reach.high?norm(r.reach.dir*.836f-y*.418f,x):r.reach.dir*.46f-y*.819f;
                l.toward(trail,relax,x*side+y*.33f,pass);
                float plantTime=r.reach.high?ease(.0f,.148f,a.progress):ease(2.13f,.611f,a.gap);
                w=ease(.0f,.843f,w)*plantTime*(1.f-away);
                if(r.reach.high){
                    // Reach over the lip before putting weight on it. An
                    // early catch starts with the elbows below the roof.
                    float enter=ease(-.36f,-.173f,dot(l.end-hand.at,hand.along))*ease(.0f,.127f,t);
                    float lift=dot(l.end-hand.at,hand.normal);
                    l.end+=hand.normal*(std::max(.116f-lift,0.f)*enter);
                    if(enter>0)l.aim(lerp(l.along,hand.along,enter),lerp(l.normal,hand.normal,enter));
                }
                V d=at-l.root;
                l.root+=limit(d-limit(d,.612f),.112f)*w;
                l.toward(at+hand.normal*(away*.143f),hand.along,hand.normal,w);
                l.open=lerp(l.open,1,w);
                pole+=x*side*(.843f*w);
                press=std::max(press,w);
            }else{
                if(hand.surface==Support::Climb)w*=1.f-hand.weight;
                V out=l.root+x*side*.294f+f*(.203f-.472f*a.load)-y*(.207f-.286f*a.load);
                if(!r.reach.high){
                    float trail=ease(1.282f,-.277f,a.gap);
                    out+=x*side*((.142f-.059f*trail)*a.load)+y*(.089f*a.load);
                    out+=f*((.076f-.169f*trail)*a.load);
                    pole=lerp(pole,x*side-f*.681f+y*.314f,a.load);
                }
                l.toward(out,f-x*side*.273f-y*.65f,y+x*side*.451f,w);
                l.open=lerp(l.open,.848f,w);
            }
        }
        if(r.brush>0&&side==r.sweep&&press<.87f){
            float w=r.brush*(1-press)*(1-r.reachArm);
            float roll=r.sweepPast;
            V target=l.root+f*(.486f-.174f*roll)+x*side*(.283f*roll-.079f)+y*(.045f+.109f*roll);
            l.toward(target,f*(.468f-.174f*roll)+y+x*side*.59f,-f-x*side*.626f,w);
            l.open=lerp(l.open,.947f,w);
            pole=lerp(pole,-y+x*side*.307f-f*.415f,w);
            press=std::max(press,w*.596f);
        }
        if(r.seated>.001f){
            if(side<0){
                V rest=r.p-y*r.seat.clearance(y)+r.seat.palm();
                V wrist=rest+r.seat.facing(y)*.043f-r.seat.heading()*.061f;
                l.toward(wrist,r.seat.heading(),r.seat.facing(y),r.seated);
                pole=lerp(pole,-x*.713f-f*.824f-y*.103f,r.seated);
                l.open=lerp(l.open,.951f,r.seated);
                press=r.seated;
            }else{
                // Sweep the arm out through the turn, let it fall near
                // the knee and open again as the next pitch takes load.
                auto& rail=r.seat;
                float reach=rail.spread(),drop=rail.settle(),counter=rail.bank;
                float exit=rail.release;
                if(!(rail.mark&Branch))exit=ease(.75f,.927f,rail.line/std::max(.1f,rail.length));
                float flare=ease(.31f,.079f,rail.age)+exit;
                float check=rail.balance;
                V balance=l.root+f*(.317f+.062f*drop+.104f*counter-.112f*check-.127f*flare)
                        +x*(.359f+.092f*reach-.179f*drop-.095f*counter+.207f*check+.107f*flare)
                        +y*(-.153f+.185f*reach-.214f*drop+.229f*check+.147f*flare-.081f*counter);
                if(rail.stair()){
                    // Reach ahead to check rotation, relax the hand
                    // towards the leading knee, then spot the exit.
                    float wrist=rail.spread(.09f),returning=rail.release;
                    float catchTime=ease(.271f,-.016f,rail.age-rail.duration);
                    V stretch=f*(.29f+.142f*wrist+.084f*counter-.037f*drop+.087f*returning)
                             -x*(.196f+.235f*wrist-.041f*drop-.267f*flare-.105f*check-.071f*catchTime)
                             -y*(.22f-.259f*reach+.117f*drop-.207f*check-.144f*returning);
                    balance=l.root+stretch;
                }
                V fingers=f+x*(.412f-.311f*drop)-y*(.112f+.089f*drop-.227f*rail.spread(.071f)+.127f*check);
                l.toward(balance,fingers,y+x*(.237f+.244f*drop),r.seated);
                // As the hand falls towards the thigh the elbow trails
                // the rib cage. Let it move out to check the next dip.
                V trail=x*(.582f+.31f*reach+.234f*check)-y*(.735f-.183f*drop)-f*(.52f+.213f*drop);
                pole=lerp(pole,trail,r.seated);
                l.open=lerp(l.open,.769f+.106f*reach-.247f*drop+.079f*flare,r.seated);
            }
        }
        if(!r.grip.overhead&&r.swing>.001f&&side!=r.grip.hand){
            // Carry the outside arm around with the rib cage. The
            // forearm clears the body before opening into the exit.
            float w=r.swing;
            float turn=ease(.0f,.193f,r.grip.age);
            V front=norm(cross(spine,shoulders),f),out=shoulders*side;
            V upper=norm(out*(.286f+.437f*turn)-spine*.817f-front*(.129f+.542f*turn));
            V fore=norm(front*(.922f-.223f*turn)+spine*(.502f-.697f*turn)+out*(.331f*turn-.272f));
            V wrist=l.root+upper*humerus+fore*forearm;
            // Lift the free hand over the advancing knee on release.
            float lift=4.f*w*(1.f-w)*ease(.095f,.231f,r.grip.age);
            wrist+=y*(.197f*lift);
            l.toward(wrist,fore+y*(.346f*lift),out+spine*(.22f+.21f*turn),w);
            pole=lerp(pole,upper,w);
            l.open=lerp(l.open,.581f+.165f*turn,w);
        }
        if(r.grip.overhead&&r.grip.lock>.135f){
            // The bar is behind us. Let go with the arm extended and
            // carry the hands forward on an arc as the ribs come up.
            float elapsed=r.grip.released();
            float weight=1-ease(.103f,.255f,elapsed);
            float down=ease(.006f,.219f,elapsed);
            V up=norm(chest-pelvis,y),front=norm(cross(up,shoulders),f);
            float angle=-.147f+1.533f*down;
            V direction=norm(up*cosf(angle)+front*sinf(angle)+shoulders*(side*(.063f+.323f*down)));
            V end=l.root+direction*(.606f-.098f*down);
            float tip=.674f+1.171f*down;
            V fingers=up*cosf(tip)+front*sinf(tip);
            V back=-front*cosf(tip)+up*sinf(tip)+shoulders*(side*down);
            l.toward(end,fingers,back,weight);
            l.open=lerp(l.open,.095f+.823f*ease(0,.087f,elapsed),weight);
            pole=lerp(pole,elbowPlane(l,side,1.076f-.847f*down),weight);
        }else if(r.swing>.001f&&(r.grip.overhead||side==r.grip.hand)){
            float w=r.grip.active?1.f:r.swing;
            V hold=r.grip.pivot;
            if(r.grip.overhead)hold+=r.grip.pole*(side*.218f);
            // Release on the tangent. The arm keeps turning with the
            // ribs while the glove falls away from the stationary post.
            bool lettingGo=!r.grip.overhead&&r.grip.lock>0;
            float trail=lettingGo?ease(.0f,.138f,r.grip.released()):0.f;
            if(lettingGo){
                V face=r.grip.inward(),tangent=cross(face,r.grip.pole);
                V reach=face*(r.grip.length-.109f*trail)-tangent*(.117f*trail);
                hold=r.p+reach+y*(dot(hold-r.p,y)-.235f*trail);
            }
            V reach=norm(hold-l.root,y);
            float extended=r.grip.active?0.f:ease(.664f,1.23f,len(hold-l.root));
            if(!r.grip.overhead)extended*=ease(.937f,.449f,r.readyGrip);
            // Wrap around the actual diameter. The hand rolls with the
            // forearm about the bar as the hips pass beneath it.
            V hook,gripFace;
            if(r.grip.overhead){
                float angle=r.grip.angle+.924f;
                hook=rotate(r.grip.along,r.grip.pole,angle);
                gripFace=rotate(y,r.grip.pole,angle);
                V desired=Limb::carry(-y,r.grip.along,norm(hold-l.root,y));
                pole=lerp(pole,desired*.48f+shoulders*side*.844f,w);
            }else{
                // Hook the far shoulder of the upright and wind the
                // forearm around it as the hips travel past the hand.
                V radial=norm(reject(l.root-hold,y),x*-side);
                V tangent=cross(r.grip.pole,radial);
                gripFace=norm(-radial*.373f-tangent);
                hook=norm(cross(gripFace,r.grip.pole),f);
            }
            hook=norm(lerp(hook,reach,extended),y);
            V catchAt=hold+gripFace*r.grip.depth()-hook*.071f;
            V d=catchAt-l.root;
            l.root+=limit(d-limit(d,.614f),.115f)*w;
            l.toward(catchAt,hook,gripFace,w);
            float open=r.grip.overhead?.081f:lerp(.628f,.833f,ease(.052f,.097f,r.grip.radius));
            if(!r.grip.overhead){
                V front=norm(cross(norm(chest-pelvis,y),shoulders),f);
                float forward=dot(l.end-l.root,front);
                float roll=-.179f+1.016f*ease(.139f,.413f,forward);
                pole=lerp(pole,elbowPlane(l,side,roll),w);
            }
            l.open=lerp(l.open,lerp(open,.937f,std::max(extended,trail)),w);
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
        elbow(l,side,pole);
        // The palm may fold farther when it is carrying weight.
        V axis=norm(l.end-l.joint,-y);
        float allowed=lerp(.62f-.323f*air,1.53f,sat(press));
        if(r.skid>0&&side==r.slideLead)allowed=lerp(allowed,.107f,ease(.16f,.536f,r.skid));
        float flex=acosf(std::clamp(dot(axis,l.along),-1.f,1.f));
        if(flex>allowed)l.aim(rotate(axis,norm(cross(axis,l.along),x),allowed),l.normal);
    }
    // Slow the hips just before the wall step. If the standing knee
    // arrives first it has nowhere to bend except across the other leg.
    V wallAt{},wallOut{};
    void approachWall(const Runner& r,Scene scene){
        if(r.scramble.active||r.seekingLip()){
            wallAt=r.scramble.contact;
            wallOut=r.scramble.out;
        }else if(!r.grounded&&!r.wall&&!r.grip.active&&r.reach.left<=0&&
                 r.jumpAge<.54f&&r.speed()>4.31f){
            V run=norm(reject(r.v,y),r.forward);
            auto hit=ray(r.p+y*.638f,run,1.076f,scene);
            if(hit&&dot(hit.normal,run)<-.802f&&fabsf(dot(hit.normal,y))<.217f){
                wallAt=hit.point;
                wallOut=hit.normal;
            }
        }
        V out=wallOut,at=wallAt;
        float meet=r.scramble.active?1.f:ease(.19f,.729f,r.wallSoon);
        if(r.reach.high&&r.reach.left>0&&r.ascent>.01f){
            // The pelvis is still behind the shoulders when the fingers
            // reach the lip. Continue that arc after the wall step.
            out=r.reach.out();
            at=r.reach.lip();
            meet=ease(.197f,.014f,r.reach.phase());
        }
        if(len2(out)<.9f||meet<=0)return;
        auto cushion=[&](V p,float distance){
            float gap=distance-dot(p-at,out);
            return out*(meet*(std::max(0.f,gap)+.043f*sq(sat(1.f-fabsf(gap)/.172f))));
        };
        V hips=cushion(pelvis,.539f);
        V torso=cushion(chest,.397f);
        pelvis+=hips;
        V axis=norm(chest+torso-pelvis,y);
        chest=pelvis+axis*.486f;
        shoulders=norm(reject(shoulders,axis),x);
    }
    void rockHeel(Limb& l,const Footprint& pad,float reach)const{
        if(pad.weight<=.999f||len2(l.end-l.root)<=sq(reach))return;
        V axis=norm(cross(pad.along,pad.normal),x);
        V pivot=pad.at+pad.along*.148f;
        V hip=l.root-pivot;
        float lo=0,hi=std::clamp(atan2f(.148f,sole)+
            atan2f(dot(hip,pad.along),dot(hip,pad.normal)),0.f,1.22f);
        for(int k=0;k<8;k++){
            float angle=(lo+hi)*.5f;
            V ankle=pivot+rotate(pad.normal*sole-pad.along*.148f,axis,-angle);
            if(len2(ankle-l.root)>sq(reach))lo=angle;else hi=angle;
        }
        l.aim(rotate(pad.along,axis,-hi),rotate(pad.normal,axis,-hi));
        l.end=pivot+l.normal*sole-l.along*.148f;
    }
    // A change of gait may move the swing targets while the other
    // shoe is still taking weight. Keep its pivot on the old surface.
    void groundStep(const Runner& r){
        for(int i=0;i<2;i++){
            const auto& pad=r.soles[i];
            if(!pad.fixed||pad.surface!=Support::Floor)continue;
            const auto& s=r.step;
            float side=i?1.f:-1.f;
            const auto& held=r.previousStep.active&&side!=r.previousStep.side&&
                s.distance<s.touch()?r.previousStep:s;
            auto& l=legs[i];
            float t=held.stroke()-(side==held.side?0.f:1.f);
            float roll;
            if(held.gather.fixed&&side==held.side&&held.distance>=held.second()){
                roll=-.491f*ease(held.span+.361f,held.span+.69f,held.distance);
            }else if(t<-.001f){
                float behind=dot(l.root-pad.at,pad.along);
                roll=-.849f*ease(.228f,.627f,behind);
            }else roll=held.rocker(t,side==held.side);
            V axis=norm(cross(pad.along,pad.normal),x);
            if(!s.active){
                // The stride clock has resumed, but the gathered foot
                // may still be on the same board. Keep its toe planted
                // as the heel rises through the return to running.
                float tilt=std::min(0.f,Limb::yaw(pad.along,l.along,axis));
                bool same=held.gather.fixed&&side==held.side&&
                    len2(pad.at+pad.along*.148f-held.gather.at)<sq(.011f);
                roll=same?std::min(tilt,roll):tilt;
            }
            V tip=rotate(pad.along,axis,roll);
            V n=rotate(pad.normal,axis,roll);
            V target=pad.at+(pad.along-tip)*.148f+n*sole;
            V pole=l.joint-l.root;
            l.toward(target,tip,n,pad.weight);
            if(t<0)rockHeel(l,pad,thigh+shin-.009f);
            l.bend(pole,thigh,shin);
        }
    }
    void runningStep(const Runner::RunningStep& s,bool carried=false){
        const StepMotion beat(s);
        float t=beat.phase,w=carried?1.f:beat.blend;
        armSwing=std::max(armSwing,w);
        V pose=beat.trunk();
        carriage=lerp(carriage,beat.carriage(),w);
        V travel=s.travel;
        V wide=norm(cross(travel,y),x);
        V motion=norm(y+travel*tanf(pose.y*rad)-wide*(s.side*sinf(pose.x*rad)));
        V shift=beat.pelvis();
        V hips=rotate(wide,y,-s.side*shift.x*rad);
        V rib=rotate(wide,y,-s.side*pose.z*rad);
        V belt=norm(hips-y*(s.side*tanf(shift.y*rad)));
        V base=s.origin+travel*s.distance;
        V center=base+y*s.hipHeight()-travel*.049f-wide*(s.side*shift.z*.01f);
        // The lead foot swings in as the belt turns, and opens again
        // as the leg straightens. The knee tracks the same arc.
        float inward=s.through*ease(.063f,.348f,t)*ease(.986f,.782f,t);
        std::array<Limb,2> shoes;
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            bool drive=side==s.side;
            bool gathered=s.gather.fixed&&drive&&t>.795f;
            auto& pad=gathered?s.gather:drive?s.push:s.land;
            V hip=center+belt*(side*.095f);
            auto& foot=shoes[i];
            float u=gathered?0.f:drive?t:t-1.f;
            float until=drive?-s.approach-s.distance:s.touch()-s.distance;
            float after=drive?s.distance-s.release:s.distance-s.span-s.runout;
            if(gathered){
                until=s.second()-s.distance;
                after=0.f;
            }
            if(s.gather.fixed&&!drive)after=s.distance-s.span-.282f;
            float load=ease(gathered?.534f:.318f,.003f,until)*ease(.337f,.0f,after);
            float roll=s.rocker(u,drive);
            V axis=norm(cross(travel,pad.normal),wide);
            V front=norm(cross(pad.normal,axis),travel);
            V normal=rotate(pad.normal,axis,roll);
            V along=rotate(front,axis,roll);
            V ankle=pad.at+normal*sole-along*.148f;
            V angles=drive?beat.recovery():beat.leadLeg();
            foot.end=hip+rotate(-y,wide,angles.x)*thigh+rotate(-y,wide,angles.x-angles.y)*shin
                +wide*(side*(drive?.022f:.022f-.047f*inward));
            foot.aim(rotate(travel,wide,angles.z),rotate(y,wide,angles.z));
            if(drive&&t<0)load=ease(.196f,.0f,until);
            if(drive&&!gathered&&after>0)load=ease(lerp(.243f,.172f,beat.leap),0,after);
            foot.toward(ankle,along,normal,load);
            if((gathered||!drive)&&until>0){
                // Bring the sole level on approach. A recovering shoe
                // can cross the near lip before its heel is over the deck.
                V heel=foot.end-foot.normal*sole;
                float gap=dot(heel-pad.at,pad.normal);
                float slope=dot(foot.along,pad.normal);
                gap+=std::min(-.067f*slope,.153f*slope);
                float margin=.051f*ease(.0f,.236f,until);
                float lift=std::max(0.f,margin-gap);
                foot.end+=pad.normal*(lift*ease(.83f,.393f,until));
            }
            // Keep a soft knee in flight. Match the leg to the belt
            // trajectory before the foot reaches the extension limit.
            V delta=foot.end-hip;
            float air=ease(0,.215f,std::max(until,after));
            float extend=drive?ease(.704f,.503f,t)*ease(.158f,.361f,t):ease(.62f,.831f,t);
            float length=lerp(.905f,.884f+.021f*extend,air);
            float excess=len(delta)-length;
            // Just before the toe peels off, an extra centimetre of
            // reach would straighten the knee in a single update.
            // Yield at the hip while the shoe is still bearing weight.
            // Transfer the correction to the ankle on the way out.
            float give=.5f*(excess+sqrtf(excess*excess+.000119f));
            float bearing=load*ease(.121f,.0f,after)*ease(.125f,.0f,until);
            // In a full stride a swinging foot cannot exert a force
            // on the pelvis before contact or after the last toe leaves.
            float gapTime=std::max(until,after);
            bearing*=1.f-s.through*ease(0,.023f,gapTime);
            center-=y*(give*bearing/std::max(.412f,-dot(norm(delta,-y),y)));
            foot.end-=norm(delta,-y)*(give*(1.f-bearing));
            // Keep a little flexion as the leg swings down. The
            // ankle must still be descending on the contact frame.
            if(!drive&&until>0&&s.through>0){
                V swing=foot.end-hip;
                float release=ease(0.f,.031f,until)*ease(.42f,.178f,until);
                float limit=.889f+.003f*ease(.148f,.03f,until);
                float x=len(swing)-limit;
                foot.end-=norm(swing,-y)*(.5f*(x+sqrtf(x*x+.000066f))*s.through*release);
            }
        }
        pelvis=lerp(pelvis,center,w);
        chest=lerp(chest,center+motion*.502f,w);
        balance=norm(lerp(balance,motion,w),motion);
        waist=norm(lerp(waist,belt,w),hips);
        shoulders=norm(lerp(shoulders,norm(rib+y*tanf(beat.shoulderSlope())),w),wide);
        V facing=norm(cross(motion,shoulders),travel);
        V up=norm(cross(shoulders,facing),motion);
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            auto& leg=legs[i];
            leg.root=pelvis+waist*(side*.095f);
            leg.toward(shoes[i].end,shoes[i].along,shoes[i].normal,w);
            float flare=side==s.side?.103f:.103f-.183f*inward;
            leg.bend(norm(lerp(norm(leg.joint-leg.root,f),travel+wide*(side*flare),w),travel),thigh,shin);
            auto& arm=arms[i];
            auto key=beat.arm(facing,norm(lerp(motion,up,.265f)),side==s.side);
            V socket=chest+key.socket(facing,up,side);
            V elbowPoint=socket+key.upper*humerus;
            V tip=elbowPoint+key.lower*forearm;
            arm.root=lerp(arm.root,socket,w);
            V pole=lerp(arm.joint,elbowPoint,w)-arm.root;
            arm.toward(tip,key.fingers,key.back,w);
            arm.open=lerp(arm.open,key.open,w);
            elbow(arm,side,pole);
        }
    }

    void passBarrier(const Runner& r){
        VaultStroke v(r);
        const auto& path=r.reach;
        float t=v.t;
        float recovery=path.recovery();
        float w=path.fast()?ease(.237f,.046f,recovery):ease(.462f,.184f,recovery);
        auto body=v.body(r);
        // Let the unloaded leg and trailing arm travel with the ribs
        // through a change in heading. Interpolating opposite world
        // directions here can fold the body in two for a single frame.
        float turn=Limb::yaw(path.dir,f,y)*ease(.049f,.156f,path.runOut);
        auto pivot=[&](V point){return rotate(point,y,turn);};
        body.axis=pivot(body.axis);
        body.belt=pivot(body.belt);
        body.ribs=pivot(body.ribs);
        V rise=body.axis;
        V center=body.hips;
        float contact=path.contact();
        V brace=body.ribs*(.193f*path.lead);
        V socket=center+rise*.488f+brace;
        auto hand=v.support(r,socket);
        // Share the reach between the shoulder and the torso. Keep the
        // elbow slightly flexed and the heel of the glove on the cap.
        V arm=hand.wrist-socket;
        float length=lerp(.625f,.63f,ease(.066f,.281f,t));
        V shift=limit(arm-norm(arm,-y)*length,.153f)*contact;
        center+=shift*.236f;
        rise=norm(rise*.488f+shift*.618f,rise);
        V feet=cross(path.dir,y);
        float footTime=path.fast()?t+.085f:t;
        float strike=(path.fast()?-.354f:-.528f)*ease(.639f,Reach::catchTime,footTime);
        V landingToe=rotate(path.dir,feet,strike),soleUp=rotate(y,feet,strike);
        V step=path.hand+path.stepOn+soleUp*sole+(path.dir-landingToe)*.148f;
        if(path.descent<=0&&(r.grounded||footTime>.476f)){
            V hip=center+body.belt*(path.lead*.095f);
            // The shoe stops on contact. The hip keeps moving through
            // it before the landing impulse reaches the rest of the body.
            float d=3.381f*(Reach::catchTime-footTime);
            V span=hip-step-y*(.5f*(d+sqrtf(d*d+.0064f)));
            float adjust=ease(.487f,.554f,footTime)*ease(.756f,.658f,footTime);
            float reach=.869f-.006f*ease(.553f,.619f,t);
            center-=limit(span-limit(span,reach),.237f)*adjust;
        }
        pelvis=lerp(pelvis,center,w);
        chest=lerp(chest,center+rise*.488f,w);
        waist=norm(lerp(waist,body.belt,w),x);
        shoulders=norm(lerp(shoulders,body.ribs,w),x);
        carriage=lerp(carriage,body.head,w);
        balance=norm(lerp(balance,rise,.56f*w),y);
        V facing=norm(cross(rise,body.ribs),f);
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            bool near=side==path.lead;
            auto& l=legs[i];
            auto& a=arms[i];
            float legWeight=w;
            V oldKnee=l.joint-l.root;
            V root=pelvis+waist*(side*.095f);
            if(r.grounded){
                float through=path.descent>0?ease(.128f,.019f,recovery):ease(.298f,.149f,recovery);
                legWeight*=near||r.soles[i].fixed?0.f:through;
            }
            if(!r.soles[i].fixed)l.end+=root-l.root;
            l.root=root;
            auto leg=v.leg(near);
            leg.upper=pivot(leg.upper);leg.lower=pivot(leg.lower);
            leg.toe=pivot(leg.toe);leg.sole=pivot(leg.sole);
            V ankle=root+leg.upper*thigh+leg.lower*shin;
            if(path.descent>0&&!path.pushed()&&!r.grounded){
                // The ground moves beneath the last stride. Match the
                // first running step before touchdown, including a turn
                // in the air, and pull the heel back under the hip.
                float left=std::max(0.f,path.descent-path.runOut);
                float load=ease(.179f,.022f,left)*ease(.025f,.144f,path.runOut);
                if(near&&load>0){
                    Footfall stride(r);
                    float k=sat((left-.004f)/.073f);
                    float draw=.097f*smooth(k)+.073f*r.speed()*k*sq(1.f-k);
                    V target=stride.position(r,0,side)+stride.travel*(draw-.002f*r.speed());
                    target+=y*(sole+std::min(left,.11f)*.68f);
                    V step=target-root;
                    target=root+limit(step,.886f);
                    ankle=lerp(ankle,target,load);
                    leg.toe=norm(lerp(leg.toe,stride.travel,load),f);
                    leg.sole=norm(lerp(leg.sole,y,load),y);
                }
            }
            if(near&&!path.fast()&&t<.651f)ankle=v.sweep(ankle);
            if(near&&path.descent<=0&&footTime>.427f&&footTime<.651f){
                float take=ease(.447f,.55f,footTime);
                float left=std::max(0.f,Reach::catchTime-footTime);
                ankle=lerp(ankle,step+y*(left*3.381f),take);
                leg.toe=norm(lerp(leg.toe,landingToe,take));
                leg.sole=norm(lerp(leg.sole,soleUp,take));
                if(r.grounded&&r.soles[i].fixed)legWeight=w*ease(.651f,.618f,footTime);
            }
            V stepPole{};
            float brace=path.gather>0?v.plant(root,near,ankle,leg,stepPole,sole):0.f;
            l.toward(ankle,leg.toe,leg.sole,legWeight);
            V pole=norm(reject(leg.upper,norm(ankle-root)),v.forward);
            if(near&&!path.fast()){
                float across=ease(.101f,.261f,t)*ease(.395f,.296f,t);
                // Leave room between the thighs at maximum flexion. The
                // lower leg folds back toward the hand, below the far knee.
                V aim=v.forward-v.right*(.077f+.275f*across)-y*(.347f*across);
                float through=ease(-.009f,.091f,t)*ease(.553f,.43f,t);
                leg.upper=norm(lerp(leg.upper,aim,through),v.forward);
                pole=norm(reject(leg.upper,norm(ankle-root)),v.forward);
            }
            V bend=lerp(oldKnee,norm(leg.upper+pole*.192f)*thigh,legWeight);
            if(path.fast()){
                // The ankle can come well in front of the hip while
                // reaching down. Aim the patella along the direction
                // of travel instead of projecting the old femur onto
                // the new leg and reversing the hinge at full stretch.
                V line=norm(l.end-root,-y);
                V front=norm(reject(pivot(path.dir)+cross(pivot(path.dir),y)*(.12f*side),line),f);
                float drop=ease(.271f,.381f,t)*w;
                bend=lerp(norm(reject(bend,line),front),front,drop);
                bend=lerp(bend,norm(reject(stepPole,line),front),brace*legWeight);
            }
            l.bend(bend,thigh,shin);

            if(near&&r.grounded&&(path.descent>0||footTime>.614f)&&r.speed()>.9f){
                // The leg that received the full impact peels off the
                // same toe. Blend from that point to the swing arc as
                // the shoe rises, including when the lead step was short.
                float phase=r.footPhase(side);
                float from=Footfall(r).stance;
                float roll=path.descent>0?-.963f*ease(from-.088f,from+.018f,phase):-.706f*ease(.212f,from+.027f,phase);
                V toe=rotate(path.dir,feet,roll),normal=rotate(y,feet,roll);
                V press=path.hand+path.stepOn+normal*sole+(path.dir-toe)*.148f;
                float keep;
                if(path.descent>0){
                    auto& shoe=r.soles[i];
                    press=shoe.at+normal*sole+(shoe.along-toe)*.148f;
                    // Roll on the fixed toe until the thigh carries the
                    // heel forward. Round the change of direction in the
                    // frame of the planted foot, then rejoin the run.
                    float distance=dot(root-press,shoe.along);
                    float back=distance-.642f;
                    float lift=std::max(0.f,distance-.559f);
                    float draw=.5f*(back+sqrtf(sq(back)+.0031f));
                    press+=shoe.along*draw+y*(.566f*sq(lift)/(lift+.051f));
                    keep=ease(from+.161f,from+.013f,phase)*ease(.157f,.098f,recovery);
                    keep*=ease(.72f,.95f,dot(path.dir,r.gait));
                    if(r.soles[i].fixed)keep=1;
                }else{
                    keep=ease(.615f,.676f,footTime)*ease(from+.168f,from+.019f,phase);
                    keep*=ease(.382f,.257f,recovery)*ease(.773f,.935f,dot(path.dir,r.gait));
                    press+=y*(.129f*ease(from,from+.138f,phase));
                }
                if(keep>0){
                    l.toward(press,toe,normal,keep);
                    l.bend(path.descent>0?pivot(path.dir)+x*(side*.12f):l.joint-root,thigh,shin);
                }
            }
            float swing=path.fast()?ease(.218f,.061f,recovery):ease(Reach::follow,.346f,recovery);
            V oldElbow=a.joint-a.root;
            V rest=chest+shoulders*(.193f*side);
            V elbowPole;
            if(near){
                V span=hand.wrist-rest;
                rest+=limit(span-norm(span,-y)*length,.078f)*contact;
                V target=socket+pivot(hand.wrist-socket)+(rest-socket)*(path.fast()?ease(.218f,.433f,t):ease(.69f,.809f,t));
                a.toward(target,pivot(hand.fingers),pivot(hand.back),swing);
                a.open=lerp(a.open,hand.curl,swing);
                elbowPole=pivot(v.right*.082f-v.forward*.44f-y*.084f);
            }else{
                auto balance=v.balance(facing,rise);
                rest=chest+balance.socket(facing,rise,side);
                elbowPole=balance.upper*humerus;
                a.toward(rest+elbowPole+balance.lower*forearm,balance.fingers,balance.back,swing);
                a.open=lerp(a.open,balance.open,swing);
            }
            a.root=lerp(a.root,rest,swing);
            elbow(a,side,lerp(oldElbow,elbowPole,swing));
        }
    }

    Posture()=default;
    Posture(const Runner& r,Scene scene,float clock){
        y=balance=r.up;
        f=norm(reject(r.torso,y),r.forward);
        if(r.scramble.used&&r.ascent>0){
            V to=norm(reject(-r.scramble.out,y),f);
            f=norm(lerp(f,to,.69f*r.ascent),f);
        }
        if(r.seated>.001f){
            V along=norm(reject(r.seat.heading(),y),f);
            float turn=Limb::yaw(along,f,y);
            f=rotate(along,y,turn*(1.f-r.seated));
        }
        x=norm(cross(f,y),r.right());
        flight=r.followThrough();
        bound=JumpMotion(r,flight);
        vertical=VerticalStroke(r);
        float run=r.runTime,air=flight.weight;
        const Transfer a(r);
        float duck=r.compression*(1.f-a.grip)*(1.f-r.swing);
        duck*=1.f-.491f*r.airborneTuck();
        if(r.skid>0)duck=lerp(duck,lerp(smooth(r.skid),1.f,r.slideCrouch),r.slide?1.f:ease(.0f,.248f,r.skid)*
                                  ease(.591f,.239f,r.compression-smooth(r.skid)));
        if(r.reach.crossing>0)duck*=1.f-ease(.002f,.044f,r.reachArm);
        if(r.reach.high)duck*=1.f-ease(.041f,.424f,a.grip);
        Footfall path(r);
        spine(r,path,a,run,air,duck,clock);
        approachWall(r,scene);
        for(int i=0;i<2;i++){
            leg(r,scene,path,a,i,run,air,duck);
            arm(r,scene,a,i,run,air,duck,clock);
        }
        if(r.step.active||r.step.tail>0){
            if(r.previousStep.active)runningStep(r.previousStep,true);
            runningStep(r.step);
            groundStep(r);
        }
        if(r.reach.crossingWeight()>0)passBarrier(r);
        if(r.roll>0||r.landingRoll.prepare>0)RollMotion(r).apply(*this);
        glance(gaze(r));
        for(int i=0;i<2;i++){
            arms[i].orient(shoulders,i?1:-1);
            legs[i].orient(waist,0);
        }
    }
};

// Work at simulation rate. Shoulder and hip sockets stay attached to the
// trunk. Only unloaded hands, heels and the bend plane have a speed limit.
// This keeps the elbow on one side of a nearly extended arm as its target
// crosses the shoulder. The same solution is sampled at any display rate.
struct PoseTrack {
    using Limb=Posture::Limb;
    // Carry motion between clips in the space of the parent bone.
    // A critically damped second order response lets the shoulder start
    // a turn before the elbow, then the hand. The two discrete poles are
    // equal. Retain the actual change of position through a contact so
    // a released joint starts with the velocity of its support.
    struct Follow {
        V velocity{};
        V move(V last,V target,float rate,float contact){
            V change=target-last;
            float retain=1.f-rate;
            V delta=velocity*sq(retain)+change*sq(rate);
            velocity=lerp(delta,change,contact);
            return last+velocity;
        }
        V axis(V last,V target,float rate,float contact){
            return norm(move(last,target,rate,contact),target);
        }
    };
    struct Motion {
        Follow hip,spine,belt,ribs,neck;
        struct Chain {Follow upper,lower,along,normal;};
        std::array<Chain,2> arms{},legs{};
        V entry{},tangent{},velocity[2]{};
        void rebase(Basis b){
            for(auto* p:{&hip,&spine,&belt,&ribs})p->velocity=b*p->velocity;
            for(V* v:{&entry,&tangent,&velocity[0],&velocity[1]})*v=b*(*v);
            for(auto* limbs:{&arms,&legs})for(auto& c:*limbs)
                for(auto* p:{&c.upper,&c.lower,&c.along,&c.normal})p->velocity=b*p->velocity;
        }
        static void swing(Chain& spring,Limb& l,const Limb& old,V shift,float load,bool leg,float rate){
            V upper=l.joint-l.root,lower=l.end-l.joint;
            V first=spring.upper.axis(norm(old.joint-old.root),norm(upper),rate,load);
            V next=spring.lower.axis(norm(old.end-old.joint),norm(lower),rate-.061f,load);
            auto along=spring.along.axis(old.along,l.along,rate-.087f,load);
            auto back=spring.normal.axis(old.normal,l.normal,rate-.087f,load);
            V end=l.end;
            l.root+=shift;
            l.joint=l.root+first*len(upper);
            l.end=lerp(l.joint+next*len(lower),end,load);
            l.aim(along,back);
            if(leg)l.bend(first,Posture::thigh,Posture::shin);
            else l.bend(first,Posture::humerus,Posture::forearm);
        }
        void follow(Posture& p,const Posture& old,const Runner& r,V travel){
            const float special=std::max({r.skid,r.reachArm,r.ascent,fabsf(r.lean),r.seated,r.swing,r.wallSoon});
            float task=ease(.011f,.229f,special);
            if(r.grip.active||r.wall||r.reach.left>0||r.scramble.active)task=1;
            // Track the stroke before touchdown. Switching the entire
            // body out of the flight spring on the impact tick can add
            // several frames of the arm swing to one step.
            if(r.roll>0||r.landingRoll.prepare>0){
                float catchLoad=r.roll>0?lerp(r.landingRoll.entry,1.f,ease(0,.123f,r.rollAge())):
                                r.landingRoll.prepare*ease(.207f,.038f,r.leap.remaining);
                task=std::max(task,catchLoad);
            }
            if(r.reach.descent>0&&!r.reach.released)
                task=std::max(task,ease(.172f,.074f,r.reach.recovery()));
            const float push=r.takeoffLoad();
            float weight=std::max({task,push,p.vertical.weight});
            float pace=ease(3.49f,11.9f,r.speed());
            float spring=.514f+.114f*pace;
            // The capsule starts to rise early to clear the leading lip.
            // Its vertical speed can be twice that of the loaded hip.
            // Do not feed that motion back into the stance knee.
            if(r.step.active)travel-=r.up*(dot(travel,r.up)*.193f*p.armSwing);
            // This trajectory already includes the load, flight and
            // braking of the hips. Keep it synchronized with the shoe
            // through impact, independent of the collision capsule.
            float path=r.step.through*r.step.weight();
            V center=hip.move(old.pelvis+travel,p.pelvis,spring+.018f,std::max(weight,path));
            V turn=belt.axis(old.waist,p.waist,spring,weight);
            p.carriage=neck.move(old.carriage,p.carriage,.369f,task);
            V shoulders=ribs.axis(old.shoulders,p.shoulders,spring-.018f,weight);
            V spineAxis=spine.axis(norm(old.chest-old.pelvis),norm(p.chest-p.pelvis),spring,weight);
            V offset=limit(center-p.pelvis,.059f);
            // Project the belt into the reach of the loaded leg. Leave
            // the stance anchor untouched, even at maximum extension.
            if(weight<1){
                for(int i=0;i<2;i++){
                    auto& l=p.legs[i];
                    if(!r.soles[i].fixed)continue;
                    V d=l.root+offset+(turn-p.waist)*(i?.095f:-.095f)-l.end;
                    float excess=len(d)-(Posture::thigh+Posture::shin-.005f);
                    if(excess>0)offset-=norm(d)*excess*r.soles[i].weight*(1-weight);
                }
            }
            V shift=offset+(spineAxis*len(p.chest-p.pelvis)-(p.chest-p.pelvis));
            p.pelvis+=offset;
            p.chest+=shift;
            for(int i=0;i<2;i++){
                float side=i?1.f:-1.f;
                float foot=std::max({task,r.soles[i].fixed?1.f:0.f,p.vertical.weight});
                float lift=r.takeoff.age-r.takeoff.lift;
                bool springOff=r.leap.active&&!r.takeoff.other.fixed&&side==r.kickOff&&r.takeoff.sole.fixed;
                if(r.takeoff.carries(i,r.kickOff)){
                    // After toe-off keep the angular velocity acquired
                    // during extension as the foot starts to fold back.
                    float lock=springOff?ease(.006f,0,lift):1.f;
                    foot=std::max(foot,push*lock);
                }
                if(r.plantedPair())foot=1;
                if(r.step.active){
                    const auto& s=r.step;
                    float until=side==s.side?-s.approach-s.distance:s.touch()-s.distance;
                    if(s.gather.fixed&&side==s.side&&s.distance>s.release)until=s.second()-s.distance;
                    if(until>0)foot=std::max(foot,ease(.298f,.012f,until));
                    if(!s.gather.fixed&&side==s.side&&s.distance>s.span)
                        foot=std::max(foot,ease(.859f,1.f,r.footPhase(side))*r.stepping);
                }else if(!r.grounded&&r.leap.active){
                    float settle=side==r.kickOff?1-p.bound.carry:1.f;
                    foot=std::max(foot,settle*ease(.113f,.004f,p.bound.remaining));
                }else if(r.grounded){
                    // Match the heel velocity to the pavement in the
                    // last part of swing, before Footfall locks it.
                    foot=std::max(foot,ease(.859f,1.f,r.footPhase(side))*r.stepping);
                }
                V hipShift=offset+(turn-p.waist)*(side*.095f);
                V reach=shift+(shoulders-p.shoulders)*(side*.193f);
                // A jump may interrupt recovery anywhere along its arc.
                // Preserve the unloaded leg's incoming angular velocity
                // as the takeoff changes the stride clock.
                float response=spring+.039f;
                if(springOff)response=lerp(.395f,response,ease(.006f,.056f,lift));
                if(r.takeoff.sole.fixed&&i!=(r.kickOff>0))
                    response*=lerp(.534f,1.f,ease(.0f,.074f,r.takeoff.age));
                // The free shin still has to swing under the high
                // knee as the slide becomes a jump. Let it follow
                // through instead of pinning it to the new flight.
                if(r.takeoff.pressSpeed>0){
                    if(side!=r.kickOff)foot=0;
                    else if(springOff)foot*=ease(.013f,-.004f,lift);
                }
                swing(legs[i],p.legs[i],old.legs[i],hipShift,foot,true,response);
                const auto& pushOff=r.takeoff;
                if(pushOff.sole.fixed&&i==(r.kickOff>0)&&(pushOff.land>.029f||r.leap.active)&&
                   pushOff.age<pushOff.land&&task==0){
                    // The incoming foot still has part of a step to
                    // finish. Arrive at the support at the end of that
                    // interval, without leaping to an idle pose first.
                    auto& l=p.legs[i];
                    const auto& prev=old.legs[i];
                    const auto& mark=pushOff.sole;
                    float left=pushOff.land-pushOff.age;
                    float w=tick/(left+tick);
                    float plant=1.f-left/pushOff.land;
                    V axis=norm(cross(prev.along,mark.along),p.x);
                    float sweep=acosf(std::clamp(dot(prev.along,mark.along),-1.f,1.f));
                    float swing=1.f-ease(.709f,.937f,plant);
                    V toe=rotate(prev.along,axis,w*sweep);
                    V up=Limb::carry(prev.normal,prev.along,toe);
                    // Finish the rotation on contact. Blending back to the
                    // loaded shoe a tick earlier snaps a folded ankle flat.
                    l.aim(toe,lerp(up,mark.normal,w));
                    V land=mark.at+mark.normal*Posture::sole;
                    // Intercept the takeoff mark from the actual swing
                    // velocity. The foot can be anywhere between heel lift
                    // and the last fraction of the downswing.
                    if(r.leap.active){
                        if(pushOff.age<=tick+.0001f){
                            entry=prev.end-land;
                            tangent=limit(velocity[i],.207f)*(pushOff.land/tick);
                        }
                        float u=sat(plant);
                        V release=r.up*(.92f*pushOff.land);
                        l.end=land+entry*(1.f-smooth(u))+(tangent*(1.f-u)+release*u)*(u*(1.f-u));
                    }else{
                        V step=prev.end+reject(travel,r.up)*(1.f-plant);
                        V delta=land-step;
                        V sweepDown=reject(delta,r.up)*std::min(1.f,w*(1.f+.721f*plant));
                        l.end=lerp(l.end,step+sweepDown+r.up*(w*dot(delta,r.up)),swing);
                    }
                    l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                }
                float hand=std::max(task,r.palms[i].fixed?1.f:0.f);
                if(r.slideDepth>0&&r.slideHold<=0&&!r.palms[i].fixed)
                    hand*=ease(.234f,.477f,r.skid);
                swing(arms[i],p.arms[i],old.arms[i],reach,hand,false,spring-.104f);
                p.arms[i].open=lerp(old.arms[i].open,p.arms[i].open,lerp(.328f,1.f,hand));
            }
            p.shoulders=shoulders;
            p.waist=turn;
        }
    } motion;
    // Start the next stroke from the velocities in the last two
    // simulation poses. A change of movement state can change all of
    // the unloaded limb targets in one tick, in either stride phase.
    struct Entry {
        struct Vector {
            V from{},delta{};
            void begin(V a,V b){from=b;delta=b-a;}
            V sample(V target,float t,float weight)const{
                return lerp(from+delta*t,target,weight);
            }
        };
        struct Swing {
            Vector socket,joint,end;
            V along,normal;
            float open=1;
            void begin(const Limb& a,const Limb& b,V p,V q){
                socket.begin(a.root-p,b.root-q);
                joint.begin(a.joint-a.root,b.joint-b.root);
                end.begin(a.end-a.root,b.end-b.root);
                along=b.along;normal=b.normal;open=b.open;
            }
            void sample(Limb& l,V at,V base,float time,float amount,bool leg,V arc={})const{
                V upper=joint.sample(l.joint-l.root,time,amount);
                V next=l.end-l.root;
                V delta=end.sample(next,time,amount);
                // Do not take a chord through the shoulder when an arm
                // reverses. Let the hand pass low outside the hip, then
                // swing the upper arm through into the new action.
                if(!leg&&len2(arc)>0){
                    float phase=amount*(1.f-amount)*4;
                    float reverse=ease(.315f,-.626f,dot(norm(end.from),norm(next)));
                    V guide=delta+arc*(.417f*phase*reverse);
                    float reach=lerp(len(end.from),len(next),amount);
                    delta=lerp(delta,norm(guide,arc)*reach,reverse*phase);
                    upper+=arc*(.133f*phase*reverse);
                }
                l.root=base+socket.sample(l.root-at,time,amount);
                l.end=l.root+delta;
                l.aim(lerp(along,l.along,amount),lerp(normal,l.normal,amount));
                l.open=lerp(open,l.open,amount);
                if(leg)l.bend(upper,Posture::thigh,Posture::shin);
                else l.bend(upper,Posture::humerus,Posture::forearm);
            }
        } arm[2],leg[2];
        Vector hip,spine;
        V ribs,belt,crown,neck;
        void begin(const Posture& a,const Posture& b){
            plant=0;
            hip.begin(a.pelvis,b.pelvis);
            spine.begin(a.chest-a.pelvis,b.chest-b.pelvis);
            ribs=b.shoulders;belt=b.waist;crown=b.carriage;neck=b.balance;
            for(int i=0;i<2;i++){
                arm[i].begin(a.arms[i],b.arms[i],a.chest,b.chest);
                leg[i].begin(a.legs[i],b.legs[i],a.pelvis,b.pelvis);
            }
        }
        // The windup tips the chest over both knees. Keep the
        // shoulder and both bones in rib coordinates as the hands
        // fan down to the sides. A chord between the two wrists in
        // world space would drag the upper arms behind the neck.
        void windup(Posture& p,int i,V top,V up,V across,float time,float w)const{
            const auto& before=arm[i];
            Limb& l=p.arms[i];
            Basis source=Posture::ribFrame(spine.from,ribs);
            Basis chest=p.ribFrame();
            Basis destination=Posture::ribFrame(up,across);
            auto start=[&](const Vector& a){return chest*source.local(a.from+a.delta*time);};
            auto goal=[&](V v){return chest*destination.local(v);};
            // The wrist aim just below full jump weight can run
            // nearly through the elbow pole. Follow the actual
            // backswing instead of blending the slide into it twice.
            if(p.vertical.weight>0&&w<.72f){
                float side=i?1.f:-1.f;
                auto stroke=p.vertical.arm(side).solve(destination.x,destination.y,side);
                float out=ease(.72f,.384f,w);
                V arm=norm(lerp(norm(l.joint-l.root),stroke.upper,out));
                V fore=norm(lerp(norm(l.end-l.joint),stroke.lower,out));
                l.root=lerp(l.root,top+stroke.socket(destination.x,destination.y,side),out);
                l.joint=l.root+arm*Posture::humerus;
                l.end=l.joint+fore*Posture::forearm;
                l.aim(lerp(l.along,stroke.fingers,out),lerp(l.normal,stroke.back,out));
            }
            V joint=start(before.joint);
            V fan=(chest.z*(i?.328f:-.328f)-chest.y*.367f)*(4.f*w*(1.f-w));
            V upper=norm(lerp(norm(joint),goal(norm(l.joint-l.root)),w)+fan);
            V lower=norm(lerp(norm(start(before.end)-joint),goal(norm(l.end-l.joint)),w)+fan);
            l.root=p.chest+lerp(start(before.socket),goal(l.root-top),w);
            l.joint=l.root+upper*Posture::humerus;
            l.end=l.joint+lower*Posture::forearm;
            l.aim(lerp(chest*source.local(before.along),goal(l.along),w),
                  lerp(chest*source.local(before.normal),goal(l.normal),w));
            l.open=lerp(before.open,l.open,w);
        }
        void blend(Posture& p,float elapsed,float span,bool running=false)const{
            if(elapsed>=span)return;
            float w=ease(0,span,elapsed);
            float flow=elapsed/tick;
            // Prediction in limb space dies out well before the
            // contact. Keep the translation of the trunk at full speed.
            float tau=flow/(1.f+elapsed*12.f);
            V at=p.pelvis,top=p.chest,across=p.shoulders;
            float lead=1.f+18.f*elapsed*ease(.193f,.102f,span);
            p.pelvis=hip.sample(at,flow/lead,w);
            if(running)p.pelvis+=reject(at-p.pelvis,p.y);
            p.chest=p.pelvis+norm(spine.sample(top-at,tau,w),p.y)*lerp(len(spine.from),len(top-at),w);
            p.shoulders=norm(lerp(ribs,p.shoulders,w),p.x);
            p.waist=norm(lerp(belt,p.waist,w),p.x);
            p.carriage=lerp(crown,p.carriage,w);
            p.balance=norm(lerp(neck,p.balance,w),p.y);
            for(int i=0;i<2;i++){
                V arc=remaining>0?norm(-p.y+p.shoulders*(i?.48f:-.48f)):V{};
                if(plant!=0)windup(p,i,top,norm(top-at,p.y),across,tau,w);
                else arm[i].sample(p.arms[i],top,p.chest,tau,w,false,arc);
                auto& foot=p.legs[i];
                V home=foot.end,toe=foot.along,normal=foot.normal;
                V targetKnee=foot.joint-foot.root;
                leg[i].sample(foot,at,p.pelvis,tau,w,true);
                if(plant!=0){
                    // Step out of the split stance one foot at a time.
                    // Land the loose foot before releasing the loaded heel.
                    bool front=i==(plant>0);
                    V before=hip.from+leg[i].socket.from+leg[i].end.from;
                    float u=elapsed/span;
                    float phase=front?ease(.584f,.997f,u):ease(.0f,.553f,u);
                    float high=front?.055f:.079f;
                    high*=ease(.027f,.272f,len(home-before));
                    high*=ease(.273f,.107f,dot(before-home,p.y));
                    foot.end=lerp(before,home,phase)+p.y*(high*sinf(pi*phase));
                    foot.aim(lerp(leg[i].along,toe,phase),lerp(leg[i].normal,normal,phase));
                    V forward=p.f+p.x*(i?.171f:-.171f);
                    V pole=lerp(leg[i].joint.from,forward,ease(.024f,front?.63f:.496f,u));
                    pole=lerp(pole,targetKnee,ease(.682f,.989f,u));
                    foot.bend(pole,Posture::thigh,Posture::shin);
                }
            }
        }
        // When the slide starts either foot may be in its backswing.
        // Bring the thigh through first and unfold the shin behind it.
        // A chord between the last running ankle and the extended heel
        // cuts through the inside of the knee as that angle closes.
        void kick(Posture& p,const Runner& r,const SlideMotion& plane)const{
            float u=r.skid;
            if(u>=.398f)return;
            int i=r.slideLead>0;
            const auto& a=leg[i];
            auto& l=p.legs[i];
            float time=r.slideSpan/tick;
            V outside=plane.across*r.slideLead;
            auto pitch=[&](V v){return atan2f(dot(v,plane.along),-dot(v,plane.n));};
            auto swing=[&](V from,V d,float end,float to,float pass){
                float angle=pitch(from);
                float speed=std::clamp(Limb::yaw(from-d,from,plane.across)*time*end,-1.65f,1.89f);
                float t=sat(u/end);
                return lerp(angle,to,smooth(t))+t*(1-t)*(speed*(1.f-t)-pass*t);
            };
            V low=a.end.from-a.joint.from;
            float thigh=swing(a.joint.from,a.joint.delta,.239f,1.384f,.218f);
            float shin=swing(low,a.end.delta-a.joint.delta,.339f,.841f,1.013f);
            shin=std::clamp(shin,thigh-2.427f,thigh-.201f);
            auto segment=[&](V from,float angle,float lateral){
                float out=lerp(dot(from,outside),lateral,ease(.0f,.197f,u));
                V line=plane.along*sinf(angle)-plane.n*cosf(angle);
                return line*sqrtf(std::max(.0001f,len2(from)-out*out))+outside*out;
            };
            V upper=segment(a.joint.from,thigh,.067f);
            V next=segment(low,shin,-.033f);
            float t=ease(.196f,.398f,u);
            float sweep=shin-pitch(low);
            V lower=rotate(a.along,plane.across,sweep);
            V normal=rotate(a.normal,plane.across,sweep);
            float roll=ease(.053f,.316f,u);
            l.aim(lerp(lower,l.along,roll),lerp(normal,l.normal,roll));
            l.end=lerp(l.root+upper+next,l.end,t);
            l.bend(lerp(upper,l.joint-l.root,t),Posture::thigh,Posture::shin);
        }
        float released=0,plant=0;
        void pushFoot(const Posture& a,const Posture& b,const Runner& r){
            int i=r.slideLead<0;
            if(r.soles[i].fixed)released=-1;
            else if(released<0){
                leg[i].begin(a.legs[i],b.legs[i],a.pelvis,b.pelvis);
                released=std::max(0.f,r.skid-tick*r.slideSpeed);
            }
        }
        void trail(Posture& p,const Runner& r,const SlideMotion& plane)const{
            int i=r.slideLead<0;
            if(released<0||r.skid>=.458f)return;
            const auto& start=leg[i];
            // Wait for a foot still reaching for its mark. Once the toe
            // releases, let the final push carry through the ankle and
            // absorb the rest of the swing with the knee.
            if(!released&&dot(start.end.from,plane.along)>.015f)return;
            float duration=std::min(.211f,.458f-released);
            if(duration<=0)return;
            float u=sat((r.skid-released)/duration);
            if(u>=1)return;
            float t=smooth(u),dt=duration*r.slideSpan/tick;
            auto frame=[&](V from,V v,V to){
                float sweep=Limb::yaw(from-v,from,plane.across);
                float follow=std::clamp(sweep*dt,-1.02f,1.02f);
                V carry=rotate(from,plane.across,follow*u*sq(1.f-u));
                return norm(lerp(carry,to,t),norm(to))*len(from);
            };
            auto& l=p.legs[i];
            V axis=frame(start.joint.from,start.joint.delta,l.joint-l.root);
            V before=start.end.from-start.joint.from;
            V next=frame(before,start.end.delta-start.joint.delta,l.end-l.joint);
            float turn=Limb::yaw(before,next,plane.across)*(1-t);
            l.aim(lerp(rotate(start.along,plane.across,turn),l.along,t),
                  lerp(rotate(start.normal,plane.across,turn),l.normal,t));
            l.end=l.root+axis+next;
            l.bend(axis,Posture::thigh,Posture::shin);
        }
        // Take the actual backswing into the counterbalance. The free
        // hand can be by the chin or well behind the hip on the input
        // tick. In either case the elbow leads out and the hand follows
        // above the shoulder without first reversing along the belt.
        void balance(Posture& p,const Runner& r)const{
            if(r.skid>=.467f)return;
            int i=r.slideLead>0;
            const auto& start=arm[i];
            auto& a=p.arms[i];
            SlideMotion plane(r,p.f);
            kick(p,r,plane);
            trail(p,r,plane);
            // Open the other forearm toward the floor instead of
            // carrying the last running pump up past the cheek.
            if(r.skid<.348f){
                const auto& back=arm[1-i];
                auto& b=p.arms[1-i];
                float u=r.skid/.348f;
                V coasting=limit(back.end.delta*(.348f*r.slideSpan/tick),.373f);
                V goal=plane.span(plane.swing(r.skid),-r.slideLead);
                V low=lerp(back.end.from,goal,smooth(u))+coasting*(u*sq(1-u));
                low+=plane.span({.012f,-.008f,.039f},-r.slideLead)*(16*sq(u*(1-u)));
                b.end=b.root+low;
                p.elbow(b,-r.slideLead,lerp(back.joint.from,b.joint-b.root,smooth(u)));
                V follow=norm(b.end-b.joint,b.along);
                b.aim(lerp(follow,b.along,smooth(u)),lerp(back.normal,b.normal,smooth(u)));
            }
            float t=sat(r.skid/.467f),step=.467f*r.slideSpan/tick;
            if(r.slideRoof){
                // Preserve the incoming stroke, arriving outside the
                // hip with the hand already moving towards the knee.
                // A high elbow here would have to reverse in a few
                // frames to get the forearm under the beam.
                float blend=smooth(t),carry=t*sq(1.f-t);
                V reach=plane.span({.057f,-.054f,.403f},r.slideLead);
                V onward=plane.span({.397f,.053f,-.068f},r.slideLead);
                V outside=plane.across*r.slideLead;
                V hand=lerp(start.end.from,reach,blend)+limit(start.end.delta*step,.704f)*carry;
                hand-=onward*(sq(t)*(1.f-t));
                hand+=(outside*.069f-plane.n*.041f)*(16*sq(t*(1.f-t)));
                V arm=start.joint.from+limit(start.joint.delta*step,.413f)*carry;
                V lead=lerp(arm,plane.span({-.18f,-.147f,.217f},r.slideLead),blend);
                float finish=ease(.694f,1.f,t);
                a.end=a.root+lerp(hand,a.end-a.root,finish);
                a.bend(lerp(lead,a.joint-a.root,finish),Posture::humerus,Posture::forearm);
                a.aim(lerp(start.along,norm(a.end-a.joint),blend),lerp(start.normal,a.normal,blend));
                return;
            }
            // Lead with the elbow. When this arm is finishing a
            // backswing the forearm passes outside the elbow, below
            // the shoulder, before reaching up to balance the feet.
            V spine=norm(p.chest-p.pelvis,p.y);
            V forward=norm(cross(spine,p.shoulders),p.f);
            V out=cross(forward,spine)*r.slideLead;
            float back=ease(-.053f,-.364f,dot(start.end.from,plane.n));
            V middle=out*.289f-spine*(.161f-.135f*back)-forward*(.038f+.099f*back);
            V swing=forward*.246f+spine*(.179f-.233f*back)+out*.154f;
            float raise=ease(.24f,.834f,t);
            V upper=lerp(middle,-forward*.114f+out*.285f+spine*.132f,raise);
            V lower=lerp(swing,forward*.214f+spine*.22f,raise);
            float trail=t*sq(1-t)*step;
            V joint=start.joint.from+limit(start.joint.delta*trail,.051f);
            V wrist=start.end.from+limit(start.end.delta*trail,.093f);
            float sweep=ease(.0f,.498f,t),w=ease(1.f,.643f,t);
            joint+=out*(.038f*back*ease(0,.179f,t));
            upper=norm(lerp(joint,upper,sweep));
            lower=norm(lerp(wrist-joint,lower,ease(.0f,.541f,t)));
            V lead=norm(lerp(norm(a.joint-a.root),upper,w));
            V fore=norm(lerp(norm(a.end-a.joint),lower,w));
            a.joint=a.root+lead*Posture::humerus;
            a.end=a.joint+fore*Posture::forearm;
            a.aim(lerp(a.along,fore,w),lerp(start.normal,a.normal,smooth(t)));
        }
        // Keep the last running support until the pushing foot takes
        // the load. It may still be travelling forward on the input
        // frame. Use its actual position and incoming velocity to
        // decide which foot is finishing the stride.
        void approach(Posture& p,const Reach& path,float elapsed)const{
            float until=path.duration-path.crossing;
            if(elapsed>=until+.132f)return;
            int push=path.lead>0,other=1-push;
            V travel=path.dir,up=path.normal,wide=cross(travel,up);
            auto ball=[&](int i){
                auto& s=leg[i];
                return hip.from+s.socket.from+s.end.from+s.along*.148f-s.normal*Posture::sole;
            };
            V foot=ball(other)-path.from;
            V delta=hip.delta+leg[other].socket.delta+leg[other].end.delta;
            float step=dot(foot,travel),speed=dot(delta,travel)/tick;
            float progress=step+std::max(0.f,speed)*.088f;
            bool stride=progress>.064f;
            auto land=[&](int i,V point,float at,float off,float leave){
                if(elapsed>=leave)return;
                auto& l=p.legs[i];
                const auto& was=leg[i];
                V start=ball(i),step=point-start;
                float span=len(reject(step,up)),u=sat(elapsed/at);
                float pass=u*u*(3.f-2.f*u);
                V incoming=hip.delta+was.socket.delta+was.end.delta;
                V mark=lerp(start,point,pass)+limit(incoming*(at/tick),span)*(u*sq(1.f-u));
                float unload=ease(.149f,.827f,span);
                float wave=16.f*sq(u*(1.f-u))*unload;
                // Lift the heel, shorten the swinging leg and swing the
                // forefoot forward only as the knee passes the stance.
                mark+=up*(.128f*wave);
                mark-=travel*(.093f*wave);
                float pitch=-.647f*wave-1.024f*ease(at+.013f,off+.043f,elapsed);
                if(path.fast())pitch=-.409f*wave-.923f*ease(lerp(at,off,.437f),off+.024f/path.sweepRate,elapsed);
                V toe=norm(lerp(was.along,rotate(travel,wide,pitch),ease(0,.825f,u)));
                V normal=norm(lerp(was.normal,rotate(up,wide,pitch),ease(0,.825f,u)));
                V hint=path.fast()?travel+wide*(.099f*(i?1.f:-1.f)):norm(l.joint-l.root,travel);
                l.toward(mark+normal*Posture::sole-toe*.148f,toe,normal,ease(leave,off,elapsed));
                l.bend(hint+travel*(wave*.31f),Posture::thigh,Posture::shin);
            };
            if(path.fast()){
                // Swing onto a point fixed to the approach, then let
                // the ankle turn round the ball until the toe lifts.
                float rate=path.sweepRate;
                float pushTime=until-.144f/rate;
                if(pushTime<=.039f||elapsed>=until-.048f/rate)return;
                float stance=std::min(.166f/rate,pushTime*.691f);
                float meet=pushTime-stance;
                float dist=dot(path.to-path.from,travel);
                float d=dist*pushTime/path.duration;
                if(path.descent<=0)d=dist*path.crossingFraction(pushTime/path.duration);
                V target=path.from+travel*(d-.132f)+wide*(.136f*path.lead);
                float release=until-.048f/rate;
                land(push,target,meet,pushTime,release);
                return;
            }
            if(stride){
                float height=dot(foot,up);
                float from=std::clamp(step+speed*.025f,.145f,.487f);
                float ahead=lerp(from,.44f,ease(.047f,.153f,height));
                V point=path.from+travel*ahead-wide*(.112f*path.lead);
                point=lerp(point,path.from+reject(foot,up),ease(.08f,.004f,height)*ease(.088f,.194f,step));
                float tap=std::clamp(len(point-ball(other))/7.f+.014f,.022f,until*.61f);
                float off=std::max(tap+.012f,until-.072f);
                land(other,point,tap,off,std::min(until+.039f,off+.109f));
            }
            float arrive=until-(stride?.052f:.116f);
            V target=path.hand-up*path.rise+path.edge*(path.lead*.185f)
                   +path.out()*.664f+travel*.148f;
            float stepLength=dot(target-path.from,travel);
            float allowance=stride?.383f:.307f;
            float shortStep=std::max(0.f,stepLength-allowance-path.approach*arrive*.898f);
            target-=travel*std::min(shortStep,.371f);
            float tap=std::max(.127f,arrive);
            land(push,target,tap,until+.019f,until+.127f);
        }
        // Feed the outgoing pose into a new action in the moving
        // frame of the runner. An immediate rebound must not replay
        // the pelvis travel up into the air or leave the hand behind.
        float remaining=0;
        float release=.206f;
        void leave(const Posture& before,const Posture& current,float span=.206f){
            release=span;
            begin(before,current);
            hip.delta=current.y*std::clamp(dot(hip.delta,current.y),-.016f,.016f);
            remaining=release;
        }
        // A jump pressed before the first heel has extended can
        // use that shoe to push off. Meet the incoming mark at the
        // end of the stride, before the rest of the pose catches up.
        void catchStep(Posture& p,const Runner& r,float elapsed)const{
            float side=r.slideLead;
            int i=side>0;
            const auto& sole=r.soles[i];
            float phase=std::remainder(r.footPhase(side),1.f);
            float wait=sole.fixed?0.f:std::max(0.f,-2.f*phase/std::max(.1f,r.cadence()));
            float u=sat(elapsed/(elapsed+wait));
            Footfall path(r);
            V at=sole.fixed?sole.at:path.position(r,phase,side);
            V along=sole.fixed?sole.along:norm(r.torso+p.x*(.074f*side));
            V up=sole.fixed?sole.normal:r.floorN;
            const auto& a=leg[i];
            V travel=path.travel*(elapsed*r.speed());
            V initial=hip.from+a.socket.from+a.end.from-travel;
            V drive=travel+(a.end.delta+a.socket.delta)*(elapsed/tick);
            auto& l=p.legs[i];
            V goal=at+up*Posture::sole;
            l.end=lerp(initial,goal,smooth(u))+drive*sq(1-u);
            l.aim(lerp(a.along,along,smooth(u)),lerp(a.normal,up,smooth(u)));
            l.bend(p.f+p.x*(side*.073f),Posture::thigh,Posture::shin);
            // Drive the free knee through with the shin trailing.
            // Sending the foot directly to a running-stride target
            // here bends the knee back down just before it rises.
            const auto& other=leg[1-i];
            auto& free=p.legs[1-i];
            float step=sat(elapsed/release);
            float swing=ease(.054f,.889f,step);
            float flow=step*sq(1-step)*(release/tick);
            V out=p.x*(-side);
            V next=other.joint.from+other.joint.delta*flow;
            V back=other.end.from+other.end.delta*flow-next;
            float fold=sinf(pi*step);
            V knee=p.f*.311f-p.y*(.323f-.028f*fold)+out*.082f;
            V shin=-p.f*.444f+p.y*(.028f+.041f*fold)-out*.073f;
            V lead=norm(lerp(next,knee,swing));
            V heel=norm(lerp(back,shin,swing));
            float carry=ease(1.f,.802f,step);
            V old=free.joint,ankle=free.end;
            free.joint=free.root+norm(lerp(norm(old-free.root),lead,carry))*Posture::thigh;
            free.end=free.joint+norm(lerp(norm(ankle-old),heel,carry))*Posture::shin;
            float pitch=-1.364f;
            V toe=rotate(p.f,p.x,pitch);
            V bottom=rotate(p.y,p.x,pitch);
            free.aim(lerp(free.along,lerp(other.along,toe,swing),carry),
                     lerp(free.normal,lerp(other.normal,bottom,swing),carry));
        }
        void follow(Posture& p,const Runner& r,V travel){
            if(remaining<=0)return;
            remaining=std::max(0.f,remaining-tick);
            hip.from+=travel;
            int i=r.slideLead>0;
            Limb support=p.legs[i];
            // Aim straight at the landing mark while the normal
            // standing pose still contains part of the slide. A
            // moving ankle target here can pop the loose knee up.
            if(plant!=0&&r.verticalJump.phase==Runner::StandingJump::Loading&&p.vertical.weight<1){
                for(int j=0;j<2;j++){
                    float side=j?1.f:-1.f;
                    auto& foot=p.legs[j];
                    foot.end=r.p+Runner::stanceOffset(p.f,p.x,side)+p.y*Posture::sole;
                    foot.aim(p.f+p.x*(.114f*side),p.y);
                }
            }
            blend(p,release-remaining,release);
            if(r.catchFront()&&r.takeoff.sole.fixed&&r.kickOff==r.slideLead){
                auto& l=p.legs[i];
                l.end=support.end;
                l.aim(support.along,support.normal);
                l.bend(p.f+p.x*(r.slideLead*.073f),Posture::thigh,Posture::shin);
            }
            if(r.catchFront()&&r.grounded&&r.buffer>0){
                float t=release-remaining;
                catchStep(p,r,t);
                // Yield into the receiving knee. Carry the shoulders
                // with the load until the heel starts to lift.
                float depth=.061f+.066f*ease(.394f,.547f,r.slideDepth);
                V drop=-p.y*(depth*ease(0,.082f,t)*ease(.117f,.071f,t));
                p.pelvis+=drop;
                auto& floor=p.legs[i];
                auto& free=p.legs[1-i];
                floor.root+=drop;
                floor.bend(floor.joint-floor.root,Posture::thigh,Posture::shin);
                free.root+=drop;free.joint+=drop;free.end+=drop;
                V lean=lerp(spine.from,(p.y+p.f*.313f)*.47f,ease(0.f,.16f,t));
                V trunk=p.chest+drop-p.pelvis;
                V shift=drop+(norm(lean,p.y)*len(trunk)-trunk)*ease(.14f,.083f,t);
                p.chest+=shift;
                for(auto& a:p.arms){a.root+=shift;a.joint+=shift;a.end+=shift;}
            }
            hip.delta*=.779f;
        }
        void rebase(Frame3 m){
            hip.from=m.point(hip.from);hip.delta=m.b*hip.delta;
            spine.from=m.b*spine.from;spine.delta=m.b*spine.delta;
            ribs=m.b*ribs;belt=m.b*belt;neck=m.b*neck;
            for(auto* pair:{arm,leg})for(int i=0;i<2;i++){
                Swing& s=pair[i];
                s.along=m.b*s.along;s.normal=m.b*s.normal;
                for(Vector* v:{&s.socket,&s.joint,&s.end}){
                    v->from=m.b*v->from;v->delta=m.b*v->delta;
                }
            }
        }
    } entry;
    SlideLift liftArm;
    RollMotion::Catch catchShoe[2];
    bool following=false,wasApproaching=false,balancing=false;
    Posture last{},now{};
    V previousFoot{};
    float previousLift=0;
    bool live=false;
    void rebase(Frame3 m){
        if(!live)return;
        motion.rebase(m.b);
        if(wasApproaching||balancing||entry.remaining>0)entry.rebase(m);
        previousFoot=m.point(previousFoot);
        now.chest=m.point(now.chest);now.pelvis=m.point(now.pelvis);
        now.shoulders=m.b*now.shoulders;now.waist=m.b*now.waist;
        now.f=m.b*now.f;now.x=m.b*now.x;now.y=m.b*now.y;now.balance=m.b*now.balance;
        for(auto* pair:{&now.legs,&now.arms})for(auto& limb:*pair){
            limb.root=m.point(limb.root);limb.joint=m.point(limb.joint);limb.end=m.point(limb.end);
            limb.along=m.b*limb.along;limb.normal=m.b*limb.normal;limb.bearing=m.b*limb.bearing;
        }
    }
    static void settle(Limb& l,const Limb& old,bool leg,float load,float balance=0){
        V before=old.end-old.root,wanted=l.end-l.root;
        V pole=l.joint-l.root;
        V diff=wanted-before;
        // A free arm has time to follow the rib cage through a bank.
        // Soften the wrist and hinge separately. Keep the other hand
        // free to meet its fixed plant at the speed of the runner.
        float rate=leg?.109f:lerp(.084f,.043f,balance);
        diff*=1.f-.513f*balance;
        l.end=l.root+before+lerp(limit(diff,rate),diff,load);
        // Near a folded elbow the straight line from the backswing
        // to the catch can go through the shoulder. Turn the wrist
        // around the socket and unfold the two bones separately.
        if(load<.999f){
            float first=leg?Posture::thigh:Posture::humerus;
            float second=leg?Posture::shin:Posture::forearm;
            V span=l.end-l.root;
            V from=norm(before,-Y),to=norm(span,from);
            float dotp=dot(from,to);
            float maxTurn=leg?lerp(.143f,.211f,ease(.258f,.542f,len(before))):lerp(.184f,.086f,balance);
            if(dotp<cosf(maxTurn)){
                V axis=norm(cross(from,to),norm(cross(from,old.joint-old.root),X));
                to=rotate(from,axis,maxTurn);
            }
            auto angle=[&](V d){return acosf(std::clamp((len2(d)-sq(first)-sq(second))/(2*first*second),-1.f,1.f));};
            float start=angle(before),change=angle(span)-start;
            float flex=lerp(.227f,.106f,balance);
            float bend=start+std::clamp(change,-flex,flex);
            float length=sqrtf(sq(first)+sq(second)+2*first*second*cosf(bend));
            l.end=l.root+lerp(to*length,span,load);
        }
        V line=norm(l.end-l.root,-Y);
        V prior=norm(before,-Y);
        V oldPole=norm(reject(old.joint-old.root,prior),Basis::along(prior).x);
        V a=Limb::carry(oldPole,prior,line);
        // A tightly folded leg can sweep past the hip faster than the
        // ankle target can follow. Carry its intended knee plane to the
        // limited direction to keep the knee on the same side.
        V b=norm(reject(pole,line));
        if(leg&&len2(wanted)<sq(.487f)){
            float fold=ease(.487f,.31f,len(wanted));
            b=norm(lerp(b,Limb::carry(pole,norm(wanted,line),line),fold),a);
        }
        if(len2(a)>.9f&&len2(b)>.9f){
            float angle=atan2f(dot(cross(a,b),line),dot(a,b));
            float radius=len(reject(pole,line));
            float turn=std::min(.285f,.071f/std::max(.09f,radius));
            turn=lerp(turn,.096f,balance);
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
        float handGap=dot(arm.end-point,n)+std::min(0.f,dot(arm.along,n)*.199f);
        if(handGap<Posture::palm){
            arm.end+=n*(Posture::palm-handGap);
            arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
        }
        clearJoint(arm,point,n,.069f);
    }
    static void clearJoint(Limb& arm,V point,V n,float cuff){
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
    // Work on the circle of possible hinges between the two sockets.
    // When the wrist passes the shoulder or the shin goes vertical,
    // carry the previous bend around the circle instead of flipping it.
    static void followHinge(Limb& l,const Limb& before,bool leg){
        V was=norm(before.end-before.root,-Y),line=norm(l.end-l.root,-Y);
        V prior=Limb::carry(before.joint-before.root,was,line);
        V axis=norm(reject(l.joint-l.root,line),prior);
        float turn=Limb::yaw(prior,axis,line);
        float limit=leg?.164f:.159f;
        if(fabsf(turn)<limit)return;
        V direction=rotate(prior,line,std::clamp(turn,-limit,limit));
        if(leg)l.bend(direction,Posture::thigh,Posture::shin);
        else l.bend(direction,Posture::humerus,Posture::forearm);
    }
    // Keep the hinge on the same side as it rounds the outside of the
    // wall. The up and out faces meet at a corner. Either is enough to
    // support the bend, even when a single tangent plane would flip it.
    static void aroundLip(Limb& l,const Limb& before,bool leg,V edge,V out,V up){
        followHinge(l,before,leg);
        float gap=leg?.103f:.074f;
        float away=dot(l.joint-edge,out),above=dot(l.joint-edge,up);
        if(std::max(away,above)>gap+.064f)return;
        Limb front=l,top=l;
        clearJoint(front,edge,out,gap);
        clearJoint(top,edge,up,gap);
        V prior=before.joint+(l.root-before.root)*.53f;
        auto cost=[&](const Limb& h){
            V p=h.joint-edge;
            float space=std::max(dot(p,out),dot(p,up));
            float distance=len2(h.joint-prior)+len2(h.joint-l.joint)*.62f;
            return distance+sq(std::max(0.f,gap-space))*19.f;
        };
        float f=cost(front),t=cost(top);
        if(dot(front.joint-edge,out)<gap-.001f)l=top;
        else if(dot(top.joint-edge,up)<gap-.001f)l=front;
        else l=f<t?front:top;
    }
    static void placeHand(Limb& arm,V end){
        arm.end=end;
        V span=arm.end-arm.root;
        float tucked=Posture::humerus*.523f;
        if(len2(span)<sq(tucked))arm.root-=norm(span,-Y)*(tucked-len(span));
        // At full extension the shoulder yields to keep the fingers
        // outside the coping.
        arm.root+=limit(span-limit(span,Posture::humerus+Posture::forearm-.006f),.057f);
        arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
    }
    // Keep the point of pressure fixed as the wrist rolls off a low
    // wall. Measuring yaw from a vertical forearm is unstable. The edge
    // gives the hand a tangent even at the instant the elbow passes it.
    void rollOff(const Runner& r,int i,float press){
        const Reach& path=r.reach;
        Limb& a=now.arms[i];
        auto& pad=r.palms[i];
        float load=press*ease(-.075f,.001f,path.vaultTime());
        if(path.vaultTime()<0){
            // A high cap is already in the path of the extended
            // fingers before the heel of the palm reaches it.
            V tip=a.end+a.along*.175f;
            float gap=dot(tip-path.lip(),path.out());
            float clear=ease(.227f,.052f,gap)*ease(0.f,-.078f,path.vaultTime());
            float lift=std::max(0.f,dot(path.hand-tip,path.normal)+.065f);
            if(lift>0&&clear>0)placeHand(a,a.end+path.normal*(clear*std::min(.19f,lift)));
        }
        if(load<=0)return;
        VaultStroke stroke(r);
        V forward=stroke.forward,up=stroke.up;
        Limb goal=a;
        float adjust=0;
        for(int k=0;k<4;k++){
            auto glove=stroke.pressure(pad.at,adjust);
            goal.aim(glove.fingers,glove.back);
            placeHand(goal,glove.wrist);
            V v=goal.end-goal.joint;
            float bend=atan2f(-dot(v,up),dot(v,forward))-atan2f(-dot(goal.along,up),dot(goal.along,forward));
            adjust+=std::clamp(bend-1.374f,0.f,.32f);
        }
        a.aim(lerp(a.along,goal.along,load),lerp(a.normal,goal.normal,load));
        a.open=lerp(a.open,1.f,load);
        V span=goal.end-a.root;
        V adjustRoot=span-norm(span,-up)*lerp(.625f,.629f,ease(.09f,.32f,stroke.t));
        a.root+=limit(adjustRoot,.031f)*load;
        placeHand(a,lerp(a.end,goal.end,load));
        turnPalm(a,last.arms[i],load*.473f,0);
        if(path.fast()){
            // Passing a vertical palm on the way out puts the tips
            // below the wrist. Once the shoulder is falling the loose
            // swing alone can drive them back down into a broad cap.
            // Keep the peel rising until the pads clear its far edge.
            float phase=path.handTime();
            if(phase>.566f&&phase<.884f){
                V tip=a.end+a.along*.192f-path.lip();
                float along=dot(tip,forward);
                float over=ease(-.053f,.017f,along)*ease(-.012f,.074f,path.depth-along);
                float clear=.009f+.026f*ease(.623f,.753f,phase);
                float low=clear-dot(tip,up);
                float lift=.5f*(low+sqrtf(low*low+.000049f));
                float roll=ease(.566f,.641f,phase)*ease(.884f,.779f,phase);
                if(over>0)placeHand(a,a.end+up*(std::min(.068f,lift)*roll*over));
            }
            // Moving a nearly straight wrist into the contact frame
            // changes its elbow plane too. Reproject on the final line
            // of support with the shoulder and wrist held fixed.
            now.elbow(a,i?1.f:-1.f,a.joint-a.root,&last.arms[i]);
        }
    }
    static void overEdge(Limb& arm,V edge,V out,V up){
        // A raised glove and a low elbow can still put the cuff through
        // the edge. Swing the elbow clear of the tangent to the sleeve.
        V d=arm.end-arm.joint;
        if(dot(arm.end-edge,up)<.01f||dot(d,out)>=0.f||dot(d,up)<=0.f)return;
        // The closest point on the sleeve can be the wrist itself.
        // Extending the forearm past the wrist on a flat press lifts
        // the glove even when the whole sleeve is in front of the wall.
        if(dot(arm.end-edge,out)>=.048f||dot(arm.joint-edge,up)>=.048f)return;
        V n=norm(out*dot(d,up)-up*dot(d,out),up);
        float gap=dot(arm.end-edge,n);
        if(gap>=.048f)return;
        // With the heel planted, move the elbow around the edge
        // before letting the wrist slip. The two tangent planes meet
        // along the crease and both ends of the cuff must clear it.
        float x=dot(arm.end-edge,out),y=dot(arm.end-edge,up);
        V radial=out*x+up*y;
        float length=len(radial);
        if(length>.032f&&y>0&&x>-.01f){
            if(length<.051f)placeHand(arm,arm.end+radial*((.051f-length)/length));
            float angle=atan2f(y,x);
            float arc=acosf(std::clamp(.048f/std::max(.051f,length),0.f,1.f));
            float a=std::clamp(angle-arc,0.f,pi*.5f);
            V plane=out*cosf(a)+up*sinf(a);
            clearJoint(arm,edge,plane,.059f);
            d=arm.end-arm.joint;
            if(dot(d,out)>=0.f||dot(d,up)<=0.f)return;
            n=norm(out*dot(d,up)-up*dot(d,out),up);
            gap=dot(arm.end-edge,n);
            if(gap>=.047f)return;
        }
        float shoulder=dot(arm.joint-edge,n);
        float need=std::max(0.f,(.053f-.19f*shoulder)/.81f-gap);
        placeHand(arm,arm.end+n*std::min(need,.091f));
    }
    // A hand rolls from fingers up on the vertical face to fingers
    // forward on the coping. Test both ends of the glove as well as the
    // wrist. The centre of a bent hand can miss a wall its fingers hit.
    static void brush(Limb& arm,V edge,V out,V up,bool below){
        float gap=dot(arm.end-edge,out);
        float lift=dot(arm.end-edge,up);
        if(gap>.284f||(!below&&lift>.278f))return;
        float approach=ease(.284f,.125f,gap);
        float roll=below?0.f:ease(-.053f,.036f,lift);
        float w=approach*(below?1.f:ease(.278f,.074f,lift));
        V fingers=norm(lerp(up,-out,roll),up);
        V palm=norm(lerp(out,up,roll),out);
        arm.aim(lerp(arm.along,fingers,w),lerp(arm.normal,palm,w));
        arm.open=lerp(arm.open,1.f,w);
        float back=0,rise=0;
        for(float t:{0.f,.067f,.124f,.199f}){
            V q=arm.end+arm.along*t-edge;
            float space=below?0.f:.013f*(1-ease(.091f,.042f,fabsf(lift))*ease(.81f,1.f,roll));
            float span=t==0?.035f:Posture::palm+.031f*(1-arm.open)+space
                +.021f*roll*(1-roll)*4.f;
            float dx=span-dot(q,out),dy=span-dot(q,up);
            if(dx<=0||(!below&&dy<=0))continue;
            if(below||lift<-.048f||(lift<.018f&&dx<dy))back=std::max(back,dx);
            else rise=std::max(rise,dy);
        }
        V avoid=out*back+up*rise;
        if(len2(avoid)>.00000001f)placeHand(arm,arm.end+avoid);
    }
    static void braceLeg(Limb& l,V point,V out,bool knee=true){
        V sole=l.end-l.normal*Posture::sole;
        V across=cross(l.along,l.normal);
        float gap=dot(sole-point,out)+std::min(-.069f*dot(l.along,out),.216f*dot(l.along,out))
                 -.056f*fabsf(dot(across,out));
        if(gap<0){
            l.end-=out*gap;
            l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
        }
        if(knee)clearJoint(l,point,out,.103f);
    }
    // Turn the sleeve with the arm. Near a wall the incoming running
    // stroke and the desired palm can point in opposite directions.
    // Transport the hand along the short arc before rolling it open.
    static void turnPalm(Limb& a,const Limb& old,float weight,float hook){
        V d=old.along,u=old.normal;
        float yaw=acosf(std::clamp(dot(d,a.along),-1.f,1.f));
        float bend=lerp(.231f,.395f,weight);
        V axis=norm(cross(d,a.along),old.normal);
        V along=yaw<bend?a.along:rotate(d,axis,bend);
        V before=Limb::carry(u,d,along),target=Limb::carry(a.normal,a.along,along);
        float roll=Limb::yaw(before,target,along);
        float speed=lerp(.172f,.314f,weight);
        if(yaw<bend&&fabsf(roll)<speed)return;
        V normal=rotate(before,along,std::clamp(roll,-speed,speed));
        float length=hook>0?.071f:.061f,depth=hook>0?hook:Posture::palm;
        V offset=(a.along-along)*length+(normal-a.normal)*depth;
        a.aim(along,normal);
        if(weight>.001f)placeHand(a,a.end+offset*weight);
    }
    // The wrist bends much farther in flexion than sideways. Turn
    // about the contact centre when the hand is bearing weight.
    static void wrist(Limb& a,float press,float hook){
        V w=norm(a.end-a.joint,a.along);
        V center=a.end+a.along*(hook>0?.071f:.061f)-a.normal*(hook>0?hook:Posture::palm);
        float spread=lerp(.282f,.471f,press);
        float bend=lerp(.406f,hook>.084f?1.14f:1.396f,press);
        float lateral=dot(w,cross(a.along,a.normal));
        float pitch=atan2f(dot(w,a.normal),dot(w,a.along));
        if(fabsf(lateral)<sinf(spread)&&fabsf(pitch)<bend)return;
        // A loaded hand can turn on the heel of the palm before lifting.
        if(press>.01f&&hook==0){
            float side=atan2f(lateral,dot(w,a.along));
            float excess=side-std::clamp(side,-spread,spread);
            float turn=std::clamp(excess,-.465f,.465f)*press;
            a.along=rotate(a.along,a.normal,-turn);
        }
        lateral=dot(w,cross(a.along,a.normal));
        pitch=std::clamp(atan2f(dot(w,a.normal),dot(w,a.along)),-bend,bend);
        float sideways=std::clamp(lateral,-sinf(spread),sinf(spread));
        V limit=(a.along*cosf(pitch)+a.normal*sinf(pitch))*sqrtf(1.f-sideways*sideways)
                +cross(a.along,a.normal)*sideways;
        V axis=cross(limit,w);
        float turn=atan2f(len(axis),dot(limit,w));
        axis=norm(axis,a.normal);
        a.aim(rotate(a.along,axis,turn),rotate(a.normal,axis,turn));
        if(press>.01f){
            V to=center-a.along*(hook>0?.071f:.061f)+a.normal*(hook>0?hook:Posture::palm);
            placeHand(a,lerp(a.end,to,press));
        }
    }
    static void ankle(Limb& l,float support){
        V leg=norm(l.joint-l.end,l.normal);
        float bend=lerp(.819f,1.119f,support);
        float extent=acosf(std::clamp(dot(l.normal,leg),-1.f,1.f));
        if(extent<=bend)return;
        V axis=norm(cross(l.normal,leg),cross(l.along,l.normal));
        float adjust=(extent-bend)*(1.f-support);
        l.aim(rotate(l.along,axis,adjust),rotate(l.normal,axis,adjust));
    }
    // Use the full moving segments. At the crossover of two feet the
    // knees can still have several inches of daylight between them.
    struct LinkShape {
        V a,b;
        float radius;
        static LinkShape on(const Limb& l,int part){
            if(part==0)return {lerp(l.root,l.joint,.185f),l.joint,.089f};
            if(part==1)return {l.joint,l.end,.067f};
            V heel=l.end-l.normal*.041f;
            return {heel-l.along*.026f,heel+l.along*.186f-l.normal*.012f,.069f};
        }
        LinkShape mid(LinkShape past)const{
            return {lerp(past.a,a,.5f),lerp(past.b,b,.5f),radius};
        }
        V nearest(LinkShape other,float& p,float& q)const{
            V u=b-a,v=other.b-other.a,w=a-other.a;
            float aa=len2(u),bb=dot(u,v),cc=len2(v),dd=dot(u,w),ee=dot(v,w);
            p=sat((bb*ee-cc*dd)/std::max(.00000001f,aa*cc-bb*bb));
            q=sat((bb*p+ee)/cc);
            p=sat((bb*q-dd)/aa);
            return w+u*p-v*q;
        }
    };
    // With a loaded shoe, pivot the knee around the hip-ankle line.
    // Let the swinging leg give at the hip. Both rotations preserve
    // the knee flexion and lengths of the two bones.
    struct HipTurn {
        V axis,swing;
        float twist;
        float prepare(const Limb& l,int part,float t,V away,float load,V n,float glide){
            float knee=part==0?lerp(.185f,1.f,t):part==1?1.f-t:0.f;
            V upper=l.joint-l.root,lower=l.end-l.root;
            axis=norm(lower);
            V turn=cross(upper,away)*knee;
            twist=dot(turn,axis);
            V lever=turn+cross(lower,away)*(part==0?0.f:1.f-knee);
            swing=reject(lever,axis)*lerp(.711f,.019f,load);
            if(glide>0){
                // The feet may skid apart on the surface. Turning in
                // its plane also preserves the heel and knee heights.
                swing=lerp(swing,n*(dot(lever,n)*.711f*(1.f-load)),glide);
                twist*=1.f-glide;
            }
            return dot(swing,lever)+twist*dot(turn,axis);
        }
        void yield(Limb& l,float amount)const{
            V omega=swing+axis*twist;
            float speed=len(omega);
            if(speed<.00001f)return;
            V n=omega/speed;
            float turn=std::min(.129f,speed*amount);
            l.joint=l.root+rotate(l.joint-l.root,n,turn);
            l.end=l.root+rotate(l.end-l.root,n,turn);
        }
    };
    // From rest the palm may start closer to a partition than its
    // elbow. Probe at both heights so a diagonal wall can redirect
    // the whole free arm through the windup and the return to idle.
    void besideWall(const Runner& r,Scene scene,Limb& a){
        for(V at:{a.joint,a.end+a.along*.171f}){
            V axis=reject(at-r.p,r.up);
            float reach=len(axis);
            if(reach<.134f)continue;
            auto hit=ray(at-axis,axis/reach,reach+.154f,scene);
            if(!hit||fabsf(dot(hit.normal,r.up))>.461f)continue;
            V n=hit.normal;
            float wrist=dot(a.end-hit.point,n);
            float tip=wrist+std::min(dot(a.along,n),dot(norm(a.end-a.joint),n))*.183f;
            float cuff=dot(a.joint-hit.point,n);
            float avoid=std::max({.048f-wrist,.038f-tip,.078f-cuff});
            if(avoid<=0)continue;
            placeHand(a,a.end+n*avoid);
            clearJoint(a,hit.point,n,.074f);
        }
    }
    // Leave room for the rolled sleeve when the arms settle at the
    // sides. Carry the point of the elbow around the jacket before the
    // wrist straightens. A straight translation would stretch the arm.
    void clearBelt(const Runner& r,int i){
        auto& a=now.arms[i];
        if(r.palms[i].fixed||r.wall||r.grip.active||r.scramble.active||r.seat.active||
           r.skid>0||r.reach.left>0||r.verticalJump.weight>0||(r.roll>0&&r.rollAge()<1.21f))return;
        V spine=norm(now.chest-now.pelvis,now.y);
        V out=norm(reject(now.shoulders,spine),now.x)*(i?1.f:-1.f);
        V front=cross(spine,out);
        V upper=a.joint-a.root;
        V outside=a.joint-now.pelvis;
        float down=ease(.182f,.293f,-dot(upper,spine));
        float near=ease(.245f,.087f,fabsf(dot(outside,front)));
        float need=.288f-dot(outside,out);
        float shift=.5f*(need+sqrtf(need*need+.000144f))*near*down;
        if(shift<.0005f)return;
        V axis=norm(cross(upper,out),front);
        V next=rotate(upper,axis,std::min(.177f,shift/Posture::humerus));
        a.end+=(next-upper)*.783f;
        a.bend(next,Posture::humerus,Posture::forearm);
    }
    // The inside of the forearm and the open fingers pass the knee
    // at different times. Let the elbow lead the detour and keep the
    // wrist moving with the forearm. Do not unseat a planted hand.
    void clearKnees(const Runner& r,int i){
        auto& arm=now.arms[i];
        float support=r.palms[i].weight;
        if(r.skid>0&&i==(r.slideLead<0))
            support=std::max(support,ease(.464f,.764f,r.slidePalm()));
        if(support>.98f||r.wall||(r.reach.left>0&&r.reach.crossing<=0)||r.grip.active||r.seated>.01f)return;
        V outside=now.waist*(i?1.f:-1.f);
        float give=1.f-support;
        // Keep a lane open for the knee through the drive out of a
        // slide. On a steep ramp the shin can rotate past the hand
        // in less time than it takes to lift the palm.
        if(r.skid>.02f&&r.slideDepth>r.skid&&i==(r.slideLead<0)){
            float lift=ease(.02f,.296f,r.skid)*ease(.672f,.486f,r.skid);
            const auto& l=now.legs[i];
            V fingers=arm.end+arm.along*.167f-arm.normal*.024f;
            float lane=dot(fingers-lerp(l.root,l.joint,.64f),outside);
            float clear=std::clamp(.166f-lane,0.f,.116f);
            float near=ease(.428f,.168f,fabsf(dot(fingers-l.joint,now.f)));
            placeHand(arm,arm.end+outside*(near*clear*lift*give));
        }
        for(const auto& leg:now.legs)for(int part=0;part<3;part++){
            auto obstacle=LinkShape::on(leg,part);
            if(len2(arm.end-obstacle.a)>sq(.998f))continue;
            for(int glove=0;glove<=1;glove++){
                LinkShape piece=glove?
                    LinkShape{arm.end,arm.end+arm.along*(.134f+.047f*arm.open)-arm.normal*.019f,.057f}:
                    LinkShape{arm.joint,arm.end,.069f};
                float u,v;
                V gap=piece.nearest(obstacle,u,v);
                float clearance=piece.radius+obstacle.radius+.008f;
                if(part==0)clearance+=(.017f+.027f*glove)*(1.f-v);
                if(r.reach.crossing>0&&glove)clearance+=.016f*ease(.111f,.183f,r.reach.runOut);
                if(r.reach.gather>0&&i!=(r.reach.lead>0)){
                    // The point of the elbow can skim the outside of
                    // the rising knee before the glove passes it.
                    clearance+=.021f*(1.f-u)*ease(.17f,.0f,r.reach.runOut);
                }
                if(len2(gap)>=sq(clearance+.04f))continue;
                V n=norm(gap,outside);
                V at=lerp(obstacle.a,obstacle.b,v);
                float depth=clearance-len(gap);
                float distance=.5f*(depth+sqrtf(depth*depth+.000324f));
                V avoid=n*(distance*give);
                if(!glove){
                    V before=arm.joint;
                    if(u<.98f){
                        V axis=norm(reject(n,norm(arm.end-arm.root)),n);
                        float margin=dot(arm.joint-at,axis)+lerp(.99f,.25f,u)*distance*give;
                        clearJoint(arm,at,axis,margin);
                    }
                    avoid*=u;
                    if(dot(arm.joint-before,n)<.63f*distance)
                        avoid+=n*((1.f-u)*distance*.34f*give);
                }
                placeHand(arm,arm.end+limit(avoid,.079f));
            }
        }
    }
    void separate(const Runner& r){
        auto load=[&](int i){
            float w=r.soles[i].fixed?r.soles[i].weight:0.f;
            if(r.takeoff.carries(i,r.kickOff))w=std::max(w,r.takeoffLoad());
            if(r.reach.high&&r.reach.left>0){
                w=std::max(w,r.reach.drive(i));
                if(i==(r.reach.lead>0))w=std::max(w,ease(.71f,.84f,r.reach.phase()));
            }else if(r.spring>0&&i!=(r.reach.lead>0))w=std::max(w,ease(.21f,.285f,r.spring));
            return w;
        };
        auto& a=now.legs[0];auto& b=now.legs[1];
        for(int pass=0;pass<6;pass++){
            bool moved=false;
            for(int i=0;i<3;i++)for(int j=0;j<3;j++){
                LinkShape left=LinkShape::on(a,i),right=LinkShape::on(b,j);
                float u,v;
                V gap=left.nearest(right,u,v);
                float room=left.radius+right.radius+.009f;
                if((i==2&&j==0)||(i==0&&j==2))
                    room+=.043f*ease(.296f,.818f,r.skid);
                if(i==0&&j==0&&r.reach.crossing>0)
                    room+=.018f*r.reach.crossingWeight();
                float phase=1;
                if(len2(gap)>=sq(room-.0003f)){
                    if(len2(gap)>sq(room+.223f))continue;
                    auto l0=left.mid(LinkShape::on(last.legs[0],i));
                    auto r0=right.mid(LinkShape::on(last.legs[1],j));
                    gap=l0.nearest(r0,u,v);
                    room-=.001f;
                    if(len2(gap)>=sq(room-.0003f))continue;
                    phase=.5f;
                }
                V n=norm(gap,-now.waist);
                HipTurn l,rh;
                float slide=r.grounded?ease(.367f,.639f,r.skid):0.f;
                if(slide>0&&i+j==2&&i!=1){
                    V left=norm(cross(r.slideNormal,now.f),-now.x);
                    n=norm(lerp(n,left,.84f*slide),left);
                }
                float response=l.prepare(a,i,u,n,load(0),r.slideNormal,slide)+rh.prepare(b,j,v,-n,load(1),r.slideNormal,slide);
                float step=(room-len(gap))/(phase*std::max(response,.00001f));
                l.yield(a,step);rh.yield(b,step);
                moved=true;
            }
            if(!moved)break;
        }
    }
    // A turn back towards the rail can start while the sweeping foot
    // is still in the air. Respect the far face as well as the floor
    // through the last part of the turn.
    void leaveBarrier(const Reach& path){
        V out=-path.out(),up=path.normal;
        V edge=path.lip()+out*path.depth;
        if(dot(now.pelvis-edge,out)>.995f)return;
        for(auto& l:now.legs){
            if(dot(l.end-edge,up)<.091f)
                braceLeg(l,edge+out*.014f,out,dot(l.joint-edge,up)<.092f);
        }
    }
    static void liftGlove(const Reach& path,Limb& a){
        if(path.runOut<.114f&&!path.released)return;
        V out=-path.out(),up=path.normal;
        V edge=path.lip()+out*path.depth;
        if(dot(a.root-edge,out)>.914f)return;
        float back=0,lift=0;
        V side=cross(a.along,a.normal);
        // The thickness of the padding is measured across the hand,
        // not down the finger. During release the fingertips can point
        // almost straight down.
        for(float t:{.0f,.086f,.142f,.194f}){
            V point=a.end+a.along*t-edge;
            float pad=t>.18f?.015f:.044f;
            float width=.021f+pad*fabsf(dot(a.normal,out))+.046f*fabsf(dot(side,out));
            float low=.018f+pad*fabsf(dot(a.normal,up))+.042f*fabsf(dot(side,up));
            if(dot(point,out)<width&&dot(point,up)<low){
                back=std::max(back,width-dot(point,out));
                lift=std::max(lift,low-dot(point,up));
            }
        }
        if(back>0)placeHand(a,a.end+(lift<back||lift<.127f?up*lift:out*back));
        overEdge(a,edge,out,up);
    }
    void advance(const Runner& r,Scene scene,float time){
        bool approaching=r.reach.crossing>0&&r.reach.left>0;
        float elapsed=r.reach.duration-r.reach.left;
        if(approaching&&!wasApproaching){
            entry.begin(last,now);entry.remaining=0;
        }else if(wasApproaching&&!approaching&&r.reach.left>0){
            entry.leave(last,now,.071f);
        }else if(following&&r.reach.released)entry.leave(last,now);
        bool fan=r.slide&&r.slideTime<=Runner::heelCommit*r.slideSpan&&!approaching;
        if(fan&&!balancing){entry.begin(last,now);entry.remaining=0;entry.released=0;}
        if(fan)entry.pushFoot(last,now,r);
        if(balancing&&!fan&&!r.slide&&!approaching&&r.skid>0){
            entry.leave(last,now,.126f);
            if(r.catchFront()&&r.buffer>0&&r.grounded)
                liftArm.begin(r.slideLead,now.arms,now.ribFrame());
        }
        if(r.verticalJump.phase==Runner::StandingJump::Loading&&r.skid>0&&r.verticalJump.weight==0){
            entry.leave(last,now,Runner::StandingJump::transfer);
            entry.plant=r.slideLead;
        }
        balancing=fan;
        wasApproaching=approaching;
        following=r.reach.crossing>0&&!r.reach.released;
        last=now;
        now=Posture(r,scene,time);
        bool fresh=!live||len2(previousFoot-r.p)>sq(1.08f)||dot(last.y,r.up)<.81f;
        if(fresh){
            entry.remaining=0;
            liftArm={};
            if(approaching||balancing)entry.begin(now,now);
            last=now;
            motion={};
            for(auto& shoe:catchShoe)shoe={};
            live=true;
        }else{
            // Work in the frame of the loaded foot. The collision volume
            // rises on the input tick, before the leg finishes extending.
            // Passing that rise into the spring applies the impulse twice.
            V travel=r.p-previousFoot;
            if(r.takeoff.sole.fixed&&r.takeoff.pressSpeed<=0)
                travel+=r.up*(previousLift-r.takeoff.lower);
            if(approaching){
                float lead=r.reach.duration-r.reach.crossing;
                entry.blend(now,elapsed,std::min(r.reach.fast()?.145f:.193f,.823f*lead),r.reach.fast());
                entry.approach(now,r.reach,elapsed);
            }else entry.follow(now,r,r.reach.left>0?reject(travel,r.up):travel);
            if(balancing)entry.balance(now,r);
            if(liftArm.age<SlideLift::span)
                liftArm.advance(r,now.arms,now.ribFrame());
            motion.follow(now,last,r,travel);
            // The sternum follows the feet through a fast impact. Keep
            // the hands free to reach their actual points of support.
            if(r.grounded&&r.strike>0&&(r.roll<=0||(r.rollAge()<.051f&&r.landingRoll.entry<.58f))){
                V before=last.chest+(r.p-previousFoot);
                V offset=now.chest-before;
                V delay=limit(offset,.048f)-offset;
                now.chest+=delay;
                V shift=last.shoulders+limit(now.shoulders-last.shoulders,.103f);
                V next=norm(shift,now.shoulders);
                for(int i=0;i<2;i++)now.arms[i].root+=delay+(next-now.shoulders)*(i?.193f:-.193f);
                now.shoulders=next;
            }
            for(int i=0;i<2;i++){
                auto& pad=r.palms[i];
                float grip=pad.fixed?pad.weight:0.f;
                if(pad.surface==Support::Ledge){
                    if(r.reach.crossing>0)grip=r.reach.contact();
                    else if(r.reach.high)grip*=ease(.13f,.31f,r.reach.phase())*ease(.85f,.68f,r.reach.phase());
                    else{
                        float gap=dot(r.reach.hand-r.p,r.reach.dir);
                        grip*=ease(1.262f,.731f,gap)*ease(-.215f,.137f,gap);
                        // When a jump turns into a side vault the palm can
                        // still be above the eyes. Lower it before locking.
                        V travel=now.arms[i].end-now.arms[i].root;
                        V prior=last.arms[i].end-last.arms[i].root;
                        grip=std::min(grip,.088f/std::max(.088f,len(travel-prior)));
                    }
                }
                if(r.grip.active&&(r.grip.overhead||i==(r.grip.hand>0)))grip=1;
                if(r.grounded&&pad.surface==Support::Climb){
                    V delta=now.arms[i].end-now.arms[i].root-(last.arms[i].end-last.arms[i].root);
                    grip*=ease(.171f,.068f,len(delta));
                }
                auto& foot=r.soles[i];
                if(r.roll>0)grip=RollMotion::palmLoad(r.rollAge(),i==(r.kickOff>0));
                float open=r.lean*(i?-1.f:1.f);
                float bank=pad.fixed||grip>0?0.f:ease(.004f,.086f,open);
                settle(now.arms[i],last.arms[i],false,grip,bank);
                float load=foot.fixed?foot.weight:0.f;
                if(r.reach.fast()&&!r.reach.released&&r.reach.descent>0&&i==(r.reach.lead>0)){
                    // At top speed the ground can move a full shin
                    // length in four ticks. A planted foot must follow
                    // its world contact even when the hip travels that
                    // quickly. Blend into that velocity before impact.
                    float till=r.reach.descent-r.reach.runOut;
                    float touch=ease(.051f,.009f,till)*ease(.096f,.036f,-till);
                    if(r.grounded&&!foot.fixed)touch*=ease(.128f,.065f,-till);
                    load=std::max(load,touch);
                }
                if(r.takeoff.carries(i,r.kickOff))load=std::max(load,r.takeoffLoad());
                if(r.plantedPair())load=1;
                if(r.reach.high&&r.reach.left>0&&i==(r.reach.lead>0)){
                    float plant=r.reach.plantTime(),t=r.reach.phase();
                    load=std::max(load,ease(plant-.144f,plant,t));
                }
                if(r.reach.high&&r.reach.left>0)load=std::max(load,r.reach.drive(i));
                auto& leg=now.legs[i];
                auto& prev=last.legs[i];
                if(foot.fixed&&foot.surface==Support::Floor&&r.grounded&&r.skid<=0&&r.reach.left<=0){
                    V axis=norm(cross(foot.along,foot.normal),now.x);
                    float prior=Posture::Limb::yaw(foot.along,prev.along,axis);
                    float target=Posture::Limb::yaw(foot.along,leg.along,axis);
                    float roll=std::clamp(target,prior-.305f,prior+.305f);
                    if(roll!=target&&target<-.017f){
                        V pivot=leg.end+leg.along*.148f-leg.normal*Posture::sole;
                        leg.aim(rotate(foot.along,axis,roll),rotate(foot.normal,axis,roll));
                        leg.end=pivot-leg.along*.148f+leg.normal*Posture::sole;
                        leg.bend(leg.joint-leg.root,Posture::thigh,Posture::shin);
                    }
                }
                // With a change of heading on the way up, the nominal
                // planting point can be further than the leg can cover
                // in a tick. Finish swinging the foot to it before load.
                if((foot.fixed&&foot.surface==Support::Floor)||r.takeoffLoad()>0){
                    float delta=len((leg.end-leg.root)-(prev.end-prev.root));
                    float mask=std::max({r.skid,r.compression,ease(.91f,.425f,dot(now.f,r.gait))});
                    if(r.takeoffLoad()>0)mask=std::max({r.skid,r.compression,ease(.965f,.605f,dot(r.forward,r.gait))});
                    if(r.strike>0&&(foot.weight<.999f||r.skid>0||fabsf(r.lean)>.03f))mask=1;
                    if(r.seated>.001f)mask=0;
                    float sweep=len(leg.along-prev.along);
                    load*=1-ease(.104f,.179f,delta)*ease(.0f,.24f,mask);
                    if(r.takeoffLoad()>0)load*=1-ease(.271f,.373f,sweep);
                }
                if((fabsf(r.lean)>.045f&&!r.wall)||(r.reachArm>.001f&&!r.reach.high)){
                    // The shoe still has to reach the new support.
                    float delta=len((leg.end-leg.root)-(prev.end-prev.root));
                    float sweep=len(leg.along-prev.along);
                    load*=ease(.186f,.094f,delta)*ease(.577f,.355f,sweep);
                }
                // Push from the folded leg, releasing the toe as the
                // knee runs out of extension. The next airborne target
                // can be beyond the last few degrees of a straight leg.
                if(r.takeoff.pressSpeed>0&&r.takeoff.carries(i,r.kickOff))
                    load*=ease(.881f,.698f,len(leg.end-leg.root));
                if(r.takeoff.pressSpeed>0&&r.takeoff.carries(i,r.kickOff)){
                    // As the ball leaves the ground, ease out of extension
                    // before the leg reaches its straight limit. Even a
                    // millimetre at the heel can snap a straight knee back.
                    V reach=leg.end-leg.root;
                    float over=len(reach)-.881f;
                    float give=.5f*(over+sqrtf(sq(over)+.002025f));
                    leg.end-=norm(reach)*give*ease(.707f,.869f,len(reach));
                    leg.bend(leg.joint-leg.root,Posture::thigh,Posture::shin);
                }
                settle(leg,prev,true,std::max(load,RollMotion::support(r,i)));
                if(r.roll>0&&r.landingRoll.entry<.999f&&r.rollAge()<.398f)
                    catchShoe[i].plant(RollMotion(r),leg,prev,motion.velocity[i],i?1.f:-1.f);
            }
        }
        for(int i=0;i<2;i++){
            auto& l=now.legs[i];
            float support=std::max(r.soles[i].weight,RollMotion::support(r,i));
            if(r.takeoff.carries(i,r.kickOff))support=std::max(support,r.takeoffLoad());
            if(r.plantedPair()&&!(entry.plant&&entry.remaining>0))support=1;
            if(i!=(r.reach.lead>0))support=std::max(support,r.reach.brace()*ease(.091f,.023f,r.reach.runOut));
            if(r.spring>0&&i!=(r.reach.lead>0))support=std::max(support,ease(.21f,.285f,r.spring));
            if(r.reach.high&&r.reach.left>0){
                support=std::max(support,r.reach.drive(i));
                if(i==(r.reach.lead>0)&&len2(r.reach.stepOn)>.001f)
                    support=std::max(support,ease(r.reach.plantTime()-.043f,r.reach.plantTime(),r.reach.phase()));
            }
            bool leading=i==(r.slideLead>0);
            float onHeel=leading?r.slideStop()*ease(.162f,.21f,1.f-r.skid)*ease(.83f,.677f,1.f-r.skid):0.f;
            ankle(l,std::max({support,r.skid,onHeel}));
            if(i==(r.slideLead<0)&&r.grounded&&r.skid>.231f){
                // Carry the instep with the shin. As the hip lifts the
                // knee, the weight passes onto the corner of the toe.
                V knee=norm(l.joint-l.end,l.normal);
                V face=norm(reject(l.joint-l.root,knee),l.along);
                float turn=Limb::yaw(face,l.along,knee);
                constexpr float give=.407f;
                float shift=std::clamp(turn,-give,give)-turn;
                float swivel=ease(.231f,.481f,r.skid)*(1.f-support);
                swivel*=ease(1.1f,.53f,dot(knee,norm(l.root-l.joint)));
                l.aim(rotate(l.along,knee,shift*swivel),rotate(l.normal,knee,shift*swivel));
            }
            l.forefoot=std::max(0.f,last.legs[i].forefoot-.193f);
            if(r.grounded&&r.reach.fast()&&r.reach.descent>0&&r.reach.recovery()<.153f){
                V n=r.floorN;
                float roll=asinf(std::clamp(-dot(l.along,n),0.f,.873f));
                float height=dot(l.end-l.normal*Posture::sole+l.along*.148f-r.p,n);
                l.forefoot=std::max(l.forefoot,roll*ease(.082f,.002f,height));
            }
            const auto& path=r.reach;
            bool clearing=path.descent>0&&!path.pushed()&&!path.released&&
                          !r.grounded&&path.runOut<.184f;
            if(path.crossing>0&&(path.left>0||clearing)){
                // Keep the foot on the approach pavement as it pushes
                // off. Once clear, carry the heel, ball and raised toe
                // above both edges until the whole shoe has passed.
                V n=path.normal,out=path.out();
                V sole=l.end-l.normal*Posture::sole;
                float lift=0;
                bool loaded=path.fast()&&i==(path.lead>0)&&path.vaultTime()<-.085f;
                if(loaded){
                    float roll=asinf(std::clamp(-dot(l.along,n),0.f,.866f));
                    float gap=dot(sole+l.along*.148f-path.from,n);
                    l.forefoot=std::max(l.forefoot,roll*ease(.093f,.002f,gap));
                }
                float width=.055f*fabsf(dot(cross(l.along,l.normal),out));
                float side=.051f*fabsf(dot(cross(l.along,l.normal),n));
                for(float end:{-.085f,-.028f,.036f,.091f,.15f,.206f}){
                    V shoe=sole+l.along*end;
                    float pos=dot(shoe-path.lip(),out);
                    float gap=std::max(pos,-pos-path.depth)-width;
                    float past=clearing&&pos<0?.132f+.034f*std::min(11.9f,path.carry):.132f;
                    float reach=ease(past,.016f,gap);
                    float height=dot(path.hand-shoe,n)+side;
                    float ground=height-path.rise;
                    if(loaded&&end>.15f)ground+=dot(l.along,n)*(end-.148f);
                    if(pos<-path.depth)ground+=path.descent>0?-1.f:dot(path.to-path.from,n);
                    float wave=std::min(1.f,std::max(0.f,.061f-gap)*6.5f);
                    float support=i!=(path.lead>0)?path.brace():0.f;
                    float need=height+lerp(.036f,.003f,support)*reach;
                    float trim=end>.16f?.018f:end<-.08f?.008f:0.f;
                    lift=std::max(lift,std::max(ground-trim,need*reach-trim*wave));
                }
                if(lift>0){
                    V hint=l.joint-l.root;
                    l.end+=n*std::min(lift,.187f);
                    l.bend(hint,Posture::thigh,Posture::shin);
                }
            }
            // Once a shoe plants it has its own measured ground point.
            // This can differ from the pelvis plane on a curved canopy.
            bool rising=r.compression>.027f&&r.groundKind!=Kind::Stair;
            if((r.skid>0||rising)&&r.grounded&&!r.seat.active&&support<.98f){
                SlideMotion plane(r,now.f);
                V n=plane.n;
                V heel=l.end-l.normal*Posture::sole;
                float edge=fabsf(dot(cross(l.along,l.normal),n));
                // The outside edge of the folded shoe is wider at the
                // ball. Roll off the edge onto the sole during the push.
                float width=.043f+.024f*ease(.061f,.643f,r.skid);
                width+=.014f*ease(.501f,.652f,r.skid)*ease(.87f,.743f,r.skid);
                float back=.068f;
                if(leading){
                    float tilt=std::max(ease(.07f,.586f,edge),onHeel);
                    width=lerp(width,SlideStop::edge,tilt);
                    back=lerp(back,SlideStop::heel,tilt);
                }
                // With the foot free to roll, use the flexing ball of
                // the shoe as the pivot, the same as in the foot rig.
                float unroll=r.skid>0?0:ease(.829f,.451f,r.compression);
                float ball=lerp(.187f,.148f,unroll);
                float gap=dot(heel-plane.at,n)+std::min(-back*dot(l.along,n),ball*dot(l.along,n))
                    -width*edge;
                if(r.slideStop()>0&&i==(r.slideLead<0))
                    gap-=r.slideStop()*std::max(0.f,-dot(l.along,n))*.019f;
                if(gap<.004f){
                    V span=l.end-l.root;
                    l.end+=n*(.004f-gap);
                    // At toe-off the leg can still be near extension.
                    // Swing the heel around the loaded hip. A vertical
                    // correction alone would shorten the leg and give
                    // the knee a second bend on the very same tick.
                    if(r.slide&&i==(r.slideLead<0)){
                        float reach=-dot(span,plane.along);
                        float follow=ease(.168f,.419f,reach)*ease(.467f,.271f,r.skid);
                        float spare=len2(span)-len2(reject(l.end-l.root,plane.along));
                        float arc=sqrtf(std::max(0.f,spare))-reach;
                        l.end-=plane.along*(std::clamp(arc,0.f,.104f)*follow);
                    }
                    if(!fresh&&unroll>0&&!r.soles[i].fixed&&r.soles[i].weight>0){
                        // The ground takes away some of the ankle's
                        // vertical travel. Continue around the hip until
                        // the knee can bend far enough to swing through.
                        V reach=l.end-l.root;
                        V flat=reject(reach,n);
                        const auto& old=last.legs[i];
                        float knee=dot(norm(old.joint-old.root),norm(old.end-old.joint));
                        float flex=acosf(std::clamp(knee,-1.f,1.f))+.191f;
                        float span2=sq(Posture::thigh)+sq(Posture::shin)
                            +2*Posture::thigh*Posture::shin*cosf(std::min(pi,flex));
                        float arc=sqrtf(std::max(0.f,span2-sq(dot(reach,n))))-len(flat);
                        l.end+=norm(flat)*std::clamp(arc,0.f,.093f)*ease(.17f,.363f,len(flat))*unroll;
                    }
                    l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                }
                clearJoint(l,plane.at,n,.103f);
            }
            // The retiring shoe has left its lock but can still be
            // crossing the tread as the other knee absorbs the landing.
            bool leaving=r.takeoff.sole.fixed&&r.takeoff.age<r.takeoff.lift+.087f;
            bool passing=r.verticalJump.weight>0&&r.verticalJump.phase==Runner::StandingJump::Leaving;
            bool trailing=r.step.active&&r.step.rim>0&&i==(r.step.side>0)&&
                !r.soles[i].fixed&&r.step.distance>r.step.release&&
                r.step.distance<r.step.release+.86f;
            bool edge=r.leap.stepOff&&(r.grounded?r.strike>0:r.airTime<.319f);
            if(trailing||edge){
                // A boot can bridge a roof lip on departure or straddle
                // the first tread after impact. Check the heel and ball
                // separately as the knee folds.
                V sole=l.end-l.normal*Posture::sole;
                // Include the back of the contact patch even when
                // its centre has just gone past a sharp corner.
                V heel=norm(reject(l.along,r.up),now.f)*.029f;
                float lift=0;
                for(float end:{-.077f,.062f,.15f,.217f}){
                    V at=sole+l.along*end;
                    auto floor=Footfall::ground(scene,at-heel,r.up);
                    if(!floor)continue;
                    V n=floor.hit->stairs()?floor.hit->localUp:floor.normal;
                    float width=.043f*fabsf(dot(cross(l.along,l.normal),n));
                    float gap=dot(at-floor.hit->treadAt(floor.point),n)-width;
                    if(end>.14f){
                        float roll=asinf(std::clamp(-dot(l.along,n),0.f,.846f));
                        l.forefoot=std::max(l.forefoot,roll*ease(.089f,.003f,gap));
                        if(end>.2f){
                            V toes=rotate(l.along,norm(cross(l.along,l.normal),now.x),roll);
                            gap+=dot((toes-l.along)*.069f,n)+.002f;
                        }
                    }
                    if(gap<.002f&&gap>-.293f)
                        lift=std::max(lift,(.002f-gap)/std::max(.62f,dot(n,r.up)));
                }
                if(lift>0){
                    l.end+=r.up*lift;
                    l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                }
            }
            if((r.grounded||leaving)&&!r.slide&&r.skid<=0&&!r.wall&&!r.seat.active&&
               !r.scramble.active&&!r.grip.active&&r.reach.left<=0&&r.roll<=0&&
               (passing||!r.soles[i].fixed||support<.983f)&&(passing||!leaving||!r.takeoff.carries(i,r.kickOff)||r.takeoffLoad()<.997f)){
                V sole=l.end-l.normal*Posture::sole;
                if(dot(sole-r.p,r.grounded?r.floorN:r.up)<.224f){
                    auto base=Footfall::ground(scene,sole,r.up);
                    if(base){
                        V n=base.hit->stairs()?base.hit->localUp:base.normal;
                        float gap=dot(sole-base.hit->treadAt(base.point),n)+
                            std::min(-.068f*dot(l.along,n),.148f*dot(l.along,n))
                            -.04f*fabsf(dot(cross(l.along,l.normal),n));
                        if(leaving&&gap>-.108f&&gap<.086f){
                            float pitch=asinf(std::clamp(-dot(l.along,n),0.f,.933f));
                            l.forefoot=std::max(l.forefoot,pitch*ease(.086f,.004f,gap));
                        }
                        if(gap<0&&gap>-.108f){
                            l.end-=n*gap;
                            l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                        }
                    }
                }
            }
            // On a regular stride each knee opens on its own side of
            // the pelvis. Enforce that on the actual hinge circle after
            // smoothing, including the folded phase of a crouch jump.
            // Vaults, rolls and wall contacts use their own bend planes.
            float turn=std::max({r.seated,r.reachArm,r.ascent,r.swing,fabsf(r.lean)});
            if(r.skid<=0&&r.roll<=0&&r.spring<=0&&!r.wall&&turn<.16f&&len2(now.wallOut)<.1f){
                V outside=now.x*(i?1.f:-1.f);
                clearJoint(l,now.pelvis,outside,.094f-.364f*ease(.042f,.16f,turn));
            }
            if(r.wall)braceLeg(l,r.wallPoint,r.wallN);
        }
        if(len2(now.wallOut)>.9f)for(int i=0;i<2;i++){
            V out=now.wallOut,post=now.wallAt;
            if(!r.scramble.active){
                braceLeg(now.legs[i],post,out);
                if(r.wallSoon>.4f)sleeve(now.arms[i],post,out);
                continue;
            }
            braceLeg(now.legs[i],post,out);
            brush(now.arms[i],post,out,norm(reject(r.up,out),r.up),true);
            clearJoint(now.arms[i],post,out,.078f);
        }
        if(r.wall)for(auto& arm:now.arms)sleeve(arm,r.wallPoint,r.wallN);
        if(r.reachArm>.02f&&!r.reach.high&&r.reach.crossing==0){
            // The far leg crosses the rail before the trailing heel.
            // Lift the whole shoe until both ends clear the top.
            V n=r.reach.normal,out=r.reach.out(),edge=r.reach.hand;
            for(auto& l:now.legs){
                // The knee crosses first. Raise the thigh and carry the
                // unloaded heel with it, preserving the bend. Twisting the
                // knee around a fixed ankle can flip to the other side of
                // the hinge circle while the lower leg is folded back.
                float at=dot(l.joint-r.reach.lip(),out);
                float outside=std::max(at,-at-r.reach.depth);
                float hip=dot(l.root-edge,n);
                float target=lerp(-.324f,.139f,ease(.583f,.115f,outside));
                float height=dot(l.joint-edge,n);
                if(hip>.021f&&height<target){
                    V axis=norm(cross(l.joint-l.root,n),now.x);
                    float pitch=asinf(std::clamp((height-hip)/Posture::thigh,-1.f,1.f));
                    float goal=asinf(std::clamp((target-hip)/Posture::thigh,-1.f,1.f));
                    float turn=(goal-pitch)*ease(.021f,.211f,hip)*ease(.13f,.613f,r.reachArm);
                    V lift=rotate(l.joint-l.root,axis,turn)-(l.joint-l.root);
                    l.joint+=lift;l.end+=lift;
                }
                V sole=l.end-l.normal*Posture::sole;
                V across=cross(l.along,l.normal);
                float left=dot(sole-edge,out)+std::min(-.069f*dot(l.along,out),.215f*dot(l.along,out));
                float right=dot(sole-edge,out)+std::max(-.069f*dot(l.along,out),.215f*dot(l.along,out));
                float near=std::max(left-r.reach.inset,-right+r.reach.inset-r.reach.depth)-.058f*fabsf(dot(across,out));
                float clear=dot(sole-edge,n)+std::min(-.072f*dot(l.along,n),.218f*dot(l.along,n))
                    -.054f*fabsf(dot(across,n));
                if(near<.744f&&clear<.032f){
                    float load=ease(.744f,.058f,near);
                    float lift=lerp(.096f,.15f,ease(.24f,.038f,near));
                    l.end+=n*(std::min(lift,.032f-clear)*load);
                    l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                }
            }
            auto& arm=now.arms[r.reach.lead>0];
            auto& hand=r.palms[r.reach.lead>0];
            if(hand.surface==Support::Ledge&&len2(arm.end-hand.at)<sq(.324f)){
                float load=ease(.271f,.105f,len(arm.end-hand.at))*ease(-.093f,.148f,dot(edge-r.p,r.reach.dir));
                arm.aim(lerp(arm.along,hand.along,load),lerp(arm.normal,hand.normal,load));
                arm.open=lerp(arm.open,1.f,load);
                if(hand.fixed&&load>0){
                    V wrist=hand.at+arm.normal*Posture::palm-arm.along*.061f;
                    V span=wrist-arm.root;
                    arm.root+=limit(span-limit(span,.606f),.038f)*load;
                    placeHand(arm,arm.end+limit(wrist-arm.end,.04f)*load);
                    // Leave enough forearm angle for the heel of the
                    // hand to stay down without overextending the wrist.
                    clearJoint(arm,arm.end,-hand.along,lerp(-.219f,.068f,load));
                }
                float d=dot(arm.end-hand.at,n)+std::min(0.f,dot(arm.along,n)*.192f);
                if(d<Posture::palm)placeHand(arm,arm.end+n*(Posture::palm-d)*load);
            }
        }
        if(r.reach.high&&r.reach.left>0)for(int i=0;i<2;i++){
            auto& palm=r.palms[i];
            if(palm.surface!=Support::Ledge)continue;
            auto& arm=now.arms[i];
            V up=palm.normal,out=-palm.along;
            V edge=r.reach.lip();
            brush(arm,edge,out,up,false);
            // The wrist can flex while loaded. Preserve the point on the
            // heel of the hand as the deck moves and the forearm rolls.
            float phase=r.reach.phase();
            float letGo=ease(.185f,.0f,r.reach.release(i));
            float planted=ease(.18f,.232f,phase)*letGo*palm.weight;
            if(planted>0){
                V heel=arm.end+arm.along*.061f-arm.normal*Posture::palm;
                V goal=palm.at+r.reach.rollPalm(i,up);
                // The near shoulder rises to let the elbow fold on a
                // diagonal catch with the wrist tucked under the ribs.
                V wrist=arm.end+limit(goal-heel,.074f)*planted;
                // Let the scapula rise while the other hand takes its
                // share of the catch. A hand directly above a compressed
                // shoulder leaves no room for flexion at the elbow.
                V spine=norm(now.chest-now.pelvis,now.y);
                V front=norm(cross(spine,now.shoulders),now.f);
                V d=wrist-arm.root;
                float tight=ease(.226f,-.065f,dot(d,front))*ease(-.061f,.135f,dot(d,spine));
                float shrug=std::max(.105f*ease(.214f,.061f,len(d)),.071f*tight);
                V outside=now.shoulders*(i?1.f:-1.f);
                float narrow=ease(.028f,.139f,-dot(d,outside))*ease(.21f,.356f,dot(d,spine));
                arm.root+=(spine*shrug-front*(.102f*tight))*planted;
                arm.root-=(outside*.047f+front*.083f)*narrow*planted;
                placeHand(arm,wrist);
            }
            // Start with elbows either side of the chest. Sweep them
            // behind the wrists as the weight moves onto the palms.
            float turn=ease(.26f,.516f,phase);
            float load=ease(.122f,.275f,phase)*(1.f-r.reach.release(i));
            if(load>0){
                V side=r.reach.edge*(i?1.f:-1.f);
                float fold=ease(.331f,r.reach.seatTime(i)+.019f,phase);
                V target=side*lerp(.842f,.686f,turn)+out*(1.217f*turn)
                         +up*lerp(-.622f,.276f,fold);
                if(r.palms[1-i].surface==Support::Climb)target=side*.831f+out*.42f-up*.233f;
                V before=arm.joint-arm.root;
                arm.bend(lerp(before,norm(target)*.32f,load),Posture::humerus,Posture::forearm);
            }
            if(dot(arm.joint-edge,up)<.079f&&dot(arm.joint-edge,out)<.103f){
                clearJoint(arm,edge,out,.078f+.025f*ease(-.185f,-.065f,dot(arm.joint-edge,up)));
                if(dot(arm.joint-edge,out)<.079f&&dot(arm.joint-edge,up)>-.121f)
                    clearJoint(arm,edge,up,.079f);
            }
            // Leave room between the forearms for the leading knee.
            // Keep the elbow outside the shoulder on the way back, too.
            float channel=ease(.531f,.687f,phase)*ease(.994f,.838f,phase);
            V side=r.reach.edge*(i?1.f:-1.f);
            clearJoint(arm,arm.root,side,lerp(-.128f,.138f,channel));
            overEdge(arm,edge,out,up);
            aroundLip(arm,last.arms[i],false,edge,out,up);
        }
        if(r.reach.high&&r.reach.left>0){
            V n=r.reach.normal,out=norm(cross(r.reach.edge,n),-r.reach.dir);
            V corner=r.reach.lip();
            for(int i=0;i<2;i++){
                auto& l=now.legs[i];
                if(dot(l.end-corner,n)<-.12f&&r.reach.drive(i)<.1f)braceLeg(l,corner,out,false);
                V sole=l.end-l.normal*Posture::sole;
                // A planted toe can be below the sill even after the
                // knee has cleared it. Test the entire footprint.
                float lift=0,back=0;
                // Once the foot is on the deck, the toe bends around
                // the ball. The pointed end of a rigid sole would lift
                // the supporting ankle a second time on toe-off.
                float planted=i==(r.reach.lead>0)&&len2(r.reach.stepOn)>.001f?
                    ease(r.reach.plantTime()-.071f,r.reach.plantTime(),r.reach.phase()):0.f;
                for(float d:{-.073f,.0f,.148f,.225f}){
                    V q=sole+l.along*lerp(d,std::min(.148f,d),planted)-corner;
                    float width=d>.18f?.018f:.05f;
                    V side=cross(l.along,l.normal)*width;
                    float press=r.reach.drive(i);
                    V toe=lerp(q,l.end-l.normal*.078f+l.along*.217f-corner,d>.2f?press:0.f);
                    float dx=.005f*(1.f-press)+fabsf(dot(side,out))-dot(toe,out);
                    float dy=.004f+fabsf(dot(side,n))-dot(q,n);
                    if(dy>0&&dx>0){back=std::max(back,dx);lift=std::max(lift,dy);}
                }
                if(lift>0){
                    l.end+=lift<=back?n*lift:out*back;
                    // Let the hip rise with the heel at full knee flexion.
                    V span=l.end-l.root;
                    float folded=Posture::thigh*.523f;
                    if(len2(span)<sq(folded))l.root-=norm(span,-n)*(folded-len(span));
                    l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
                }
                aroundLip(l,last.legs[i],true,corner,out,n);
            }
        }
        if(r.roll>0)for(int i=0;i<2;i++){
            auto& l=now.legs[i];
            V n=r.floorN,at=r.p+(r.up-n)*radius;
            V sole=l.end-l.normal*Posture::sole;
            float pitch=dot(l.along,n);
            float depth=dot(l.normal,n);
            float underside=std::min(-.066f*pitch,.139f*pitch);
            underside=std::min(underside,.194f*pitch+.004f*depth);
            underside=std::min(underside,.216f*pitch+.014f*depth);
            float clearance=dot(sole-at,n)+underside-.038f*fabsf(dot(cross(l.along,l.normal),n));
            if(clearance<.001f){
                l.end+=n*(.001f-clearance);
                l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
            }
            clearJoint(l,at,n,.097f);
            sleeve(now.arms[i],at,n);
        }
        for(int i=0;i<2;i++){
            auto& a=now.arms[i];
            auto& pad=r.palms[i];
            float press=0,hook=0;
            if(pad.surface==Support::Climb||pad.surface==Support::Wall)press=pad.weight;
            if(r.reachArm>0&&pad.surface==Support::Ledge&&(r.reach.high||i==(r.reach.lead>0))){
                float t=r.reach.phase();
                float gap=dot(r.reach.hand-r.p,r.reach.dir);
                press=r.reach.crossing>0?r.reach.contact():pad.weight*(r.reach.high?ease(.017f,.172f,t)*(1.f-r.reach.release(i)):
                       ease(1.21f,.64f,gap)*ease(-.251f,.159f,gap));
            }
            if(r.roll>0)press=std::max(press,RollMotion::palmLoad(r.rollAge(),i==(r.kickOff>0)));
            bool slidingHand=i==(r.slideLead<0);
            if(slidingHand)press=std::max(press,ease(.493f,.843f,r.slidePalm()));
            if(i==0)press=std::max(press,r.seated);
            if(r.grip.active&&(r.grip.overhead||i==(r.grip.hand>0))){
                press=1;hook=r.grip.depth();
            }
            if(r.wall&&r.wallSide==(i?1:-1)){
                press=std::max(press,.816f);
                if(pad.fixed&&pad.surface==Support::Wall)clearJoint(a,a.end,-a.along,.081f);
            }
            if(r.scramble.active)press=std::max(press,r.ascent);
            bool onEdge=(r.reach.high&&r.reach.left>0)||(r.skid>0&&slidingHand);
            bool recover=r.wall&&r.wallSide==(i?1.f:-1.f)&&!pad.fixed;
            now.elbow(a,i?1.f:-1.f,a.joint-a.root,&last.arms[i]);
            if(!onEdge&&!recover)turnPalm(a,last.arms[i],press,hook);
            if(r.reach.crossing<=0||pad.surface!=Support::Ledge||press<.753f)wrist(a,press,hook);
            if(onEdge||recover)turnPalm(a,last.arms[i],press*.363f,hook);
            if(slidingHand&&r.skid>.053f&&r.grounded){
                SlideMotion plane(r,now.f);
                float load=ease(.569f,.843f,r.slidePalm());
                float arm=ease(.053f,.471f,r.skid)*(1.f-r.slideStop()*ease(.773f,.354f,r.skid))*(1.f-now.vertical.weight);
                V wrist=plane.hand(r,a.root);
                // Move the glove to the ground before solving the
                // hinge. Pinning the forearm along the slide tangent
                // can reverse the bend while leaving the glove flat.
                a.end=lerp(a.end,wrist,load);
                float side=i?1.f:-1.f;
                V hint=now.elbowPlane(a,side,.308f+.19f*r.slideDrive());
                V line=norm(a.end-a.root,-plane.n);
                V old=norm(reject(a.joint-a.root,line),hint);
                a.bend(lerp(old,hint,arm),Posture::humerus,Posture::forearm);
                V tangent=norm(reject(a.end-a.joint,plane.n),plane.across*side);
                V fore=norm(a.end-a.joint,tangent);
                // Let the heel of the glove lift as the shoulder rises
                // over it. Keep the fingertips trailing across the
                // surface while the wrist straightens on release.
                float roll=ease(.57f,.962f,dot(-fore,plane.n));
                roll*=ease(.31f,.636f,r.skid)*ease(1.161f,.831f,r.skid);
                roll*=1.f-r.slideStop()*ease(.877f,.701f,r.skid);
                float turn=std::max(load,ease(.522f,.81f,r.slidePalm()));
                V fingers=norm(lerp(fore,tangent,turn*(1.f-.592f*roll)),tangent);
                V shaft=norm(cross(a.joint-a.root,fore),now.shoulders)*side;
                V dorsal=Posture::Limb::carry(shaft,fore,fingers);
                V back=lerp(dorsal,plane.n,load);
                a.aim(lerp(a.along,fingers,arm),lerp(a.normal,back,arm));
            }
            if(slidingHand&&r.skid>.246f&&r.grounded){
                SlideMotion plane(r,now.f);
                V edge=cross(a.along,a.normal);
                // When the palm rolls up, only the fingertips still
                // brush the floor. Using the full palm width there
                // makes them rise off the surface and touch twice.
                float pitch=-dot(a.along,plane.n);
                float tip=r.slideStop()*ease(.242f,.457f,pitch);
                float width=lerp(.046f,.012f+.024f*ease(.446f,.745f,pitch),tip);
                float lift=.009f*tip*ease(.177f,.303f,1.f-r.skid);
                float offset=lift+width*fabsf(dot(edge,plane.n));
                float pad=Posture::palm-.009f*tip;
                float depth=dot(a.end-a.normal*pad-plane.at,plane.n)-offset;
                float gap=depth+std::min(.013f*dot(a.along,plane.n),.193f*dot(a.along,plane.n));
                if(gap<.001f)placeHand(a,a.end+plane.n*(.001f-gap));
            }
            if(i==0&&r.seat.active&&r.seated>.48f){
                V n=r.seat.facing(r.up);
                V rest=r.p-r.up*r.seat.clearance(r.up)+r.seat.palm();
                V glove=rest+a.normal*.043f-a.along*.062f;
                placeHand(a,lerp(a.end,glove,ease(.48f,.968f,r.seated)));
                clearJoint(a,rest,n,.072f);
            }
            float load=pad.fixed?ease(.492f,.991f,pad.weight):0.f;
            if(r.reach.crossing>0&&pad.surface==Support::Ledge)load=r.reach.contact();
            if(pad.surface==Support::Ledge&&r.reach.high)load*=ease(.138f,.246f,r.reach.phase())*(1.f-r.reach.release(i));
            if(slidingHand)load=std::max(load,ease(.179f,.513f,r.skid));
            if(i==0)load=std::max(load,r.seated);
            if(hook>0)load=1;
            a.rollHand(i?1.f:-1.f,load,last.arms[i],r.wall&&r.wallSide==(i?1:-1));
            if(hook>0&&!r.grip.overhead){
                // Seat the width of the palm against the cylinder. Rolling
                // past vertical would drive the thumb into the upright.
                V outward=norm(reject(a.normal,r.grip.pole),a.normal);
                a.aim(reject(a.along,outward),outward);
                V end=r.grip.pivot-a.along*.071f+a.normal*hook;
                placeHand(a,end);
            }
            if(r.wall&&pad.fixed&&pad.surface==Support::Wall&&pad.weight>.74f){
                float load=ease(.74f,1.f,pad.weight);
                a.aim(a.along,lerp(a.normal,pad.normal,load));
                V tangent=norm(reject(a.along,pad.normal),pad.along);
                a.aim(lerp(a.along,tangent,load),a.normal);
                V target=pad.at+pad.normal*Posture::palm-a.along*.061f;
                placeHand(a,lerp(a.end,target,load));
            }
            if(pad.fixed&&pad.surface==Support::Climb&&pad.weight>.81f){
                // Keep the palm heel on the measured face while the
                // wrist rolls open and the shoulder settles.
                if(r.reach.high&&r.reach.left>0){
                    // Only one glove fits on a thin cap. Roll the bracing
                    // palm in the face, or the fingertips push the heel
                    // away from the column as the other hand catches.
                    V forearm=reject(a.end-a.joint,pad.normal);
                    V tangent=norm(reject(a.along,pad.normal),pad.along);
                    float turn=Limb::yaw(tangent,norm(forearm,tangent),pad.normal);
                    tangent=rotate(tangent,pad.normal,turn-std::clamp(turn,-.422f,.422f));
                    float pressure=ease(.81f,.98f,pad.weight);
                    V outer=norm(cross(now.y,pad.normal),now.x)*(i?1.f:-1.f);
                    V wrap=norm(pad.normal+outer*.793f);
                    a.aim(lerp(a.along,tangent,pressure),lerp(a.normal,wrap,pressure));
                }
                V target=pad.at+a.normal*Posture::palm-a.along*.061f;
                placeHand(a,lerp(a.end,target,ease(.81f,1.f,pad.weight)));
                if(r.scramble.active||(r.reach.high&&r.reach.left>0))clearJoint(a,a.end,-a.along,.062f);
                clearJoint(a,pad.at,pad.normal,.072f);
            }
            if(r.reach.crossing==0&&!r.reach.high&&r.reachArm>.04f&&i==(r.reach.lead>0)&&pad.surface==Support::Ledge){
                V n=r.reach.normal;
                V d=a.end-pad.at;
                float gap=fabsf(dot(d,r.reach.out()));
                float tip=std::min(0.f,dot(a.along,n)*.192f);
                float low=Posture::palm+.043f*fabsf(dot(cross(a.along,a.normal),n))-dot(d,n)-tip;
                if(low>0&&gap<.525f)placeHand(a,a.end+n*(low*ease(.525f,.287f,gap)));
            }
            if(r.wall)sleeve(a,r.wallPoint,r.wallN);
            if(r.reach.high&&r.reach.left>0){
                V edge=r.reach.lip(),up=r.reach.normal,out=r.reach.out();
                if(pad.fixed&&pad.surface==Support::Ledge){
                    // Keep the heel seated as the wrist turns under load.
                    float t=r.reach.phase();
                    float load=ease(.182f,.243f,t)*ease(.316f,.013f,r.reach.release(i));
                    // The palm can swivel on a narrow post. Settle the
                    // little finger as well as the thumb on the cap.
                    if(load>0){
                        V tangent=norm(reject(a.along,pad.normal),pad.along);
                        a.aim(lerp(a.along,tangent,load),lerp(a.normal,pad.normal,load));
                    }
                    V target=pad.at+r.reach.rollPalm(i,up)+a.normal*Posture::palm-a.along*.061f;
                    if(load>0)placeHand(a,a.end+limit(target-a.end,.055f)*load);
                }
                // On release a finger can trail behind a free wrist.
                float lift=0,back=0;
                for(float distance:{.014f,.109f,.197f}){
                    V d=a.end+a.along*distance-edge;
                    V side=cross(a.along,a.normal);
                    float cover=.041f+.046f*fabsf(dot(side,up))+.017f*(1.f-a.open);
                    // A hand bracing the side of a post is already
                    // seated on its corner. The outer fingers curl
                    // past the post, beyond this face's finite width.
                    bool post=pad.fixed&&pad.surface==Support::Climb;
                    float front=post?Posture::palm*dot(a.normal,out)+.003f:
                                     .046f+.043f*fabsf(dot(side,out));
                    if(dot(d,out)>front||dot(d,up)>cover)continue;
                    back=std::max(back,front-dot(d,out));
                    lift=std::max(lift,cover-dot(d,up));
                }
                if(lift>0)placeHand(a,a.end+(lift<back?up*lift:out*back));
                overEdge(a,edge,out,up);
                aroundLip(a,last.arms[i],false,edge,out,up);
            }
        }
        if(r.reach.crossing>0&&r.reach.descent<=0&&r.reach.left<=0)leaveBarrier(r.reach);
        separate(r);
        for(int i=0;i<2;i++){
            clearBelt(r,i);
            clearKnees(r,i);
            Limb& a=now.arms[i];
            if((r.verticalJump.weight>0||(r.grounded&&r.speed()<.081f))&&
               !r.palms[i].fixed&&!r.grip.active&&!r.scramble.active&&!r.wall&&
               r.skid<=0&&r.seated<=0&&r.reach.left<=0&&r.roll<=0)besideWall(r,scene,a);
            const auto& pad=r.palms[i];
            if(r.reach.crossing>0&&r.reach.left<=0&&!pad.fixed){
                if(r.reach.released&&!r.grip.active)turnPalm(a,last.arms[i],0,0);
                liftGlove(r.reach,a);
            }
            now.elbow(a,i?1.f:-1.f,a.joint-a.root,&last.arms[i]);
            if(r.reach.crossing>0&&pad.surface==Support::Ledge&&i==(r.reach.lead>0)){
                rollOff(r,i,r.reach.contact());
            }else if(pad.fixed&&pad.weight>.43f&&pad.surface!=Support::Wall){
                float load=ease(.43f,.956f,pad.weight);
                if(pad.surface==Support::Ledge)load*=ease(.115f,.236f,r.reach.phase())*(1-r.reach.release(i));
                V heel=a.end+a.along*.061f-a.normal*Posture::palm;
                if(load>0&&a.onPalm(i?1.f:-1.f,load))placeHand(a,heel-a.along*.061f+a.normal*Posture::palm);
            }
            if(r.reach.crossing==0&&!r.reach.high&&pad.surface==Support::Ledge&&r.reachArm>.072f&&r.swing<.01f){
                // Keep the heel of a loaded hand down as the fingers
                // unwind onto the tangent on a diagonal approach.
                float gap=dot(r.reach.hand-r.p,r.reach.dir);
                float load=ease(1.21f,.64f,gap)*ease(-.251f,.159f,gap);
                turnPalm(a,last.arms[i],load,0);
            }
            // Keep the open hand with the forearm as the elbow sweeps
            // forward from a previous running stroke, through the brace.
            if(r.reach.crossing>0&&i!=(r.reach.lead>0)&&!pad.fixed&&!r.grip.active){
                V along=norm(a.end-a.joint,a.along);
                float flow=ease(.0f,.041f,r.reach.duration-r.reach.left)*r.reach.crossingWeight();
                float limit=r.reach.fast()?ease(.977f,.921f,dot(a.along,along)):
                                           ease(.994f,.949f,dot(a.along,along));
                along=norm(lerp(a.along,along,flow*limit));
                a.aim(along,Limb::carry(a.normal,a.along,along));
            }
            // An elbow redirected by balance or clearance also changes
            // the neutral line of a free hand. Carry it with the radius.
            if(!pad.fixed&&!r.grip.active&&!r.wall&&r.reach.left<=0&&!r.scramble.active&&
               (r.roll<=0||r.rollAge()>.526f)){
                float free=ease(.281f,.013f,std::max({r.swing,r.reachArm,r.seated,r.skid,fabsf(r.lean),r.ascent}));
                if(i==1)free=std::max(free,r.seated);
                if(r.skid>0&&!r.seat.active){
                    float open=i==(r.slideLead>0)?1.f:ease(.569f,.358f,r.skid);
                    free=std::max(free,open);
                }
                if(r.roll>0)free=ease(.526f,.671f,r.rollAge());
                float bend=dot(a.along,norm(a.end-a.joint));
                float target=ease(.999f,.966f,bend)*.799f*free;
                if(target>0){
                    V along=norm(lerp(a.along,norm(a.end-a.joint),target),a.along);
                    a.aim(along,Limb::carry(a.normal,a.along,along));
                }
            }
            if(r.roll>0){
                float load=RollMotion::palmLoad(r.rollAge(),i==(r.kickOff>0));
                V n=r.floorN;
                V at=r.p+(r.up-n)*radius;
                V fore=norm(a.end-a.joint,-n);
                V along=norm(reject(fore,n),a.along);
                float plant=load*ease(.13f,.053f,dot(a.end-at,n));
                if(plant>0){
                    V front=norm(lerp(a.along,along,plant*ease(.16f,.78f,len(reject(fore,n)))));
                    if(i!=(r.kickOff>0)){
                        // The loaded elbow turns over a planted palm.
                        // Let the digits turn only as the hand peels off.
                        V f=norm(reject(r.landingRoll.direction,n),now.f);
                        V fingers=norm(f+cross(f,n)*(.359f*r.kickOff));
                        float press=RollMotion::brace(r.rollAge())*ease(.344f,.297f,r.rollAge());
                        front=norm(lerp(front,fingers,press));
                    }
                    a.aim(norm(lerp(front,norm(reject(front,n),front),plant)),lerp(a.normal,n,plant));
                }
                if(plant<.72f)turnPalm(a,last.arms[i],0,0);
                sleeve(a,at,n);
            }
            now.arms[i].orient(now.shoulders,i?1:-1,&last.arms[i]);
            now.legs[i].orient(now.waist,0,&last.legs[i]);
        }
        if(!fresh)now.glance(now.gaze(r),&last);
        if(fresh)last=now;
        previousFoot=r.p;
        previousLift=r.takeoff.lower;
        for(int i=0;i<2;i++)motion.velocity[i]=now.legs[i].end-last.legs[i].end;
    }
    Posture sample(float t)const{
        Posture out=now;
        auto axis=[&](V a,V b){return norm(lerp(a,b,t),b);};
        out.pelvis=lerp(last.pelvis,now.pelvis,t);
        out.chest=lerp(last.chest,now.chest,t);
        out.f=axis(last.f,now.f);out.x=axis(last.x,now.x);out.y=axis(last.y,now.y);
        out.balance=axis(last.balance,now.balance);out.tuck=lerp(last.tuck,now.tuck,t);
        out.headTurn=lerp(last.headTurn,now.headTurn,t);
        out.carriage=lerp(last.carriage,now.carriage,t);
        out.waist=axis(last.waist,now.waist);out.shoulders=axis(last.shoulders,now.shoulders);
        auto blend=[&](Limb& l,const Limb& old){
            l.root=lerp(old.root,l.root,t);l.end=lerp(old.end,l.end,t);
            l.joint=lerp(old.joint,l.joint,t);
            l.aim(axis(old.along,l.along),axis(old.normal,l.normal));
            l.open=lerp(old.open,l.open,t);
            l.forefoot=lerp(old.forefoot,l.forefoot,t);
            l.bearing=axis(old.bearing,l.bearing);l.twist=lerp(old.twist,l.twist,t);
        };
        for(int i=0;i<2;i++){
            blend(out.arms[i],last.arms[i]);
            blend(out.legs[i],last.legs[i]);
        }
        return out;
    }
};

} // namespace gs
