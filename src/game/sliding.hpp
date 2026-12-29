#pragma once
#include "anatomy.hpp"
#include "locomotion.hpp"

namespace gs {

// Heel-first stop on level ground. In the first part the pelvis
// runs on under the shoulders. As the leading shoe catches, the
// outside shoulder drops, lifting the hips up over the bent knee.
struct SlideStop {
    float t;
    V center,shoulder;
    static constexpr float edge=.047f,heel=.054f;
    static float heelRoll(float t){return .707f*(1.f-ease(.016f,.311f,t));}
    static float heelBank(float t){return -.842f*(1.f-ease(.117f,.449f,t));}
    // The leading shoe rides the edge of the heel as the pelvis
    // turns over. Keep the point under load still as it rolls flat.
    static V pivot(float t){
        float pitch=heelRoll(t),bank=heelBank(t);
        float drop=heel*sinf(pitch)+Anatomy::sole*cosf(pitch);
        return {heel*cosf(pitch)-Anatomy::sole*sinf(pitch),
                drop*cosf(bank)-edge*sinf(bank)+.004f,
                drop*sinf(bank)+edge*(cosf(bank)-1.f)};
    }
    explicit SlideStop(const Runner& r):SlideStop(r,1.f-r.skid){}
    SlideStop(const Runner& r,float phase):t(phase){
        static constexpr MotionKey seat[]={
            {0.f,{.112f,.124f,-.103f}},
            {.084f,{.092f,.213f,-.118f}},
            {.169f,{.041f,.323f,-.117f}},
            {.241f,{-.134f,.407f,-.088f}},
            {.345f,{-.228f,.524f,-.027f}},
            {.451f,{-.277f,.66f,.023f}},
            {.531f,{-.243f,.763f,.064f}},
            {.633f,{-.124f,.841f,.136f}},
            {.715f,{-.062f,.878f,.125f}},
            // Carry the belt over each loaded leg before the
            // other foot swings home. Let the hips dip on the
            // wide catch and settle past the last step.
            {.768f,{-.047f,.878f,.074f}},
            {.803f,{-.021f,.876f,.016f}},
            {.834f,{.006f,.856f,-.065f}},
            {.867f,{.038f,.837f,-.159f}},
            {.887f,{.029f,.858f,-.177f}},
            {.916f,{-.023f,.887f,-.106f}},
            {.952f,{-.059f,.916f,.048f}},
            {.971f,{-.048f,.962f,.061f}},
            {.988f,{-.032f,.99f,.024f}},
            {1.f,{-.031f,.985f,.001f}}
        };
        static constexpr MotionKey lean[]={
            {0.f,{-.491f,.842f,-.377f}},
            {.096f,{-.213f,.831f,-.491f}},
            {.182f,{-.113f,.816f,-.562f}},
            {.274f,{.086f,.742f,-.695f}},
            {.406f,{.031f,.683f,-.736f}},
            {.54f,{.097f,.784f,-.552f}},
            {.639f,{.146f,.878f,-.396f}},
            {.793f,{.281f,.881f,-.283f}},
            {.867f,{.252f,.909f,-.219f}},
            {.905f,{.201f,.932f,-.174f}},
            {.947f,{.149f,.965f,-.013f}},
            {.974f,{.085f,.99f,.051f}},
            {1.f,{.05f,.989f,.01f}}
        };
        center=MotionKey::sample(seat,t);
        shoulder=norm(MotionKey::sample(lean,t));
        // Hold the leading heel under load. Bring the pelvis inside
        // the leg's reach until the free boot can carry the weight.
        V axis=norm(reject(r.torso,r.floorN),r.forward);
        V heel=r.slideHeel.at-r.p;
        V goal=pivot(t)+V{dot(heel,axis),dot(heel,r.floorN),
                          dot(heel,cross(axis,r.floorN))*r.slideLead};
        float settle=ease(.427f,.711f,t);
        V hip=center+lerp(V{.041f,.053f,.067f},V{.015f,.012f,.093f},settle);
        V line=goal-hip;
        // The belt tips toward the supporting leg as the free leg
        // comes through. Leave room to keep the knee just flexed
        // at the top of the rise, with the whole sole still down.
        float over=len(line)-(.899f-.013f*ease(.24f,.587f,t));
        float follow=ease(.069f,.201f,t)*ease(.91f,.799f,t);
        float press=ease(.137f,.211f,t)*ease(.794f,.686f,t);
        float pull=.5f*(over+sqrtf(sq(over)+.0003f));
        pull=.5f*(pull+.145f-sqrtf(sq(pull-.145f)+.007056f));
        center+=norm(line)*(std::clamp(lerp(pull,over,press),-.189f,.184f)*follow);
    }
};

// Local coordinates along the slide, normal to the ground and
// across the slope. The same frame drives the entry and the contacts.
struct SlideMotion : Anatomy {
    V at,n,along,across;
    SlideMotion(const Runner& r,V forward){
        n=(r.grounded||r.skid>0)?r.floorN:r.up;
        if(r.skid>0&&len2(r.slideNormal)>.9f)n=r.slideNormal;
        along=norm(reject(forward,n),forward);
        across=norm(cross(along,n),r.right());
        at=r.p+(r.up-n)*radius;
    }
    V point(float d,float h,float w)const{return at+along*d+n*h+across*w;}
    V span(V path,float side)const{
        return along*path.x+n*path.y+across*(path.z*side);
    }
    // A sliding leg changes from an open chain to a knee and
    // instep bearing weight. The ankle passes close to the hip,
    // where a foot target alone leaves the knee free to swivel.
    // Specify the heading of both bones and the height of the
    // kneecap. Use those to carry the entire fold through impact.
    V link(float yaw,float dy,float length,float side)const{
        float h=std::clamp(dy,-length+.0007f,length-.0007f);
        V flat=along*cosf(yaw)+across*(side*sinf(yaw));
        return flat*sqrtf(sq(length)-h*h)+n*h;
    }
    void tuck(Limb& l,V& pole,V arc,float high,float side,float roll,float blend)const{
        float root=dot(l.root-at,n);
        // As the hip rises, bring the knee off the ground
        // before the thigh goes vertical. Its horizontal speed
        // would otherwise be singular at full extension.
        float above=root-arc.z-.383f;
        arc.z+=.5f*(above+sqrtf(sq(above)+.004096f));
        V upper=link(arc.x,arc.z-root,thigh,side);
        V lower=link(arc.y,arc.z-high,shin,side);
        // A deep fold still has to leave room for calf and thigh.
        // Open the angle on the floor instead of pushing the ankle
        // away from the hip, which used to bounce the knee back up.
        float spare=len2(upper-lower)-sq(.252f);
        if(spare<0){
            float radius=2.f*len(reject(upper,n))*len(reject(lower,n));
            float arcCos=cosf(arc.y-arc.x)+spare/std::max(.001f,radius);
            arc.y=arc.x+acosf(std::clamp(arcCos,-1.f,1.f));
            lower=link(arc.y,arc.z-high,shin,side);
        }
        V ankle=l.root+upper-lower;
        float turn=std::clamp(arc.y-1.375f,-.352f,.331f);
        V soleAxis=along*cosf(turn)+across*(side*sinf(turn));
        V toe=soleAxis*cosf(roll)+n*sinf(roll);
        V arch=norm(lower+n*.151f);
        l.toward(ankle,toe,arch,blend);
        pole=lerp(pole,norm(upper),blend);
    }
    void fallLeg(const Runner& r,Limb& l,V& pole,float side,float high,float w)const{
        constexpr MotionKey turns[]={
            {.348f,{.146f,.079f,.331f}},
            {.468f,{.261f,.154f,.273f}},
            {.541f,{.532f,.667f,.202f}},
            {.616f,{.816f,1.087f,.132f}},
            {.679f,{1.013f,1.453f,.107f}},
            {.744f,{1.156f,1.747f,.103f}},
            {.816f,{1.167f,1.782f,.107f}},
            {.917f,{1.156f,1.756f,.108f}},
            {1.f,{1.094f,1.689f,.108f}},
        };
        V arc=MotionKey::sample(turns,r.skid);
        arc+=V{.067f,.029f,.041f}*r.slideGather();
        float roll=lerp(-1.343f,.051f,ease(.383f,.745f,r.skid));
        tuck(l,pole,arc,high,side,roll,w);
    }
    void stopLeg(const Runner& r,Limb& l,V& pole,bool lead,float side)const{
        float t=1-r.skid,w=r.slideStop();
        V outside=across*side;
        if(lead){
            // Let the heel travel to the mark before transferring
            // weight onto it. Roll from the heel onto the sole,
            // lift the free leg, then step back into the stance.
            const auto& pad=r.slideHeel;
            float pitch=SlideStop::heelRoll(t);
            float bank=SlideStop::heelBank(t)*side;
            V axle=rotate(across,pad.along,bank);
            V toe=rotate(pad.along,axle,pitch);
            V arch=rotate(rotate(pad.normal,pad.along,bank),axle,pitch);
            V target=pad.at+span(SlideStop::pivot(t),side);
            // Carry the extended leg out to the mark. Resolve the
            // last centimetres along the ground so the knee does
            // not straighten and fold again at heel strike.
            float touch=ease(1.487f,.994f,dot(target-at,along));
            float release=ease(.839f,.922f,t);
            V seat=point(-.025f,sole,side*.144f);
            V arc=n*(.078f*sinf(pi*release));
            V swing=lerp(target,seat,release)+arc;
            float weight=w*std::max(touch,release);
            V reach=swing-l.root;
            float span=.872f+.027f*ease(.035f,.21f,t);
            float extra=dot(reach,along)-sqrtf(std::max(.0001f,sq(span)-len2(reject(reach,along))));
            float bend=.5f*(extra+sqrtf(sq(extra)+.001296f));
            swing-=along*(bend*ease(.227f,.14f,t));
            l.toward(swing,toe,arch,weight);
            V hint=norm(n+along*(.18f+1.53f*ease(.107f,.411f,t))+outside*.348f);
            pole=lerp(pole,hint,weight);
        }else{
            // The inside of the boot is still facing the other
            // knee as the hip rises. Unfold the thigh first. The
            // shin trails, then swings out into the wider step.
            constexpr MotionKey arc[]={
                {0.f,{1.094f,1.689f,.108f}},
                {.083f,{1.142f,1.742f,.115f}},
                {.172f,{1.215f,1.784f,.124f}},
                {.248f,{1.403f,1.703f,.137f}},
                {.336f,{1.237f,1.347f,.182f}},
                {.433f,{1.017f,1.093f,.242f}},
                {.549f,{.839f,.837f,.341f}},
                {.66f,{.416f,.473f,.46f}}
            };
            float step=ease(.282f,.482f,t);
            if(step<1.f){
                float roll=.052f-.463f*ease(.189f,.527f,t);
                float high=.103f+.304f*ease(.133f,.51f,t);
                high+=.024f*ease(.063f,.248f,t)*ease(.51f,.293f,t);
                tuck(l,pole,MotionKey::sample(arc,t),high,side,roll,w);
            }
            if(step<=0)return;
            struct Step {float t; V knee,heel;};
            static constexpr Step turn[]={
                {.266f,{.081f,-.286f,.307f},{-.051f,-.066f,-.447f}},
                {.336f,{.098f,-.387f,.225f},{-.137f,-.044f,-.426f}},
                {.412f,{.161f,-.398f,.153f},{-.232f,-.041f,-.387f}},
                {.527f,{.199f,-.391f,.079f},{-.287f,.022f,-.347f}},
                {.623f,{.199f,-.399f,.064f},{-.312f,.025f,-.294f}},
                {.697f,{.162f,-.412f,.117f},{-.363f,-.053f,-.208f}},
                {.784f,{.158f,-.409f,.176f},{-.354f,-.286f,.017f}}
            };
            V upper=norm(span(MotionKey::read(turn,t,&Step::knee),side));
            V lower=norm(span(MotionKey::read(turn,t,&Step::heel),side));
            V ankle=l.root+upper*thigh+lower*shin;
            V bend=norm(upper-lower);
            V toe=norm(reject(-n+along*(1.33f-1.247f*ease(.323f,.611f,t)),lower),-n);
            V arch=-lower;
            float land=ease(.676f,.817f,t);
            if(land>0){
                float gather=ease(.91f,.998f,t);
                V aim=lerp(point(-.049f,sole,side*.433f),point(-.05f,sole,side*.13f),gather);
                ankle=lerp(ankle,aim+n*(.07f*sinf(pi*gather)),land);
                V place=norm(along+outside*(.517f-.398f*gather));
                bend=lerp(bend,place,land);
                float flat=ease(.678f,.807f,t);
                toe=lerp(toe,place,flat);
                arch=lerp(arch,n,flat);
            }
            l.toward(ankle,toe,arch,w*step);
            pole=lerp(pole,bend,w*step);
        }
    }
    static V swing(float u){
        constexpr MotionKey sweep[]={
            {.17f,{.369f,-.361f,.175f}},
            {.31f,{.359f,-.355f,.186f}},
            {.476f,{.311f,-.384f,.184f}},
            {.621f,{.256f,-.426f,.151f}},
            {.731f,{.212f,-.465f,.134f}}
        };
        return MotionKey::sample(sweep,u);
    }
    V balance(const Runner& r)const{
        // The counterweight opens to the outside before the hips
        // touch. Its low point follows the rebound of the ribs.
        constexpr MotionKey fan[]={
            {0.f,{-.084f,-.409f,.162f}},
            {.146f,{-.247f,.031f,.332f}},
            {.273f,{-.167f,.297f,.301f}},
            {.467f,{-.065f,.403f,.171f}},
            {.574f,{.074f,.419f,.164f}},
            {.697f,{.142f,.329f,.193f}},
            {.836f,{.249f,.071f,.208f}},
            {1.f,{.361f,-.164f,.167f}},
        };
        // Under a lintel the free hand stays on the outside of the
        // leg. Lead with the elbow, then reach across the knee as the
        // shoulder drops. In open air it can arc above the head.
        constexpr MotionKey low[]={
            {0.f,{-.084f,-.409f,.162f}},
            {.146f,{-.171f,-.213f,.307f}},
            {.273f,{-.092f,-.124f,.381f}},
            {.467f,{.057f,-.054f,.403f}},
            {.574f,{.161f,-.053f,.371f}},
            {.697f,{.244f,-.031f,.311f}},
            {.836f,{.305f,-.054f,.219f}},
            {1.f,{.361f,-.164f,.167f}},
        };
        auto draw=[&](float t){return r.slideRoof?MotionKey::sample(low,t):MotionKey::sample(fan,t);};
        V up=draw(r.skid);
        float trail=ease(.043f,.307f,r.slideImpact());
        float gather=r.slideGather();
        V drift={.335f-.067f*gather,-.175f+.163f*gather,.341f+.088f*gather};
        up=lerp(up,drift,trail);
        // The arm comes up as the hand on the ground pushes off.
        // Pass the knee, then sweep behind the next running stride.
        constexpr MotionKey sweep[]={
            {.0f,{-.367f,-.341f,.123f}},
            {.158f,{-.291f,-.359f,.178f}},
            {.261f,{-.119f,-.366f,.304f}},
            {.393f,{.068f,-.241f,.423f}},
            {.573f,{.218f,.041f,.418f}},
            {.744f,{.282f,.113f,.364f}},
            {1.f,{.34f,-.125f,.214f}},
        };
        // When the slide is interrupted, continue over the
        // outside of the leg. Rewinding the entry would send
        // the high hand back through the shoulder.
        float falling=ease(.351f,.55f,r.slideDepth);
        float release=ease(.0f,.27f,r.slideDepth-r.skid)*falling;
        V lower=MotionKey::sample(sweep,r.skid);
        V brush=draw(r.slideDepth);
        float early=1-ease(.7f,.908f,r.slideDepth);
        up=lerp(up,brush,early*ease(0,.11f,r.slideDepth-r.skid));
        lower+=V{.093f,.182f,.018f}*(early*ease(.196f,.533f,r.skid));
        return lerp(up,lower,release);
    }
    V fingers(float lead,float weight)const{
        return rotate(along,n,lead*1.89f*ease(.017f,.813f,weight));
    }
    // Roll onto the side of the hip. Reach out from the loaded
    // shoulder, leaving a little spring in the elbow as the palm
    // brushes the ground. The wrist can follow the falling shoulder
    // before the heel of the hand touches.
    V hand(const Runner& r,V shoulder)const{
        float press=r.slideLoad(),drive=r.slideDrive();
        float fold=.266f+.196f*press+.283f*drive;
        fold=lerp(fold,.216f,r.slideStop()*ease(.937f,.808f,r.skid));
        float span2=sq(humerus)+sq(forearm)+2*humerus*forearm*cosf(fold);
        // Roll the wrist into its reach before the fingers brush
        // the ground. Hard clamping the drop makes the elbow
        // reverse when the shoulder crosses full extension.
        float gap=dot(shoulder-at,n)-palm-.001f;
        float low=.541f+.067f*r.slideStop()*ease(.951f,.772f,r.skid);
        float travel=gap-low;
        float corner=std::max(.0f,.11f-fabsf(travel));
        float drop=std::min(low,gap)-sq(corner)/.44f;
        float reach=sqrtf(std::max(.001f,span2-drop*drop));
        // The arm continues trailing as the runner pushes off.
        // Rewinding the catch sends the loaded glove forward again.
        float stroke=r.skid;
        if(r.slideDepth>.7f&&r.slideHold<=0)
            stroke=std::max(stroke,r.slideDepth+.734f*(r.slideDepth-r.skid));
        float draw=ease(.772f,.994f,stroke)*(1.f-r.slideRise());
        float yaw=1.928f-1.115f*draw-.17f*press+.099f*r.slideGather()-.491f*drive;
        yaw=lerp(yaw,.823f+.243f*drive,r.slideRecover());
        yaw=lerp(yaw,.679f+1.008f*ease(.928f,.736f,r.skid),r.slideStop());
        V sweep=-along*cosf(yaw)-across*(r.slideLead*sinf(yaw));
        return shoulder-n*drop+sweep*reach;
    }

