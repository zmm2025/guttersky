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
    Body body(const Runner& r)const{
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
        auto read=[&](V Key::*k){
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
        float rock=ease(.181f,.501f,time);
        float tip=ease(.426f,.67f,time);
        float pitch=.626f*rock+.468f*tip+.451f*ease(.548f,.682f,time)+extra;
        V slope=rotate(forward,path.edge,-pitch);
        V back=rotate(up,path.edge,-pitch);
        float extend=knuckle(pitch);
        // Project the padded knuckles and the extended fingers onto
        // the support normal. The longer lever takes over during peel.
        float width=path.inset*dot(path.dir,forward);
        float heel=std::min(.076f,.144f-width);
        float pad=.041f*cosf(pitch)+.113f*sinf(pitch);
        float end=pad+.077f*sinf(pitch-extend);
        float high=.5f*(pad+end+sqrtf(sq(pad-end)+.000036f))-.004f;
        high+=.037f*ease(.605f,.699f,time);
        float slide=.113f*(1.f-cosf(pitch))+.077f*(1.f-cosf(pitch-extend))+.029f*sinf(pitch);
        V wrist=pin+forward*(slide-.061f-heel)+up*high;
        return {wrist,slope,back,1.f};
    }
    Hand support(const Runner& r,V root)const{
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
