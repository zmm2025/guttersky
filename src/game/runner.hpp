#pragma once
#include "city.hpp"

namespace gs {
constexpr float tick=1.f/120.f;
constexpr float height=1.8f, crouched=.96f, radius=.31f;
struct Input {
    float sideways=0,advance=0,lookX=0,lookY=0;
    bool jump=false,jumpDown=false,duck=false,walk=false,use=false;
};
enum class Cue:u8 { Step,Jump,Land,Skid,Vault,Kick,Wall,Boost,Reset,Check,Finish,Select,Flip,Plant,Stride,Pass,Drift,Servo,Couple,Vent };
struct SoundEvent {Cue type;float amount,pan;Kind surface;};
struct Events {
    std::vector<SoundEvent> sounds;
    void emit(Cue type,float amount=1.f,float pan=0,Kind surface=Kind::Concrete){
        if(sounds.size()<32)sounds.push_back({type,amount,pan,surface});
    }
};
enum class Action { Idle,Run,Walk,Jump,Fall,Slide,Duck,Wall,Vault,Mantle,Roll,Updraft,Float };
inline const char* label(Action a){
    constexpr const char* names[]={"Still","Run","Walk","Jump","Freefall","Slide","Duck","Wall run","Vault","Climb","Roll","Updraft","Low gravity"};
    return names[int(a)];
}
struct Reach {
    float left=0, duration=1, rise=0, carry=0;
    V from{},to{},hand{},dir{};
    bool high=false;
    u32 carrier=0;
    float lead=-1;
    bool planted=false;
    float phase()const{return sat(1.f-left/duration);}
};
struct Gravity {
    Basis frame{};
    u64 id=0;
    bool live=false;
    float mix=0;
};
struct Footprint {
    V at{},normal=Y;
    u32 carrier=0;
    float weight=0;
    bool fixed=false;
};
struct Runner {
    Gravity gravity;
    std::array<Footprint,2> soles{};
    V gait=-Z;
    float footPhase(float side)const{return fmodf(stride+(side>0?0.f:pi),tau)/tau;}
    float plantReach()const{return .209f+.165f*ease(1.4f,10.6f,speed());}
    u32 carrier=0;
    V supportVelocity{};
    V p{0,.01f,3},v{},up=Y,forward=-Z,floorN=Y,wallN{},wallPoint{},lastWall{};
    float pitch=-.064f,h=height;
    bool grounded=true,wall=false,slide=false,floating=false;
    Action action=Action::Idle;
    Kind groundKind=Kind::Floor;
    float coyote=.1f,buffer=0,airTime=0,hang=0,wallTime=0,wallLock=0,wallGrace=0;
    float slideLock=0,slideTime=0,roll=0,boost=0,plant=0,landing=0,runTime=0;
    float stride=0,stepMeter=0,eye=1.625f,bob=0,lean=0,airPose=0,reachArm=0,compression=0;
    float recoil=0,recoilV=0,turnLean=0,strike=0,twist=0,fovSpeed=0,dropMeter=0;
    float wallSide=0,jumpAge=8,clearance=height;
    float drive=0,focus=0,underFor=0,vaultPose=0;
    bool passedGate=false;
    int chain=0;
    enum class Link {None,Edge,Slide,Vault,Roll,Kick};
    Link link=Link::None;
    void reward(Link move,float gain){
        if(speed()<5.5f||focus>.84f)return;
        chain=focus>.01f?chain+1:1;
        link=move;
        focus=1.f;
        drive=std::min(2.12f,drive+gain*(1.f+.034f*std::min(5,chain-1)));
    }
    float best=0;
    double path=0;
    Reach reach;
    V right() const{return norm(cross(forward,up),X);}
    V facing() const{return forward*cosf(pitch)+up*sinf(pitch);}
    float speed() const{return len(reject(v,grounded?floorN:up));}
    bool moving()const{return len2(v)>1.f;}
    void look(float yaw,float tilt){
        forward=norm(reject(rotate(forward,up,-yaw),up),-Z);
        pitch=std::clamp(pitch-tilt,-1.555f,1.485f);
        turnLean=std::clamp(turnLean+yaw,-.35f,.35f);
    }
    void shift(V d){
        for(auto &foot:soles)foot.at-=d;
        p-=d;reach.from-=d;reach.to-=d;reach.hand-=d;wallPoint-=d;
    }
    void setVertical(float vertical){v=reject(v,up)+up*vertical;}
    void release(){grounded=false;coyote=0;buffer=0;slide=false;wall=false;wallGrace=0;}
    void launch(float power,Events &ev,Cue type){
        release();setVertical(power);jumpAge=0;
        plant=.11f;recoilV=std::max(-1.25f,recoilV-.56f);
        ev.emit(type,1,0,groundKind);
    }
    bool startReach(V dir,Scene scene,bool request,Events &ev){
        if(plant>.07f||boost>0||wall||reach.left>0||dot(dir,forward)<.4f)return false;
        if(!request&&speed()<4.25f)return false;
        float scan=std::clamp(speed()*(request?.25f:.132f)+.22f,.84f,request?3.65f:1.9f);
        RayHit face=ray(p+up*.46f,dir,scan,scene);
        if(!face)face=ray(p+up*1.2f,dir,scan,scene);
        if(!face || fabsf(dot(face.normal,up))>.28f || dot(face.normal,dir)>-.48f)return false;
        if(face.hit->kind==Kind::Gate)return false;
        float maxRise=(request?2.45f:1.31f);
        V nose=p+dir*(face.t+.12f);
        auto top=ray(nose+up*(maxRise+.12f),-up,maxRise+.05f,scene);
        if(!top||dot(top.normal,up)<.77f)return false;
        float rise=dot(top.point-p,up);
        if(rise<.298f||rise>maxRise)return false;
        bool high=rise>1.29f;
        if(high&&face.t>1.38f)return false;
        float carry=std::max(high?2.2f:3.25f,speed());
        if(high)carry=std::max(2.2f,carry*.81f);
        V target=top.point+up*.055f+dir*(high?.38f:.68f);
        if(!clear(target,up,crouched+.12f,radius,scene))return false;
        if(!clear(p+up*(rise+.055f),up,crouched+.12f,radius,scene))return false;
        float seconds=high?.285f+.078f*rise:std::clamp((face.t+.80f)/carry,.141f,.44f);
        reach={seconds,seconds,rise,carry,p,target,top.point,dir,high};
        reach.lead=dot(right(),dir)<-.043f?1.f:-1.f;
        if(top.hit->kind==Kind::Carrier)reach.carrier=top.hit->key;
        if(!high&&request&&face.t>.56f&&face.t<std::max(2.5f,speed()*.216f))reward(Link::Vault,1.15f);
        release();h=crouched+.12f;recoilV=.36f;
        ev.emit(Cue::Vault,high?1.f:.8f,0,face.hit->kind);
        return true;
    }
    void doReach(Scene scene,float dt,Events& ev){
        if(reach.carrier)for(auto &s:scene){
            if(s.kind!=Kind::Carrier||s.key!=reach.carrier)continue;
            reach.hand+=s.velocityAt(reach.hand)*dt;reach.to+=s.velocityAt(reach.to)*dt;
            if(carrier==reach.carrier)reach.from+=s.velocityAt(reach.from)*dt;
            break;
        }
        reach.left=std::max(0.f,reach.left-dt);
        float t=reach.phase();
        V delta=reach.to-reach.from;
        float y=dot(delta,up);
        float horizontal=reach.high?ease(.32f,1,t):t;
        float take=std::clamp(1.f-.91f/std::max(1.f,len(reject(delta,up))),.31f,.69f);
        float vertical=ease(0,reach.high?.6f:take,t)*y+(.15f+.045f*reach.rise)*sinf(t*pi);
        V q=reach.from+reject(delta,up)*horizontal+up*vertical;
        for(int j=0;j<3;j++)for(auto &s:scene){
            Contact hit=collide(q,up,h,radius,s);
            if(hit.depth>0)q+=hit.n*(hit.depth+.0005f);
        }
        p=q;v=reach.dir*reach.carry;
        float gap=dot(reach.hand-p,reach.dir);
        if(!reach.planted&&gap<(reach.high?.39f:.24f)){
            ev.emit(Cue::Plant,reach.high?1.f:.94f,reach.lead*.4f);
            reach.planted=true;
        }
        if(reach.left<=0){
            v+=up*(reach.high?.5f:1.5f);
            plant=.11f;airTime=0;jumpAge=.17f;
        }
    }
    void move(Scene scene,float dt,bool snapping){
        V previous=p;
        V inherited=supportVelocity;
        carrier=0;supportVelocity=zero;
        float fall=dot(v,up);
        p+=v*dt;
        grounded=false;
        float support=-1.f;
        auto resolve=[&](const Solid& s,Contact col){
            float tilt=dot(col.n,up);
            p+=col.n*(col.depth+.00015f);
            float into=dot(v+inherited-s.velocityAt(col.point),col.n);
            if(into<0)v-=col.n*into;
            if(tilt>.68f && tilt>support && (snapping||fall<=4.5f) && plant<=0){
                support=tilt;grounded=true;floorN=col.n;groundKind=s.kind;
                carrier=s.kind==Kind::Carrier?s.key:0;supportVelocity=s.velocityAt(col.point);
            }
        };
        for(int k=0;k<4;k++){
            bool contact=false;
            for(auto &s:scene){
                Contact col=collide(p,up,h,radius,s);
                if(!col)continue;
                // Rise over a running seam, but never auto-step a high barrier.
                if(k==0&&snapping&&dot(col.n,up)<.65f&&dot(col.n,up)>-.1f&&dot(col.point-previous,up)<.29f){
                    V raised=p+up*.301f;
                    if(clear(raised,up,h,radius,scene)){
                        auto test=ray(raised+up*.08f+norm(reject(v,up))*(radius+.096f),-up,.4f,scene);
                        if(test&&dot(test.normal,up)>.72f){
                            float rise=dot(test.point-p,up);
                            if(rise>.005f&&rise<.29f){
                                p+=up*(rise+.0001f);recoil-=rise*.55f;
                                grounded=true;floorN=test.normal;groundKind=test.hit->kind;
                                carrier=test.hit->kind==Kind::Carrier?test.hit->key:0;supportVelocity=test.hit->velocityAt(test.point);
                                continue;
                            }
                        }
                    }
                }
                resolve(s,col);contact=true;
            }
            if(!contact)break;
        }
        if(!grounded&&snapping){
            float gap=.235f;
            Contact supportHit{};
            for(auto &s:scene){
                auto col=collide(p,up,h,radius,s,gap);
                float cosine=dot(col.n,up);
                if(col&&cosine>.78f && -col.depth/cosine<gap){
                    gap=-col.depth/cosine;supportHit=col;
                }
            }
            if(supportHit){
                p-=up*gap;
                supportHit.depth=0;
                resolve(*supportHit.hit,supportHit);
            }
        }
        v+=inherited-supportVelocity;
    }
    void transport(std::span<const Braid> guides,float dt,Events& ev){
        // Parallel-transport the player's own heading and momentum with the
        // winding conduit, including during a short hop above the track.
        const Braid* active=nullptr;
        Section next{};
        float score=1.e6f;
        for(const auto &rail:guides){
            float m=rail.closest(p);
            if(m<0||m>rail.extent)continue;
            auto f=rail.section(m);
            V q=f.b.local(p-f.p);
            bool follow=gravity.live&&gravity.id==rail.id;
            if(fabsf(q.x)>rail.half+(follow?.32f:.04f)||q.y<-.49f||
                    q.y>(follow?3.75f:1.15f)||fabsf(q.z)>2.7f)continue;
            if(!follow&&dot(up,f.b.y)<.975f)continue;
            float rank=fabsf(q.y)+(follow?0:1.f);
            if(rank<score){active=&rail;next=f;score=rank;}
        }
        if(active){
            bool entered=!gravity.live||gravity.id!=active->id;
            if(entered){
                gravity.frame=Basis::along(reject(next.b.z,up),up);
                gravity.id=active->id;
                ev.emit(Cue::Flip,.55f);
            }
            auto carry=[&](V value){return next.b*gravity.frame.local(value);};
            forward=norm(carry(forward),next.b.z);
            v=carry(v);floorN=carry(floorN);up=next.b.y;
            gravity.frame=next.b;
            gravity.live=true;
        }else{
            gravity.live=false;
            // Stepping off the edge turns the body gradually in free fall.
            // The centre of mass keeps its world-space velocity.
            if(up.y<.9999995f){
                V axis=norm(cross(up,Y),forward);
                float turn=std::min(acosf(std::clamp(up.y,-1.f,1.f)),dt*5.1f);
                V newUp=norm(rotate(up,axis,turn),Y);
                if(!grounded)p+=(up-newUp)*(.5f*h);
                up=newUp;forward=norm(reject(rotate(forward,axis,turn),up),-Z);
            }else if(up.y<1.f){
                up=Y;forward=norm(reject(forward,up),-Z);
            }
        }
        gravity.mix=damp(gravity.mix,active?.36f+.64f*sat(1.f-up.y):0.f,6.5f,dt);
    }
    void tickMotion(Scene scene,const std::vector<Field>& fields,Input input,float dt,Events& ev){
        auto decay=[dt](float &f){f=std::max(0.f,f-dt);};
        decay(buffer);decay(coyote);decay(plant);decay(slideLock);decay(wallLock);
        decay(roll);decay(boost);decay(wallGrace);decay(strike);
        jumpAge+=dt;
        if(input.jump){buffer=.168f;roll=0;}
        V wish=limit(forward*input.advance+right()*input.sideways,1.f);
        float effort=len(wish);
        V dir=norm(wish,forward);
        if(reach.left>0){doReach(scene,dt,ev);return;}
        bool down=input.duck||roll>0;
        float target=down?crouched:height;
        float next=approach(h,target,dt*(down?10.f:6.5f));
        if(next<h||clear(p,up,next,radius,scene))h=next;
        bool wasGround=grounded;
        float vertical=dot(v,up);
        V horiz=reject(v,up);
        // Rebuild pace from the tangent to the support. Projecting an uphill
        // velocity onto the horizon each tick compounds its cosine loss.
        if(grounded&&dot(floorN,up)>.68f)horiz=norm(horiz)*len(reject(v,floorN));
        float pace=len(horiz);
        float wind=0;
        V eddy{};
        bool wasFloating=floating;
        floating=false;
        for(auto &f:fields){
            float y=dot(p-f.at,Y);
            if(y<-.5f||y>f.height||len2(reject(p-f.at,Y))>sq(f.radius))continue;
            if(!f.type){
                float t=len(reject(p-f.at,Y))/f.radius;
                float strength=ease(1.f,.72f,t)*ease(f.height,f.height-3.8f,y);
                if(strength>wind){
                    wind=strength;
                    eddy=reject(f.at-p,Y)*ease(f.height-1.5f,f.height-7.6f,y);
                }
            }
            if(f.type==1)floating=true;
        }
        if(floating&&!wasFloating)ev.emit(Cue::Drift);
        if(grounded){
            coyote=.108f;wallTime=0;wall=false;hang=0;
            if(input.duck&&pace>5.75f&&!slide&&slideLock<=0){
                slide=true;slideTime=0;slideLock=.72f;
                passedGate=false;underFor=0;
                ev.emit(Cue::Skid,1,0,groundKind);recoilV=-.55f;
            }
            if(!input.duck||pace<3.f)slide=false;
            if(slide){
                slideTime+=dt;
                V along=norm(horiz,forward);
                float downhill=-dot(norm(reject(along,floorN)),up);
                float thrust=downhill*18.f-(slideTime<.54f?1.02f:7.76f);
                auto roof=ray(p+up*.48f,up,1.21f,scene);
                if(roof&&dot(roof.normal,up)<-.57f){
                    if(underFor==0.f)passedGate=slideTime>.028f&&slideTime<.525f;
                    underFor+=dt;
                }
                if(!roof&&underFor>.022f&&passedGate){
                    reward(Link::Slide,1.12f);passedGate=false;
                }
                float mag=std::max(0.f,len(horiz)+thrust*dt);
                V steer=reject(wish,along);
                horiz=norm(horiz+steer*(dt*17.f),along)*mag;
            }else if(effort>.025f){
                float targetSpeed=(input.walk?7.3f:down&&h<1.48f?4.2f:11.9f)*effort;
                float along=dot(horiz,dir);
                V sideways=horiz-dir*along;
                float brake=(along<0?60.f:42.f);
                sideways=limit(sideways,std::max(0.f,len(sideways)-dt*brake));
                float acc=along<0?64.f:along<6?42.f:19.5f;
                float drag=input.walk||down?21.f:drive>.04f?.19f:along>16.f?2.9f:1.04f;
                along=approach(along,targetSpeed,dt*(along<targetSpeed?acc:drag));
                horiz=dir*along+sideways;
            }else horiz=limit(horiz,std::max(0.f,pace-dt*42.f));
            v=norm(horiz-up*(dot(horiz,floorN)/std::max(.68f,dot(floorN,up))),norm(horiz))*len(horiz);
            if(!down&&!slide&&input.advance>.1f&&startReach(dir,scene,buffer>0||input.jumpDown,ev))return;
        }else{
            slide=false;
            if(input.advance>.1f&&vertical<2.8f&&input.jumpDown&&startReach(dir,scene,true,ev))return;
        }
        V pathDir=norm(horiz,dir);
        bool touched=false;
        if(!grounded&&pace>4.35f&&vertical<7.5f&&vertical>-14.5f&&input.advance>.05f&&boost<=0&&!down){
            Contact found{};
            float closest=.37f;
            for(auto &s:scene){
                auto col=collide(p+up*.23f,up,1.15f,radius,s,wall?.36f:.31f);
                if(!col||fabsf(dot(col.n,up))>.45f||fabsf(dot(col.n,forward))>.78f||
                    dot(dir,col.n)>.42f || (wallLock>0&&dot(col.n,lastWall)>.55f))continue;
                if(-col.depth<closest&&fabsf(dot(norm(cross(up,col.n)),horiz))>3.67f){closest=-col.depth;found=col;}
            }
            if(found && (wallTime<1.46f||dot(wallN,found.n)<.42f)){
                if(!wall||dot(wallN,found.n)<.5f){
                    wallTime=0;
                    ev.emit(Cue::Wall,1,-dot(found.n,right()),found.hit->kind);
                }
                wallN=found.n;wallPoint=found.point;wallSide=-sign(dot(wallN,right()));
                wall=true;wallGrace=.105f;touched=true;
                wallTime+=dt;hang+=dt;
                V tangent=norm(cross(up,wallN));
                if(dot(tangent,pathDir)<0)tangent=-tangent;
                V climb=norm(reject(up,wallN),up);
                // The wall cancels inward travel. Traction supports weight but
                // cannot add height or impose an entry speed.
                float speedAlong=std::max(0.f,dot(tangent,v));
                float traction=input.walk?7.3f:11.9f;
                speedAlong=approach(speedAlong,traction,dt*(speedAlong<traction?2.75f:.96f));
                if(vertical>0)vertical-=dt*27.f;
                else if(vertical< -4.6f)vertical=std::min(-4.6f,vertical+dt*13.2f);
                else vertical-=dt*(wallTime<.79f?3.6f:12.7f);
                p-=wallN*std::clamp(closest-.018f,0.f,3.5f*dt);
                v=tangent*speedAlong+climb*vertical;
            }
        }
        if(!touched&&wall){
            if(wallTime>=1.46f){wallLock=.45f;lastWall=wallN;wallTime=0;}
            wall=false;
        }
        if(buffer>0){
            if(coyote>0){
                float jump=slide?8.65f:9.15f;
                if(pace>6.f&&effort>.3f){
                    auto lip=ray(p+up*.29f+dir*std::clamp(pace*.117f,.77f,1.58f),-up,.96f,scene);
                    if(!lip)reward(Link::Edge,.95f);
                    else if(slide&&slideTime>.16f&&slideTime<.6f)reward(Link::Slide,.57f);
                }
                launch(jump,ev,Cue::Jump);
            }else if(wall||wallGrace>0){
                V normal=norm(reject(wallN,up));
                V along=reject(reject(v,up),normal);
                float out=std::clamp(5.32f+dot(dir,normal)*2.35f,3.42f,7.2f);
                float push=std::min(out,len(along)*.81f);
                float tangential=sqrtf(std::max(0.f,len2(along)-sq(push)));
                v=norm(along,forward)*tangential+normal*push;
                if(wallTime>=.22f&&wallTime<=1.18f)reward(Link::Kick,.86f);
                lastWall=wallN;wallLock=.32f;
                launch(9.15f,ev,Cue::Kick);
            }
        }
        if(!grounded&&!wall){
            V flat=reject(v,up);
            if(effort>.01f){
                float along=dot(flat,dir);
                float add=std::clamp((input.walk?7.3f:11.7f)*effort-along,0.f,dt*(along<0?24.f:17.5f));
                flat+=dir*add;
                // Steer by turning the momentum vector. A forward key can recover a
                // line after a kick even while the runner exceeds ground speed.
                if(jumpAge>.084f && len2(flat)>sq(4.f) && along>0.f){
                    float rate=input.sideways*input.sideways>0.03f?3.95f:2.65f;
                    flat=norm(lerp(norm(flat),dir,dt*rate*effort),dir)*len(flat);
                }
                if(len2(flat)>sq(11.8f)){
                    float keep=std::max(11.8f,pace+dt*1.2f);
                    if(jumpAge>dt)flat=limit(flat,keep);
                }
            }
            v=flat+up*dot(v,up);
        }
        focus=std::max(0.f,focus-dt*.64f);
        if(drive>0){
            float step=std::min(drive,dt*2.86f);
            if(pace>3.5f&&(effort>.12f||slide))v+=norm(reject(v,up))*step*ease(20.f,15.f,pace);
            drive-=step;
        }
        V planar=limit(reject(v,up),23.f);
        float pullDown=wall?0.f:grounded?24.f:floating?10.8f:24.8f;
        if(wind>0&&!grounded&&!wall&&dot(up,Y)>.95f){
            float velocity=dot(v,up);
            float lift=std::clamp(24.8f+(18.5f-velocity)*2.3f,0.f,58.f)*wind;
            pullDown-=lift;
            // Turbulence damps stray lateral speed in the core of the duct.
            // Deliberate steering overcomes it, especially near the outlet.
            float drag=lerp(5.65f,2.27f,effort);
            planar+=((eddy*lerp(6.6f,1.f,effort))-planar*drag)*wind*dt;
            if(wind>.25f){
                if(boost<=0)ev.emit(Cue::Boost,.68f);
                boost=.135f;
            }
        }
        // Adhesion acts along the contact normal. Adding it along the gravity
        // axis would give a free acceleration on every sloping contact.
        if(grounded)v-=floorN*(pullDown*dt);
        else v=planar+up*std::max(-52.f,dot(v,up)-pullDown*dt);
        float falling=-dot(v,up);
        V incoming=v;
        // A high-speed drop can cross a thin awning during one fixed step.
        // Keep the capsule's swept centre inside its own radius on each pass.
        int subdivisions=std::clamp(int(ceilf(len(v)*dt/(radius*.72f))),1,8);
        for(int i=0;i<subdivisions;i++)move(scene,dt/subdivisions,grounded&&plant<=0);
        if(grounded){
            if(!wasGround){
                // Bend the incoming stride onto the support. The legs absorb
                // the vertical impact instead of converting a fall into sprint.
                float entry=len(reject(incoming-supportVelocity,up));
                v=limit(reject(v,floorN),entry);
            }
            if(!wasGround&&airTime>.076f){
                float force=sat((falling-2.8f)/14.5f);
                bool soft=input.duck&&falling>12.f;
                if(soft)roll=.41f;
                recoilV=-std::max(.9f,force*(soft?2.4f:5.5f));
                landing=std::max(.17f,force);strike=.17f;
                ev.emit(Cue::Land,.31f+force*.82f,0,groundKind);
                if(falling>14.f&&!soft)v*=std::max(.53f,1-(falling-14.f)*.028f);
                else if(soft)reward(Link::Roll,.72f);
                stepMeter=0;
            }
            wall=false;wallGrace=0;airTime=0;dropMeter=0;
        }else{
            airTime+=dt;
            if(!wall)dropMeter+=std::max(0.f,falling)*dt;
            else dropMeter=0;
        }
    }
    void footprints(Scene scene,float dt){
        float pace=speed();
        V direction=norm(reject(v,up),forward);
        gait=norm(reject(damp(gait,direction,18.f,dt),up),direction);
        float t=footPhase(1.f);
        for(int i=0;i<2;i++){
            float side=i?1.f:-1.f;
            float phase=side>0?t:footPhase(-1.f);
            auto &foot=soles[i];
            bool step=grounded&&!slide&&roll<=0&&pace>.94f&&phase<.17f;
            if(foot.fixed&&carrier&&carrier==foot.carrier)foot.at+=supportVelocity*dt;
            if(step&&!foot.fixed){
                V base=p+gait*((1.f-phase/.085f)*plantReach())+right()*(side*.109f);
                auto floor=ray(base+up*.42f,-up,.82f,scene);
                if(floor&&dot(floor.normal,up)>.65f){
                    foot.at=floor.hit->treadAt(floor.point);foot.normal=floor.hit->stairs()?Y:floor.normal;
                    foot.carrier=carrier;foot.fixed=true;
                }
            }
            if(!step||foot.carrier!=carrier||len2(p-foot.at)>sq(.62f))foot.fixed=false;
            foot.weight=approach(foot.weight,foot.fixed?1.f:0.f,dt*40.f);
        }
    }
    void tickState(float dt,Events &ev,Input input){
        float pace=speed();
        bool onFeet=(grounded||wall)&&!slide&&roll<=0;
        float weight=ease(1,10,pace);
        if(onFeet&&pace>.65f){
            float rate=std::min(5.15f,pace/(1.01f+weight*1.45f));
            stride=fmodf(stride+dt*pi*rate,tau);
            stepMeter+=dt*rate;
            if(stepMeter>=1.f){
                stepMeter-=1.f;
                ev.emit(Cue::Step,.38f+.62f*weight,wall?wallSide*.58f:sign(cosf(stride))*.22f,wall?Kind::Wall:groundKind);
            }
        }
        best=std::max(best,pace);
        runTime=damp(runTime,onFeet?weight:0.f,12,dt);
        bob=damp(bob,(sinf(2*stride-.37f)*.029f+.009f*cosf(4*stride))*runTime,38,dt);
        recoilV+=(-355*recoil-29*recoilV)*dt;recoil+=recoilV*dt;
        recoil=std::clamp(recoil,-.25f,.15f);
        float desired=h-.17f;
        if(reach.left>0)desired=std::max(desired,1.42f-.35f*sinf(pi*reach.phase()));
        eye=damp(eye,desired,downRate(),dt);
        landing=damp(landing,0,13,dt);
        compression=damp(compression,sat((height-h)/(height-crouched)),18,dt);
        turnLean=damp(turnLean,0,10,dt);
        lean=damp(lean,wall?wallSide:0.f,10,dt);
        airPose=damp(airPose,grounded?0.f:1.f,11,dt);
        reachArm=damp(reachArm,reach.left>0?1.f:0.f,reach.left>0?25.f:13.f,dt);
        float transfer=reach.left>0?ease(.06f,.61f,reach.phase()):0.f;
        vaultPose=damp(vaultPose,transfer,transfer>vaultPose?37.f:17.f,dt);
        twist=damp(twist,dot(v,right())*.048f+turnLean*1.8f,12,dt);
        fovSpeed=damp(fovSpeed,ease(3,19,pace)+(slide?.15f:0),6.8f,dt);
        action=reach.left>0?(reach.high?Action::Mantle:Action::Vault):
            wall?Action::Wall:boost>0?Action::Updraft:roll>0?Action::Roll:
            grounded?(slide?Action::Slide:h<1.4f?Action::Duck:pace<.65f?Action::Idle:input.walk?Action::Walk:Action::Run):
            floating?Action::Float:dot(v,up)>0?Action::Jump:Action::Fall;
    }
    float downRate() const{return h<1.55f?21.f:15.f;}
    void tick(Scene scene,const std::vector<Field> &fields,Input in,Events& ev,float dt=tickPeriod(),std::span<const Braid> guides={}){
        if(carrier){
            bool present=false;
            for(const Solid& s:scene)if(s.kind==Kind::Carrier&&s.key==carrier){
                supportVelocity=s.velocityAt(p);
                p+=supportVelocity*dt;
                present=true;
                break;
            }
            if(!present){carrier=0;supportVelocity=zero;}
        }
        look(in.lookX,in.lookY);transport(guides,dt,ev);V prev=p;
        tickMotion(scene,fields,in,dt,ev);
        path+=len(p-prev);
        tickState(dt,ev,in);
        footprints(scene,dt);
        clearance=height;
        if(h<height-.001f){
            auto roof=ray(p+up*.29f,up,height-.28f,scene);
            if(roof)clearance=.29f+roof.t;
        }
    }
    static constexpr float tickPeriod(){return gs::tick;}
};

} // namespace gs
