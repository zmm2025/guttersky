#pragma once
#include "city.hpp"

namespace gs {
constexpr float tick=1.f/120.f;
constexpr float height=1.8f, crouched=.96f, radius=.31f;
struct Input {
    float sideways=0,advance=0,lookX=0,lookY=0;
    bool jump=false,jumpDown=false,duck=false,walk=false,use=false,flip=false,restore=false;
};
enum class Cue:u8 { Step,Jump,Land,Skid,Vault,Kick,Wall,Boost,Reset,Check,Finish,Select,Flip,Fail,Stride,Pass,Drift,Servo };
struct SoundEvent {Cue type;float amount,pan;Kind surface;};
struct Events {
    std::vector<SoundEvent> sounds;
    void emit(Cue type,float amount=1.f,float pan=0,Kind surface=Kind::Concrete){
        if(sounds.size()<32)sounds.push_back({type,amount,pan,surface});
    }
};
enum class Action { Idle,Run,Walk,Jump,Fall,Slide,Duck,Wall,Vault,Mantle,AirKick,Roll,Updraft,Float };
inline const char* label(Action a){
    constexpr const char* names[]={"Still","Run","Walk","Jump","Freefall","Slide","Duck","Wall run","Vault","Climb","Air step","Roll","Updraft","Low gravity"};
    return names[int(a)];
}
struct Reach {
    float left=0, duration=1, rise=0, carry=0;
    V from{},to{},hand{},dir{};
    bool high=false;
    u32 carrier=0;
    float phase()const{return sat(1.f-left/duration);}
};
struct Gravity {
    V axis=X;
    float turn=0,left=0,duration=.4f,denied=0;
    float range=0;
    V aim{},surface{},eyeOffset{};
    float remaining()const{return turn*smooth(sat(left/duration));}
    V view(V v)const{return left>0?rotate(v,axis,-remaining()):v;}
    float blend()const{return smooth(sat(left/duration));}
};
struct Runner {
    Gravity gravity;
    u32 carrier=0;
    V supportVelocity{};
    V p{0,.01f,3},v{},up=Y,forward=-Z,floorN=Y,wallN{},wallPoint{},lastWall{};
    float pitch=-.064f,h=height;
    bool grounded=true,wall=false,slide=false,airStep=true,floating=false;
    Action action=Action::Idle;
    Kind groundKind=Kind::Floor;
    float coyote=.1f,buffer=0,airTime=0,hang=0,wallTime=0,wallLock=0,wallGrace=0;
    float slideLock=0,slideTime=0,roll=0,boost=0,boostLock=0,plant=0,landing=0,runTime=0;
    float stride=0,stepMeter=0,eye=1.625f,bob=0,lean=0,airPose=0,reachArm=0,compression=0;
    float recoil=0,recoilV=0,turnLean=0,strike=0,twist=0,fovSpeed=0,dropMeter=0;
    float wallSide=0,jumpAge=8,airKickAge=8,clearance=height;
    float best=0;
    double path=0;
    Reach reach;
    V right() const{return norm(cross(forward,up),X);}
    V facing() const{return forward*cosf(pitch)+up*sinf(pitch);}
    float speed() const{return len(reject(v,grounded?floorN:up));}
    bool moving()const{return len2(v)>1.f;}
    void look(float yaw,float tilt){
        forward=norm(reject(rotate(forward,up,-yaw),up),-Z);
        pitch=std::clamp(pitch-tilt,-1.49f,1.485f);
        turnLean=std::clamp(turnLean+yaw,-.35f,.35f);
    }
    void shift(V d){
        p-=d;reach.from-=d;reach.to-=d;reach.hand-=d;wallPoint-=d;gravity.aim-=d;
    }
    void setVertical(float vertical){v=reject(v,up)+up*vertical;}
    void release(){grounded=false;coyote=0;buffer=0;slide=false;wall=false;wallGrace=0;}
    void launch(float power,Events &ev,Cue type){
        release();setVertical(power);jumpAge=0;
        plant=.11f;recoilV=std::max(-1.25f,recoilV-.56f);
        ev.emit(type,1,0,groundKind);
    }
    bool startReach(V dir,Scene scene,bool request,Events &ev){
        if(plant>.07f||boost>0||gravity.left>0||wall||reach.left>0||dot(dir,forward)<.4f)return false;
        float scan=std::clamp(speed()*.095f,.73f,1.34f);
        RayHit face=ray(p+up*.46f,dir,scan,scene);
        if(!face)face=ray(p+up*1.2f,dir,scan,scene);
        if(!face || fabsf(dot(face.normal,up))>.28f || dot(face.normal,dir)>-.48f)return false;
        if(face.hit->kind==Kind::Gate)return false;
        float maxRise=(request?2.45f:1.31f);
        V nose=p+dir*(face.t+.12f);
        auto top=ray(nose+up*(maxRise+.12f),-up,maxRise+.05f,scene);
        if(!top||dot(top.normal,up)<.77f)return false;
        float rise=dot(top.point-p,up);
        if(rise<.24f||rise>maxRise)return false;
        bool high=rise>1.29f;
        float carry=std::max(high?5.f:7.5f,speed());
        V target=top.point+up*.055f+dir*(high?.38f:.68f);
        if(!clear(target,up,crouched+.12f,radius,scene))return false;
        if(!clear(p+up*(rise+.055f),up,crouched+.12f,radius,scene))return false;
        float seconds=high?.27f+.078f*rise:std::clamp((face.t+.90f)/carry,.16f,.32f);
        reach={seconds,seconds,rise,carry,p,target,top.point,dir,high};
        if(top.hit->kind==Kind::Carrier)reach.carrier=top.hit->key;
        release();h=crouched+.12f;airStep=true;recoilV=.52f;
        ev.emit(Cue::Vault,high?1.f:.8f,0,face.hit->kind);
        return true;
    }
    void doReach(Scene scene,float dt){
        if(reach.carrier)for(auto &s:scene){
            if(s.kind!=Kind::Carrier||s.key!=reach.carrier)continue;
            reach.hand+=s.speed*dt;reach.to+=s.speed*dt;
            if(carrier==reach.carrier)reach.from+=s.speed*dt;
            break;
        }
        reach.left=std::max(0.f,reach.left-dt);
        float t=reach.phase();
        V delta=reach.to-reach.from;
        float y=dot(delta,up);
        float horizontal=reach.high?ease(.4f,1,t):lerp(t,smooth(t),.28f);
        float vertical=ease(0,.62f,t)*y+(.2f+.04f*reach.rise)*sinf(t*pi);
        V q=reach.from+reject(delta,up)*horizontal+up*vertical;
        for(int j=0;j<3;j++)for(auto &s:scene){
            Contact hit=collide(q,up,h,radius,s);
            if(hit.depth>0)q+=hit.n*(hit.depth+.0005f);
        }
        p=q;v=reach.dir*reach.carry;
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
            float into=dot(v+inherited-s.speed,col.n);
            if(into<0)v-=col.n*into;
            if(tilt>.68f && tilt>support && (snapping||fall<=4.5f) && plant<=0){
                support=tilt;grounded=true;floorN=col.n;groundKind=s.kind;
                carrier=s.kind==Kind::Carrier?s.key:0;supportVelocity=s.speed;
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
                                carrier=test.hit->kind==Kind::Carrier?test.hit->key:0;supportVelocity=test.hit->speed;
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
    bool invertTo(V normal,Scene scene,Events& ev){
        normal=norm(normal,Y);
        float dotUp=std::clamp(dot(up,normal),-1.f,1.f);
        if(dotUp>.998f||gravity.left>.03f||reach.left>0)return false;
        // Pivot about the body centre. Slide the new capsule away from any
        // surface it would intersect before committing the new frame.
        V center=p+up*(h*.5f), at=center-normal*(h*.5f);
        for(int i=0;i<6;i++){
            bool overlap=false;
            for(auto &s:scene){
                auto col=collide(at,normal,h,radius,s,.001f);
                if(col){
                    at+=col.n*(col.depth+.003f);overlap=true;
                }
            }
            if(!overlap)break;
        }
        if(!clear(at,normal,h,radius,scene)||len2(at+normal*(h*.5f)-center)>sq(1.45f))return false;
        V axis=norm(cross(up,normal),forward);
        float theta=acosf(dotUp);
        V newDir=norm(reject(rotate(forward,axis,theta),normal),right());
        V newVelocity=rotate(reject(v,up),axis,theta);
        float angleTime=.19f+.095f*theta;
        V oldEye=p+up*eye;
        gravity={axis,theta,angleTime,angleTime,0.f};
        p=at;forward=newDir;up=normal;
        gravity.eyeOffset=oldEye-(p+up*eye);
        v=newVelocity-up*std::clamp(4.f+fabsf(dot(v,normal))*.43f,4.f,14.f);
        release();plant=0;boost=0;airStep=true;dropMeter=0;wallTime=0;lean=0;
        airTime=.09f;ev.emit(Cue::Flip);
        return true;
    }
    void powers(Scene scene,Scene targets,const Input &in,float dt,Events &ev){
        gravity.left=std::max(0.f,gravity.left-dt);
        gravity.denied=std::max(0.f,gravity.denied-dt);
        if(targets.empty())targets=scene;
        V eyePos=p+up*std::min(eye,h-.1f);
        // Cast on the actual graph of collision surfaces, never on scenery.
        auto target=ray(eyePos,facing(),19.f,targets);
        gravity.range=0;
        if(target&&dot(target.normal,up)<.69f){
            gravity.range=target.t;
            gravity.aim=target.point;
            gravity.surface=target.normal;
        }
        if(gravity.left>0){
            pitch=damp(pitch,0.f,4.7f,dt);
            gravity.range=0;
        }
        if((in.flip||in.restore)&&gravity.left<=0){
            V to=Y;
            bool ok=in.restore && dot(up,Y)<.995f;
            if(!in.restore&&gravity.range>0){to=gravity.surface;ok=true;}
            else if(!in.restore&&wall){to=wallN;ok=true;}
            if(!ok||!invertTo(to,scene,ev)){gravity.denied=.74f;ev.emit(Cue::Fail);}
        }
    }
    void tickMotion(Scene scene,const std::vector<Field>& fields,Input input,float dt,Events& ev){
        auto decay=[dt](float &f){f=std::max(0.f,f-dt);};
        decay(buffer);decay(coyote);decay(plant);decay(slideLock);decay(wallLock);
        decay(roll);decay(boost);decay(boostLock);decay(wallGrace);decay(strike);
        jumpAge+=dt;airKickAge+=dt;
        if(input.jump){buffer=.125f;roll=0;}
        V wish=limit(forward*input.advance+right()*input.sideways,1.f);
        float effort=len(wish);
        V dir=norm(wish,forward);
        if(reach.left>0){doReach(scene,dt);return;}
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
        bool overLift=false;
        bool wasFloating=floating;
        floating=false;
        for(auto &f:fields){
            float y=dot(p-f.at,Y);
            if(y<-.5f||y>f.height||len2(reject(p-f.at,Y))>sq(f.radius))continue;
            if(f.type==0 && y<1.7f)overLift=true;
            if(f.type==1)floating=true;
        }
        if(floating&&!wasFloating)ev.emit(Cue::Drift);
        if(overLift&&boostLock<=0&&input.jump&&dot(up,Y)>.9f){
            boost=.62f;boostLock=1.5f;airStep=true;
            v=horiz*.26f;
            launch(38.f,ev,Cue::Boost);
        }
        if(grounded){
            coyote=.108f;wallTime=0;airStep=true;wall=false;hang=0;
            if(input.duck&&pace>5.75f&&!slide&&slideLock<=0){
                slide=true;slideTime=0;slideLock=.72f;
                horiz+=norm(horiz)*std::min(2.7f,std::max(0.f,18.f-pace));
                ev.emit(Cue::Skid,1,0,groundKind);recoilV=-.55f;
            }
            if(!input.duck||pace<3.f)slide=false;
            if(slide){
                slideTime+=dt;
                V along=norm(horiz,forward);
                float downhill=-dot(norm(reject(along,floorN)),up);
                float thrust=downhill*29.f-(slideTime<.48f?1.8f:8.f);
                float mag=std::max(0.f,len(horiz)+thrust*dt);
                V steer=reject(wish,along);
                horiz=norm(horiz+steer*(dt*17.f),along)*mag;
            }else if(effort>.025f){
                float targetSpeed=(input.walk?4.85f:down&&h<1.48f?4.2f:11.9f)*effort;
                float along=dot(horiz,dir);
                V sideways=horiz-dir*along;
                float brake=(along<0?60.f:42.f);
                sideways=limit(sideways,std::max(0.f,len(sideways)-dt*brake));
                float acc=along<0?64.f:along<6?42.f:19.5f;
                float drag=input.walk||down?27.f:4.1f;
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
        if(!grounded&&gravity.left<=0&&pace>4.35f&&vertical<7.5f&&vertical>-14.5f&&input.advance>.05f&&boost<=0&&!down){
            Contact found{};
            float closest=.54f;
            for(auto &s:scene){
                auto col=collide(p+up*.23f,up,1.15f,radius,s,.5f);
                if(!col||fabsf(dot(col.n,up))>.45f||fabsf(dot(col.n,forward))>.78f||
                    dot(dir,col.n)>.42f || (wallLock>0&&dot(col.n,lastWall)>.55f))continue;
                if(-col.depth<closest){closest=-col.depth;found=col;}
            }
            if(found && (wallTime<1.46f||dot(wallN,found.n)<.42f)){
                if(!wall||dot(wallN,found.n)<.5f){
                    wallTime=0;airStep=true;
                    vertical=std::max(1.55f,vertical*.58f);
                    ev.emit(Cue::Wall,1,-dot(found.n,right()),found.hit->kind);
                }
                wallN=found.n;wallPoint=found.point;wallSide=-sign(dot(wallN,right()));
                wall=true;wallGrace=.105f;touched=true;
                wallTime+=dt;hang+=dt;
                V tangent=norm(cross(up,wallN));
                if(dot(tangent,pathDir)<0)tangent=-tangent;
                V climb=norm(reject(up,wallN),up);
                float speedAlong=std::max(10.9f,pace);
                speedAlong+=std::max(0.f,std::min(14.7f-speedAlong,dt*9.f));
                vertical=std::max(-4.75f,vertical-dt*(wallTime<.78f?4.3f:12.5f));
                v=tangent*speedAlong+climb*vertical-wallN*std::clamp(1.4f+closest*20.f,1.1f,8.f);
            }
        }
        if(!touched&&wall){
            if(wallTime>=1.46f){wallLock=.45f;lastWall=wallN;wallTime=0;}
            wall=false;
        }
        if(buffer>0){
            if(coyote>0){
                float jump=slide?8.65f:9.15f;
                if(slide)v+=norm(reject(v,up))*1.07f;
                launch(jump,ev,Cue::Jump);
            }else if(wall||wallGrace>0){
                V normal=norm(reject(wallN,up));
                V along=reject(reject(v,up),normal);
                float out=std::clamp(5.9f+dot(dir,normal)*2.5f,4.f,8.f);
                v=norm(along,forward)*std::max(11.4f,len(along)+.95f)+normal*out;
                lastWall=wallN;wallLock=.32f;airStep=true;
                launch(9.15f,ev,Cue::Kick);
            }else if(airStep&&jumpAge>.12f&&boostLock<.8f){
                V adjust=dir*(effort>0?4.2f:1.4f);
                v=norm(horiz+adjust,dir)*std::max(8.5f,pace+.94f);
                airStep=false;airKickAge=0;
                launch(8.42f,ev,Cue::Jump);
            }
        }
        if(!grounded&&!wall){
            V flat=reject(v,up);
            if(effort>.01f){
                float along=dot(flat,dir);
                float add=std::clamp(11.7f*effort-along,0.f,dt*(along<0?24.f:17.5f));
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
        V planar=limit(reject(v,up),26.f);
        float pullDown=wall?0.f:grounded?24.f:boost>0?4.f:floating?10.8f:24.8f;
        v=planar+up*std::max(-52.f,dot(v,up)-pullDown*dt);
        float falling=-dot(v,up);
        move(scene,dt,grounded&&plant<=0);
        if(grounded){
            if(!wasGround&&airTime>.076f){
                float force=sat((falling-2.8f)/14.5f);
                bool soft=input.duck&&falling>12.f;
                if(soft)roll=.41f;
                recoilV=-std::max(.9f,force*(soft?2.4f:5.5f));
                landing=std::max(.17f,force);strike=.17f;
                ev.emit(Cue::Land,.31f+force*.82f,0,groundKind);
                if(falling>14.f&&!soft)v*=std::max(.53f,1-(falling-14.f)*.028f);
                else if(soft)v+=norm(reject(v,up),forward)*1.2f;
                stepMeter=0;
            }
            wall=false;wallGrace=0;airTime=0;dropMeter=0;
        }else{
            airTime+=dt;
            if(!wall)dropMeter+=std::max(0.f,falling)*dt;
            else dropMeter=0;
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
        twist=damp(twist,dot(v,right())*.048f+turnLean*1.8f,12,dt);
        fovSpeed=damp(fovSpeed,ease(3,19,pace)+(slide?.15f:0),6.8f,dt);
        action=reach.left>0?(reach.high?Action::Mantle:Action::Vault):
            wall?Action::Wall:boost>0?Action::Updraft:roll>0?Action::Roll:
            grounded?(slide?Action::Slide:h<1.4f?Action::Duck:pace<.65f?Action::Idle:input.walk?Action::Walk:Action::Run):
            floating?Action::Float:airKickAge<.35f?Action::AirKick:dot(v,up)>0?Action::Jump:Action::Fall;
    }
    float downRate() const{return h<1.55f?21.f:15.f;}
    void tick(Scene scene,const std::vector<Field> &fields,Input in,Events& ev,float dt=tickPeriod(),Scene targets={}){
        if(carrier){
            bool present=false;
            for(const Solid& s:scene)if(s.kind==Kind::Carrier&&s.key==carrier){
                supportVelocity=s.speed;
                p+=s.speed*dt;
                present=true;
                break;
            }
            if(!present){carrier=0;supportVelocity=zero;}
        }
        look(in.lookX,in.lookY);powers(scene,targets,in,dt,ev);V prev=p;
        tickMotion(scene,fields,in,dt,ev);
        path+=len(p-prev);
        tickState(dt,ev,in);
        clearance=height;
        if(h<height-.001f){
            auto roof=ray(p+up*.29f,up,height-.28f,scene);
            if(roof)clearance=.29f+roof.t;
        }
    }
    static constexpr float tickPeriod(){return gs::tick;}
};

} // namespace gs
