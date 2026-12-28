#pragma once
#include "posture.hpp"

namespace gs {

// Coordinates in the bind pose are relative to the centre of the pelvis.
// At run time the origin stays at the moving hip, even on a gravity fold.
struct Skeleton {
    struct Frame {
        V p;
        Basis b;
    };
    enum Center { Pelvis, Abdomen, Ribs, Neck, Head, Jaw, Lids, Tie=8, Tail };
    enum Limb { Thigh, Shin, Heel, Toe, Clavicle, Upper, Lower, Cuff, Hand, Fingers, Elbow=24 };
    static constexpr int count=60;
    static constexpr int start(int side){return 10+side*25;}
    using Frames=std::array<Frame,count>;

    static V perpendicular(V x,V y){
        return norm(reject(x,y),Basis::along(y).x);
    }
    static Basis upright(V x,V y){
        y=norm(y,Y);
        x=perpendicular(x,y);
        return {x,y,cross(x,y)};
    }
    static Basis follow(Basis b,V y){
        V axis=cross(b.y,y);
        float angle=atan2f(len(axis),dot(b.y,y));
        return b.turn(norm(axis,b.x),angle);
    }

    const Frames& rest;
    Frames pose{};
    void place(int joint,int parent,Basis b){
        const auto& a=pose[parent];
        V link=rest[parent].b.local(rest[joint].p-rest[parent].p);
        pose[joint]={a.p+a.b*link,b};
    }
    // The bind glove is cupped. During a plant the knuckles come
    // down and the fingers extend back along the support plane.
    std::array<float,2> contact{};
    struct Rim {
        int hand=-1;
        V edge{},axis{};
        float bend=0;
        float beyond(V p)const{return dot(p-edge,axis);}
    } rim;
    void digits(int root,float side,float open,bool hold,float press,float extend){
        // The little finger closes first. The thumb opposes the fingers
        // into the palm, then wraps across the index on a tight grip.
        const Basis palm=pose[root+Hand].b;
        const float curl=sat(1.f-open);
        // The glove is modelled with the fingers flexed about 22 degrees.
        // On an unloaded swing let them trail the knuckles in extension.
        // Fade into the actual support pose as the palm takes the load.
        float release=hold?0.f:ease(.164f,.946f,open);
        for(int digit=0;digit<5;digit++){
            int parent=root+Hand,first=root+Fingers+3*digit;
            bool thumb=digit==4;
            float wrap=curl*(1.03f-.053f*digit);
            float relaxed=hold?0.f:ease(.08f,.46f,open)*(1-press);
            wrap=lerp(wrap,curl*(.83f-.047f*digit),relaxed);
            float flex[3]={.941f,1.56f,.847f};
            if(!hold){
                flex[0]-=.235f*relaxed;
                flex[1]+=.16f*relaxed;
            }
            if(hold){
                // Let the index and middle fingers wrap farther on a wide post.
                wrap=lerp(wrap,curl*(.866f+digit*.172f),ease(.33f,.60f,open));
                flex[0]=1.28f;
                flex[1]=1.03f;
                flex[2]=.831f;
            }
            float oppose[3]={.914f,.459f,.434f};
            Basis prev=palm;
            for(int j=0;j<3;j++){
                int k=first+j;
                const Basis& axis=rest[k].b;
                auto relative=[&](V v){return prev*rest[parent].b.local(v);};
                Basis b{relative(axis.x),relative(axis.y),relative(axis.z)};
                if(thumb){
                    float tuck=lerp(curl,.05f+.331f*curl,relaxed);
                    b=b.turn(palm.x,-oppose[j]*tuck);
                    // A flat brace opens the thumb beside the palm.
                    if(!j&&!hold)b=b.turn(palm.z,side*(.241f*ease(.91f,1.f,open)+.054f*relaxed+.422f*press));
                    b=b.turn(palm.y,(j==0?.359f:-.315f)*side*tuck);
                }else{
                    float splay=(1.48f-digit)*(.052f*(open-.52f)-(.093f-.041f*release)*relaxed);
                    if(!j){
                        const float flat[4]={.513f,.508f,.492f,.495f};
                        float reach=flat[digit]*press+extend*(.964f+.016f*digit);
                        b=b.turn(palm.x,-splay).turn(palm.z,side*reach);
                        float lift=(.361f+.022f*digit)*release;
                        b=b.turn(palm.z,side*lift*(1-press));
                    }
                    float roll=flex[j]*wrap;
                    if(root==rim.hand&&rim.bend>0){
                        // Wrap only joints clear of the far edge. A broad
                        // wall still supports the whole flat glove. On
                        // a narrow rail the first crease can already be
                        // clear while the heel is still bearing weight.
                        auto& base=pose[parent];
                        V pivot=base.p+base.b*rest[parent].b.local(rest[k].p-rest[parent].p);
                        float free=ease(j?-.008f:-.019f,.012f,rim.beyond(pivot));
                        float bend=j==0?.721f:j==1?.981f:.424f;
                        roll+=free*rim.bend*bend*(1.039f-.031f*digit);
                    }
                    b=b.turn(palm.z,-side*roll);
                }
                place(k,parent,b);
                parent=k;
                prev=b;
            }
        }
    }
    void foot(int root,const Posture::Limb& l,V origin,V across,float load){
        V u=norm(l.root-l.joint,Y),v=norm(l.joint-l.end,Y);
        Basis upper=upright(l.bearing,u),lower=follow(upper,v);
        pose[root+Thigh]={l.root-origin,upper};
        pose[root+Shin]={l.joint-origin,lower};
        Basis shoe{norm(cross(l.along,l.normal),across),l.normal,-l.along};
        pose[root+Heel]={l.end-origin,shoe};
        place(root+Toe,root+Heel,shoe.turn(shoe.x,load));
    }
    void sleeve(int root,const Posture::Limb& arm,V origin,Basis torso,float side,bool hold,float press,float extend){
        V shoulder=arm.root-origin;
        V u=norm(arm.root-arm.joint,Y),v=norm(arm.joint-arm.end,Y);
        Basis elbow=upright(arm.bearing,u);
        Basis fore=follow(elbow,v);
        Basis palm=upright(arm.normal*side,-arm.along);
        // Follow the shoulder around the rib cage from the inner end
        // of the collarbone. Keep the neckline on the chest even when
        // one shoulder is reaching forward and the other is dropping.
        V hinge=pose[Ribs].p+torso*(rest[root+Clavicle].p-rest[Ribs].p);
        V span=torso*(rest[root+Upper].p-rest[root+Clavicle].p);
        V target=norm(shoulder-hinge,torso.x*side);
        V axis=cross(span,target);
        float turn=atan2f(len(axis),dot(span,target));
        Basis blade=torso.turn(norm(axis,torso.y),std::min(turn,.732f));
        pose[root+Clavicle]={hinge,blade};
        pose[root+Upper]={shoulder,elbow.turn(u,-arm.twist*.085f)};
        pose[root+Elbow]={shoulder,elbow};
        pose[root+Lower]={arm.joint-origin,fore.turn(v,arm.twist*.16f)};
        pose[root+Cuff]={arm.joint-origin,fore.turn(v,arm.twist*.867f)};
        pose[root+Hand]={arm.end-origin,palm.turn(palm.z,-side*.211f*press)};
        digits(root,side,arm.open,hold,press,extend);
    }
    Skeleton(const Frames& bind,const Posture& p,const Runner& r,float time):rest(bind){
        V spine=norm(p.chest-p.pelvis,p.y);
        // Take the lateral axis from the hip sockets. Rebuilding it
        // perpendicular to the spine discards the drop of the free hip.
        V back=norm(cross(p.waist,lerp(p.balance,spine,.42f)),-p.f);
        Basis belt{p.waist,cross(back,p.waist),back};
        belt=belt.turn(belt.x,p.carriage.z);
        V chestUp=norm(reject(spine,p.shoulders),spine);
        Basis ribs=upright(p.shoulders,norm(lerp(spine,chestUp,.55f)));
        pose[Pelvis]={zero,belt};
        V lumbar=norm(lerp(spine,belt.y,.19f),spine);
        pose[Abdomen]={lumbar*(len(p.chest-p.pelvis)*.457f),upright(p.waist+p.shoulders,lumbar)};
        pose[Ribs]={p.chest-p.pelvis,ribs};
        float look=r.reach.high?r.reachArm*ease(.0f,.163f,r.reach.phase()):0;
        float tilt=lerp(r.ascent*.243f,r.reach.gaze(),look);
        if(r.skid>0){
            float aim=.077f+.121f*r.slideLoad()-.214f*r.slideDrive();
            tilt+=r.slideSeat()*lerp(aim,.112f,r.slideStop());
        }
        V aim=p.headFacing();
        V ear=norm(cross(aim,p.y),p.x);
        // Flex the neck forward from the base, then nod at the skull.
        // The inspection mesh can follow a landing without imposing
        // that rotation on the first-person view.
        V nod=p.carriage;
        float pitch=std::clamp(r.pitch*.64f+tilt-.662f*nod.x,-1.153f,.719f);
        V face=rotate(aim,ear,pitch);
        Basis head{ear,norm(cross(ear,face),p.y),-face};
        head=head.turn(face,nod.y);
        V neck=rotate(norm(p.balance+spine*.42f,p.y),ear,-nod.x);
        V throat=pose[Ribs].p+rotate(spine,ear,-.561f*nod.x)*.077f+ribs.z*.008f;
        if(r.skid>0)head=head.turn(face,r.slideLead*.078f*r.slideSeat());
        if(r.roll>0){
            // Fold from the upper back. Clear the weighted shoulder
            // with the chin before it meets the ground.
            float t=r.rollAge();
            float load=ease(.051f,.276f,t)*ease(1.259f,.837f,t);
            V side=ribs.x*r.kickOff;
            V curl=rotate(spine,ribs.x,-.91f*p.tuck);
            neck=norm(lerp(neck,curl+side*(.161f*p.tuck),load),neck);
            float rise=ease(.787f,.999f,t);
            V skull=rotate(-ribs.z,ribs.x,-1.374f*p.tuck*(1.f-rise)+.35f*rise);
            face=norm(lerp(face,skull-side*(.196f*p.tuck),load),-ribs.z);
            V temple=norm(reject(lerp(ear,ribs.x,load),face),ear);
            head={temple,norm(cross(temple,face),p.y),-face};
            throat=lerp(throat,pose[Ribs].p+neck*.074f,load);
        }
        V hinge=throat+neck*(.122f-.051f*p.tuck)+face*.054f;
        if(p.tuck>0){
            V n=r.floorN;
            float gap=dot(hinge+p.pelvis-r.p-(r.up-n)*radius,n);
            float level=.211f+.023f*ease(.481f,.411f,r.rollAge());
            float need=level-gap;
            hinge+=n*(.5f*(need+sqrtf(need*need+.0011f)));
        }
        pose[Neck]={throat,upright(ribs.x+head.x,hinge-throat)};
        pose[Head]={hinge,head};
        float exert=ease(2,11,r.speed());
        place(Jaw,Head,head.turn(head.x,-(.014f+.047f*exert)*(.72f+.28f*sinf(6.3f*time))));
        float blink=fmodf(time+1.34f,4.82f);
        float close=ease(0,.062f,blink)*ease(.184f,.062f,blink);
        for(int i=0;i<2;i++)place(Lids+i,Head,head.turn(head.x,-.58f*close));
        // Pin the dispatch tag to the bag's blended abdominal frame.
        // The loose end trails in the slipstream and lifts on impact.
        auto& a=pose[Abdomen];
        V waistPin=a.p+a.b*(rest[Tie].p-rest[Abdomen].p);
        V chestPin=pose[Ribs].p+ribs*(rest[Tie].p-rest[Ribs].p);
        float wind=.49f*exert+.156f*r.landing+.078f*sinf(13*time);
        Basis pin=upright(a.b.x+ribs.x,a.b.y+ribs.y);
        pose[Tie]={lerp(waistPin,chestPin,.47f),pin.turn(pin.x,-wind)};
        place(Tail,Tie,pose[Tie].b.turn(pin.y,.196f*sinf(16*time)).turn(pin.x,-.35f*wind));
        for(int i=0;i<2;i++){
            auto& sole=r.soles[i];
            auto& l=p.legs[i];
            float tip=asinf(std::clamp(-dot(l.along,sole.normal),0.f,.77f));
            float load=sole.surface==Support::Floor?sole.weight*tip:0.f;
            if(i==(r.kickOff>0)&&r.takeoff.sole.fixed){
                float roll=asinf(std::clamp(-dot(l.along,r.takeoff.sole.normal),0.f,.842f));
                load=std::max(load,r.takeoffLoad()*roll);
            }
            if(r.reach.left>0&&r.reach.high&&i==(r.reach.lead>0)&&len2(r.reach.stepOn)>.001f){
                float roll=asinf(std::clamp(-dot(l.along,r.reach.normal),0.f,.878f));
                load=std::max(load,roll*ease(.68f,r.reach.plantTime(),r.reach.phase()));
            }
            // A braking stride can open the lock before the shoe has
            // actually cleared the pavement. Keep the forefoot flexed
            // until the ball and the tip have both passed the ground.
            bool leaving=r.leap.active&&r.takeoff.sole.fixed&&r.takeoff.age<r.takeoff.lift+.136f;
            if((r.grounded||leaving)&&r.skid<.466f&&r.roll<=0&&!r.seat.active&&r.reach.left<=0){
                V n=leaving?r.takeoff.sole.normal:r.floorN;
                V ball=l.end-l.normal*Posture::sole+l.along*.148f;
                float gap=leaving?dot(ball-r.takeoff.sole.at,n):dot(ball-r.p-r.up*radius,n)+radius;
                float roll=asinf(std::clamp(-dot(l.along,n),0.f,.846f));
                load=std::max(load,roll*ease(.082f,.004f,gap));
            }
            if(r.verticalJump.phase==Runner::StandingJump::Flight){
                float t=r.verticalJump.time;
                float hinge=asinf(std::clamp(-dot(l.along,r.up),0.f,.846f));
                float span=r.verticalJump.duration/Runner::StandingJump::air;
                float rise=Runner::StandingJump::arc(t)*sq(span);
                load=std::max(load,hinge*ease(.128f,.014f,rise));
            }
            foot(start(i),l,p.pelvis,belt.x,std::max(load,l.forefoot));
            auto& hand=r.palms[i];
            auto& arm=p.arms[i];
            bool holding=r.grip.active&&(r.grip.overhead||i==(r.grip.hand>0));
            float extend=0;
            if(r.reach.crossing>0&&hand.surface==Support::Ledge&&i==(r.reach.lead>0)){
                VaultStroke stroke(r);
                float pitch=atan2f(-dot(arm.along,stroke.up),dot(arm.along,stroke.forward));
                contact[i]=r.reach.contact()*ease(.69f,.986f,arm.open);
                extend=stroke.knuckle(pitch)*contact[i];
                if(contact[i]>0){
                    rim.hand=start(i);
                    rim.axis=stroke.forward;
                    rim.edge=r.reach.lip()-p.pelvis+rim.axis*r.reach.depth;
                    float t=r.reach.handTime();
                    rim.bend=contact[i]*ease(-.137f,.096f,t)*ease(.681f,.294f,t)*ease(1.318f,.284f,pitch);
                }
            }else if(r.roll>0){
                contact[i]=RollMotion::palmLoad(r.rollAge(),i==(r.kickOff>0))*
                           ease(.66f,.972f,dot(arm.normal,r.floorN));
            }else if(r.slidePalm()>.49f&&r.grounded&&i==(r.slideLead<0)){
                contact[i]=ease(.492f,.883f,r.slidePalm())*ease(.71f,.987f,dot(arm.normal,r.floorN));
            }else if(!holding&&hand.surface!=Support::None&&hand.weight>.001f){
                float height=dot(arm.end-hand.at,hand.normal);
                contact[i]=hand.weight*ease(.762f,.987f,dot(arm.normal,hand.normal))*
                           ease(.146f,.052f,fabsf(height))*ease(.69f,.99f,arm.open);
            }
            sleeve(start(i),arm,p.pelvis,ribs,i?1.f:-1.f,holding,contact[i],extend);
        }
    }
};

} // namespace gs
