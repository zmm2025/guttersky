#pragma once
#include "locomotion.hpp"

namespace gs {

// Seconds from the last toe leaving the floor. The recovery of the
// push leg and the opening of the lead leg have different timing. A
// ground prediction can interrupt either, including on a higher roof.
struct JumpMotion {
    float time=0,weight=0,run=0,carry=0,arrive=0,remaining=0,hang=0,aloft=0;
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
        float reach=ease(.309f,.026f,remaining);
        time=lerp(time,std::min(time,.382f),delay);
        time=lerp(time,.643f-remaining,reach);
        hang=ease(.234f,.482f,flight)*delay*ease(.045f,.29f,remaining);
        float transfer=std::max({r.reachArm,r.ascent,r.skid,r.compression,r.swing,
                                 r.wallSoon,fabsf(r.lean),r.seated});
        float gather=r.leap.release>.123f?.047f:.092f;
        weight=ease(.0f,gather,air.age)*ease(-.137f,-.006f,remaining)*
               ease(.491f,.022f,transfer);
        run=ease(.49f,4.16f,r.leap.pace);
        carry=ease(.372f,3.64f,r.speed())*(1.f-.72f*r.leap.brake*ease(6.78f,2.31f,r.speed()));
        arrive=ease(.226f,.046f,remaining);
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
        float asymmetry=lerp(run,carry,arrive);
        float brake=arrive*(1.f-carry);
        tilt.x*=asymmetry;tilt.z*=asymmetry;turn*=asymmetry;
        float dip=ease(-.21f,-.109f,time)*ease(.026f,-.109f,time)*(1-run);
        tilt.y+=5.f*brake+21.f*dip;
        gaze.x+=12.f*dip;
        gaze.x+=6.f*brake;gaze.y*=asymmetry;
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
        return angle*rad;
    }
    // The opposite arm drives up with the knee. Open both elbows a
    // little as the wrists pass the apex, then sweep past the thighs.
    ArmStroke arm(V f,V up,float side,bool drive)const{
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
        float open=ease(.021f,.289f,time)*ease(-.13f,.113f,remaining);
        float turn=.22f-.204f*ease(24.f,51.f,a.z);
        float together=(1.f-run)*ease(-.106f,.013f,time)*ease(.258f,.074f,time);
        turn+=.243f*together;
        float roll=.115f+.807f*open+.303f*together+.19f*hang*breathe;
        float trail=.074f*cosf(time*14.36f+(drive?.37f:1.47f));
        trail+=.096f*(1.f-run)*ease(-.091f,.0f,time)*ease(.347f,.118f,time);
        float fist=drive?run*ease(-.076f,.012f,time)*ease(.209f,.046f,time):0.f;
        return {f,up,side,a,turn,trail,roll,.58f+.288f*open+.056f*breathe-.183f*together-.266f*fist};
    }
};

}
