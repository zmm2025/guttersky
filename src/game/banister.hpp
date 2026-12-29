#pragma once
namespace gs {

// A top rail has its own centre line. The middle bar, end posts and
// upright pipes remain obstacles, including during the hop onto the seat.
inline bool Runner::rideRail(Scene scene,const Input& input,Events& ev,float dt){
    auto& rail=seat;
    // A curved handrail is cut into straight sections at the supports.
    // Only join matching crowns that meet here, in the direction of travel.
    auto follow=[&](Seat& rail,float beyond){
        V end=rail.top+rail.axis*rail.length;
        for(const auto& s:scene){
            if(s.kind!=Kind::Rail||s.key!=rail.mark||!s.near(end,.16f))continue;
            V d=s.b.z*sign(dot(rail.axis,s.b.z));
            if(dot(d,rail.axis)<.916f||dot(d,up)>.094f||dot(s.b.y,rail.normal)<.925f)continue;
            V start=s.c+s.b.y*s.r.y-d*s.r.z;
            if(len2(start-end)>sq(.105f))continue;
            // Both ends run a little way inside the post. Preserve travel
            // through this lap joint, including fractional ticks.
            float line=std::max(0.f,dot(end-start,d)+beyond);
            if(2*s.r.z-line<.18f)continue;
            rail.line=line;rail.length=2*s.r.z;
            rail.previous=rail.axis;
            rail.axis=d;rail.normal=s.b.y;rail.top=start;
            return true;
        }
        return false;
    };

    if(!rail.active){
        if(!input.duck||input.jump||roll>0||wall||grip.active||scramble.active||
           rail.lock>0||carrier||speed()<3.9f||(slideTime>.39f&&slide))return false;
        V run=norm(reject(v,up));
        float best=10.f;
        Seat candidate{};
        for(auto& s:scene){
            if(s.kind!=Kind::Rail||s.key&(Under|Pylon)||!s.near(p,3.8f)||
               s.r.z<(Footbridge::fixture(s)?1.03f:1.486f)||s.r.x>.213f||s.r.y>.19f)continue;
            V d=s.b.z*sign(dot(run,s.b.z));
            float grade=-dot(d,up);
            if(grade<-.014f||grade>.708f||dot(s.b.y,up)<.65f)continue;
            V along=norm(reject(d,up));
            if(dot(along,run)<.818f)continue;
            V across=cross(along,up);
            V top=s.c-d*s.r.z+s.b.y*s.r.y;
            float offset=dot(p-top,across);
            if(fabsf(offset)>.799f)continue;
            float start=dot(p-top,along)/dot(d,along);
            float reach=dot(p-top-d*std::max(start,0.f),up);
            float length=2*s.r.z;
            // Either vault into a sitting position from the landing, or
            // catch the rail while dropping onto it lengthwise.
            bool hop=grounded&&start<-.334f&&start> -std::clamp(speed()*.286f,1.6f,3.15f)&&
                     reach> -1.242f&&reach<-.369f;
            bool down=start>-.151f&&start<length-1.508f&&fabsf(offset)<.339f&&
                      reach>-.094f&&reach<.227f&&(grounded||dot(v,s.b.y)<.7f)&&dot(v,up)>-13.6f;
            if(!hop&&!down)continue;
            float score=fabsf(offset)+.094f*fabsf(start);
            if(score>=best)continue;
            Seat trial{};
            trial.active=true;trial.mark=s.key;
            trial.from=p;trial.top=top;trial.axis=d;trial.normal=s.b.y;
            trial.previous=trial.tangent=d;
            trial.incline=grade;
            trial.pace=std::clamp(dot(v,along)*.934f,3.78f,18.3f);
            trial.length=length;
            if(grade<.093f){
                // The landing is level by design. Allow mounting there
                // when the same rail starts descending at the next post.
                Seat next=trial;
                if(!Footbridge::fixture(s)||!follow(next,0)||dot(next.axis,up)>-.103f)continue;
            }
            trial.line=std::clamp(hop?1.082f:start+.44f,.154f,length-.6f);
            float travel=dot(top+d*trial.line-p,along);
            trial.duration=std::clamp(travel/trial.pace,hop?.264f:.066f,hop?.497f:.128f);
            trial.height=hop?std::clamp(.633f-reach*.286f,.773f,1.02f):.021f;
            if(trial.stair()&&hop&&grade<.18f){
                float approach=trial.pace;
                trial.pace=std::min(approach,6.14f);
                trial.duration=std::clamp(2*travel/(approach+trial.pace),.329f,.549f);
                trial.brake=std::clamp(1.f-trial.pace*trial.duration/travel,0.f,.482f);
                // A late mount has to tuck the feet sooner over the end post.
                trial.height=.614f+.268f*ease(1.734f,.883f,-start);
            }
            // Check the actual arc above the post before committing to it.
            bool blocked=false;
            int steps=std::max(5,int(ceilf(trial.duration/dt)));
            for(int i=1;i<=steps;++i){
                float u=std::min(1.f,i*dt/trial.duration);
                if(!clear(trial.arc(u,up),up,lerp(h,crouched,ease(0.f,.69f,u)),radius,scene)){
                    blocked=true;break;
                }
            }
            if(blocked)continue;
            candidate=trial;best=score;
        }
        if(!candidate.active)return false;
        rail=candidate;
        rail.tall=h;
        release();slideTime=0;slideLock=.32f;
        supportVelocity=zero;stairGrade=0;stairStep=riser=zero;
        if(rail.duration>.2f)ev.emit(Cue::Plant,.61f,0,Kind::Rail,Tread::Metal);
    }
    bool boarding=rail.age<rail.duration;
    rail.age+=dt;
    float t=std::min(1.f,rail.age/rail.duration);
    V along=norm(reject(rail.axis,up),forward);
    auto exit=[&](bool kick){
        rail.active=false;rail.lock=.371f;
        V out=along;
        if(kick){
            V aim=norm(forward+right()*(.628f*input.sideways),forward);
            float yaw=atan2f(dot(cross(along,aim),up),dot(along,aim));
            out=rotate(along,up,std::clamp(yaw,-.863f,.863f));
        }
        v=out*rail.pace;
        plant=.069f;slideLock=.37f;
        if(kick){
            // A flat-out dismount under a sloping canopy needs less rise.
            // Sample the head's flight along the aimed exit before takeoff.
            float power=7.73f;
            for(float t:{.072f,.14f,.21f,.28f,.35f,.42f}){
                V q=p+v*t;
                for(float across:{-.22f,0.f,.22f}){
                    auto lid=ray(q+up*.71f+cross(up,out)*across,up,2.84f,scene);
                    if(!lid||dot(lid.normal,up)>-.38f)continue;
                    float room=.71f+lid.t-height-.132f;
                    power=std::min(power,room/t+11.7f*t);
                }
            }
            launch(std::max(power,1.69f),ev,Cue::Jump);
        }else{
            release();
            if(rail.stair())v=rotate(rail.heading(),up,rail.steer)*rail.pace;
            else setVertical(-1.23f);
            jumpAge=0;
        }
        if(slideTime>.24f)reward(Link::Slide,.96f);
        slideTime=0;
    };
    if(!boarding&&(!input.duck||input.jump||buffer>0)){
        bool kick=input.jump||buffer>0;
        exit(kick);
        if(kick)move(scene,dt,false);
        return true;
    }
    if(!boarding){
        float drag=rail.stair()?.047f:.015f;
        float drive=-19.6f*dot(rail.axis,up)-1.56f-drag*sq(rail.pace);
        rail.pace=std::clamp(rail.pace+drive*dt,3.16f,18.32f);
        float previous=rail.line;
        rail.line+=dt*rail.pace;
        // The hollow note goes through the metal at each real support.
        for(const auto& s:scene){
            if(s.kind!=Kind::Rail||!(s.key&Pylon)||!s.near(p,1.32f))continue;
            V base=s.c+s.b.y*s.r.y-rail.top;
            float where=dot(base,rail.axis);
            if(where>previous&&where<=rail.line&&len2(reject(base,rail.axis))<sq(.179f)){
                ev.emit(Cue::Stamp,.354f+.346f*ease(5.f,18.f,rail.pace),-.12f,Kind::Rail,Tread::Metal);
                break;
            }
        }
    }
    bool jointed=(rail.mark&Footbridge::spanTag)==Footbridge::spanTag;
    if(jointed){
        Seat next=rail;
        float counter=0;
        if(follow(next,0)){
            float turn=dot(cross(rail.axis,up),next.axis);
            counter=std::clamp(turn*sq(rail.pace)/std::max(1.f,rail.length)*.093f,-1.f,1.f);
        }
        rail.bank=damp(rail.bank,counter,6.f,dt);
    }
    bool last=false;
    if(!boarding&&rail.line>=rail.length){
        last=!jointed||!follow(rail,rail.line-rail.length);
        if(last)rail.line=rail.length;
    }
    if(rail.stair()){
        V old=norm(reject(rail.tangent,up),forward);
        float span=std::min(.529f,.5f*rail.length);
        rail.tangent=norm(lerp(rail.previous,rail.axis,ease(-span,span,rail.line)));
        float left=rail.length-rail.line;
        // Load the outside foot for a turn at the bottom. The player
        // can look freely without redirecting the exit unless pushing.
        float load=0.f,turn=0.f;
        if(left<3.19f){
            Seat more=rail;
            if(last||!follow(more,0)){
                load=ease(3.19f,.23f,left);
                V aim=forward*input.advance+right()*input.sideways;
                if(len2(aim)>.128f&&dot(aim,rail.tangent)>-.33f)
                    turn=std::clamp(atan2f(dot(cross(rail.tangent,aim),up),dot(rail.tangent,aim)),-.623f,.623f);
            }
        }
        rail.release=load;
        rail.steer=damp(rail.steer,turn*load,21.f,dt);
        if(left<span&&!last){
            Seat next=rail;
            if(follow(next,0))rail.tangent=norm(lerp(rail.axis,next.axis,ease(span,-span,left)));
        }
        // Carry the player's own look angle round the corner.
        V dir=norm(reject(rail.tangent,up),forward);
        forward=rotate(forward,up,atan2f(dot(cross(old,dir),up),dot(old,dir)));
    }
    // Let the ribs and free limbs absorb changes in pitch. The stride
    // and the point carrying the weight still follow the actual bars.
    float grade=-dot(rail.heading(),up);
    rail.incline=damp(rail.incline,grade,8.51f,dt);
    rail.load=damp(rail.load,std::clamp((rail.incline-grade)*3.8f,-1.f,1.f),17.f,dt);
    // A short landing gives two impulses in quick succession. The
    // forearm lifts to steady the body, then trails the second pitch
    // instead of driving straight down into the raised thigh.
    float reach=std::max(rail.load,-.49f*rail.load);
    rail.balance=damp(rail.balance,reach,reach>rail.balance?12.4f:4.64f,dt);
    V next=rail.arc(t,up);
    h=lerp(rail.tall,crouched,ease(0,.69f,t));
    if(!clear(next,up,h,radius,scene)){
        exit(false);v=limit(v,4.f);return true;
    }
    v=t<1.f?(next-p)/dt:rail.axis*rail.pace;
    p=next;
    if(t>=1.f){
        groundKind=Kind::Rail;tread=Tread::Metal;floorN=rail.normal;
        grounded=true;slide=true;airTime=0;plant=0;
        if(boarding){
            slideTime=0;recoilV=-1.38f;
            ev.emit(Cue::Land,.41f,0,groundKind,tread);
            ev.emit(Cue::Skid,.75f,0,groundKind,tread);
        }
        slideTime+=dt;
        if(last)exit(false);
    }
    return true;
}
} // namespace gs
