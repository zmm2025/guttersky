#pragma once
namespace gs {

// Travel is measured in the support plane. The extra reach uphill gives
// the trailing ankle room to leave a tread before the hip climbs too far.
struct Footfall {
    V across,travel;
    float rise,span,front,stance,back,running,sprint;
    explicit Footfall(const Runner& r){
        V n=r.grounded?r.floorN:r.up;
        V heading=norm(reject(r.gait,r.up),r.forward);
        V motion=norm(reject(r.v,r.up),heading);
        // The next foot lands along the new heading before the shoulders
        // have finished turning. Aim the step where the load will be.
        float steer=ease(.162f,.842f,dot(motion,r.forward))*ease(2.f,7.f,r.speed());
        heading=norm(lerp(heading,motion,steer),heading);
        across=norm(cross(heading,r.up),r.right());
        travel=norm(heading-r.up*(dot(heading,n)/std::max(.62f,dot(r.up,n))),heading);
        span=r.strideLength();
        rise=dot(travel,r.up);
        front=(.054f-.011f*ease(7.2f,11.7f,r.speed()))*span+.339f*rise;
        stance=std::clamp((.919f-.094f*ease(7.2f,11.7f,r.speed())-fabsf(rise)*.309f)/span,.127f,.337f);
        if((r.grounded||r.leap.active)&&!r.slide&&r.skid<=0&&r.stairGrade==0){
            float slower=ease(7.86f,4.63f,r.speed())*ease(.61f,.12f,fabsf(rise));
            float leading=lerp(.287f,.229f,ease(1.94f,4.45f,r.speed()))-.114f*r.pushOff;
            front=lerp(front,leading+.287f*rise,slower);
            float time=std::clamp((.852f-.219f*fabsf(rise))/span,.145f,.467f);
            stance=lerp(stance,time,slower);
        }
        running=ease(2.28f,4.12f,r.speed())*ease(.482f,.095f,fabsf(rise))*
                ease(.69f,.978f,dot(travel,r.torso))*(1.f-r.brakeLoad);
        float push=running*(1.f-r.compression);
        front=lerp(front,.206f+.016f*ease(6.f,10.9f,r.speed())+.29f*rise-.054f*r.pushOff,push);
        // Shorten the last part of stance at jogging speed so the toe
        // releases before the rising hip straightens the knee.
        sprint=sat((r.speed()-4.12f)/7.78f);
        float carry=.904f-.056f*sq(1.f-sprint)-.19f*fabsf(rise)-.053f*r.pushOff;
        stance=lerp(stance,std::clamp(carry/span,.127f,.382f),push);
        if(r.brakeLoad>0){
            float weight=r.brakeLoad;
            front=lerp(front,.106f+.206f*ease(1,7,r.speed())+.27f*rise,weight);
            float support=std::clamp((1.004f-fabsf(rise)*.28f)/span,.224f,.494f);
            stance=lerp(stance,support,weight);
        }
        float sideways=fabsf(dot(motion,cross(r.torso,r.up)));
        stance*=1-.485f*ease(.251f,.94f,sideways)*ease(1.4f,6.5f,r.speed());
        // A backpedal lands on the forefoot, behind the hip. Lift before
        // the ball passes too far ahead to take weight on a bent knee.
        back=ease(-.06f,-.81f,dot(travel,r.torso));
        front=lerp(front,.217f+.184f*ease(1.f,6.4f,r.speed())+.261f*rise,back);
        stance=lerp(stance,std::clamp((front+.222f)/span,.095f,.409f),back);
        // With the hips low the knee runs out of room above the
        // pavement much earlier. Lift the trailing heel sooner.
        float low=ease(.57f,.956f,r.compression)*ease(.35f,0.f,r.skid);
        float shortStep=std::clamp((front+.332f)/span,.081f,.331f);
        stance=lerp(stance,std::min(stance,shortStep),low);
    }
    static float heelRoll(float pressure){
        return 1.196f*sq(pressure)*(.105f+pressure*(.944f-.049f*pressure));
    }
    V position(const Runner& r,float t,float side) const{
        V wide=norm(cross(r.torso,r.up),r.right());
        float sweep=side*dot(travel,wide);
        float line=running*ease(.17f,.0f,fabsf(sweep));
        float width=.108f-.055f*line+.149f*ease(.093f,.616f,sweep);
        V step=wide*(side*width)+travel*(front-t*span);
        // Step around the loaded foot as the direction of travel turns
        // across the hips. Keep the measured contact fixed once planted.
        float lane=side*dot(step,wide);
        float bias=ease(.239f,.808f,fabsf(dot(travel,wide)));
        float offset=std::clamp(lane,.103f-.055f*line+bias*.022f,.423f);
        return r.p+step+wide*(side*(offset-lane));
    }
    static RayHit ground(Scene scene,V base,V up){
        auto hit=ray(base+up*.336f,-up,.697f,scene);
        if(!hit||dot(hit.normal,up)<.64f)return {};
        if(hit.hit->stairs()){
            // Put the ball of the shoe on wood, clear of the vertical riser.
            auto& s=*hit.hit;
            float d=dot(hit.point-s.c,s.b.z)+s.r.z;
            float step=s.r.z*2.f/s.risers();
            float middle=(std::clamp(int(d/step),0,s.risers()-1)+.5f)*step;
            hit.point+=s.b.z*(middle-d);
        }
        return hit;
    }
    // Keep a swinging heel from seeking a lower terrace through
    // the current roof. Step down within the same reach as the body.
    static RayHit tread(Scene scene,V base,V up){
        auto hit=ground(scene,base,up);
        return hit&&!hit.hit->stairs()&&dot(base-hit.point,up)>.235f?RayHit{}:hit;
    }
};

inline void Runner::leaveGround(Scene scene,V base){
    auto& t=takeoff;
    t={};
    t.base=base;
    t.approach=stepping;
    float pace=speed();
    V travel=norm(reject(v,up),forward);
    V across=norm(cross(travel,up),right());
    float phase=footPhase(kickOff);
    // A jump can be pressed between strides. In flight over the
    // pavement the incoming foot is closer than the one behind us.
    auto& old=soles[kickOff>0];
    // A starting stride can still have a loaded forefoot well past
    // the normal sprint contact. Use its physical reach on the floor.
    float behind=dot(base-old.at,travel);
    bool carry=old.fixed&&old.surface==Support::Floor&&(phase<.175f||
        (behind<.54f&&dot(travel,torso)>.812f&&compression<.093f));
    Footfall path(*this);
    float late=std::min(.153f,path.stance-.005f);
    // On a cut, a foot can already have rolled off the ground before
    // the end of its usual stance. Let the incoming foot finish the step.
    if(!old.fixed&&old.surface==Support::Floor&&old.weight>.001f)late=std::min(late,.096f);
    if(!carry&&phase>late&&stepping>.36f){
        kickOff=-kickOff;
        float ground=lerp(1.18f,1.92f,path.running*(1-compression));
        t.land=std::clamp((.5f-phase)*ground/std::max(cadence(),2.8f),.005f,.058f);
    }
    if(carry){
        t.sole=old;
        float pressure=sat(phase/path.stance);
        float roll=.812f*sq(pressure)*lerp(.47f,1.f,ease(.86f,11.8f,pace));
        t.roll=lerp(roll,Footfall::heelRoll(pressure),path.running*(1-compression));
    }
    else{
        float stride=lerp(.158f,path.front,path.running*ease(.053f,.023f,t.land));
        float ahead=lerp(.053f*kickOff,stride+t.land*pace,ease(.41f,6.f,pace));
        auto find=[&](float distance){
            // Reach for the same lane the incoming shoe was already
            // descending into. A wider mark here makes the ball skid
            // sideways on the last frame before a running jump.
            float laneWidth=.111f-.057f*path.running*ease(.056f,.018f,t.land);
            V mark=across*(kickOff*laneWidth)+travel*distance;
            V lane=norm(cross(torso,up),right())*kickOff;
            float set=laneWidth+std::max(0.f,dot(v,lane))*(t.land+.032f);
            mark+=lane*std::max(0.f,set-dot(mark,lane));
            return Footfall::ground(scene,base+mark,up);
        };
        auto hit=find(ahead);
        if(!hit)hit=find(0);
        if(!hit)return;
        V face=norm(reject(torso,up),forward);
        float aim=ease(.33f,.92f,dot(travel,face));
        t.sole.place(hit,norm(lerp(face,travel,aim),face),Support::Floor);
    }
    float reach=dot(t.sole.at-base,travel);
    float push=std::clamp((reach+.423f)/std::max(1.f,pace)-t.land,.011f,.091f);
    t.lift=std::min(.116f,t.land+push);
    // The support phase of a lateral takeoff ends at the ball of
    // the foot. Let it go as the hip passes, even on a backward cut.
    V lane=norm(cross(torso,up),right())*kickOff;
    float sweep=dot(v,lane);
    if(sweep>.4f){
        float margin=dot(t.sole.at-base,lane)-.079f;
        float lift=std::max(t.land+.011f,margin/sweep);
        t.lift=std::min(t.lift,lift);
    }
    // A vertical jump starts from both real stance points. Keep a
    // single support if the other shoe is hanging over a lip.
    if(stepping<.052f&&pace<.58f&&compression<.042f&&skid<=0&&dot(up,floorN)>.956f){
        V face=norm(reject(torso,up),forward),wide=cross(face,up);
        auto toe=[&](float side){
            Footprint foot;
            auto hit=Footfall::ground(scene,base+stanceOffset(face,wide,side),up);
            if(hit&&fabsf(dot(hit.point-base,up))<.096f)
                foot.place(hit,face+wide*(.114f*side),Support::Floor);
            return foot;
        };
        auto a=toe(kickOff),b=toe(-kickOff);
        if(a.fixed&&b.fixed){
            t.sole=a;t.other=b;
            t.roll=t.land=0;
            // On a live intake the stream takes the load as the heels
            // lift. Only the brief initial extension belongs to the floor.
            t.lift=boost>0?.046f:.21f;
        }
    }
    // Anticipate a shortened jump under a beam. There may be less
    // time in the entire hop than a full countermovement would need.
    float gravity=floating?10.8f:24.8f;
    t.launch=std::max(1.f,dot(v,up)+gravity*gs::tick);
    // Finish the release before a short jump can meet the same floor.
    t.window=std::min(t.window,2*t.launch/gravity);
    auto roof=ray(base+up*(height-.051f),up,1.793f,scene);
    if(roof&&dot(roof.normal,up)<-.81f&&skid<=.001f){
        float space=std::max(.012f,roof.t-.051f);
        float lift=2*space/(t.launch+sqrtf(std::max(0.f,sq(t.launch)-2*gravity*space)));
        t.window=std::min(t.window,lift+sqrtf(2*space/gravity));
        if(t.other.fixed)t.lift=std::clamp(.361f*t.window,.038f,t.lift);
    }
    t.push=ease(.014f,.064f,t.lift-t.land);
    if(skid>0){
        float approach=dot(v,floorN)/std::max(.603f,dot(up,floorN));
        t.pressSpeed=std::clamp(approach,1.2f,18.f);
        if(kickOff!=slideLead){
            // Carry the pitch already reached on the step out
            // of the slide. Roll from there to full extension.
            float roll=.641f*ease(.325f,.799f,slideDepth);
            t.roll=std::max(t.roll,roll);
        }
    }
    t.age=0;
    if(((skid<=.001f&&compression<.098f)||t.pressSpeed>0)&&!step.active&&step.tail<=0)
        leap={true,std::max(0.f,t.lift-gs::tick),pace,.35f,0};
}

inline void Runner::takeoffStep(float dt){
    auto& t=takeoff;
    if(!t.sole.fixed)return;
    t.age+=dt;
    float u=t.age-t.lift;
    constexpr float blend=.045f;
    float recovery=t.other.fixed?.303f:leap.active?.224f+blend:.224f;
    float room=std::max(.041f,t.window-t.lift-.036f);
    recovery=std::min(recovery,room);
    if(u>=recovery||grounded||(!leap.stepOff&&jumpAge>t.age+.012f)){t={};return;}
    if(leap.stepOff)return;
    if(t.pressSpeed>0){
        // A slide jump begins with bent knees. Let the upper body
        // leave the slope at its incoming speed, even on a short
        // final step where the toe starts behind the hip.
        float f=sat(1.f-t.age/.219f);
        t.lower=t.pressSpeed*t.age*f*f*f;
        return;
    }
    if(t.other.fixed){
        // Flex the knees before heel lift. Carry the extension velocity
        // into flight without delaying the player's control of the jump.
        float rise=dot(p-t.base,up);
        float wind=t.lift*.46f;
        float drive=ease(0,wind,t.age);
        float load=sat((t.age-wind)/(t.lift-wind));
        float power=sat(t.lift/.21f);
        float height=.076f*power,depth=.174f*power;
        float speed=2*(height+depth)/(t.lift-wind);
        if(u<=0)t.lower=std::max(0.f,rise+depth*drive-(height+depth)*sq(load));
        else if(u<=dt)t.lower=std::max(0.f,rise-height-u*speed);
        else{
            float k=sat((u-dt)/recovery),next=sat(u/recovery);
            t.lower*=smooth(1-next)/std::max(.00001f,smooth(1-k));
        }
        return;
    }
    float height=.008f+.041f*t.push;
    if(u<=0){
        float wind=t.land+(t.lift-t.land)*.319f;
        float drive=sat((t.age-wind)/(t.lift-wind));
        float down=.056f*t.push*ease(0,wind,t.age);
        t.lower=std::clamp(dot(p-t.base,up)+down-(height+down)*sq(drive),0.f,.849f);
    }else{
        // Return to the ballistic arc with a continuous release speed.
        // Even at the last instant of a sprint stance the shoe needs
        // time to accelerate off the floor. Match the end of the loaded
        // extension to the vertical velocity of the flight over 45 ms.
        float lead=std::min(blend,recovery*.34f);
        if(leap.active&&u<lead){
            float wind=(t.lift-t.land)*.681f;
            float speed=std::min(6.f,2*(height+.056f*t.push)/wind);
            float phase=u/lead;
            float g=floating?10.8f:24.8f;
            float speedUp=t.launch-t.lift*g;
            float rise=speed*u+(speedUp-speed)*u*phase*(1.f-phase/3.f)-.5f*g*u*u;
            t.lower=std::clamp(dot(p-t.base,up)-height-rise,0.f,.849f);
            return;
        }
        if(u<=dt)t.lower=std::clamp(dot(p-t.base,up)-u*dot(v,up)-height,0.f,.849f);
        if(leap.active){u-=lead;recovery-=lead;}
        float k=sat((u-dt)/recovery);
        float next=sat(u/recovery);
        t.lower*=smooth(1-next)/std::max(.00001f,smooth(1-k));
    }
}

inline void Runner::footprints(Scene scene,float dt,Events& ev,bool pushing){
    const float pace=speed();
    V direction=norm(reject(v,up),forward);
    // Normalising a blend of opposite headings can preserve the old
    // direction forever. Switch the unloaded stride at the reversal.
    if(dot(gait,direction)<-.972f&&pace>.037f)gait=direction;
    else gait=norm(reject(damp(gait,direction,18.f,dt),up),direction);
    // Let the head lead a turn. The ribcage follows the line of travel
    // until the runner is looking far enough sideways to turn the hips.
    auto signedYaw=[&](V d){return atan2f(dot(cross(forward,d),up),dot(forward,d));};
    float goal=std::clamp(signedYaw(gait),-.76f,.76f)*ease(-.64f,.12f,dot(forward,gait))*ease(1,6,pace);
    float old=len2(torso)>.9f?signedYaw(torso):0.f;
    float turn=grounded?ease(2,8,pace)*ease(-.083f,.681f,dot(direction,forward)):0;
    goal=lerp(goal,std::clamp(signedYaw(direction),-1.081f,1.081f),turn);
    float delta=std::remainder(goal-old,tau);
    // While the sole is loaded the head can look away, but the hips
    // cannot turn through the standing leg. Carry the current facing
    // through a sliding stop, even when the velocity crosses zero.
    float slideWeight=ease(.027f,.624f,skid);
    float yaw=damp(0.f,delta,15.f+turn*12.f,dt);
    if(slideWeight>0){
        float align=std::remainder(signedYaw(direction)-old,tau);
        yaw=lerp(yaw,align*ease(.62f,4.11f,pace),slideWeight);
        if(slideHold>0){
            float bearing=std::remainder(signedYaw(slideHeel.along)-old,tau);
            float hold=slideStop()*ease(.094f,.221f,skid);
            yaw=lerp(yaw,damp(0.f,bearing,24.f,dt),hold);
        }
    }
    // Pivot around the planted contacts. Looking away from a vault
    // must not pull the pelvis through the wrists or the leading calf.
    if(reach.left>0||reachArm>.05f){
        V bearing=reach.high?-reach.out():reach.dir;
        float lock=reach.left>0?1.f:ease(.053f,.393f,reachArm);
        float align=std::remainder(signedYaw(bearing)-old,tau);
        yaw=lerp(yaw,damp(0.f,align,21.f,dt),lock);
    }
    if(roll>0){
        // Look around a shoulder without dragging the loaded palm
        // or standing heel into the turn. The stride takes over as
        // the free leg swings through on the way up.
        float align=std::remainder(signedYaw(direction)-old,tau);
        yaw=damp(0.f,align,23.f,dt);
    }
    if(wall){
        V tangent=norm(reject(reject(v,up),wallN),direction);
        float align=std::remainder(signedYaw(tangent)-old,tau);
        yaw=damp(0.f,align,22.f,dt);
    }
    float rate=lerp(12.f,2.15f,takeoffLoad());
    if(skid>.041f)rate=lerp(rate,5.77f,slideWeight);
    // Keep both toes planted through the load and catch. The mouse
    // can still turn the head. In clear space let the runner change
    // facing between toe-off and the start of the landing stroke.
    const auto& jump=verticalJump;
    if(jump.phase!=StandingJump::Idle){
        float space=1.f-std::max({jump.tight,jump.side[0],jump.side[1]});
        float free=ease(.008f,.163f,jump.time)*ease(.618f,.427f,jump.time);
        float pivot=ease(1.362f,1.79f,jump.time);
        float exit=jump.phase==StandingJump::Leaving?1.f-jump.blend():0.f;
        rate*=std::max({.538f*free*space,pivot,ease(.046f,3.43f,pace),exit});
    }
    torso=rotate(forward,up,old+std::clamp(yaw,-rate*dt,rate*dt));
    // At a walk the arm can still be behind the hip when jump is
    // pressed. Shorten the backswing in sight of a low barrier. It
    // must not count as a catch or steer the player into the obstacle.
    float gather=0,leading=0;
    if(grounded&&pace>.791f&&pace<5.89f&&brakeLoad<.37f&&!wall&&!slide&&!step.active&&
       !grip.active&&!scramble.active&&reach.left<=0&&dot(direction,forward)>.879f){
        float look=1.82f+.307f*pace;
        auto rail=ray(p+up*.612f,direction,look,scene);
        if(rail&&rail.hit->form==Solid::Form::Box&&rail.hit->kind!=Kind::Gate&&
           dot(rail.normal,direction)<-.786f&&fabsf(dot(rail.normal,up))<.063f){
            V edge=norm(reject(rail.normal,up));
            float width=2*dot(abs3(rail.hit->b.local(edge)),rail.hit->r);
            float top=dot(rail.hit->c-p,up)+dot(abs3(rail.hit->b.local(up)),rail.hit->r);
            if(top<1.16f&&top>.611f&&width<.497f){
                gather=ease(look,1.347f+.128f*pace,rail.t)*ease(5.89f,4.34f,pace)*ease(.791f,1.55f,pace);
                leading=std::clamp(-dot(cross(up,edge),direction)*8.f,-1.f,1.f);
            }
        }
    }
    gatherLow=damp(gatherLow,gather,gather>gatherLow?18.f:8.2f,dt);
    gatherHand=damp(gatherHand,leading,22.f,dt);
    // A tall wall needs a higher catch than a rail or a door frame.
    float reachFor=0;
    if(pushing&&pace>3.26f&&!wall&&!slide&&!grip.active&&!scramble.active&&reach.left<=0&&
       dot(direction,forward)>.79f){
        bool brace=grounded&&held<=0&&buffer<=0;
        float ahead=brace?.407f+.19f*pace:.77f+.247f*pace;
        auto high=ray(p+up*(brace?1.407f:1.027f),direction,ahead,scene);
        // A rising runner can already see over a waist-high catch.
        // Keep the reaching arm moving while the shoulders pass it.
        if(!high&&!grounded&&jumpAge<.533f)
            high=ray(p+up*.413f,direction,ahead,scene);
        float angle=high&&brace&&high.hit->form==Solid::Form::Cylinder?-.612f:-.757f;
        if(high&&dot(high.normal,direction)<angle&&fabsf(dot(high.normal,up))<.29f&&
           high.hit->kind!=Kind::Gate&&high.hit->kind!=Kind::Rail)
            reachFor=brace?ease(.189f,.067f,(high.t-.406f)/pace):
                           ease(.248f,.086f,(high.t-.778f)/pace);
    }
    if(scramble.active||(pushing&&seekingLip()))reachFor=1;
    if(reach.left>0&&reach.high)reachFor=ease(.223f,.04f,reach.phase());
    if(step.active)reachFor=0;
    wallSoon=damp(wallSoon,reachFor,reachFor>wallSoon?32.f:18.f,dt);
    float contact=0;
    if(!grounded&&!wall&&!scramble.active&&!grip.active&&reach.left<=0){
        float drop=std::max(0.f,-dot(v,up));
        if(drop>1.f){
            float ahead=std::min(4.5f,drop*.138f+.29f);
            auto hit=ray(p+up*.097f,-up,ahead,scene);
            if(hit&&dot(up,hit.normal)>.65f)contact=ease(.136f,.016f,(hit.t-.097f)/drop);
        }
    }
    if(leap.active){
        if(grounded){
            leap.remaining=strike-.17f;
        }else{
            // Start unfolding the landing leg before the heel reaches
            // the floor probe. Look along the arc, so a gap under the
            // runner doesn't make the foot retract from a visible ledge.
            float down=-dot(v,up);
            float eta=.35f;
            if(down>0){
                float g=verticalJump.airborne?StandingJump::gravity:floating?10.8f:24.8f;
                float ahead=std::clamp(leap.remaining,.0f,.276f);
                V above=p+reject(v,up)*ahead+up*.174f;
                auto ground=ray(above,-up,down*.35f+1.73f,scene);
                if(ground&&dot(up,ground.normal)>.642f){
                    float depth=std::max(0.f,ground.t-.174f);
                    eta=2*depth/(down+sqrtf(sq(down)+2*g*depth));
                }
            }
            float guess=std::min(.35f,leap.remaining-dt);
            leap.remaining=std::clamp(eta,guess-dt*2.97f,guess+dt*2.f);
        }
    }
    landingSoon=damp(landingSoon,contact,contact>landingSoon?41.f:20.f,dt);
    // Set both hands against the post when a forward stride stops.
    // A second arm can be higher on a narrow face, as on a ladder.
    RayHit front;
    if(grounded&&pushing&&h>1.57f&&!slide&&roll<=0&&reach.left<=0){
        float ahead=.416f+std::min(.259f,std::max(0.f,dot(v,forward))*.036f);
        V chest=p+up*1.39f;
        // Sense with the same width as the runner. The centre ray
        // can pass beside a round post which is still blocking a shoulder.
        for(const auto& s:scene){
            if(s.kind==Kind::Rail||s.kind==Kind::Carrier||!s.near(chest,ahead))continue;
            auto hit=collide(chest-up*radius,up,2*radius,radius,s,ahead-radius);
            if(!hit||dot(hit.n,forward)>-.65f||fabsf(dot(hit.n,up))>.28f)continue;
            auto face=ray(chest,-hit.n,ahead+.005f,Scene(&s,1));
            if(!face||dot(face.normal,forward)>-.59f||fabsf(dot(face.normal,up))>.28f)continue;
            // Sliding past an oblique face is a brush. Planting both
            // hands there would leave them behind the running shoulders.
            if(s.form!=Solid::Form::Cylinder&&len2(reject(v,face.normal))>sq(4.8f))continue;
            V travel=reject(v,up);
            if(len2(travel)>sq(3.5f)&&
               fabsf(dot(face.point-chest,norm(cross(up,travel))))>radius+.025f)continue;
            front=face;ahead=std::max(radius,face.t);
        }
    }else if(scramble.active)
        front=ray(p+up*.29f,-scramble.out,.829f,scene);
    Footfall stridePath(*this);
    for(int i=0;i<2;i++){
        const float side=i?1.f:-1.f;
        float phase=footPhase(side);
        auto& foot=soles[i];
        auto& hand=palms[i];
        // A projected point on an infinite plane may be beyond the corner,
        // in an opening, or on the far side of a rail. Probe the actual face.
        auto brace=[&](Footprint& pad,V target,V n,V along,Support surface,bool loaded,float span){
            if(!loaded||pad.surface!=surface||dot(n,pad.normal)<.92f)pad.fixed=false;
            if(pad.fixed&&len2(pad.at-target)>sq(span)){
                pad.fixed=false;
                return;
            }
            if(!loaded||pad.fixed||pad.weight>.01f)return;
            RayHit touch;
            if(front&&surface==Support::Climb){
                touch=fitPad(front,target,.06f);
                if(!touch||len2(touch.point-target)>sq(.415f))return;
            }else touch=ray(target+n*.189f,-n,.36f,scene);
            if(touch&&dot(n,touch.normal)>.92f&&touch.hit->kind!=Kind::Rail){
                pad.place(touch,along,surface);
                pad.weight=0;
            }
        };
        bool steppingNow=(!slide&&skid<=shoeCatch()&&slideHold<.18f)||(slidingStep()&&side!=slideLead);
        // At rest the shoe is already under the hip. Pin that shoe to
        // its actual spot instead of jumping ahead for a full stride.
        bool start=grounded&&steppingNow&&roll<=0&&pace>.134f&&stepping<=.02f&&
                   pace<.714f&&phase>.205f&&phase<.267f&&stridePath.back<.12f;
        if(!grounded||phase<.17f||skid>0||step.active)foot.first=0;
        if(start&&!foot.fixed){
            V mark=p+stanceOffset(torso,cross(torso,up),side);
            auto hit=Footfall::ground(scene,mark,up);
            if(hit){
                foot.place(hit,norm(torso+cross(torso,up)*(.114f*side)),Support::Floor);
                foot.first=.696f;
            }
        }
        if(foot.first>0&&foot.fixed){
            // A slow start transfers weight through a short period
            // of double support. At speed the first toe peels earlier.
            float drive=ease(1.04f,2.92f,pace)*ease(.705f,.97f,dot(stridePath.travel,torso));
            float remaining=.639f-.183f*drive-dot(p-foot.at,stridePath.travel);
            foot.first=std::min(foot.first,phase+std::max(0.f,remaining)/stridePath.span);
        }
        // Near the end of a walkway an ordinary stride may aim just
        // beyond the edge. Bring the last plant back onto the deck
        // during swing. The other foot will then lead into the drop.
        bool late=phase>.711f;
        if(phase>.164f&&!late)shorten[i]=0;
        if(grounded&&!foot.fixed&&late&&pace>.89f&&pace<6.91f&&!carrier&&
           !step.active&&step.tail<=0&&skid<=0&&stairGrade==0&&roll<=0&&
           dot(up,floorN)>.984f&&dot(stridePath.travel,torso)>.937f){
            V predicted=stridePath.position(*this,phase-1.f,side);
            V along=stridePath.travel;
            float offset=0;
            auto under=ray(predicted+up*.174f,-up,.414f,scene);
            if(!under){
                auto rim=ray(predicted-up*.069f,-along,.263f,scene);
                if(rim&&dot(rim.normal,along)>.79f&&rim.hit->kind!=Kind::Rail){
                    V land=predicted-along*(rim.t+.155f);
                    auto top=Footfall::ground(scene,land,up);
                    if(top&&top.hit==rim.hit&&dot(up,top.normal)>.981f)
                        offset=rim.t+.155f;
                }
            }
            shorten[i]=approach(shorten[i],offset,dt*4.081f);
        }else if(!grounded&&leap.stepOff)shorten[i]=std::max(0.f,shorten[i]-dt*2.12f);
        else if(!grounded||step.active||slide||roll>0)shorten[i]=0;
        bool loaded=pace>.85f||(pace>.134f&&foot.fixed&&foot.surface==Support::Floor);
        bool landed=grounded&&steppingNow&&roll<=landingRoll.recover()&&loaded&&phase<std::max(foot.first,stridePath.stance);
        if(step.active&&side==step.side&&step.distance< -step.approach)landed=false;
        const auto& prior=previousStep;
        bool carried=step.active&&prior.active&&side!=prior.side&&
                     prior.distance<=prior.span+prior.runout&&step.distance<step.touch();
        if(carried||(step.active&&step.distance>=-step.approach-.017f)){
            const auto& beat=carried?prior:step;
            bool pushing=side==beat.side;
            float begin=pushing?-beat.approach:beat.touch();
            float stop=pushing?beat.release:beat.span+(beat.gather.fixed?.282f:beat.runout);
            bool second=pushing&&beat.gather.fixed&&beat.distance>=beat.second();
            bool held=second||(beat.distance>=begin&&beat.distance<=stop);
            if(held){
                float load=foot.fixed?foot.weight:0.f;
                foot=second?beat.gather:pushing?beat.push:beat.land;
                foot.at-=foot.along*.148f;
                foot.weight=load;
            }else foot.fixed=false;
            hand.fixed=false;
        }else if(wall){
            V upWall=norm(reject(up,wallN),up);
            V along=norm(cross(upWall,wallN))*sign(dot(cross(upWall,wallN),v));
            V body=p-up*takeoff.lower;
            V mid=body-wallN*dot(body-wallPoint,wallN);
            V speed=reject(v,wallN);
            float distance=std::max(4.f,len(speed));
            float duration=.797f/distance;
            float seconds=phase*2.f/std::max(1.f,cadence());
            V stance=mid+upWall*(side==wallSide?.448f:.241f)+speed*(.46f*duration-seconds);
            // Finish the floor stroke before asking the same leg to
            // plant on a second plane.
            bool free=!takeoff.sole.fixed||takeoff.age>takeoff.lift+.061f;
            brace(foot,stance,wallN,along+upWall*.19f,Support::Wall,free&&seconds<duration,1.12f);
            if(side==wallSide){
                WallStroke stroke(*this);
                brace(hand,stroke.reach(*this),wallN,stroke.fingers(),Support::Wall,stroke.time<stroke.span,.88f);
            }else hand.fixed=false;
        }else if(scramble.active){
            V n=scramble.out;
            V climb=norm(reject(up,n),up),across=norm(cross(up,n),right());
            V base=p-n*dot(p-scramble.contact,n);
            float elapsed=scramble.age-(side==kickOff?.161f:0.f);
            float clock=fmodf(elapsed+.322f,.322f);
            float travel=std::max(4.5f,dot(climb,v));
            // Land across the line of travel when approaching at an
            // angle. Let the knee open before releasing the toe.
            float lead=std::clamp(dot(v,across)*.039f,-.134f,.134f);
            V stance=base+across*(side*.158f+lead)+climb*(.679f-.832f*takeoff.lower);
            brace(foot,stance,n,climb,Support::Climb,clock<.462f/travel,.492f);
            float stagger=.036f*side;
            // Meet the hand in the body frame. The collision capsule can
            // be well above the runner in the first part of the jump.
            V press=base+across*(side*.289f+.48f*lead)+climb*(1.804f+stagger-.81f*takeoff.lower);
            brace(hand,press,n,climb,Support::Climb,fmodf(clock+.161f,.322f)<.462f/travel,.528f);
        }else{
            if(!landed||foot.surface!=Support::Floor||foot.carrier!=carrier||
               len2(p-foot.at)>sq(.74f))foot.fixed=false;
            // On a downhill exit the retiring shoe can be level
            // with the low hip while the ball is still behind it.
            // Let the toe roll free before the ankle has to invert.
            if(landed&&foot.fixed&&skid>0&&dot(foot.at-p,up)>.204f&&
               dot(p-foot.at,foot.along)>.514f)landed=foot.fixed=false;
            // A lower tread can leave the loaded leg out of reach
            // before the planned end of stance. Transfer the weight as
            // the ball rolls off that tread, before the pelvis is pulled
            // down a second time to keep an impossible contact.
            if(landed&&foot.fixed&&stairGrade>0&&dot(p-foot.at,up)>.136f){
                V pivot=foot.at+foot.along*.148f;
                V lowHip=p+up*.787f+cross(torso,up)*(side*.095f)-torso*.054f;
                if(dot(p-pivot,foot.along)>.187f&&len2(lowHip-pivot)>sq(1.069f))
                    landed=foot.fixed=false;
            }
            V lane=cross(torso,up)*side;
            float inside=dot(foot.at-p,lane)+std::min(0.f,.184f*dot(foot.along,lane));
            if(landed&&foot.fixed&&inside<.078f-.05f*stridePath.running){
                // Turn on the ball, then release before the planted shoe
                // passes under the opposite knee during a direction change.
                landed=foot.fixed=false;
            }
            if(landed&&!foot.fixed&&foot.weight<=.001f&&phase<.138f){
                V base=stridePath.position(*this,phase,side)-stridePath.travel*shorten[i];
                V toe=norm(lerp(torso,gait,.17f)+cross(torso,up)*(.074f*side),torso);
                if(roll>0&&side!=kickOff){
                    // The load is already on this heel. Use the
                    // roll's landing mark for the first running step.
                    toe=norm(reject(landingRoll.direction,floorN),toe);
                    base=landingRoll.mark+toe*(landingRoll.heel()+.058f)+cross(toe,floorN)*(.116f*side);
                }
                auto hit=Footfall::tread(scene,base,up);
                if(hit){
                    foot.place(hit,toe,Support::Floor);
                    if(hit.hit->kind==Kind::Channel&&pace>.53f&&strike<.12f&&skid<.31f)
                        displace(foot.at+foot.along*.091f,foot.normal,foot.along,.416f+.51f*ease(1.f,12.f,pace));
                    if(leap.active&&strike>.164f&&side!=kickOff)foot.weight=1;
                }
            }
            if(front){
                V across=norm(cross(up,front.normal),right());
                V climb=norm(reject(up,front.normal),up);
                V wish=front.point+across*(side*.231f)+climb*(side*.096f);
                if(hand.fixed&&len2(hand.at-wish)>sq(.425f))hand.fixed=false;
                brace(hand,wish,front.normal,climb,Support::Climb,true,.426f);
            }else if(reach.left>0&&hand.surface==Support::Climb)
                hand.fixed=reach.phase()<.429f;
            else hand.fixed=hand.surface==Support::Ledge&&reach.left>0;
        }
        if(foot.fixed&&(!step.active||step.side==side)&&phase<dt*.5f*cadence()&&strike<.115f&&!scramble.active&&
           (!wall||wallTime>.038f)){
            ev.emit(Cue::Step,.38f+.62f*ease(1,10,pace),wall?wallSide*.58f:side*.22f,
                    wall?Kind::Wall:groundKind,wall?wallTread:tread);
        }
        foot.weight=approach(foot.weight,foot.fixed?1.f:0.f,dt*(foot.fixed?(foot.surface==Support::Floor?53.f:foot.surface==Support::Climb?23.f:28.f):21.f));
        if(reach.crossing>0&&hand.surface==Support::Ledge&&reach.fast()){
            hand.weight=reach.contact();
            // The palm stops on the cap. From the start of the peel
            // only the fingers stay in place.
            hand.fixed=hand.weight>.94f&&reach.handTime()<.331f;
        }else hand.weight=approach(hand.weight,hand.fixed?1.f:0.f,dt*(hand.fixed?(hand.surface==Support::Climb&&grounded?12.f:30.f):20.f));
    }
}

} // namespace gs
