#pragma once
#include "runner.hpp"

namespace gs {

// A physical rig shared by the first-person mesh, its shadow and the
// inspection camera. The camera has its own damped path through a catch.
struct Posture {
    struct Limb {
        V root{},joint{},end{},along{},normal{};
        V bearing=X;
        float open=1,twist=0;
        // Transport the previous bend plane when a limb changes direction.
        // Projecting a nearly straight knee onto the new target can put
        // the knee on the opposite side of the hip in a single step.
        static V carry(V v,V from,V to){
            V axis=cross(from,to);
            if(len2(axis)>.0000002f)v=rotate(v,norm(axis),atan2f(len(axis),dot(from,to)));
            return norm(reject(v,to),Basis::along(to).x);
        }
        static float yaw(V from,V to,V around){
            return atan2f(dot(cross(from,to),around),dot(from,to));
        }
        void orient(V across,int side,const Limb* previous=nullptr){
            V u=norm(root-joint,Y),v=norm(joint-end,Y);
            V axis=!side?cross(v,u):cross(u,v);
            V neutral=norm(reject(across,u),Basis::along(u).x);
            V to=norm(axis,neutral);
            // The minimal rotation from the torso to the arm changes
            // branch overhead. Follow the elbow through the catch.
            axis=rotate(neutral,u,yaw(neutral,to,u)*ease(.026f,.238f,len(axis)));
            if(previous){
                V before=carry(previous->bearing,norm(previous->root-previous->joint,Y),u);
                axis=rotate(before,u,std::clamp(yaw(before,axis,u),-.205f,.205f));
            }
            bearing=axis;
            if(side){
                V lower=carry(axis,u,v);
                V hand=carry(normal*float(side),-along,v);
                float goal=yaw(lower,hand,v);
                if(previous){
                    float d=std::remainder(goal-previous->twist,tau);
                    goal=previous->twist+std::clamp(d,-.203f,.203f);
                }
                twist=std::clamp(goal,-1.978f,1.978f);
            }
        }
        void aim(V direction,V back){
            along=norm(direction,along);
            normal=norm(reject(back,along),Basis::along(along).y);
        }
        void toward(V p,V direction,V back,float weight){
            end=lerp(end,p,weight);
            aim(lerp(along,direction,weight),lerp(normal,back,weight));
        }
        void bend(V pole,float upper,float lower){
            // Keep the hinge off the singularity at full extension.
            V d=end-root;
            float span=std::clamp(len(d),fabsf(upper-lower)+.062f,upper+lower-.003f);
            end=root+norm(d,-Y)*span;
            joint=hinge(root,end,pole,upper,lower);
        }
    };
    std::array<Limb,2> arms{},legs{};
    V pelvis{},chest{},waist{},shoulders{},f{},x{},y{},balance{};
    float tuck=0;
    static constexpr float thigh=.459f,shin=.452f,humerus=.326f,forearm=.309f;
    static constexpr float sole=.094f,palm=.040f;

