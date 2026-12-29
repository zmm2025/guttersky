#pragma once
namespace gs {

// A handhold stores a point and a frame, never a pointer into the streamed
// collision set. The upper arm can remain loaded across a parcel boundary.
inline bool Runner::grab(Scene scene,Input input,Events& ev,float dt){
    if(!grip.active){
        if(!input.jumpDown||input.duck||grounded||wall||scramble.active||grip.lock>0||
           speed()<4.35f)return false;
        V along=norm(reject(v,up));
        float best=1e6f;
        for(const auto &s:scene){
            if(!s.near(p,3.7f))continue;
            Grip hold;
            float score;
            if(s.kind==Kind::Bar){
                V rail=s.b.z;
                if(fabsf(dot(rail,up))>.17f||fabsf(dot(rail,along))>.65f)continue;
                float side=dot(p-s.c,rail);
                if(fabsf(side)>s.r.z-.205f)continue;
                V pivot=s.c+rail*side;
                V forward=norm(cross(up,rail));
                if(dot(forward,along)<0)forward=-forward;
                float y=dot(pivot-p,up),x=dot(pivot-p,forward);
                // Anticipate a reachable brace using the ballistic trajectory.
                // Hands may open early, but contact still needs a real grip.
                float eta=(x-.46f)/std::max(2.f,dot(v,forward));
                float above=y-eta*(dot(v,up)-12.4f*eta);
                if(eta>0&&eta<.21f&&above>1.36f&&above<2.29f&&best>10.f){
                    float aim=ease(.193f,.036f,eta);
                    if(aim>readyGrip){
                        readyGrip=aim;
                        grip={};grip.overhead=true;grip.radius=s.r.x;
                        grip.pivot=pivot;grip.along=forward;
                        // Keep the pre-grip shoulder and wrist oriented
                        // toward the expected entry side of the arc.
                        float entry=std::clamp(x,.54f,.703f);
                        float time=(x-entry)/std::max(2.f,dot(v,forward));
                        float drop=y-time*(dot(v,up)-12.4f*time)-.706f;
                        drop=std::clamp(drop,.886f,1.471f);
                        grip.angle=-atan2f(entry,drop);
                        grip.length=sqrtf(sq(entry)+sq(drop));
                        grip.pole=norm(cross(forward,up));
                    }
                }
                if(x<.105f||x>.927f||y<1.565f||y>2.137f||len2(pivot-p-up*1.435f)>.79f)continue;
                float angle=-atan2f(x,y-.706f);
                V tangent=forward*cosf(angle)+up*sinf(angle);
                float pace=std::max(dot(v,tangent),speed()*.83f);
                if(pace<3.85f)continue;
                hold.overhead=true;hold.radius=s.r.x;
                hold.pivot=pivot;hold.along=forward;
                hold.pole=norm(cross(forward,up));
                hold.length=sqrtf(sq(y-.706f)+sq(x));
                hold.angle=angle;
                float carry=std::min(pace,len(v));
                hold.rate=std::max(.693f*speed(),dot(v,tangent));
                hold.speed=carry-hold.rate;
                score=len(pivot-p-up*1.44f)-.3f;
            }else if(s.kind==Kind::Lamp&&(s.key&Overlook)&&s.r.y>1.014f&&
                     std::max(s.r.x,s.r.z)<.136f&&fabsf(dot(up,s.b.y))>.93f){
                // Reach while the post is still ahead. Use the side of the
                // run, not the head turn, to choose the weight-bearing hand.
                V away=norm(cross(along,up));
                float lateral=dot(s.c-p,away);
                float lead=dot(s.c-p,along);
                if(fabsf(lateral)<.444f||fabsf(lateral)>.831f||lead<-.056f||lead>3.44f)continue;
                float touch=std::min(.442f,sqrtf(std::max(0.f,sq(.849f)-sq(lateral))));
                float eta=(lead-touch)/std::max(1.f,speed());
                if(eta>.253f)continue;
                float t=std::max(eta,0.f);
                V shoulder=p+v*t+up*(1.489f-12.4f*t*t);
                V c=s.c+s.b.y*std::clamp(dot(shoulder-s.c,s.b.y),-s.r.y+.24f,s.r.y-.403f);
                float lift=dot(c-shoulder,up);
                if(lift<-.211f||lift>.177f)continue;
                V offset=reject(p-c,up);
                float r=len(offset);
                hold.hand=sign(lateral);
                hold.pivot=c;hold.pole=up*(-hold.hand);hold.entry=along;
                hold.radius=s.r.x;hold.length=r;hold.along=norm(offset);
                if(eta>0||r>.884f){
                    float aim=ease(.249f,.019f,eta);
                    if(aim>readyGrip&&best>10.f){
                        readyGrip=aim;grip=hold;
                    }
                    continue;
                }
                V tangent=cross(hold.pole,hold.along);
                float pace=dot(tangent,v);
                if(pace<speed()*.63f||r<.503f)continue;
                hold.speed=std::min(11.9f,speed());
                hold.rate=std::min(8.63f,pace+.19f*(speed()-pace));
                hold.vertical=std::clamp(dot(v,up),-1.86f,1.49f);
                hold.lead=atan2f(dot(cross(tangent,along),hold.pole),dot(tangent,along));
                score=r;
            }else continue;
            if(score>=best||plant>.055f||jumpAge<.064f)continue;
            V shoulder=p+up*1.421f+right()*(hold.hand*.189f);
            V to=hold.pivot-shoulder;
            auto obstruction=ray(shoulder,norm(to),len(to)-.081f,scene);
            if(obstruction&&obstruction.hit!=&s)continue;
            best=score;grip=hold;
        }
        if(best>10.f)return false;
        grip.active=true;
        ev.emit(Cue::Grip,.82f+.18f*ease(5,12,grip.rate),grip.hand*.64f);
        release();supportVelocity=zero;carrier=0;
        jumpAge=.065f;dropMeter=0;
    }
    auto& g=grip;
    g.age+=dt;
    V next{},velocity{};
    bool releaseNow=(!input.jumpDown||input.jump||input.duck)&&g.age>.025f;
    if(g.overhead){
        // Semi-implicit pendulum integration about a real crossbar.
        // A climbing catch takes the incoming speed along the bar's
        // tangent. Recover part of the lost speed as the legs kick out.
        float kick=ease(-.27f,.587f,g.angle);
        g.rate=std::max(1.1f,g.rate-dt*(24.8f*sinf(g.angle)+.68f));
        g.angle+=g.rate/g.length*dt;
        g.rate+=(ease(-.27f,.587f,g.angle)-kick)*g.speed;
        V radial=g.along*sinf(g.angle)-up*cosf(g.angle);
        next=g.pivot+radial*g.length-up*.706f;
        velocity=(g.along*cosf(g.angle)+up*sinf(g.angle))*g.rate;
        h=std::min(h,1.31f);
        releaseNow|=g.angle>=.74f||g.rate<2.7f;
    }else{
        // Load the shoulder and lose speed under tension. The first part
        // of the arc takes up the angle of approach to the post.
        g.rate=std::max(2.7f,g.rate*expf(-dt*(.37f+3.85f*ease(.153f,.012f,g.age))));
        // The hand takes the runner's weight as the shoulder loads.
        // Without support a slower entry drops below arm's reach.
        float drop=dot(g.pivot-p,up)-1.49f;
        g.vertical-=dt*(8.9f+16.7f*g.vertical-115.f*drop);
        float gaze=atan2f(dot(cross(g.entry,forward),g.pole),dot(g.entry,forward));
        if(gaze< -2.77f)gaze+=tau;
        // Holding through a corner without steering makes a quarter turn.
        // Spot an exit across the corner to trim or extend it. A side input
        // opens or closes the turn even with a fixed mouse.
        float intent=ease(.241f,.587f,gaze);
        float lead=std::clamp(input.lookX*g.hand*(.071f/dt),0.f,.287f);
        float target=lerp(.5f*pi,gaze+lead,intent)+.673f*input.sideways*g.hand;
        float cut=g.lead+std::clamp(target,.471f,2.76f);
        float step=g.rate/g.length*dt;
        g.angle+=std::min(step,std::max(0.f,cut-g.angle));
        V radial=rotate(g.along,g.pole,g.angle);
        next=g.pivot+radial*g.length+up*(dot(p-g.pivot,up)+g.vertical*dt);
        velocity=cross(g.pole,radial)*g.rate+up*g.vertical;
        releaseNow|=g.angle>=cut-.0001f||g.age>.515f;
        if(releaseNow&&!input.duck){
            float arc=std::clamp(gaze+g.lead-g.angle,-.245f,.245f)*intent;
            // Unload as the elbow opens. A short grab leaves earlier,
            // while hanging on around the post costs more of the run.
            float uncoil=ease(.041f,.212f,g.age);
            float carry=std::max(g.rate,g.speed*(.85f-.237f*g.age));
            float thrust=lerp(g.rate,carry,uncoil);
            velocity=rotate(cross(g.pole,radial),g.pole,arc)*thrust+up*g.vertical;
        }
    }
    bool blocked=!clear(next,up,h,radius,scene);
    if(!blocked){p=next;v=velocity;}
    if(blocked||releaseNow||g.age>.56f){
        g.active=false;g.lock=Grip::recovery;
        if(!blocked&&!input.duck){
            reward(Link::Swing,.74f);
            if(g.overhead){
                // Let a sideways glance trim the departure from a bar.
                // Keep all the lift earned on the pendulum.
                float off=dot(forward,norm(cross(g.along,up)));
                float steer=off*ease(.957f,.716f,dot(g.along,forward))*.282f;
                v=rotate(v,up,-steer);
            }else{
                float spring=lerp(1.8f,3.87f,ease(.34f,1.43f,g.angle));
                setVertical(std::max(spring,dot(v,up)));
            }
        }
        ev.emit(Cue::Loose,.51f+.44f*ease(4.f,11.f,g.rate),g.hand*.45f);
        plant=.069f;
        jumpAge=0;buffer=0;
    }
    return !blocked;
}
} // namespace gs
