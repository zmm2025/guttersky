#pragma once
namespace gs {

inline bool Runner::planStep(Scene scene,V travel,bool jump){
    float pace=speed();
    if(pace<2.88f||!grounded||carrier||stairGrade!=0||slide||skid>.014f||roll>0||
       boost>0||h<1.67f||wall||dot(floorN,up)<.981f||dot(travel,forward)<.835f||
       dot(norm(reject(v,up),forward),travel)<.992f)return false;
    V across=norm(cross(travel,up),right());
    // Find the face ahead first. A high obstacle or a narrow handrail
    // still belongs to the vault/catch solver.
    float wind=std::clamp(.289f*pace,.829f,1.567f);
    float lead=std::clamp(.397f*pace-.236f,1.151f,1.567f)+.121f*std::max(0.f,pace-4.54f);
    auto face=ray(p+up*.301f,travel,lead+wind,scene);
    bool gap=!face;
    float lift=0,front=0;
    auto safe=[&](const RayHit& h){
        return h&&!h.hit->stairs()&&h.hit->kind!=Kind::Rail&&h.hit->kind!=Kind::Carrier&&
               h.hit->kind!=Kind::Gate&&dot(h.normal,up)>.978f;
    };
    auto floor=[&](V at){
        return ray(at+up*.196f,-up,.421f,scene);
    };
    if(gap){
        // Only spend a jump on a close, visible second support. Keep
        // the full jump across open space and on a late approach.
        if(!jump||pace>8.9f)return false;
        auto under=floor(p);
        if(!safe(under)||safe(floor(p+travel*(wind+.068f))))return false;
        auto edge=ray(p+travel*(wind+.075f)-up*.085f,-travel,wind+.132f,Scene(under.hit,1));
        if(!edge||dot(edge.normal,travel)<.772f)return false;
        lift=dot(edge.point-p,travel)-RunningStep::toeInset;
        V out=p+travel*(lift+.12f)-up*.153f;
        auto next=ray(out,travel,std::min(3.13f,pace*.597f+.171f),scene,under.hit);
        if(!next||dot(next.normal,travel)>-.81f||next.t<.68f)return false;
        front=dot(next.point-p,travel);
    }else{
        // A fresh jump on approach to a low obstacle is a jump.
        if(jump||dot(face.normal,travel)>-.81f||face.hit->kind==Kind::Rail||
           face.hit->kind==Kind::Carrier||face.hit->kind==Kind::Gate)return false;
        front=face.t;
        lift=front-lead;
    }
    if(lift<.078f||lift>wind+.001f)return false;
    V rim=p+travel*front;
    auto high=ray(rim+travel*.188f+up*.824f,-up,1.083f,scene);
    if(!safe(high))return false;
    float level=dot(high.point-p,up);
    if(gap?fabsf(level)>.144f:(level<.306f||level>.642f))return false;
    V lip=high.point-travel*.188f;
    // Require room to load the sole and put the opposite foot down.
    // Do not turn a parapet above a drop into an automatic move.
    float depth=gap?.553f:std::clamp(.155f*pace,.815f,1.48f);
    if(!safe(floor(lip+travel*depth)))return false;
    if(!jump){
        auto far=ray(lip+travel*(.31f*pace+.648f)+up*.25f,-up,level+.972f,scene);
        if(!safe(far))return false;
    }
    RunningStep s;
    s.travel=travel;s.axis=up;
    if(gap)s.rim=front-lift;
    s.approach=std::clamp(.34f+pace*.018f,.404f,.498f);
    s.reach=gap?.526f:.438f;
    s.release=gap?.406f:.309f;
    s.runout=.468f;
    float advance=std::max(0.f,lift-s.approach);
    float phase=footPhase(1)+.5f*advance*cadence()/pace;
    s.side=cosf(tau*phase)>0?1.f:-1.f;
    auto launch=floor(p+travel*lift+across*(s.side*.103f));
    // Less time to bring the other leg through on a short landing.
    // Aim the ball of the foot just inside the edge and start absorbing
    // the load sooner. Leave space for the second foot.
    bool shortDeck=gap&&!safe(floor(lip+travel*1.064f));
    float span=front-lift+.177f;
    if(shortDeck){
        float time=(span-.859f)/pace;
        s.quick=ease(2.2f,2.71f,span)*ease(.451f,.392f,time)*ease(.24f,.381f,time);
    }
    // Don't force a sprinter to squeeze a whole recovery into the
    // breadth of a drain. Put the shoe farther onto the path as long
    // as the pavement continues under the lengthened step.
    float inset=gap?.177f-.094f*s.quick:.173f;
    if(gap&&!shortDeck){
        float extra=std::max(0.f,1.013f+.135f*pace-span);
        if(extra>0){
            auto levelAt=[&](float at){
                auto hit=floor(lip+travel*at);
                return safe(hit)&&fabsf(dot(hit.point-lip,up))<.048f;
            };
            if(levelAt(inset+extra)&&levelAt(inset+extra+.39f))inset+=extra;
        }
    }
    auto target=floor(lip+travel*inset-across*(s.side*.103f));
    if(!safe(launch)||!safe(target))return false;
    for(float side:{-1.f,1.f}){
        if(!safe(floor(target.point+across*(side*.077f)))||
           !safe(floor(launch.point+across*(side*.072f))))return false;
    }
    s.push.place(launch,travel,Support::Floor);
    s.land.place(target,travel,Support::Floor);
    s.origin=launch.point-across*(s.side*.103f);
    s.distance=s.start=-lift;
    s.span=dot(target.point-launch.point,travel);
    s.rise=dot(target.point-launch.point,up);
    s.surface=footing(*target.hit);s.material=target.hit->kind;
    if(s.span<=s.release+s.reach+.17f)return false;
    // Estimate the unsupported part of the step. Most of the first
    // short gap is covered by leg extension, not a vertical impulse.
    float far=ease(2.05f,2.77f,s.span);
    s.reach+=.098f*s.quick-.059f*far;
    s.release+=.066f*s.quick-.014f*far;
    float flight=(s.touch()-s.release)/pace;
    // With room to run on, drive the opposite knee and land on that
    // foot. Shorter gaps blend continuously back to a running step.
    if(gap&&!shortDeck)
        s.through=ease(.232f,.419f,flight)*ease(1.74f,2.38f,s.span);
    // Peel off while the heel can still rise. Staying on the toe
    // beyond this point would pull the hips back down at release.
    s.release-=.079f*s.through;
    s.reach-=.046f*s.through;
    flight=(s.touch()-s.release)/pace;
    s.arc=std::clamp((1.184f+.38f*s.through)*sq(flight)+.002f,.022f,gap?.412f:.076f);
    for(float test=-.335f;test<s.span+.09f;test+=.144f){
        V body=s.origin+travel*test+up*(s.elevation(test)+.033f);
        if(!clear(body,up,h,radius,scene))return false;
    }
    // Gather both feet on a short landing. Leave the trailing leg
    // free to run through when there is room for a full stride.
    if(shortDeck&&s.arc>.112f){
        V ahead=target.point+travel*(.351f+.094f*s.quick)+across*(s.side*.223f);
        auto ball=floor(ahead);
        if(safe(ball)&&fabsf(dot(ball.point-target.point,up))<.052f&&
           safe(floor(ahead+travel*.087f))&&safe(floor(ahead-travel*.221f)))
            s.gather.place(ball,travel,Support::Floor);
    }
    s.active=true;
    previousStep.active=false;
    if((step.active||step.tail>0)&&step.distance>=step.touch()&&step.age>0&&
       len2(step.origin+step.travel*step.distance+up*step.rise-p)<sq(.095f)&&
       dot(step.travel,s.travel)>.95f){
        previousStep=step;
        previousStep.active=true;
    }
    step=s;
    buffer=0;
    return true;
}

inline bool Runner::runStep(Scene scene,Input input,V wish,float dt,Events& ev){
    auto& s=step;
    V heading=norm(wish,forward);
    if(!s.active){
        if(input.advance<.156f||input.duck||input.walk||input.use||!planStep(scene,heading,buffer>0))return false;
    }
    float before=s.distance;
    bool planted=before<=s.release||before>=s.touch();
    if((planted&&(input.walk||input.advance<.083f||buffer>0))||
       input.duck||input.use||dot(heading,s.travel)<.993f||before>s.span+s.runout)
        return false;
    // Recheck the planned footholds. Geometry can go away during
    // flight, and a train passing through the gap is a new collision.
    auto present=[&](const Footprint& anchor){
        auto hit=ray(anchor.at+up*.044f,-up,.081f,scene);
        return hit&&fabsf(hit.t-.044f)<.013f&&dot(hit.normal,anchor.normal)>.988f&&
               hit.hit->kind!=Kind::Carrier;
    };
    if((before<=s.release&&!present(s.push))||!present(s.land)||
       (s.gather.fixed&&!present(s.gather)))return false;
    float pace=len(reject(v,up)),requested=len(wish)*11.9f;
    bool inAir=before>s.release&&before<s.touch();
    if(!inAir)pace=approach(pace,requested,dt*(pace<requested?acceleration(pace):1.24f));
    else pace=approach(pace,requested,dt*(pace<requested?2.65f:0));
    float at=before+dt*pace;
    V next=s.origin+s.travel*at+up*(s.elevation(at)+.0007f);
    auto base=ray(next+up*.085f,-up,.162f,scene);
    if(base&&dot(base.normal,up)>.977f&&base.t<.085f)next=base.point+up*.0007f;
    // Validate again on every tick. Moving obstacles can block a step
    // that was clear when the runner put the first shoe down.
    if(!clear(next,up,h,radius,scene))return false;
    if(previousStep.active){
        previousStep.distance=dot(next-previousStep.origin,previousStep.travel);
        previousStep.age+=dt;
        if(at>=std::max(-s.approach,s.start+.228f))previousStep.active=false;
    }
    s.distance=at;
    s.age+=dt;
    if(before<-.018f&&at>=-.018f){
        ev.emit(s.rise>.22f||s.arc>.078f?Cue::Jump:Cue::Stride,.62f,0,groundKind,tread);
    }
    if(before<s.touch()&&at>=s.touch()){
        impact=std::clamp(.143f+s.arc*.565f,.14f,.4f);
        recoilV=-impact*2.57f;
        ev.emit(Cue::Land,.369f+impact*.52f,0,s.material,s.surface);
    }
    if(s.gather.fixed&&before<s.second()&&at>=s.second())
        ev.emit(Cue::Step,.43f,s.side*.21f,s.material,s.surface);
    v=s.travel*pace+up*(dot(next-p,up)/dt);
    p=next;
    grounded=at<=s.release||at>=s.touch();
    if(grounded){
        airTime=hang=dropMeter=0;coyote=.108f;
        if(at>=s.touch()){
            floorN=s.land.normal;groundKind=s.material;tread=s.surface;
        }
    }else{
        airTime+=dt;coyote=0;
    }
    plant=0;
    return true;
}

} // namespace gs