    void leg(const Runner& r,Limb& l,float side,V& legPole)const{
        bool lead=side==r.slideLead;
        // Carry the weight on one hip. Keep the leading heel free,
        // fold the other leg under the body, then draw it forward
        // for the first step on the way back up.
        float load=r.slideLoad(),drive=r.slideDrive(),rise=r.slideRise();
        float extend=ease(lead?.008f:.106f,lead?.247f:.395f,r.skid);
        float recover=r.slideRecover();
        extend=lerp(extend,lead?ease(.058f,.543f,r.skid):ease(.318f,.874f,r.skid),recover);
        if(r.catchFront()){
            float step=ease(.027f,.089f,r.slideDepth-r.skid);
            extend*=1.f-step;
        }
        if(side==r.kickOff)extend*=1-r.takeoffLoad();
        float gather=r.slideGather();
        // Roll with the outside of the shin as the knee folds.
        float fold=ease(.381f,.869f,r.skid)*(1.f-.513f*rise);
        float sweepHeel=ease(.521f,.941f,r.skid)*ease(.703f,.241f,rise);
        float lay=lead?lerp(.078f,SlideStop::heelBank(0),sweepHeel):(1.181f+.242f*load)*fold;
        float heel=lead?.927f+.051f*load-.263f*drive:.421f-.118f*load-.725f*drive;
        float length=lead?.942f+.051f*load-.016f*drive:.329f-.04f*load-.127f*drive;
        float lane=lead?.128f+.041f*load:-.256f+.008f*load-.022f*drive;
        float floatUp=lead?.024f-.004f*load:.051f*(1.f-fold);
        heel-=gather*(lead?.17f:.103f);
        length+=gather*(lead?-.062f:.073f);
        lane-=gather*(lead?.046f:.021f);
        floatUp+=gather*(lead?-.005f:-.008f);
        float land=ease(.529f,.784f,r.skid);
        float coil=(1.f-rise)*(1.f-.32f*gather);
        if(!lead){
            length+=.014f*coil;
            lane+=.139f*coil;
        }else{
            lane+=.179f*coil;
        }
        if(lead)heel=lerp(heel,SlideStop::heelRoll(0),sweepHeel);
        float bottom=sole*cosf(heel)+(heel<0?-.185f:.068f)*sinf(heel);
        float high=bottom*cosf(lay)+.064f*fabsf(sinf(lay))+.004f+floatUp*(1.f-drive);
        if(lead)high=lerp(high,SlideStop::pivot(0).y,sweepHeel);
        // The long leg opens from the knee while the other foot
        // is still behind it. Turn the ankle under the seat before
        // rolling onto the outside of the shin.
        float sweep=(1.f-recover)*(1.f-land);
        if(sweep>0){
            constexpr MotionKey front[]={
                {.067f,{.193f,.464f,.11f}},
                {.191f,{.477f,.446f,.072f}},
                {.331f,{.689f,.396f,.069f}},
                {.504f,{.758f,.322f,.073f}},
                {.684f,{.839f,.199f,.108f}},
                {.887f,{.965f,.139f,.157f}}
            };
            constexpr MotionKey back[]={
                {.076f,{-.286f,.121f,-.075f}},
                {.198f,{-.613f,.269f,-.081f}},
                {.314f,{-.685f,.357f,-.083f}},
                {.446f,{-.453f,.329f,-.014f}},
                {.582f,{-.165f,.178f,-.037f}},
                {.689f,{.033f,.1f,-.05f}},
                {.931f,{.205f,.081f,-.062f}}
            };
            V path=lead?MotionKey::sample(front,r.skid):MotionKey::sample(back,r.skid);
            length=lerp(length,path.x,sweep);
            high=lerp(high,path.y,sweep);
            lane=lerp(lane,path.z,sweep);
            float turn=lead?-.291f+1.146f*ease(.142f,.416f,r.skid):
                            -1.277f+.938f*ease(.426f,.723f,r.skid);
            heel=lerp(heel,turn,sweep);
        }
        V shoe=point(length,high,lane*r.slideLead)-r.up*r.takeoff.lower;
        if(lead){
            // Reach from the actual hip as the pelvis rolls away.
            // Leave enough bend to absorb the heel and keep the
            // ankle from being jerked back into the advancing knee.
            float settle=ease(.466f,.758f,r.skid);
            float span=.886f-.014f*load-.011f*gather-.009f*drive;
            V axis=shoe-l.root;
            float travel=sqrtf(std::max(.001f,sq(span)-len2(reject(axis,along))));
            shoe+=along*((travel-dot(axis,along))*settle);
        }
        V axis=rotate(across,along,side*lay);
        V arch=rotate(n,along,side*lay);
        V toe=rotate(along,axis,heel);
        arch=rotate(arch,axis,heel);
        V pole=n+across*side*(lead?.195f:.406f+(4.363f+1.148f*load)*fold);
        float weight=lead?0.f:ease(.421f,.551f,r.skid)*(1.f-std::max(rise,.823f*recover));
        l.toward(shoe,toe,arch,extend);
        legPole=lerp(legPole,pole,ease(.032f,.566f,r.skid));
        if(weight>0)fallLeg(r,l,legPole,side,high,weight);
        if(!lead){
            // Place the outside of the boot before rolling onto
            // the ball. The sole can still move along the ground.
            V edge=cross(l.along,l.normal);
            float gap=dot(l.end-at-l.normal*sole,n)
                      +std::min(-.07f*dot(l.along,n),.187f*dot(l.along,n))
                      -.064f*fabsf(dot(edge,n));
            float touch=ease(.517f,.815f,r.skid+.197f*rise);
            l.end+=n*(std::clamp(.005f-gap,-.12f,.042f)*touch);
        }
        if(r.slideStop()>0)stopLeg(r,l,legPole,lead,side);
    }

