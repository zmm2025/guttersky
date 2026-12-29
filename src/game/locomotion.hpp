#pragma once
#include "runner.hpp"

namespace gs {

// The three channels in a track share a clock. Keep a tangent through
// intermediate keys so each joint can lead the next one through a turn.
struct MotionKey {
    float t;
    V value;
    template<class Key,size_t N>static V read(const Key (&curve)[N],float t,V Key::*channel){
        if(t<=curve[0].t)return curve[0].*channel;
        for(size_t i=1;i<N;i++)if(t<=curve[i].t){
            auto& a=curve[i-1];
            auto& b=curve[i];
            auto& prev=curve[i>1?i-2:0];
            auto& next=curve[std::min(i+1,N-1)];
            float width=b.t-a.t,u=(t-a.t)/width;
            V p=(b.*channel-prev.*channel)/(b.t-prev.t);
            V q=(next.*channel-a.*channel)/(next.t-a.t);
            return lerp(a.*channel,b.*channel,smooth(u))+(p*(1-u)-q*u)*(width*u*(1-u));
        }
        return curve[N-1].*channel;
    }
    template<size_t N>static V sample(const MotionKey (&curve)[N],float t){
        return read(curve,t,&MotionKey::value);
    }
};

// The ground clock starts on the loaded foot. Contacts can change
// length with speed and grade. Stretch only the unloaded part of the
// motion, retaining the phase of the heel fold and the next knee drive.
struct RunningCycle {
    float jog,fast,drive;
    explicit RunningCycle(const Runner& r){
        float speed=r.speed();
        jog=ease(4.64f,7.54f,speed);
        fast=ease(6.91f,11.77f,speed);
        drive=r.pushOff*(1.f-.54f*fast);
    }
    // Travel relative to the hip, ankle height and shoe pitch. The
    // heel swings up behind the thigh well before the knee comes
    // through. The unfolded shin starts sweeping back before strike.
    V recover(float u)const{
        struct Arc {float t;V run,sprint,full;};
        constexpr Arc arc[]={
            { .00f,{-.53f,.18f,-66},{-.53f,.18f,-66},{-.53f,.18f,-65}},
            { .07f,{-.61f,.303f,-78},{-.65f,.35f,-82},{-.639f,.406f,-89}},
            { .16f,{-.64f,.45f,-97},{-.67f,.54f,-116},{-.629f,.586f,-127}},
            { .26f,{-.55f,.56f,-114},{-.50f,.70f,-139},{-.455f,.726f,-146}},
            { .35f,{-.451f,.557f,-128},{-.37f,.728f,-146},{-.279f,.719f,-137}},
            { .44f,{-.24f,.54f,-112},{-.19f,.66f,-125},{-.133f,.631f,-103}},
            { .54f,{-.11f,.45f,-91},{-.08f,.49f,-82},{ .02f,.50f,-63}},
            { .65f,{ .111f,.325f,-39},{ .11f,.38f,-41},{ .21f,.38f,-29}},
            { .76f,{ .282f,.227f,-2},{ .34f,.26f, -5},{ .44f,.301f, -7}},
            { .85f,{ .366f,.192f, 14},{ .44f,.216f, 10},{ .49f,.262f,  3}},
            { .92f,{ .35f,.146f, 13},{ .39f,.158f, 10},{ .41f,.193f,  5}},
            {1.00f,{ .24f,.094f, 0},{ .24f,.094f, 0},{ .24f,.094f, 0}}
        };
        float swing=u-(.006f+.023f*jog+.029f*drive)*sq(sinf(pi*u));
        V p=lerp(MotionKey::read(arc,swing,&Arc::run),MotionKey::read(arc,swing,&Arc::sprint),jog);
        p=lerp(p,MotionKey::read(arc,swing,&Arc::full),fast);
        p.y-=.067f*drive*sq(sinf(pi*u));
        return p;
    }
    struct Stride {
        float reach,rise,angle;
    };
    // Unload the ball of the foot and continue the same arc through
    // toe-off. The middle keys travel with the hip. The ends meet
    // the pavement at positions set by the actual stride length.
    Stride swing(const Footfall& path,float u,float hip,float sole)const{
        V arc=recover(u);
        float sprint=path.sprint;
        float toeOff=-Footfall::heelRoll(1.f);
        float ankle=path.front-path.span*path.stance+.148f*(1.f-cosf(toeOff))-sole*sinf(toeOff);
        float up=.148f*-sinf(toeOff)+sole*(cosf(toeOff)-1.f);
        float release=ease(.012f*(1.f-sprint),.176f,u);
        float span=path.span*(1.f-path.stance);
        float startX=ankle-span*u*.647f;
        float startY=up+u*(.77f-.456f*sprint+(8.84f+6.6f*sprint)*u);
        float goal=lerp(startX,hip+arc.x,release);
        float lift=lerp(startY,arc.y-sole,release);
        if(u>.788f){
            // Retract the shin so horizontal speed in the world tends
            // to zero at strike. Start flexing before the foot locks.
            float trailing=1.f-u;
            float plant=ease(.788f,.871f,u);
            float k=sat(trailing/.155f);
            float gap=.116f+.128f*sprint;
            float reach=gap*smooth(k)+(.155f*span)*k*sq(1.f-k);
            float fall=.551f+.555f*sprint;
            goal=lerp(goal,path.front+reach,plant);
            fall-=(.18f+.045f*sprint)*ease(.092f,0,trailing);
            lift=lerp(lift,trailing*fall,plant);
        }
        return {goal,lift,arc.z*rad};
    }
    // Flexion continues after the humerus slows down. On the way
    // back the forearm opens early so the fist drops past the belt.
    V arm(float t)const{
        struct Stroke {float t;V run,sprint;};
        constexpr Stroke curve[]={
            {-.16f,{-55,113,21},{-65,59,16}}, {-.08f,{-52,110,20},{-56,60,18}},
            { .00f,{-41,98,20},{-41,61,20}}, { .09f,{-21,92,16},{-13,65,23}},
            { .18f,{ -5,99,19},{ 10,86,22}}, { .25f,{  4,108,23},{ 24,110,21}},
            { .33f,{  8,117,22},{ 29,125,19}}, { .39f,{  4,116,22},{ 17,125,20}},
            { .47f,{ -7,104,22},{ -2,99,22}}, { .55f,{-17,88,22},{-18,69,22}},
            { .63f,{-29,89,21},{-34,53,21}}, { .71f,{-43,97,21},{-50,53,19}},
            { .78f,{-53,106,21},{-63,58,17}}, { .84f,{-55,113,21},{-65,59,16}},
            { .92f,{-52,110,20},{-56,60,18}}, {1.00f,{-41,98,20},{-41,61,20}},
            {1.09f,{-21,92,16},{-13,65,23}}
        };
        V a=lerp(MotionKey::read(curve,t,&Stroke::run),MotionKey::read(curve,t,&Stroke::sprint),jog);
        float punch=-cosf(tau*(t+.169f));
        a.x+=fast*(3.f+6.f*punch)-drive*(7.f-4.f*punch);
        a.y+=fast*(1.f-11.f*punch)+drive*5.f*(1.f-punch);
        // Carry the elbows clear of the trunk at a relaxed run.
        // As the stride opens, the stroke narrows into the direction of travel.
        a.z+=4.7f*(1.f-jog)-fast*2.6f;
        a.x-=(1.f-jog)*(4.2f-1.3f*punch);
        a.y+=(1.f-jog)*(1.6f+3.6f*punch);
        return a;
    }
};

// Each key describes the direction of the humerus in the moving rib
// frame, the angle of the hinge, then humeral rotation, pronation and
// finger extension. Interpolate the angles before building either bone.
struct ArmKey {
    float t;
    V reach,hand;
    template<size_t N>static ArmKey sample(const ArmKey (&curve)[N],float t){
        return {t,MotionKey::read(curve,t,&ArmKey::reach),MotionKey::read(curve,t,&ArmKey::hand)};
    }
    void mix(ArmKey other,float w){
        reach=lerp(reach,other.reach,w);
        hand=lerp(hand,other.hand,w);
    }
};

// Swing the upper arm from the shoulder. Curl the forearm about a
// transported elbow axis. A change of arm span cannot reverse the elbow.
struct ArmStroke {
    V upper,lower,fingers,back;
    float open;
    ArmStroke(V forward,V up,float side,V angles,float turn,float follow,float roll,float spread){
        float pitch=angles.x*rad,flex=angles.y*rad,abduction=angles.z*rad;
        V out=cross(forward,up)*side;
        V drive=forward*cosf(pitch)+up*sinf(pitch);
        V reach=forward*sinf(pitch)-up*cosf(pitch);
        upper=reach*cosf(abduction)+out*sinf(abduction);
        V across=out*cosf(abduction)-reach*sinf(abduction);
        V swing=drive*cosf(turn)-across*sinf(turn);
        lower=upper*cosf(flex)+swing*sinf(flex);
        V elbow=across*cosf(turn)+drive*sinf(turn);
        V extend=swing*cosf(flex)-upper*sinf(flex);
        fingers=lower*cosf(follow)+extend*sinf(follow);
        back=norm(reject(elbow*cosf(roll)+extend*sinf(roll),fingers),elbow);
        open=sat(spread);
    }
    ArmStroke(V forward,V up,float side,ArmKey pose,float tether){
        V out=cross(forward,up)*side;
        // Exponential coordinates about the relaxed arm. There is
        // much less room behind the back as the arm comes up to the
        // side. Keep a single branch through the overhead swing.
        float width=std::clamp(pose.reach.y,4.f,128.f);
        float backLimit=lerp(54.f,6.f,ease(29.f,92.f,width));
        float swing=std::max(-backLimit,pose.reach.x);
        float arc=std::min(149.f,sqrtf(sq(width)+sq(swing)))*rad;
        V path=norm(forward*swing+out*width,out);
        upper=path*sinf(arc)-up*cosf(arc);
        // Carry the flexion plane with the shoulder, then rotate
        // about the upper arm. Bending the forearm is the final turn.
        V toward=forward-(upper-up)*(dot(forward,upper)/(1.f-dot(upper,up)));
        float twist=std::clamp(pose.hand.x,-72.f,73.f)*rad;
        V bend=rotate(toward,upper,side*twist);
        float flex=std::clamp(pose.reach.z,13.f,128.f)*rad;
        lower=upper*cosf(flex)+bend*sinf(flex);
        V axis=norm(cross(upper,lower),out);
        V across=rotate(axis*side,lower,-side*pose.hand.y*rad);
        fingers=rotate(lower,axis,tether);
        back=norm(reject(across,fingers),out);
        open=sat(pose.hand.z);
    }
    V socket(V forward,V up,float side)const{
        V out=cross(forward,up)*side;
        float lift=ease(-.72f,.72f,dot(upper,up));
        return out*(.192f-.009f*lift)+up*(.009f+.031f*lift)
            +forward*(.04f*dot(upper,forward)-.012f*lift);
    }
    static ArmStroke run(const Runner& r,V forward,V up,float side,float clock){
        // The elbow opens going back, drops behind the flank and starts
        // the next forward stroke before the fingers pass the seam.
        const RunningCycle motion(r);
        float pace=r.speed();
        float breath=sinf(clock*2.361f+side*.651f);
        float jog=ease(.613f,4.31f,pace+1.92f*r.pushOff);
        float start=ease(1.57f,3.52f,pace);
        // Anticipate the small lag of the shoulder and forearm springs.
        // The very first push starts with the foot still under the trunk.
        float lag=r.pushOff*lerp(.168f,-.018f,start);
        float t=fmodf(r.footPhase(side)+1.041f-lag,1.f);
        float cycle=t*tau;
        float pump=-cosf(cycle+.389f);
        V walking{-11.f+17.f*pump,23.f+5.6f*pump,8.4f+1.6f*cosf(cycle)};
        V sweep=motion.arm(t);
        float drive=r.pushOff*start*ease(6.43f,4.57f,pace);
        sweep.x+=drive*(3.f-5.f*pump);
        sweep.x=lerp(sweep.x,-43.f+14.f*pump,r.pushOff*ease(2.77f,1.12f,pace)*.67f);
        sweep.z+=.86f*breath+side*.487f;
        V angles=lerp(walking,sweep,jog);
        angles=lerp(angles,V{-16,27,15},.44f*r.brakeLoad);
        float off=r.takeoff.age-r.takeoff.lift;
        float push=r.jumpDrive()*ease(.001f,.111f,r.takeoff.age);
        if(push>0){
            float lift=ease(-.056f,.089f,off);
            V punch=side==r.kickOff?V{9.f+32.f*lift,99.f,14.f}:V{-59.f-18.f*lift,52.f,21.f};
            angles=lerp(angles,punch,push);
        }
        float face=ease(-31,7,angles.x);
        float turn=.119f+.045f*(1-motion.jog)+(.244f-.203f*motion.fast)*face+.073f*sinf(cycle+.263f);
        float index=.062f-.045f*motion.fast+.034f*cosf(cycle-.052f)+.026f*breath;
        float roll=.078f-.205f*face+.048f*sinf(cycle-.16f);
        float open=.776f-(.454f-.215f*motion.jog)*jog+(.096f+.127f*face)*motion.fast
                   +.061f*sinf(cycle-.987f)+.029f*breath;
        return {forward,up,side,angles,turn,index,roll,open};
    }
};

struct StepMotion {
    const Runner::RunningStep& step;
    float phase,uphill,leap,blend;
    explicit StepMotion(const Runner::RunningStep& s):step(s),phase(s.stroke()),
        uphill(ease(.128f,.492f,s.rise)),leap(std::max(1.f-sq(1.f-s.quick),ease(.081f,.25f,s.arc))),blend(s.weight()){}
    // Side bend, forward inclination and rib rotation in degrees.
    // The belt leads the rising knee while the ribs counter-rotate.
    V trunk()const{
        constexpr MotionKey load[]={
            {-.36f,{-4,22, 12}}, {-.11f,{ -6,21, 22}},
            { .08f,{-7,19, 23}}, { .24f,{ -8,18, 15}},
            { .51f,{-9,14,  2}}, { .67f,{ -8,11, -6}},
            { .83f,{-7,11, -9}}, {1.00f,{ -7,14, -6}},
            {1.22f,{-6,19,  7}}, {1.45f,{ -6,19, 23}},
            {1.65f,{-5,16, 19}}
        };
        V w=MotionKey::sample(load,phase);
        float spring=ease(.108f,.559f,phase)*ease(1.465f,.897f,phase);
        w.y-=uphill*(2.f+1.6f*spring)+leap*(3.6f+2.f*spring);
        w.z+=8.f*(1.f-uphill)*ease(.018f,.216f,phase)*ease(1.18f,.712f,phase);
        w.z-=uphill*(11.f-5.f*ease(.42f,.715f,phase)*ease(1.f,.875f,phase))
            *ease(-.16f,.1f,phase)*ease(1.19f,.634f,phase);
        if(step.gather.fixed)w.y+=6.f*ease(.965f,1.27f,phase);
        // In a long bound the weight leaves the hip over the last
        // planted shoe. Let the chest roll over the landing side as
        // the free shoulder rises, then fold over the new foot.
        constexpr MotionKey over[]={
            {-.09f,{-8,12,28}}, { .07f,{-10,10,27}}, { .24f,{-11, 9,16}},
            { .44f,{-10,10, 2}}, { .54f,{ -9, 9, 4}}, { .68f,{ -6, 6,16}},
            { .84f,{ -4, 3,20}}, { .96f,{ -5, 5,17}}, {1.04f,{ -5,10,12}},
            {1.21f,{ -5,23, 7}}, {1.39f,{ -4,32, 0}}
        };
        float carry=leap*ease(-.26f,.119f,phase)*ease(1.61f,1.28f,phase);
        w=lerp(w,MotionKey::sample(over,phase),carry);
        if(step.quick>0){
            // A flatter bound has less time to square the hips. The
            // shoulders open ahead of the pelvis, then tip forward.
            constexpr MotionKey flat[]={
                { .02f,{-4,13,22}}, { .31f,{-3, 6, 5}}, { .53f,{-2, 0,-7}},
                { .74f,{-2,-4,-9}}, { .87f,{-2,-3,-3}}, { .99f,{-3, 1, 3}},
                {1.13f,{-1,19, 7}}, {1.34f,{ 3,38,11}}, {1.49f,{ 3,36,13}}
            };
            w=lerp(w,MotionKey::sample(flat,phase),step.quick*carry);
        }
        if(step.through>0){
            constexpr MotionKey stride[]={
                {-.19f,{-4,19, 15}}, { .06f,{-7,15, 18}}, { .27f,{-8,11, -2}},
                { .47f,{-5, 7,-18}}, { .63f,{-4, 4,-27}}, { .79f,{-2, 3,-34}},
                { .92f,{-1, 4,-31}}, {1.04f,{-2, 8,-21}}, {1.23f,{ 2,17,  0}},
                {1.47f,{ 3,18, 19}}
            };
            w=lerp(w,MotionKey::sample(stride,phase),step.through);
        }
        return w;
    }
    // Where the head leads, how far it banks, and how much the pelvis
    // tips back relative to the torso. The eyes pick up the landing
    // before the hips swing underneath. The head rises last.
    V carriage()const{
        constexpr MotionKey run[]={
            {-.46f,{15, 1, 9}}, {-.21f,{ 8, 2,11}},
            { .02f,{ 5, 2,13}}, { .29f,{ 9,-3,12}},
            { .51f,{ 4,-5,11}}, { .74f,{10,-3, 9}},
            { .95f,{18,-1,12}}, {1.13f,{13, 3,17}},
            {1.36f,{ 7, 4,14}}, {1.63f,{ 5, 1,12}}
        };
        constexpr MotionKey gap[]={
            {-.28f,{11, 4,13}}, {-.06f,{ 3, 3,15}},
            { .23f,{ 1,-2,10}}, { .43f,{ 4,-5, 8}},
            { .58f,{13,-4, 5}}, { .71f,{24,-3, 6}},
            { .88f,{37,-6,12}}, {1.02f,{46,-8,17}},
            {1.14f,{43,-5,25}}, {1.26f,{30,-2,31}},
            {1.45f,{12, 1,18}}, {1.71f,{ 6, 3, 8}}
        };
        float t=phase+.031f;
        V c=lerp(MotionKey::sample(run,t),MotionKey::sample(gap,t),leap);
        c.x-=uphill*7.f*ease(-.23f,.12f,t)*ease(1.23f,.67f,t);
        if(step.through>0){
            constexpr MotionKey look[]={
                {-.19f,{12, 2,12}}, { .12f,{ 4,-3,15}}, { .48f,{ 6, 3, 7}},
                { .74f,{14, 4, 5}}, { .94f,{21, 2, 8}}, {1.22f,{21,-5,14}},
                {1.43f,{ 8,-3,10}}
            };
            c=lerp(c,MotionKey::sample(look,t),step.through);
        }
        c.y*=-step.side;
        return c*rad;
    }
    // The two ends of the collar line do not stay perpendicular to
    // the spine. The high arm pulls its shoulder up, especially when
    // reaching for balance opposite the descending leg.
    float shoulderSlope()const{
        constexpr MotionKey path[]={
            {-.4f,{ 5, 2, 6}}, {-.12f,{ 1,-2, 5}}, { .09f,{ 3, 7, 8}},
            { .31f,{ 8,11,11}}, { .55f,{11,10, 7}}, { .71f,{ 9, 6,10}},
            { .89f,{ 6, 4,13}}, {1.03f,{ 4, 4,10}}, {1.22f,{ 6, 5, 9}},
            {1.44f,{ 4, 3, 5}}
        };
        V tilt=MotionKey::sample(path,phase+.018f);
        float rise=lerp(lerp(tilt.x,tilt.y,uphill),tilt.z,leap);
        rise-=step.quick*(5.f*ease(.118f,.416f,phase)+11.f*ease(.855f,1.14f,phase));
        if(step.through>0){
            float left=ease(.12f,.56f,phase)*ease(1.19f,.702f,phase);
            rise=lerp(rise,4.f-10.f*left,step.through);
        }
        return -step.side*rise*rad;
    }
    V pelvis()const{
        // The hip on the recovery side rises and turns forward before
        // the knee. The shoulders counter it, especially on the climb.
        constexpr MotionKey lead[]={
            {-.39f,{-14,-2, 0}}, {-.09f,{-19, 2,-1}},
            { .04f,{-13, 4,-2}}, { .24f,{  8, 6,-3}},
            { .51f,{ 27,10,-3}}, { .69f,{ 27, 7,-1}},
            { .89f,{ 24, 2, 0}}, {1.08f,{ 16,-3, 2}},
            {1.39f,{-12,-3, 0}}, {1.59f,{-17, 1,-1}}
        };
        V a=MotionKey::sample(lead,phase);
        a.x+=leap*(5.f*ease(-.25f,.14f,phase)*ease(.55f,.25f,phase)
            -9.f*ease(.55f,.711f,phase)*ease(1.39f,.917f,phase));
        a.y+=uphill*(9.f*ease(-.134f,.218f,phase)*ease(1.14f,.609f,phase)+
                     3.f*ease(.78f,1.f,phase)*ease(1.41f,1.f,phase));
        a.y+=leap*(4.6f*ease(.09f,.422f,phase)*ease(.82f,.55f,phase)-
                  12.1f*ease(.631f,.928f,phase)*ease(1.358f,.91f,phase));
        if(step.through>0){
            constexpr MotionKey swing[]={
                {-.29f,{-16,-3, 1}}, { .02f,{-12, 0,-2}}, { .24f,{ 6, 5,-3}},
                { .49f,{ 22, 8,-1}}, { .66f,{ 27, 4, 0}}, { .87f,{23, 7, 2}},
                {1.01f,{ 17,-1, 3}}, {1.18f,{  3,-9, 3}}, {1.48f,{-14,-3, 0}}
            };
            a=lerp(a,MotionKey::sample(swing,phase),step.through);
        }
        return a;
    }
    ArmStroke arm(V forward,V up,bool drive)const{
        // The near arm leads the drive on a rise. The elbow stays out
        // as the hand passes beside the rib cage on the return stroke.
        constexpr ArmKey lead[]={
            {-.42f,{-20,33,54},{-10,12,.72f}},
            {-.27f,{-43,46,42},{-19,19,.77f}},
            {-.12f,{-47,44,31},{-20,17,.78f}},
            { .02f,{-39,39,38},{-18,18,.78f}},
            { .19f,{ -7,23,47},{-16,17,.76f}},
            { .38f,{ 22,20,56},{-21,15,.66f}},
            { .58f,{ 57,26,71},{-20,16,.61f}},
            { .77f,{ 66,30,70},{-29,19,.62f}},
            { .91f,{ 52,35,61},{-29,21,.70f}},
            {1.08f,{ 12,32,56},{-20,15,.78f}},
            {1.29f,{-28,44,42},{-22,16,.81f}},
            {1.49f,{-48,50,34},{-19,18,.79f}},
            {1.76f,{ -7,23,47},{-16,17,.72f}}
        };
        constexpr ArmKey trail[]={
            {-.42f,{  0,25,55},{-17,17,.69f}},
            {-.27f,{ 26,32,75},{-11,13,.68f}},
            {-.12f,{ 44,29,83},{-10,12,.64f}},
            { .07f,{ 27,30,80},{ -6,15,.66f}},
            { .25f,{  6,24,51},{-14,16,.76f}},
            { .42f,{-19,26,36},{-25,25,.83f}},
            { .62f,{-37,54,32},{-32,24,.79f}},
            { .83f,{-33,68,29},{-36,26,.78f}},
            {1.03f,{-39,56,31},{-30,21,.81f}},
            {1.28f,{ 10,29,64},{-12,16,.71f}},
            {1.49f,{ 44,28,80},{-10,14,.66f}},
            {1.76f,{  6,24,51},{-14,16,.76f}}
        };
        constexpr ArmKey climb[]={
            {-.16f,{-39,36,33},{-18,29,.85f}},
            { .03f,{-21,34,46},{-19,17,.81f}},
            { .18f,{  3,32,59},{-24,18,.76f}},
            { .31f,{ 22,40,86},{-23,18,.66f}},
            { .42f,{ 39,51, 99},{-28,17,.69f}},
            { .56f,{ 51,51, 98},{-35,15,.66f}},
            { .72f,{ 46,45,94},{-33,15,.66f}},
            { .88f,{ 34,39,83},{-37,22,.64f}},
            {1.01f,{  7,45,82},{-36,21,.71f}},
            {1.14f,{ -7,38,49},{-30,17,.78f}},
            {1.34f,{-34,54,37},{-21,16,.77f}}
        };
        constexpr ArmKey backswing[]={
            {-.14f,{ 27,31,78},{  4,11,.67f}},
            { .07f,{ 11,31,68},{  2,17,.75f}},
            { .21f,{-11,33,48},{-17,29,.78f}},
            { .40f,{-37,59,27},{-28, 7,.79f}},
            { .57f,{-30,69,29},{-33,11,.82f}},
            { .70f,{-30,63,35},{-34,16,.82f}},
            { .86f,{-20,50,44},{-40,22,.75f}},
            {1.02f,{-16,39,37},{-33,24,.77f}},
            {1.14f,{  1,30,43},{-14,21,.77f}},
            {1.38f,{ 28,31,82},{ -6,16,.68f}}
        };
        // More time in the air allows a two-arm lift. On a flatter
        // jump the second arm opens outwards and the elbow opens with
        // it. The hand stays in front of the shoulder in both cases.
        constexpr ArmKey lift[]={
            {-.10f,{-41,30,38},{-21,19,.74f}},
            { .07f,{-14,29,55},{-15,18,.71f}},
            { .23f,{ 38,26,78},{-18,12,.64f}},
            { .39f,{ 79,30,73},{-18,12,.54f}},
            { .52f,{107,38,73},{-31,16,.35f}},
            { .61f,{104,22,70},{-46,20,.48f}},
            { .72f,{ 83,16,58},{-56,31,.65f}},
            { .84f,{ 89,14,40},{-60,41,.79f}},
            { .94f,{101,14,26},{-62,45,.84f}},
            {1.04f,{108,17,18},{-58,48,.87f}},
            {1.17f,{103,29,19},{-49,51,.87f}},
            {1.32f,{ 74,51,24},{-39,39,.87f}},
            {1.50f,{ 28,51,31},{-22,25,.78f}}
        };
        constexpr ArmKey balance[]={
            {-.12f,{ 33,31,64},{ -8,21,.72f}},
            { .08f,{ 10,31,62},{ -7,23,.71f}},
            { .24f,{-12,39,74},{  0,26,.65f}},
            { .38f,{ -4,62,81},{ 17,31,.50f}},
            { .53f,{  7,87,74},{ 42,44,.36f}},
            { .67f,{  3,111,51},{61,38,.46f}},
            { .82f,{  1,120,26},{47,35,.65f}},
            { .96f,{  1,121,15},{22,42,.83f}},
            {1.13f,{  1,109,17},{16,52,.89f}},
            {1.29f,{  4,89,22},{ 16,44,.85f}},
            {1.49f,{ 11,43,46},{  3,28,.76f}}
        };
        float t=phase+.033f;
        ArmKey a=drive?ArmKey::sample(lead,t):ArmKey::sample(trail,t);
        float cover=ease(-.35f,-.08f,t)*ease(1.59f,1.28f,t);
        if(uphill>0){
            float gather=ease(-.25f,.17f,t)*ease(.9f,.464f,t);
            float lift=t+(drive?.063f:.048f)*gather;
            a.mix(drive?ArmKey::sample(climb,lift):ArmKey::sample(backswing,lift),uphill*cover);
        }
        if(leap>0){
            ArmKey stretch=drive?ArmKey::sample(lift,t):ArmKey::sample(balance,t);
            float flat=ease(.243f,.193f,step.arc)*ease(.22f,.576f,t)*ease(1.24f,.855f,t);
            if(!drive){
                stretch.reach.x-=4.f*flat;
                stretch.reach.y+=11.f*flat;
                stretch.reach.z-=55.f*flat;
                stretch.hand.x-=22.f*flat;
                stretch.hand.z+=.26f*flat;
            }else{
                stretch.reach.y+=26.f*flat;
                stretch.reach.x+=7.f*flat;
                stretch.reach.z-=16.f*flat;
            }
            if(step.quick>0){
                constexpr ArmKey draw[]={
                    {-.18f,{-32,34,42},{-16,18,.77f}},
                    { .03f,{-20,27,49},{-12,15,.76f}},
                    { .19f,{ 22,22,69},{-10,16,.69f}},
                    { .37f,{ 63,23,82},{-12,13,.59f}},
                    { .57f,{ 94,47,80},{-23,24,.58f}},
                    { .71f,{ 94,45,58},{-38,28,.66f}},
                    { .89f,{ 93,33,35},{-53,32,.84f}},
                    {1.01f,{ 88,27,27},{-55,38,.86f}},
                    {1.16f,{ 52,45,46},{-42,44,.86f}},
                    {1.33f,{ 16,31,42},{-32,42,.83f}},
                    {1.51f,{ 21,38,44},{-22,28,.78f}}
                };
                constexpr ArmKey sweep[]={
                    {-.16f,{ 27,32,67},{ -7,20,.72f}},
                    { .06f,{ 13,27,52},{ -9,24,.77f}},
                    { .21f,{-23,44,39},{-12,24,.77f}},
                    { .36f,{-11,69,22},{-19,33,.80f}},
                    { .56f,{ -6,113,15},{ -8,28,.88f}},
                    { .75f,{ -6,128,16},{19,34,.91f}},
                    { .88f,{ -6,128,15},{22,36,.91f}},
                    {1.03f,{ -7,82,18},{ 4,39,.88f}},
                    {1.17f,{-15,40,24},{-15,41,.87f}},
                    {1.33f,{-23,42,31},{-18,38,.82f}},
                    {1.47f,{ -5,29,39},{-15,23,.76f}}
                };
                float open=ease(-.216f,.079f,t);
                float early=t+.13f*ease(-.136f,.154f,t)*ease(.81f,.433f,t);
                if(drive)early+=.051f*ease(.967f,1.17f,t);
                else early+=.044f*ease(.91f,1.148f,t);
                stretch.mix(drive?ArmKey::sample(draw,early):ArmKey::sample(sweep,early),step.quick*open);
            }
            a.mix(stretch,leap*cover);
        }
        if(step.through>0){
            // Keep the elbow out beside the head. The other hand
            // travels behind the hip until the front shoe takes weight.
            constexpr ArmKey pump[]={
                {-.21f,{-36,27,53},{-14,17,.72f}},
                {-.06f,{-30,25,48},{-12,21,.73f}},
                { .044f,{ -4,25,56},{-11,19,.70f}},
                { .17f,{ 29,34,90},{ -7,13,.48f}},
                { .356f,{ 49,51,99},{  3,14,.29f}},
                { .507f,{ 47,63,96},{ 11,19,.34f}},
                { .705f,{ 16,53,104},{ 17,32,.68f}},
                { .862f,{ 16,51,108},{ 11,46,.85f}},
                { .997f,{ 15,39,101},{  2,43,.87f}},
                {1.16f,{-10,24,63},{ -9,32,.84f}},
                {1.32f,{-31,28,46},{-20,24,.76f}},
                {1.47f,{-39,25,61},{-17,18,.64f}}
            };
            constexpr ArmKey counter[]={
                {-.22f,{ 34,20,89},{-11,16,.58f}},
                {-.045f,{ 10,28,63},{-13,17,.69f}},
                { .11f,{-22,30,47},{-11,21,.77f}},
                { .32f,{-37,44,36},{-14,26,.81f}},
                { .52f,{-41,54,24},{-27,39,.78f}},
                { .73f,{-42,55,34},{-42,45,.79f}},
                { .95f,{-44,48,26},{-38,37,.81f}},
                {1.12f,{-37,27,29},{-20,26,.79f}},
                {1.28f,{  7,22,57},{-10,18,.66f}},
                {1.49f,{ 32,19,85},{ -9,14,.56f}}
            };
            float swing=t+.066f*ease(-.284f,.053f,t)*ease(.54f,.251f,t);
            a.mix(drive?ArmKey::sample(pump,swing):ArmKey::sample(counter,swing),step.through);
        }
        float follow=.071f*sinf(pi*(phase*1.73f+(drive?.2f:1.17f)));
        if(drive)follow+=step.through*.168f*ease(.23f,.647f,phase)*ease(1.162f,.867f,phase);
        return {forward,up,drive?step.side:-step.side,a,follow};
    }
    // Hip flexion, knee flexion and shoe pitch. On the way up to a
    // ledge the shin folds under the thigh before clearing the edge.
    // Interpolating the ankle directly to the higher plane used to
    // pull the knee past the ribs halfway through the wind-up.
    V leadLeg()const{
        constexpr MotionKey jog[]={
            {-.26f,{-16, 32,-38}}, {-.12f,{-17, 44,-63}},
            { .06f,{ -6, 72,-72}}, { .26f,{ 21, 91,-56}},
            { .49f,{ 49, 80,-10}}, { .65f,{ 56, 57,  9}},
            { .78f,{ 48, 34,  6}}, { .91f,{ 35, 19, -2}},
            {1.05f,{ 30, 38, -3}}
        };
        constexpr MotionKey climb[]={
            {-.26f,{-15, 36,-49}}, {-.11f,{-16, 53,-71}},
            { .035f,{  4, 90,-81}}, { .185f,{ 35,124,-72}},
            { .29f,{ 58,132,-56}}, { .405f,{ 75,122,-26}},
            { .54f,{ 86, 99,  3}}, { .68f,{ 80, 69, 16}},
            { .815f,{64, 54, 12}}, {1.01f,{ 47, 43,  0}}
        };
        constexpr MotionKey bound[]={
            {-.29f,{-21, 35,-37}}, {-.06f,{ -7, 71,-70}},
            { .12f,{ 19, 99,-60}}, { .24f,{ 41,101,-41}},
            { .34f,{ 59, 96,-21}}, { .48f,{ 75, 83,  4}},
            { .57f,{ 77, 63,  3}}, { .66f,{ 65, 48,  8}},
            { .76f,{ 42, 22,  9}}, { .87f,{ 26, 12,  2}},
            { .98f,{ 25, 21, -2}}, {1.09f,{ 29, 41, -4}}
        };
        float t=phase+.021f;
        V a=MotionKey::sample(jog,t);
        if(uphill>0)a=lerp(a,MotionKey::sample(climb,t),uphill);
        if(leap>0){
            float speed=step.quick*ease(-.11f,.25f,t)*ease(.89f,.537f,t);
            V reach=MotionKey::sample(bound,t+speed*.095f);
            reach.y-=speed*18.f;
            a=lerp(a,reach,leap);
        }
        if(t>1.22f&&!step.gather.fixed){
            constexpr MotionKey follow[]={
                {1.22f,{ 25, 51, -8}}, {1.42f,{ -9, 35,-22}},
                {1.56f,{-20, 39,-47}}, {1.71f,{ -9, 68,-72}},
                {1.86f,{ 18, 96,-61}}
            };
            a=lerp(a,MotionKey::sample(follow,t),ease(1.22f,1.45f,t));
        }
        if(step.through>0){
            constexpr MotionKey strike[]={
                {-.23f,{-20, 36,-48}}, {-.039f,{  1, 71,-66}},
                { .09f,{ 34,104,-59}}, { .245f,{ 70, 98,-19}},
                { .425f,{ 89, 79, 14}}, { .60f,{ 88, 78, 17}},
                { .72f,{ 82, 74, 17}}, { .81f,{ 70, 59, 14}},
                { .90f,{ 49, 34,  9}}, {1.01f,{ 23, 14,  0}},
                {1.16f,{ 28, 46, -4}}
            };
            float sweep=t+.068f*ease(-.32f,.062f,t)*ease(.558f,.21f,t);
            a=lerp(a,MotionKey::sample(strike,sweep),step.through*ease(1.32f,1.09f,t));
        }
        a.x=std::clamp(a.x,-38.f,91.f);
        a.y=std::clamp(a.y,15.f,134.f);
        return a*rad;
    }
    // The last long stride starts with the knee in front and the
    // shin still tucked. The trailing heel stays low through a short
    // step but folds under the seat as a bound brings both legs through.
    V recovery()const{
        constexpr MotionKey flat[]={
            {-.55f,{ 49,105,-39}}, {-.43f,{ 56, 82,-15}},
            {-.32f,{ 54, 55,  6}}, {-.20f,{ 46, 29,  9}},
            {-.10f,{ 37, 18,  0}}, { .01f,{ 27, 23,  0}},
            { .42f,{  3, 36,-10}}, { .56f,{-16, 26,-32}},
            { .68f,{-29, 19,-53}}, { .76f,{-31, 22,-65}},
            { .86f,{-25, 47,-76}}, {1.00f,{ -7, 88,-83}},
            {1.13f,{ 19,110,-65}}, {1.24f,{ 40,108,-40}},
            {1.37f,{ 56, 81, -6}}, {1.49f,{ 52, 45,  9}},
            {1.61f,{ 38, 23,  3}}, {1.76f,{ 12, 31,  0}}
        };
        constexpr MotionKey rise[]={
            { .43f,{ -5, 14,-32}}, { .58f,{-15, 16,-59}},
            { .67f,{-15, 26,-68}}, { .76f,{-11, 48,-74}},
            { .87f,{ -3, 73,-82}}, {1.00f,{ 10, 99,-87}},
            {1.13f,{ 27,112,-75}}, {1.25f,{ 45,107,-46}},
            {1.36f,{ 55, 91,-14}}, {1.52f,{ 51, 47,  9}}
        };
        constexpr MotionKey bound[]={
            { .45f,{-13, 23,-41}}, { .53f,{-20, 15,-58}},
            { .59f,{-18, 25,-72}}, { .65f,{-10, 61,-85}},
            { .71f,{  3, 88,-92}}, { .78f,{ 22,110,-87}},
            { .83f,{ 35,112,-72}}, { .89f,{ 53,104,-42}},
            { .98f,{ 61, 72,-14}}, {1.09f,{ 53, 43, -6}},
            {1.18f,{ 45, 44,-13}}, {1.33f,{ 36, 56,-23}}
        };
        float t=phase+.019f;
        V a=MotionKey::sample(flat,t);
        float kick=ease(.181f,.421f,t);
        if(uphill>0)a=lerp(a,MotionKey::sample(rise,t),uphill*kick);
        if(leap>0){
            float gather=step.gather.fixed?1.f:ease(1.242f,.888f,t);
            V follow=MotionKey::sample(bound,t);
            if(step.quick>0){
                constexpr MotionKey close[]={
                    { .52f,{-20, 16,-51}}, { .59f,{-16, 39,-72}},
                    { .66f,{  0, 77,-84}}, { .76f,{ 24,110,-77}},
                    { .86f,{ 55,116,-48}}, { .94f,{ 68,107,-27}},
                    {1.04f,{ 69, 89, -5}}, {1.13f,{ 62, 73, -3}},
                    {1.24f,{ 55, 61,-11}}, {1.38f,{ 32, 49,-23}}
                };
                float forward=t+.018f*ease(.545f,.781f,t)*ease(1.205f,.939f,t);
                V pose=MotionKey::sample(close,forward);
                float through=ease(.74f,.935f,t)*ease(1.229f,1.036f,t);
                pose.x+=3.f*through;
                pose.y+=3.f*through;
                follow=lerp(follow,pose,step.quick);
            }
            a=lerp(a,follow,leap*kick*gather);
        }
        if(step.through>0){
            // A long heel recovery keeps the takeoff foot behind the
            // hips right up to contact. Pass the knee during absorption.
            constexpr MotionKey heel[]={
                { .43f,{-13,18,-44}}, { .53f,{-24, 14,-65}},
                { .63f,{-23,47,-79}}, { .76f,{-17, 79,-86}},
                { .93f,{-10,94,-87}}, {1.04f,{  0,105,-82}},
                {1.16f,{ 19,107,-65}}, {1.29f,{ 41, 98,-36}},
                {1.41f,{ 51,69,-14}}, {1.58f,{ 38, 29,  6}}
            };
            a=lerp(a,MotionKey::sample(heel,t),step.through*kick);
        }
        return a*rad;
    }
};

} // namespace gs
