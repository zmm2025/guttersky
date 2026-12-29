#pragma once
#include "city.hpp"

namespace gs {
constexpr float tick=1.f/120.f;
constexpr float height=1.8f, crouched=.96f, radius=.31f;
struct Input {
    float sideways=0,advance=0,lookX=0,lookY=0;
    bool jump=false,jumpDown=false,duck=false,walk=false,use=false;
};
enum class Cue:u8 { Step,Jump,Land,Skid,Vault,Kick,Wall,Boost,Reset,Check,Finish,Select,Flip,Plant,Stride,Pass,Drift,Servo,Couple,Vent,Arrival,Departure,Brake,Depart,Grip,Loose,Tray,Delivery,Dip,Strike,Stamp,Effort,Brush,Rustle,Hanger,Toll };
struct TransitSound {
    float lift=0,liftPan=0,train=0,trainPan=0,pitch=1;
    float mail=0,mailPan=0,sorting=0;
    float press=0,pressPan=0,phase=0;
    float rope=0,ropePan=0,ropePitch=1,crossing=0,passage=-1;
};
enum class Tread:u8 { Default, Timber, Slate, Metal, Tile, Canvas };
inline Tread footing(const Solid& ground){
    if((ground.kind==Kind::Bend||ground.kind==Kind::Awning)&&
       (ground.key&(Laundry|Band))==(Laundry|Band))return Tread::Canvas;
    if(ground.kind==Kind::Bend&&(ground.key&Footbridge::spanTag)==Footbridge::spanTag){
        if(ground.key&Shop)return Tread::Timber;
        if(ground.key&(Station|Overlook))return Tread::Tile;
        return Tread::Metal;
    }
    if(ground.kind==Kind::Cask)return Tread::Timber;
    if(ground.kind==Kind::Cladding){
        switch(Finish(ground.key)){
            case Finish::Wood:case Finish::Plank:return Tread::Timber;
            case Finish::Shale:return Tread::Slate;
            case Finish::RedCanvas:case Finish::GreenCanvas:
            case Finish::OchreCanvas:case Finish::BlueCanvas:return Tread::Canvas;
            case Finish::CastIron:case Finish::Copper:case Finish::Zinc:return Tread::Metal;
            default:break;
        }
    }
    if(ground.kind==Kind::Bend&&(ground.key&(Laundry|Shelter))==(Laundry|Shelter)){
        if(ground.key&Intake)return Tread::Slate;
        if(ground.key&Shop)return Tread::Timber;
        if(ground.key&Drum)return Tread::Metal;
        return Tread::Tile;
    }
    return Tread::Default;
}
struct SoundEvent {Cue type;float amount,pan;Kind surface;Tread tread=Tread::Default;};
struct Events {
    std::vector<SoundEvent> sounds;
    void emit(Cue type,float amount=1.f,float pan=0,Kind surface=Kind::Concrete,Tread tread=Tread::Default){
        if(sounds.size()<32)sounds.push_back({type,amount,pan,surface,tread});
    }
};
enum class Action { Idle,Run,Walk,Jump,Fall,Slide,Duck,Wall,Vault,Mantle,Roll,Updraft,Float,Ascent,Swing };
inline const char* label(Action a){
    constexpr const char* names[]={"Still","Run","Walk","Jump","Freefall","Slide","Duck","Wall run","Vault","Climb","Roll","Updraft","Low gravity","Wall step","Swing"};
    return names[int(a)];
}
struct Reach {
    float left=0, duration=1, rise=0, carry=0;
    V from{},to{},hand{},dir{};
    bool high=false;
    u32 carrier=0;
    float lead=-1;
    bool planted=false;
    float approach=0,allowance=0,eyeHeight=0,incoming=0,inset=0,depth=0;
    bool spring=false;
    float preload=.31f,takeoffDrop=0;
    V edge=X,normal=Y;
    // Offsets from the hand travel in the frame of the moving sill.
    std::array<V,2> foothold{},press{};
    V stepOn{};
    Kind coping=Kind::Concrete;
    Tread topTread=Tread::Default;
    // A low crossing can finish with a shoe already on the far side.
    // The last fingers can still be on the cap at that instant. Keep
    // this clock running while control passes back to the stride.
    float crossing=0,runOut=0;
    bool released=false;
    static constexpr float catchTime=.554f;
    // While the glove is down, advance with distance along the cap.
    // Anchoring the hands to a percentage of the whole jump lets the
    // body pass a stationary arm at speed. After release the feet use
    // the predicted time to the deck, including a drop behind a rail.
    float sweepRate=0,descent=0;
    // Round off the collision impulse over the last part of extension
    // and the first part of compression. Keep the centre of mass moving
    // after the sole meets the deck.
    float impactRise()const{
        if(descent<=0||released)return 0;
        float fall=std::clamp(24.8f*descent-.865f,2.1f,11.8f);
        float width=.026f;
        float t=runOut-descent;
        float top=sq(std::max(0.f,1.f-fabsf(t)/width));
        float sink=ease(-.021f,.057f,t)*ease(.174f,.064f,t);
        return fall*(.22f*width*top-.0044f*sink);
    }
    // A hold brings the opposite shoe through to the same rail.
    // A short tap leaves the ordinary one-hand vault in place.
    float gather=0,send=0,depart=0;
    float pushHeight(float gap)const{
        return .517f+.033f*ease(.337f,.891f,gap)+.116f*ease(.359f,-.034f,gap);
    }
    float impulse()const{
        // Start driving before the launch frame. A little flexion is
        // left at the ankle when the collision shape starts to climb.
        float f=sat(runOut/.061f);
        return -.102f*(1-(1-f)*sq(1.f-f))*ease(.191f,.061f,runOut);
    }
    bool pushed()const{return send>0;}
    float brace()const{
        float w=smooth(gather);
        if(pushed())return w;
        return w*ease(.356f,.166f,vaultTime());
    }
    // While the hand carries weight, the hips pass the cap more slowly
    // than the running pace. Integrate the two changes of speed. Fit the
    // middle to whole ticks so the last step off the wall, like the first
    // step in, has the runner's free velocity without a catch-up frame.
    float passage=0;
    void advanceVault(float dt){
        passage+=dt;
        float speed=4.16f*sweepRate;
        float distance=duration*speed;
        float peak=std::min(6.71f,speed);
        float before=(duration-crossing)*speed;
        float run=std::max(0.f,before-1.543f)/speed;
        float enter=2.f*std::clamp(.682f*before,.394f,1.027f)/(speed+peak);
        float exit=2.f*std::min(.517f*distance,1.163f)/(speed+peak);
        float middle=distance-speed*run-.5f*(speed+peak)*(enter+exit);
        float total=run+enter+exit+middle/peak;
        total=dt*roundf(total/dt);
        if(passage>total-.5f*dt){left=0;return;}
        float ramp=.5f*(enter+exit);
        float low=(distance-speed*(run+ramp))/(total-run-ramp);
        auto area=[](float u,float span){
            float f=sat(u/span);
            return span*f*f*f*(1.f-.5f*f)+std::max(0.f,u-span);
        };
        float load=area(passage-run,enter)-area(passage-total+exit,exit);
        left=duration-passage+load*(1.f-low/speed);
    }
    bool fast()const{return sweepRate>0;}
    float recovery()const{return pushed()?runOut:std::max(0.f,runOut-descent);}
    float vaultTime()const{
        if(crossing<=0)return 0;
        if(pushed())return send+runOut*1.97f;
        if(descent>0){
            float x=(crossing-left)*sweepRate;
            float load=std::min(x,.186f);
            if(load<0)load*=1.f-.269f*ease(1.276f,2.756f,sweepRate);
            float slide=std::min(.094f,std::max(0.f,x-.186f)*.433f);
            float fall=std::min(runOut/descent,1.f);
            return load+slide+(.283f-slide)*fall+recovery();
        }
        return (fast()?.469f:catchTime)*(1.f-left/crossing)+runOut;
    }
    float handTime()const{
        float t=vaultTime();
        if(fast()){
            float peel=.063f*brace()*ease(.016f,.168f,t);
            return (t+peel)*3.068f;
        }
        // The exit shoulder comes to the end of its reach sooner
        // over a wide wall or with a long diagonal step off the lip.
        float early=.131f*ease(.174f,.458f,depth)+.058f*ease(.921f,1.15f,rise)+
                    .041f*ease(3.53f,4.97f,approach)+.031f*ease(.31f,.579f,fabsf(dot(edge,dir)));
        // A short parapet is further below the shoulder at heel
        // strike. The distance grows with an outside-hand turn.
        early+=.114f*ease(.813f,.604f,rise)+.091f*ease(.053f,.29f,dot(edge,dir)*lead);
        early=std::min(.218f,early);
        return t+early*ease(.161f,.674f-early,t);
    }
    float contact()const{
        if(released)return 0;
        float t=handTime();
        if(fast())return ease(-.243f,-.006f,t)*ease(.696f,.597f,t);
        return ease(-.105f,.0f,t)*ease(.681f,.612f,t);
    }
    static constexpr float follow=.583f;
    float crossingWeight()const{
        return crossing>0&&!released?ease(0,fast()?.081f:.139f,duration-left)*ease(follow,.242f,recovery()):0.f;
    }
    // The envelope matches speed at both ends and spends the middle
    // of a short crossing slower. This avoids a velocity step when
    // control goes back to the player on the far side.
    float crossingFraction(float u)const{
        float speed=dot(to-from,dir)/duration;
        auto run=[](float x){float w=std::max(0.f,1.f-x/.366f);return x*w*w*w;};
        return u+(approach/speed-1.f)*run(u)-(carry/speed-1.f)*run(1.f-u);
    }
    // Rise just enough to clear the cap. The spine and eyes follow a
    // shallower arc independent of the collision volume.
    V crossingPoint(float u,V up)const{
        V at=lerp(from,to,crossingFraction(u));
        float gap=dot(at-hand,out());
        float toFace=gap-inset*dot(out(),-dir);
        float lift=ease(.893f,.273f,toFace)*ease(-depth-.421f,-depth-.307f,toFace);
        return at+up*((dot(hand-at,up)+.047f)*lift);
    }
    float passingEye()const{
        float t=vaultTime();
        if(fast()){
            float riseUp=ease(-.239f,.032f,t);
            float fold=ease(-.047f,.109f,t)*ease(.323f,.137f,t);
            float neck=rise+.949f+.131f*ease(.117f,.357f,t)-.079f*fold;
            if(descent>0)neck+=brace()*(.083f*ease(-.101f,.127f,t)+.079f*ease(.087f,.188f,t));
            if(descent<=0){
                // The eye is above the rising hip, then leads it down.
                // Reach the normal eye line one step beyond the mat.
                float leave=ease(.226f,.495f,t);
                float sink=.069f*ease(.382f,.557f,t)*ease(.703f,.571f,t);
                neck=rise+.939f+.059f*ease(.139f,.299f,t)-.057f*fold;
                return lerp(lerp(eyeHeight,neck,riseUp),1.657f+dot(to-from,normal),leave)-sink;
            }
            return lerp(lerp(eyeHeight,neck,riseUp),1.631f+dot(to-from,normal),ease(.357f,.556f,t));
        }
        float dip=ease(-.323f,-.102f,t)*ease(.163f,-.071f,t);
        float high=ease(-.071f,.283f,t)*ease(.712f,.369f,t);
        return lerp(eyeHeight-.095f*dip,rise+.948f,high);
    }
    float lateJump()const{return ease(.068f,.27f,takeoffDrop);}
    float shortPull()const{return ease(1.918f,1.168f,rise);}
    float drive(int i)const{
        if(len2(foothold[i])<.001f)return 0;
        float t=phase();
        bool first=i==(lead>0);
        return ease(.016f,first?.116f:.142f,t)*
               (first?ease(.54f,.379f,t):ease(.463f,.204f,t));
    }
    float roll(V hip,V pad)const{return -1.038f*ease(-.178f,.536f,dot(hip-pad,-out()));}
    float plantTime()const{return .817f-.074f*shortPull();}
    V out()const{return norm(cross(edge,normal),-dir);}
    float seatTime(int handIndex)const{
        return ((handIndex==(lead>0))?.468f:.566f)+.033f*ease(1.57f,2.148f,rise);
    }
    float releaseAt(int i)const{
        float top=plantTime();
        return i==(lead>0)?std::max(top-.212f,seatTime(!i)+.065f):top-.018f;
    }
    float release(int i)const{
        float start=releaseAt(i);
        return ease(start,start+.186f,phase());
    }
    V rollPalm(int handIndex,V up)const{
        if(len2(press[handIndex])<.001f)return {};
        float start=seatTime(handIndex);
        float f=ease(start,start+.093f,phase());
        return press[handIndex]*f+up*(.039f*4.f*f*(1.f-f));
    }
    float phase()const{return sat(1.f-left/duration);}
    V lip()const{return hand+(high?out():-dir)*inset;}
    // The knees tuck under the chest to clear the corner. On an inclined
    // approach the collision capsule also has to round the end of the
    // wall. Carry the torso over on the arc of the supporting arms.
    V transfer(V feet,V up)const{
        float t=phase();
        V away=norm(reject(out(),up),-dir);
        float grip=.344f-.047f*shortPull();
        float start=dot(from-lip(),away);
        float closing=std::max(0.f,dot(dir,-away))*approach;
        float q=sat(t/.253f);
        float approachStep=std::min(closing*duration*.253f,2.33f*std::max(0.f,start-grip));
        float catchAt=lerp(start,grip,smooth(q))-approachStep*q*sq(1.f-q);
        float gap=catchAt-.198f*ease(.381f,.836f,t);
        float lead=ease(.0f,.174f,t)*ease(.946f,.658f,t);
        feet-=edge*(dot(feet-hand,edge)*ease(.0f,carrier?.193f:.425f,t)*ease(1.f,.71f,t));
        return feet+away*((gap-dot(feet-lip(),away))*lead);
    }
    float gaze()const{
        float t=phase();
        float catchAngle=lerp(.034f,.421f,ease(1.48f,2.066f,rise));
        return lerp(catchAngle,-.524f,ease(.227f,.613f,t))*ease(1.058f,.713f,t);
    }
    // The chest reaches the edge just before the elbows straighten.
    // The fingers keep their load while the shoulders pass the wrists.
    float chestGap()const{
        float t=phase();
        float start=.408f+.028f*ease(1.76f,2.38f,rise)-.101f*shortPull();
        float over=ease(start,.846f-.114f*shortPull(),t);
        return .301f-.576f*over-1.236f*ease(.776f,1.115f,t);
    }
    // Height of the hips relative to the sill. The incoming rise dies in
    // the catch, then the planted shoe and the arms take over together.
    float hips(float t)const{
        float start=.905f-rise;
        float drop=ease(.87f,2.18f,rise);
        float hang=std::max(start,std::clamp(start+.123f,-.813f,.114f));
        float q=sat(t/.211f);
        float speed=std::clamp(incoming*duration*.211f,-.24f,.716f+.687f*std::max(0.f,hang-start));
        float catchAt=lerp(start,hang,smooth(q))+speed*q*sq(1.f-q);
        catchAt-=(.018f+.039f*drop)*ease(.167f,.284f,t)*ease(.394f,.284f,t);
        float press=.519f;
        return catchAt+(press-std::min(press,hang))*ease(.245f,.754f,t)
            +(.918f-std::max(press,hang))*ease(.783f,1.072f,t);
    }
};
struct Gravity {float mix=0;};
// Contacts are stored in simulation space until the limb unloads. A new
// sample is taken at touchdown, never by following the eye down the wall.
enum class Support:u8 { None, Floor, Wall, Climb, Ledge };
struct Footprint {
    V at{},normal=Y,along=-Z;
    u32 carrier=0;
    float weight=0,first=0;
    Support surface=Support::None;
    bool fixed=false;
    void rebase(Frame3 frame){
        at=frame.point(at);normal=frame.b*normal;along=frame.b*along;
    }
    void moveWith(const Solid& s,float dt){
        at=s.carry(at,dt);
        normal=s.turnWith(normal,dt);
        along=s.turnWith(along,dt);
    }
    void place(const RayHit& hit,V direction,Support type){
        const Solid& s=*hit.hit;
        normal=s.stairs()?s.localUp:hit.normal;
        at=s.treadAt(hit.point);
        along=norm(reject(direction,normal),Basis::along(normal).x);
        carrier=s.kind==Kind::Carrier?s.key:0;
        surface=type;fixed=true;first=0;
    }
};
struct Runner {
    Gravity gravity;
    std::array<Footprint,2> soles{},palms{};
    // Keep the water strikes in survey coordinates like the feet. A
    // replay can scrub back through a splash, even across a gravity fold.
    struct Wake {
        V at{},normal=Y,along=-Z;
        float age=2.f,strength=0;
        u32 seed=0;
        static constexpr float life=.913f;
        void rebase(Frame3 f){
            if(age<life){at=f.point(at);normal=f.b*normal;along=f.b*along;}
        }
    };
    std::array<Wake,6> wakes{};
    unsigned splashes=0;
    void displace(V point,V normal,V direction,float strength){
        auto& mark=wakes[splashes%wakes.size()];
        mark={point,normal,norm(reject(direction,normal),Basis::along(normal).x),0,strength,++splashes};
    }
    void disturbWater(bool landed){
        if(!grounded||groundKind!=Kind::Channel)return;
        V spot=p+(up-floorN)*radius;
        if(landed&&strike>.15f){
            displace(spot,floorN,v,.85f+impact*.615f);
        }else if((skid>.47f||roll>0)&&len2(v)>3.f){
            auto& last=wakes[(splashes+wakes.size()-1)%wakes.size()];
            if(last.age>.132f||len2(spot-last.at)>sq(1.42f))
                displace(spot,floorN,v,.783f);
        }
    }
    float shorten[2]{};
    // The collision arc starts on the input tick. The runner finishes
    // loading the takeoff leg and rolls over the ball of that foot.
    struct Takeoff {
        Footprint sole{},other{};
        bool carries(int i,float side)const{return i==(side>0)||other.fixed;}
        V base{};
        float age=0,land=0,lift=0,lower=0,push=0,roll=0,approach=0,pressSpeed=0;
        float window=1.f,launch=0;
        float contact() const{
            if(!sole.fixed||age>lift+.068f)return 0;
            float press=land>0?ease(0,land,age):1.f;
            return press*ease(lift+.068f,lift,age);
        }
        float extend() const{return ease(land,land+std::max(.051f-.027f*roll,lift-land),age);}
    } takeoff;
    // The plant can start a fraction of a stride after a jump press.
    // Keep its actual release time after the toe anchor has expired.
    struct Leap {
        bool active=false;
        float release=0,pace=0,remaining=1,brake=0;
        bool stepOff=false;
        float draft=0;
    } leap;
    // A duck in free fall gathers the legs under the hips. Only
    // part of the change in capsule height reaches the head.
    float airborneTuck()const{
        if(!leap.active||grounded)return 0;
        return ease(.068f,.174f,airTime)*ease(.046f,.184f,leap.remaining);
    }
    // A jump from complete rest has no incoming stride. Keep the
    // capsule on the floor while loading both feet. Player movement
    // can convert the dip into a running push. Coming off a planted
    // heel, first bring the other foot under the hips.
    struct StandingJump {
        enum Phase { Idle, Loading, Flight, Settling, Leaving };
        Phase phase=Idle;
        static constexpr float load=.825f,air=.625f,gravity=9.81f;
        // Gather the loose foot, change support and square the
        // leading foot before extending both legs into the jump.
        static constexpr float transfer=.377f,fromHip=transfer+.287f;
        float time=0,weight=0;
        bool airborne=false;
        float prior=0,overlap=0;
        float duration=air,overhead=0,tight=0;
        float front=0,side[2]{},duck=0;
        float heelStart=0;
        V steer{};
        static constexpr float arc(float t){return .5f*gravity*t*(air-t);}
        float advance(float dt)const{return dt*air/duration;}
        void loadAgain(){
            // Absorb a buffered jump through the same two feet. Continue
            // the preceding catch while the next backswing gathers.
            heelStart=0;steer={};
            prior=time;
            float reset=ease(.96f,1.46f,prior);
            time=-lerp(.544f,load,reset)-.181f*ease(.91f,air,prior);
            overlap=.266f;
            phase=Loading;
        }
        void tick(float dt){
            if(phase==Idle)return;
            if(phase!=Leaving||time>=0)time+=phase==Flight?advance(dt):dt;
            if(overlap>0){
                prior+=dt;
                overlap=std::max(0.f,overlap-dt);
            }
            if(phase==Leaving){
                float rate=airborne&&time>0?3.172f:5.42f;
                weight=std::max(0.f,weight-dt*rate);
                if(weight==0)phase=Idle;
            }else{
                weight=std::min(1.f,weight+dt*9.4f);
                if(phase==Settling&&time>air+1.074f)phase=Leaving;
            }
        }
        float blend()const{return smooth(weight);}
    } verticalJump;
    // The same shoe positions anchor a quiet stance, a start and
    // a two-foot jump. A small stagger leaves both balls loaded.
    static V stanceOffset(V face,V across,float side,float crouch=0){
        return across*(side*(.146f+crouch*.033f))+face*(side*.018f-.037f+.028f*crouch);
    }
    bool standingRoom(Scene scene,float dt){
        if(len2(torso)<.9f)torso=forward;
        V across=cross(torso,up);
        auto sole=[&](float side){
            V heel=p+stanceOffset(torso,across,side);
            return ray(heel+up*.14f,-up,.154f,scene);
        };
        auto a=sole(-1),b=sole(1);
        if(!a||!b||fabsf(a.t-b.t)>.016f)return false;
        float room=3.f,front=1.2f,back=.95f;
        for(float x:{-.251f,0.f,.251f}){
            V base=p+across*x;
            if(auto roof=ray(base+up*.89f,up,room-.89f,scene))
                room=std::min(room,.89f+roof.t);
            for(float y:{.75f,1.32f,1.82f}){
                if(auto face=ray(base+up*y,torso,front,scene))front=face.t;
                if(auto rear=ray(base+up*y,-torso,back,scene))back=rear.t;
            }
        }
        // Reserve clearance for the hood. Use whole physics ticks so
        // the feet reach their last airborne pose together at impact.
        using Stand=StandingJump;
        auto& jump=verticalJump;
        float span=std::max(.031f,room-height-.088f);
        float duration=sqrtf(8.f*span/Stand::gravity);
        jump.duration=std::min(Stand::air,std::floor(duration/dt)*dt);
        jump.overhead=ease(2.99f,2.719f,room);
        jump.tight=std::max(ease(1.162f,.828f,front),ease(.86f,.599f,back));
        jump.front=ease(.592f,.312f,front);
        jump.duck=ease(2.008f,1.876f,room);
        for(int i=0;i<2;i++){
            V axis=i?across:-across;
            float gap=.643f;
            for(float y:{.77f,1.41f,1.98f}){
                auto face=ray(p+up*y,axis,.813f,scene);
                if(face){
                    float along=dot(axis,-face.normal);
                    float distance=dot(p+up*y-face.point,face.normal);
                    gap=std::min(gap,lerp(.643f,distance,ease(.307f,.508f,along)));
                }
            }
            jump.side[i]=ease(.527f,.359f,gap);
        }
        return true;
    }
    // Displacement of the load-bearing leg, in metres. A running
    // catch has less time before the shoe rolls off the ground. A
    // two-foot catch can keep yielding through the next quarter second.
    struct Landing {
        float depth=0,speed=0,rate=13.f,head=0;
        static constexpr float paired=.34f;
        bool feet=false;
        void catchFall(float down,float pace){
            feet=pace<paired;
            float stride=ease(.42f,8.7f,pace);
            // A long drop still needs flexion at the knee and hip when
            // the next foot is already reaching down a flight of steps.
            // Let the load out through that step. A flat running jump
            // keeps its quicker return and a shorter stance.
            float hard=ease(9.57f,14.83f,down);
            rate=lerp(12.42f,lerp(25.f,14.76f,hard),stride);
            float yield=lerp(.361f,.819f,hard);
            speed=std::min(10.47f,down*.896f)*lerp(1.f,yield,stride)*ease(2.17f,6.88f,down);
        }
        void advance(float dt,bool supported){
            // The neck follows compression instead of receiving the
            // entire ground impulse on the first frame of contact.
            if(depth==0&&speed==0&&head==0)return;
            head=damp(head,depth,48.f,dt);
            if(depth==0&&head<.00012f)head=0;
            // Closed form of a critically damped return. Keep the
            // velocity continuous if the next jump comes in early.
            float w=supported?rate:std::max(rate,28.f);
            float decay=expf(-w*dt);
            float v=(speed+w*depth)*dt;
            depth=std::max(0.f,(depth+v)*decay);
            speed=(speed-w*v)*decay;
            if(depth<.00012f&&speed<0)depth=speed=0;
        }
    } absorption;
    // A running step is bracketed by two actual forefoot contacts. Keep
    // the anchors in world space so neither gravity folds nor a look
    // around during the transfer can move a loaded shoe.
    struct RunningStep {
        bool active=false;
        V travel{},origin{},axis=Y;
        Footprint push{},land{},gather{};
        Kind material{};
        Tread surface{};
        float side=0,distance=0,span=0,rise=0,arc=0,age=0,release=0;
        float approach=0,reach=0,runout=0,start=0,tail=0;
        static constexpr float toeInset=.052f;
        float rim=0; // Distance from the launch toe to the far edge.
        float quick=0; // A short landing taken on the forefoot.
        float through=0; // Time and room to run out of the landing.
        static constexpr float recover=.106f;
        float touch()const{return span-reach;}
        float second()const{return span-.031f+.094f*quick;}
        float stroke()const{
            if(span<=0)return 0;
            float stance=release+approach,flight=touch()-release,ground=reach+runout;
            // Join stance to flight with a common velocity at the shoe
            // events. A long bound mustn't freeze the arms at toe-off.
            auto pass=[](float u,float a,float b){
                return smooth(u)+u*(1.f-u)*(a*(1.f-u)-b*u);
            };
            float takeoff=2.f/(stance+flight),contact=2.f/(flight+ground);
            if(distance<=-approach)return .5f*(distance+approach)/stance;
            if(distance<release)return .5f*pass((distance+approach)/stance,1.f,stance*takeoff);
            if(distance<touch())return .5f+.5f*pass((distance-release)/flight,flight*takeoff,flight*contact);
            float u=(distance-touch())/ground;
            return 1.f+.5f*(u>=1.f?u:pass(u,ground*contact,1.f));
        }
        float weight()const{
            float entry=ease(0,std::clamp(-approach-start,.228f,.591f),distance-start);
            float exit=active?1.f:sat(tail/recover);
            return entry*smooth(exit)*ease(runout+.421f,runout-.127f,distance-span);
        }
        // Roll over the ball of the foot as the hip passes it. A
        // low running step stays flat longer than an upward push.
        float rocker(float t,bool pushOff)const{
            if(!pushOff)return -1.132f*ease(.273f,.62f,t);
            float vertical=std::max(ease(.139f,.504f,rise),ease(.071f,.217f,arc));
            float start=lerp(.367f,.289f,vertical)-.042f*through;
            float end=lerp(.78f,.643f,vertical)-.066f*through;
            return -1.201f*ease(start,end,t);
        }
        // Track the belt between the two pressure intervals. Match its
        // vertical velocity to a ballistic flight on both sides. The
        // loaded knee can then yield without making a second hop.
        float hipHeight()const{
            const float landAt=touch();
            const float flight=landAt-release;
            float climb=ease(.138f,.529f,rise),longJump=ease(.094f,.239f,arc);
            float leave=.919f+.163f*climb+.099f*longJump+.018f*quick+.04f*through;
            float land=rise+.879f-.016f*climb+.063f*longJump-.049f*quick-.016f*through;
            float in=(land-leave+4.f*arc)/flight;
            float out=(land-leave-4.f*arc)/flight;
            auto join=[](float x,float width,float start,float end,float a,float b){
                float t=sat(x/width);
                return lerp(start,end,smooth(t))+width*t*(1-t)*(a*(1-t)-b*t);
            };
            if(distance<release){
                float low=-.092f-.151f*longJump-.073f*through;
                float crouch=.91f+.067f*climb+.021f*longJump-.024f*through;
                if(distance<low)
                    return join(distance+approach,low+approach,.913f+.037f*climb,crouch,-.061f,0);
                float u=(distance-low)/(release-low);
                float load=4.f*u*(1.f-u);
                float push=(.018f*climb+.033f*longJump)*sq(load)*(.726f+.611f*u);
                push=lerp(push,.011f*load*load*load,through);
                return join(distance-low,release-low,crouch,leave,0,in)+push;
            }
            if(distance<landAt){
                float u=(distance-release)/flight;
                return lerp(leave,land,u)+4.f*arc*u*(1.f-u);
            }
            float sink=.346f+.074f*longJump+.068f*through;
            float low=rise+.869f-.019f*climb+.006f*longJump-.058f*quick-.071f*through;
            float past=distance-landAt;
            if(past<sink)return join(past,sink,land,low,out,0);
            return join(past-sink,reach+runout-sink,low,rise+(gather.fixed?.854f:.916f),0,gather.fixed?0.f:.067f);
        }
        float elevation(float at)const{
            // On a lower landing the centre can pass the lip before
            // the back of the capsule clears it. Keep the launch plane
            // until the runner is level with the outside of the edge.
            float begin=rise<0?toeInset+radius:-.078f;
            float end=touch()-.045f;
            if(rim>0&&rise>0)end=std::min(end,rim-radius);
            float level=rise*ease(begin,std::max(begin+.38f,end),at);
            float t=sat((at+.027f)/(span-.174f));
            float weight=t*(1.f-t);
            return level+arc*(4.f*weight)*ease(0,.238f,std::min(t,1.f-t));
        }
        void rebase(Frame3 f){
            travel=f.b*travel;origin=f.point(origin);axis=f.b*axis;
            push.rebase(f);land.rebase(f);gather.rebase(f);
        }
    } step,previousStep;
    bool planStep(Scene scene,V travel,bool jump);
    bool runStep(Scene scene,Input input,V wish,float dt,Events& ev);
    void leaveGround(Scene scene,V base);
    void takeoffStep(float dt);
    float jumpDrive()const{
        if(!takeoff.sole.fixed)return 0;
        float off=takeoff.age-takeoff.lift;
        return ease(.221f,.109f,off)*ease(.1f,.89f,takeoff.approach);
    }
    float takeoffLoad() const{
        if(wall||scramble.active||reach.left>0||grip.active)return 0.f;
        return takeoff.contact();
    }
    bool plantedPair()const{
        bool braced=verticalJump.phase==StandingJump::Loading||verticalJump.phase==StandingJump::Settling;
        return (braced||(absorption.feet&&absorption.depth>0))&&grounded&&speed()<Landing::paired&&!slide&&
               !wall&&!grip.active&&roll<=0&&reach.left<=0&&!seat.active;
    }
    V gait{},torso{};
    float brush=0,sweep=0,sweepPast=0;
    float kickOff=1.f,skid=0,landingSoon=0,wallSoon=0,impact=0,gatherLow=0,gatherHand=0;
    float footPhase(float side)const{return fmodf(stride+(side>0?0.f:pi),tau)/tau;}
    // The first foot finds the wall before the arm can open and take load.
    static constexpr float wallCycle=.401f;
    float wallFollow=0;
    float wallAge() const{return wall?wallTime:wallFollow;}
    float wallStroke() const{return fmodf(wallAge()+wallCycle-.105f,wallCycle);}
    float flight() const{return std::min(airTime,jumpAge);}
    struct Flight {
        float age=0,rise=0,gather=0,spread=0,weight=0;
    } touchdown;
    // Landing ends the physical flight immediately. Let the shoulders
    // and unloaded leg finish the same airborne stroke into compression.
    Flight followThrough()const{
        if(grounded&&strike>0){
            Flight a=touchdown;
            a.age+=.17f-strike;
            a.weight*=ease(.056f,.169f,strike);
            return a;
        }
        return {flight(),dot(v,up),landingSoon,ease(.41f,.63f,airTime-jumpAge),grounded?0.f:airPose};
    }
    struct WallStroke {
        V high,along,speed;
        float time,span;
        explicit WallStroke(const Runner& r){
            high=norm(reject(r.up,r.wallN),r.up);
            along=norm(cross(high,r.wallN))*sign(dot(cross(high,r.wallN),r.v));
            speed=reject(r.v,r.wallN);
            time=r.wallStroke();
            span=.472f/std::max(4.f,len(speed));
        }
        V fingers() const{return norm(along*.623f+high);}
        V reach(const Runner& r) const{
            V body=r.p-r.up*r.takeoff.lower;
            V mid=body-r.wallN*dot(body-r.wallPoint,r.wallN);
            return mid+high*(1.407f+dot(speed,high)*.03f+.266f*r.takeoff.lower)+along*.455f-speed*time;
        }
    };
    float cadence()const{
        float pace=speed();
        float rate=std::min(5.15f,pace/(1.01f+ease(1,10,pace)*1.45f));
        if(grounded&&!slide&&skid<=0&&stairGrade==0){
            // A lengthening stride takes most of the increase up to
            // running speed. The legs turn over faster near top speed.
            float rhythm=1.68f+.24f*pace+.0094f*sq(std::max(0.f,pace-5.f));
            float cycle=std::min(.963f+.653f*pace,rhythm+.23f*pushOff);
            rate=std::min(5.15f,cycle)*std::min(1.f,pace/.963f);
        }
        if(grounded&&brakeLoad>0.f)
            rate=lerp(rate,4.17f+ease(3.f,10.f,pace)*1.13f,brakeLoad);
        if(!grounded||len2(stairStep)<.0001f)return rate;
        // Match the footfalls to a whole number of actual treads.
        // Keep the cadence continuous through a diagonal entry.
        float steps=fabsf(dot(v,stairStep))/len2(stairStep);
        float skip=std::clamp(roundf(steps/4.42f),1.f,5.f);
        float flight=std::clamp(steps/skip,3.89f,5.23f);
        return lerp(rate,flight,ease(3.1f,8.f,steps));
    }
    float strideLength()const{return std::clamp(2.f*speed()/std::max(cadence(),.1f),1.1f,5.68f);}
    u32 carrier=0;
    V supportVelocity{};
    V p{0,.01f,3},v{},up=Y,forward=-Z,floorN=Y,wallN{},wallPoint{},lastWall{};
    float pitch=-.064f,h=height;
    bool grounded=true,wall=false,slide=false,floating=false;
    Action action=Action::Idle;
    Kind groundKind=Kind::Floor;
    Tread tread=Tread::Default,wallTread=Tread::Default;
    V stairStep{},riser{};
    float stairGrade=0,landingRun=0;
    V slideNormal{};
    void onFlight(const Solid& s){
        stairStep=s.stairs()?s.b.z*(2.f*s.r.z/s.risers()):zero;
        riser=s.stairs()?s.localUp:zero;
        stairGrade=dot(s.b.z,riser);
    }
    float coyote=.1f,buffer=0,airTime=0,hang=0,wallTime=0,wallLock=0,wallGrace=0;
    // Seconds on the landing stroke. The first 0.24 s take the
    // load on the feet. The next push comes from the folded leg.
    static constexpr float rollTime=1.456f;
    struct Roll {
        float rate=1,pace=0,prepare=0;
        V direction{},mark{};
        float entry=0,exit=0;
        static float tempo(float speed){return std::clamp(.728f+.151f*speed,1.f,1.937f);}
        // A walking approach needs a longer push from the back toe.
        // Stretch only the rise. First contact and the shoulder turn
        // keep the same timing, as does the whole stroke at a sprint.
        static constexpr float walkRise=.332f;
        float rise()const{return walkRise*ease(5.286f,1.95f,pace);}
        float duration()const{return rollTime+rise();}
        // The first walking stride begins while the torso is still
        // rising. The front heel has already taken the weight.
        float recover()const{return .209f+.416f*rise();}
        float progress(float left)const{
            float elapsed=duration()-left;
            return elapsed-rise()*ease(1.012f,duration(),elapsed);
        }
        static float approachLoad(float speed){return std::clamp(speed/tempo(speed)-1.57f,-.317f,3.396f);}
        // In metres along the floor, measured from touchdown. The
        // impulse through the toes dissipates some of a sprint. Keep
        // the hands and back in a single ground frame until push-off.
        static float distance(float t){
            return 1.57f*t+.77f*ease(.074f,.79f,t);
        }
        float load()const{return approachLoad(pace);}
        float stop(float t)const{
            return .116f*load()*(1.f-sq(sat(1.f-t/.232f)));
        }
        float push(float t)const{
            float step=.639f*rise()*ease(1.143f,1.321f,t);
            return exit*sq(std::max(0.f,t-1.028f))/.856f+step;
        }
        float travel(float t)const{return distance(t)+stop(t)+push(t);}
        float heel()const{return 2.89f+.033f*load()+.266f*rise();}
        float speed(float left,float dt)const{
            return (travel(progress(left))-travel(progress(left+rate*dt)))/dt;
        }
    } landingRoll;
    float rollAge()const{return landingRoll.progress(roll);}
    bool rollBlocked(Scene scene,V heading)const{
        // There must be ground for the shoulder and for the step
        // out. If a roof ends here, absorb the drop on the feet.
        if(dot(floorN,up)<.966f||stairGrade!=0||carrier)return true;
        V base=p+(up-floorN)*radius;
        V along=norm(reject(heading,floorN),forward);
        V side=cross(along,floorN);
        float reach=landingRoll.travel(1.342f)+.271f;
        for(float offset:{-.191f,.191f}){
            for(int i=1;i<=8;i++){
                V high=base+along*(reach*i/8.f)+side*offset+floorN*.163f;
                auto ground=ray(high,-floorN,.231f,scene);
                if(!ground||fabsf(ground.t-.163f)>.051f||dot(ground.normal,floorN)<.995f)return true;
            }
        }
        // The compact collision shape would fit beneath a rail that
        // the swinging feet, or the shoulders on the way up, cannot.
        for(float h:{.47f,.923f,1.331f}){
            V shoulder=base+floorN*h-along*.428f;
            if(!clear(shoulder,along,reach+.856f,.428f,scene))return true;
        }
        return false;
    }
    float slideLock=0,slideTime=0,slideDepth=0,slideSpeed=0,slideLead=1,slideCrouch=0,slideSpan=0;
    bool slideRoof=false;
    // When the player lets both controls go the leading heel can
    // catch, then the folded leg swings through to take the weight.
    Footprint slideHeel{};
    float slideHold=0,slideStand=0,slideDrag=0;
    float slideStop()const{
        return smooth(slideHold)*ease(.003f,.165f,1.f-skid)*ease(.0f,.06f,skid);
    }
    void stopSlide(Scene scene,V horiz,float pace){
        if(pace<2.76f||dot(up,floorN)<.995f||carrier||stairGrade!=0)return;
        V along=norm(horiz,torso);
        if(dot(along,torso)<.889f)return;
        // Let the runner coast through the transfer. Check the
        // whole path and both footprints before relaxing the edge brake.
        float decel=lerp(18.4f,braking,ease(6.13f,9.55f,pace));
        float atHeel=std::max(0.f,pace-.149f*decel);
        float step=std::clamp(.849f-sq(atHeel)/(2*decel),.217f,.541f);
        float span=std::max(.739f+.118f*pace,sq(pace)/(2*decel)+step);
        V across=cross(along,up)*slideLead;
        auto level=[&](V foot){
            auto hit=ray(foot+up*.177f,-up,.236f,scene);
            if(!hit||hit.hit->stairs()||hit.hit->kind==Kind::Carrier||
               fabsf(dot(hit.point-p,up))>.04f||dot(hit.normal,up)<.995f)return RayHit{};
            return hit;
        };
        V spot=p+along*span+across*.354f;
        auto hit=level(spot);
        if(!hit||!level(spot+along*.243f))return;
        V end=p+along*(span-.164f);
        if(!level(end)||!level(end-across*.433f))return;
        for(float d=.243f;d<span-.164f;d+=.304f){
            if(!level(p+along*d))return;
        }
        // Leave room for the capsule to rise and the leading shoe
        // to pass. A clear floor by itself can continue under a wall.
        for(float width:{-.286f,0.f,.354f}){
            V base=p+across*width;
            if(ray(base+up*.184f,along,span+.224f,scene)||
               ray(base+up*1.431f,along,span,scene))return;
        }
        // Carry the hip over the pivot before the free foot comes
        // down. The velocity update precedes integration.
        slideDrag=sq(pace)/(2.f*(span-.164f)+pace*gs::tick);
        slideHeel.place(hit,along,Support::Floor);
        slideHold=1;
        slideStand=1.f/(.733f+.0137f*std::clamp(pace,4.5f,8.f));
    }
    float roll=0,boost=0,plant=0,landing=0,runTime=0;
    float stride=0,eye=1.625f,bob=0,lean=0,airPose=0,reachArm=0,compression=0;
    float recoil=0,recoilV=0,turnLean=0,strike=0,twist=0,fovSpeed=0,dropMeter=0;
    float wallSide=0,jumpAge=8,clearance=height;
    float drive=0,focus=0,underFor=0,vaultPose=0;
    float pushOff=0,stepping=0,brakeLoad=0,brakeSettle=0,previousPace=0;
    static constexpr float braking=24.2f;
    float coast() const{return sq(speed())/(2.f*braking);}
    // On release take a pair of short braking steps. A platform edge
    // can leave room for only one, especially on a moving deck.
    float stopRate(Scene scene,V heading,float pace) const{
        if(pace<3.19f)return 19.4f;
        if(carrier||stairGrade!=0)return 42.f;
        V over=p+heading*(sq(pace)/(2.f*braking)+.16f);
        auto edge=ray(over+up*.36f,-up,.87f,scene);
        return edge&&dot(edge.normal,up)>.66f?braking:42.f;
    }
    // Force falls as the stride opens out. Apply most of the change
    // during the loaded part of each step, including the very first one.
    float acceleration(float pace)const{
        float push=cosf(2.f*stride-1.09f);
        return std::max(3.68f,12.8f-.748f*pace)*(1.f+.144f*push*ease(.35f,4.51f,pace));
    }
    bool passedGate=false;
    int chain=0;
    enum class Link {None,Edge,Slide,Vault,Roll,Kick,Swing};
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
    struct Grip {
        bool active=false,overhead=false;
        float age=0,lock=0,angle=0,rate=0,vertical=0,length=0,hand=0,radius=.052f;
        V pivot{},along{},pole{},entry{};
        float lead=0,speed=0;
        float depth()const{return radius+(overhead?.027f:.044f);}
        static constexpr float recovery=.39f;
        float released()const{return recovery-lock;}
        V inward()const{return -rotate(along,pole,angle);}
        // Follow the ribs around the crossbar. The collision capsule
        // follows a longer arc and comes up under the folded knees.
        float hang(float ready)const{
            return lock>0?1.f-ease(.008f,.251f,released()):ready;
        }
        struct SwingPose { V hips,down; };
        SwingPose hangPose(V feet,V up)const{
            V base=feet+up*.706f;
            V down=along*sinf(angle)-up*cosf(angle);
            float arc=length;
            if(!active&&lock<=0){
                // Arrive with the shoulder already moving along the
                // arc. Take the remaining radial speed up in the reach.
                V line=reject(base-pivot,pole);
                down=norm(line,down);
                arc+=.212f*tanhf((len(line)-arc)/.212f);
            }
            return {base+down*(1.085f-arc),down};
        }
    } grip;
    float swing=0,readyGrip=0;
    bool grab(Scene scene,Input input,Events& ev,float dt);
    struct Seat {
        V top{},from{},axis{},normal{};
        float height=0,tall=0,duration=0,age=0,line=0,length=0,pace=0,lock=0;
        bool active=false;
        unsigned mark=0;
        float bank=0,brake=0,steer=0,release=0;
        float incline=0,load=0,balance=0;
        // The contact point follows the metal. The hips turn across a
        // joint and the trailing palm is still on the previous section.
        V previous{},tangent{};
        bool stair()const{return mark==StairRail::tag;}
        V heading()const{return stair()?tangent:axis;}
        V facing(V up)const{return stair()?norm(reject(up,tangent),normal):normal;}
        float spread(float lag=0)const{
            float t=age-duration-lag;
            return ease(.054f,.663f,t)*ease(1.54f,.789f,t)*(1-release);
        }
        float settle()const{return ease(.683f,1.47f,age-duration)*(1-release);}
        V palm()const{
            float drag=stair()?.351f-.064f*incline+.037f*spread()+.054f*release:.354f;
            float behind=stair()?std::max(drag-line,0.f):0.f;
            return axis*(behind-drag)-previous*behind;
        }
        float clearance(V up)const{
            // The capsule can straddle two slopes on the stairs. Keep
            // room for the steeper face even after crossing its end.
            return radius/(stair()?.82f:std::max(.62f,dot(normal,up)))-radius+.018f;
        }
        V arc(float t,V up)const{
            V point=top+axis*line+up*clearance(up);
            float travel=t+brake*t*(1.f-t);
            V seat=lerp(from,point,travel)+up*(height*4.f*t*(1.f-t));
            if(height>.2f){
                // Push up beside the horizontal rail before swinging the
                // hips across it. Keep forward travel and airtime intact.
                V side=norm(cross(axis,up));
                seat+=side*(dot(point-from,side)*(ease(.19f,1.f,t)-travel));
            }
            return seat;
        }
    } seat;
    float seated=0;
    bool rideRail(Scene scene,const Input& input,Events& ev,float dt);
    Reach reach;
    struct Scramble {
        bool active=false,used=false;
        float age=0,entry=0;
        V out{},contact{};
        float stroke=1;
    } scramble;
    float held=0,spring=0,ascent=0,bound=0;
    // There can be a short drop between the last step on a wall and
    // clearing space for a foot on the deck. Keep reaching at the apex.
    bool seekingLip()const{
        return scramble.used&&!scramble.active&&!grounded&&wallLock>0&&held>0&&
               reach.left<=0&&dot(v,up)<0&&dot(scramble.out,forward)<-.67f&&
               dot(p-scramble.contact,scramble.out)<.527f;
    }
    V right() const{return norm(cross(forward,up),X);}
    V facing() const{return forward*cosf(pitch)+up*sinf(pitch);}
    float vaultLoad(float gap)const{
        return ease(.03f,.788f,reachArm)*ease(2.12f,.49f,gap)*ease(-1.92f,-.283f,gap);
    }
    // The tucked legs and the head travel on different arcs. Rise
    // before the hand touches, carry the hips past the wrist, then
    // unfold into the next stride while the feet descend.
    float vaultHips(float gap)const{
        // Measure from the plane under the palm. On a curve gravity
        // turns several degrees during flight, even over a flat stall.
        // Preserve the difference between the rising capsule and the
        // runner still pushing through the toe on a buffered jump.
        float late=reach.lateJump();
        float height=.943f-reach.takeoffDrop-.045f*late+dot(reach.from-reach.hand,reach.normal);
        // Most of the lift happens on the push from the ground.
        // The knees are already above the rim when the hand loads.
        float rise=sat(reach.phase()/.786f);
        float over=rise*(2.f-rise)-.13f*late*rise*sq(1.f-rise);
        float arc=lerp(height,.493f,over)+.083f*ease(.289f,-.886f,gap);
        if(reach.left<=0)arc+=.267f*std::clamp(dot(p-reach.hand,reach.normal),-.61f,0.f);
        return arc;
    }
    float springHips()const{return lerp(reach.preload,.409f,ease(.31f,.213f,spring));}
    float springLoad()const{return ease(.118f,.31f,spring);}
    float vaultSupport(float gap)const{
        // The arm swings away before the legs have unfolded. Releasing
        // the tuck at the wrist's speed causes another hop after contact.
        if(reach.left>0){
            // Blend out the original jump before its trailing shoe lifts.
            return lerp(ease(.002f,.704f,reachArm),1.f,reach.lateJump());
        }
        return ease(.014f,.077f,reachArm)*ease(-4.328f,-2.121f,gap);
    }
    static constexpr float sitRate=1.724f,standRate=2.211f,heelCatch=.497f,slideBrake=73.f;
    float riseRate()const{
        // Load the knee before coming back onto the ball of the foot.
        // A buffered jump needs the foot at the first available push.
        if(!slideRoof||buffer>0)return standRate;
        return lerp(standRate,1.806f,ease(.68f,.985f,slideDepth));
    }
    bool slidingStep()const{
        return slide&&!seat.active&&slideTime<std::min(.151f,.312f*slideSpan);
    }
    // The first push belongs to the folded leg. Only a committed
    // slide needs the forward weight transfer on the way up.
    float slideDrive()const{
        return ease(.402f,.93f,slideDepth)*ease(.0f,.521f,slideDepth-skid)*ease(.036f,.509f,skid);
    }
    float slideImpact()const{return slideTime-.811f*slideSpan;}
    // The hip hits first, then the ribcage swings down and rebounds
    // against the bracing arm. A long slide settles as it sheds speed.
    float slideLoad()const{
        float t=slideImpact();
        float fall=ease(-.191f,.056f,t);
        float rebound=.413f*ease(.058f,.287f,t);
        float settle=.187f*ease(.328f,.724f,t);
        return (fall-rebound+settle)*ease(3.f,9.5f,speed());
    }
    // As the slide coasts, ease the feet back in. The elbow
    // follows the turn of the ribs before the first planted step.
    float slideGather()const{
        return ease(.191f,.872f,slideImpact())*ease(.28f,.941f,skid);
    }
    float slideRecover()const{
        // A jump can interrupt the fall before the knee is down. Keep
        // the current reach while the last bit of descent is absorbed.
        return ease(.1f,.42f,slideDepth)*ease(.0f,.257f,slideDepth-skid);
    }
    float slideLean()const{return ease(.004f,.293f,skid)*(1.f-slideRecover());}
    float slideRise()const{
        return ease(.447f,.964f,slideDepth)*ease(.0f,.433f,slideDepth-skid);
    }
    float slideSeat()const{
        // Load the last step, fall away from it and land on the outside
        // thigh. Let the fall gather speed until the last part of the
        // descent. The hip comes up over the knee on a different arc.
        float u=sat((skid-.122f)/.824f);
        constexpr float hit=.717f;
        float drop=u<hit?sq(u)/hit:1.f-sq(1.f-u)/(1.f-hit);
        return lerp(drop,ease(.092f,.864f,skid),slideRise());
    }
    float slidePalm()const{
        float palm=skid+.227f*slideDrive()*ease(.362f,.649f,skid);
        return lerp(palm,sat(.394f+1.61f*(skid-.607f)),slideStop());
    }
    // Until the leading knee is straight and the hips have dropped,
    // the outstretched shoe can take the next step. Once the runner
    // commits to the glide it is the folded leg that steps under.
    static constexpr float heelCommit=.541f;
    bool catchFront()const{return slideDepth>.28f&&slideDepth<heelCommit;}
    float shoeCatch()const{
        if(catchFront())return std::max(.209f,slideDepth-.113f);
        return lerp(.209f,heelCatch,ease(.334f,.934f,slideDepth));
    }
    float slideTilt()const{
        float rise=ease(.357f,.943f,slideDepth)*ease(.0f,.64f,slideDepth-skid);
        return (.337f+.097f*ease(.822f,.367f,skid)+.213f*slideLoad()-.173f*slideGather())*(1.f-rise)-.397f*rise;
    }
    float speed() const{return len(reject(v,grounded?floorN:up));}
    bool moving()const{return len2(v)>1.f;}
    void look(float yaw,float tilt){
        forward=norm(reject(rotate(forward,up,-yaw),up),-Z);
        pitch=std::clamp(pitch-tilt,-1.555f,1.485f);
        turnLean=std::clamp(turnLean+yaw,-.35f,.35f);
    }
    void rebase(Frame3 f){
        p=f.point(p);v=f.b*v;forward=f.b*forward;up=f.b*up;floorN=f.b*floorN;stairStep=f.b*stairStep;riser=f.b*riser;
        slideNormal=f.b*slideNormal;
        wallN=f.b*wallN;lastWall=f.b*lastWall;wallPoint=f.point(wallPoint);
        supportVelocity=f.b*supportVelocity;gait=f.b*gait;
        torso=f.b*torso;
        landingRoll.direction=f.b*landingRoll.direction;landingRoll.mark=f.point(landingRoll.mark);
        step.rebase(f);previousStep.rebase(f);
        takeoff.base=f.point(takeoff.base);takeoff.sole.rebase(f);takeoff.other.rebase(f);
        for(auto &foot:soles)foot.rebase(f);
        for(auto& wake:wakes)wake.rebase(f);
        slideHeel.rebase(f);
        for(auto &hand:palms)hand.rebase(f);
        reach.edge=f.b*reach.edge;reach.normal=f.b*reach.normal;
        for(auto& q:reach.foothold)q=f.b*q;
        for(auto& q:reach.press)q=f.b*q;
        reach.stepOn=f.b*reach.stepOn;
        grip.pivot=f.point(grip.pivot);grip.along=f.b*grip.along;grip.pole=f.b*grip.pole;grip.entry=f.b*grip.entry;
        seat.top=f.point(seat.top);seat.from=f.point(seat.from);
        seat.axis=f.b*seat.axis;seat.normal=f.b*seat.normal;
        seat.previous=f.b*seat.previous;seat.tangent=f.b*seat.tangent;
        scramble.out=f.b*scramble.out;scramble.contact=f.point(scramble.contact);
        reach.from=f.point(reach.from);reach.to=f.point(reach.to);reach.hand=f.point(reach.hand);reach.dir=f.b*reach.dir;
    }
    void setVertical(float vertical){v=reject(v,up)+up*vertical;}
    void release(){grounded=false;coyote=0;buffer=0;slide=false;wall=false;wallGrace=0;}
    void launch(float power,Events &ev,Cue type){
        release();setVertical(power);jumpAge=0;
        plant=.11f;recoilV=std::max(-1.25f,recoilV-.56f);
        ev.emit(type,1,0,groundKind,tread);
    }
    // Project the gait to the last footfall. A speed vault takes
    // off on the same side as the supporting hand. Asking a trailing
    // leg to cover the whole stride here can cross both knees.
    float vaultFoot(float distance)const{
        float pace=std::max(1.f,speed());
        float until=std::max(0.f,(distance-1.862f)/pace);
        float phase=footPhase(1.f)+.5f*cadence()*until;
        return cosf(tau*(phase+.046f))>=0?1.f:-1.f;
    }
    // At a measured approach speed the lower foot threads between
    // the planted hand and the leading knee. Only take this line if
    // the far stride is supported. A drop needs the airborne exit.
    bool stepThrough(V dir,const RayHit& face,const RayHit& top,Scene scene,Events& ev){
        if(top.hit!=face.hit||top.hit->form!=Solid::Form::Box||carrier||face.hit->kind==Kind::Carrier||
           face.t<.714f||dot(up,top.normal)<.997f||dot(up,floorN)<.986f)return false;
        float rise=dot(top.point-p,up);
        if(rise<.633f||rise>1.142f)return false;
        V out=norm(reject(face.normal,up));
        float direct=-dot(dir,out);
        if(direct<.767f)return false;
        float depth=2*dot(abs3(top.hit->b.local(out)),top.hit->r);
        bool swift=speed()>4.19f&&(depth>.49f||speed()>=4.89f);
        if(depth<.065f||depth>(swift?.767f:.49f)|| (swift&&face.t<1.278f))return false;
        Reach path;
        path.rise=rise;path.from=p;path.dir=dir;path.normal=up;
        path.coping=top.hit->kind;path.topTread=footing(*top.hit);
        path.edge=norm(cross(up,out));
        float angle=dot(path.edge,dir);
        // A straight approach can go either way. Thread the foot that
        // is free to swing underneath instead of hopping on the loaded leg.
        float phase=footPhase(1.f);
        path.lead=fabsf(angle)>.226f?(angle<0?1.f:-1.f):(phase>.2f&&phase<.7f?1.f:-1.f);
        path.depth=depth;
        if(swift){
            path.sweepRate=1;
            path.lead=vaultFoot(face.t+.238f);
        }
        path.inset=std::min(swift?.253f:.099f,(swift?.422f:.5f)*depth)/direct;
        path.hand=p+dir*(face.t+path.inset)+up*rise;
        V pin=path.hand+path.edge*(path.lead*((swift?.369f:.251f)+.173f*fabsf(angle)));
        auto grip=ray(pin+up*.175f,-up,.23f,scene);
        if(grip.hit!=top.hit||fabsf(dot(grip.point-pin,up))>.013f)return false;
        // Let the index finger hang over a narrow edge, but require
        // enough purchase for the heel of the palm and the thumb.
        for(float side:{-.059f,.059f}){
            auto lip=ray(pin+path.edge*side+up*.069f,-up,.11f,Scene(top.hit,1));
            if(!lip||dot(lip.normal,top.normal)<.983f)return false;
        }
        float beyond=swift?1.266f+.067f*(speed()-4.48f):(depth+.433f)/direct-path.inset;
        V stop=path.hand+dir*beyond;
        auto support=ray(stop+up*.047f,-up,rise+.312f,scene);
        if(!support||dot(support.normal,up)<.99f||support.hit->stairs()||
           support.hit->kind==Kind::Carrier||fabsf(dot(support.point-p,up))>.182f)return false;
        path.to=support.point+up*.001f;
        // At jogging pace catch the falling hip close to the body.
        // Lengthen that step as the approach carries more momentum.
        float reachAhead=swift?.065f:lerp(.084f,.186f,ease(2.33f,4.67f,speed()));
        V step=path.to+dir*reachAhead+path.edge*(.143f*path.lead);
        auto sole=ray(step+up*.09f,-up,.163f,scene);
        if(!sole||dot(sole.normal,up)<.987f||sole.hit->kind==Kind::Carrier||
           fabsf(dot(sole.point-step,up))>.027f)return false;
        path.stepOn=sole.point-path.hand;
        if(!clear(path.to,up,height,radius,scene))return false;
        path.approach=speed();
        path.carry=std::clamp(path.approach,2.421f,4.872f);
        float distance=dot(path.to-path.from,dir);
        float travel=std::max(distance/path.carry,.654f);
        path.duration=path.left=ceilf(travel/tickPeriod())*tickPeriod();
        float load=std::clamp(.914f-.164f*(rise-.84f),.811f,.961f);
        path.carry=std::min(path.carry,1.274f*distance/path.duration);
        path.crossing=std::min(path.duration-.158f,path.duration*(load+beyond)/distance);
        if(swift){
            float approach=(distance-beyond-.755f)/4.219f;
            path.duration=path.left=ceilf((approach+.469f)/tickPeriod())*tickPeriod();
            path.crossing=.469f;
            path.carry=path.approach;
        }
        path.eyeHeight=eye;
        for(int j=1;j<12;j++)
            if(!clear(path.crossingPoint(j/12.f,up),up,crouched+.12f,radius,scene))return false;
        reach=path;
        palms={};
        palms[reach.lead>0].place(grip,-out,Support::Ledge);
        release();h=crouched+.12f;
        ev.emit(Cue::Vault,.712f,0,reach.coping);
        return true;
    }
    void crossLow(Scene scene,Events& ev,float dt){
        V target=reach.crossingPoint(reach.phase(),up);
        for(int k=0;k<3;k++)for(const auto& s:scene){
            auto c=collide(target,up,h,radius,s);
            if(c.depth>0)target+=c.n*(c.depth+.0005f);
        }
        float pace=reach.left>0?dot(target-p,reach.dir)/dt:reach.carry;
        p=target;v=reach.dir*pace;
        if(!reach.planted&&reach.vaultTime()>=0){
            reach.planted=true;
            ev.emit(Cue::Plant,.906f,reach.lead*.4f,reach.coping);
        }
        if(reach.left>0)return;
        airTime=0;jumpAge=.155f;
        auto support=ray(p+up*.063f,-up,.137f,scene);
        if(!support||dot(support.normal,up)<.916f)return;
        p=support.point+up*.0002f;floorN=support.normal;
        grounded=true;groundKind=support.hit->kind;tread=footing(*support.hit);
        onFlight(*support.hit);
        if(clear(p,up,height,radius,scene))h=height;
        // The other leg is already well into its forward swing.
        // A slow exit therefore needs less than a full running step.
        float through=reach.fast()?0.f:.109f*ease(4.91f,2.53f,reach.approach);
        stride=(reach.lead>0?0.f:pi)+tau*through;
        auto step=ray(reach.hand+reach.stepOn+up*.051f,-up,.111f,scene);
        if(step&&dot(step.normal,up)>.93f){
            auto& foot=soles[reach.lead>0];
            foot.place(step,reach.dir,Support::Floor);
            foot.weight=1;
        }
        impact=.22f;strike=.17f;recoilV=-.78f;
        ev.emit(Cue::Land,.359f,reach.lead*.241f,groundKind,tread);
    }
    // Fit the loaded shoulder and the heel of the hand on a continuous
    // strip. Keep the close catch for thin posts, steps and moving loads.
    void prepareVault(Scene scene,const RayHit& top){
        // At speed a deeper counter still clears under the tucked
        // trail leg. Carry the same loaded palm and hip turn over it,
        // with speed in reserve for the heel to clear the back edge.
        float width=.824f+.306f*ease(6.47f,9.71f,reach.approach);
        if(!grounded||reach.high||reach.carrier||reach.approach<4.211f||
           reach.rise<.642f||reach.rise>1.207f||reach.depth>width||
           dot(reach.normal,up)<.994f||dot(floorN,up)<.974f)return;
        V out=reach.out();
        if(dot(-out,reach.dir)<.873f)return;
        float gap=dot(reach.hand-reach.from,reach.dir);
        if(gap<1.177f)return;
        int i=reach.lead>0;
        float inset=std::min(reach.depth*.422f,.253f)-reach.inset*dot(-out,reach.dir);
        V pin=reach.hand-out*inset+reach.edge*(.369f*reach.lead);
        auto hold=ray(pin+up*.143f,-up,.19f,scene);
        if(hold.hit!=top.hit||dot(hold.normal,up)<.99f)return;
        auto rim=fitPad(top,pin,.043f);
        if(!rim||len2(rim.point-pin)>sq(.028f))return;
        palms[i].place(hold,-out,Support::Ledge);
        float travel=dot(reach.to-reach.from,reach.dir);
        float speed=travel/reach.duration;
        reach.sweepRate=speed/4.16f;
        reach.crossing=(travel-gap+.755f+inset)/speed;
        // A ledge can end in a different street. Estimate when the
        // landing leg will have to unfold, without steering the flight.
        reach.descent=.392f;
        for(int k=0;k<2;k++){
            V next=reach.to+reach.dir*(reach.carry*reach.descent);
            auto floor=ray(next+up*.126f,-up,5.16f,scene);
            if(!floor||dot(floor.normal,up)<.69f)break;
            float h=std::max(0.f,floor.t-.126f);
            reach.descent=std::clamp((.865f+sqrtf(sq(.865f)+49.6f*h))/24.8f,.216f,.583f);
        }
    }
    bool startReach(V dir,Scene scene,bool request,Events &ev,bool rising=false){
        if(plant>.07f||boost>0||wall||reach.left>0||dot(dir,forward)<.4f)return false;
        if(!request&&speed()<4.25f)return false;
        float scan=std::clamp(speed()*(request?.25f:.132f)+.22f,.84f,request?3.65f:1.9f);
        bool approach=request&&grounded&&speed()>1.54f&&speed()<=5.25f&&!scramble.active;
        float proximity=scan;
        if(approach)scan=std::max(scan,std::clamp(.927f+speed()*.271f,1.359f,2.244f));
        RayHit face=ray(p+up*.46f,dir,scan,scene);
        if(!face)face=ray(p+up*1.2f,dir,scan,scene);
        // An open balustrade has no surface at shin height. Catch its
        // handrail even when the local gravity slopes across the terrace.
        for(const auto &s:scene){
            if(s.kind!=Kind::Rail||s.key&(Pylon|Under)||!s.near(p,scan+.4f))continue;
            float h=dot(s.c-p,up);
            if(h<.28f||h>1.34f)continue;
            auto hit=ray(p+up*h,dir,scan,Scene(&s,1));
            if(hit&&(!face||hit.t<=face.t+.014f))face=hit;
        }
        if(!face || fabsf(dot(face.normal,up))>.28f || dot(face.normal,dir)>-.48f)return false;
        if(face.hit->kind==Kind::Gate)return false;
        float maxRise=(request?2.45f:1.31f);
        bool bar=face.hit->kind==Kind::Rail;
        V nose=p+dir*(face.t+(bar||approach?.046f:.12f));
        // On a bank the gravity line through the shin can miss a narrow
        // coping or pass far behind it. Follow the plane of the wall up
        // from the actual point of contact to find the lip.
        V climb=up;
        if(scramble.active&&!bar){
            climb=norm(reject(up,face.normal),up);
            nose=face.point-climb*dot(face.point-p,climb)-face.normal*.12f;
        }
        auto top=ray(nose+climb*(maxRise+.12f),-climb,maxRise+.05f,scene);
        if(bar&&(!top||top.hit->kind!=Kind::Rail))return false;
        if(!top||dot(top.normal,up)<.77f)return false;
        float rise=dot(top.point-p,up);
        if(rise<.298f||rise>maxRise)return false;
        if(approach&&stepThrough(dir,face,top,scene,ev))return true;
        if(face.t>proximity)return false;
        // Meet a low edge as it comes to shoulder height. At speed the
        // legs can otherwise pass the lip before the hands even engage.
        if(scramble.active&&dot(v,climb)>scramble.stroke*6.28f&&rise>1.778f)return false;
        // An automatic plant should carry a stride across an obstacle,
        // never send a runner over a guard rail into a shaft. Check the
        // far step and the run-out in the direction of the approach.
        if(!request){
            for(float d:{.881f,1.987f}){
                auto floor=ray(top.point+dir*d+up*.245f,-up,rise+1.254f,scene);
                if(!floor||dot(floor.normal,up)<.687f||floor.hit->kind==Kind::Rail)return false;
            }
        }
        // A flat landing looks like a wall to a horizontal shin ray on
        // the last few risers. Count the height above the stride we are
        // already taking before starting an automatic hand plant.
        if(!request&&grounded&&!bar&&dot(floorN,up)>.68f&&
           dot(top.point-p,floorN)<.236f*dot(floorN,up))return false;
        bool high=rise>1.29f||scramble.active||(!grounded&&rise>.59f&&face.t<1.17f);
        // Anticipate the sweep only while pushing off toward a low
        // obstacle. Leave room for a full catch on a taller wall.
        if(rising&&face.t>.893f&&(high||!takeoff.sole.fixed||
            dot(top.point-takeoff.base,up)>height))return false;
        if(high&&face.t>1.38f)return false;
        // A tilted downward probe can hit anywhere on the cap. The
        // actual crease is the intersection of the two measured planes.
        float inset=bar?.046f:.12f;
        if(high&&!bar&&face.hit->form==Solid::Form::Box){
            V out=norm(reject(face.normal,top.normal),-dir);
            float gap=dot(face.point-top.point,face.normal)/dot(out,face.normal);
            if(face.hit==top.hit){
                inset=std::min(inset,dot(abs3(face.hit->b.local(out)),face.hit->r));
                top.point+=out*(gap-inset);
            }else if(face.hit->kind!=Kind::Carrier&&top.hit->kind!=Kind::Carrier){
                // The vertical panel, coping and roof may be different
                // boxes. Confirm the near edge at the measured height.
                V pin=top.point+out*(gap-inset);
                auto cap=ray(pin+top.normal*.064f,-top.normal,.124f,scene);
                if(cap&&cap.hit->kind!=Kind::Carrier&&dot(cap.normal,top.normal)>.998f&&
                   fabsf(dot(cap.point-pin,top.normal))<.011f)top=cap;
            }
            rise=dot(top.point-p,up);
        }
        float pace=speed();
        // A close catch trades speed for height. A running step over a low
        // obstacle carries the approach right through the hand plant.
        float carry=std::max(3.25f,pace);
        if(high){
            float lift=std::max(0.f,rise-.74f);
            carry=std::max(2.8f,sqrtf(std::max(0.f,pace*pace-22.f*lift)));
            if(scramble.active)carry=std::max(carry,scramble.entry*.515f);
            float load=ease(.62f,2.33f,rise);
            carry=std::clamp(carry*(1.f-.254f*load),2.8f,8.83f);
        }
        // A high catch takes the weight on the hands, then drives
        // the hips over the sill. An incoming rise shortens the pull.
        float timeUp=.257f+.129f*rise+.114f*ease(8,1,pace)
            +.047f*ease(0,6,-dot(v,up))-.094f*ease(.61f,6.4f,dot(v,up));
        timeUp+=ease(1.29f,2.42f,rise)*(.151f+.089f*ease(5.4f,-.5f,dot(v,up)));
        // Allow a beat to press through the shoulders and another to
        // drive off the first shoe, even with a fast wall approach.
        timeUp+=.207f*ease(.926f,1.653f,rise)*ease(.91f,.429f,timeUp);
        if(high){
            float load=ease(.61f,1.78f,rise);
            timeUp=std::max(timeUp,.539f+.392f*load+.168f*ease(1.78f,2.6f,rise));
        }
        // A partial final tick would brake on the last centimetre and
        // then immediately restore the carry speed on the deck.
        float seconds=high?ceilf(timeUp/tickPeriod())*tickPeriod():std::clamp((face.t+.80f)/carry,.141f,.44f);
        float over=high?std::clamp(carry*seconds*.129f+.014f,.415f,1.082f):.68f;
        // Carry the shoe along the actual support plane. At a fold,
        // moving in the gravity horizon can bury the toe in the roof.
        if(high){
            // Meet a diagonal approach with a square catch. Both shoes
            // and hands need a line of purchase directly above the hips.
            V span=norm(cross(top.normal,face.normal),right());
            float side=dot(top.point-p,span);
            V near=top.point+span*(std::clamp(side,-.166f,.166f)-side);
            auto seat=ray(near+top.normal*.127f,-top.normal,.22f,Scene(top.hit,1));
            if(seat&&dot(seat.normal,top.normal)>.97f&&len2(seat.point-near)<sq(.012f))top.point=seat.point;
        }
        V across=dir-up*(dot(dir,top.normal)/dot(up,top.normal));
        if(high){
            // The planted shoe carries the body up, then the next
            // stride takes the runner along the roof.
            V span=norm(cross(top.normal,face.normal),right());
            float side=dot(across,span);
            across+=span*(std::clamp(side,-.113f,.113f)-side);
        }
        V target=top.point+up*.055f+across*over;
        if(!clear(target,up,crouched+.12f,radius,scene)){
            if(!high)return false;
            target=top.point+up*.055f+across*.38f;
            if(!clear(target,up,crouched+.12f,radius,scene))return false;
        }
        if(!clear(p+climb*(dot(top.point-p,climb)+.055f),up,crouched+.12f,radius,scene))return false;
        reach={seconds,seconds,rise,carry,p,target,top.point,dir,high};
        reach.coping=top.hit->kind;reach.topTread=footing(*top.hit);
        reach.inset=inset;reach.takeoffDrop=takeoff.lower;
        reach.lead=dot(right(),dir)<-.043f?1.f:-1.f;
        // A late vault can start partway through a running jump. The
        // knee that is already driving must keep leading the transfer.
        if(!high&&!grounded&&jumpAge<.51f)reach.lead=kickOff;
        if(!high&&grounded&&pace>5.25f&&rise>=.642f&&rise<=1.207f)
            reach.lead=vaultFoot(face.t);
        reach.edge=norm(cross(top.normal,face.normal),right());
        reach.normal=top.normal;
        if(!high){
            // The normal points out of the near face. Measure to the
            // far face in that direction, even on a skew approach.
            V out=reach.out();
            auto& s=*top.hit;
            float across=dot(abs3(s.b.local(out)),s.r);
            reach.depth=std::clamp(across+dot(reach.lip()-s.c,out),.053f,2.336f);
        }
        for(int i=0;i<2;i++){
            // On a wall the heel of the palm belongs at the coping.
            // Farther in, a low elbow would pass through the parapet.
            V at=reach.hand+reach.edge*((i?1.f:-1.f)*(high?.302f:.22f));
            if(high&&!bar)at+=reach.out()*std::max(0.f,reach.inset-.011f);
            auto hold=ray(at+reach.normal*.136f,-reach.normal,.244f,scene);
            // Close the grip on a post narrower than the shoulders.
            // Keep the near edge available to the fingertips on tall sills.
            if(top.hit->form==Solid::Form::Box||top.hit->form==Solid::Form::Cylinder){
                auto fit=fitPad(top,at,.052f);
                if(!hold||hold.hit==top.hit){
                    if(fit&&len2(fit.point-at)<sq(.474f)){
                        V point=at+reach.edge*dot(fit.point-at,reach.edge);
                        hold=ray(point+reach.normal*.136f,-reach.normal,.244f,Scene(top.hit,1));
                        if(!hold)hold=fit;
                    }
                }
            }
            palms[i]={};
            if(hold&&dot(reach.normal,hold.normal)>.79f){
                V along=norm(cross(hold.normal,reach.edge),dir);
                palms[i].place(hold,along,Support::Ledge);
                if(high&&!bar){
                    // After the initial finger catch, the heel of the palm
                    // needs room farther in. A thin sill may have none.
                    float depth=i==(reach.lead>0)?.184f:.286f;
                    for(float inset:{depth,.176f,.123f,.064f}){
                        V fan=reach.edge*((i?1.f:-1.f)*.114f);
                        auto next=ray(hold.point+(along+fan)*inset+hold.normal*.083f,-hold.normal,.141f,scene);
                        if(next&&dot(next.normal,hold.normal)>.97f&&fabsf(dot(hold.point-next.point,hold.normal))<.012f&&
                           (next.hit==hold.hit||(next.hit->kind!=Kind::Carrier&&hold.hit->kind!=Kind::Carrier))){
                            reach.press[i]=next.point-hold.point;
                            break;
                        }
                    }
                }
            }
            if(!high||bar)continue;
            float side=i?1.f:-1.f;
            bool lead=side==reach.lead;
            V across=reach.edge*(side*.157f);
            V out=reach.out();
            // Find a real purchase for each shoe. A lip can project out
            // over air or belong to a wall with an open panel below it.
            if(rise>1.37f){
                // The wall is not perpendicular to gravity on a fold.
                // Measure the shoe down the face, then probe across it.
                float depth=std::clamp(rise-(lead?.689f:.476f),.729f,lead?1.214f:1.421f);
                V tip=reach.lip()+across-reach.normal*depth;
                auto shoe=ray(tip+out*.174f,-out,.31f,scene);
                if(shoe&&dot(shoe.normal,out)>.956f&&
                   (shoe.hit==top.hit||(top.hit->kind!=Kind::Carrier&&shoe.hit->kind!=Kind::Carrier)))
                    reach.foothold[i]=shoe.point-reach.hand;
            }
            if(lead){
                // The coping and the deck behind it may be separate
                // pieces. A moving deck must carry the same shoe.
                V step=reach.lip()+across*.773f-out*std::clamp(over*.424f,.168f,.318f);
                auto sole=ray(step+reach.normal*.146f,-reach.normal,.292f,scene);
                if(sole&&dot(sole.normal,reach.normal)>.978f&&fabsf(dot(sole.point-step,reach.normal))<.046f&&
                   (sole.hit==top.hit||(top.hit->kind!=Kind::Carrier&&sole.hit->kind!=Kind::Carrier)))
                    reach.stepOn=sole.point-reach.hand;
            }
        }
        if(high&&palms[0].fixed&&palms[1].fixed&&len2(palms[0].at-palms[1].at)<sq(.099f)){
            // Only one glove fits over the cap. Brace the other hand
            // against the face below it during the pull.
            int other=reach.lead<0;
            auto brace=fitPad(face,reach.lip()-up*.228f+reach.edge*(other?.164f:-.164f),.005f);
            palms[other]={};
            if(rise>1.61f&&brace&&len2(brace.point-reach.lip())<sq(.469f))
                palms[other].place(brace,up,Support::Climb);
        }
        if(!high){
            if(!palms[reach.lead>0].fixed&&palms[reach.lead<0].fixed)reach.lead=-reach.lead;
            palms[reach.lead<0]={};
        }
        reach.approach=pace;reach.eyeHeight=eye;reach.incoming=std::clamp(dot(v,up),-.5f,6.5f);
        reach.allowance=std::max(0.f,face.t-(radius+.012f)/std::max(.36f,-dot(face.normal,dir)));
        if(top.hit->kind==Kind::Carrier)reach.carrier=top.hit->key;
        if(!high&&grounded&&pace>5.25f&&rise>.37f){
            auto behind=ray(top.point+dir*.94f+up*.24f,-up,.74f,scene);
            reach.spring=bar||!behind||face.hit->kind==Kind::Vault||face.hit->kind==Kind::Counter;
            if(reach.spring){
                // The free leg needs a channel between the hand and the
                // opposite foot. Find the ball of the foot on the actual
                // tread, including the far edge of a narrow railing.
                V pin=reach.lip()-reach.out()*std::min(reach.depth*.5f,.168f);
                // Measure across from the hand target, so an oblique
                // approach cannot eat into the width of the step.
                pin+=reach.edge*dot(top.point-pin,reach.edge);
                for(float width:{.311f,.257f}){
                    V step=pin-reach.edge*(reach.lead*width);
                    auto shoe=ray(step+top.normal*.124f,-top.normal,.192f,scene);
                    if(!shoe||dot(shoe.normal,top.normal)<.971f||
                       fabsf(dot(shoe.point-top.point,top.normal))>.021f)continue;
                    reach.stepOn=shoe.point-top.point;
                    break;
                }
                reach.spring=len2(reach.stepOn)>.001f;
            }
            // A bench can have enough space for a vault under its awning
            // but no headroom for the second push. Check the rising arc,
            // including the space just beyond the planted shoe.
            for(float t=.051f;reach.spring&&t<.294f;t+=.057f){
                V at=top.point+dir*(carry*t)+up*.556f;
                float crown=1.158f+t*(10.82f-15.f*t);
                auto roof=ray(at,up,crown,scene);
                if(roof&&dot(roof.normal,up)<-.65f&&roof.hit->kind!=Kind::Bar)reach.spring=false;
            }
        }
        prepareVault(scene,top);
        if(!high&&request&&face.t>.56f&&face.t<std::max(2.5f,pace*.216f))reward(Link::Vault,1.15f);
        scramble.active=false;
        release();h=crouched+.12f;recoilV=.36f;
        ev.emit(Cue::Vault,high?1.f:.8f,0,face.hit->kind);
        return true;
    }
    void doReach(Scene scene,float dt,Events& ev,Input input){
        if(reach.descent>0&&reach.spring){
            bool press=held>std::clamp((reach.duration-reach.crossing)*.52f,.031f,.092f);
            float pace=10.7f+6.4f*ease(1.1f,.36f,(reach.duration-reach.crossing)*reach.carry);
            // After the knee starts folding toward the tread there
            // isn't room to swing it out again. A release still
            // cancels the jump, but runs off the supporting foot.
            if(press||reach.gather>0)reach.gather=std::min(1.f,reach.gather+dt*pace);
        }
        if(reach.descent>0)reach.advanceVault(dt);
        else reach.left=std::max(0.f,reach.left-dt);
        if(reach.left<.001f*dt)reach.left=0;
        if(reach.crossing>0&&reach.descent<=0){crossLow(scene,ev,dt);return;}
        float t=reach.phase();
        V delta=reach.to-reach.from;
        float y=dot(delta,up);
        V flat=reject(delta,up);
        float distance=std::max(.01f,len(flat));
        float travel=t*distance;
        float take=std::clamp(1.f-.91f/std::max(1.f,distance),.31f,.69f);
        float vertical=ease(0,take,t)*y+(.15f+.045f*reach.rise)*sinf(t*pi);
        if(reach.high){
            // Match entry and exit derivatives, using the last point the
            // hips can reach below the lip as the transfer between curves.
            auto hermite=[](float x,float slopeIn,float slopeOut){
                return x*x*(3.f-2*x)+x*(1-x)*((1-x)*slopeIn-x*slopeOut);
            };
            float a=std::min(reach.allowance,distance*.77f),b=distance-a;
            float f=std::clamp(.682f+.063f*(reach.rise-1.55f),.627f,.754f);
            f-=.101f*reach.shortPull();
            float da=reach.duration*f,db=reach.duration-da;
            float mid=std::min(.77f,1.34f*a/da);
            if(t<f){
                float touch=.221f;
                float approach=std::min(a,reach.approach*reach.duration*touch*.69f);
                if(t<touch)travel=approach*hermite(t/touch,std::min(2.51f,
                    reach.approach*reach.duration*touch/std::max(.001f,approach)),0.f);
                else travel=lerp(approach,a,smooth((t-touch)/(f-touch)));
            }
            else travel=a+b*hermite((t-f)/(1.f-f),mid*db/b,std::min(2.48f,reach.carry*db/b));
            // The runner draws the knees in as the chest rises past the edge.
            float first=std::min(.32f*y,std::max(0.f,reach.incoming)*reach.duration*.117f+.042f);
            // A tall lip needs a hop before the hands can load. Raise
            // the feet with the hip so the eye stays above the collar.
            first=std::max(first,reach.rise+reach.hips(.239f)-.986f);
            float catchAt=.213f;
            if(t<catchAt)vertical=first*hermite(t/catchAt,std::clamp(reach.incoming*reach.duration*catchAt/std::max(first,.001f),-.89f,2.3f),0.f);
            else vertical=lerp(first,y,ease(catchAt,f,t))+.045f*sq(sinf(pi*(t-catchAt)/(1-catchAt)));
            auto passed=[&](float at){return t>=at&&t-dt/reach.duration<at;};
            int loaded=reach.lead>0;
            if(passed(.117f)&&len2(reach.foothold[loaded])>.001f)ev.emit(Cue::Step,.68f,reach.lead*.39f,Kind::Wall);
            if(passed(.328f))ev.emit(Cue::Effort,1);
            if(passed(reach.seatTime(loaded)+.094f)&&len2(reach.press[loaded])>.001f)ev.emit(Cue::Plant,.56f,reach.lead*.31f);
            if(passed(reach.plantTime())&&len2(reach.stepOn)>.001f)
                ev.emit(Cue::Step,.79f,reach.lead*.24f,reach.coping,reach.topTread);
        }
        V q=reach.from+flat*(travel/distance)+up*vertical;
        if(reach.high){
            // Roll the lower sphere around the coping before transferring
            // weight. Keeping the capsule off the crease avoids a sudden
            // switch between a wall and a roof penetration correction.
            V out=reach.out(),n=reach.normal;
            float lift=dot(q+up*radius-reach.lip(),n);
            float clearance=radius+.002f;
            if(lift<clearance&&t>.173f){
                float gap=sqrtf(std::max(0.f,sq(clearance)-sq(std::max(0.f,lift))));
                V bottom=q+up*radius-reach.lip();
                float push=gap-dot(bottom,out);
                if(push>0)q+=out*(push*ease(.173f,.314f,t));
            }
            // Lower into contact through the last part of the drive.
            // The stand-up probe has extra headroom over the roof.
            float settle=radius*(1.f/std::max(.7f,dot(n,up))-1.f);
            q-=up*((.054f-settle)*ease(.779f,.995f,t));
            if(t>.699f){
                float size=std::min(height,h+dt*4.37f);
                if(clear(q,up,size,radius,scene))h=size;
            }
        }
        for(int j=0;j<3;j++)for(auto &s:scene){
            Contact hit=collide(q,up,h,radius,s);
            if(hit.depth>0)q+=hit.n*(hit.depth+.0005f);
        }
        v=reach.high&&reach.left>0?(q-p)/dt:reach.dir*reach.carry;
        p=q;
        float gap=dot(reach.hand-p,reach.dir);
        if(!reach.planted&&(reach.high?t>=.15f:reach.fast()?reach.vaultTime()>=0:gap<.32f)){
            ev.emit(Cue::Plant,reach.high?1.f:.94f,reach.lead*.4f);
            reach.planted=true;
        }
        if(reach.spring&&input.jumpDown&&held>.065f&&gap<.128f&&gap>-.38f&&!input.duck){
            // The shoe drives off the top while it is still underneath us.
            // Leave a normal vault alone when the runner releases early.
            if(clear(p+up*.58f,up,height,radius,scene)){
                // Start the extension at the actual hip height at push-off.
                // The foot is lower here on a short rail than on a wide box.
                float load=vaultHips(gap)+.081f*ease(.08f,.69f,t);
                reach.preload=std::clamp(load+dot(reach.hand-p,reach.normal),.201f,.457f);
                if(reach.descent>0){
                    reach.send=std::max(.004f,reach.vaultTime());
                    reach.preload=dot(reach.hand-p,up)+reach.pushHeight(gap);
                    reach.depart=reach.passingEye()-dot(p-reach.from,up);
                }
                reach.left=0;reach.spring=false;
                spring=.31f;drive=std::min(2.18f,drive+.58f);
                launch(10.82f,ev,Cue::Jump);
                airTime=0;
                return;
            }
        }
        if(reach.left<=0){
            if(reach.high){
                // Leave with the foot that actually bore the weight on
                // the sill under the hip, ready for the opposite knee.
                float behind=dot(p-reach.hand-reach.stepOn,reach.dir);
                float phase=std::clamp(.054f+behind/strideLength(),.067f,.273f);
                // The push ends on a deck, unless the catch was over a
                // narrow parapet. Carry a real landing into the next step.
                for(auto& s:scene){
                    auto hit=collide(p,up,h,radius,s,.012f);
                    float slope=dot(hit.n,up);
                    if(!hit||slope<.78f||dot(hit.n,reach.normal)<.963f)continue;
                    p+=up*((hit.depth+.00015f)/slope);
                    grounded=true;floorN=hit.n;groundKind=s.kind;
                    tread=footing(s);onFlight(s);
                    carrier=s.kind==Kind::Carrier?s.key:0;
                    supportVelocity=s.velocityAt(hit.point);
                    v=norm(v-up*(dot(v,floorN)/slope),reach.dir)*reach.carry;
                    // Continue the loaded step at its measured spot on
                    // the roof. A new stride projection would drag the
                    // toe back under the standing leg.
                    if(len2(reach.stepOn)>.001f){
                        V at=reach.hand+reach.stepOn;
                        auto press=ray(at+reach.normal*.087f,-reach.normal,.17f,scene);
                        if(press&&dot(press.normal,floorN)>.967f){
                            auto& foot=soles[reach.lead>0];
                            foot.place(press,-reach.out(),Support::Floor);
                            foot.weight=1;
                        }
                    }
                    phase-=dt*cadence()*.5f;
                    break;
                }
                stride=tau*phase+(reach.lead>0?0.f:pi);
            }
            if(!grounded)v+=up*(reach.high?.11f:.865f);
            plant=grounded?0.f:reach.high?.028f:.11f;airTime=0;jumpAge=.17f;
        }
    }
    bool wallStep(Scene scene,Input input,Events& ev,float dt,V aim){
        if(grounded){scramble.active=scramble.used=false;return false;}
        if(!scramble.active){
            if(scramble.used||wall||wallGrace>0||input.advance<.48f||input.duck||
               jumpAge>.465f||boost>0||speed()<5.6f||dot(v,up)<-1.4f)return false;
            V run=norm(reject(v,up));
            // When gravity leans into a wall the shoulder can touch
            // before the waist. Test the incoming stride before impact
            // removes its normal velocity.
            float sweep=std::min(.139f,dt*speed());
            auto face=ray(p+up*.83f,run,radius+.22f+sweep,scene);
            if(!face||face.hit->kind==Kind::Carrier||face.hit->kind==Kind::Rail||
               dot(face.normal,run)>-.833f||dot(face.normal,forward)>-.789f||fabsf(dot(face.normal,up))>.21f)return false;
            if(face.t>radius+.22f){
                float lean=std::max(0.f,-dot(face.normal,up))*(height-radius-.83f);
                if(face.t*(-dot(face.normal,run))>radius+lean+sweep+.028f)return false;
            }
            // A shoulder-high lip should be vaulted from this jump. Only
            // place the second foot on a wall that continues overhead.
            auto high=ray(p+up*1.97f,run,radius+.47f,scene);
            if(!high||dot(face.normal,high.normal)<.91f)return false;
            scramble={true,true,0,speed(),face.normal,face.point};
            float charge=std::max(0.f,-dot(v,face.normal));
            float vertical=std::max(0.f,dot(v,up));
            float driveUp=std::min(11.88f,sqrtf(sq(vertical)+sq(charge*.756f)));
            V tangent=norm(cross(up,scramble.out));
            v=tangent*dot(tangent,v)+norm(reject(up,scramble.out),up)*driveUp;
            ev.emit(Cue::Plant,.91f,0,face.hit->kind);
            coyote=0;buffer=0;plant=0;
        }
        auto &s=scramble;
        s.age+=dt;
        V out=norm(reject(s.out,up)),side=norm(cross(up,out));
        V rise=norm(reject(up,s.out),up);
        float rate=dot(v,rise)/s.stroke;
        if(input.jump&&s.age>.059f){
            s.active=false;wallLock=.39f;lastWall=s.out;
            V launchDir=norm(out*1.45f+reject(aim,out)*.74f,out);
            v=launchDir*std::clamp(s.entry*.68f,5.65f,9.f);
            launch(8.81f,ev,Cue::Kick);
            return false;
        }
        if((s.age>.125f||rate<6.28f)&&input.advance>.1f&&startReach(-out,scene,true,ev)){
            doReach(scene,dt,ev,input);
            return true;
        }
        auto touch=ray(p+up*.29f,-out,.76f,scene);
        if(!touch||dot(touch.normal,s.out)<.81f||rate< -1.4f||s.age>.794f||input.duck||input.advance<.12f){
            s.active=false;plant=.055f;wallLock=.21f;lastWall=s.out;
            if(!touch&&rate>.1f&&input.advance>.1f)v-=out*(s.entry*.44f);
            return false;
        }
        s.contact=touch.point;
        if(s.age>=.161f&&s.age-dt<.161f)ev.emit(Cue::Step,.92f,.13f,Kind::Wall);
        float lateral=approach(dot(v,side),dot(aim,side)*4.63f,dt*9.6f);
        float press=std::clamp((touch.t-radius-.013f)*26.f,-.64f,2.63f);
        // Take the wall load through a flexed leg first. Deliver the
        // rest of the impulse as the knee opens, with the same rise
        // available at the end of the stroke.
        s.stroke=lerp(.293f,1.f,ease(.043f,.257f,s.age));
        v=side*lateral+rise*((rate-dt*22.2f*s.stroke)*s.stroke)-s.out*press;
        move(scene,dt,false);
        dropMeter=0;airTime+=dt;
        return true;
    }
    void move(Scene scene,float dt,bool snapping){
        V previous=p;
        V inherited=supportVelocity;
        V oldFloor=floorN;
        bool leavingStairs=groundKind==Kind::Stair;
        bool canTurn=snapping&&!carrier;
        V travel=reject(v,floorN);
        carrier=0;supportVelocity=zero;
        float fall=dot(v,up);
        p+=v*dt;
        grounded=false;
        float support=-1.f;
        // On a convex edge the closest point can be the corner of
        // the old floor. Its normal rotates toward the runner as the
        // capsule departs. Following that normal would bend the whole
        // stride downwards, even at the end of a perfectly level roof.
        auto departing=[&](const Solid& s,V n){
            // At walking speed the sphere can still brush the lip
            // for several steps after the centre has crossed it.
            // A rotating car carries both the roof and its passenger.
            // A changing world normal there doesn't mean separation.
            if(s.kind==Kind::Carrier)return false;
            bool crossing=airTime<.19f&&jumpAge>airTime&&dropMeter<.245f;
            if((!snapping&&!crossing)||dot(travel,n)<.003f||s.stairs())return false;
            if(s.form==Solid::Form::Cylinder)return false;
            if(s.form==Solid::Form::Face){
                V face=norm(cross(s.b.y-s.b.x,s.b.z-s.b.x));
                if(fabsf(dot(n,face))>.99995f)return false;
            }else{
                V a=abs3(s.b.local(n));
                if(std::max({a.x,a.y,a.z})>.99995f)return false;
            }
            // A seam in a bent road can have the same rounded contact.
            // If a walkable face continues the old plane, follow it.
            V next=p+norm(travel)*.167f+up*.239f;
            auto foothold=ray(next,-up,.458f,scene);
            return !foothold||dot(foothold.normal,up)<.69f;
        };
        auto resolve=[&](const Solid& s,Contact col){
            float tilt=dot(col.n,up);
            p+=col.n*(col.depth+.00015f);
            float into=dot(v+inherited-s.velocityAt(col.point),col.n);
            if(into<0){
                v-=col.n*into;
                if(tilt<=.68f)canTurn=false;
            }
            if(tilt>.68f && tilt>support && (snapping||fall<=4.5f) && plant<=0&&!departing(s,col.n)){
                support=tilt;grounded=true;floorN=col.n;groundKind=s.kind;tread=footing(s);
                onFlight(s);
                carrier=s.kind==Kind::Carrier?s.key:0;supportVelocity=s.velocityAt(col.point);
            }
        };
        for(int k=0;k<4;k++){
            bool contact=false;
            Contact floor{};
            for(auto &s:scene){
                Contact col=collide(p,up,h,radius,s);
                if(!col)continue;
                // At a raised lip the foot capsule can roll back into
                // the joint every tick. Test a foothold just past the
                // corner, including a diagonal entry across a bend.
                float lift=dot(col.point-previous,up);
                float tilt=dot(col.n,up);
                if(k==0&&snapping&&tilt<.92f&&tilt>-.1f&&lift>.016f&&lift<.289f&&
                   dot(travel,col.n)<-.027f&&!leavingStairs&&
                   (s.kind==Kind::Bend||s.kind==Kind::Cladding||s.kind==Kind::Curb||
                    (s.kind==Kind::Concrete&&(s.key&Borough::CurbMark)))){
                    V inside=col.point+norm(reject(-col.n,up))*.054f;
                    auto lip=ray(inside+up*.346f,-up,.418f,scene);
                    if(lip&&!lip.hit->stairs()&&dot(lip.normal,up)>.79f&&dot(lip.normal,up)>tilt+.047f){
                        float raise=dot(lip.point-p,up);
                        if(raise>.018f&&raise<.291f&&clear(p+up*(raise+.012f),up,h,radius,scene)){
                            p+=up*(raise+.0001f);
                            recoil-=raise*.55f;
                            grounded=true;floorN=lip.normal;groundKind=lip.hit->kind;tread=footing(*lip.hit);
                            onFlight(*lip.hit);
                            carrier=0;supportVelocity=zero;
                            contact=true;
                            continue;
                        }
                    }
                }
                // A capsule can touch an internal edge as well as the flat face
                // under it. Only the deepest floor contact supports its weight.
                if(dot(col.n,up)>.68f){
                    if(col.depth>floor.depth)floor=col;
                    continue;
                }
                // Rise over a running seam, but never auto-step a high barrier.
                if(k==0&&snapping&&dot(col.n,up)<.65f&&dot(col.n,up)>-.1f&&dot(col.point-previous,up)<.29f){
                    V raised=p+up*.301f;
                    if(clear(raised,up,h,radius,scene)){
                        auto test=ray(raised+up*.08f+norm(reject(v,up))*(radius+.096f),-up,.4f,scene);
                        if(test&&dot(test.normal,up)>.72f){
                            float rise=dot(test.point-p,up);
                            if(rise>.005f&&rise<.29f){
                                p+=up*(rise+.0001f);recoil-=rise*.55f;
                                grounded=true;floorN=test.normal;groundKind=test.hit->kind;tread=footing(*test.hit);
                                onFlight(*test.hit);
                                carrier=test.hit->kind==Kind::Carrier?test.hit->key:0;supportVelocity=test.hit->velocityAt(test.point);
                                continue;
                            }
                        }
                    }
                }
                resolve(s,col);contact=true;
            }
            if(floor){
                if(contact)floor=collide(p,up,h,radius,*floor.hit);
                if(floor){resolve(*floor.hit,floor);contact=true;}
            }
            if(!contact)break;
        }
        if(!grounded&&snapping){
            float gap=.235f;
            Contact supportHit{};
            for(auto &s:scene){
                auto col=collide(p,up,h,radius,s,gap);
                float cosine=dot(col.n,up);
                float supportLimit=s.stairs()?.699f:.78f;
                if(col&&cosine>supportLimit&&-col.depth/cosine<gap&&!departing(s,col.n)){
                    gap=-col.depth/cosine;supportHit=col;
                }
            }
            if(supportHit){
                p-=up*gap;
                supportHit.depth=0;
                resolve(*supportHit.hit,supportHit);
            }
        }
        // A planted foot redirects the stride onto the next incline. Keep
        // the tangent's length through a change of surface, even as the
        // capsule rolls around the nosing. Never undo a wall impact or
        // borrow speed from a drop, a lift or the normal adhesion impulse.
        bool stairTurn=leavingStairs||groundKind==Kind::Stair;
        if(canTurn&&grounded&&!carrier&&dot(oldFloor,floorN)>(stairTurn?.699f:.785f)){
            V flat=reject(travel,up);
            V surface=flat-up*(dot(flat,floorN)/dot(floorN,up));
            v=norm(surface)*len(travel);
        }
        v+=inherited-supportVelocity;
    }
    void align(V target){
        // Rotate the runner's frame along the field. Airborne momentum and
        // planted contacts remain in physical space, even over a district seam.
        V w=cross(up,target);
        float d=dot(up,target);
        if(d<-.999f)forward=-forward;
        else forward=forward+cross(w,forward)+cross(w,cross(w,forward))/(1.f+d);
        if(!grounded)p+=(up-target)*(.5f*h);
        up=target;
        forward=norm(reject(forward,up),-Z);
    }
    bool overhead(Scene scene,bool entering,bool checkAhead){
        // Look one stride ahead during a slide. Otherwise use the space
        // the head will occupy over the front of the crouched capsule.
        if(entering){slideSpeed=sitRate;slideRoof=false;}
        if(!entering&&clearance<1.673f)return true;
        if(!entering&&!checkAhead)return false;
        V heading=norm(reject(v,up),forward);
        float scan=std::clamp(speed()*(entering?.517f:.462f*skid),.521f,6.48f);
        auto face=ray(p+up*1.528f,heading,scan,scene);
        if(!face)return false;
        V below=p+up*.742f+heading*(face.t+.048f);
        auto beam=ray(below,up,.935f,scene);
        if(!beam||dot(beam.normal,up)>-.57f)return false;
        if(entering){
            slideRoof=true;
            // Shorten the last step for a late entry, with a limit on
            // how quickly a runner can get down under a solid bar.
            float needed=.594f+.217f*ease(.784f,.329f,beam.t);
            slideSpeed=std::clamp(needed*speed()/std::max(.48f,face.t-.21f),sitRate,3.54f);
        }
        return true;
    }
    void tickMotion(Scene scene,const std::vector<Field>& fields,Input input,float dt,Events& ev){
        auto decay=[dt](float &f){f=std::max(0.f,f-dt);};
        decay(buffer);decay(coyote);decay(plant);decay(slideLock);decay(wallLock);
        roll=std::max(0.f,roll-dt*landingRoll.rate);
        decay(boost);decay(wallGrace);decay(strike);
        jumpAge+=dt;
        readyGrip=0;
        decay(grip.lock);decay(spring);decay(bound);held=input.jumpDown?held+dt:0;
        verticalJump.tick(dt);
        // A jump requested while inverted goes into the next push,
        // never directly from the back into a standing takeoff.
        if(input.jump)buffer=.168f;
        if(roll>0&&input.jump)buffer=roll/landingRoll.rate+.117f;
        V wish=limit(forward*input.advance+right()*input.sideways,1.f);
        float effort=len(wish);
        V dir=norm(wish,forward);
        // A jump from a stopped slide gathers from a split stance.
        // Lean toward the requested exit while the feet come under
        // the hips, then drive off both feet in that direction.
        bool gathering=verticalJump.phase==StandingJump::Loading&&verticalJump.heelStart>0&&grounded;
        bool stopping=buffer>0&&slideHeel.fixed&&skid>.06f&&slideHold>.9f&&speed()<.772f;
        if(stopping)effort=0;
        if(gathering){
            V aim=wish*(input.walk?.61f:1.f);
            verticalJump.steer+=limit(aim-verticalJump.steer,dt*8.6f);
            effort=0;
        }
        if(reach.left>0){doReach(scene,dt,ev,input);return;}
        if(reach.crossing>0&&reach.recovery()>=Reach::follow)
            reach.crossing=reach.descent=reach.sweepRate=reach.send=reach.gather=0;
        if(reach.crossing>0)reach.runOut+=dt;
        decay(seat.lock);
        float wind=0;
        V eddy{};
        bool wasFloating=floating;
        floating=false;
        for(auto &f:fields){
            float y=dot(p-f.at,f.axis);
            if(y<-.5f||y>f.height||len2(reject(p-f.at,f.axis))>sq(f.radius))continue;
            if(!f.type){
                float t=len(reject(p-f.at,f.axis))/f.radius;
                float strength=ease(1.f,f.core,t)*ease(f.height,f.height-3.8f,y);
                if(strength>wind){
                    wind=strength;
                    eddy=reject(f.at-p,f.axis)*ease(f.height-1.5f,f.height-7.6f,y);
                }
            }
            if(f.type==1)floating=true;
        }
        if(floating&&!wasFloating)ev.emit(Cue::Drift);
        // A stride uses a pair of measured contacts in one gravity
        // frame. Fields, a change of gravity or a missed contact give
        // control back to the normal swept motion on this very tick.
        bool continuing=step.active;
        bool local=dot(step.axis,up)>.9999f;
        bool strideAllowed=!floating&&wind<=0.f;
        if(continuing){
            if(local&&strideAllowed&&runStep(scene,input,wish,dt,ev))return;
            step.active=false;
            if(local)step.tail=RunningStep::recover;
        }
        if(roll<=0){
            if(rideRail(scene,input,ev,dt))return;
            if(grab(scene,input,ev,dt))return;
            if(wallStep(scene,input,ev,dt,dir))return;
        }
        // Only plan another jump in the same tick after the landing.
        // In particular, cancelling on approach must not re-arm it.
        bool chainStep=continuing&&step.distance>=step.touch()&&buffer>0&&local;
        if(grounded&&roll<=0&&strideAllowed&&(!continuing||chainStep)){
            if(runStep(scene,input,wish,dt,ev))return;
            step.active=false;
        }
        bool slideJump=buffer>0&&skid>0&&grounded;
        bool startSlide=grounded&&input.duck&&roll<=0&&speed()>5.75f&&!slide&&skid<=0&&slideLock<=0&&buffer<=0;
        bool ahead=grounded&&((slide&&(!input.duck||slideJump)&&skid>.245f)||
                              (!slide&&(skid>0||h<1.46f)));
        bool covered=grounded&&overhead(scene,startSlide,ahead);
        bool down=((input.duck||(slide&&skid<1.f))&&!slideJump)||covered||roll>.324f;
        float target=down?crouched:height;
        // The hood must clear the lip before the body can pass it.
        // Shaving off the whole capsule at the button press can let
        // the head through a beam while the hips are still upright.
        if(down&&(slide||startSlide)&&grounded)
            target=std::min(h,lerp(height,crouched,ease(.126f,.92f,skid+slideSpeed*dt)));
        float extension=grounded&&skid>.076f?3.316f:6.5f;
        float next=approach(h,target,dt*(down?10.f:extension));
        if(next<h||clear(p,up,next,radius,scene))h=next;
        bool wasGround=grounded;
        float vertical=dot(v,up);
        V horiz=reject(v,up);
        // Rebuild pace from the tangent to the support. Projecting an uphill
        // velocity onto the horizon each tick compounds its cosine loss.
        if(grounded&&dot(floorN,up)>.68f)horiz=norm(horiz)*len(reject(v,floorN));
        float pace=len(horiz);
        // Carry the stair stride across a landing. A pair of right
        // turns is still one run, even when the input changes in a tick.
        if(!grounded||input.walk||down||effort<.38f)landingRun=0;
        else if(stairGrade!=0)landingRun=.742f;
        else landingRun=std::max(0.f,landingRun-dt);
        if(grounded){
            coyote=.108f;wallTime=0;wall=false;hang=0;
            // A second press while still on the hip continues the glide.
            if(input.duck&&roll<=0&&pace>3.35f&&!slide&&skid>.889f&&slideDepth>.99f&&buffer<=0)slide=true;
            if(startSlide){
                // Send the advancing shoe through and brace on the
                // opposite hand. Keep that side for the whole slide.
                float t=footPhase(1.f);
                slideLead=(t<.314f||t>=.814f)?-1.f:1.f;
                slide=true;slideTime=0;slideLock=.72f;
                slideSpan=1.f/slideSpeed;
                slideHeel={};slideHold=0;
                // A landing with slide held can start fully crouched.
                // Carry that height into the drop instead of standing up.
                slideCrouch=compression;
                passedGate=false;underFor=0;
                ev.emit(Cue::Rustle,1,slideLead*.28f);recoilV=-.33f;
            }
            // A jump pressed during the last step still has to plant
            // before the runner can take off. Finish that short step
            // instead of reversing the two swinging feet in mid-air.
            // Once the long leg has extended, absorb the drop on
            // the outside of the folded boot before pushing off.
            bool canPush=skid<heelCommit||skid>=.712f;
            bool rise=!covered&&((!input.duck&&skid>=.999f)||(slideJump&&skid>=.288f&&canPush));
            if(slide&&(rise||pace<3.f)){
                // Start the first running stride on the folded leg.
                // The old phase can put the long leg behind the hip
                // before either shoe has come back under the body.
                slideDepth=skid;
                float carry=ease(.156f,.256f,skid)*ease(1.f,.827f,skid);
                if(!input.duck&&effort<=.025f&&!slideJump&&skid>.99f)
                    stopSlide(scene,horiz,pace);
                slideSpeed=lerp(slideHold>0?-slideStand:-riseRate(),slideSpeed,carry);
                if(skid>.283f){
                    // Before the heel has extended, it can still plant
                    // for a quick running jump. Once the knee folds
                    // under the pelvis the back leg is closer instead.
                    bool front=catchFront();
                    float plant=(slideLead>0)!=front?1.f:2.f;
                    float rate=riseRate();
                    float at=(skid-shoeCatch())/rate;
                    // The foot must arrive when the hip has travelled
                    // back over it, including the time spent braking.
                    float dv=slideSpeed+rate;
                    at+=dv*std::max(0.f,dv-slideBrake*dt)/(2*slideBrake*rate);
                    stride=pi*(plant-cadence()*at);
                }
                slide=false;
            }
            // A jump while braking uses the heel that is already
            // planted. Steer to leave on a running stride instead.
            if(slideHold>0&&(slide||effort>.025f||input.duck||!slideHeel.fixed||
                            verticalJump.phase==StandingJump::Loading)){
                slideHeel.fixed=false;
                slideHold=std::max(0.f,slideHold-dt*(slideJump?9.21f:6.68f));
            }
            if(roll>0){
                float t=rollAge();
                V heading=norm(horiz,landingRoll.direction);
                // Read the exit intent before the push. Braking at
                // the end must not launch an idle runner into a sprint.
                if(t<=1.028f){
                    float sprint=std::clamp(landingRoll.load()*.811f,-.273f,2.512f);
                    float press=ease(.021f,.113f,effort);
                    landingRoll.exit=lerp(-.891f,sprint,press);
                }
                if(input.duck)slideLock=.168f;
                float turn=4.21f*ease(1.18f,1.409f,t);
                heading=norm(heading+reject(wish,heading)*(turn*dt),heading);
                float driveOut=landingRoll.speed(roll,dt);
                // Do not accelerate through a collision or drag a
                // stopped runner along a wall.
                float carry=std::min(driveOut,pace+dt*49.f);
                horiz=heading*carry;
                if(t-dt*landingRoll.rate<.238f&&t>=.238f)
                    ev.emit(Cue::Plant,.607f,.26f*kickOff,groundKind,tread);
                if(t-dt*landingRoll.rate<.449f&&t>=.449f)
                    ev.emit(Cue::Brush,.703f,.354f*kickOff,groundKind,tread);
            }else if(slide){
                slideTime+=dt;
                // Cloth first, then the glove and outside hip hit the surface.
                auto passed=[&](float t){return skid<t&&skid+slideSpeed*dt>=t;};
                if(passed(.732f))ev.emit(Cue::Plant,.336f,-.37f*slideLead);
                if(passed(.851f))
                    ev.emit(Cue::Skid,.47f+.53f*ease(4.f,11.2f,pace),-.24f*slideLead,groundKind,tread);
                V along=norm(horiz,forward);
                float downhill=-dot(norm(reject(along,floorN)),up);
                float friction=lerp(.513f,2.947f,ease(.561f,.846f,skid));
                // Let gravity carry a held slide down a flight even
                // when forward is released. Set the heel to slow on
                // the flat as the slope runs out under the shoes.
                float brake=ease(.11f,.025f,effort)*ease(.393f,.053f,downhill);
                friction+=7.3f*brake*ease(.651f,.881f,skid);
                float thrust=downhill*18.f-friction-4.83f*ease(.237f,.612f,slideImpact());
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
                // The first useful acceleration comes from the planted
                // foot. Keep turning control while the hips are still low.
                if(slideDepth>0&&(skid>shoeCatch()||slideJump))targetSpeed=std::min(targetSpeed,pace);
                // Limit the rate of climbing along the flight. A landing
                // or a turn across the treads has no vertical work to do.
                float load=0;
                if(stairGrade!=0){
                    // A foot following an inclined street rises in its
                    // own frame. Map the requested heading once, leaving
                    // existing momentum alone through a changing bank.
                    V lift=dot(riser,up)>.94f&&dot(riser,floorN)>.65f?riser:up;
                    V stride=norm(dir-lift*(dot(dir,floorN)/dot(lift,floorN)),dir);
                    dir=norm(reject(stride,up),dir);
                    float rise=dot(stride,norm(stairStep))*stairGrade;
                    float rate=rise>0?2.46f:3.36f;
                    float limit=std::clamp(rate/std::max(.01f,fabsf(rise)),5.33f,11.9f);
                    targetSpeed=std::min(targetSpeed,limit*(input.walk?.643f:1.f)*effort);
                    load=ease(.12f,.444f,fabsf(rise));
                }
                auto braking=[&](float speed){
                    if(input.walk||down)return 21.f;
                    return std::max(load*13.1f,drive>.04f?.19f:speed>16.f?2.9f:1.04f);
                };
                // At a grazing contact braking the sideways component
                // every tick cancels the only stride the wall permits.
                // Push along the face, keeping the actual input heading
                // for grabs and mantles. Ignore curbs and overhead lips.
                V driveDir=dir;
                if(!down){
                    for(const auto& s:scene){
                        if(!s.near(p+up*.93f,.97f))continue;
                        auto edge=collide(p+up*.327f,up,h-.448f,radius,s,.026f);
                        if(!edge||fabsf(dot(edge.n,up))>.102f)continue;
                        V face=norm(reject(edge.n,up));
                        if(dot(driveDir,face)>-.18f)continue;
                        V away=reject(driveDir,face);
                        float span=len(away);
                        if(span<.204f)continue;
                        driveDir=away/span;
                        // With a shallow glance the next stride is already
                        // parallel to the wall. A steeper approach loses drive.
                        targetSpeed*=lerp(span,1.f,ease(.774f,.943f,span));
                    }
                }
                float along=dot(horiz,driveDir);
                // A runner can lean through a continuous turn. Redirect the
                // existing tangent before applying acceleration so a change
                // in heading cannot add speed or discard it on each step.
                // A deliberate reversal still needs braking and a new push.
                float bend=ease(0.f,.19f,landingRun);
                if(!down&&pace>3.4f&&effort>.54f&&along>(.21f-.556f*bend)*pace){
                    float theta=atan2f(dot(cross(horiz,driveDir),up),along);
                    float rate=std::clamp(89.f/pace,4.76f,8.2f);
                    V heading=rotate(horiz/pace,up,std::clamp(theta,-dt*rate,dt*rate));
                    float drag=braking(pace);
                    // Spend a little speed on a planted cut. A continuous
                    // mouse turn stays below this load, including on exit.
                    float cut=bend*ease(.751f,1.52f,fabsf(theta));
                    float acc=acceleration(pace);
                    float speed=approach(pace,targetSpeed,dt*(pace<targetSpeed?acc:drag));
                    horiz=heading*std::max(0.f,speed-dt*7.82f*cut);
                }else{
                    V sideways=horiz-driveDir*along;
                    float brake=(along<0?60.f:42.f);
                    sideways=limit(sideways,std::max(0.f,len(sideways)-dt*brake));
                    float acc=along<0?std::min(51.f,-along/dt+acceleration(0)):acceleration(along);
                    float drag=braking(along);
                    along=approach(along,targetSpeed,dt*(along<targetSpeed?acc:drag));
                    horiz=driveDir*along+sideways;
                }
            }else if(pace>0){
                float drag=down?42.f:stopRate(scene,horiz/pace,pace);
                if(slideHeel.fixed&&slideHold>0&&skid>0)drag=slideDrag;
                horiz=limit(horiz,std::max(0.f,pace-dt*drag));
            }
            // Reconstruct along the same axis used to remove height.
            // A tilted riser is a foot target. Using it here would add
            // lateral velocity on every single tick of a long slide.
            V tangent=horiz-up*(dot(horiz,floorN)/dot(floorN,up));
            v=norm(tangent,norm(horiz))*len(horiz);
            // A jump that interrupts a planned step should lift off
            // here. A request at a narrow parapet can still use the
            // usual plant and spring, even if the lip is knee high.
            bool interrupt=continuing&&step.distance<=step.release&&buffer>0;
            if(!interrupt&&roll<=0&&!down&&!slide&&skid<.219f&&input.advance>.1f&&
               startReach(dir,scene,buffer>0||input.jumpDown,ev)){
                doReach(scene,dt,ev,input);
                return;
            }
        }else{
            slide=false;
            // Read a low obstacle early enough to gather during the
            // rising step. A high catch still needs the wall within reach.
            bool rising=vertical>=2.8f;
            if(input.advance>.1f&&input.jumpDown&&(!rising||ray(p+up*.357f,dir,1.96f,scene))&&
               startReach(dir,scene,true,ev,rising)){doReach(scene,dt,ev,input);return;}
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
                // The capsule brushes a corner before and after the
                // runner passes the face. Its rotating separation vector
                // is not a wall normal. Wait for an actual panel to bear
                // the load and leave on its tangent.
                if(s.form==Solid::Form::Box){
                    V axis=abs3(s.b.local(col.n));
                    if(std::max({axis.x,axis.y,axis.z})<.9998f)continue;
                }
                if(-col.depth>=closest||fabsf(dot(norm(cross(up,col.n)),horiz))<=3.67f)continue;
                // A foot grazing the edge just left behind is not a
                // wall run. There must be a surface to brace against.
                if(!wall||dot(wallN,col.n)<.5f){
                    V shoulder=p+up*(1.18f-takeoff.lower);
                    auto face=ray(shoulder,-col.n,radius+.379f,scene);
                    if(!face||dot(face.normal,col.n)<.864f)continue;
                }
                closest=-col.depth;found=col;
            }
            if(found && (wallTime<1.46f||dot(wallN,found.n)<.42f)){
                if(!wall||dot(wallN,found.n)<.5f){
                    wallTime=0;
                    ev.emit(Cue::Wall,1,-dot(found.n,right()),found.hit->kind);
                }
                wallTread=footing(*found.hit);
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
            else if(dot(dir,wallN)>.42f||down){
                // Finish the peel before allowing another plant on
                // the same surface. The jump grace period is separate.
                lastWall=wallN;wallLock=.163f;
            }
            wall=false;
        }
        // A sprint, a carrier or a field must still get the regular
        // launch velocity. A direction pressed during the dip interrupts it.
        auto& jumpInPlace=verticalJump;
        using Stand=StandingJump;
        bool stationary=grounded&&roll<=0&&strideAllowed&&!carrier&&pace<.04f&&effort<.025f&&!slide&&!covered;
        bool fromSlide=stationary&&skid>0&&skid<=.481f&&slideDepth>0;
        bool loadingFeet=jumpInPlace.phase==Stand::Loading;
        bool atRest=stationary&&((skid<=0&&stepping<.032f)||fromSlide||loadingFeet);
        bool verticalReady=atRest&&!down&&(compression<.04f||fromSlide||loadingFeet)&&
            step.tail<=0&&dot(floorN,up)>.9997f;
        bool verticalPush=false;
        bool still=atRest&&(input.jump||jumpInPlace.phase==Stand::Loading);
        if(jumpInPlace.phase==Stand::Loading){
            if(!verticalReady||jumpInPlace.time>=.5f*dt){
                verticalPush=verticalReady;
                jumpInPlace.phase=verticalPush?Stand::Flight:Stand::Leaving;
                if(verticalPush){
                    jumpInPlace.time=jumpInPlace.advance(dt);
                    jumpInPlace.airborne=true;
                    if(gathering)v+=jumpInPlace.steer*2.62f;
                }
                buffer=.1f;
            }else buffer=0;
        }else if(buffer>0&&verticalReady&&jumpInPlace.phase==Stand::Settling&&standingRoom(scene,dt)){
            jumpInPlace.loadAgain();
            buffer=0;
        }else if((input.jump||fromSlide)&&buffer>0&&verticalReady&&(jumpInPlace.phase==Stand::Idle||
                 (jumpInPlace.phase==Stand::Leaving&&jumpInPlace.time>=Stand::air+1.f))&&strike==0){
            // A buffered rebound from a moving jump has already gathered
            // on the way down. Only a fresh press starts the full dip.
            // A slide that came to rest already loaded the knees.
            float wind=fromSlide?Stand::fromHip:Stand::load;
            jumpInPlace={Stand::Loading,dt-wind,0};
            if(fromSlide&&slideStop()>.9f)jumpInPlace.heelStart=skid;
            if(standingRoom(scene,dt))buffer=0;
            else jumpInPlace={};
        }
        // A deep slide needs the foot to come back under the hip.
        // Keep the jump buffered until that step, or the edge of the floor.
        bool loading=slide||skid>shoeCatch()-.047f+.013f*ease(.37f,.93f,slideDepth);
        // If a late jump breaks a heel-first recovery, shift out
        // of the sideways stance before the takeoff foot pushes.
        loading|=(slideHold>.095f&&skid>.08f)||(stationary&&skid>.481f);
        // Braking into a two-foot push can take another few ticks.
        bool settling=effort<=.025f&&pace<3.62f&&slideJump&&!carrier;
        loading|=settling&&pace>=.04f&&skid>.085f;
        if(buffer>0&&covered){
            if(slide)buffer=std::max(buffer,.063f);
        }else if(slideJump&&loading&&ray(p+up*.26f+dir*(.13f+pace*dt),-up,.578f,scene)){
            buffer=std::max(buffer,.063f);
        }else if(buffer>0&&roll<=0){
            if(coyote>0){
                float jump=slideJump?8.65f:9.15f;
                if(pace>6.f&&effort>.3f){
                    auto lip=ray(p+up*.29f+dir*std::clamp(pace*.117f,.77f,1.58f),-up,.96f,scene);
                    if(!lip){
                        bool push=!slideJump&&pace>7.f&&coyote>.046f&&dot(norm(horiz,dir),dir)>.72f&&
                            !ray(p+dir*.59f+up*.26f,-up,.9f,scene);
                        reward(Link::Edge,push?1.88f:.95f);
                        if(push){jump+=1.32f;bound=.39f;}
                    }
                    else if(slideJump&&slideTime>.16f&&slideTime<.6f)reward(Link::Slide,.57f);
                }
                // Semi-implicit integration subtracts gravity before
                // moving. Cross the floor skin on the final tick.
                if(verticalPush)jump=.5f*Stand::gravity*(jumpInPlace.duration+dt)-.002f;
                else if(still||settling)jump=5.02f;
                launch(jump,ev,Cue::Jump);
            }else if(wall||wallGrace>0){
                V normal=norm(reject(wallN,up));
                V along=reject(reject(v,up),normal);
                float out=std::clamp(5.32f+dot(dir,normal)*2.35f,3.42f,7.2f);
                float push=std::min(out,len(along)*.81f);
                float tangential=sqrtf(std::max(0.f,len2(along)-sq(push)));
                v=norm(along,forward)*tangential+normal*push;
                if(wallTime>=.22f&&wallTime<=1.18f)reward(Link::Kick,.86f);
                kickOff=footPhase(1.f)<.5f?1.f:-1.f;
                lastWall=wallN;wallLock=.32f;
                launch(9.15f,ev,Cue::Kick);
            }
        }
        if(!grounded&&!wall){
            if(gathering||stopping)effort=len(wish);
            V flat=reject(v,up);
            if(effort>.01f){
                float along=dot(flat,dir);
                float add=std::clamp((input.walk?7.3f:11.7f)*effort-along,0.f,dt*(along<0?16.f:3.27f+5.44f*ease(6,0,pace)));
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
        if(drive>0&&roll<=0&&(!grounded||(!slide&&skid<=shoeCatch()))){
            float step=std::min(drive,dt*(bound>0?5.1f:2.86f));
            if(pace>3.5f&&(effort>.12f||slide))v+=norm(reject(v,up))*step*ease(20.f,15.f,pace);
            drive-=step;
        }
        V planar=limit(reject(v,up),23.f);
        float pullDown=wall?0.f:grounded?24.f:floating?10.8f:24.8f;
        if(jumpInPlace.airborne&&!grounded&&!wall&&strideAllowed)
            pullDown=lerp(Stand::gravity,pullDown,ease(Stand::air,Stand::air+.11f,jumpAge));
        if(wind>0&&!grounded&&!wall){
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
                // A deliberate crouch after stepping off a lower roof
                // can also carry into the roll. Keep ordinary running
                // jumps and stairs free for the next stride.
                bool drop=leap.stepOff&&jumpAge>.881f&&falling>5.89f&&dropMeter>.681f;
                bool soft=(input.duck||landingRoll.prepare>.53f)&&(falling>12.f||drop)&&speed()>1.268f&&
                          dot(norm(v),torso)>.26f;
                if(soft){
                    landingRoll.pace=len(reject(v,floorN));
                    landingRoll.rate=Roll::tempo(landingRoll.pace);
                    landingRoll.exit=std::clamp(landingRoll.load()*.811f,-.273f,2.512f);
                    soft=!rollBlocked(scene,v);
                }
                if(soft){
                    roll=landingRoll.duration();
                    landingRoll.entry=landingRoll.prepare;
                    landingRoll.direction=norm(reject(v,floorN),forward);
                    // Keep the heel under the same point on the floor
                    // even when the player aims across the exit step.
                    landingRoll.mark=p+(up-floorN)*radius+landingRoll.direction*(.114f+landingRoll.stop(1.f));
                }
                recoilV=-std::max(.9f,force*(soft?2.4f:5.5f));
                touchdown={flight(),-falling,landingSoon,ease(.41f,.63f,airTime-jumpAge),airPose};
                impact=std::max(.17f,force);strike=.17f;
                if(leap.active&&!soft)absorption.catchFall(falling,speed());
                ev.emit(Cue::Land,.31f+force*.82f,0,groundKind,tread);
                if(falling>14.f&&!soft)v*=std::max(.53f,1-(falling-14.f)*.028f);
                else if(soft){reward(Link::Roll,.72f);buffer=0;}
                stride=kickOff>0?pi:0.f;
            }
            wall=false;wallGrace=0;airTime=0;dropMeter=0;
        }else{
            airTime+=dt;
            if(!wall)dropMeter+=std::max(0.f,falling)*dt;
            else dropMeter=0;
        }
    }
    void footprints(Scene scene,float dt,Events& ev,bool pushing);
    void tickState(float dt,Input input){
        float pace=speed();
        bool onFeet=(step.active||grounded||wall)&&(!slide||slidingStep())&&roll<=landingRoll.recover();
        float weight=ease(.48f,8.76f,pace);
        bool release=sq(input.advance)+sq(input.sideways)<sq(.025f)&&!input.duck;
        bool check=release&&onFeet&&grounded&&skid<.091f&&!seat.active&&reach.left<=0;
        if(check&&pace>2.8f)brakeSettle=std::max(brakeSettle,.231f*ease(1.8f,6.7f,pace));
        else brakeSettle=check?std::max(0.f,brakeSettle-dt):0.f;
        float loadIn=check?std::max(ease(.0f,.13f,brakeSettle),ease(.75f,5.38f,pace)):0.f;
        if(release&&!grounded&&!wall&&reach.left<=0&&!grip.active)
            loadIn=landingSoon*.713f*ease(2.1f,6.41f,pace);
        brakeLoad=damp(brakeLoad,loadIn,loadIn>brakeLoad?21.f:check?8.2f:20.f,dt);
        if(brakeLoad<.0009f)brakeLoad=0;
        float prior=previousPace;
        float effort=(pace-prior)/dt;
        previousPace=pace;
        float push=onFeet&&input.advance>.014f&&pace<10.8f?ease(8.97f,1.88f,pace)*ease(.026f,.531f,pace):0;
        float driveIn=push*ease(.03f,2.86f,effort);
        pushOff=damp(pushOff,driveIn,driveIn>pushOff?14.f:6.72f,dt);
        if(onFeet&&pace>.134f){
            // Start from a split stance. The runner loads the leading
            // shoe first, then steps past it, accelerating into the run.
            if(grounded&&prior<=.134f&&stepping<.032f&&pace<.914f&&skid<=0&&strike<=0)
                stride=(footPhase(1.f)<.5f?pi:0.f)+tau*.241f;
            stride=fmodf(stride+dt*pi*cadence(),tau);
        }
        if(step.active){
            // A bound lands on the opposite foot. The other knee
            // comes through for the next plant well before runout.
            float t=step.stroke();
            float cycle=.609f*t+.034f*ease(1.f,1.52f,t);
            if(step.gather.fixed)cycle+=.202f*ease(.853f,1.41f,t);
            float phase=(step.side>0?0.f:pi)+cycle*tau;
            float follow=1.f-expf(-dt*31.f*ease(0,.092f,step.age));
            stride=std::fmod(stride+tau+std::remainder(phase-stride,tau)*follow,tau);
        }
        best=std::max(best,pace);
        runTime=damp(runTime,onFeet?weight:0.f,12,dt);
        // Feet leave the ground well before reaching full speed. In
        // particular the free knee comes through on the first push.
        float gait=onFeet?ease(.068f,1.117f,pace):0.f;
        stepping=damp(stepping,gait,gait>stepping?20.f:15.f,dt);
        // The head follows the compression of the stance leg. The heel
        // lands at phase zero, with the eyes lowest a few ticks later.
        float load=2.f*stride-1.08f;
        float support=.011f*stepping+.016f*runTime;
        float follow=-cosf(load)*support-.003f*runTime*cosf(load*2.f+.47f);
        bob=damp(bob,follow,42,dt);
        recoilV+=(-355*recoil-29*recoilV)*dt;recoil+=recoilV*dt;
        recoil=std::clamp(recoil,-.25f,.15f);
        if(!slide)slideCrouch=approach(slideCrouch,0.f,dt*5.9f);
        if(skid>.536f)slideCrouch=std::min(slideCrouch,ease(.896f,.536f,skid));
        float desired=h-.17f-pushOff*.128f-brakeLoad*(.103f-.04f*landing);
        if((slide||skid>0||takeoff.pressSpeed>0)&&!seat.active)
            desired=lerp(desired,1.623f-.692f*slideCrouch,slide||!grounded?1.f:ease(.571f,.992f,skid));
        if(!slide&&skid<=0&&reach.left<=0&&!grip.active)
            desired+=(height-h)*.568f*airborneTuck();
        if(seat.active)desired=lerp(desired,.829f+.016f*ease(7,12,seat.pace),seated);
        // Raising the knees to swing or vault shortens the collision shape
        // without making the head dive when the ankle clears the obstacle.
        if(grip.active&&grip.overhead)desired=std::clamp(dot(grip.pivot-p,up)-.426f,1.27f,1.674f);
        else if((swing>.09f||(reachArm>.07f&&!reach.fast()))&&!input.duck)desired=std::max(eye,desired);
        if(reach.left>0){
            float t=reach.phase();
            // Follow the torso's arc through the catch. Pulling the knees
            // up to clear a ledge can be much faster than lifting the head.
            float lift=reach.rise+.055f+1.427f-reach.eyeHeight;
            float start=std::clamp(reach.incoming*reach.duration,-.14f,lift*1.85f);
            float finish=std::min(.29f,lift*.91f);
            float arc=lift*smooth(t)+t*(1.f-t)*(start*(1.f-t)-finish*t);
            if(reach.high){
                // Match the bend of the back and the drive off the sill.
                // The capsule shrinks around the folded legs, independently
                // of the weight travelling through the shoulders.
                float fold=ease(.273f,.678f,t)*ease(1.012f,.765f,t);
                float neck=lerp(reach.eyeHeight-.905f,.607f,ease(.0f,.23f,t));
                neck-=.339f*fold-.022f*ease(.72f,1.f,t);
                arc=dot(reach.hand-reach.from,up)+reach.hips(t)+neck-reach.eyeHeight;
            }
            float step=dot(p-reach.from,up);
            eye=reach.crossing>0?reach.passingEye()-step:
                std::clamp(reach.eyeHeight+arc-step,reach.high?.201f:.837f,1.68f);
        }else if(reach.pushed()&&!reach.released&&reach.runOut<.242f){
            float tuck=reach.depart+reach.impulse();
            eye=lerp(tuck,desired,ease(.012f,.224f,reach.runOut));
        }else if(reach.fast()&&reach.descent<=0&&!reach.released&&grounded&&reach.runOut<.208f){
            float over=dot(reach.to-reach.from,up);
            eye=lerp(reach.passingEye()-over,desired,ease(.082f,.208f,reach.runOut));
        }else if(reach.descent>0&&!reach.released&&!grounded){
            float t=reach.vaultTime();
            float lift=ease(.251f,.48f,t);
            float leave=reach.passingEye()-dot(reach.to-reach.from,up);
            float track=lerp(leave,.948f+.612f*lift,ease(.0f,.097f,reach.runOut));
            eye=lerp(track,desired,ease(.451f,.566f,t));
        }else eye=damp(eye,desired,downRate(),dt);
        // The foot stops first. The load reaches the hip as the knee
        // yields, then decays through the supporting step.
        landing=damp(landing,strike>.118f?impact:0.f,strike>.118f?30.f:12.f,dt);
        absorption.advance(dt,grounded&&!slide&&roll<=0);
        // A slide bridges several steps. The contact normal of an
        // individual riser rolls from its edge to horizontal every
        // few frames. Carry the inclination under the seat instead.
        if(!grounded||skid<=.01f||len2(slideNormal)<.9f)slideNormal=floorN;
        else slideNormal=norm(slideNormal+limit((floorN-slideNormal)*.211f,.083f),floorN);
        bool low=slide&&!seat.active;
        // Keep the downward velocity on an interrupted slide, then
        // load the planted foot before reversing the motion.
        if(low||skid<=0.f)slideDepth=0;
        else if(!grounded&&slideDepth==0)slideDepth=skid;
        if(low&&slideSpeed<=0)slideSpeed=sitRate;
        if(!grounded||skid<=0)slideHold=0;
        if(!low&&skid>0){
            float rate=riseRate();
            if(slideHeel.fixed&&slideHold>0){
                // Catch the sideways step, balance on both feet, then
                // bring each shoe back under its hip in turn.
                rate=slideStand*lerp(.637f,1.f,ease(.434f,.746f,skid));
                rate*=lerp(.331f,1.f,ease(.147f,.286f,skid));
            }
            slideSpeed=approach(slideSpeed,grounded?-rate:-3.248f,dt*slideBrake);
        }
        if(low||skid>0)skid=std::clamp(skid+dt*slideSpeed,0.f,1.f);
        float target=seat.active?ease(0,seat.duration*.87f,seat.age):0;
        seated=damp(seated,target,seat.active?36.f:15.f,dt);
        float fold=sat((height-h)/(height-crouched));
        if(slide||takeoff.pressSpeed>0)fold=lerp(smooth(skid),1.f,slideCrouch);
        else if(skid>0)fold=std::max(smooth(skid),fold);
        compression=damp(compression,fold,18,dt);
        turnLean=damp(turnLean,0,10,dt);
        swing=damp(swing,grip.active?1.f:readyGrip,grip.active?68.f:readyGrip>0?39.f:18.f,dt);
        if(grip.lock>0&&!grip.overhead)swing=1-ease(.004f,.171f,grip.released());
        ascent=damp(ascent,scramble.active?1.f:0.f,scramble.active?21.f:15.f,dt);
        lean=damp(lean,wall?wallSide:0.f,10,dt);
        float airborne=grounded||step.active?0.f:1.f;
        if(reach.high)airborne*=1.f-ease(.51f,.854f,reach.phase())*ease(.02f,.47f,reachArm);
        airPose=damp(airPose,airborne,11,dt);
        reachArm=damp(reachArm,reach.left>0?1.f:0.f,reach.left>0?25.f:13.f,dt);
        float transfer=reach.left>0?ease(.06f,.61f,reach.phase()):0.f;
        vaultPose=damp(vaultPose,transfer,transfer>vaultPose?37.f:17.f,dt);
        twist=damp(twist,dot(v,right())*.048f+turnLean*1.8f,12,dt);
        fovSpeed=damp(fovSpeed,ease(3,19,pace)+(slide?.15f:0),6.8f,dt);
        action=reach.left>0?(reach.high?Action::Mantle:Action::Vault):
            seat.active?Action::Slide:grip.active?Action::Swing:scramble.active?Action::Ascent:wall?Action::Wall:boost>0?Action::Updraft:roll>0?Action::Roll:
            grounded?(slide?Action::Slide:h<1.4f?Action::Duck:pace<.65f?Action::Idle:input.walk?Action::Walk:Action::Run):
            floating?Action::Float:dot(v,up)>0?Action::Jump:Action::Fall;
    }
    float downRate() const{return h<1.55f?21.f:15.f;}
    void tick(Scene scene,const std::vector<Field> &fields,Input in,Events& ev,float dt=tickPeriod(),V pull=Y){
        if(carrier){
            bool present=false;
            for(const Solid& s:scene)if(s.kind==Kind::Carrier&&s.key==carrier){
                // Advance the body and each planted heel through the same rotation.
                p=s.carry(p,dt);
                supportVelocity=s.velocityAt(p);
                present=true;
                break;
            }
            if(!present){carrier=0;supportVelocity=zero;}
        }
        // Transport existing contacts before probing for new ones. A hand
        // that just touched a moving edge is already in this tick's frame.
        auto transport=[&](Footprint& pad){
            if(!pad.fixed||!pad.carrier)return;
            for(const auto& s:scene)if(s.kind==Kind::Carrier&&s.key==pad.carrier){
                pad.moveWith(s,dt);return;
            }
            pad.fixed=false;
        };
        transport(takeoff.sole);transport(takeoff.other);
        for(auto& foot:soles)transport(foot);
        for(auto& hand:palms)transport(hand);
        if(reach.left>0&&reach.carrier)for(const auto& s:scene){
            if(s.kind!=Kind::Carrier||s.key!=reach.carrier)continue;
            reach.hand=s.carry(reach.hand,dt);reach.to=s.carry(reach.to,dt);
            if(carrier==reach.carrier||reach.high)reach.from=s.carry(reach.from,dt);
            for(auto& q:reach.foothold)q=s.turnWith(q,dt);
            for(auto& q:reach.press)q=s.turnWith(q,dt);
            reach.stepOn=s.turnWith(reach.stepOn,dt);
            reach.normal=s.turnWith(reach.normal,dt);
            reach.edge=s.turnWith(reach.edge,dt);
            reach.dir=norm(reject(s.turnWith(reach.dir,dt),up),reach.dir);
            break;
        }
        look(in.lookX,in.lookY);align(pull);V prev=p;
        bool standing=grounded,onWall=wall,plantable=standing&&!seat.active&&skid<=heelCatch&&!carrier;
        float lastStep=footPhase(1.f);
        bool onStep=step.active;
        tickMotion(scene,fields,in,dt,ev);
        if(reach.crossing>0&&reach.left<=0){
            if(reach.descent>0&&!standing&&grounded)
                reach.descent=std::clamp(reach.descent,std::max(dt,reach.runOut-dt),std::max(dt,reach.runOut));
            if(reach.descent>0&&!reach.pushed()&&!grounded&&!reach.released&&dot(v,up)<-.4f){
                // Recheck the deck underneath the projected foot. The
                // runner can change lanes during the drop or clear the
                // originally predicted landing.
                float remaining=std::clamp(reach.descent-reach.runOut,0.f,.63f);
                V end=p+reject(v,up)*remaining;
                auto floor=ray(end+up*.103f,-up,5.59f,scene);
                if(floor&&dot(floor.normal,up)>.69f){
                    float speed=dot(v,up)-12.4f*dt;
                    float h=std::max(0.f,floor.t-.103f);
                    float to=(speed+sqrtf(speed*speed+49.6f*h))/24.8f;
                    reach.descent+=std::clamp(reach.runOut+to-reach.descent,-.013f,.017f);
                }
            }
            bool interrupted=!grounded&&(reach.descent<=0||standing||wall||scramble.active||seat.active);
            if(interrupted||grip.active||roll>0||slide||step.active)reach.released=true;
        }
        if(!step.active){
            if(onStep)step.tail=RunningStep::recover;
            if(dot(step.axis,up)<.9999f)step.tail=0;
            if(step.tail>0){
                // Finish the rotation of the free leg even if control
                // has already returned to the regular run.
                step.distance+=dot(p-prev,step.travel);
                step.tail=std::max(0.f,step.tail-dt);
                if(wall||grip.active||roll>0||reach.left>0||seat.active||scramble.active)step.tail=0;
            }
            previousStep.active=false;
        }
        auto& jump=verticalJump;
        using Stand=StandingJump;
        if(grounded||wall||step.active||scramble.active||grip.active||reach.left>0||seat.active)jump.airborne=false;
        if(jump.phase==Stand::Flight){
            // Air control can carry us over an edge, or to a higher
            // floor. Only play the two-foot catch on a level return.
            if(grounded&&fabsf(jump.time-Stand::air)<.038f){
                jump.phase=Stand::Settling;
                jump.time=Stand::air;
            }else if(grounded||jump.time>Stand::air||(jump.time>.084f&&speed()>1.84f)){
                // Complete toe extension before parting the legs. The
                // departure tick still clears the previous stride.
                jump.phase=Stand::Leaving;
                if(jump.airborne){
                    // When steering from a two-foot jump into a stride,
                    // gather for the floor at its new elevation.
                    leap={true,0,speed(),.35f,0,true};
                }
            }
        }
        if(jump.phase!=Stand::Idle&&jump.phase!=Stand::Leaving){
            bool interrupt=wall||grip.active||seat.active||reach.left>0||scramble.active||
                step.active||roll>0||(!grounded&&jump.phase==Stand::Loading);
            if(jump.phase==Stand::Settling&&(!grounded||speed()>.109f||in.duck))interrupt=true;
            if(interrupt)jump.phase=Stand::Leaving;
        }
        if(standing&&!grounded)kickOff=lastStep<.5f?1.f:-1.f;
        bool lateJump=leap.stepOff&&jumpAge==0&&!standing&&!onWall&&dot(v,up)>4.f;
        if(jumpAge==0||wall||grip.active||seat.active||reach.left>0||scramble.active||
           (roll>0&&rollAge()>.13f)||(grounded&&strike<=0))leap={};
        if(jumpAge==0){
            takeoff={};
            if(lateJump&&!grip.active&&reach.left<=0&&!wall)leap={true,0,speed(),.35f,0};
            if(plantable&&!grounded&&!jump.airborne&&reach.left<=0&&!grip.active)leaveGround(scene,prev);
        }
        // A stride can leave a roof without a jump press. Keep its
        // leading leg, but let the actual drop decide when to reach
        // for the next surface. A coyote jump can still replace it.
        if(!grounded&&plantable&&jumpAge>0&&airTime>0&&
           !wall&&!grip.active&&reach.left<=0&&!scramble.active&&!seat.active&&
           !step.active&&step.tail<=0&&roll<=0&&jump.phase==Stand::Idle&&speed()>.65f){
            leap={true,0,speed(),.35f,0,true};
            // If the next foot found only air, it is still in
            // front. Don't scissor the legs to invent a last plant.
            if(!soles[kickOff>0].fixed&&footPhase(kickOff)<.168f)
                kickOff=-kickOff;
            const auto& heel=soles[kickOff>0];
            float forwardSpeed=dot(heel.along,v);
            if(heel.fixed&&heel.surface==Support::Floor&&forwardSpeed>.72f*speed()){
                // The hips can pass the roof edge before the rear
                // toe. Only carry the part of stance still in reach.
                float behind=dot(prev-heel.at,heel.along);
                takeoff={};
                takeoff.sole=heel;
                takeoff.base=prev;
                takeoff.approach=stepping;
                takeoff.roll=std::clamp((behind-.119f)*1.422f,0.f,1.07f)
                            *lerp(1.f,1.25f,ease(2.4f,7.91f,speed()));
                takeoff.lift=std::clamp((.501f-behind)/forwardSpeed,0.f,.06f);
            }
        }
        takeoffStep(dt);
        if(leap.active){
            float stop=sq(in.sideways)+sq(in.advance)<sq(.094f)?1.f:0.f;
            leap.brake=damp(leap.brake,stop,14.f,dt);
            if(boost>0||leap.draft>0)leap.draft+=dt;
        }
        if(reach.left>0&&!reach.high)kickOff=-reach.lead;
        if(wall&&!onWall)stride=wallSide>0?0.f:pi;
        // Keep the arm travelling after the last push. Touching down
        // resets the traction timer before the shoulders have unwound.
        wallFollow=wall?wallTime:fabsf(lean)>.001f?wallFollow+dt:0.f;
        path+=len(p-prev);
        tickState(dt,in);
        for(auto& wake:wakes)if(wake.age<Wake::life)wake.age+=dt;
        footprints(scene,dt,ev,in.advance>.245f);
        disturbWater(!standing);
        // Reach with the shoes before compressing at impact. The
        // duck button can also mean sliding under a low ceiling.
        bool prepare=in.duck&&leap.active&&!grounded&&leap.remaining<.341f&&
                     speed()>1.268f&&dot(norm(reject(v,up)),torso)>.26f&&
                     (dropMeter>.91f||(leap.stepOff&&jumpAge>.881f));
        landingRoll.prepare=approach(landingRoll.prepare,prepare?1.f:0.f,dt*6.49f);
        // When a tucked shoe clears a lip, the collision capsule drops
        // well before the head. Probe all the way to the hood instead
        // of treating the usual standing height as a solid ceiling.
        float room=reach.crossing>0&&!reach.released?std::max(height,eye+.168f):height;
        if(h<room-.001f){
            auto roof=ray(p+up*.29f,up,room-.28f,scene);
            if(roof)room=.29f+roof.t;
        }
        // The crouch can unwind as the back of the hood clears the
        // beam. A runner still on the hip already has room to rise.
        clearance=grounded&&!slide&&clearance<height?std::min(room,clearance+dt*4.81f):room;
    }
    static constexpr float tickPeriod(){return gs::tick;}
};

} // namespace gs

#include "grips.hpp"
#include "banister.hpp"
#include "contacts.hpp"
#include "striding.hpp"