    // During recovery the thigh starts coming forward while the heel is
    // still rising. Interpolate the two bone angles independently, then
    // meet the stance at its true speed and height on the next tread.
    struct Swing {float time,hip,shank,shoe;};
    static V recovery(float u){
        constexpr Swing gait[]={
            {-.10f,  5, -27,-13},
            {0,    -18, -45,-46},
            {.083f,-22, -78,-69},
            {.165f,-14,-111,-84},
            {.24f,   0,-131,-88},
            {.345f, 24,-111,-68},
            {.447f, 46, -83,-43},
            {.559f, 62, -53,-25},
            {.673f, 69, -17,-11},
            {.785f, 64,  13,  1},
            {.867f, 55,  21,  5},
            {.93f,  44,  20,  3},
            {1,     31,   6,  0},
            {1.12f,  9, -23, -3}
        };
        auto angles=[](Swing p){return V{p.hip,p.shank,p.shoe}*rad;};
        for(int i=2;i<int(std::size(gait))-1;i++)if(u<=gait[i].time){
            auto a=gait[i-2],b=gait[i-1],c=gait[i],d=gait[i+1];
            float dt=c.time-b.time,t=sat((u-b.time)/dt);
            V start=(angles(c)-angles(a))/(c.time-a.time);
            V finish=(angles(d)-angles(b))/(d.time-b.time);
            return lerp(angles(b),angles(c),smooth(t))+(start*(1-t)-finish*t)*(t*(1-t)*dt);
        }
        return angles(gait[std::size(gait)-2]);
    }
    void step(const Runner& r,Scene scene,const Footfall& path,int i,float side,float run,float duck){
        Limb& l=legs[i];
        float t=r.footPhase(side),stride=r.strideLength();
        float u=sat((t-path.stance)/(1.f-path.stance));
        float power=ease(.86f,11.8f,r.speed())*(1.f-.64f*duck);
        float pressure=ease(path.stance*.39f,path.stance,t);
        V angles=recovery(u);
        float travel=thigh*sinf(angles.x)+shin*sinf(angles.y);
        float rise=.858f-thigh*cosf(angles.x)-shin*cosf(angles.y);
        float reach=path.front-stride*(u>.58f?t-1.f:t);
        float height=0, pitch=-.812f*pressure;
        // For short steps keep the swing low. At speed the free ankle
        // passes under the hip, then reaches before sweeping back to land.
        if(t>=path.stance){
            float pace=lerp(.55f,1.f,power);
            float toe=-.812f*lerp(.47f,1.f,power);
            float offset=.148f*(1.f-cosf(toe))-sole*sinf(toe);
            float toeHeight=.148f*-sinf(toe)+sole*(cosf(toe)-1.f);
            float release=ease(0,.093f,u);
            float plant=ease(.843f,1.f,u);
            V horizontal=norm(reject(path.travel,y),f);
            float drive=dot(l.root-r.p,horizontal)+travel*pace;
            float heel=path.front-stride*path.stance+offset;
            reach=lerp(heel-stride*std::min(u,.074f)*.514f,drive,release);
            float above=(dot(l.root-r.p,y)-sole-.858f+rise)*lerp(.236f,1.f,power);
            height=lerp(toeHeight+u*1.963f,above,release);
            float toGround=(1.f-u)*(1.f-path.stance);
            reach=lerp(reach,path.front+stride*toGround,plant);
            height=lerp(height,.251f*toGround,plant);
            pitch=angles.z;
        }
        V stance=r.p+x*(side*(.121f+duck*.058f))+f*(side*.054f-.009f*duck);
        V stepping=path.position(r,(path.front-reach)/stride,side);
        // Crossing a slope boundary changes the predicted tread instantly.
        // The raised heel travels relative to the hip until the next strike.
        float free=ease(0,.147f,u)*ease(1.f,.559f,u);
        stepping+=(norm(reject(path.travel,y),f)-path.travel)*(reach*free);
        V base=lerp(stance,stepping,run);
        V n=y,forward=norm(lerp(f,r.gait,.34f*run)+x*(side*(.114f-.062f*run+.158f*duck)),f);
        if(r.grounded&&!r.slide){
            float weight=1.f-run*ease(path.stance,path.stance+.087f,t)*ease(.995f,.833f,t);
            auto& lock=r.soles[i];
            bool supporting=lock.surface==Support::Floor&&lock.fixed&&lock.weight>.001f;
            if(weight>.001f&&(!supporting||lock.weight<.999f)){
                auto hit=Footfall::ground(scene,base,y);
                if(hit){
                    V surface=hit.hit->treadAt(hit.point);
                    base+=y*(dot(surface-base,y)*weight);
                    V ground=hit.hit->stairs()?hit.hit->localUp:hit.normal;
                    n=norm(lerp(n,ground,weight),y);
                }
            }
            if(supporting){
                base=lerp(base,lock.at,lock.weight);
                n=norm(lerp(n,lock.normal,lock.weight),y);
                forward=norm(lerp(forward,lock.along,lock.weight),f);
            }
        }
        forward=norm(reject(forward,n),f);
        V across=norm(cross(forward,n),x);
        pitch*=run*lerp(.47f,1.f,power);
        V shoe=rotate(forward,across,pitch),soleN=rotate(n,across,pitch);
        V heel=base+n*sole+y*(height*run);
        if(t<path.stance){
            V pivot=base+forward*.148f;
            heel=pivot-shoe*.148f+soleN*sole;
        }
        float d=dot(l.root-heel,y),fold=fabsf(dot(l.root-heel,f));
        float bend=.064f+.171f*ease(.411f,.016f,fold);
        heel-=y*std::max(0.f,bend-d);
        l.end=heel;
        l.aim(shoe,soleN);
    }
    struct Transfer {
        float grip,load,gap,progress,side,step;
        explicit Transfer(const Runner& r){
            gap=dot(r.reach.hand-r.p,r.reach.dir);
            progress=r.reach.phase();
            grip=r.reachArm;
            load=r.reach.high?grip*ease(.05f,.56f,progress)*ease(1.15f,.67f,progress):
                ease(.08f,.9f,grip)*ease(2.12f,.29f,gap)*ease(-1.59f,-.26f,gap);
            side=r.reach.high?0.f:r.reach.lead;
            step=r.spring>0?1.f:(r.reach.spring?ease(.035f,.076f,r.held):0.f);
        }
    };
    void spine(const Runner& r,const Footfall& path,const Transfer& a,float run,float air,float crouch,float clock){
        const float idle=ease(.41f,1.5f,-r.pitch),breath=.005f*sinf(2.26f*clock);
        const float pump=cosf(r.stride+1.265f)*run,side=cosf(r.stride-.55f)*run;
        const float slope=path.rise*run;
        const float bank=std::clamp(r.turnLean*.58f,-.18f,.18f);
        float h=.994f-.419f*crouch-.191f*r.skid-.173f*r.landing-.102f*r.pushOff
            +run*(-.054f-.031f*cosf(2.f*r.stride-1.016f))-.056f*air-.053f*ease(.014f,.43f,slope);
        float shift=.013f*(1.f-run)*sinf(.88f*clock+.75f)+.014f*side;
        pelvis=r.p+y*h-f*(.029f+.025f*idle+.046f*run+.156f*crouch)+x*shift;
        V spine=y+f*(.048f+.183f*run+.409f*r.pushOff+.267f*slope+.507f*crouch-.89f*r.skid+.019f*idle+.116f*air)+x*(bank-.66f*shift);
        float launch=r.kickOff*air*(1.f-r.swing)*ease(.834f,.075f,r.airTime);
        spine-=f*(.197f*r.landingSoon-.274f*r.landing);
        spine+=r.wallN*(.585f*fabsf(r.lean));
        pelvis+=r.wallN*(.091f*fabsf(r.lean));
        if(r.skid>.001f){
            V seat=r.p+y*.229f-f*.167f+x*.04f;
            pelvis=lerp(pelvis,seat,r.skid);
            spine=lerp(spine,y-f*.571f-x*.147f,r.skid);
        }
        if(r.ascent>.002f){
            pelvis+=r.scramble.out*(.1f*r.ascent);
            spine-=r.scramble.out*(.46f*r.ascent);
        }
        float twist=-.216f*pump+.263f*launch+.218f*r.twist+.124f*r.lean+.018f*(1-run)*sinf(1.22f*clock);
        if(a.grip>.001f){
            // The trailing hip and the free knee go round the supporting
            // arm. Keep the shoulder less than one arm above the coping.
            V leave=r.reach.dir;
            float k=a.load;
            V anchor=r.reach.hand;

            if(r.reach.high){
                // The collision capsule clears the lip early. While the
                // hands are loaded the sternum travels around the edge.
                float over=ease(.205f,.786f,a.progress);
                float lift=dot(r.p-anchor,y);
                float t=a.progress;
                float above=r.reach.hips(t);
                V out=-norm(reject(cross(y,r.reach.edge),y),leave);
                float brace=ease(.857f,.389f,t);
                V seat=r.p-leave*(.131f+.051f*over)+y*(above-lift);
                seat+=out*(.059f*brace);
                seat+=x*(.076f*r.reach.lead*ease(.43f,.68f,t));
                float pull=ease(.02f,.883f,a.grip)*ease(1.105f,.821f,a.progress);
                pelvis=lerp(pelvis,seat,pull);
                spine=lerp(spine,leave*(.267f+.875f*over)+y*.691f,pull);
                twist-=r.reach.lead*.236f*pull*ease(.19f,.806f,t);
            }else{
                // Shift the centre of mass across the outside of the hand.
                // The arm takes the load as the chest rolls onto its side.
                float rise=dot(r.reach.from-anchor,y)+.939f;
                float arc=lerp(rise,.454f,ease(.012f,.773f,a.progress));
                arc+=.223f*ease(.065f,-1.04f,a.gap);
                arc+=.081f*a.step*ease(.08f,.69f,a.progress);
                float push=ease(.002f,.723f,a.grip)*ease(-1.69f,-.55f,a.gap);
                if(r.spring>0){
                    // Once the takeoff foot extends, the hip rises with
                    // the body. Reusing the rail height pins it in place.
                    float t=ease(.31f,.153f,r.spring);
                    arc=dot(r.p-anchor,y)+.403f;
                    push=1.f-t;
                }
                pelvis+=y*((arc+dot(anchor-pelvis,y))*push);
                pelvis+=(-x*(lerp(.404f,.237f,a.step)*a.side)-leave*.036f)*k;
                spine=lerp(spine,x*((.696f-.171f*a.step)*a.side)+leave*(.662f+.132f*a.step)+y*.349f,k);
                twist-=a.side*.131f*k;
            }
        }
        if(r.swing>.01f){
            V to=r.grip.pivot-pelvis;
            if(r.grip.overhead){
                float k=r.swing;
                V radial=norm(r.grip.along*sinf(r.grip.angle)-y*cosf(r.grip.angle),-y);
                V seat=r.grip.pivot+radial*1.085f;
                if(!r.grip.active)seat=pelvis+limit(seat-pelvis,.175f);
                pelvis=lerp(pelvis,seat,k);
                spine=lerp(spine,-radial,k);
            }else spine=lerp(spine,y+norm(to,y)*.65f,r.swing);
        }
        spine=norm(spine,y);
        chest=pelvis+spine*(.488f+breath-.03f*crouch);
        waist=norm(reject(rotate(x,y,.125f*pump-.114f*launch),spine),x);
        shoulders=norm(reject(rotate(x,y,twist),spine),x);
        // Share an overextended stance with the pelvis. This occurs when
        // the toe is still one riser below us or on the outside of a turn.
        for(int i=0;i<2;i++){
            const auto& lock=r.soles[i];
            if(!lock.fixed||lock.surface!=Support::Floor)continue;
            V hip=pelvis+waist*(i?.095f:-.095f);
            V to=hip-lock.at;
            float press=ease(.27f,.47f,dot(to,lock.along));
            V axis=norm(cross(lock.along,lock.normal),x);
            V ankle=lock.along*.148f+rotate(lock.normal*sole-lock.along*.148f,axis,-1.148f*press);
            V excess=to-ankle;
            float take=std::min(.161f,std::max(0.f,len(excess)-(thigh+shin-.012f)));
            V adjust=norm(excess,y)*(take*lock.weight);
            pelvis-=adjust;
            chest-=adjust*.62f;
        }
        // Keep the upper body clear until the chin has passed the edge.
        // A runner can pivot about the feet and move the hips backwards
        // before loading a hand. Translating the head alone breaks the neck.
        if(r.scramble.active||(r.reach.high&&r.reach.left>0)){
            V out=r.scramble.active?r.scramble.out:norm(cross(r.reach.edge,r.reach.normal),-f);
            V lip=r.scramble.active?r.scramble.contact:r.reach.lip();
            float under=r.scramble.active?1.f:ease(.103f,-.023f,dot(chest-lip,y));
            V away=out*(under*std::max(0.f,.291f-dot(chest-lip,out)));
            chest+=away;
            pelvis+=away;
        }
        // Only an actual roof constrains the crown. Eye height includes
        // camera damping and must not drive the hips down on every stride.
        if(r.clearance<height-.003f){
            float excess=std::max(0.f,dot(chest-r.p,y)+.328f-r.clearance);
            chest-=y*excess;pelvis-=y*excess;
        }
    }
    void leg(const Runner& r,Scene scene,const Footfall& path,const Transfer& a,int i,
             float run,float air,float duck){
        Limb& l=legs[i];
        float side=i?1.f:-1.f,t=r.footPhase(side);
        l.root=pelvis+waist*(side*.095f);
        step(r,scene,path,i,side,run,duck);
        // Keep the ankle target through residual slide, air and vault
        // motion. Only the unloaded leg should follow those poses.
        const V ankle=l.end,shoe=l.along,normal=l.normal;
        V legPole=f+x*side*(.114f+.43f*duck);
        if(air>.001f){
            // A running jump opens from one knee. The second heel stays
            // high, comes through at the apex and unfolds before impact.
            float liftOff=ease(-3.8f,7.6f,dot(r.v,y));
            float lead=-r.kickOff*side;
            float gather=std::max(r.landingSoon,.644f*ease(-7,-19,dot(r.v,y)));
            float swing=ease(.094f,.549f,r.airTime);
            float wind=ease(.021f,.196f,r.airTime)*ease(.545f,.193f,r.airTime)*
                       ease(-.89f,4.23f,dot(r.v,y));
            float split=lerp(.375f,.203f,swing)*lerp(.22f,1.f,ease(0,7,r.speed()));
            float d=lead*split+.192f*swing-.093f*liftOff;
            float lift=.265f+.192f*liftOff+lead*.071f+.061f*sinf(6*r.airTime+lead);
            // Recover the trailing heel first, then bring both feet
            // through under the pelvis to prepare for the landing.
            d+=lead*.113f*wind;
            lift+=wind*(lead>0?.061f:.157f);
            d=lerp(d,lead*.165f+.057f,gather);
            lift=lerp(lift,lead>0?.105f:.267f,gather);
            V ankle=r.p+y*lift+x*side*(.129f+.039f*swing)+f*d;
            float angle=(-.648f+lead*.433f+.282f*swing+(lead<0?-.397f:.192f)*wind)*(1.f-gather);
            l.toward(ankle,rotate(f,x,angle),rotate(y,x,angle),air);
        }
        if(a.grip>.001f){
            float ahead=side*r.reach.lead;
            if(r.reach.high){
                float t=a.progress,shift=ahead>0?0.f:.136f;
                float step=ease(.253f+shift,.651f+shift,t);
                float over=ease(.656f+shift,.831f+shift,t);
                V lip=r.reach.hand+r.reach.edge*(side*(.147f+.045f*step));
                V plant=lip-r.reach.dir*.252f-y*(ahead>0?1.179f:1.606f);
                // Lead the fold with the knee. The foot comes up behind
                // the hip and only crosses the coping after it clears.
                V tuck=pelvis+x*side*(.132f+.071f*step)-y*(.55f-.225f*step);
                tuck+=r.reach.dir*(.208f-.394f*step);
                float gap=dot(lip-tuck,r.reach.dir);
                tuck-=r.reach.dir*std::max(.361f-gap,0.f);
                float lift=dot(tuck-lip,y);
                tuck+=y*(std::max(.176f-lift,0.f)*ease(.546f+shift,.746f+shift,t));
                V onto=lip+y*.11f+r.reach.dir*(ahead>0?.282f:.056f);
                V ankle=lerp(tuck,plant,.786f*ease(.01f,.26f,t)*(1.f-step));
                ankle=lerp(ankle,onto,over);
                float tip=lerp(1.286f,-.459f,step)-.26f*step*(1.f-step);
                tip*=ease(.531f+shift,.68f+shift,t)*-1.f+1.f;
                float press=a.grip*ease(1.006f,.891f,t);
                l.toward(ankle,rotate(r.reach.dir,r.reach.edge,tip),rotate(y,r.reach.edge,tip),press);
                legPole+=x*side*(press*(.57f-.326f*over));
                legPole+=y*step*(1.084f-.85f*over);
            }else{
                // Lead with the far knee. Switch legs past the rail and
                // send the near foot underneath the body for the landing.
                float pass=ease(.399f,-.946f,a.gap);
                float fly=ease(2.12f,.614f,a.gap)*ease(-1.84f,-.538f,a.gap)*ease(.0f,.83f,a.grip);
                float out=ahead<0?.433f:.297f;
                float kick=ahead<0?lerp(.094f,-.542f,pass):lerp(-.53f,.319f,pass);
                float drop=ahead<0?lerp(.049f,.131f,pass):lerp(.21f,.527f,pass);
                V ankle=l.root-x*(a.side*out*(1.f-.64f*pass))-y*drop+r.reach.dir*kick;
                V toe=f-y*(ahead>0?.762f:.49f)-x*(.45f*a.side);
                V soleUp=y-x*(a.side*(ahead>0?.675f:.978f)*(1-pass));
                if(a.step>0){
                    float gather=ease(1.76f,.447f,a.gap)*a.step;
                    if(ahead<0){
                        V brace=r.reach.hand+r.reach.edge*side*.197f+y*.099f-r.reach.dir*.087f;
                        brace+=y*(.133f*ease(.319f,.882f,a.gap));
                        ankle=lerp(ankle,brace,gather);
                        toe=lerp(toe,r.reach.dir,gather);
                        soleUp=lerp(soleUp,y,gather);
                    }else{
                        // The unweighted knee passes the planted foot.
                        float drive=ease(.72f,-.578f,a.gap);
                        ankle=lerp(ankle,l.root-y*.271f+x*(side*.136f)+r.reach.dir*lerp(-.42f,.376f,drive),gather);
                    }
                }
                l.toward(ankle,toe,soleUp,fly);
                legPole=lerp(legPole,-x*(a.side*.961f*(1-a.step))+f*.981f+y*(ahead>0?.02f:.31f),fly);
            }
        }
        if(r.spring>0&&side!=r.reach.lead){
            float pressure=ease(.208f,.281f,r.spring);
            float tip=-1.133f*ease(.308f,.251f,r.spring);
            V pivot=r.reach.hand+r.reach.edge*side*.197f+r.reach.dir*.061f;
            V toe=rotate(r.reach.dir,r.reach.edge,tip);
            V n=rotate(y,r.reach.edge,tip);
            l.toward(pivot+n*sole-toe*.148f,toe,n,pressure);
        }
        if(r.skid>.001f){
            V skid=r.p+y*(side>0?.127f:.115f)+f*(side>0?.683f:.252f)+x*side*(side>0?.152f:.278f);
            float heel=side>0?1.078f:.566f;
            l.toward(skid,rotate(f,x,heel),rotate(y,x,heel),r.skid);
            legPole+=x*side*(side>0?.126f:.773f)*r.skid;
        }
        if(fabsf(r.lean)>.001f){
            V n=r.wallN;
            V high=norm(reject(y,n),y);
            V along=norm(cross(high,n))*sign(dot(cross(high,n),f));
            // Recover behind the hip, drive the knee, then open the lower
            // leg before the next plant. The outside shoe has farther to go.
            float peel=ease(.143f,.47f,t)*ease(1.f,.68f,t);
            float chamber=ease(.22f,.514f,t)*ease(.939f,.615f,t);
            bool inside=r.lean*side>0;
            float forward=.363f-std::min(.996f,t*4.83f)+1.169f*ease(.316f,.833f,t)
                         -.173f*ease(.88f,1.f,t);
            float lift=(inside?.404f:.297f)+.382f*chamber+.071f*ease(.53f,.705f,t)*ease(1,.862f,t);
            V contact=r.p+along*forward+high*lift;
            float clearance=sole+peel*(inside?.284f:.548f);
            contact+=n*(clearance-dot(contact-r.wallPoint,n));
            float w=sat(fabsf(r.lean)*1.32f);
            if(r.grounded)w*=1.f-r.soles[i].weight;
            V toe=norm(along+high*.19f);
            toe=rotate(toe,n,-r.wallSide*.93f*chamber);
            l.toward(contact,toe,lerp(n,high,peel*.67f),w);
            legPole+=n*((.39f+.22f*chamber)*w)+high*(.31f*chamber*w);
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float trail=side*sinf(r.scramble.age*19.51f);
            V toe=l.root-y*(.367f+.195f*trail)+x*side*.103f;
            toe+=out*(.134f+.17f*std::max(-trail,0.f)-dot(toe-r.scramble.contact,out));
            l.toward(toe,y,out,r.ascent);
            legPole+=x*(side*1.82f*r.ascent);
        }
        if(r.swing>.001f){
            V sweep=r.grip.overhead?r.grip.along:f;
            float extend=r.grip.overhead?ease(-.48f,.676f,r.grip.angle):.2f;
            float lead=-r.kickOff*side;
            float level=lerp(.444f-.162f*lead,.458f+.061f*lead,extend);
            float scissor=lerp(.312f*lead-.17f,.547f+.194f*lead,extend);
            V tuck=l.root+x*side*.066f+sweep*scissor-y*level;
            float pitch=lerp(-.855f+.497f*lead,-.081f+.125f*lead,extend);
            l.toward(tuck,rotate(sweep,x,pitch),rotate(y,x,pitch),r.swing);
        }
        auto& pad=r.soles[i];
        if(pad.weight>0&&(pad.surface==Support::Wall||pad.surface==Support::Climb)){
            V point=pad.at+pad.normal*sole;
            l.toward(point,pad.along,pad.normal,pad.weight);
        }
        V sagittal=norm(cross(x,l.end-l.root),f);
        float lateral=sat(a.load+r.ascent+fabsf(r.lean));
        V hingePole=norm(lerp(sagittal+x*(side*.084f),legPole,lateral),f);
        if(dot(l.end-l.root,y)>-.14f)
            hingePole+=x*(side*ease(-.14f,.18f,dot(l.end-l.root,y))*(r.reach.high?.24f:.596f));
        if(r.grounded&&pad.surface==Support::Floor&&pad.fixed&&pad.weight>.01f){
            l.toward(ankle,shoe,normal,pad.weight);
            // Follow through to the ground on the landing foot while the
            // free leg is still finishing its flight.
            float load=pad.weight*ease(.061f,.117f,r.strike);
            l.toward(pad.at+pad.normal*sole,pad.along,pad.normal,load);
            // An accelerating stride can reach toe-off before the regular
            // cycle. Roll farther onto the ball until the knee can extend.
            V pivot=pad.at+pad.along*.148f;
            float reach=thigh+shin-.004f;
            if(pad.weight>.999f&&len2(l.end-l.root)>sq(reach)){
                V axis=norm(cross(pad.along,pad.normal),x);
                float lo=0,hi=1.22f;
                for(int k=0;k<8;k++){
                    float angle=(lo+hi)*.5f;
                    V ankle=pivot+rotate(pad.normal*sole-pad.along*.148f,axis,-angle);
                    if(len2(ankle-l.root)>sq(reach))lo=angle;else hi=angle;
                }
                l.aim(rotate(pad.along,axis,-hi),rotate(pad.normal,axis,-hi));
                l.end=pivot+l.normal*sole-l.along*.148f;
            }
        }
        l.bend(hingePole,thigh,shin);
    }
    void arm(const Runner& r,Scene scene,const Transfer& a,int i,float run,float air,float crouch,float clock){
        Limb& l=arms[i];
        float side=i?1.f:-1.f;
        // The elbow goes back before the wrist. A little less sweep on
        // the front stroke leaves space for looking into a turn.
        float beat=r.stride+1.256f+(i?.026f:-.026f);
        float reversal=side*sinf(beat);
        float pump=-cosf(beat)*side,lead=std::max(0.f,pump);
        float breath=.006f*sinf(2.12f*clock+side*.863f);
        l.root=chest+shoulders*(side*.193f)+y*(breath+run*.012f*lead);
        const float breathCycle=sinf(2.633f*clock+side*.239f);
        const float drive=r.pushOff;
        const float sweep=.939f+.122f*drive+.03f*breathCycle+.019f*side;
        float angle=-.318f+pump*sweep-.053f*reversal*lead;
        V upper=norm(f*sinf(angle)-y*cosf(angle)+x*side*(.082f+.115f*std::max(-pump,0.f)))*humerus;
        float lag=-cosf(beat-.294f)*side;
        float fold=angle+1.512f+lag*.286f+lead*(.136f-.108f*drive)-.039f*reversal;
        float inward=.099f+lead*(.23f+.052f*drive+.041f*breathCycle)+.053f*reversal;
        V lower=norm(f*sinf(fold)-y*cosf(fold)-x*side*inward);
        V hang=l.root+f*(.048f+.016f*side+breath)+x*side*(.062f+breath)-y*(.615f-.002f*side);
        l.end=lerp(hang,l.root+upper+lower*forearm,run);
        // The hand lags the lower arm, uncurls while coming forward
        // and pronates as it drops. Idle fingers fall towards the thigh.
        V wrist=lower+f*(.105f+.104f*reversal)+x*side*(.132f+.048f*reversal)-y*(.141f*lead);
        V back=x*side+f*(.21f-.817f*run)+y*run*(.406f+.231f*reversal);
        l.aim(lerp(-y+f*.093f-x*side*.016f,wrist,run),back);
        float release=ease(1.28f,8.7f,r.speed())*(.5f+.5f*lag);
        float loose=.573f+.138f*release+.046f*breathCycle-.114f*drive;
        l.open=lerp(.814f+breath*2.1f,loose,run);
        V pole=-f*.91f+x*side*.32f-y*.45f;
        float press=0;
        float freeRun=ease(0,.963f,run)*(1-air);
        if(air>.001f){
            float rise=ease(-4.6f,7.4f,dot(r.v,y));
            float split=r.kickOff*side;
            float fall=ease(-3.f,-13.f,dot(r.v,y));
            float gather=r.landingSoon;
            float lead=split*lerp(.277f,.404f,rise)*ease(.98f,.239f,r.airTime);
            float fan=.113f+.216f*(1.f-rise)+.139f*fall;
            float surge=ease(.019f,.163f,r.airTime)*ease(.414f,.189f,r.airTime)*rise;
            float fore=.061f+lead+.062f*fall+(split>0?-.082f:-.123f)*surge;
            float high=-.305f+.254f*rise+.201f*split*rise+.32f*fall;
            high+=surge*(split>0?.128f:-.034f);
            V spread=l.root+x*side*fan+f*fore+y*high;
            V arrive=l.root+x*side*(.273f-split*.077f)+f*(.094f+.176f*split)-y*(.267f-.071f*split);
            V reach=lerp(spread,arrive,gather);
            V fingers=f*(.46f+lead)+x*side*(fan-.27f)+y*(high+lead-.088f+surge*.168f);
            V n=lerp(x*side+y*.116f,y+x*side*.412f,sat(1.f-rise+gather));
            l.toward(reach,fingers,n,air);
            l.open=lerp(l.open,.734f+.141f*fall+.106f*gather,air);
            pole=lerp(pole,-f*.78f-y*.744f+x*side*.374f,air);
        }
        if(crouch>.001f){
            V low=l.root+f*(.337f+side*.061f)+x*side*.236f-y*.26f;
            V brace=r.p-f*.516f+x*side*.443f+y*.052f;
            if(side<0)low=lerp(low,brace,r.skid);
            else low+=f*(.11f*r.skid)+y*(.163f*r.skid);
            l.toward(low,f-x*side*.21f-y*.28f,y+x*side*.31f,crouch);
            l.open=lerp(l.open,.73f,crouch);
            if(side<0){
                l.aim(lerp(l.along,f-x*.334f,r.skid),lerp(l.normal,y,r.skid));
                pole=lerp(pole,-f*.267f-x*.531f,r.skid);
                press=r.skid;
                l.open=lerp(l.open,1,r.skid);
            }
        }
        // Counterbalance the leg drive with the free arm. The other arm
        // follows the wall and takes weight independently at each push.
        if(r.lean*side<-.001f){
            float w=sat(fabsf(r.lean)*1.27f);
            V n=r.wallN,along=norm(reject(f,n),f);
            float swing=-cosf(r.stride+.72f)*side;
            V balance=l.root+n*(.221f-.106f*swing)+along*(.066f+.423f*swing)
                      -y*(.208f-.255f*swing-.047f*lead);
            l.toward(balance,along*(.533f+.398f*swing)+n*(.114f-.272f*swing)+y*(.759f*swing-.175f),
                     n+y*(.523f-.419f*swing),w);
            pole=lerp(pole,n*.263f-along*.691f-y*.677f,w);
            l.open=lerp(l.open,.649f-.095f*swing,w);
        }
        auto& hand=r.palms[i];
        if(r.lean*side>.001f){
            float w=sat(fabsf(r.lean)*1.33f);
            V n=r.wallN,along=norm(reject(f,n),f);
            float time=fmodf(r.wallTime,.268f);
            float cycle=ease(.061f,.223f,time);
            float lift=ease(.042f,.113f,time)*ease(.258f,.178f,time);
            V touch=l.root+along*(-.083f+cycle*.448f)-y*(.039f+.148f*lift);
            touch+=n*(.048f+lift*.146f-dot(touch-r.wallPoint,n));
            l.toward(touch,along+y*.45f,n,w);
            l.open=lerp(l.open,1,w);
            pole+=n*(w*.79f);press=w;
        }
        if(r.ascent>.001f){
            V out=r.scramble.out;
            float step=sinf(r.scramble.age*19.51f)*side;
            V touch=l.root+y*(.246f+.19f*step)+x*side*.099f;
            touch+=out*(.056f-dot(touch-r.scramble.contact,out));
            l.toward(touch,y+x*side*.126f,out,r.ascent);
            l.open=lerp(l.open,.98f,r.ascent);
            pole+=x*side*(.617f*r.ascent);
            press=std::max(press,r.ascent);
        }
        if(hand.weight>.001f&&(hand.surface==Support::Climb||hand.surface==Support::Wall)){
            V point=hand.at+hand.normal*palm-hand.along*.061f;
            V d=point-l.root;
            // The collarbone follows a high or receding brace. Keep the
            // palm fixed without lengthening either segment of the arm.
            l.root+=limit(d-limit(d,.607f),.088f)*hand.weight;
            l.toward(point,hand.along,hand.normal,hand.weight);
            l.open=lerp(l.open,1,hand.weight);
            pole=lerp(pole,norm(pole-hand.along*1.84f,pole),hand.weight);
            press=std::max(press,hand.weight);
        }
        if(a.grip>.001f){
            float w=a.grip;
            bool plant=(r.reach.high||side==r.reach.lead)&&hand.surface==Support::Ledge;
            if(plant){
                V at=hand.at+hand.normal*palm-hand.along*.061f;
                float away=r.reach.high?ease(.593f,.839f,a.progress):ease(.075f,-.57f,a.gap);
                V trail=l.root+r.reach.edge*(side*.193f)-r.reach.dir*.337f-y*.369f;
                float pass=away*ease(-1.95f,-.629f,a.gap);
                if(r.spring>0){
                    pass*=ease(.208f,.312f,r.spring);
                    away=ease(.316f,.259f,r.spring);
                }
                l.toward(trail,r.reach.dir*.46f-y*.819f,x*side+y*.33f,pass);
                float plantTime=r.reach.high?ease(.0f,.148f,a.progress):ease(2.13f,.611f,a.gap);
                w=ease(.0f,.843f,w)*plantTime*(1.f-away);
                if(r.reach.high){
                    // Reach over the lip before putting weight on it. An
                    // early catch starts with the elbows below the roof.
                    float enter=ease(-.36f,-.173f,dot(l.end-hand.at,hand.along));
                    float lift=dot(l.end-hand.at,hand.normal);
                    l.end+=hand.normal*(std::max(.116f-lift,0.f)*enter);
                    if(enter>0)l.aim(lerp(l.along,hand.along,enter),lerp(l.normal,hand.normal,enter));
                }
                V d=at-l.root;
                l.root+=limit(d-limit(d,.612f),.112f)*w;
                l.toward(at+hand.normal*(away*.096f),hand.along,hand.normal,w);
                l.open=lerp(l.open,1,w);
                pole+=x*side*(.843f*w);
                press=std::max(press,w);
            }else{
                V out=l.root+x*side*.294f+f*(.203f-.472f*a.load)-y*(.207f-.286f*a.load);
                l.toward(out,f-x*side*.273f-y*.65f,y+x*side*.451f,w);
                l.open=lerp(l.open,.848f,w);
            }
        }
        if(r.swing>.001f&&(r.grip.overhead||side==r.grip.hand)){
            float w=r.grip.active?1.f:r.swing;
            V hold=r.grip.pivot;
            if(r.grip.overhead)hold+=r.grip.pole*(side*.218f);
            V reach=norm(hold-l.root,y);
            float extended=r.grip.active?0.f:ease(.664f,1.23f,len(hold-l.root));
            // Wrap around the actual diameter. The hand rolls with the
            // forearm about the bar as the hips pass beneath it.
            V hook,gripFace;
            if(r.grip.overhead){
                float angle=r.grip.angle+.902f;
                hook=rotate(r.grip.along,r.grip.pole,angle);
                gripFace=rotate(y,r.grip.pole,angle);
            }else{
                gripFace=norm(reject(-reach,y),x*-side);
                hook=norm(cross(y,gripFace)*side,f);
            }
            hook=norm(lerp(hook,reach,extended),y);
            V catchAt=hold+gripFace*(r.grip.radius+.027f)-hook*.071f;
            V d=catchAt-l.root;
            l.root+=limit(d-limit(d,.614f),.115f)*w;
            l.toward(catchAt,hook,gripFace,w);
            l.open=lerp(l.open,.081f+.856f*extended,w);
            press=std::max(press,w);
        }
        // A free hand also has to clear the actual wall while skimming a
        // doorway or passing the lip of a roof outside the plant window.
        if(press<.96f&&r.swing<.11f){
            V p=l.end+l.along*.071f;
            V direction=norm(p-l.root,f);
            auto stop=ray(l.root,direction,len(p-l.root)+.062f,scene);
            if(stop){
                float inset=.056f-dot(p-stop.point,stop.normal);
                l.end+=stop.normal*(std::clamp(inset,0.f,.394f)*ease(.986f,.58f,press));
            }
        }
        V direct=l.root+upper;
        float freeSwing=freeRun*(1-crouch)*(1-press)*(1-a.grip);
        V line=norm(l.end-l.root,-y);
        pole=lerp(pole,norm(reject(direct-l.root,line),pole),freeSwing);
        V sidePlane=norm(cross(line,x),-f)+x*side*.316f;
        float slip=ease(.339f,.001f,len(reject(norm(pole),line)));
        pole=lerp(pole,sidePlane,slip);
        l.bend(pole,humerus,forearm);
        // The palm may fold farther when it is carrying weight.
        V axis=norm(l.end-l.joint,-y);
        float allowed=lerp(.62f,1.53f,sat(press));
        float flex=acosf(std::clamp(dot(axis,l.along),-1.f,1.f));
        if(flex>allowed)l.aim(rotate(axis,norm(cross(axis,l.along),x),allowed),l.normal);
    }
    // The roll passes from one palm to the opposite hip. Follow the
    // shoulder across the ground, tuck the chin and step out on one foot.
    // Turning the contact frame also turns the elbow and knee poles.
    void tumble(const Runner& r){
        if(r.roll<=0)return;
        float t=sat(1.f-r.roll/Runner::rollTime);
        float side=r.kickOff;
        float k=ease(0,.129f,t)*ease(1.f,.795f,t);
        float curl=ease(.036f,.31f,t)*ease(.916f,.614f,t);
        float theta=pi*(.471f*ease(.0f,.227f,t)+1.201f*ease(.132f,.684f,t)
                       +.429f*ease(.515f,.903f,t));
        V across=rotate(x,y,-.315f*side*curl);
        V up=rotate(y,across,-theta),out=cross(up,across);
        float trail=side*(.165f-.327f*ease(.286f,.677f,t));
        V spine=norm(up+out*(.381f*curl)+across*trail,up);
        V shoulder=rotate(across,out,side*.384f*curl);
        float h=.469f+.185f*ease(.073f,.294f,t)-.445f*ease(.364f,.579f,t)+.306f*ease(.684f,.944f,t);
        float length=.462f-.112f*curl;
        h=std::max(h,.14f+fabsf(dot(shoulder,y))*.175f-length*dot(spine,y));
        V center=r.p+y*h+f*(.135f-.284f*ease(.265f,.646f,t));
        pelvis=lerp(pelvis,center,k);
        chest=lerp(chest,center+spine*length,k);
        waist=norm(lerp(waist,across,k),x);
        shoulders=norm(lerp(shoulders,shoulder,k),x);
        balance=norm(lerp(balance,up,k),y);
        tuck=k*curl;
        for(int i=0;i<2;i++){
            float flank=i?1.f:-1.f;
            float lead=flank*side;
            auto& l=legs[i];
            auto& a=arms[i];
            V axis=norm(cross(out,up),x);
            float u=ease(.341f,.566f,t);
            float gather=ease(.135f,.475f,t)*ease(.758f,.514f,t);
            l.root=pelvis+waist*(.095f*flank);
            V foot=l.root+out*(.129f+.27f*u+.106f*lead)-up*(.566f-.14f*gather)+axis*flank*.092f;
            V brace=r.p+f*(lead>0?.365f:-.319f)+y*.104f+x*flank*.177f;
            float leave=ease(.54f,.742f,t);
            foot=lerp(foot,brace,leave);
            V toe=rotate(out,axis,-.58f*(1.f-leave));
            V bottom=norm(cross(axis,toe),up);
            float floor=.112f+.152f*fabsf(dot(toe,y))*(1.f-leave);
            foot+=y*std::max(0.f,floor-dot(foot-r.p,y));
            V knee=norm(out+x*(flank*.45f)+up*.13f,f);
            l.toward(foot,lerp(toe,f,leave),lerp(bottom,y,leave),k);
            l.bend(lerp(l.joint-l.root,lerp(knee,f+flank*x*.389f,leave),k),thigh,shin);

            a.root=chest+shoulders*(.193f*flank);
            float catchUp=ease(.016f,.14f,t)*ease(.388f,.198f,t);
            V reach=a.root+out*.354f+up*(lead>0?-.18f:.146f)-axis*flank*.161f;
            V palmAt=r.p+f*(.341f-.663f*ease(.137f,.42f,t))+y*.045f+x*flank*.204f;
            reach=lerp(reach,palmAt,catchUp);
            V fore=f*.235f+x*flank*.188f-y*.294f;
            reach=lerp(reach,a.root+fore,ease(.354f,.707f,t));
            reach+=y*std::max(0.f,.072f-dot(reach-r.p,y));
            a.toward(reach,lerp(f-x*flank*.44f,fore,leave),lerp(y,x*flank,leave),k);
            a.bend(lerp(a.joint-a.root,x*flank*.282f-f*.355f+y*.087f,k),humerus,forearm);
            a.open=lerp(a.open,.828f+.17f*catchUp,k);
        }
    }
    Posture()=default;
    Posture(const Runner& r,Scene scene,float clock){
        y=balance=r.up;
        f=norm(reject(r.torso,y),r.forward);
        x=norm(cross(f,y),r.right());
        float run=r.runTime,air=r.airPose;
        if(r.grounded)air*=1.f-ease(.176f,.106f,r.strike);
        const Transfer a(r);
        float duck=r.compression*(1.f-a.grip)*(1.f-r.swing);
        Footfall path(r);
        spine(r,path,a,run,air,duck,clock);
        for(int i=0;i<2;i++){
            leg(r,scene,path,a,i,run,air,duck);
            arm(r,scene,a,i,run,air,duck,clock);
        }
        tumble(r);
        for(int i=0;i<2;i++){
            arms[i].orient(shoulders,i?1:-1);
            legs[i].orient(waist,0);
        }
    }
};

// Work at simulation rate. Shoulder and hip sockets stay attached to the
// trunk. Only unloaded hands, heels and the bend plane have a speed limit.
// This keeps the elbow on one side of a nearly extended arm as its target
// crosses the shoulder. The same solution is sampled at any display rate.
struct PoseTrack {
    using Limb=Posture::Limb;
    Posture last{},now{};
    V previousFoot{};
    bool live=false;
    void rebase(Frame3 m){
        if(!live)return;
        previousFoot=m.point(previousFoot);
        now.chest=m.point(now.chest);now.pelvis=m.point(now.pelvis);
        now.shoulders=m.b*now.shoulders;now.waist=m.b*now.waist;
        now.f=m.b*now.f;now.x=m.b*now.x;now.y=m.b*now.y;now.balance=m.b*now.balance;
        for(auto* pair:{&now.legs,&now.arms})for(auto& limb:*pair){
            limb.root=m.point(limb.root);limb.joint=m.point(limb.joint);limb.end=m.point(limb.end);
            limb.along=m.b*limb.along;limb.normal=m.b*limb.normal;limb.bearing=m.b*limb.bearing;
        }
    }
    static void settle(Limb& l,const Limb& old,bool leg,float load){
        V before=old.end-old.root,wanted=l.end-l.root;
        V pole=l.joint-l.root;
        V diff=wanted-before;
        float rate=leg?.094f:.084f;
        l.end=l.root+before+lerp(limit(diff,rate),diff,load);
        V line=norm(l.end-l.root,-Y);
        V prior=norm(before,-Y);
        V oldPole=norm(reject(old.joint-old.root,prior),Basis::along(prior).x);
        V a=Limb::carry(oldPole,prior,line);
        V b=norm(reject(pole,line));
        if(len2(a)>.9f&&len2(b)>.9f){
            float angle=atan2f(dot(cross(a,b),line),dot(a,b));
            float radius=len(reject(pole,line));
            float turn=std::min(.285f,.071f/std::max(.09f,radius));
            pole=rotate(a,line,std::clamp(angle,-turn,turn));
        }
        if(leg)l.bend(pole,Posture::thigh,Posture::shin);
        else l.bend(pole,Posture::humerus,Posture::forearm);
        float angle=std::max(len(l.along-old.along),len(l.normal-old.normal));
        if(angle>.381f){
            float w=lerp(.381f/angle,1.f,load);
            l.aim(lerp(old.along,l.along,w),lerp(old.normal,l.normal,w));
        }
        if(!leg&&load<.99f){
            V axis=norm(l.end-l.joint,-Y);
            if(dot(axis,l.along)<.001f)l.aim(norm(reject(l.along,axis),l.normal),l.normal);
        }
    }
    // The elbow runs on the circle where the two arm bones meet.
    // Select the nearest point on that circle which clears the wall,
    // keeping a planted hand in place through the first contact.
    static void sleeve(Limb& arm,V point,V n){
        float handGap=dot(arm.end+arm.along*.061f-point,n);
        if(handGap<Posture::palm){
            arm.end+=n*(Posture::palm-handGap);
            arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
        }
        clearJoint(arm,point,n,.069f);
    }
    static void clearJoint(Limb& arm,V point,V n,float cuff){
        if(dot(arm.joint-point,n)>=cuff)return;
        V axis=norm(arm.end-arm.root);
        V center=arm.root+axis*dot(arm.joint-arm.root,axis);
        V span=reject(n,axis);
        float d=len(span);
        if(d<.0001f)return;
        V out=span/d,across=cross(axis,out);
        float rad=len(arm.joint-center);
        float lift=std::clamp((cuff-dot(center-point,n))/d,-rad,rad);
        float sideways=sqrtf(std::max(0.f,rad*rad-lift*lift));
        if(dot(arm.joint-center,across)<0)sideways=-sideways;
        arm.joint=center+out*lift+across*sideways;
    }
    // A hand rolls from fingers up on the vertical face to fingers
    // forward on the coping. Test both ends of the glove as well as the
    // wrist. The centre of a bent hand can miss a wall its fingers hit.
    static void brush(Limb& arm,V edge,V out,V up,bool below){
        float gap=dot(arm.end-edge,out);
        float lift=dot(arm.end-edge,up);
        if(gap>.284f||(!below&&lift>.278f))return;
        float approach=ease(.284f,.125f,gap);
        float roll=below?0.f:ease(-.045f,.037f,lift);
        float w=approach*(below?1.f:ease(.278f,.074f,lift));
        V fingers=norm(lerp(up,-out,roll),up);
        V palm=norm(lerp(out,up,roll),out);
        arm.aim(lerp(arm.along,fingers,w),lerp(arm.normal,palm,w));
        arm.open=lerp(arm.open,1.f,w);
        float back=0,rise=0;
        for(float t:{0.f,.067f,.124f,.199f}){
            V q=arm.end+arm.along*t-edge;
            float span=t==0?.035f:Posture::palm+.031f*(1-arm.open)
                +.021f*roll*(1-roll)*4.f;
            float dx=span-dot(q,out),dy=span-dot(q,up);
            if(below||(lift<.016f&&dy>0))back=std::max(back,dx);
            else if(dx>0)rise=std::max(rise,dy);
        }
        V avoid=out*back+up*rise;
        if(len2(avoid)>.00000001f){
            arm.end+=avoid;
            arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
        }
    }
    static void braceLeg(Limb& l,V point,V out){
        V sole=l.end-l.normal*Posture::sole;
        V across=cross(l.along,l.normal);
        float gap=dot(sole-point,out)+std::min(-.069f*dot(l.along,out),.209f*dot(l.along,out))
                 -.056f*fabsf(dot(across,out));
        if(gap<0){
            l.end-=out*gap;
            l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
        }
        clearJoint(l,point,out,.103f);
    }
    void advance(const Runner& r,Scene scene,float time){
        last=now;
        now=Posture(r,scene,time);
        if(!live||len2(previousFoot-r.p)>sq(1.08f)||dot(last.y,r.up)<.81f){
            last=now;
            live=true;
        }else{
            // The sternum follows the feet through a fast impact. Keep
            // the hands free to reach their actual points of support.
            if(r.strike>0&&r.roll<=0){
                V before=last.chest+(r.p-previousFoot);
                V offset=now.chest-before;
                V delay=limit(offset,.048f)-offset;
                now.chest+=delay;
                now.shoulders=norm(last.shoulders+limit(now.shoulders-last.shoulders,.103f),now.shoulders);
                for(int i=0;i<2;i++)now.arms[i].root=now.chest+now.shoulders*(i?.193f:-.193f);
            }
            for(int i=0;i<2;i++){
                auto& pad=r.palms[i];
                float grip=pad.fixed?pad.weight:0.f;
                if(pad.surface==Support::Ledge)grip*=ease(.13f,.31f,r.reach.phase())*ease(.85f,.68f,r.reach.phase());
                if(r.grip.active)grip=1;
                auto& foot=r.soles[i];
                settle(now.arms[i],last.arms[i],false,grip);
                settle(now.legs[i],last.legs[i],true,foot.fixed?foot.weight:0.f);
            }
        }
        if(!r.grounded&&!r.wall&&!r.grip.active&&!r.scramble.active&&r.reach.left<=0&&
           r.jumpAge<.54f&&r.speed()>4.31f){
            // Leave room for the ball of the shoe before the chest is
            // close enough to turn a forward jump into a wall step.
            V run=norm(reject(r.v,r.up),r.forward);
            auto wall=ray(r.p+r.up*.638f,run,1.076f,scene);
            if(wall&&dot(wall.normal,run)<-.802f&&fabsf(dot(wall.normal,r.up))<.217f){
                for(auto& l:now.legs)braceLeg(l,wall.point,wall.normal);
            }
        }
        if(r.scramble.active)for(int i=0;i<2;i++){
            V out=r.scramble.out,post=r.scramble.contact;
            braceLeg(now.legs[i],post,out);
            brush(now.arms[i],post,out,norm(reject(r.up,out),r.up),true);
            clearJoint(now.arms[i],post,out,.078f);
        }
        if(r.wall)for(auto& arm:now.arms)sleeve(arm,r.wallPoint,r.wallN);
        if(r.reach.high&&r.reach.left>0)for(int i=0;i<2;i++){
            auto& palm=r.palms[i];
            if(palm.surface!=Support::Ledge)continue;
            auto& arm=now.arms[i];
            V up=palm.normal,out=-palm.along;
            V edge=r.reach.lip();
            // Transfer from the vertical face to the top, keeping
            // the elbow outside until it can support the shoulder.
            brush(arm,edge,out,up,false);
            // The wrist can flex while loaded. Preserve the point on the
            // heel of the hand as the deck moves and the forearm rolls.
            float phase=r.reach.phase();
            float planted=ease(.157f,.241f,phase)*ease(.662f,.575f,phase)*palm.weight;
            if(planted>0){
                V heel=arm.end+arm.along*.061f-arm.normal*Posture::palm;
                arm.end+=limit(palm.at-heel,.061f)*planted;
                arm.bend(arm.joint-arm.root,Posture::humerus,Posture::forearm);
            }
            if(dot(arm.joint-edge,up)<.068f)clearJoint(arm,edge,out,.076f);
        }
        if(r.reach.high&&r.reach.left>0){
            V n=r.reach.normal,out=norm(cross(r.reach.edge,n),-r.reach.dir);
            V corner=r.reach.lip();
            for(auto& l:now.legs)if(dot(l.joint-corner,n)<.102f){
                if(dot(l.end-corner,n)<0)braceLeg(l,corner,out);
                else clearJoint(l,corner,out,.099f);
            }
        }
        if(r.roll>0)for(int i=0;i<2;i++){
            auto& l=now.legs[i];
            V sole=l.end-l.normal*Posture::sole;
            float clearance=dot(sole-r.p,r.up)+std::min(-.064f*dot(l.along,r.up),.186f*dot(l.along,r.up));
            if(clearance<.009f){
                l.end+=r.up*(.009f-clearance);
                l.bend(l.joint-l.root,Posture::thigh,Posture::shin);
            }
            clearJoint(l,r.p,r.up,.097f);
            sleeve(now.arms[i],r.p,r.up);
        }
        for(int i=0;i<2;i++){
            now.arms[i].orient(now.shoulders,i?1:-1,&last.arms[i]);
            now.legs[i].orient(now.waist,0,&last.legs[i]);
        }
        previousFoot=r.p;
    }
    Posture sample(float t)const{
        Posture out=now;
        auto axis=[&](V a,V b){return norm(lerp(a,b,t),b);};
        out.pelvis=lerp(last.pelvis,now.pelvis,t);
        out.chest=lerp(last.chest,now.chest,t);
        out.f=axis(last.f,now.f);out.x=axis(last.x,now.x);out.y=axis(last.y,now.y);
        out.balance=axis(last.balance,now.balance);out.tuck=lerp(last.tuck,now.tuck,t);
        out.waist=axis(last.waist,now.waist);out.shoulders=axis(last.shoulders,now.shoulders);
        auto blend=[&](Limb& l,const Limb& old){
            l.root=lerp(old.root,l.root,t);l.end=lerp(old.end,l.end,t);
            l.joint=lerp(old.joint,l.joint,t);
            l.aim(axis(old.along,l.along),axis(old.normal,l.normal));
            l.open=lerp(old.open,l.open,t);
            l.bearing=axis(old.bearing,l.bearing);l.twist=lerp(old.twist,l.twist,t);
        };
        for(int i=0;i<2;i++){
            blend(out.arms[i],last.arms[i]);
            blend(out.legs[i],last.legs[i]);
        }
        return out;
    }
};

} // namespace gs
