#pragma once
namespace gs {

// Travel is measured in the support plane. The extra reach uphill gives
// the trailing ankle room to leave a tread before the hip climbs too far.
struct Footfall {
    V across,travel;
    float rise,span,front,stance;
    explicit Footfall(const Runner& r){
        V n=r.grounded?r.floorN:r.up;
        V heading=norm(reject(r.gait,r.up),r.forward);
        across=norm(cross(heading,r.up),r.right());
        travel=norm(heading-r.up*(dot(heading,n)/std::max(.62f,dot(r.up,n))),heading);
        span=r.strideLength();
        rise=dot(travel,r.up);
        front=(.054f-.011f*ease(7.2f,11.7f,r.speed()))*span+.339f*rise;
        stance=std::clamp((.919f-.094f*ease(7.2f,11.7f,r.speed())-fabsf(rise)*.309f)/span,.127f,.337f);
        if(r.brakeLoad>0){
            float weight=r.brakeLoad;
            front=lerp(front,.106f+.206f*ease(1,7,r.speed())+.27f*rise,weight);
            float support=std::clamp((1.004f-fabsf(rise)*.28f)/span,.224f,.494f);
            stance=lerp(stance,support,weight);
        }
    }
    V position(const Runner& r,float t,float side) const{
        V wide=norm(lerp(r.right(),across,ease(.42f,1.f,dot(r.forward,travel))),r.right());
        return r.p+wide*(side*.102f)+travel*(front-t*span);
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
    bool carry=old.fixed&&old.surface==Support::Floor&&phase<.175f;
    if(!carry&&phase>std::min(.153f,Footfall(*this).stance-.005f)&&stepping>.36f){
        kickOff=-kickOff;
        t.land=std::clamp((.5f-phase)*1.18f/std::max(cadence(),2.8f),.012f,.058f);
    }
    if(carry){
        t.sole=old;
        float pressure=sat(phase/Footfall(*this).stance);
        t.roll=.812f*sq(pressure)*lerp(.47f,1.f,ease(.86f,11.8f,pace));
    }
    else{
        float ahead=lerp(.053f*kickOff,.158f+t.land*pace,ease(.41f,6.f,pace));
        auto find=[&](float distance){
            return Footfall::ground(scene,base+across*(kickOff*.111f)+travel*distance,up);
        };
        auto hit=find(ahead);
        if(!hit)hit=find(0);
        if(!hit)return;
        t.sole.place(hit,travel,Support::Floor);
    }
    float reach=dot(t.sole.at-base,travel);
    float push=std::clamp((reach+.423f)/std::max(1.f,pace)-t.land,.011f,.091f);
    t.lift=std::min(.116f,t.land+push);
    t.push=ease(.014f,.064f,push);
    if(skid>0){
        float approach=dot(v,floorN)/std::max(.603f,dot(up,floorN));
        t.pressSpeed=std::clamp(approach,1.2f,18.f);
    }
    if(slideDepth>0&&skid>0&&kickOff!=slideLead){
        float roll=.911f*ease(.248f,.949f,slideDepth);
        t.roll=std::max(t.roll,roll);
    }
    t.age=0;
}

inline void Runner::takeoffStep(float dt){
    auto& t=takeoff;
    if(!t.sole.fixed)return;
    t.age+=dt;
    float u=t.age-t.lift;
    if(u>=.224f||grounded||jumpAge>t.age+.012f){t={};return;}
    if(t.pressSpeed>0){
        // A slide jump begins with bent knees. Let the upper body
        // leave the slope at its incoming speed, even on a short
        // final step where the toe starts behind the hip.
        float f=sat(1.f-t.age/.219f);
        t.lower=t.pressSpeed*t.age*f*f*f;
        return;
    }
    float height=.009f+.044f*t.push;
    if(u<=0){
        float wind=t.land+(t.lift-t.land)*.319f;
        float drive=sat((t.age-wind)/(t.lift-wind));
        float down=.056f*t.push*ease(0,wind,t.age);
        t.lower=std::clamp(dot(p-t.base,up)+down-(height+down)*sq(drive),0.f,.849f);
    }else{
        // Return to the ballistic arc with a continuous release speed.
        if(u<=dt)t.lower=std::clamp(dot(p-t.base,up)-u*dot(v,up)-height,0.f,.849f);
        float k=sat((u-dt)/.224f);
        float next=sat(u/.224f);
        t.lower*=smooth(1-next)/std::max(.00001f,smooth(1-k));
    }
}

inline void Runner::footprints(Scene scene,float dt,Events& ev,bool pushing){
    const float pace=speed();
    V direction=norm(reject(v,up),forward);
    gait=norm(reject(damp(gait,direction,18.f,dt),up),direction);
    // Let the head lead a turn. The ribcage follows the line of travel
    // until the runner is looking far enough sideways to turn the hips.
    auto signedYaw=[&](V d){return atan2f(dot(cross(forward,d),up),dot(forward,d));};
    float goal=std::clamp(signedYaw(gait),-.76f,.76f)*ease(-.64f,.12f,dot(forward,gait))*ease(1,6,pace);
    float old=len2(torso)>.9f?signedYaw(torso):0.f;
    torso=rotate(forward,up,std::clamp(damp(old,goal,15.f,dt),-.86f,.86f));
    // Let a runner gather both arms while still a step away. A tall
    // wall needs a higher catch than a rail or a door frame.
    float reachFor=0;
    if(pushing&&pace>3.26f&&!wall&&!slide&&!grip.active&&!scramble.active&&reach.left<=0&&
       (!grounded||held>0||buffer>0)&&dot(direction,forward)>.79f){
        float ahead=.77f+.247f*pace;
        auto high=ray(p+up*1.027f,direction,ahead,scene);
        // A rising runner can already see over a waist-high catch.
        // Keep the reaching arm moving while the shoulders pass it.
        if(!high&&!grounded&&jumpAge<.533f)
            high=ray(p+up*.413f,direction,ahead,scene);
        if(high&&dot(high.normal,direction)<-.757f&&fabsf(dot(high.normal,up))<.29f&&
           high.hit->kind!=Kind::Gate&&high.hit->kind!=Kind::Rail)
            reachFor=ease(.248f,.086f,(high.t-.778f)/pace);
    }
    if(scramble.active)reachFor=1;
    if(reach.left>0&&reach.high)reachFor=ease(.223f,.04f,reach.phase());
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
        bool step=(!slide&&skid<=shoeCatch())||(slidingStep()&&side!=slideLead);
        bool landed=grounded&&step&&roll<=0&&pace>.85f&&phase<stridePath.stance;
        if(wall){
            V upWall=norm(reject(up,wallN),up);
            V along=norm(cross(upWall,wallN))*sign(dot(cross(upWall,wallN),v));
            V body=p-up*takeoff.lower;
            V mid=body-wallN*dot(body-wallPoint,wallN);
            V speed=reject(v,wallN);
            float distance=std::max(4.f,len(speed));
            float duration=.797f/distance;
            float seconds=phase*2.f/std::max(1.f,cadence());
            V stance=mid+upWall*(side==wallSide?.404f:.297f)+speed*(.46f*duration-seconds);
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
            if(landed&&!foot.fixed&&(phase<.128f||foot.weight<=.001f)&&
               (brakeLoad<.05f||phase<.138f)){
                V base=stridePath.position(*this,phase,side);
                auto hit=Footfall::ground(scene,base,up);
                if(hit){
                    V toe=norm(lerp(torso,gait,.34f)+right()*(.056f*side),forward);
                    foot.place(hit,toe,Support::Floor);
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
        if(foot.fixed&&phase<dt*.5f*cadence()&&strike<.115f&&!scramble.active&&
           (!wall||wallTime>.038f)){
            ev.emit(Cue::Step,.38f+.62f*ease(1,10,pace),wall?wallSide*.58f:side*.22f,
                    wall?Kind::Wall:groundKind,wall?wallTread:tread);
        }
        foot.weight=approach(foot.weight,foot.fixed?1.f:0.f,dt*(foot.fixed?(foot.surface==Support::Floor?53.f:foot.surface==Support::Climb?23.f:28.f):21.f));
        hand.weight=approach(hand.weight,hand.fixed?1.f:0.f,dt*(hand.fixed?30.f:20.f));
    }
}

} // namespace gs
