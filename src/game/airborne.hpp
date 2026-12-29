#pragma once
#include "locomotion.hpp"

namespace gs {

// Both kinds of jump use the same shoulder coordinates. Transfer
// swing, elbow bend and swivel before placing the wrist. A straight
// blend between a raised hand and a trailing hand crosses the shoulder.
struct JumpArm {
    V angles;
    float swivel,flex,roll,open;
    ArmStroke solve(V forward,V up,float side)const{
        return {forward,up,side,angles,swivel,flex,roll,open};
    }
    void leave(const JumpArm& raised,float weight,bool drive){
        float arc=4.f*weight*(1.f-weight)*ease(43.f,126.f,raised.angles.x);
        angles=lerp(angles,raised.angles,weight);
        angles.z+=arc*(drive?18.f:35.f);
        angles.y-=arc*(drive?6.f:14.f);
        swivel=lerp(swivel,raised.swivel,weight)-.19f*arc;
        flex=lerp(flex,raised.flex,weight);
        roll=lerp(roll,raised.roll,weight);
        open=lerp(open,raised.open,weight);
    }
};

// Countermovement from a standstill. Angles are local to the travelling
// rib cage. During flight the pelvis moves around the ballistic centre
// of mass. The heels lift and return about the same two forefeet.
struct VerticalStroke {
    float t=0,weight=0,prior=0,mix=0;
    V hip{},bend{},load{},roll{};
    float tight=0,low=0,front=0,sideRoom[2]{};
    VerticalStroke()=default;
    explicit VerticalStroke(const Runner& r){
        weight=r.verticalJump.blend();
        if(weight==0)return;
        t=r.verticalJump.time;
        tight=r.verticalJump.tight;
        low=r.verticalJump.overhead;
        front=r.verticalJump.front;
        for(int i=0;i<2;i++)sideRoom[i]=r.verticalJump.side[i];
        prior=r.verticalJump.prior;
        mix=ease(0,.266f,r.verticalJump.overlap);
        // Hip height, fore-aft offset, heel angle. Trunk pitch, nod,
        // pelvic pitch. At contact both the knee and ankle are yielding.
        struct Key {float t;V base,angle;};
        constexpr Key curve[]={
            {-.825f,{.994f,-.029f,  0},{ 3,   0, 0}},
            {-.731f,{.939f,-.091f,  0},{25,  12, 7}},
            {-.593f,{.803f,-.157f,  0},{48,  16,19}},
            {-.454f,{.624f,-.203f,  0},{57,  11,27}},
            {-.366f,{.584f,-.196f,  0},{58,   5,29}},
            {-.294f,{.609f,-.161f,  0},{54,  -3,27}},
            {-.202f,{.691f,-.121f,  0},{42, -12,23}},
            {-.113f,{.785f,-.091f, -1},{32,-26,16}},
            {-.041f,{.941f,-.052f, -7},{25,-29,11}},
            {-.018f,{1.005f,-.023f,-16},{20,-29,9}},
            { .000f,{1.049f,-.003f,-26},{17,-28, 7}},
            { .052f,{1.197f,.029f,-33},{13,-24, 6}},
            { .162f,{1.408f,.053f,-38},{ 6,-22, 1}},
            { .301f,{1.508f,.064f,-32},{ 0,-25, 0}},
            { .450f,{1.413f,.076f,-29},{-5,-24,-2}},
            { .558f,{1.211f,.098f,-32},{-7,-27,-5}},
            { .604f,{1.101f,.105f,-38},{-7,-26,-6}},
            { .625f,{1.042f,.102f,-39},{-7,-25,-7}},
            { .646f,{1.002f,.091f,-31},{-6,-25,-7}},
            { .683f,{.894f,.063f,-10},{-4,-26,-6}},
            { .746f,{.764f,-.004f,  0},{ 4,-30,-1}},
            { .842f,{.678f,-.076f,  0},{17,-32, 8}},
            { .928f,{.642f,-.137f,  0},{24,-29,13}},
            {1.012f,{.664f,-.158f,  0},{27,-27,13}},
            {1.138f,{.760f,-.155f,  0},{24,-25,12}},
            {1.313f,{.917f,-.094f,  0},{11,-17, 6}},
            {1.472f,{.990f,-.042f,  0},{ 3,   0, 2}},
            {1.616f,{.987f,-.028f,  0},{ 2,   6, 1}},
            {1.781f,{.994f,-.029f,  0},{ 3,   1, 0}}
        };
        hip=MotionKey::read(curve,t,&Key::base);
        // Keys include the rise and fall so the tangent through toe-off
        // and contact stays continuous. Apply that part via the capsule.
        if(t>0&&t<Runner::StandingJump::air)
            hip.x-=Runner::StandingJump::arc(t);
        bend=MotionKey::read(curve,t,&Key::angle);
        if(mix>0){
            hip=lerp(hip,MotionKey::read(curve,prior,&Key::base),mix);
            bend=lerp(bend,MotionKey::read(curve,prior,&Key::angle),mix);
        }
        hip.z=std::min(0.f,hip.z*rad);
        bend*=rad;
        hip.y*=1.f-.54f*tight;
        bend.x*=1.f-.53f*tight;
        bend.z*=1.f-.42f*tight;
        if(front>0){
            // Sit back from a close wall. With the shins upright, a
            // smaller bend keeps the knees and the hood inside the gap.
            float fold=ease(.97f,.637f,hip.x);
            hip.y-=front*(.079f+.105f*fold+.023f*ease(.427f,.617f,t)*ease(.807f,.669f,t));
            hip.x+=.127f*fold*front;
            bend.x-=.14f*front*fold;
        }
        float tuck=r.verticalJump.duck;
        float bob=ease(-.128f,.023f,t)*ease(.771f,.623f,t);
        hip.x-=.084f*tuck*bob;
        bend.y+=.234f*tuck*bob;
        // Weight shifts onto one leg through the catch. Bank the
        // shoulder line separately so the neck can stabilise the gaze.
        // Lateral hip travel, spine lean and waist twist, then roll of
        // the waist, shoulders and head.
        struct Balance {float t;V shift,bank;};
        constexpr Balance keys[]={
            {-.825f,{.008f,-.012f, .03f},{-1,-2,-2}},
            {-.425f,{.017f,-.033f, .03f},{-4, 2,-2}},
            {-.148f,{.009f, .036f,-.04f},{-5,-3,-1}},
            { .000f,{.015f, .023f,-.03f},{-2,-1,-1}},
            { .227f,{.025f, .008f,-.02f},{ 0,-3, 1}},
            { .515f,{.033f, .046f,-.02f},{-1,-4, 2}},
            { .638f,{.035f, .069f,-.04f},{-3,-4, 1}},
            { .861f,{.056f, .053f,-.09f},{ 3,-3, 1}},
            {1.067f,{.079f, .033f,-.03f},{ 4,-6, 1}},
            {1.290f,{.088f, .028f, .00f},{ 1,-7, 2}},
            {1.531f,{.059f, .033f,-.06f},{-2,-4, 3}},
            {1.807f,{.010f, .005f, .00f},{-1, 0, 1}}
        };
        load=MotionKey::read(keys,t,&Balance::shift);
        roll=MotionKey::read(keys,t,&Balance::bank);
        if(mix>0){
            load=lerp(load,MotionKey::read(keys,prior,&Balance::shift),mix);
            roll=lerp(roll,MotionKey::read(keys,prior,&Balance::bank),mix);
        }
        roll*=rad;
        float lean=sideRoom[0]-sideRoom[1];
        load.x=lerp(load.x,.074f*lean,fabsf(lean));
        load.y+=lean*.072f;
        if(r.verticalJump.heelStart>0){
            float press=ease(.16f,.0f,t)*(1.f-std::max({tight,front,sideRoom[0],sideRoom[1]}));
            V aim=r.verticalJump.steer*press;
            float side=dot(aim,cross(r.torso,r.up)),along=dot(aim,r.torso);
            load.x+=side*.048f;
            load.y+=side*.123f;
            hip.y+=along*.047f;
            bend.x+=along*.105f;
            roll.z-=side*.062f;
        }
        // At full extension a side shift costs some vertical reach.
        float offset=fabsf(lean)+.47f*front;
        hip.x-=.009f*offset*ease(-.048f,-.003f,t)*ease(.115f,.006f,t);
    }
    JumpArm arm(float side)const{
        // Shoulder swing, elbow flexion, elevation out to the side.
        // Swivel is measured about the humerus. The wrist trails the
        // backswing, then straightens as the hands pass the brow.
        struct Key {float t;V angles,hand;};
        constexpr Key curve[]={
            {-.825f,{  3,19, 9},{ 20, 3,.44f}},
            {-.749f,{ 16,44,11},{ 21,-3,.57f}},
            {-.667f,{ -2,28,15},{ 14,-5,.71f}},
            {-.568f,{-38,24,16},{  7, 1,.79f}},
            {-.468f,{-76,15, 4},{  8, 5,.85f}},
            {-.392f,{-76,15, 4},{ 12, 1,.90f}},
            {-.300f,{-35,22,14},{ -6,-4,.83f}},
            {-.226f,{ 13,26,14},{ 13,-6,.78f}},
            {-.165f,{ 63,36,10},{ 24,-2,.86f}},
            {-.108f,{105,46, 8},{ 31, 5,.83f}},
            {-.047f,{135,51,11},{ 34, 5,.76f}},
            { .024f,{151,54,12},{ 38, 2,.69f}},
            { .151f,{154,57,19},{ 43, 5,.77f}},
            { .317f,{148,56,19},{ 47, 1,.81f}},
            { .462f,{135,59,21},{ 46, 1,.82f}},
            { .558f,{124,59,24},{ 45, 3,.86f}},
            { .632f,{104,71,26},{ 42, 6,.89f}},
            { .710f,{ 69,79,29},{ 33, 8,.94f}},
            { .791f,{ 41,69,22},{ 23, 7,.96f}},
            { .902f,{ 19,41,15},{  5, 2,.86f}},
            {1.010f,{  4,26,16},{ -7, 1,.78f}},
            {1.134f,{ -8,27,13},{ -7,-1,.74f}},
            {1.342f,{  4,39,13},{ 13, 0,.58f}},
            {1.541f,{ 19,51,11},{ 23,-2,.53f}},
            {1.746f,{  4,30,10},{ 19, 1,.43f}}
        };
        float age=t+side*.004f+.032f*ease(-.791f,-.609f,t)*ease(1.643f,1.303f,t);
        auto pose=MotionKey::read(curve,age,&Key::angles);
        auto hand=MotionKey::read(curve,age,&Key::hand);
        if(mix>0){
            pose=lerp(pose,MotionKey::read(curve,prior+.032f,&Key::angles),mix);
            hand=lerp(hand,MotionKey::read(curve,prior+.032f,&Key::hand),mix);
        }
        // Narrow rooms need the elbow to travel beside the ribs.
        // Under a beam let the hands peak in front of the sternum.
        if(low>0||tight>0){
            float sweep=ease(-.237f,.019f,t)*ease(.969f,.543f,t);
            float wind=ease(-.733f,-.465f,t)*ease(-.192f,-.387f,t);
            float lift=low*ease(47.f,122.f,pose.x);
            pose=lerp(pose,{28+24*sweep,63+10*sweep,21},lift);
            hand=lerp(hand,{23,4,.79f},lift);
            V close={bend.x/rad-7-3*wind-12*sweep,17+4*wind+43*sweep,16+11*wind+21*sweep};
            pose=lerp(pose,close,tight);
            hand=lerp(hand,{3+21*sweep,1,.73f+.1f*sweep},tight);
        }
        float sideWall=sideRoom[side>0];
        if(sideWall>0){
            // In a very narrow lane the hand cannot pass between the
            // thigh and the wall. Fold the forearm in front of the
            // ribs instead, keeping the other arm free to drive.
            float gather=ease(-.289f,.011f,t)*ease(.961f,.438f,t);
            float back=ease(-.792f,-.451f,t)*ease(-.145f,-.362f,t);
            V brace={bend.x/rad+10.f+28*gather-12*back,
                     94.f-21*gather+23*back,7.f};
            float crossing=4*sideWall*(1.f-sideWall)*ease(67.f,-12.f,pose.x);
            pose=lerp(pose,brace,sideWall);
            hand=lerp(hand,{23.f+9*gather,1.f,.541f+.201f*gather},sideWall);
            // Turn the palm in after the forearm has cleared the knee.
            pose.z+=10.f*crossing;
            hand.x-=24.f*crossing;
        }
        float swivel=.09f+.589f*ease(62.f,131.f,pose.x);
        float release=ease(-.179f,-.068f,t)*ease(.268f,.009f,t);
        return {pose,hand.x*rad,hand.y*rad,swivel,hand.z+.21f*release};
    }
};

// Seconds from the last toe leaving the floor. The recovery of the
// push leg and the opening of the lead leg have different timing. A
// ground prediction can interrupt either, including on a higher roof.
struct JumpMotion {
    float time=0,weight=0,run=0,carry=0,arrive=0,remaining=0,hang=0,aloft=0;
    float draft=0,reach=0;
    bool stepOff=false;
    JumpMotion()=default;
    JumpMotion(const Runner& r,const Runner::Flight& air){
        if(!r.leap.active)return;
        remaining=r.leap.remaining;
        float departure=air.age-r.leap.release;
        float flight=std::max(0.f,departure);
        float normal=std::clamp(.738f-r.leap.release,.493f,.755f);
        time=std::min(0.f,departure)+flight*.643f/normal;
        // In a long drop use the extra time for balance. The landing
        // stroke belongs to the predicted impact, even if the ground
        // comes into reach long after a level jump would finish.
        aloft=flight;
        float delay=ease(.008f,.202f,flight+remaining-normal);
        // The wind can pick up a running jump or a near-vertical push.
        // The rising shoulder leads until the head clears the draft.
        // Use velocity to turn the reach over at the actual apex.
        if(r.leap.draft>0){
            float t=r.leap.draft;
            float crest=ease(11.8f,-3.8f,air.rise);
            draft=std::min(t,.594f)+.477f*crest*ease(.197f,.682f,t);
            reach=ease(.019f,.179f,t)*ease(-.038f,.192f,remaining);
        }
        float settle=ease(.309f,.026f,remaining);
        time=lerp(time,std::min(time,.382f),delay);
        time=lerp(time,.643f-remaining,settle);
        hang=ease(.234f,.482f,flight)*delay*ease(.045f,.29f,remaining);
        float transfer=std::max({r.reachArm,r.ascent,r.skid,r.compression,r.swing,
                                 r.wallSoon,fabsf(r.lean),r.seated});
        float gather=r.leap.release>.123f?.047f:.092f;
        weight=ease(.0f,gather,air.age)*ease(-.137f,-.006f,remaining)*
               ease(.491f,.022f,transfer);
        run=ease(.49f,4.16f,r.leap.pace);
        carry=ease(.372f,3.64f,r.speed())*(1.f-.72f*r.leap.brake*ease(6.78f,2.31f,r.speed()));
        arrive=ease(.226f,.046f,remaining);
        stepOff=r.leap.stepOff;
        if(stepOff){
            // Keep running through the edge. A small drop needs
            // the reach almost immediately. A long one has time for
            // the trailing heel and both arms to open out first.
            float total=remaining+flight;
            float high=ease(.283f,.646f,total);
            float span=std::clamp(total*.61f,.109f,.259f);
            arrive=ease(span,.024f,remaining);
            float settle=ease(span+.073f,.012f,remaining);
            time=lerp(std::min(.393f,.067f+flight*.741f),.643f-remaining,settle);
            hang=high*ease(.111f,.344f,flight)*ease(.058f,.319f,remaining);
            float start=std::clamp(.694f*total,.098f,.152f);
            weight=ease(.0f,start,air.age)*ease(-.141f,-.019f,remaining)*ease(.491f,.022f,transfer);
        }
    }
    // Bank toward the loaded foot. The raised knee turns the pelvis
    // first. The rib cage comes over the opposite leg before contact.
    struct Body {V tilt,turn,gaze;};
    Body body()const{
        struct Key {float t;V tilt,turn,gaze;};
        constexpr Key curve[]={
          {-.12f,{ 2,17, -6},{ 2,  4,-2},{  6, 0,5}},
          {-.06f,{ 5,21,  2},{ 5, -3,-5},{  9,-2,7}},
          { .00f,{ 4,14, 10},{-1, -9,-7},{  4,-2,3}},
          { .09f,{ 1, 9, 14},{-6,-12,-5},{  2,-1,1}},
          { .21f,{-2, 7, 10},{-5,-10,-2},{  6, 1,2}},
          { .34f,{-4,10,  3},{-1, -6, 1},{ 11, 4,5}},
          { .49f,{-5,12, -4},{ 4, -3, 4},{ 14, 4,6}},
          { .59f,{-3,10, -6},{ 6, -4, 6},{ 12, 2,5}},
          { .65f,{-1,13, -4},{ 5, -7, 4},{  9, 0,4}},
          { .72f,{ 2,24,  4},{-2, -3,-3},{ 18,-3,8}},
          { .83f,{ 3,15,  9},{-6,  5,-5},{  6,-3,3}}
        };
        V tilt=MotionKey::read(curve,time,&Key::tilt);
        V turn=MotionKey::read(curve,time,&Key::turn);
        V gaze=MotionKey::read(curve,time,&Key::gaze);
        if(hang>0){
            float opening=ease(.393f,1.157f,aloft);
            float lean=sinf(aloft*5.07f-.6f);
            float wind=sinf(aloft*3.682f-.313f);
            // The shoulder girdle counters the scissoring thighs.
            tilt=lerp(tilt,V{-3.2f*lean,10.3f+opening*9.f-3.4f*lean,wind*13.f+2.2f},hang);
            turn=lerp(turn,V{-6.1f*wind,-10.f*wind-1.46f,6.f*lean},hang);
            gaze=lerp(gaze,V{13.71f+6.f*wind,3.4f*lean,5.31f-4.f*lean},hang);
        }
        if(stepOff){
            float catchStep=ease(.306f,.009f,remaining);
            float turn=sinf(aloft*6.71f+.36f);
            float weight=ease(-.107f,-.007f,remaining);
            V tiltOut={1.3f+3.f*turn,11.f+4.f*turn+7*catchStep,9.f*turn-6*catchStep};
            tilt=lerp(tilt,tiltOut,weight);
            gaze=lerp(gaze,{12+5*catchStep,3*turn,4+3*catchStep},weight);
        }
        float asymmetry=lerp(run,carry,arrive);
        float brake=arrive*(1.f-carry);
        tilt.x*=asymmetry;tilt.z*=asymmetry;turn*=asymmetry;
        float dip=ease(-.21f,-.109f,time)*ease(.026f,-.109f,time)*(1-run);
        tilt.y+=5.f*brake+21.f*dip;
        gaze.x+=12.f*dip;
        gaze.x+=6.f*brake;gaze.y*=asymmetry;
        if(reach>0){
            // The belt follows the raised knee and the shoulder advances
            // on the opposite side. The head turns ahead of the ribcage.
            constexpr Key rise[]={
                {.00f,{ 1,12,  1},{ 1, -1, 1},{ 5, 1,1}},
                {.19f,{-2, 4, 11},{-3, -7, 5},{-4,-3,2}},
                {.46f,{-5, 6, 18},{-6,-12, 9},{-6,-4,1}},
                {.64f,{-4,10, 14},{-5, -9, 6},{ 2,-2,3}},
                {.89f,{ 2,16,  4},{-1, -3,-1},{12, 3,6}},
                {1.1f,{ 4,19, -9},{ 4,  6,-6},{15, 2,8}}
            };
            tilt=lerp(tilt,MotionKey::read(rise,draft,&Key::tilt),reach);
            turn=lerp(turn,MotionKey::read(rise,draft,&Key::turn),reach);
            gaze=lerp(gaze,MotionKey::read(rise,draft,&Key::gaze),reach);
        }
        return {tilt*rad,turn*rad,gaze*rad};
    }
    // Thigh elevation from the hanging leg, knee flexion, shoe pitch.
    V leg(bool push)const{
        struct Key {float t;V drive,trail,both;};
        constexpr Key curve[]={
          {-.117f,{  1, 77,-64},{ 58, 87,-24},{ 21, 39, -1}},
          {-.061f,{ 34,117,-75},{ 29, 60, -4},{ 30, 58, -6}},
          { .000f,{ 75, 99,-35},{-18, 25,-57},{ 12, 31,-41}},
          { .072f,{ 79, 80,-18},{-25, 45,-77},{ 19, 54,-52}},
          { .156f,{ 71, 67, -7},{-16, 83,-98},{ 38, 81,-53}},
          { .235f,{ 63, 65, -6},{ -2,106,-112},{ 53, 95,-45}},
          { .331f,{ 54, 54, -4},{ 19,120,-105},{ 57, 84,-29}},
          { .427f,{ 44, 41,  1},{ 36,115,-83},{ 44, 61,-13}},
          { .513f,{ 36, 33,  6},{ 43,107,-65},{ 32, 46, -6}},
          { .606f,{ 33, 35,  2},{ 48,117,-69},{ 22, 38, -3}},
          { .655f,{ 35, 48, -2},{ 55,124,-78},{ 19, 35, -2}},
          { .724f,{ 24, 66,-18},{ 63,116,-65},{ 39, 71,  0}},
          { .808f,{-12, 54,-57},{ 62, 82,-17},{ 24, 48,  0}}
        };
        V angle=MotionKey::read(curve,time,push?&Key::trail:&Key::drive);
        V both=MotionKey::read(curve,time,&Key::both);
        float stride=lerp(run,carry,ease(.35f,.061f,remaining));
        angle=lerp(both,angle,stride);
        if(hang>0){
            float open=sinf(aloft*3.86f+.257f);
            float fold=sinf(aloft*6.7f-1.39f);
            V trailing={36.f-21.f*open,92.f+13.f*open+11.f*fold,-82.f-11.f*fold};
            V leading={55.f+12.f*open-7.f*fold,57.f-19.f*open-12.f*fold,-13.f+19.f*open};
            angle=lerp(angle,push?trailing:leading,hang);
        }
        if(stepOff){
            float weight=ease(.341f,.101f,remaining);
            float load=run*(1.f-weight*.79f)*ease(-.12f,-.021f,remaining);
            float fold=ease(.012f,.211f,aloft);
            V lead={53.f-8.f*fold,76.f-32.f*fold,-24.f+16.f*fold};
            V heel={-24.f+46.f*fold,47.f+53.f*fold,-71.f-21.f*fold};
            angle=lerp(angle,push?heel:lead,load*(1.f-hang));
        }
        if(reach>0){
            struct Stroke {float t;V knee,toe;};
            constexpr Stroke lift[]={
                {.00f,{ 12, 29,-38},{ 10,32,-44}},
                {.18f,{ 39, 71,-44},{ -3,44,-68}},
                {.37f,{ 67, 92,-23},{ -9,53,-84}},
                {.61f,{ 76, 81,-12},{  7,81,-87}},
                {.85f,{ 65, 65, -4},{ 26,96,-78}},
                {1.1f,{ 43, 45,  4},{ 52,99,-54}}
            };
            angle=lerp(angle,MotionKey::read(lift,draft,push?&Stroke::toe:&Stroke::knee),reach);
        }
        return angle*rad;
    }
    // The opposite arm drives up with the knee. Open both elbows a
    // little as the wrists pass the apex, then sweep past the thighs.
    JumpArm arm(bool drive)const{
        struct Key {float t;V stroke,trail,both;};
        constexpr Key keys[]={
            {-.131f,{-48, 73,20},{ 23,110,21},{-47, 25,13}},
            {-.058f,{  3, 86,22},{-29, 74,23},{ 33, 37,18}},
            { .011f,{ 39,105,17},{-59, 57,21},{ 89, 50,19}},
            { .078f,{ 56, 92,23},{-62, 44,26},{ 99, 59,23}},
            { .175f,{ 53, 71,33},{-47, 34,35},{ 73, 42,42}},
            { .289f,{ 36, 53,48},{-24, 31,47},{ 41, 32,54}},
            { .398f,{ 18, 49,55},{-13, 48,53},{ 11, 32,55}},
            { .513f,{  5, 60,44},{-31, 59,43},{-19, 29,44}},
            { .605f,{ -6, 72,27},{-47, 61,25},{-29, 34,29}},
            { .673f,{-25, 68,22},{-28, 78,21},{  2, 48,23}},
            { .733f,{-51, 61,20},{  0, 92,19},{ 32, 61,19}},
            { .814f,{-55, 58,18},{ 27,103,19},{ 20, 43,18}}
        };
        V a=MotionKey::read(keys,time,drive?&Key::stroke:&Key::trail);
        // Drive up during the last part of the crouch. The two
        // elbows open in succession as the hands spread for balance.
        float stop=ease(.167f,-.008f,time);
        float delay=drive?.009f:-.009f;
        V stand=MotionKey::read(keys,time+.054f*stop+delay,&Key::both);
        a=lerp(stand,a,lerp(run,carry,ease(.357f,.024f,remaining)));
        float breathe=sinf(aloft*5.78f+(drive?0.f:1.87f));
        if(hang>0){
            float open=sinf(aloft*3.86f-.35f);
            float sweep=sinf(aloft*5.02f-1.456f);
            V balance={drive?7.f+32.f*open:2.f-19.f*open,39.f+14*breathe,58.f+11*sweep+6*breathe};
            a=lerp(a,balance,hang);
        }
        if(stepOff){
            // The forward hand checks the rotation into the leading
            // foot. Let the other arm trail, then open on a longer fall.
            float turn=ease(.0f,.23f,aloft);
            float swing=ease(.194f,-.042f,remaining);
            V ahead={40.f+29.f*turn-48.f*swing,105.f-8.f*turn-14.f*swing,16.f+9.f*turn+9.f*swing};
            V trail={-51.f+26.f*turn+19.f*swing,62.f-21.f*turn+11.f*swing,20.f+27.f*turn-7.f*swing};
            float follow=run*ease(-.124f,.012f,remaining)*(1.f-.79f*hang);
            a=lerp(a,drive?ahead:trail,follow);
        }
        float open=ease(.021f,.289f,time)*ease(-.13f,.113f,remaining);
        float turn=.22f-.204f*ease(24.f,51.f,a.z);
        float together=(1.f-run)*ease(-.106f,.013f,time)*ease(.258f,.074f,time);
        turn+=.243f*together;
        float roll=.115f+.807f*open+.303f*together+.19f*hang*breathe;
        if(stepOff&&drive)roll*=1.f-.66f*run*ease(.03f,.164f,aloft)*ease(-.023f,.079f,remaining);
        float trail=.074f*cosf(time*14.36f+(drive?.37f:1.47f));
        trail+=.096f*(1.f-run)*ease(-.091f,.0f,time)*ease(.347f,.118f,time);
        float fist=drive?run*ease(-.076f,.012f,time)*ease(.209f,.046f,time):0.f;
        if(stepOff&&drive)fist=std::max(fist,run*ease(.354f,.104f,aloft));
        float spread=.58f+.288f*open+.056f*breathe-.183f*together-.266f*fist;
        if(reach>0){
            struct Stroke {float t;V lead,free;};
            constexpr Stroke rise[]={
                {.00f,{ 76,59,19},{ 53,57,24}},
                {.16f,{109,46,29},{ 21,51,35}},
                {.35f,{105,37,34},{-26,41,38}},
                {.59f,{ 84,37,33},{-41,44,32}},
                {.78f,{ 55,42,36},{-22,49,43}},
                {.95f,{ 19,55,42},{ 15,59,32}},
                {1.1f,{-24,61,31},{ 49,59,27}}
            };
            a=lerp(a,MotionKey::read(rise,draft,drive?&Stroke::lead:&Stroke::free),reach);
            float present=ease(27.f,85.f,a.x);
            turn=lerp(turn,.136f+.139f*present,reach);
            trail=lerp(trail,.071f-.197f*present,reach);
            roll=lerp(roll,lerp(.872f,.293f,present),reach);
            spread=lerp(spread,.674f+.222f*present,reach);
        }
        return {a,turn,trail,roll,spread};
    }
};

}
