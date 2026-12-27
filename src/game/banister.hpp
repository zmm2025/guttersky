#pragma once
namespace gs {

// A top rail has its own centre line. The middle bar, end posts and
// upright pipes remain obstacles, including during the hop onto the seat.
inline bool Runner::rideRail(Scene scene,const Input& input,Events& ev,float dt){
    auto& rail=seat;
    if(!rail.active){
        if(!input.duck||input.jump||roll>0||wall||grip.active||scramble.active||
           rail.lock>0||carrier||speed()<3.9f||(slideTime>.39f&&slide))return false;
        V run=norm(reject(v,up));
        float best=10.f;
        Seat candidate{};
        for(auto& s:scene){
            if(s.kind!=Kind::Rail||s.key&(Under|Pylon)||!s.near(p,3.8f)||
               s.r.z<1.486f||s.r.x>.213f||s.r.y>.19f)continue;
            V d=s.b.z*sign(dot(run,s.b.z));
            float grade=-dot(d,up);
            if(grade<.093f||grade>.708f||dot(s.b.y,up)<.65f)continue;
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
            trial.active=true;
            trial.from=p;trial.top=top;trial.axis=d;trial.normal=s.b.y;
            trial.pace=std::clamp(dot(v,along)*.934f,3.78f,18.3f);
            trial.length=length;
            trial.line=std::clamp(hop?1.082f:start+.44f,.154f,length-.6f);
            float travel=dot(top+d*trial.line-p,along);
            trial.duration=std::clamp(travel/trial.pace,hop?.264f:.066f,hop?.497f:.128f);
            trial.height=hop?std::clamp(.633f-reach*.286f,.773f,1.02f):.021f;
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
        if(kick)launch(7.73f,ev,Cue::Jump);
        else{release();setVertical(-1.23f);jumpAge=0;}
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
        float drive=-19.6f*dot(rail.axis,up)-1.56f-.015f*sq(rail.pace);
        rail.pace=std::clamp(rail.pace+drive*dt,3.16f,18.32f);
        float previous=rail.line;
        rail.line=std::min(rail.length,rail.line+dt*rail.pace);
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
        if(rail.line>=rail.length-.017f)exit(false);
    }
    return true;
}
} // namespace gs
