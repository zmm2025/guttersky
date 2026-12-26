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
                        grip.angle=-atan2f(std::clamp(x,.54f,.726f),std::max(.9f,above-.706f));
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
                hold.angle=angle;hold.rate=std::min(pace,len(v));
                score=len(pivot-p-up*1.44f)-.3f;
            }else if(s.kind==Kind::Lamp&&s.r.y>1.014f&&fabsf(dot(up,s.b.y))>.93f){
                // A glancing approach lets one arm redirect the run around a
                // post. A frontal collision still behaves like a collision.
                V c=s.c+s.b.y*std::clamp(dot(p+up*1.512f-s.c,s.b.y),-s.r.y+.13f,s.r.y-.38f);
                V offset=reject(p-c,up);
                float r=len(offset),lead=-dot(offset,along),d=dot(c-p,up);
                if(r<.51f||r>.883f||lead<-.046f||lead>.58f||d<1.16f||d>1.89f)continue;
                V outward=offset/r;
                V axis=up*sign(dot(cross(outward,along),up));
                V tangent=cross(axis,outward);
                float pace=dot(tangent,v);
                if(pace<speed()*.67f)continue;
                hold.pivot=c;hold.along=outward;hold.pole=axis;hold.length=r;
                hold.rate=pace;hold.vertical=std::clamp(dot(v,up),-2.5f,2.f);
                hold.hand=sign(dot(c-p,right()));hold.radius=std::max(s.r.x,s.r.z);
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
        g.rate=std::max(1.1f,g.rate-dt*(24.8f*sinf(g.angle)+.68f));
        g.angle+=g.rate/g.length*dt;
        V radial=g.along*sinf(g.angle)-up*cosf(g.angle);
        next=g.pivot+radial*g.length-up*.706f;
        velocity=(g.along*cosf(g.angle)+up*sinf(g.angle))*g.rate;
        h=std::min(h,1.31f);
        releaseNow|=g.angle>=.74f||g.rate<2.7f;
    }else{
        g.rate=std::max(1.5f,g.rate-1.76f*dt);
        g.angle+=g.rate/g.length*dt;
        g.vertical-=dt*8.6f;
        V radial=rotate(g.along,g.pole,g.angle);
        next=g.pivot+radial*g.length+up*(dot(p-g.pivot,up)+g.vertical*dt);
        velocity=cross(g.pole,radial)*g.rate+up*g.vertical;
        releaseNow|=g.angle>=1.52f+.54f*input.sideways*g.hand||g.age>.276f;
    }
    bool blocked=!clear(next,up,h,radius,scene);
    if(!blocked){p=next;v=velocity;}
    if(blocked||releaseNow||g.age>.56f){
        g.active=false;g.lock=.39f;
        if(!blocked&&!input.duck){
            reward(Link::Swing,.74f);
            if(!g.overhead)setVertical(std::max(2.68f,dot(v,up)));
        }
        ev.emit(Cue::Loose,.51f+.44f*ease(4.f,11.f,g.rate),g.hand*.45f);
        plant=.069f;
        jumpAge=0;buffer=0;
    }
    return !blocked;
}
} // namespace gs
