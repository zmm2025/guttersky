#pragma once
#include "locomotion.hpp"

namespace gs {

// Motion in the frame of the obstacle. Zero is the arrival of the hand,
// not the jump input. The pressure moves from heel to fingers while
// the near leg comes through under the other knee.
struct VaultStroke {
    const Reach& path;
    float t;
    V right,up,forward;
    explicit VaultStroke(const Runner& r):path(r.reach),t(path.vaultTime()),
        right(path.edge*path.lead),up(path.normal),forward(-path.out()){}
    V local(V v)const{return right*v.x+up*v.y+forward*v.z;}
    struct Body {V hips,axis,ribs,belt,head;};
    // Speed vault. The foot on the hand side pushes from the ground.
    // The opposite foot leads out to the side. The shoulder travels
    // across the planted wrist while both knees pass behind it.
    Body runThrough(const Runner& r)const{
        struct Key {float t;V hips,spine,belt;};
        // Pelvis displacement, spine pitch/bank and shoulder turn,
        // then pelvic turn and the two lateral tilts.
        constexpr Key keys[]={
            {-.39f,{.000f,.948f,-.025f},{13, 1,-17},{ 16, -4,  3}},
            {-.30f,{.023f,.871f,-.024f},{17, 8, -9},{ -2, -8, -7}},
            {-.23f,{.036f,.924f,-.032f},{19,17,  9},{-18,-16,-11}},
            {-.14f,{.038f,1.12f,-.019f},{28,21, 24},{-27,-25,-18}},
            {-.07f,{.043f,1.31f,-.009f},{41,24, 26},{-23,-32,-27}},
            { .00f,{.045f,1.44f, .006f},{55,26, 13},{-14,-37,-38}},
            { .07f,{.053f,1.526f, .005f},{65,29, -7},{  3,-40,-53}},
            { .14f,{.056f,1.567f,-.002f},{69,30,-16},{ 19,-39,-56}},
            { .21f,{.052f,1.581f,-.007f},{67,30,-17},{ 21,-37,-47}},
            { .27f,{.041f,1.55f, .003f},{62,27,-15},{ 13,-34,-36}},
            { .34f,{.034f,1.44f, .022f},{52,23,-13},{  1,-28,-29}},
            { .41f,{.041f,1.26f, .023f},{41,17, -9},{ -8,-18,-20}},
            { .47f,{.059f,1.05f, .019f},{32,12,-10},{ -9,-12,-13}},
            { .56f,{.072f,.905f, .027f},{21, 7,  4},{ -6, -7,-10}},
            { .64f,{.042f,.919f,-.026f},{15, 3, 15},{  4, -2, -4}},
            { .76f,{.010f,.955f,-.033f},{12, 1,  0},{ 11,  1,  3}}
        };
        V base=MotionKey::read(keys,t,&Key::hips);
        V bend=MotionKey::read(keys,t,&Key::spine)*rad;
        V twist=MotionKey::read(keys,t,&Key::belt)*rad;
        float rise=ease(-.233f,-.014f,t);
        float contact=rise*ease(.413f,.231f,t);
        float tilt=ease(.254f,.461f,t);
        float ground=dot(path.from-r.p,up);
        if(path.descent<=0){
            // Bank into the straight arm while the free knee is high.
            // Keep the hips behind that shoulder until the palm rolls.
            float bank=ease(-.364f,-.079f,t)*ease(.753f,.389f,t);
            bend.x+=.074f*ease(-.122f,.021f,t)*ease(.364f,.168f,t);
            bend.y+=.102f*ease(-.384f,-.277f,t)*ease(-.063f,-.217f,t);
            base.x+=.046f*bank;
            base.z-=.078f*ease(-.22f,.021f,t)*ease(.456f,.172f,t);
            base.y+=.044f*ease(.307f,.454f,t)*ease(.544f,.471f,t);
        }
        if(path.descent>0){
            // A drop carries the centre of mass past the crest. Meet
            // the actual fall rather than stretching a level jump.
            float over=rise*ease(.319f,.232f,t);
            // On a fold the takeoff normal tilts toward or away from
            // the bench. Measure in the palm's frame like the hips.
            float lip=dot(path.hand-path.from,up);
            float press=base.y+ground+(lip-.95f)*over;
            float drop=ease(.258f,.47f,t);
            float land=.572f+.383f*drop-.137f*ease(.418f,.541f,t);
            base.y=lerp(press,land,ease(.241f,.352f,t))+path.impactRise();
            // The collision capsule still clears the back of the bench
            // as the body unfolds. Counting both rises puts a second
            // crest in the hip path after the hand has already released.
            float arc=dot(path.hand-r.p,up)+.616f-2.86f*sq(std::max(0.f,t-.212f));
            float join=sat(1.f-fabsf(base.y-arc)/.121f);
            float fall=std::min(base.y,arc)-.03025f*sq(join);
            base.y=lerp(base.y,fall,ease(.167f,.244f,t)*ease(.497f,.412f,t));
        }else{
            base.y+=ground+dot(path.to-path.from,up)*tilt+(path.rise-.95f)*contact;
        }
        if(path.gather>0){
            // Keep the belt closer to level than in the leading-leg
            // sweep. The free knee threads between glove and planted
            // shoe. The shoulders then uncoil into the next leap.
            float press=path.brace()*ease(-.169f,.049f,t);
            float launch=path.pushed()?ease(.004f,.097f,path.runOut):0.f;
            V loading={.019f,0,-.033f};
            if(path.pushed())loading.y=path.preload+path.impulse()+.332f*ease(.018f,.214f,path.runOut);
            else loading.y=dot(path.hand-r.p,up)+path.pushHeight(dot(path.hand-r.p,path.dir));
            base=lerp(base,loading,press);
            V drive=lerp(V{55,12,-16},V{17,5,-24},launch);
            bend=lerp(bend,drive*rad,press);
            twist=lerp(twist,lerp(V{8,-19,-7},V{7,-6,3},launch)*rad,press);
        }
        V axis=local({sinf(bend.y),cosf(bend.x)*cosf(bend.y),sinf(bend.x)*cosf(bend.y)});
        auto across=[&](float yaw,float roll){
            return local({cosf(yaw)*cosf(roll),sinf(roll),sinf(yaw)*cosf(roll)})*path.lead;
        };
        V ribs=norm(reject(across(bend.z,twist.y),axis),path.edge);
        V belt=across(twist.x,twist.z);
        V head{bend.x*.233f-.047f*tilt,-twist.y*.561f*path.lead,-.131f*contact};
        return {r.p+local(base),axis,ribs,belt,head};
    }
    Body body(const Runner& r)const{
        if(path.fast())return runThrough(r);
        // Lateral shift, standing height, travel relative to the capsule.
        // The hips lag behind the shoulders on the way up, then pass
        // through as the support arm opens and the stance leg reaches.
        struct Key {float t;V base,spine,turn;};
        constexpr Key keys[]={
            {-.34f,{ .00f,.951f,-.026f},{19,-5, 16},{ 22, -7,  -4}},
            {-.20f,{ .00f,.917f,-.046f},{21,-3, 25},{ 27,-15,  -7}},
            {-.10f,{ .00f,.909f,-.029f},{28, 0, 34},{ 32,-25, -12}},
            { .00f,{ .00f,.995f, .009f},{37, 5, 42},{ 32,-34, -19}},
            { .10f,{-.01f,1.171f,-.017f},{43,12, 36},{ 27,-39, -24}},
            { .19f,{-.02f,1.322f,-.088f},{48,17, 21},{ 19,-43, -31}},
            { .27f,{-.03f,1.389f,-.138f},{53,21,  7},{ 12,-45, -34}},
            { .34f,{-.04f,1.419f,-.152f},{55,29, -8},{  2,-46, -33}},
            { .41f,{-.05f,1.393f,-.123f},{49,34,-20},{-11,-44, -30}},
            { .48f,{-.05f,1.281f,-.094f},{33,36,-28},{-18,-40, -26}},
            { .55f,{-.04f,1.108f,-.038f},{14,31,-32},{-21,-34, -23}},
            { .63f,{-.03f,.974f,-.041f},{ 7,24,-32},{-18,-24, -19}},
            { .72f,{-.02f,.943f,-.045f},{ 6,14,-29},{-16,-14, -13}},
            { .82f,{ .00f,.954f,-.025f},{13, 7,-24},{-11, -6,  -6}},
            { .94f,{ .00f,.953f,-.045f},{14, 0,-13},{ -4,  2,  -1}}
        };
        V base=MotionKey::read(keys,t,&Key::base);
        V bend=MotionKey::read(keys,t,&Key::spine)*rad;
        V turn=MotionKey::read(keys,t,&Key::turn)*rad;
        float top=ease(-.102f,.194f,t)*ease(.672f,.424f,t);
        float ground=dot(path.from-r.p,up)+dot(path.to-path.from,up)*ease(.311f,.59f,t);
        base.y+=ground+(path.rise-.855f)*top;
        base.y-=std::max(0.f,path.rise-.855f)*top*ease(.413f,.599f,t);
        base.z-=.063f*ease(-.281f,-.043f,t)*ease(.572f,.234f,t);
        base.x+=.038f*ease(.375f,.559f,t)*ease(.946f,.716f,t);
        // Preserve the space between the pushing knee and the lip on
        // a close or diagonal takeoff. Release the guide at heel strike.
        float load=ease(-.214f,.042f,t)*ease(.551f,.213f,t);
        float start=dot(path.from-path.hand,-forward);
        float windup=std::min(.904f,start-.325f);
        float guide=lerp(windup,dot(path.to-path.hand,-forward),t/Reach::catchTime);
        float near=std::max(0.f,.891f-windup);
        // If the takeoff is close to the obstacle the hips slow while
        // the loaded leg comes up. Lead with the head and outside knee.
        guide+=near*.489f*ease(-.065f,.229f,t)*ease(.414f,.218f,t);
        guide+=std::max(0.f,path.depth-.166f)*ease(.413f,.192f,t)*.232f;
        float low=ease(.83f,.617f,path.rise);
        float crowd=low*ease(-.195f,-.018f,t)*ease(.17f,.009f,t);
        base.z+=.106f*crowd;
        base.y-=.066f*crowd;
        float gap=dot(r.p-path.hand,-forward);
        base.z+=std::clamp(gap-guide,-.324f,.104f)*load;
        // Return to the terrain under the actual stance once steering
        // takes over. A step down can begin during the follow-through.
        base.y-=ease(.573f,.731f,t)*ground;
        base.y-=.081f*low*ease(.32f,.491f,t)*ease(.639f,.531f,t);
        V axis=local({sinf(bend.y),cosf(bend.x)*cosf(bend.y),sinf(bend.x)*cosf(bend.y)});
        auto across=[&](float yaw,float roll){
            return local({cosf(yaw)*cosf(roll),sinf(roll),sinf(yaw)*cosf(roll)})*path.lead;
        };
        V ribs=norm(reject(across(bend.z,turn.y),axis),path.edge);
        V belt=across(turn.x,turn.z);
        float glance=ease(.294f,.535f,t)*ease(.891f,.65f,t);
        V head={.371f*bend.x+.278f*glance,-.284f*turn.y*path.lead,-.113f*top};
        return {r.p+local(base),axis,ribs,belt,head};
    }
    struct Leg {V upper,lower,toe,sole;};
    Leg leg(bool near)const{
        // Each segment turns independently as the shin threads the
        // gap. The inside heel cannot take the diagonal shortcut from
        // its last plant straight through the outside knee.
        struct Key {float t;V thigh,calf,shoe;};
        constexpr Key outside[]={
            {-.27f,{-14,-6,0},{-49, 2,0},{-42,  0,  0}},
            {-.15f,{  2,-9,0},{-71, 0,0},{-57,  0,  0}},
            {-.04f,{ 31,-21,0},{-68, 8,0},{-38,  0,  0}},
            { .06f,{ 67,-31,0},{-37,14,0},{ -6,  5,  0}},
            { .14f,{ 98,-36,0},{ -7, 8,0},{ 24,  8,  0}},
            { .24f,{107,-38,0},{ 15, 7,0},{ 21,  8,  0}},
            { .34f,{106,-32,0},{ 26, 7,0},{ 16, 10,  0}},
            { .43f,{103,-22,0},{ 22, 5,0},{  9,  9,  0}},
            { .55f,{118, -8,0},{ 17, 0,0},{ 29,  5,  0}},
            { .62f,{107, -6,0},{ 27,-2,0},{ 29, -2,  0}},
            { .72f,{ 84, -7,0},{ 25, 1,0},{  4, -6,  0}},
            { .80f,{ 64, -8,0},{ 11, 1,0},{ -4, -6,  0}},
            { .89f,{ 25, -9,0},{  4, 0,0},{  0, -6,  0}}
        };
        constexpr Key inside[]={
            {-.30f,{41, 2,0},{ 17, 1,0},{  9,-9, 0}},
            {-.16f,{43, 1,0},{ 18, 0,0},{  3,-8, 0}},
            { .00f,{31, 0,0},{  5, 1,0},{ -7,-6, 0}},
            { .08f,{20,-6,0},{-18, 3,0},{-27,-3, 0}},
            { .16f,{35,-9,0},{-51,12,0},{-57, 4, 3}},
            { .23f,{74,-24,0},{-66,19,0},{-15, 2, 6}},
            { .29f,{91,-24,0},{-34,24,0},{  3, 1, 6}},
            { .35f,{90,-16,0},{ 13,19,0},{ -1,10, 9}},
            { .42f,{70, -8,0},{ 19,13,0},{ -6, 9, 9}},
            { .48f,{54, -7,0},{ 16,10,0},{-23, 4, 5}},
            { .55f,{31, -6,0},{  2, 7,0},{-26, 1, 1}},
            { .65f,{10, -3,0},{-23, 5,0},{  0, 0, 0}}
        };
        constexpr Key drive[]={
            {-.36f,{-24, -3,0},{-65,  1,0},{-54,  1,  0}},
            {-.28f,{ -9,-19,0},{-91,  4,0},{-67,-12,  0}},
            {-.22f,{ 23,-39,0},{-75, -5,0},{-51,-19, -5}},
            {-.14f,{ 67,-56,0},{-21,-39,0},{-24,-31,-13}},
            {-.07f,{ 73,-58,0},{ 26,-58,0},{  9,-45,-19}},
            { .00f,{ 74,-44,0},{ -4,-69,0},{ 16,-51,-24}},
            { .07f,{ 74,-36,0},{-67,-57,0},{-12,-41,-41}},
            { .14f,{ 72,-29,0},{-85,-39,0},{-34,-31,-56}},
            { .21f,{ 68,-25,0},{-82,-27,0},{-46,-28,-48}},
            { .27f,{ 71,-22,0},{-73,-21,0},{-57,-25,-32}},
            { .34f,{ 61,-19,0},{-57,-15,0},{-58,-18,-16}},
            { .41f,{ 60,-12,0},{-34,-22,0},{-43,-12,-10}},
            { .47f,{ 57, -8,0},{ -5,-20,0},{-29, -7, -6}},
            { .54f,{ 53, -6,0},{ 26,-12,0},{-12, -6, -2}},
            { .64f,{ 39, -4,0},{ 23, -5,0},{ -5, -3,  0}},
            { .75f,{  6, -2,0},{-16, -3,0},{-14, -2,  0}}
        };
        constexpr Key follow[]={
            {-.36f,{52,  2,0},{ 19, -3,0},{ 10,  6,  0}},
            {-.29f,{47,  2,0},{  6, -4,0},{  3,  3,  0}},
            {-.21f,{28,  1,0},{-15, -4,0},{ -4,  0,  0}},
            {-.14f,{ 2, -1,0},{-27, -9,0},{-49, -1,  0}},
            {-.07f,{ 5,-14,0},{-59,-16,0},{-66, -9, -7}},
            { .00f,{26,-31,0},{-91,-28,0},{-52,-26,-16}},
            { .07f,{ 44,-30,0},{-101,-52,0},{-46,-39,-17}},
            { .14f,{ 55,-20,0},{-96,-61,0},{-38,-43,-12}},
            { .21f,{ 65, -6,0},{-17,-58,0},{-15,-29,-20}},
            { .27f,{57,  1,0},{ 15,-29,0},{  5,-16,-15}},
            { .34f,{46,  3,0},{ 20,-10,0},{ -3, -6, -6}},
            { .41f,{29,  5,0},{  9,  1,0},{-12,  2, -2}},
            { .47f,{ 9,  4,0},{ -5,  3,0},{-22,  4,  0}},
            { .54f,{-8,  3,0},{-34,  2,0},{ -7,  3,  0}},
            { .65f,{-33, 1,0},{-61,  0,0},{-47,  1,  0}}
        };
        auto read=[&](V Key::*k){
            if(path.fast()){
                // On a drop there is still a running stride to take
                // after the first impact. Keep the free heel folded
                // until the loaded foot starts to come off its toe.
                float swing=t;
                if(path.descent>0&&!near)
                    swing-=.127f*ease(.298f,.474f,t)*ease(.658f,.492f,t);
                return (near?MotionKey::read(follow,t,k):MotionKey::read(drive,swing,k))*rad;
            }
            return (near?MotionKey::read(inside,t,k):MotionKey::read(outside,t,k))*rad;
        };
        auto axis=[&](V p){return local({sinf(p.y),-cosf(p.x)*cosf(p.y),sinf(p.x)*cosf(p.y)});};
        V p=read(&Key::shoe);
        V toe=norm(forward*cosf(p.y)+right*sinf(p.y));
        V pitch=norm(cross(toe,up));
        toe=rotate(toe,pitch,p.x);
        V sole=rotate(rotate(up,pitch,p.x),toe,p.z*path.lead);
        return {axis(read(&Key::thigh)),axis(read(&Key::calf)),toe,sole};
    }
    // Gather the ball of the opposite foot on the measured tread.
    // The other leg clears the lip on its own arc between the two
    // supports. Follow through from the toe when the push succeeds.
    float plant(V root,bool near,V& ankle,Leg& leg,V& pole,float sole)const{
        float age=path.runOut;
        float weight=path.brace();
        float load=ease(-.192f,.049f,t)*weight;
        if(load<=0)return 0;
        V lift,aim;
        float tuck=path.pushed()?ease(.015f,.119f,age):ease(.128f,.274f,t);
        float roll;
        if(!near){
            float over=ease(-.114f,.061f,t);
            roll=-.36f*(1.f-over)-.993f*(path.pushed()?ease(0,.051f,age):ease(.144f,.246f,t));
            V held=path.hand+path.stepOn+up*(.021f*ease(.004f,.024f,age));
            V foot=rotate(forward,path.edge,roll),normal=rotate(up,path.edge,roll);
            float left=ease(.081f,-.086f,t);
            V set=held+normal*sole-foot*.148f+up*(.169f*left)-forward*(.359f*left);
            V back=root+local({-.123f,-.487f,-.547f});
            lift=lerp(set,back,tuck);
            aim=forward-right*(.421f-.312f*tuck);
        }else{
            float send=ease(-.037f,.178f,t);
            float high=ease(-.062f,.077f,t);
            roll=lerp(-.782f,-.219f,high)-.287f*tuck;
            float liftToe=.139f*high*ease(.204f,.095f,t);
            lift=root+local({-.046f,lerp(-.618f,-.367f,high)+liftToe,lerp(-.451f,.283f,send)});
            lift=lerp(lift,root+local({.037f,-.294f,.574f}),tuck);
            aim=forward+right*.167f;
        }
        leg.toe=norm(lerp(leg.toe,rotate(forward,path.edge,roll),load),forward);
        leg.sole=norm(lerp(leg.sole,rotate(up,path.edge,roll),load),up);
        ankle=lerp(ankle,lift,load);
        pole=aim;
        return load;
    }
    // The last foot to leave the ground comes through underneath the
    // raised knee. Express its arc relative to the two lips. Relative
    // joint angles alone would send a toe through a wider obstacle or
    // force the whole shoe to jump when the approach is short.
    V sweep(V ankle)const{
        constexpr MotionKey lane[]={
            {-.02f,{ .185f,.121f,-.63f}},
            { .04f,{ .188f,.173f,-.63f}},
            { .08f,{ .191f,.242f,-.62f}},
            { .12f,{ .188f,.387f,-.59f}},
            { .16f,{ .179f,.573f,-.554f}},
            { .20f,{ .161f,.801f,-.493f}},
            { .24f,{ .142f,.974f,-.386f}},
            { .28f,{ .108f,1.049f,-.21f}},
            { .32f,{ .092f,1.074f,.068f}},
            { .36f,{ .096f,1.018f,.328f}},
            { .40f,{ .078f,.901f,.498f}},
            { .44f,{ .057f,.735f,.554f}},
            { .48f,{ .033f,.54f,.584f}},
            { .55f,{ .018f,.183f,.676f}}
        };
        V offset=MotionKey::sample(lane,t);
        float late=ease(1.357f,.792f,dot(path.from-path.hand,-forward));
        offset.z+=.092f*late*ease(.077f,.181f,t)*ease(.29f,.197f,t);
        float rise=ease(.042f,.203f,t)*ease(.544f,.362f,t);
        offset.y+=(path.rise-.81f)*rise-path.rise;
        offset.y+=dot(path.to-path.from,up)*ease(.366f,.529f,t);
        float lip=dot(path.lip()-path.hand,forward);
        offset.z+=.083f+lip+(path.depth-.166f)*ease(.209f,.399f,t);
        V guide=path.hand+local(offset);
        guide+=right*(dot(path.stepOn,right)-.028f)*ease(.315f,.527f,t);
        return lerp(ankle,guide,ease(-.014f,.096f,t));
    }
    ArmStroke balance(V facing,V high)const{
        if(path.fast()){
            constexpr ArmKey swing[]={
                {-.394f,{ 35,23, 95},{-22,27,.58f}},
                {-.295f,{-14,33, 84},{-18,25,.64f}},
                {-.222f,{-26,44, 57},{-21,21,.69f}},
                {-.143f,{ -6,58, 41},{-22,27,.74f}},
                {-.066f,{  7,52, 38},{-27,32,.76f}},
                { .008f,{ 11,44, 37},{-35,41,.775f}},
                { .108f,{ 14,36, 36},{-47,40,.758f}},
                { .184f,{  8,34, 41},{-48,37,.706f}},
                { .255f,{ -4,32, 42},{-33,26,.685f}},
                { .344f,{-26,27, 32},{-22,25,.61f}},
                { .423f,{-48,21, 29},{-14,22,.64f}},
                { .474f,{-51,13, 46},{ -8,19,.66f}},
                { .548f,{-43,12, 76},{ -5,19,.61f}},
                { .622f,{-29,13, 91},{ -8,17,.54f}},
                { .729f,{ -3,13, 94},{-12,16,.52f}}
            };
            // The outside wrist trails the arm as it changes direction.
            float lag=.126f*ease(-.349f,-.196f,t)-.29f*ease(-.173f,.032f,t)
                +.321f*ease(.121f,.364f,t)-.277f*ease(.409f,.591f,t);
            ArmKey free=ArmKey::sample(swing,t);
            if(path.gather>0){
                float drive=path.pushed()?ease(.004f,.107f,path.runOut):0.f;
                float open=path.brace()*ease(-.216f,-.026f,t);
                float stretch=ease(-.086f,.192f,t);
                V reach=lerp(lerp(V{14,82,54},V{43,63,48},stretch),V{54,24,71},drive);
                free.mix({t,reach,{-4.f-17.f*stretch+14.f*drive,29.f+12.f*stretch,.668f}},open);
                facing=norm(lerp(facing,forward,open),forward);
                high=norm(lerp(high,up,open),up);
            }
            return ArmStroke(facing,high,-path.lead,free,lag);
        }
        constexpr ArmKey curve[]={
            {-.32f,{58,12, 69},{-17,15,.68f}},
            {-.23f,{64,22, 85},{ -9,16,.76f}},
            {-.11f,{47,39,108},{-13,17,.69f}},
            { .00f,{48,61,122},{ -4,23,.64f}},
            { .09f,{58,68,109},{ -7,28,.65f}},
            { .17f,{75,50, 81},{-20,36,.71f}},
            { .25f,{86,28, 54},{-22,39,.59f}},
            { .33f,{68,37, 70},{-17,47,.53f}},
            { .40f,{43,54, 85},{-13,44,.637f}},
            { .47f,{11,60, 92},{-11,34,.523f}},
            { .55f,{-23,59,115},{ -3,26,.476f}},
            { .63f,{-36,43,109},{ -6,15,.487f}},
            { .73f,{-42,28, 78},{-15,13,.619f}},
            { .84f,{-32,19, 91},{-18,16,.631f}},
            { .96f,{ -6,19, 99},{-15,16,.64f}},
            {1.1f,{ 6,13, 75},{-11,15,.58f}}
        };
        return ArmStroke(facing,high,-path.lead,ArmKey::sample(curve,t),-.075f);
    }
    struct Hand {V wrist,fingers,back;float curl;};
    // When the wrist rises, the fingers stay on the coping a little
    // longer. Release that extension as the fingers peel off the edge.
    float knuckle(float pitch)const{
        return std::clamp(pitch*.84f,0.f,.574f)*ease(.649f,.439f,path.handTime());
    }
    // Measure pitch in the plane of the crossing. On a straight arm
    // the projection of the forearm onto the cap disappears as it
    // passes vertical. The tangent of the wall stays well defined.
    Hand pressure(V pin,float extra=0)const{
        float time=path.handTime();
        float rock=path.fast()&&path.descent<=0?ease(.273f,.543f,time):ease(.181f,.501f,time);
        float tip=ease(.426f,.67f,time);
        float pitch=.626f*rock+.468f*tip+.451f*ease(.548f,.682f,time)+extra;
        V slope=rotate(forward,path.edge,-pitch);
        V back=rotate(up,path.edge,-pitch);
        float extend=knuckle(pitch);
        // Project the padded knuckles and the extended fingers onto
        // the support normal. The longer lever takes over during peel.
        float width=path.inset*dot(path.dir,forward);
        float heel=path.fast()?.001f:std::min(.076f,.144f-width);
        float pad=.041f*cosf(pitch)+.113f*sinf(pitch);
        float end=pad+.077f*sinf(pitch-extend);
        float high=.5f*(pad+end+sqrtf(sq(pad-end)+.000036f))-.004f;
        high+=.037f*ease(.605f,.699f,time);
        float slide=.113f*(1.f-cosf(pitch))+.077f*(1.f-cosf(pitch-extend))+.029f*sinf(pitch);
        if(path.fast()){
            // On a narrow rail the fingers have already passed the
            // far edge. Roll over the knuckles instead of levering
            // the wrist up on an unsupported fingertip.
            float rim=ease(.225f,.124f,path.depth);
            float edge=rim*ease(.213f,.529f,time)*ease(.619f,.476f,time);
            slide-=edge*(.091f*(1.f-cosf(pitch))+.011f*sinf(pitch));
            high-=edge*(.018f*sinf(pitch)+.029f*(1.f-cosf(pitch)));
        }
        V wrist=pin+forward*(slide-.061f-heel)+up*high;
        return {wrist,slope,back,1.f};
    }
    Hand speedHand(const Runner& r,V root)const{
        float t=path.handTime()/3.068f;
        // Lead the palm up before reaching down. The wrist passes
        // through the fingertips as the elbow opens behind the ribs.
        constexpr MotionKey entry[]={
            {-.361f,{.091f,-.456f,-.039f}},
            {-.28f, { .059f,-.487f, .297f}},
            {-.21f, { .014f,-.293f, .501f}},
            {-.14f, {-.02f,-.216f, .526f}},
            {-.07f, {-.03f,-.319f, .518f}},
            { .00f, {-.04f,-.481f, .382f}}
        };
        constexpr MotionKey exit[]={
            { .16f,{.030f,-.515f,-.328f}},
            { .22f,{.029f,-.416f,-.451f}},
            { .28f,{.003f,-.392f,-.464f}},
            { .35f,{.001f,-.345f,-.468f}},
            { .41f,{.011f,-.397f,-.417f}},
            { .47f,{.043f,-.498f,-.279f}},
            { .54f,{.074f,-.504f, .084f}},
            { .62f,{.074f,-.379f, .393f}},
            { .73f,{.026f,-.177f, .467f}}
        };
        Hand glove=pressure(r.palms[path.lead>0].at);
        float glide=ease(-.094f,.005f,t),sweep=ease(.194f,.331f,t);
        float quick=ease(1.21f,2.724f,path.sweepRate)*ease(-.073f,-.262f,t);
        V reach=root+local(MotionKey::sample(entry,t+.117f*quick));
        reach+=up*std::max(0.f,path.rise-.921f);
        V arrive=lerp(reach,glove.wrist,glide)+up*(.168f*glide*(1-glide));
        V trail=root+local(MotionKey::sample(exit,t));
        float line=ease(-.321f,-.178f,t+.063f*quick);
        V sweepUp=norm(forward+up*(.429f*ease(-.344f,-.202f,t+.061f*quick)));
        V aim=norm(lerp(sweepUp,glove.fingers,ease(-.172f,-.047f,t)),forward);
        V fingers=norm(lerp(aim,norm(-forward-up*.375f),ease(.181f,.303f,t)),-up);
        V back=norm(lerp(glove.back,right-up*.15f,sweep),right);
        return {lerp(arrive,trail,sweep),fingers,back,.714f+.286f*line-.347f*sweep};
    }
    Hand support(const Runner& r,V root)const{
        if(path.fast())return speedHand(r,root);
        float pull=ease(.617f,.793f,path.handTime());
        Hand glove=pressure(r.palms[path.lead>0].at);
        V wrist=glove.wrist,slope=glove.fingers,back=glove.back;
        constexpr MotionKey before[]={
            {-.338f,{ .042f,-.441f,.318f}},
            {-.181f,{ .065f,-.385f,.489f}},
            {-.107f,{ .084f,-.365f,.524f}},
            {-.013f,{ .068f,-.414f,.46f}}
        };
        float press=ease(-.196f,.017f,t);
        V ahead=root+local(MotionKey::sample(before,t));
        ahead+=up*(std::max(0.f,path.rise-.862f)*.777f);
        V arrive=lerp(ahead,wrist,press)+up*(.057f*4*press*(1.f-press));
        constexpr MotionKey after[]={
            { .55f,{.12f,-.344f,-.398f}},
            { .66f,{.16f,-.319f,-.483f}},
            { .73f,{.128f,-.389f,-.481f}},
            { .81f,{.058f,-.542f,-.319f}},
            { .91f,{.042f,-.571f,-.191f}},
            {1.00f,{.063f,-.564f,-.152f}},
            {1.12f,{.08f,-.524f,-.238f}}
        };
        V trail=root+local(MotionKey::sample(after,t));
        float away=dot(path.lip()-trail,-forward)-path.depth;
        float height=dot(path.hand-trail,up)+.23f;
        if(away<.361f&&height>0)trail+=up*std::min(.261f,height)*ease(.361f,.123f,away);
        V fingers=norm(lerp(norm(forward-up*.206f),slope,ease(-.206f,-.071f,t)));
        float flick=ease(.558f,.738f,path.handTime());
        fingers=norm(lerp(fingers,norm(-up-forward*.711f),flick));
        return {lerp(arrive,trail,pull),fingers,norm(lerp(back,right+up*.27f,pull)),
            lerp(lerp(.78f,1.f,ease(-.29f,-.12f,t)),.701f,pull)};
    }
};

} // namespace gs