    void arm(const Runner& r,Limb& l,float side,V f,V x,float crouch,V& pole,float& press)const{
        V y=r.up;
        float bank=r.skid>.001f?r.slideLead:1.f;
        bool support=side!=bank;
        V low=l.root+f*(.337f+side*bank*.061f)+x*side*.236f-y*.26f;
        V fan=fingers(bank,r.skid);
        V brace=hand(r,l.root);
        float reach=ease(.003f,.249f,r.skid);
        float glide=lerp(ease(.549f,.842f,r.skid),1.f,r.slideStop());
        if(support){
            // Continue the backswing without first pointing both
            // hands at the knees. Turn the palm down during the reach.
            V arc=span(swing(r.skid),side);
            V trail=l.root+lerp(arc,span({-.116f,-.384f,.312f},side),r.slideRise());
            low=lerp(low,lerp(trail,brace,glide),reach);
        }else{
            // A single continuous swing behind the hip on release.
            // Blending through the squat here causes a second
            // forward pump just as the shoulder passes the knee.
            float carry=ease(.214f,.41f,r.slideDepth);
            low=lerp(low,l.root+span(balance(r),side),lerp(reach,1.f,carry));
        }
        float drive=r.slideDrive();
        float post=support?ease(.009f,.293f,r.skid):ease(.008f,.227f,r.skid);
        l.toward(low,f-x*side*.21f-y*.28f,y+x*side*.31f,std::max(post,crouch));
        l.open=lerp(l.open,.73f,crouch);
        if(!support){
            float stretch=ease(.023f,.27f,r.skid);
            V lift=-f*.538f-y*.279f+x*(side*.433f);
            pole=lerp(pole,lift,stretch);
            l.open=lerp(l.open,.714f+.085f*drive,stretch);
        }
        if(support){
            float palmTurn=ease(.404f,.786f,r.skid);
            l.aim(lerp(l.along,fan,palmTurn),lerp(l.normal,n,palmTurn));
            pole=lerp(pole,-f*.494f+x*(.363f*side),r.skid);
            // Peel the palm away with the elbow still behind the
            // shoulder. The forearm passes vertical first, then
            // the elbow comes through to meet the running swing.
            float lift=(1.f-r.slideStop())*r.slideRecover()*ease(.404f,.876f,r.slideDepth)*ease(.661f,.512f,r.skid)*ease(.081f,.188f,r.skid);
            if(lift>0){
                float reach=ease(.583f,.123f,r.skid);
                float upper=-.552f+.782f*ease(.511f,.11f,r.skid);
                V elbow=rotate(-n,across,upper)+across*((.194f+.228f*(1.f-reach))*side);
                V fore=rotate(-n,across,lerp(-.717f,2.283f,reach));
                fore+=across*(side*lerp(.266f,-.213f,reach));
                V hand=norm(elbow)*humerus+norm(fore)*forearm;
                V back=lerp(n,across*side,reach);
                l.toward(l.root+hand,fore,back,lift);
                pole=lerp(pole,elbow,lift);
            }
            press=ease(.471f,.863f,r.skid);
            l.open=lerp(l.open,1,r.skid);
        }
        if(float stop=r.slideStop();stop>0){
            // The leading arm sweeps up as the bracing arm takes
            // the weight. Keep the hand loose as it comes down.
            float t=1.f-r.skid;
            if(!support){
                static constexpr MotionKey swing[]={
                    {0.f,{.369f,-.143f,.172f}},
                    {.096f,{.321f,.062f,.224f}},
                    {.176f,{.247f,.305f,.341f}},
                    {.292f,{.179f,.439f,.337f}},
                    {.426f,{.074f,.494f,.379f}},
                    {.562f,{.048f,.461f,.419f}},
                    {.683f,{.138f,.365f,.487f}},
                    {.773f,{.084f,.263f,.561f}},
                    {.854f,{.048f,.204f,.573f}},
                    {.933f,{.031f,-.174f,.527f}},
                    {.976f,{-.062f,-.421f,.328f}},
                    {1.f,{.07f,-.519f,.173f}}
                };
                V hand=span(MotionKey::sample(swing,t),side);
                l.toward(l.root+hand,hand,x*side,stop);
                pole=lerp(pole,-f*.416f-y*.139f+x*(side*.38f),stop);
                l.open=lerp(l.open,.704f,stop);
            }else{
                static constexpr MotionKey trail[]={
                    {.17f,{.038f,-.58f,.061f}},
                    {.276f,{.089f,-.583f,.113f}},
                    {.394f,{.146f,-.581f,.117f}},
                    {.487f,{.153f,-.567f,.155f}},
                    {.551f,{.122f,-.512f,.324f}},
                    {.624f,{.016f,-.264f,.574f}},
                    {.699f,{-.152f,-.041f,.612f}},
                    {.822f,{-.177f,.038f,.6f}},
                    {.889f,{-.097f,-.246f,.538f}},
                    {.949f,{.069f,-.457f,.348f}},
                    {1.f,{.06f,-.521f,.133f}}
                };
                float lift=stop*ease(.164f,.434f,t);
                V hand=span(MotionKey::sample(trail,t),side);
                l.toward(l.root+hand,hand,x*side,lift);
                pole=lerp(pole,-f*.517f+x*(side*.237f),lift);
                press=lerp(press,0,lift);
            }
        }
    }
};

// Transfer from the reaching heel into a running jump. Let the
// high hand sweep toward the cheek while the opposite elbow leads
// the backswing. Both continue through the change of support.
struct SlideLift : Anatomy {
    static constexpr float span=.257f;
    float age=span,lead=0;
    struct Arm {V upper,lower,dorsal;};
    Arm prior[2]{};
    void begin(float side,const std::array<Limb,2>& arms,Basis rib){
        lead=side;
        age=0;
        for(int i=0;i<2;i++){
            const auto& a=arms[i];
            Basis frame{rib.x,rib.y,i?rib.z:-rib.z};
            prior[i]={frame.local(norm(a.joint-a.root)),frame.local(norm(a.end-a.joint)),frame.local(a.normal)};
        }
    }
    void advance(const Runner& r,std::array<Limb,2>& arms,Basis rib){
        if(r.reach.left>0||r.wall||r.roll>0||r.grip.active||
           r.slideLead!=lead||r.verticalJump.weight>0){age=span;return;}
        age+=tick;
        float u=age/span;
        float blend=ease(1.f,.588f,u);
        for(int i=0;i<2;i++){
            if(r.palms[i].fixed)continue;
            bool drive=i==(lead>0);
            V upper,lower;
            if(drive){
                float settle=ease(.046f,.924f,u);
                upper=lerp(V{-.173f,.08f,.921f},V{.48f,-.83f,.322f},settle);
                lower=lerp(V{.72f,.645f,.051f},V{.683f,.684f,-.168f},settle);
            }else{
                float back=ease(.176f,.946f,u);
                upper=lerp(V{-.043f,-.911f,.414f},V{-.716f,-.499f,.487f},back);
                lower=lerp(V{.95f,-.318f,.073f},V{-.083f,-.974f,.22f},back);
            }
            auto& a=arms[i];
            const auto& from=prior[i];
            Basis frame{rib.x,rib.y,i?rib.z:-rib.z};
            V arm=norm(lerp(from.upper,upper,ease(0,.516f,u)));
            V fore=norm(lerp(from.lower,lower,ease(0,.548f,u)));
            V elbow=norm(lerp(norm(a.joint-a.root),frame*arm,blend));
            V hand=norm(lerp(norm(a.end-a.joint),frame*fore,blend));
            V back=Limb::carry(from.dorsal,from.lower,fore);
            a.joint=a.root+elbow*humerus;
            a.end=a.joint+hand*forearm;
            a.aim(lerp(a.along,hand,blend),lerp(a.normal,frame*back,blend));
        }
    }
};

} // namespace gs
