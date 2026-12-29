#include "game/practice.hpp"
#include "game/posture.hpp"
#include "view/camera.hpp"
#include <cstdio>
#include <initializer_list>
#include "pace.hpp"
using namespace gs;

namespace {
// Bone lengths and the unsigned angle are identical on both sides of
// a flipped elbow. Check the bend plane against the moving rib cage.
bool naturalArm(const Posture& pose,int i){
    const auto& arm=pose.arms[i];
    V u=norm(arm.joint-arm.root),v=norm(arm.end-arm.joint);
    V line=norm(arm.end-arm.root);
    V spine=norm(pose.chest-pose.pelvis);
    V back=norm(cross(pose.shoulders,spine));
    V pole=norm(reject(u,line));
    V across=norm(cross(u,v));
    if(!std::isfinite(dot(u,v)+arm.twist+dot(arm.bearing,across))||
       dot(u,v)<cosf(150.f*rad)||dot(u,v)>cosf(8.f*rad))return false;
    if(dot(arm.bearing,across)<cosf(24.f*rad)||fabsf(arm.twist)>106.f*rad)return false;
    // Below shoulder height, carry the neutral elbow from the runner's
    // side to the wrist by the shortest rotation of the entire arm.
    if(dot(line,spine)<.46f){
        V rest=back-(line-spine)*(dot(back,line)/(1-dot(spine,line)));
        if(dot(pole,rest)<.17f)return false;
    }
    return true;
}

// Test the moving segments. The joints can be far apart while the
// shin cuts right through the other thigh. Exclude the shared seat.
struct Segment {
    V a,b;
    float radius;
    float gap(const Segment& other)const{
        V u=b-a,v=other.b-other.a,w=a-other.a;
        float aa=dot(u,u),bb=dot(u,v),cc=dot(v,v),dd=dot(u,w),ee=dot(v,w);
        float p=sat((bb*ee-cc*dd)/std::max(.0000001f,aa*cc-bb*bb));
        float q=sat((bb*p+ee)/cc);
        p=sat((bb*q-dd)/aa);
        return len(w+u*p-v*q)-radius-other.radius;
    }
};
std::array<Segment,3> outline(const Posture::Limb& l){
    V heel=l.end-l.normal*.041f;
    return {{{lerp(l.root,l.joint,.185f),l.joint,.089f},
             {l.joint,l.end,.063f},
             {heel-l.along*.024f,heel+l.along*.184f-l.normal*.012f,.064f}}};
}
float legRoom(const Posture& p){
    auto left=outline(p.legs[0]),right=outline(p.legs[1]);
    float clearance=1;
    for(auto& a:left)for(auto& b:right)clearance=std::min(clearance,a.gap(b));
    return clearance;
}
bool legsClear(const PoseTrack& track){
    return legRoom(track.now)>=0&&legRoom(track.sample(.5f))>=0;
}

struct Check {
    PoseTrack track;
    int frames=0,errors=0,feet=0,hands=0,treads=0,wall=0,swing=0,ledge=0;
    float lengthError=0,rootStep=0,hingeStep=0,shoeError=0,handError=0;
    float grabError=0,holdError=0,deckError=0,low=100,spread=0;
    void joint(const Posture::Limb& l,const Posture::Limb& old,float a,float b,bool sampled){
        float upper=len(l.joint-l.root),lower=len(l.end-l.joint);
        if(!std::isfinite(upper+lower+len(l.along)+len(l.normal)+len(l.root))||
           fabsf(dot(l.normal,l.along))>.001f||fabsf(len(l.along)-1.f)>.001f||
           fabsf(len(l.normal)-1.f)>.001f){errors++;return;}
        if(sampled){
            if(fabsf(upper-a)>.055f||fabsf(lower-b)>.055f)errors++;
            return;
        }
        // Protect the hinge from folding back into the thigh or biceps.
        if(dot(l.joint-l.root,l.end-l.joint)<-.87f*upper*lower)errors++;
        lengthError=std::max({lengthError,fabsf(upper-a),fabsf(lower-b)});
        rootStep=std::max(rootStep,len(l.root-old.root));
        hingeStep=std::max(hingeStep,len(l.joint-old.joint));
    }
    void sample(const Runner& r,Scene scene){
        track.advance(r,scene,frames*tick);
        auto& pose=track.now;
        auto mid=track.sample(.5f);
        if(legRoom(pose)<0||legRoom(mid)<0)errors++;
        for(int i=0;i<2;i++){
            const auto& l=pose.legs[i];const auto& a=pose.arms[i];
            const auto& foot=r.soles[i];const auto& hand=r.palms[i];
            joint(l,track.last.legs[i],Posture::thigh,Posture::shin,false);
            joint(a,track.last.arms[i],Posture::humerus,Posture::forearm,false);
            joint(mid.legs[i],l,Posture::thigh,Posture::shin,true);
            joint(mid.arms[i],a,Posture::humerus,Posture::forearm,true);
            if(!naturalArm(pose,i)||!naturalArm(mid,i))errors++;
            V heel=l.end-l.normal*Posture::sole;
            V palm=a.end-a.normal*Posture::palm+a.along*.061f;
            if(r.wall){
                auto depth=[&](V p){return dot(p-r.wallPoint,r.wallN);};
                if(depth(a.joint)<.065f||depth(a.end+a.along*.061f)<.025f)errors++;
                // Check the underside of the recovering shoe too. When
                // viewed side-on the near leg can obscure the entire heel.
                V across=cross(l.along,l.normal);
                for(float fore:{-.064f,.185f})for(float side:{-.046f,.046f})
                    if(depth(heel+l.along*fore+across*side)<-.003f)errors++;
            }
            if(foot.fixed&&foot.weight>.999f){
                // The point of support rolls from the heel to the ball.
                V toe=heel+l.along*.148f;
                float slip=std::min(len(heel-foot.at),len(toe-foot.at-foot.along*.148f));
                // On the wall the toe takes the pressure and the heel
                // swings free around that smaller contact.
                if(foot.surface==Support::Climb)slip=len(heel+l.along*.216f-foot.at);
                shoeError=std::max(shoeError,slip);
                feet++;
                if(r.groundKind==Kind::Stair&&foot.surface==Support::Floor)treads++;
                if(foot.surface==Support::Wall)wall++;
                if(foot.carrier)deckError=std::max(deckError,slip);
            }
            if(hand.fixed&&hand.weight>.999f&&hand.surface!=Support::Ledge){
                handError=std::max(handError,len(palm-hand.at));hands++;
            }
            if(hand.fixed&&hand.surface==Support::Ledge&&r.reach.left>0){
                float gap=dot(r.reach.hand-r.p,r.reach.dir);
                if(r.reach.high?(r.reach.phase()>.25f&&r.reach.phase()<.45f):(gap>.14f&&gap<.38f)){
                    holdError=std::max(holdError,len(palm-hand.at));ledge++;
                }
            }
            if(r.grip.active&&r.grip.overhead){
                V pivot=r.grip.pivot+r.grip.pole*(i?.218f:-.218f);
                V hook=a.end+a.along*.071f-a.normal*r.grip.depth();
                grabError=std::max(grabError,len(hook-pivot));swing++;
            }
        }
        if(r.wall){
            V d=pose.legs[0].end-pose.legs[1].end;
            spread=std::max(spread,fabsf(dot(d,norm(cross(r.up,r.wallN)))));
            low=std::min(low,r.speed());
        }
        frames++;
    }
    int result(const char* where)const{
        printf("%s %d frames, %d invalid, max bone error %.6f, tick root %.3f hinge %.3f, shoe %.4f (%d, stairs %d wall %d), palm %.4f (%d), grab %.4f (%d), ledge %.4f (%d), deck %.4f, wall min %.2f spread %.2f\n",
            where,frames,errors,lengthError,rootStep,hingeStep,shoeError,feet,treads,wall,handError,hands,
            grabError,swing,holdError,ledge,deckError,low,spread);
        return errors||lengthError>.0002f||rootStep>.29f||hingeStep>.37f||shoeError>.018f||
               handError>.018f||holdError>.018f||grabError>.018f;
    }
};

enum Route { RailVault, Lamp, Kiosk, Stairs, Gallery };
int actual(Route route,bool flying=false){
    Game g;g.restart(homeSeed,route==Gallery?WallPass::start():Anchor{});
    RoofRun roof;GardenRun stairs;Check c;
    auto& r=g.r;
    if(flying)r.v=r.forward*11.9f;
    if(route==Lamp||route==Kiosk){r.forward=roof.approach(route==Lamp);r.pitch=.118f;}
    bool kick=false,spring=false,climbed=false;
    float lastEye=0,yield=0,drive=0;
    int n=route==Stairs?1580:route==Gallery?412:route==RailVault?351:route==Kiosk?382:339;
    for(int i=0;i<n;i++){
        Cell before=g.city.origin;
        int runUp=flying?-22:54;
        float approach=r.speed();
        Input in=route==Stairs?stairs.input(g):route==Gallery?WallPass{}.input(g,runUp):
                 route==RailVault?rehearsal(g):roof.input(g,route==Lamp);
        g.step(in);
        if(g.city.origin!=before)c.track.rebase(Fold::frame(g.city.origin,before));
        for(auto s:g.events.sounds)if(s.type==Cue::Kick)kick=true;
        g.events.sounds.clear();
        c.sample(r,g.city.near);
        if(route==RailVault||route==Kiosk||route==Gallery){
            for(auto& arm:c.track.now.arms){
                V forearm=norm(arm.end-arm.joint);
                if(dot(forearm,arm.along)<cosf(87.f*rad)||
                   fabsf(dot(forearm,cross(arm.along,arm.normal)))>sinf(34.f*rad))c.errors++;
            }
        }
        if(route==Kiosk&&r.reach.high&&r.reach.left>0){
            const auto& pose=c.track.now;
            V edge=r.reach.lip(),out=norm(cross(r.reach.edge,r.reach.normal));
            auto clearance=[&](V at){
                return std::max(dot(at-edge,out),dot(at-edge,r.up));
            };
            for(auto& leg:pose.legs){
                if(clearance(leg.joint)<.086f)c.errors++;
                V sole=leg.end-leg.normal*Posture::sole;
                // The toe hinge bends forward from the ball when the
                // planted heel lifts off the deck.
                bool push=&leg==&pose.legs[r.reach.lead>0]&&len2(r.reach.stepOn)>.001f&&
                          r.reach.phase()>=r.reach.plantTime();
                V tip=sole+leg.along*.185f;
                if(push)tip=sole+leg.along*.148f-out*.037f;
                if(clearance(sole-leg.along*.06f)<-.004f||clearance(tip)<-.004f)c.errors++;
            }
            float t=r.reach.phase(),eye=dot(r.p-edge,r.up)+r.eye;
            // The hips can rise faster than the head as the knees fold.
            // Follow the shoulders through the catch and the press.
            float neck=eye-dot(pose.chest-edge,r.up);
            if(neck<.054f||neck>.315f)c.errors++;
            if(t>.35f&&t<.58f&&dot(pose.chest-edge,r.up)<-.01f&&
               dot(pose.chest-edge,out)<.239f)c.errors++;
            if(t>.06f&&fabsf(eye-lastEye)>6.5f*tick)c.errors++;
            if(t>.19f&&t<.33f&&eye<lastEye)yield+=lastEye-eye;
            if(t>.72f&&t<.93f&&eye>lastEye)drive+=eye-lastEye;
            lastEye=eye;
        }
        if(route==Lamp){
            auto lens=eyes(r,74.f,1.f);
            float eye=dot(lens.p,r.up);
            if(r.grip.overhead&&(r.grip.active||r.grip.lock>0||r.swing>.2f)&&
               len(lens.p-c.track.now.chest)>.34f)c.errors++;
            if(r.spring>.116f){
                V neck=lens.p-c.track.now.chest;
                if(dot(neck,r.up)<.069f||len(neck)>.34f||fabsf(eye-lastEye)>.147f)c.errors++;
            }
            lastEye=eye;
        }
        spring|=r.spring>0;
        climbed|=r.scramble.active;
        if(g.resetFlash>0)c.errors++;
        if(route==Gallery&&i>57+runUp&&i<157+runUp){
            if(flying&&(r.speed()<11.63f||r.speed()>12.51f))c.errors++;
            if(!flying&&(r.speed()<approach-.19f||r.speed()>approach+.15f))c.errors++;
        }
        if(route==Gallery&&r.wall&&dot(r.p-r.wallPoint,r.wallN)<radius-.001f)c.errors++;
    }
    constexpr const char* names[]={"rail","lamp","kiosk","stairs","gallery"};
    if(route==Gallery&&(!kick||c.wall<8||c.hands<4||c.low<(flying?11.57f:7.71f)||c.spread<.79f))c.errors++;
    if(route==Stairs&&(c.treads<60||r.p.y<15.8f))c.errors++;
    if(route==RailVault&&c.ledge==0)c.errors++;
    if(route==Lamp&&(!spring||c.swing<14))c.errors++;
    if(route==Kiosk){
        printf("Shoulder yield %.3f m, drive %.3f m\n",yield,drive);
        if(!climbed||c.ledge<4||!r.grounded||r.p.y<4.29f||yield<.016f||drive<.38f)c.errors++;
    }
    return c.result(names[route]);
}

// Exercise the full stride, including samples on both sides of an
// impact. Near full extension a smooth ankle path can still flip the
// knee several centimetres in one tick. Measure it in hip space.
int levelGait(){
    Solid floor({0,-1,0},{60,2,140});
    Scene scene(&floor,1);
    int bad=0,count=0;
    float worst=0,slip=0;
    for(float speed:{4.2f,5.16f,5.2f,7.f,8.3f,10.4f,11.9f})for(float phase:{0.f,.053f,.314f}){
        Runner r;Events ev;PoseTrack rig;
        r.p={0,.001f,18};r.v=-Z*speed;r.stride=phase;
        float low=2,high=-2,roll=0,tilt=0;
        int strikes[2]{};
        V delta[2]{};
        for(int j=0;j<288;j++){
            r.tick(scene,{},Input{.advance=speed/11.9f},ev);
            rig.advance(r,scene,j*tick);
            if(j<90)continue;
            const auto& p=rig.now;
            low=std::min(low,p.pelvis.y);
            high=std::max(high,p.pelvis.y);
            roll=std::max(roll,fabsf(p.waist.y));
            tilt=std::max(tilt,fabsf(p.carriage.y));
            if(!legsClear(rig))bad++;
            for(int i=0;i<2;i++){
                auto& foot=p.legs[i];auto& before=rig.last.legs[i];
                V step=(foot.joint-foot.root)-(before.joint-before.root);
                if(j>90){
                    float change=len(step-delta[i]);
                    worst=std::max(worst,change);
                    if(change>.012f+.0026f*(speed-4))bad++;
                }
                delta[i]=step;
                if(!naturalArm(p,i))bad++;
                const auto& sole=r.soles[i];
                if(!sole.fixed)continue;
                if(sole.weight<.5f)strikes[i]++;
                if(sole.weight<.999f)continue;
                V ball=foot.end-foot.normal*Posture::sole+foot.along*.148f;
                slip=std::max(slip,len(ball-sole.at-sole.along*.148f));
            }
            count++;
        }
        if(strikes[0]<2||strikes[1]<2||roll<.065f||tilt<.019f||high-low<.028f)bad++;
    }
    printf("Level running %d poses, knee delta %.1f mm, slip %.1f mm, %d invalid\n",
           count,1000*worst,1000*slip,bad);
    return bad||slip>.004f;
}

// Jump on each part of the stride, including the gap between supports.
// The collision path can leave the ground early. The shoe and camera must
// still finish the push, with the same foot carrying it until release.
int runningJumps(){
    Solid floor({0,-1,0},{150,2,160});
    Scene scene(&floor,1);
    int invalid=0,plants[2]{};
    float slip=0,shoe=0,wrist=0,hinge=0,eye=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    for(int start:{0,48,240})for(int phase=0;phase<50;phase++){
        Runner r;Events ev;PoseTrack rig;
        r.p={0,.001f,25};
        int jump=start+phase+3;
        bool pressed=false,landed=false;
        float prevEye=0;
        for(int j=0;j<jump+156;j++){
            Input in;
            in.advance=(j>=3&&(start||j>=jump)&&j<=jump+58);
            in.jump=j==jump;
            r.tick(scene,{},in,ev);
            rig.advance(r,scene,j*tick);
            if(!legsClear(rig))invalid++;
            float h=eyes(r,74,1).p.y;
            if(j>=jump){
                eye=std::max(eye,fabsf(h-prevEye)/tick);
                if(j==jump&&r.grounded)invalid++;
                bool impact=r.grounded&&!landed;
                if(impact)landed=true;
                for(int s=0;s<2;s++){
                    auto& a=rig.now.arms[s];auto& l=rig.now.legs[s];
                    auto& b=rig.last.arms[s];auto& m=rig.last.legs[s];
                    if(impact&&len((a.end-a.root)-(b.end-b.root))>.034f)invalid++;
                    for(auto pair:{std::pair{&a,&b},std::pair{&l,&m}}){
                        auto& [u,v]=pair;
                        hinge=std::max({hinge,angle(u->joint-u->root,v->joint-v->root),
                            angle(u->end-u->joint,v->end-v->joint)});
                    }
                    wrist=std::max(wrist,angle(a.end-a.joint,a.along));
                    shoe=std::max(shoe,angle(l.along,m.along));
                    V heel=l.end-l.normal*Posture::sole;
                    V ball=heel+l.along*.148f;
                    if(std::min(heel.y,ball.y)<-.003f)invalid++;
                    auto& t=r.takeoff;
                    if(s==(r.kickOff>0)&&t.contact()>.99f&&t.age<=t.lift){
                        slip=std::max(slip,len(ball-t.sole.at-t.sole.along*.148f));
                        if(!pressed)plants[s]++;
                        pressed=true;
                    }
                }
            }
            prevEye=h;
        }
        if(!pressed||!landed||r.speed()>.01f||r.takeoff.sole.fixed)invalid++;
    }
    printf("Running jumps %d left %d right, toe %.4f, shoe %.1f, limb %.1f, wrist %.1f, eye %.2f, %d invalid\n",
           plants[0],plants[1],slip,shoe,hinge,wrist,eye,invalid);
    return invalid||!plants[0]||!plants[1]||slip>.005f||shoe>19.f||hinge>19.f||wrist>29.f||eye>10.5f;
}

// Interrupt a neutral jump with direction, crouch, a change of
// view or a buffered second jump. Exercise the half-tick poses too.
int standingJumps(){
    Solid ground({0,-1,0},{140,2,140});
    Scene scene(&ground,1);
    enum Change { None, Forward, Back, Side, Tuck, Turn, LookDown, Again };
    int cases=0,bad=0;
    float step=0,swing=0,shake=0,clearance=1;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    auto toe=[](const Posture::Limb& l){return l.end-l.normal*Posture::sole+l.along*.148f;};
    for(Change mode:{None,Forward,Back,Side,Tuck,Turn,LookDown,Again})
    for(int at:{3,41,71,92,117,155,171,180,208,240,282}){
        if(mode==None&&at!=3)continue;
        Runner r;PoseTrack rig;Events ev;r.p=Y*.0007f;
        bool air=false;
        int pushes=0,catches=0,off=0,land=0,sink=0,peak=0;
        float minHip=1,high=0,depth=1,reach=0;
        V oldEye{},velocity{};
        for(int j=-40;j<483;j++){
            Input in;
            in.jump=j==0||(mode==Again&&j==at);
            in.jumpDown=(j>=0&&j<11)||(mode==Again&&j>=at&&j<at+11);
            if(j>=at){
                in.advance=mode==Forward?1.f:mode==Back?-1.f:0;
                if(mode==Side)in.sideways=1;
                if(mode==Turn&&j<at+19)in.lookX=.074f;
                if(mode==LookDown&&j<at+19)in.lookY=.084f;
                in.duck=mode==Tuck;
            }
            r.tick(scene,{},in,ev);
            rig.advance(r,scene,j*tick);
            V eye=eyes(r,74,1).p;
            if(j<0){oldEye=eye;continue;}
            V delta=eye-oldEye;
            if(!std::isfinite(len2(delta)))bad++;
            shake=std::max(shake,len(delta-velocity));
            velocity=delta;oldEye=eye;
            if(!air&&!r.grounded){off=j;pushes++;}
            if(air&&r.grounded){land=j;catches++;}
            air=!r.grounded;
            auto& p=rig.now;auto& q=rig.last;
            auto mid=rig.sample(.5f);
            clearance=std::min({clearance,legRoom(p),legRoom(mid)});
            if(angle(p.chest-p.pelvis,q.chest-q.pelvis)>7.f)bad++;
            for(int i=0;i<2;i++){
                auto& a=p.arms[i];auto& b=q.arms[i];
                auto& l=p.legs[i];auto& k=q.legs[i];
                if(!naturalArm(p,i)||!naturalArm(mid,i)||toe(l).y<-.004f)bad++;
                swing=std::max({swing,angle(a.joint-a.root,b.joint-b.root),angle(a.end-a.joint,b.end-b.joint),
                                 angle(l.joint-l.root,k.joint-k.root),angle(l.end-l.joint,k.end-k.joint)});
                if(mode==None){
                    if(!air&&j!=land)step=std::max(step,len(toe(l)-toe(k)));
                    if(air&&j==off&&a.end.y<a.root.y+.23f)bad++;
                    if(air)reach=std::max(reach,a.end.y-a.root.y);
                }
            }
            if(!off)minHip=std::min(minHip,p.pelvis.y);
            if(air&&p.pelvis.y>high){high=p.pelvis.y;peak=j;}
            if(land&&p.pelvis.y<depth){depth=p.pelvis.y;sink=j-land;}
            if(mode!=Again&&j>std::max(land+152,at+64)&&land)break;
        }
        if(!pushes||pushes!=catches||air||pushes>2)bad++;
        if(mode==Again&&at>=155&&pushes!=2)bad++;
        if(mode==None&&(off<72||off>106||land-off<70||land-off>80||
           peak-off<30||peak-off>42||high<1.43f||high>1.57f||minHip>.668f||depth>.683f||
           sink<27||sink>44||reach<.469f))bad++;
        cases++;
    }
    printf("Standing jump %d, slip %.4f, swing %.2f, camera %.3f, clearance %.4f, %d invalid\n",
           cases,step,swing,shake,clearance,bad);
    return bad||step>.004f||swing>19.f||shake>.045f||clearance<0;
}

// Walk and sprint over an edge between different parts of the
// stride. A departing capsule must not follow the old roof's rounded
// collision normal, or repeatedly "land" on that same corner.
int runOffEdge(){
    int drops=0,bad=0;
    float slip=0,turn=0,speedLoss=0;
    auto ball=[](const auto& l){return l.end-l.normal*Posture::sole+l.along*.148f;};
    for(float pace:{2.15f,4.68f,7.45f,11.9f})for(float height:{.367f,1.4f,5.8f})
    for(int phase=0;phase<12;phase++){
        Solid scene[]={Solid({0,-.175f,6},{40,.35f,12}),Solid({0,-.175f-height,-27},{40,.35f,54})};
        Runner r;PoseTrack rig;Events ev;
        r.v=-Z*pace;r.p={0,.0007f,pace*.469f};r.stride=phase*tau/24;
        r.runTime=ease(.46f,8.7f,pace);r.stepping=ease(.12f,2.3f,pace);
        rig.advance(r,scene,0);
        int off=-1,land=-1;
        V support{};
        for(int t=1;t<=185;t++){
            Input in;in.advance=pace/11.9f;
            r.tick(scene,{},in,ev);
            rig.advance(r,scene,t*tick);
            if(t<38)continue;
            if(!r.grounded&&off<0){
                off=t;
                speedLoss=std::max(speedLoss,pace-r.speed());
                if(r.v.y<-.25f||!r.leap.stepOff)bad++;
            }
            if(off<0)continue;
            if(land<0&&r.grounded){
                land=t;
                if(fabsf(r.p.y+height)>.01f||fabsf((land-off)*tick-sqrtf(2*height/24.8f))>.031f)bad++;
                support=ball(rig.now.legs[r.kickOff<0]);
            }
            if(land>=0){
                if(t>land+20)break;
                int lead=r.kickOff<0;
                if(!r.grounded||(!r.soles[lead].fixed&&t<land+3))bad++;
                if(t<land+4)slip=std::max(slip,len(ball(rig.now.legs[lead])-support));
            }
            if(!legsClear(rig))bad++;
            for(int i=0;i<2;i++){
                if(!naturalArm(rig.now,i))bad++;
                auto angle=[&](V a,V b){
                    turn=std::max(turn,acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad);
                };
                auto& a=rig.now.legs[i];auto& b=rig.last.legs[i];
                angle(a.joint-a.root,b.joint-b.root);
                angle(a.end-a.joint,b.end-b.joint);
            }
        }
        if(land<0)bad++;
        drops++;
    }
    printf("Step off %d drops, speed loss %.4f, turn %.1f, slip %.4f, %d invalid\n",drops,speedLoss,turn,slip,bad);
    return bad||speedLoss>.01f||turn>18.f||slip>.004f;
}

// Trigger ordinary jumps from different parts of the stride. A level
// floor, a long drop and a low gravity field have different flight times.
int jumpRecovery(){
    int invalid=0,samples=0;
    float guard=1,peak=0,toe=0,drive=1,gather=0,sink=0,tip=0,trunk=0,step=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    auto ball=[](const auto& l){return l.end-l.normal*Posture::sole+l.along*.148f;};
    // A standing start with a direction pressed immediately still
    // uses the travelling jump. Check its two-foot launch as well.
    enum Trial { Start, Stride, ReverseAir, Light, Drop, Brake };
    for(Trial mode:{Start,Stride,ReverseAir,Light,Drop,Brake})for(int phase:{0,5,12,20,39,47}){
        bool still=mode==Start;
        float height=mode==Drop?10.8f:0;
        Solid floor({0,-1,0},{145,2,145});
        Solid start({0,height-.175f,9.f},{14,.35f,18});
        Solid scene[]={floor,start};
        Scene course(scene,height>0?2:1);
        std::vector<Field> fields;
        if(mode==Light)fields.push_back({{0,-.1f,0},140.f,60.f,1});
        Runner r;PoseTrack rig;Events ev;
        r.p={0,height+.001f,7.66f};r.stride=phase*tau/48;
        r.v=still?V{}:-Z*11.9f;
        int land=0,off=0;float high=-1,minHip=1,low=1,heel=0,open=0;
        V knee[2]{},sole[2]{};
        for(int j=-60;j<282;j++){
            Input in;
            in.jump=j==0;in.jumpDown=j>=0&&j<11;
            in.advance=still?(j==0?.12f:0.f):1.f;
            if(mode==ReverseAir&&j>17)in.advance=-1.f;
            if(mode==Brake&&j>36)in.advance=0.f;
            r.tick(course,fields,in,ev);
            rig.advance(r,course,j*tick);
            if(j<0)continue;
            const auto& p=rig.now;
            const auto& t=r.takeoff;
            if(!j){
                if(!r.leap.active||still!=t.other.fixed)invalid++;
                off=int(t.lift/tick)-1;
            }
            if(!land&&r.grounded)land=j;
            if(land&&j>land+56)break;
            samples++;
            Posture mid=rig.sample(.5f);
            guard=std::min({guard,legRoom(p),legRoom(mid)});
            if(j<=off)minHip=std::min(minHip,p.pelvis.y);
            if(land)low=std::min(low,p.pelvis.y);
            trunk=std::max(trunk,angle(p.chest-p.pelvis,rig.last.chest-rig.last.pelvis));
            for(int i=0;i<2;i++){
                auto& l=p.legs[i];auto& a=p.arms[i];
                auto& m=rig.last.legs[i];auto& b=rig.last.arms[i];
                if(!naturalArm(p,i)||!naturalArm(mid,i))invalid++;
                if(j==0)sole[i]=ball(m);
                if(still&&j<=off)toe=std::max(toe,len(ball(l)-sole[i]));
                if(still&&j==off)drive=std::min(drive,a.end.y-a.root.y);
                if(land&&j==land)sole[i]=ball(l);
                if(land&&j<land+(still?34:5)&&(still||(r.soles[i].fixed&&r.soles[i].weight>.999f)))
                    step=std::max(step,len(ball(l)-sole[i]));
                float turn=std::max({angle(a.joint-a.root,b.joint-b.root),angle(a.end-a.joint,b.end-b.joint),
                    angle(l.joint-l.root,m.joint-m.root),angle(l.end-l.joint,m.end-m.joint)});
                peak=std::max(peak,turn);
                V speed=l.joint-l.root-(m.joint-m.root);
                if(j>0&&j<off+16)tip=std::max(tip,len(speed-knee[i]));
                knee[i]=speed;
                if(!land&&j>off+6){
                    high=std::max(high,a.end.y-a.root.y);
                    heel=std::max(heel,l.end.y-l.root.y+.9f);
                    open=std::max(open,fabsf(p.waist.y));
                }
            }
        }
        if(!land||off<0||(mode==Light&&land<145)||(mode==Drop&&land<130))invalid++;
        if(still){
            gather=std::max(gather,minHip);
            sink=std::max(sink,low);
            if(high<.146f||off<16||off>32||minHip<.646f||low<.59f)invalid++;
        }
        if(!still&&(heel<.288f||open<.057f))invalid++;
    }
    printf("Jump recovery %d, toe %.4f shift %.4f drive %.3f crouch %.3f %.3f knee %.3f bone %.2f spine %.2f guard %.4f %d invalid\n",
        samples,toe,step,drive,gather,sink,tip,peak,trunk,guard,invalid);
    return invalid||toe>.004f||step>.004f||drive<-.119f||gather>.822f||sink>.762f||
           tip>.097f||peak>19.f||trunk>7.f||guard<0;
}

// Catch interrupted hops where the physical capsule has already hit
// a beam but the animation still expects a full takeoff and flight.
// Sample both walls and oblique partitions. Changing mouse direction
// while both feet are loaded must not drag the soles or clip the wall.
int jumpClearance(){
    int cases=0,bad=0;
    float room=1,wrist=1,forearm=1,velocity=0,slip=0,eye=1;
    for(int turn=-180;turn<180;turn+=20)for(float gap:{.311f,.421f,.92f})for(int yaw:{0,1}){
        V out=X*sinf(turn*rad)-Z*cosf(turn*rad);
        Solid scene[]={Solid({0,-1,0},{32,2,32}),
            Solid(out*(gap+.1f)+Y*1.7f,{18,4,.2f},Basis{cross(out,Y),Y,-out},Kind::Wall)};
        Runner r;PoseTrack rig;Events ev;
        r.p=Y*.0007f;
        if(yaw)r.pitch=-1.55f;
        float peak=0;
        for(int j=-40;j<313;j++){
            Input in;in.jump=j==0;
            if(yaw&&j>=28&&j<50)in.lookX=.078f;
            bool supported=r.grounded;
            r.tick(scene,{},in,ev);
            rig.advance(r,scene,j*tick);
            if(j<0)continue;
            auto& p=rig.now;
            eye=std::min(eye,gap-dot(eyes(r,74,1).p,out));
            peak=std::max(peak,p.pelvis.y);
            for(int i=0;i<2;i++){
                auto& arm=p.arms[i];
                wrist=std::min(wrist,gap-dot(arm.end+arm.along*.18f,out));
                forearm=std::min({forearm,gap-dot(arm.end,out),gap-dot(arm.joint,out)});
                room=std::min(room,gap-dot(p.legs[i].joint,out));
                velocity=std::max(velocity,len(arm.end-rig.last.arms[i].end)/tick);
                if(supported&&r.grounded&&r.verticalJump.time<1.2f){
                    auto ball=[](const auto& l){return l.end-l.normal*Posture::sole+l.along*.148f;};
                    slip=std::max(slip,len(ball(p.legs[i])-ball(rig.last.legs[i])));
                }
                if(!naturalArm(p,i))bad++;
            }
        }
        if(!r.grounded||peak<1.43f||peak>1.55f)bad++;
        cases++;
    }
    printf("Jumps by walls %d, knee %.3f, glove %.3f, arm %.3f, eye %.3f, slip %.4f, speed %.2f, %d invalid\n",
           cases,room,wrist,forearm,eye,slip,velocity,bad);
    return bad||slip>.004f||eye<.04f||room<.077f||wrist<.016f||forearm<.036f||velocity>17.f;
}

int coveredJumps(){
    Solid floor({0,-1,0},{90,2,90});
    float eye=0,under=0,clearance=1;
    int jumps=0,bad=0;
    float headroom=1;
    for(float ceiling:{1.855f,1.94f,2.04f,2.17f,2.39f,2.58f,2.8f,2.91f,3.1f,3.5f})
    for(float speed:{0.f,5.7f,11.9f}){
        Solid room[]={floor,Solid({0,ceiling+.1f,0},{90,.2f,90})};
        Runner r;PoseTrack rig;Events ev;
        r.p=Y*.001f;r.v=-Z*speed;
        float before=0;
        bool air=false;
        for(int i=-56;i<(speed==0?260:128);i++){
            Input input;
            input.advance=speed/11.9f;
            input.jump=i==0;
            input.jumpDown=i>=0&&i<9;
            r.tick(room,{},input,ev);
            rig.advance(r,room,i*tick);
            float y=eyes(r,74,1).p.y;
            if(i>=0){
                air|=!r.grounded;
                if(y>ceiling||y<1.f||!legsClear(rig))return 1;
                eye=std::max(eye,fabsf(y-before)/tick);
                const auto& p=rig.now;
                clearance=std::min(clearance,ceiling-p.chest.y);
                if(speed==0){
                    if(p.pelvis.y>1.55f)bad++;
                    for(auto& a:p.arms){
                        float top=std::max(a.end.y,a.end.y+.196f*a.along.y);
                        headroom=std::min(headroom,ceiling-top);
                    }
                }
                for(auto& l:p.legs){
                    V foot=l.end-l.normal*Posture::sole;
                    under=std::max(under,-foot.y-std::min(.148f*l.along.y,-.068f*l.along.y));
                }
            }
            before=y;
        }
        if(!r.grounded||!air)return 1;
        jumps++;
    }
    printf("Covered jumps %d, eye %.1f, chest %.3f, glove %.3f, shoe depth %.4f, %d invalid\n",
           jumps,eye,clearance,headroom,under,bad);
    return eye>10.5f||under>.003f||clearance<.28f||headroom<.012f||bad;
}

// A rising step, a short running stride between benches and a
// longer jump with just enough room to put both shoes down.
int runningSteps(){
    int invalid=0,plants[2]{},steps=0,land=0,launch=0;
    float drift=0,gap=1,hand=0,belt=0,head=0,leg=0;
    for(float pace:{3.97f,4.67f,5.6f,6.7f,8.f,9.8f,11.9f})for(int phase=0;phase<8;phase++){
        Solid course[]={
            {{0,-.3f,0},{24,.6f,50}},
            {{0,.264f,-.79f},{.72f,.528f,1.58f}},
            {{0,.264f,-3.92f},{.72f,.528f,1.58f}},
            {{0,.264f,-7.68f},{.72f,.528f,.76f}}
        };
        Runner r;Events ev;PoseTrack rig;
        r.p={0,.0007f,5};r.v=-Z*pace;r.stride=phase*tau/8;
        float near=1,off=0;
        int n=0,m=0,gather=0;
        float speed=0,angular=0;
        for(int i=0;i<int(15.75f*120/pace);i++){
            Input keys{.advance=pace/11.9f};
            keys.jump=(r.p.z<-.51f&&n==0)||(r.p.z<-3.52f&&n==1);
            n+=keys.jump;
            r.tick(course,{},keys,ev);
            rig.advance(r,course,i*tick);
            const auto& s=r.step;
            if(s.active&&s.age<1.1f*tick)m++;
            if(r.reach.left>0)invalid++;
            if(s.active&&s.distance>=s.touch()&&s.distance<s.touch()+pace*tick){
                land++;
                if(s.gather.fixed)gather++;
            }
            if(!i)continue;
            if(!s.active&&s.tail<=0)continue;
            steps++;
            auto half=rig.sample(.5f);
            near=std::min({near,legRoom(rig.now),legRoom(half)});
            for(int j=0;j<2;j++){
                auto& a=rig.now.arms[j];auto& b=rig.last.arms[j];
                auto& l=rig.now.legs[j];auto& g=rig.last.legs[j];
                speed=std::max(speed,len((a.end-a.root)-(b.end-b.root))/tick);
                angular=std::max(angular,acosf(std::clamp(dot(norm(l.end-l.joint),norm(g.end-g.joint)),-1.f,1.f))/rad);
                if(!naturalArm(rig.now,j)||!naturalArm(half,j))invalid++;
                auto& sole=r.soles[j];
                if(!s.active||!sole.fixed||sole.weight<.999f)continue;
                plants[j]++;
                V dst=l.end-l.normal*Posture::sole-sole.at;
                off=std::max(off,std::min(len(dst),len(dst+(l.along-sole.along)*.148f)));
            }
            belt=std::max(belt,fabsf(dot(rig.now.waist,r.up)));
            head=std::max(head,rig.now.carriage.x);
        }
        // At full sprint the second edge warrants a full jump.
        if(m!=(pace>9?1:3)||(pace<5&&gather!=1))invalid++;
        launch+=m;
        drift=std::max(drift,off);
        gap=std::min(gap,near);hand=std::max(hand,speed);leg=std::max(leg,angular);
    }
    printf("Bench run %d, %d steps, %d contacts, plants %d/%d, slip %.1f mm, clearance %.1f mm, hand %.1f shin %.1f belt %.2f head %.2f, %d invalid\n",steps,launch,land,plants[0],plants[1],drift*1000,gap*1000,hand,leg,belt,head,invalid);
    return invalid||land!=launch||plants[0]<1100||plants[1]<1100||belt<.21f||head<.58f||
           drift>.006f||gap<0||hand>13.f||leg>19.f;
}

int runAcrossGaps(){
    int invalid=0,runs=0,carry[2]{};
    float slip=0,cut=0,fold=0;
    auto ball=[](const auto& l){return l.end-l.normal*Posture::sole+l.along*.148f;};
    for(float pace:{2.89f,4.265f,5.52f,8.88f})for(float gap:{.77f,1.28f,1.94f,2.446f,3.18f})
    for(float rise:{-.143f,0.f,.139f})for(int phase=0;phase<4;phase++){
        if(gap>pace*.597f+.238f)continue;
        Solid scene[]={{{0,-.175f,6},{20,.35f,12}},{{0,rise-.175f,-14-gap},{20,.35f,28}}};
        Runner r;PoseTrack rig;Events ev;
        r.v=-Z*pace;r.p={0,.0007f,pace*.469f};r.stride=phase*tau/4;
        r.runTime=ease(.46f,8.7f,pace);r.stepping=ease(.12f,2.3f,pace);
        int off=-1,land=-1;
        float peak=0;
        int press=int(1+(.469f-std::min(.22f,1.347f/pace))/tick);
        for(int j=1;j<172;j++){
            r.tick(scene,{},Input{.advance=pace/11.9f,.jump=j==press},ev);
            rig.advance(r,scene,j*tick);
            auto& s=r.step;
            if(j<press)continue;
            if(land<0&&(!s.active||s.gather.fixed||fabsf(r.speed()-pace)>.012f)){invalid++;break;}
            const auto& p=rig.now;
            int rear=s.side>0,lead=!rear;
            if(!legsClear(rig)||!naturalArm(p,0)||!naturalArm(p,1))invalid++;
            if(!r.grounded&&off<0)off=j;
            if(off>=0&&land<0){
                if(r.grounded){
                    land=j;
                    if(!r.soles[lead].fixed||r.soles[rear].fixed)invalid++;
                }
                auto& boot=p.legs[rear];
                V toe=ball(boot);
                if(toe.z>0)cut=std::max(cut,-toe.y);
                peak=std::max(peak,p.pelvis.y);
                // A clear runout calls for a single-arm drive. Keep
                // the heel back as the opposite knee comes through.
                if(s.through>.99f&&s.stroke()>=.67f&&s.stroke()<.69f){
                    carry[rear]++;
                    if(p.arms[rear].end.y<p.chest.y||p.arms[lead].end.y>p.chest.y-.12f||
                       p.legs[lead].joint.y<p.pelvis.y-.18f||boot.end.z<p.pelvis.z+.25f)invalid++;
                }
            }
            if(j==land&&s.through>.99f&&peak-rise*.5f<1.16f)invalid++;
            if(land>=0&&j==land+16)break;
            for(int i=0;i<2;i++){
                if(r.soles[i].fixed&&r.soles[i].weight>.99f)
                    slip=std::max(slip,len(ball(p.legs[i])-r.soles[i].at-r.soles[i].along*.148f));
                auto& a=p.legs[i];auto& b=rig.last.legs[i];
                fold=std::max(fold,acosf(std::clamp(dot(norm(a.end-a.joint),norm(b.end-b.joint)),-1.f,1.f))/rad);
            }
        }
        runs++;
        if(land<0)invalid++;
    }
    printf("Gap run %d, drive %d/%d, slip %.4f, toe %.4f, turn %.1f, %d invalid\n",
           runs,carry[0],carry[1],slip,cut,fold,invalid);
    return invalid||!carry[0]||!carry[1]||slip>.005f||cut>.006f||fold>17.f;
}

int stepInterruptions(){
    int invalid=0;
    Solid scene[]={{{0,-.5f,0},{24,1,48}},{{0,.255f,-3},{3,.51f,6}}};
    // Test cancellation in the wind-up as well as loss of the target
    // after takeoff and a second jump buffered just before contact.
    enum Act {Jump,Walk,Turn,Duck,Brake,Drift,Gravity,Block,Missing,Wind,Further,Buffer};
    for(int i=0;i<=Buffer;i++){
        Runner r;Events ev;
        std::vector<Field> fields;
        r.p={0,.0007f,4.3f};r.v=-Z*6.4f;
        Input keys{.advance=6.4f/11.9f};
        int j=0;
        auto& s=r.step;
        float start=i==Buffer?.92f:i==Further?1.13f:i==Block?.4f:i==Missing?.66f:-.32f;
        while((!s.active||s.stroke()<start)&&j++<148)r.tick(scene,{},keys,ev);
        if(!s.active){invalid++;continue;}
        V axis=Y;
        Solid stage[]={scene[0],scene[1],{{0,.5f,0},{1,2,.3f}}};
        int count=2;
        if(i==Jump||i==Further||i==Buffer)keys.jump=keys.jumpDown=true;
        if(i==Walk)keys.walk=true;
        if(i==Turn)keys.lookX=.31f;
        if(i==Duck)keys.duck=true;
        if(i==Brake)keys.advance=0;
        if(i==Drift||i==Wind)fields.push_back({r.p,3,15,(unsigned)(i==Drift)});
        if(i==Gravity)axis=norm(Y+X*.12f);
        if(i==Missing)count=1;
        if(i==Block){
            count=3;
            stage[2].c=r.p+Y*.95f-Z*(.15f+radius+.006f);
        }
        r.tick(Scene(stage,count),fields,keys,ev,tick,axis);
        keys.jump=false;
        if(i==Buffer)for(int k=0;k<18&&s.active;k++)r.tick(scene,fields,keys,ev,tick,axis);
        bool action=i==Jump||i==Further||i==Buffer;
        bool bad=s.active||(action&&(r.jumpAge!=0||r.grounded||r.v.y<8.f))||
             (i==Drift&&!r.floating)||(i==Duck&&!r.slide)||(i==Turn&&r.v.x<.03f)||
             (i==Missing&&r.grounded)||(i==Brake&&r.speed()>6.39f);
        if(bad)invalid++;
    }
    printf("Step interruptions %d invalid\n",invalid);
    return invalid!=0;
}

// The inside forearm must pass around the waist during a hard turn.
int runCorners(){
    Solid floor({0,-1,0},{240,2,250});
    Scene scene(&floor,1);
    int invalid=0;
    float low=1.f,coast=0;
    for(float side:{-1.f,0.f,1.f})for(int phase=0;phase<50;phase++){
        Runner r;Events e;PoseTrack rig;
        r.p={0,.001f,30};
        int begin=229+phase,release=begin+76;
        V stop{};float distance=0;
        for(int k=0;k<release+103;k++){
            Input in;
            in.advance=k<release;
            if(k>=begin&&k<begin+32)in.lookX=side*pi/64;
            if(k==release){stop=r.p;distance=r.coast();}
            r.tick(scene,{},in,e);
            rig.advance(r,scene,k*tick);
            if(!legsClear(rig))invalid++;
            if(k<begin-26)continue;
            auto& body=rig.now;
            V up=norm(body.chest-body.pelvis);
            for(auto& a:body.arms)for(int j=0;j<=9;j++){
                V p=j>6?a.end+a.along*((j-6)*.043f):lerp(a.joint,a.end,j/6.f);
                V d=p-body.pelvis;
                if(dot(d,up)<-.061f||dot(d,up)>.482f)continue;
                low=std::min(low,len(reject(d,up)));
            }
        }
        coast=std::max(coast,fabsf(distance-len(r.p-stop)));
        if(r.speed()>.02f||distance<2.1f||distance>3.1f||r.brakeLoad>.1f)invalid++;
    }
    printf("Running turns radius %.3f, braking error %.3f, %d invalid\n",low,coast,invalid);
    return invalid||low<.199f||coast>.091f;
}

// A turn under load can put the next step through the planted leg.
// Try each direction, both leads and a range of mouse speeds.
// Check the lower leg while pivoting out of a backward crouch.
// The endpoint on either side of this transition can be valid even
// when interpolating the two bend planes puts one knee inside the other.
int reverseCuts(){
    Solid floor({0,-1,0},{240,2,240});Scene lane(&floor,1);
    for(int side:{-1,1})for(bool strafe:{true,false})for(int phase:{0,4,12,18,22,31}){
        Runner r;PoseTrack track;Events ev;
        r.p={0,.001f,0};r.v=-Z*11.88f;
        for(int k=0;k<227;k++){
            int u=k-76-phase;
            Input in{.advance=1};
            if(u>=-58){
                in.advance=u>97?0:-1;
                in.sideways=strafe&&u<=97?side:0;
                if(u>=0&&u<12)in.lookX=side*rad*158.f/12;
                in.duck=u>=0&&u<65;
                in.jump=u==47;
            }
            r.tick(lane,{},in,ev);
            track.advance(r,lane,k*tick);
            if(!legsClear(track))return 1;
        }
    }
    return 0;
}

int changesOfDirection(){
    Solid floor({0,-1,0},{240,2,240});
    Scene lane(&floor,1);
    int tries=0;
    float clearance=1,peak=0,roll=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    for(int mode=0;mode<8;mode++)for(int phase=0;phase<50;phase+=2)
    for(int side:{-1,1})for(int duration:{7,16,33,64}){
        Runner r;PoseTrack track;Events ev;
        r.p={0,.001f,0};r.v=-Z*11.88f;
        tries++;
        int start=49+phase;
        for(int k=0;k<start+146;k++){
            int u=k-start;
            Input in{.advance=1};
            if(u>=0&&u<=114){
                float turn=side*pi/duration;
                if(mode<3&&u<duration)in.lookX=turn*(.5f+.25f*mode);
                if((mode==3||mode==4)&&u<duration+33){
                    in.advance=mode==4;
                    in.sideways=side;
                }
                if(mode==5){in.advance=-1;if(u<duration)in.lookX=turn*.48f;}
                if(mode==6){in.advance=0;in.sideways=side;if(u<duration)in.lookX=turn*.5f;}
                if(mode==7){
                    in.jump=u==0;in.jumpDown=u<24;
                    if(u>=39&&u<39+duration)in.lookX=turn*.5f;
                }
            }else if(u>114)in.advance=0;
            r.tick(lane,{},in,ev);
            track.advance(r,lane,k*tick);
            if(u<0)continue;
            clearance=std::min({clearance,legRoom(track.now),legRoom(track.sample(.5f))});
            if(fabsf(track.now.headTurn)>1.21f||angle(track.last.headFacing(),track.now.headFacing())>12.f)
                return 1;
            for(int j=0;j<2;j++){
                auto& a=track.now.legs[j];
                auto& b=track.last.legs[j];
                peak=std::max({peak,angle(a.joint-a.root,b.joint-b.root),angle(a.end-a.joint,b.end-b.joint)});
                roll=std::max(roll,angle(a.along,b.along));
            }
        }
    }
    printf("Direction changes %d, leg clearance %.4f, knee %.1f shoe %.1f deg/tick\n",
           tries,clearance,peak,roll);
    return clearance<0||peak>20.f||roll>23.f;
}

// A sustained run can cross a second hand plant on a different part
// of the stride. Include fast upward entries and both sides of a bank.
int wallHands(){
    int failed=0,checks=0,plants=0;
    float snap=0,drift=0,tilt=0,clearance=1;
    for(int side:{-1,1})for(float bank:{-.24f,0.f,.24f})for(float speed:{7.45f,9.9f,11.89f})
    for(float rise:{-1.55f,0.f,4.07f})for(float distance:{.33f,.414f}){
        Solid wall({side*(distance+.5f),1,0},{1,11,126},Basis{}.turn(Z,bank),Kind::Wall);
        Scene lane(&wall,1);
        Runner r;Events ev;PoseTrack track;
        r.p={0,.2f,4};r.v=-Z*speed+Y*rise;r.grounded=false;r.coyote=0;
        r.forward=r.torso=norm(-Z+X*(side*.25f));
        r.jumpAge=r.airTime=.13f;
        int hits=0;
        float opening=0,arc=0;
        for(int i=0;i<132;i++){
            r.tick(lane,{},Input{.advance=1},ev,tick,Y);
            track.advance(r,lane,tick*i);
            if(!legsClear(track))failed++;
            if(!r.wall)continue;
            if(!naturalArm(track.now,side>0)||!naturalArm(track.now,side<0))failed++;
            if(r.wallTime>.226f&&r.wallTime<.89f){
                auto& free=track.now.arms[side<0];
                auto& prior=track.last.arms[side<0];
                V span=free.end-free.root;
                opening=std::max(opening,dot(span,r.wallN));
                arc+=len(span-(prior.end-prior.root));
            }
            auto& arm=track.now.arms[side>0];
            auto& old=track.last.arms[side>0];
            auto& pad=r.palms[side>0];
            V forearm=norm(arm.end-arm.joint);
            float angle=acosf(std::clamp(dot(arm.along,forearm),-1.f,1.f))/rad;
            float step=acosf(std::clamp(dot(arm.along,old.along),-1.f,1.f))/rad;
            V tip=arm.end+arm.along*.197f;
            clearance=std::min(clearance,dot(tip-r.wallPoint,r.wallN));
            if(i>1)snap=std::max(snap,step);
            tilt=std::max(tilt,angle);
            if(!std::isfinite(angle+step+len(tip)))failed++;
            if(!pad.fixed||pad.weight<.999f)continue;
            V palm=arm.end-arm.normal*Posture::palm+arm.along*.061f;
            drift=std::max(drift,len(palm-pad.at));
            if(dot(arm.normal,pad.normal)<.992f)failed++;
            hits++;
        }
        // One balance sweep over several steps, without cycling the
        // outside elbow between the knee and the ear on each of them.
        if(hits<3||opening<.425f||arc>1.54f)failed++;
        plants+=hits;checks++;
    }
    if(snap>19.f||drift>.004f||tilt>81.f||clearance<.022f)failed++;
    printf("Wall hands %d entries, %d loaded, hand %.1f wrist %.1f drift %.4f tip %.3f, %d invalid\n",
           checks,plants,snap,tilt,drift,clearance,failed);
    return failed!=0;
}

int inclined(int side,float angle,Basis b){
    Solid face({side*1.f,1,0},{1,8,120},Basis{}.turn(Z,angle),Kind::Wall);
    std::vector<Solid> lane{face.placed({{},b})};
    Runner r;Events ev;Check c;
    r.p={0,.2f,4};r.v=-Z*11.f;r.grounded=false;r.coyote=0;
    r.rebase({{},b});
    for(int i=0;i<146;i++){
        r.tick(lane,{},Input{.advance=1},ev,tick,b.y);
        c.sample(r,lane);
        if(r.wall&&(dot(r.up,r.v)>.001f||dot(r.wallN,b.x)*side>-.93f))c.errors++;
    }
    if(c.wall<8||c.hands<3||c.low<10.38f||c.spread<.78f)c.errors++;
    return c.result("inclined");
}

int carrier(){
    // Use a long deck to keep walking through a rotation and an origin
    // change. Compare the player's planted contacts in deck coordinates.
    Runner r;Events ev;Check c;
    r.p={0,.00015f,2};r.carrier=210;
    V local[2]{};bool fixed[2]{};
    Frame3 frame;
    int locks=0;
    for(int i=0;i<406;i++){
        float t=(i+1)*tick;
        if(i==215){
            Frame3 change{{60.f,12.f,-40.f},Basis{}.turn(X,1.54f)};
            r.rebase(change);c.track.rebase(change);frame=change*frame;
        }
        Basis turn=Basis{}.turn(Y,t*.62f);
        Solid deck({t*3.f,-.3f,0},{100.f,.6f,100.f},turn,Kind::Carrier,210);
        deck.speed=X*3.f;deck.angular=Y*.62f;
        deck=deck.placed(frame);
        Scene scene(&deck,1);
        r.tick(scene,{},Input{.advance=1,.lookX=-.62f*tick},ev,tick,frame.b.y);
        c.sample(r,scene);
        for(int j=0;j<2;j++){
            const auto& pad=r.soles[j];
            V p=deck.b.local(pad.at-deck.c);
            if(pad.fixed&&fixed[j]){
                if(len(p-local[j])>.00024f||pad.carrier!=210)c.errors++;
                locks++;
            }
            local[j]=p;fixed[j]=pad.fixed;
        }
        if(!r.grounded||r.carrier!=210)c.errors++;
    }
    if(locks<76||c.feet<66||c.deckError>.018f)c.errors++;
    return c.result("turning deck");
}

// Run at the upright and spot an exit in the air. Changing the head
// angle must not hand the post to the other arm. Starting the same jump
// farther out or at a walk must still leave a loaded hand on the post.
int pivots(){
    int turns=0,samples=0,failed=0;
    float worst=0,drift=0;
    for(int side:{-1,1})for(float gap:{.522f,.619f,.713f,.811f})
    for(float angle:{0.f,.614f,1.054f,1.571f,2.21f})for(bool walk:{true,false})
    for(bool early:{false,true}){
        std::vector<Solid> street{{{0,-1,0},{40,2,80}},
            {{side*gap,2.68f,0},{.145f,5.36f,.145f},Basis{},Kind::Lamp,Overlook}};
        Runner r;Events ev;PoseTrack body;
        r.p={0,.004f,8.32f};r.v=-Z*(walk?7.3f:11.9f);
        int held=0;
        float yaw=0;
        bool took=false,left=false;
        V pivot{};
        for(int i=0;i<222;i++){
            bool active=r.grip.active;
            if(r.p.z<3.35f)yaw=std::min(angle,yaw+.084f);
            Input in{};
            in.lookX=side*yaw-atan2f(r.forward.x,-r.forward.z);
            in.jump=!took&&r.p.z<4.8f;
            took|=in.jump;
            in.jumpDown=took&&(!early||held<9);
            if(!took){in.advance=1;in.walk=walk;}
            r.tick(street,{},in,ev);
            body.advance(r,street,i*tick);
            if(!legsClear(body))failed++;
            if(!naturalArm(body.now,0)||!naturalArm(body.now,1))failed++;
            if(r.grip.active){
                if(held==0)pivot=r.grip.pivot;
                if(r.grip.hand!=side||r.grip.overhead||len(r.grip.pivot-pivot)>.001f)failed++;
                const auto& arm=body.now.arms[side>0];
                V q=arm.end+arm.along*.071f-arm.normal*r.grip.depth();
                drift=std::max(drift,len(q-pivot));
                float flex=acosf(std::clamp(dot(norm(arm.end-arm.joint),arm.along),-1.f,1.f));
                worst=std::max(worst,flex/rad);
                held++;samples++;
            }else if(active){
                float exit=atan2f(side*r.v.x,-r.v.z);
                float goal=angle>0?angle:.5f*pi;
                float minimum=walk?4.5f:goal<.8f?7.1f:8.4f;
                if(!early&&(fabsf(exit-goal)>.224f||r.speed()<minimum||r.speed()>(walk?7.3f:11.9f)))failed++;
                if(early&&(held!=9||exit>1.01f))failed++;
                // Continue through release. Switching back to the jump
                // pose on the last loaded tick used to whip the elbow
                // round and swap the leading knee in midair.
                left=true;
                for(int k=0;k<24;k++){
                    auto& a=body.now.arms[side>0];
                    auto& b=body.last.arms[side>0];
                    if(dot(norm(a.joint-a.root),norm(b.joint-b.root))<cosf(21.f*rad)||
                       dot(norm(a.end-a.joint),norm(b.end-b.joint))<cosf(21.f*rad)||
                       !naturalArm(body.now,side>0))failed++;
                    r.tick(street,{},Input{},ev);
                    body.advance(r,street,(i+k+1)*tick);
                    if(!legsClear(body))failed++;
                }
                break;
            }
        }
        if(!left)failed++;
        turns++;
    }
    printf("Post turns %d, %d grip samples, %.4f m drift, %.1f degree wrist, %d missed exits\n",
           turns,samples,drift,worst,failed);
    return failed||drift>.006f||worst>77.f;
}

// Run down the stair rail, spot a second exit over the left shoulder
// and kick out to the gallery. The hand must follow the same rail the
// seat rides. A jump off the last post would overshoot the balcony.
int banister(){
    Game g;RailRun run;Check c;
    g.restart(homeSeed,run.start());
    int starts=0,supports=0,mounted=0;
    float speed=0,exit=0,gap=0;
    auto& r=g.r;
    for(int t=0;t<558;++t){
        bool riding=r.seat.active;
        g.step(run.input(g));
        for(auto e:g.events.sounds)if(e.type==Cue::Stamp)supports++;
        g.events.sounds.clear();
        c.sample(r,g.city.near);
        const auto& s=r.seat;
        if(!riding&&s.active){starts++;speed=s.pace;}
        if(riding&&!s.active){
            if(r.v.y<6.f||r.v.z> -7.f||s.pace<speed+3.f)c.errors++;
            exit=r.speed();
        }
        if(!s.active||!r.slide||r.slideTime<.075f)continue;
        const auto& pose=c.track.now;
        const auto& a=pose.arms[0];
        V contact=a.end+a.along*.062f-a.normal*.043f;
        V top=s.top+s.axis*s.line;
        gap=std::max(gap,len(contact-top+s.axis*.354f));
        float height=dot(pose.pelvis-top,s.normal);
        if(height<.12f||height>.14f||!r.grounded||r.seated<.98f)c.errors++;
        mounted++;
    }
    printf("Seat %d entries, %d samples, %d posts, %.4f m palm gap, %.2f m/s exit\n",
           starts,mounted,supports,gap,exit);
    if(starts!=1||mounted<168||supports<4||gap>.008f||exit<12.f||
       !r.grounded||r.speed()<9.f||fabsf(r.p.y-3.18f)>.09f)c.errors++;
    return c.result("Market rail");
}

// Reject a return run, a low crosspiece, a blocked arc and a reach too
// far sideways. Mounting is always deliberate, including a drop from above.
int entrances(){
    int errors=0,tries=0;
    for(float roll:{0.f,1.43f,-1.91f,pi})for(float angle:{.183f,.467f,.561f}){
        Basis city=Basis{}.turn(Z,roll).turn(Y,.376f);
        Basis pitch=city*Basis{}.turn(X,angle);
        V start=city.y*.93f;
        for(int n=0;n<10;n++){
            std::vector<Solid> scene{{start+pitch.z*7.f-pitch.y*.054f,
                {.104f,.108f,14.f},pitch,Kind::Rail,n==2?Under:n==3?Pylon:0u}};
            if(n==4)scene.emplace_back(city.y*2.116f,V{3,.178f,3},city);
            // A continuous guard returns along the landing at Tideglass.
            // The runner must lift clear of it before taking the corner.
            if(n==6)scene.emplace_back(start-city.z*3.f-city.y*.054f,
                V{.104f,.108f,6.f},city,Kind::Rail);
            Runner r;Events ev;
            r.p=city.z*-1.93f+city.x*(n==5?.92f:.431f);
            r.up=city.y;r.v=city.z*(n==1?-10.f:10.f);r.forward=city.z;
            if(n==7||n==9){
                r.p=start+pitch.z*4.f+city.y*.166f;
                r.grounded=false;r.v-=city.y*(n==7?7.1f:.43f);
            }
            Input in{};in.duck=n!=0;
            bool entry=r.rideRail(scene,in,ev,tick);
            if(entry!=(n>=6&&n<=8))errors++;
            if(entry){
                for(int j=0;j<71;++j)r.rideRail(scene,in,ev,tick);
                if(!r.grounded||!r.slide||!r.seat.active)errors++;
                if(n==8)for(int j=0;j<275&&r.seat.active;++j)r.rideRail(scene,in,ev,tick);
                else{in.duck=false;r.rideRail(scene,in,ev,tick);}
                if(r.seat.active||r.grounded||dot(r.v,city.z)<6.f||dot(r.v,city.y)>0)errors++;
            }
            tries++;
        }
    }
    printf("Rail entries %d, %d failures\n",tries,errors);
    return errors>0;
}

// The sliding capsule goes beneath the line. At a run, the visible hand
// must lead the shoulder, the pegs stay put and the hem swings after us.
int laundry(){
    int faults=0,brushes=0,raised=0,clearance=0;
    Game g;WashRun trip;
    g.restart(homeSeed,trip.start(homeSeed));
    Linen cloth{};float closest=1.e6f;
    for(auto s:g.city.linen){
        float d=len2(s.pin.p-V{8.322f,8.684f,-7.511f});
        if(d<closest){closest=d;cloth=s;}
    }
    if(closest>.05f)return 1;
    float worst=0,after=0,ended=0,lens=100;
    for(int rate:{30,60,120}){
        g.restart(homeSeed,trip.start(homeSeed));g.haulTime=0;
        Drape sheet;PoseTrack pose;
        int hits=0;
        for(int i=0;i<354;i++){
            auto& r=g.r;
            g.step(trip.input(g));
            pose.advance(r,g.city.near,g.clock);
            if(!legsClear(pose))faults++;
            for(auto e:g.events.sounds)hits+=e.type==Cue::Brush;
            g.events.sounds.clear();
            if(r.brush>.81f&&r.sweep==-1.f&&pose.now.arms[0].end.y>r.p.y+1.23f)raised++;
            if(i%(120/rate))continue;
            const auto& p=pose.now;
            Drape::Body body{r.p+r.up*(r.h-.168f),p.pelvis-r.up*.269f,p.arms[0].end,p.arms[1].end};
            sheet.advance(cloth,body.local(cloth.pin),g.haulTime);
            for(int k=0;k<sheet.points;k++){
                float motion=len(sheet.now[k]-sheet.crease[k]);
                if(!std::isfinite(motion)||(k<sheet.stride&&motion>.0001f))faults++;
                if(i>128&&i<160)after=std::max(after,motion);
                if(i>312)ended=std::max(ended,motion);
                lens=std::min(lens,len(body.head-cloth.pin.point(sheet.now[k])));
                worst=std::max(worst,motion);
            }
        }
        if(hits!=1)faults++;
        brushes+=hits;
    }
    g.restart(homeSeed,trip.start(homeSeed));
    for(int i=0;i<134;i++){
        Input in=trip.input(g);in.duck=true;
        g.step(in);
        for(auto e:g.events.sounds)if(e.type==Cue::Brush)faults++;
        if(g.r.brush>.1f)faults++;
        g.events.sounds.clear();
        clearance+=g.r.p.z< -7.68f;
    }
    printf("Drying line %d contacts, %d raised, displacement %.3f then %.3f, rest %.3f clearance %.3f, %d errors\n",
        brushes,raised,worst,after,ended,lens,faults);
    return faults||raised<24||worst<.53f||after<.178f||ended>.191f||lens<.188f||!clearance;
}

int corner(){
    Game g;CornerRun run;Check c;
    g.restart(homeSeed,run.start());
    int reach=0,catchTicks=0;
    float angle=0;
    for(int i=0;i<385;i++){
        auto& r=g.r;
        bool was=r.grip.active;
        g.step(run.input(g));g.events.sounds.clear();
        c.sample(r,g.city.near);
        if(!run.caught&&r.readyGrip>.19f)reach++;
        if(r.grip.active&&!r.grip.overhead)catchTicks++;
        if(was&&!r.grip.active)angle=atan2f(r.v.x,-r.v.z)/rad;
    }
    if(reach<12||catchTicks<22||angle<82.f||angle>105.f||!g.r.grounded||
       g.r.p.x<5.5f||fabsf(g.r.p.z-CornerRun::lamp.z) >1.6f)c.errors++;
    return c.result("Salt Cut");
}

// The same pair of shoes has to touch the pitched frame, a moving tray,
// the switchback, the other wall and finally a second tray on its way up.
int printRun(){
    Game g;g.restart(homeSeed);SilkRun route;
    g.haulTime=SilkRun::begin;
    g.depart(10);
    Check c;auto& r=g.r;
    FlightPace pace;
    float minPace=100;
    int pitched=0,ridingDown=0,ridingUp=0,cloth=0;
    float slip=0,top=0,hoist=0,awning=0;
    u32 down=0,up=0;
    for(int i=0;i<3280+SilkRun::approach;i++){
        auto prev=g.city.origin;
        g.step(route.input(g));g.events.sounds.clear();
        if(g.city.origin!=prev)c.track.rebase(Fold::frame(g.city.origin,prev));
        c.sample(r,g.city.near);
        if(r.wall&&dot(r.wallN,Y)>.23f){
            if(r.wallTread!=Tread::Canvas)c.errors++;
            pitched++;
        }
        top=std::max(top,r.p.y);
        hoist=std::max(hoist,g.garden.sheave);
        awning=std::max(awning,g.garden.tenter);
        if(r.tread==Tread::Canvas&&r.grounded){
            cloth++;
            if(r.slide)slip=std::max(slip,r.speed());
        }
        if(r.carrier&&r.supportVelocity.y< -4.f){down=r.carrier;ridingDown++;}
        if(r.carrier&&r.supportVelocity.y>4.f){up=r.carrier;ridingUp++;}
        int frame=i-SilkRun::approach;
        if(frame>389&&frame<1346+SilkRun::climb){
            minPace=std::min(minPace,r.speed());
            if(!pace.holds(r,frame*tick,11.45f))c.errors++;
        }
        if(g.resetFlash>0)c.errors++;
    }
    printf("two rolls %d down, %d up, %d sideways, stair approach min %.2f, deck %.2f, path %.2f\n",
        ridingDown,ridingUp,pitched,minPace,top,r.path);
    if(!down||!up||down==up||ridingDown<47||ridingUp<440||pitched<66||
       minPace<5.2f||minPace>6.8f||top<70.f||r.path<275||!r.grounded||c.treads<12||
       fabsf(r.p.y-Loom::crown)>.021f||g.city.origin!=CZ+CZ||slip<16.f||
       cloth<192||hoist<.94f||awning<.87f)c.errors++;
    printf("table %.2f, %d cloth samples, sound %.3f & %.3f, y %.3f\n",slip,cloth,hoist,awning,r.p.y);
    return c.result("silk");
}

// Approach off centre and in a turned gravity frame. A hand projected
// onto an infinite plane would miss these posts by a full palm width.
int pillars(){
    int contacts=0,grips=0,errors=0;
    for(float width:{.10f,.23f,.395f})for(float offset:{-.033f,.021f})for(int mode=0;mode<4;mode++){
        float h=mode==2?1.95f:mode==3?3.47f:9.f;
        Frame3 frame{{7.f,14.f,31.f},Basis{}.turn(Y,.481f).turn(X,-1.71f)};
        Solid s=mode==1?Solid::cylinder({offset,0,-width*.5f},{offset,h,-width*.5f},width*.5f,Kind::Support):
            Solid({offset,h*.5f,-.625f},{width,h,1.25f},{},Kind::Wall);
        Solid ground({0,-.25f,0},{40,.5f,40});
        Solid scene[]={ground.placed(frame),s.placed(frame)};
        Runner r;Events events;PoseTrack track;
        r.p=V{0,.003f,5};r.v=-Z*10.8f;
        r.rebase(frame);
        int touches[2]{};
        bool brushed=false;
        for(int k=0;k<132;k++){
            r.tick(scene,{},Input{.advance=1,.jump=mode>=2&&k==32,.jumpDown=mode>=2&&k>=32},
                   events,tick,frame.b.y);
            track.advance(r,scene,k*tick);
            if(!legsClear(track))errors++;
            for(int j=0;j<2;j++){
                auto& pad=r.palms[j];auto& arm=track.now.arms[j];
                if(!naturalArm(track.now,j))errors++;
                if(!pad.fixed)continue;
                V p=frame.b.local(pad.at-frame.point(zero));
                brushed=true;
                bool ledge=pad.surface==Support::Ledge&&r.reach.high&&
                    r.reach.phase()>.25f&&r.reach.phase()<.45f;
                bool face=pad.surface==Support::Climb&&pad.weight>.99f;
                if(!face&&!ledge)continue;
                if(fabsf(p.x-offset)>width*.5f+.001f||p.y>h+.001f)errors++;
                if(ledge&&fabsf(p.y-h)>.001f)errors++;
                V heel=arm.end+arm.along*.061f-arm.normal*Posture::palm;
                V forearm=norm(arm.end-arm.joint);
                if(len(heel-pad.at)>.019f||fabsf(dot(forearm,cross(arm.along,arm.normal)))>sinf(34.f*rad)||
                   fabsf(arm.pronation(j?1.f:-1.f))>110.f*rad)errors++;
                touches[j]++;
                contacts+=face;grips+=ledge;
            }
        }
        if(mode<2){
            V end=frame.b.local(r.p-frame.point(zero));
            // A glancing blow on a thin, round column can carry us past it.
            if(!brushed||(end.z>0.f&&(touches[0]<55||touches[1]<55)))errors++;
        }else if(touches[0]+touches[1]<5)errors++;
    }
    printf("Pillars %d braces, %d catches, %d missed contacts\n",contacts,grips,errors);
    return errors!=0;
}

// Time everything from the first grounded tick. A late press has one
// shoe out in front and cannot start in the same pose as a prepared drop.
int landingRolls(){
    int rolls=0,left=0,jumps=0,bad=0;
    float slip=0,glove=0,heel=0,bend=0,twist=0,delta=0,tilt=0;
    auto toe=[](const auto& l){return l.end-l.normal*Posture::sole+l.along*.193f;};
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    auto plane=[](const auto& a){return cross(a.joint-a.root,a.end-a.joint);};
    enum Trial { Run,Turn,Hold,Jump,Late,Tap };
    for(float pace:{1.532f,4.81f,7.8f,11.9f})for(float h:{.889f,4.324f})
    for(float phase:{.2f,1.86f,3.735f,5.12f})for(auto trial:{Run,Turn,Hold,Jump,Late,Tap}){
        Solid scene[]={Solid({0,-1,-16},{42,2,52}),Solid({0,h/2,5},{12,h,10})};
        Runner r;PoseTrack rig;Events ev;
        r.p={0,h+.0005f,pace*.425f};r.v=-Z*pace;r.stride=phase;r.pitch=-.219f;
        r.runTime=ease(.46f,8.7f,pace);r.stepping=ease(.12f,2.3f,pace);
        rig.advance(r,scene,0);
        int begin=-1,finish=-1,plant=0,brush=0;
        bool caught=false,step=false,inverted=false,pressed=false,leapt=false;
        V start[2],palm{},digits{},pad{};
        Lens before=eyes(r,71,.84f,true);
        for(int j=0;j<381;j++){
            Input in;
            in.advance=pace/11.9f;
            in.duck=(r.airTime>.04f||r.roll>0)&&(trial==Hold||begin<0);
            if(trial==Late)in.duck=r.airTime>.121f&&r.p.y<.19f;
            if(trial==Tap)in.duck=r.airTime>.041f&&r.p.y>.18f&&r.p.y<1.5f;
            if(trial==Turn&&begin>=0){
                in.sideways=1;in.lookX=.019f;
            }
            if(trial==Jump&&r.roll>0&&r.rollAge()>.314f&&!pressed)in.jump=pressed=true;
            ev.sounds.clear();
            r.tick(scene,{},in,ev);
            rig.advance(r,scene,(j+1)*tick);
            Lens prev=before;
            before=eyes(r,71,.84f,true);
            if(r.roll>0&&begin<0){
                begin=j;rolls++;left+=r.kickOff<0;
                for(int i=0;i<2;i++)start[i]=toe(rig.now.legs[i]);
            }
            if(begin<0)continue;
            if(r.roll<=0){
                if(finish<0)finish=j;
                if(!r.grounded&&!leapt){leapt=true;jumps++;}
                if(j>finish+14)break;
            }else if(finish>=0||!r.grounded)bad++;
            const auto& pose=rig.now;
            if(!legsClear(rig)||r.slide)bad++;
            for(int i=0;i<2;i++){
                const auto& a=pose.arms[i];const auto& old=rig.last.arms[i];
                if(!naturalArm(pose,i))bad++;
                bend=std::max(bend,angle(plane(a),plane(old)));
                twist=std::max(twist,angle(a.along,a.end-a.joint));
                auto& l=pose.legs[i];auto& prevLeg=rig.last.legs[i];
                delta=std::max(delta,len((l.joint-l.root)-(prevLeg.joint-prevLeg.root)));
            }
            if(finish>=0)continue;
            for(auto& e:ev.sounds){plant+=e.type==Cue::Plant;brush+=e.type==Cue::Brush;}
            int i=r.kickOff>0;
            float t=r.rollAge();
            if(t<=.216f){
                for(int k=0;k<2;k++)if(k!=i||r.landingRoll.entry>.999f)
                    slip=std::max(slip,len(reject(toe(pose.legs[k])-start[k],Y)));
            }
            if(t>.256f&&t<.301f){
                const auto& arm=pose.arms[1-i];
                V mark=arm.end,tip=mark+arm.along*.164f;
                if(!caught){palm=mark;digits=tip;caught=true;}
                glove=std::max({glove,len(mark-palm),len(tip-digits),fabsf(mark.y-Posture::palm)});
            }
            if(t>.813f&&t<1.139f){
                V mark=toe(pose.legs[i]);
                if(!step){pad=mark;step=true;}
                heel=std::max({heel,len(mark-pad),fabsf(mark.y)});
            }
            Lens steady=eyes(r,71,.84f,false),quiet=eyes(r,71,0,true);
            if(before.up.y<-.86f)inverted=true;
            tilt=std::max(tilt,angle(before.dir,prev.dir));
            if(!std::isfinite(before.p.y+steady.p.y)||std::min(before.p.y,steady.p.y)<.12f||
               steady.up.y<.67f||dot(quiet.dir,r.facing())<.999f)bad++;
        }
        if(!caught||!step||!inverted||finish<0||plant!=1||brush!=1||leapt!=(trial==Jump))bad++;
    }
    printf("Rolls %d, left %d, jumps %d, toe %.3f palm %.3f heel %.3f, elbow %.1f wrist %.1f knee %.3f camera %.1f, errors %d\n",
           rolls,left,jumps,slip,glove,heel,bend,twist,delta,tilt,bad);
    return bad||rolls!=192||left<60||left>132||jumps!=32||slip>.016f||glove>.014f||heel>.016f||
           bend>23.f||twist>68.f||delta>.148f||tilt>18.f;
}


// A roll needs a continuous landing under both shoulders and room
// above the capsule for the legs as they turn over the runner.
int rollClearance(){
    int bad=0;
    for(float pace:{1.56f,4.8f,11.9f})for(float yaw:{0.f,.683f}){
        Basis b=Basis{}.turn(Y,yaw);
        Runner r;
        r.p=Y*.0002f;
        r.landingRoll.pace=pace;
        r.landingRoll.rate=Runner::Roll::tempo(pace);
        r.landingRoll.exit=std::clamp(r.landingRoll.load()*.811f,-.273f,2.512f);
        V f=-b.z;
        Solid runway(-Y,{12,2,16},b);
        Solid edge(-Y+f*.45f,{12,2,2.7f},b);
        Solid curb(f*1.47f+Y*.108f,{3,.216f,.13f},b);
        Solid bar(f*1.92f+Y*1.327f,{3,.146f,.19f},b);
        Solid high(f*1.92f+Y*2.483f,{3,.146f,.19f},b);
        Solid low[]={runway,curb},rail[]={runway,bar},open[]={runway,high};
        if(r.rollBlocked(open,f)||!r.rollBlocked(rail,f)||!r.rollBlocked(low,f)
           ||!r.rollBlocked(Scene(&edge,1),f))bad++;
        r.stairGrade=.421f;
        if(!r.rollBlocked(open,f))bad++;
        r.stairGrade=0;r.carrier=2;
        if(!r.rollBlocked(open,f))bad++;
    }
    printf("Roll clearance %d errors\n",bad);
    return bad!=0;
}

// Sample both an oblique crossing and a straight one on each bank.
// Start on different strides and continue through the first running step.
int slideBanks(){
    int cases=0,invalid=0,left=0,right=0;
    float flex=0,lateral=0,glove=0,knee=0,heel=1,eyeStep=0;
    for(float slope:{0.f,.274f,-.236f,.466f})for(float turn:{0.f,.67f})for(int phase=0;phase<40;phase++){
        auto b=Basis{}.turn(X,-slope);
        Solid floor(-b.y,{40,2,100},b);
        Scene scene(&floor,1);
        Runner r;Events e;PoseTrack track;
        r.p=Y*.003f;r.forward=rotate(-Z,Y,turn);
        r.v=norm(reject(r.forward,b.y))*11.9f;
        int last[2]={-100,-100},scrapes=0;
        bool push=false;
        V eyeV{},loadedSpine{},hand{};
        for(int j=-31-phase;j<=162;j++){
            V before=r.p,eye=eyes(r,74,1).p;
            r.tick(scene,{},Input{.advance=1,.duck=j>=0&&j<94},e);
            for(auto sound:e.sounds)if(sound.type==Cue::Skid){
                if(j<55||j>63||sound.pan*r.slideLead>=0)invalid++;
                scrapes++;
            }
            e.sounds.clear();
            track.advance(r,scene,j*tick);
            if(!legsClear(track))invalid++;
            for(int i=0;i<2;i++)if(r.soles[i].fixed)last[i]=j;
            V lens=eyes(r,74,1).p;
            V dv=lens-eye-eyeV;
            eyeV=lens-eye;
            if(j<0)continue;
            const auto& pose=track.now;
            if(len(lens-pose.chest)>.35f||!naturalArm(pose,0)||!naturalArm(pose,1))invalid++;
            eyeStep=std::max(eyeStep,len(dv)/tick);
            if(j==19&&last[r.slideLead<0]<-11)invalid++;
            for(int i=0;i<2;i++){
                const auto& leg=pose.legs[i];
                V d=leg.joint-track.last.legs[i].joint-(r.p-before);
                knee=std::max(knee,len(d));
                if(j>=94&&r.soles[i].fixed&&!push){
                    if(i==(r.slideLead>0)||dot(pose.pelvis,b.y)>.53f)invalid++;
                    push=true;
                }
                if(j<65||j>=94)continue;
                bool lead=i==(r.slideLead>0);
                V sole=leg.end-leg.normal*Posture::sole;
                float contact=dot(sole,b.y)+std::min(-(lead?.054f:.068f)*dot(leg.along,b.y),.187f*dot(leg.along,b.y))
                              -(lead?.047f:.043f)*fabsf(dot(cross(leg.along,leg.normal),b.y));
                V shin=norm(leg.joint-leg.end);
                V plane=norm(reject(leg.joint-leg.root,shin));
                V pointing=norm(reject(leg.along,shin));
                // The long leg rides the rim of the heel while
                // the other knee folds. Turn the knee with the toe.
                if(dot(plane,pointing)<cosf(32*rad))invalid++;
                if(lead&&contact>.017f)invalid++;
                heel=std::min(heel,contact);
                if(contact>.143f||dot(shin,leg.normal)<.843f)invalid++;
                if(i==(r.slideLead>0)&&len(leg.end-leg.root)<.848f)invalid++;
            }
            if(j>=65&&j<94){
                const auto& arm=pose.arms[r.slideLead<0];
                V forearm=norm(arm.end-arm.joint);
                V humerus=norm(arm.joint-arm.root);
                V spine=norm(pose.chest-pose.pelvis);
                V back=norm(cross(pose.shoulders,spine));
                V line=norm(arm.end-arm.root);
                V pole=norm(reject(humerus,line));
                V rest=Posture::Limb::carry(back,-spine,line);
                if(dot(pole,rest)<.75f||dot(humerus,forearm)<cosf(48.f*rad)||
                   dot(norm(cross(humerus,forearm)),arm.bearing)<.983f)invalid++;
                flex=std::max(flex,acosf(std::clamp(dot(forearm,arm.along),-1.f,1.f))/rad);
                lateral=std::max(lateral,fabsf(dot(forearm,cross(arm.along,arm.normal))));
                V pad=arm.end+arm.along*.061f-arm.normal*Posture::palm;
                if(dot(pad+arm.along*.134f,b.y)<-.005f)invalid++;
                glove=std::max(glove,fabsf(dot(pad,b.y)));
                if(!r.slide||!r.grounded||fabsf(dot(pose.pelvis,b.y)-.12f)>.015f)invalid++;
                V balance=pose.arms[r.slideLead>0].end-pose.chest;
                if(j==69){loadedSpine=pose.chest-pose.pelvis;hand=balance;}
                if(j==93&&(len(pose.chest-pose.pelvis-loadedSpine)<.031f||len(balance-hand)<.041f))invalid++;
            }
        }
        if(!push||r.skid>.001f||!r.grounded||scrapes!=1)invalid++;
        if(r.slideLead<0)left++;else right++;
        cases++;
    }
    printf("Slide %d starts (%d left, %d right), glove %.3f heel %.3f knee %.3f wrist %.1f eye %.2f, %d invalid\n",
           cases,left,right,glove,heel,knee,flex,eyeStep,invalid);
    return invalid||!left||!right||glove>.013f||heel<.001f||knee>.18f||flex>43.f||lateral>.4f||eyeStep>1.87f;
}

int slideInterruptions(){
    int errors=0,starts=0,leaps=0;
    for(int hold:{2,6,15,21,34,48,76,114})for(int kind=0;kind<4;kind++)for(int phase=0;phase<45;phase+=3){
        Solid floor(-Y,{70,2,124});
        Scene scene(&floor,1);
        Runner r;Events e;PoseTrack track;
        r.p=Y*.003f;r.v=-Z*11.9f;
        float bank=0,lowest=2;
        int jumps=0;
        // Only a complete stop has the balancing step and the
        // second step back to idle. Check responsiveness at the
        // same deadline as a running exit.
        int end=hold+(kind==3?302:222);
        for(int j=-37-phase;j<end;j++){
            Input in{.advance=1,.duck=j>=0&&j<hold};
            if(kind==1)in.jump=j==hold;
            if(kind==2)in.duck|=j>=hold+3&&j<hold+38;
            if(kind==3&&j>=hold)in.advance=0;
            r.tick(scene,{},in,e);track.advance(r,scene,j*tick);
            if(!legsClear(track))errors++;
            for(auto s:e.sounds)if(s.type==Cue::Jump)jumps++;
            e.sounds.clear();
            if(j<0)continue;
            if(!j){bank=r.slideLead;starts++;}
            if(r.skid>.09f&&r.slideLead!=bank)errors++;
            const auto& pose=track.now;
            lowest=std::min(lowest,pose.pelvis.y);
            if(!std::isfinite(pose.chest.y)||len(eyes(r,74,1).p-pose.chest)>.38f)errors++;
            if(j==hold+37&&kind==1&&r.grounded)errors++;
            if(j==hold+221&&kind==3&&(!r.grounded||r.slide||r.speed()>.03f||r.skid>.119f))errors++;
        }
        if(r.slide||r.skid>0||jumps!=(kind==1)||!r.grounded)errors++;
        if(kind!=1&&lowest>.149f)errors++;
        leaps+=jumps;
    }
    printf("Slide releases %d, %d buffered jumps, %d invalid\n",starts,leaps,errors);
    return errors!=0;
}

// Release on different feet and look back, push off or steer during
// the rise. The unloaded foot must pass behind the supporting shin.
int slideTakeoffs(){
    Solid ground(-Y,{80,2,120});
    Scene scene(&ground,1);
    int early=0,late=0,left=0,errors=0;
    float drift=0,back=0,swing=0,peak=0;
    for(float pace:{6.45f,8.23f,11.9f})for(int phase=0;phase<8;phase++)
    for(int hold:{7,22,25,29,32,35,37,38,41,46,55,62,67,81}){
        Runner r;Events events;PoseTrack track;
        r.p=Y*.003f;r.v=-Z*pace;r.stride=phase*.775f;
        int leave=-1,stances=0;
        bool front=false;
        V prior{};
        for(int j=-54;j<hold+79;j++){
            r.tick(scene,{},Input{.advance=pace/11.9f,.jump=j==hold,.duck=j>=0&&j<hold},events);
            track.advance(r,scene,j*tick);
            events.sounds.clear();
            if(j<0)continue;
            if(!legsClear(track))errors++;
            if(!r.grounded&&leave<0)leave=j;
            int i=r.slideLead>0;
            const auto& p=track.now;
            const auto& a=p.arms[i];
            const auto& old=track.last.arms[i];
            V upper=norm(a.joint-a.root),spine=norm(p.chest-p.pelvis);
            V forward=norm(cross(spine,p.shoulders));
            if(!naturalArm(p,i))errors++;
            // The high elbow can come round to the side of the
            // shoulder. It cannot pass behind the spine at that height.
            if(dot(upper,spine)>-.078f)back=std::max(back,-dot(upper,forward));
            V limb=a.end-a.root;
            swing=std::max(swing,len(limb-(old.end-old.root))/tick);
            float step=acosf(std::clamp(dot(upper,norm(old.joint-old.root)),-1.f,1.f))/rad;
            peak=std::max(peak,step);
            if(!r.catchFront()||!r.grounded)continue;
            front=true;
            const auto& leg=p.legs[i];
            const auto& foot=r.soles[i];
            if(!foot.fixed)continue;
            V ball=leg.end+leg.along*.148f-leg.normal*Posture::sole;
            if(ball.y<-.004f||ball.y>.012f)errors++;
            if(stances>0)drift=std::max(drift,len(ball-prior));
            prior=ball;stances++;
        }
        if(leave<hold||leave>hold+37)errors++;
        if(front){
            if(stances<2)errors++;
            left+=r.slideLead<0;early++;
        }else late++;
    }
    printf("Slide takeoffs %d front (%d left), %d folded, toe %.4f back %.2f swing %.1f arm %.1f, %d invalid\n",
           early,left,late,drift,back,swing,peak,errors);
    return errors||!early||!left||left==early||!late||drift>.012f||back>.72f||swing>11.f||peak>12.f;
}

int slideRedirects(){
    Solid ground(-Y,{86,2,140});
    Scene scene(&ground,1);
    int cases=0,fail=0;
    float camera=0,limb=0,shake=0,clearance=1,fold=0,top=0,room=1;
    float gap=0,swing=0;
    auto bottom=[](const auto& shoe){
        float edge=.053f*fabsf(cross(shoe.along,shoe.normal).y);
        float pitch=shoe.along.y;
        return shoe.end.y-Posture::sole*shoe.normal.y-edge+std::min(-.068f*pitch,.184f*pitch);
    };
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    for(float pace:{6.43f,8.22f,11.9f})for(int phase=0;phase<4;phase++)
    for(int at:{3,11,23,44})for(int turn:{0,1,-1,2}){
        Runner r;
        PoseTrack track;
        Events ev;
        int start=-1,launch=-1,touches=0;
        r.p=Y*.003f;r.v=-Z*pace;r.stride=phase*1.642f;
        V previous{},velocity{};
        for(int j=-56;j<420;j++){
            Input in;
            if(start<0&&j>82&&r.slideHeel.fixed&&r.skid<.478f&&r.speed()<.04f)start=j;
            in.jump=j==start&&start>0;
            in.advance=j<56?pace/11.9f:0.f;
            in.duck=j>=0&&j<82;
            if(start>0&&j>=start+at){
                if(turn==2)in.advance=-1;
                else if(turn==0)in.advance=1;
                else in.sideways=float(turn);
            }
            r.tick(scene,{},in,ev);
            track.advance(r,scene,j*tick);
            ev.sounds.clear();
            V eye=eyes(r,74,1).p;
            V change=eye-previous;previous=eye;
            const auto& p=track.now;
            if(start>=0){
                auto mid=track.sample(.5f);
                if(!r.grounded&&launch<0){
                    launch=j;
                    V dir=turn==0?-Z:turn==2?Z:X*float(turn);
                    if(dot(r.v,dir)<1.55f)fail++;
                }
                if(launch>0&&r.grounded)touches++;
                if(touches>25)break;
                // One shoe must still carry the hips throughout the
                // transfer, including halfway between physics frames.
                if((j-start)*tick<Runner::StandingJump::transfer){
                    gap=std::max({gap,std::min(bottom(p.legs[0]),bottom(p.legs[1])),
                                      std::min(bottom(mid.legs[0]),bottom(mid.legs[1]))});
                    int free=r.slideLead<0;
                    swing=std::max(swing,len(p.legs[free].end-track.last.legs[free].end)/tick);
                }
                camera=std::max(camera,len(change));
                shake=std::max(shake,len(change-velocity));
                top=std::max(top,p.pelvis.y);
                clearance=std::min({clearance,legRoom(p),legRoom(mid)});
                room=std::min(room,eye.y-p.chest.y);
                for(int i=0;i<2;i++){
                    const auto& a=p.arms[i];const auto& b=track.last.arms[i];
                    if(!naturalArm(p,i)||!naturalArm(mid,i))fail++;
                    fold=std::max(fold,angle(a.joint-a.root,a.end-a.joint));
                    limb=std::max({limb,angle(a.joint-a.root,b.joint-b.root),angle(a.end-a.joint,b.end-b.joint)});
                }
            }
            velocity=change;
        }
        if(start<0||fabsf((launch-start)*tick-Runner::StandingJump::fromHip)>tick||!touches)fail++;
        cases++;
    }
    printf("Slide redirection %d, eye %.3f shake %.3f above collar %.3f arms %.1f fold %.1f hip %.3f gap %.3f shoe %.3f swing %.2f, %d invalid\n",
           cases,camera,shake,room,limb,fold,top,clearance,gap,swing,fail);
    return fail||gap>.012f||swing>6.2f||camera>.063f||shake>.039f||room<.055f||limb>14.f||fold>134.f||top>1.63f||clearance<0;
}

int slideStops(){
    Solid ground(-Y,{96,2,120});
    Scene scene(&ground,1);
    enum Exit { Settle, Look, Jump, Run, Turn };
    int cases=0,left=0,errors=0,planted=0,leaps=0;
    float drift=0,shake=0,lift=0,turn=0,hand=0,jolt=0;
    for(float pace:{6.1f,6.67f,7.9f,8.2f,9.7f,11.9f})for(int phase=0;phase<12;phase++)
    for(Exit exit:{Settle,Look,Jump,Run,Turn}){
        Runner r;
        Events events;
        PoseTrack track;
        r.p=Y*.003f;
        r.v=-Z*pace;
        r.stride=phase*.521f;
        int push=0,stance=0;
        float high=0,pass=0,top=0;
        V glove{},knee{};
        int resume=exit==Jump?145+phase*3:96+phase*7;
        for(int j=-56;j<=370;j++){
            Input in;
            in.advance=j<56?pace/11.9f:0.f;
            in.duck=j>=0&&j<82;
            if(j>=resume){
                if(exit==Look&&j<resume+22)in.lookX=(phase%2?1:-1)*.129f;
                if(exit==Run)in.advance=1;
                if(exit==Turn)in.sideways=-1;
                in.jump=exit==Jump&&j==resume;
            }
            r.tick(scene,{},in,events);
            track.advance(r,scene,j*tick);
            for(auto cue:events.sounds)if(cue.type==Cue::Jump)push++;
            events.sounds.clear();
            if(j<0)continue;
            if(!legsClear(track))errors++;
            const auto& p=track.now;
            high=std::max(high,p.pelvis.y);
            int lead=r.slideLead>0;
            const auto& a=p.legs[lead];
            const auto& b=p.legs[1-lead];
            const auto& arm=p.arms[1-lead];
            V step=b.joint-track.last.legs[1-lead].joint;
            V reach=arm.end-track.last.arms[1-lead].end;
            float t=1-r.skid;
            if(j>82&&exit<=Look&&t<.93f){
                if(!r.slideHeel.fixed)errors++;
                if(t>.08f&&t<.734f){
                    shake=std::max(shake,len(step-knee));
                    hand=std::max(hand,len(reach-glove));
                    jolt=std::max(jolt,len(step-r.v*tick));
                }
                if(t>.24f&&t<.736f){
                    V edge=cross(a.along,a.normal)*r.slideLead;
                    V heel=a.end-a.along*.054f-a.normal*Posture::sole-edge*.047f;
                    V anchor=r.slideHeel.at-cross(r.slideHeel.along,Y)*(.047f*r.slideLead);
                    drift=std::max(drift,len(reject(heel-anchor,Y)));
                    if(heel.y<-.001f||heel.y>.012f)errors++;
                    stance++;
                }
                if(t>.48f&&t<.64f){
                    pass=std::max(pass,dot(b.end-b.joint,Z));
                    top=std::max(top,b.end.y);
                }
            }
            if(exit==Jump&&j>=resume)lift=std::max(lift,len(step));
            if((exit==Turn||exit==Run)&&j>=resume&&j<resume+38)turn=std::max(turn,len(step));
            knee=step;glove=reach;
        }
        if(r.skid>0||r.slide||r.slideHold>0||!r.grounded||push!=(exit==Jump))errors++;
        if(exit<=Look){
            if(stance<52||top<.361f||pass<.201f||r.speed()>.01f)errors++;
            planted+=stance;
            left+=r.slideLead<0;
        }
        if(exit==Jump&&(high<1.374f||high>1.657f))errors++;
        if((exit==Turn||exit==Run)&&r.speed()<8.6f)errors++;
        leaps+=push;
        cases++;
    }
    printf("Slide stops %d incl %d left, planted %d, %d jumps, drift %.4f shake %.3f hand %.3f knee %.3f air %.3f turn %.3f, %d invalid\n",
        cases,left,planted,leaps,drift,shake,hand,jolt,lift,turn,errors);
    return errors||!left||left>=cases*2/5||drift>.006f||shake>.04f||hand>.046f||jolt>.08f||lift>.13f||turn>.16f;
}

int stopClearance(){
    int errors=0,cases=0;
    for(float side:{-1.f,1.f}){
        for(float speed:{3.f,6.2f,9.f,11.9f}){
            Runner r;
            r.p=Y*.003f;
            r.skid=1;r.torso=-Z;
            r.slideLead=side;
            V travel=-Z*speed;
            auto room=[&](std::initializer_list<Solid> parts,bool safe){
                Runner q=r;
                q.stopSlide(Scene(parts.begin(),parts.size()),travel,speed);
                if(q.slideHeel.fixed!=safe||(q.slideHold>0)!=safe)errors++;
                cases++;
            };
            Solid floor(-Y,{12,2,48});
            room({floor},true);
            room({Solid(-Y,{.56f,2,16})},false);
            room({Solid({side*.1f,-1,0},{.95f,2,16})},false);
            room({Solid({0,-1,1.48f},{8,2,4})},false);
            room({floor,Solid({0,.68f,-1},{1.5f,1.36f,.098f})},false);
            room({floor,Solid({0,1.411f,-.867f},{1.7f,.336f,.267f})},false);
        }
    }
    printf("Slide clearance %d checks, %d invalid\n",cases,errors);
    return errors!=0;
}

int slideGates(){
    int cases=0,errors=0,leaps=0;
    float gap=2;
    for(float lip:{1.09f,1.284f,1.482f})for(float width:{.6f,1.9f,5.8f})
    for(float lead:{2.63f,3.62f,4.2f})for(float pace:{7.3f,11.9f})for(bool leap:{false,true}){
        Solid level[]={Solid(-Y,{18,2,90}),Solid({0,lip+.31f,-width*.5f},{2.7f,.62f,width})};
        Scene scene(level,2);
        Runner r;Events ev;PoseTrack track;
        r.p={0,.003f,lead+3.5f};r.v=-Z*pace;
        int age=-1,jumps=0,leave=-1;
        bool pressed=false,inside=false;
        float slow=pace;
        for(int j=0;j<330;j++){
            if(r.p.z<=lead)age++;
            bool launch=leap&&r.p.z<=.092f&&!pressed;
            pressed|=launch;
            V before=eyes(r,74,1).p;
            r.tick(scene,{},Input{.advance=1,.jump=launch,.duck=age>=0&&age<3,.walk=pace<8},ev);
            track.advance(r,scene,j*tick);
            if(!legsClear(track))errors++;
            for(auto sound:ev.sounds)if(sound.type==Cue::Jump)jumps++;
            ev.sounds.clear();
            if(age<0)continue;
            V eye=eyes(r,74,1).p;
            if(-r.p.z<width){
                if(!r.grounded||r.reach.left>0||fabsf(eye.y-before.y)>7.f*tick)errors++;
                slow=std::min(slow,r.speed());
            }else if(leave<0)leave=j;
            if(eye.z<0&&eye.z>-width){
                gap=std::min(gap,lip-eye.y);
                if(eye.y+.074f>lip||track.now.chest.y+.16f>lip)errors++;
                inside=true;
            }
            if(leave>=0&&j==leave+33&&leap&&pace>10&&r.grounded)errors++;
        }
        if(!inside||leave<0||r.skid>0||!r.grounded||r.h<1.797f||slow<2.7f)errors++;
        if(jumps>int(leap)||(leap&&pace>10&&jumps!=1))errors++;
        leaps+=jumps;cases++;
    }
    printf("Low gates %d, headroom %.3f, %d takeoffs, %d invalid\n",cases,gap,leaps,errors);
    return errors!=0;
}

// A late jump reaches a high counter with the takeoff still in
// progress. A held jump on a lower lip puts a hand and foot on it
// together. Check the path in between, including the trailing boot.
int oneHandVaults(){
    // Forward and diagonal approaches to a divider. Keep input active
    // throughout, including the first possible rebound and a U-turn.
    struct Route{float speed,dist,h,w,angle;};
    Route routes[]={
        {2.655f,1.614f,.810f,.166f,.193f},{3.68f,1.32f,1.129f,.435f,.427f},
        {2.17f,1.247f,.670f,.272f,.217f},{4.2f,.905f,.85f,.18f,.292f},
        {1.74f,.845f,.792f,.18f,.405f},{3.82f,1.559f,.943f,.086f,0}
    };
    int crosses=0,touches=0,bad=0,rebound=0;
    float hip=0,finger=0,gap=1,knee=0,shoe=0,slip=0,tilt=0,reach=0,hand=0,back=1,drift=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    enum Exit{Forward,Halt,Return,Glance,Jump,Accelerate};
    for(auto [speed,dist,h,w,yaw]:routes)for(float side:{1.f,-1.f})
    for(Exit change:{Forward,Halt,Return,Glance,Jump,Accelerate})for(float phase:{.809f,3.85f}){
        Solid scene[]={{{0,-1,0},{38,2,76}},{{0,h*.5f,w*.5f},{24,h,w}}};
        Runner r;PoseTrack rig;Events ev;
        r.forward=r.gait=r.torso={-side*sinf(yaw),0,-cosf(yaw)};
        r.p=V{0,.0003f,w}-r.forward*(dist+79*speed*tick);
        r.v=r.forward*speed;r.stride=phase;r.pitch=-.201f;
        int landed=-1,plants=0;
        for(int j=-79;j<185;j++){
            Input in;in.advance=speed/11.9f;
            in.jump=j==0;in.jumpDown=j>=0&&j<6;
            if(change==Halt&&j>46)in.advance=0;
            if(change==Return&&j>65)in.advance=-1.f;
            if(change==Accelerate&&j>42)in.advance=1;
            if(change==Glance&&j>21&&j<67)in.lookX=side*(pi/45.f);
            if(change==Jump&&landed>=0&&j==landed+1)in.jump=in.jumpDown=true;
            r.tick(scene,{},in,ev);rig.advance(r,scene,j*tick);
            if(j<0)continue;
            auto& path=r.reach;
            if(!j){
                crosses++;
                if(path.crossing<=0){bad++;break;}
            }
            const auto& p=rig.now;
            int lead=path.lead>0;
            auto& a=p.arms[lead];
            if(landed<0&&path.left<=0){
                landed=j;touches++;
                auto& l=p.legs[lead];
                V ball=l.end-l.normal*Posture::sole+l.along*.148f;
                V mark=path.stepOn+path.hand+path.dir*.148f;
                if(!r.grounded||r.p.z>-.42f||!r.soles[lead].fixed)bad++;
                slip=std::max(slip,len(ball-mark));
            }
            if(change==Jump&&landed>=0&&j==landed+2&&!r.grounded)rebound++;
            if(path.left>0){
                back=std::min(back,rig.last.pelvis.z-p.pelvis.z);
                if(path.vaultTime()>.043f&&path.handTime()<.381f){
                    plants++;
                    V pad=r.palms[lead].at;
                    V glove=a.end+a.along*.147f-a.normal*.033f;
                    drift=std::max(drift,len(reject(glove-pad,Y)));
                    if(!r.palms[lead].fixed)bad++;
                }
            }
            gap=std::min({gap,legRoom(p),legRoom(rig.sample(.5f))});
            hip=std::max(hip,len(p.pelvis-rig.last.pelvis));
            tilt=std::max(tilt,angle(p.shoulders,rig.last.shoulders));
            for(int i=0;i<2;i++){
                if(!naturalArm(p,i))bad++;
                auto& l=p.legs[i];auto& old=rig.last.legs[i];
                auto& arm=p.arms[i];auto& before=rig.last.arms[i];
                knee=std::max(knee,angle(l.joint-l.root,old.joint-old.root));
                shoe=std::max(shoe,angle(l.along,old.along));
                finger=std::max(finger,angle(arm.along,before.along));
                hand=std::max(hand,len((arm.end-p.pelvis)-(before.end-rig.last.pelvis)));
                V socket=p.chest+p.shoulders*(i?.193f:-.193f);
                reach=std::max(reach,len(arm.root-socket));
            }
            if(landed>=0&&j-landed>=70)break;
        }
        if(landed<0||plants<17)bad++;
    }
    printf("Low crossings %d/%d, rebounds %d, faults %d, gap %.4f, hip %.3f, backward %.4f, ribs %.2f, fingers %.2f knee %.2f shoe %.2f, hand %.3f, reach %.3f, toe %.4f press %.3f\n",
           touches,crosses,rebound,bad,gap,hip,back,tilt,finger,knee,shoe,hand,reach,slip,drift);
    return bad||touches!=crosses||rebound*6!=crosses||gap<0||hip>.101f||
        back<-.001f||tilt>12.f||finger>23.f||knee>23.f||shoe>25.f||hand>.142f||
        reach>.132f||slip>.004f||drift>.059f;
}

int speedVaults(){
    struct Run {float pace,distance,h,w,drop;};
    constexpr Run runs[]={
        {4.92f,2.121f,.95f,.564f,0},{4.54f,1.91f,1.04f,.68f,0},
        {11.9f,2.115f,.896f,1.075f,0},{9.94f,2.11f,.89f,1.12f,0},
        {8.84f,2.02f,1.076f,.126f,.52f},{11.9f,2.5475f,.9275f,.105f,1.12f},
        {11.9f,2.281f,.78f,.08f,1.93f}
    };
    int errors=0,count=0,landed=0,sides=0;
    float hinge=1,slip=0,drift=0,eye=0,flat=0,heel=0,arm=0,gap=1,ankle=0;
    for(auto [speed,distance,h,w,drop]:runs)for(float angle:{-.18f,0.f,.18f})for(int k=0;k<8;k++){
        bool rail=drop>0;
        float thick=rail?.115f:h;
        Solid scene[]={{{0,-1,8},{34,2,16}},{{0,-1-drop,-16},{34,2,32}},
            {{0,h-.5f*thick,0},{18,thick,w},Basis{},rail?Kind::Rail:Kind::Concrete}};
        Runner r;PoseTrack rig;Events ev;
        r.forward=r.torso=r.gait=V{sinf(angle),0,-cosf(angle)};
        r.v=r.forward*speed;r.stride=(k+.23f)*tau/8.f;r.pitch=-.22f;
        r.p=Y*.0002f-r.forward*(distance+.5f*w/cosf(angle)+54*speed*tick);
        int touch=-1,plants=0;
        V lens{},ball{};
        for(int j=-54;j<195;++j){
            Input in;in.advance=speed/11.9f;
            in.jump=j==0;in.jumpDown=j>=0&&j<7;
            r.tick(scene,{},in,ev);rig.advance(r,scene,j*tick);
            V before=lens;lens=eyes(r,74.f,1.f).p;
            if(j<0)continue;
            auto& path=r.reach;
            if(!j){
                count++;
                if(!path.fast()){errors++;break;}
                sides|=path.lead>0?1:2;
            }
            int hand=path.lead>0;
            auto& p=rig.now;
            auto& palm=p.arms[hand];auto& pad=r.palms[hand];
            float t=path.vaultTime();
            if(path.left>0&&t>.013f&&t<.087f){
                plants++;
                V pressure=palm.end+palm.along*.061f-palm.normal*Posture::palm;
                drift=std::max(drift,len(pressure-pad.at));
                if(!pad.fixed)errors++;
            }
            eye=std::max(eye,len(lens-before));
            if(!rail)flat=std::max(flat,fabsf(lens.y-before.y));
            gap=std::min({gap,legRoom(p),legRoom(rig.sample(.5f))});
            if(r.grounded&&touch<0){
                touch=j;
                landed++;
                if(!r.soles[hand].fixed||r.p.z>-.42f||fabsf(r.p.y+drop)>.02f)errors++;
            }
            const auto& leg=p.legs[hand];
            if(touch>=0&&r.soles[hand].fixed&&j-touch<11){
                V toe=leg.end-leg.normal*Posture::sole+leg.along*.148f;
                if(j==touch)ball=toe;
                if(rail)slip=std::max(slip,len(ball-toe));
            }
            if(rail&&t>.397f&&(touch<0||j-touch<12)){
                // A knee can pass through the leg axis without changing
                // bone length. The patella must face along the stride.
                V span=norm(leg.end-leg.root);
                V pole=norm(reject(leg.joint-leg.root,span));
                hinge=std::min(hinge,dot(pole,norm(reject(path.dir,span))));
            }
            for(int i=0;i<2;i++){
                if(!naturalArm(p,i))errors++;
                auto& a=p.arms[i];auto& l=p.legs[i];
                auto& old=rig.last.legs[i];
                heel=std::max(heel,len(l.along-old.along));
                arm=std::max(arm,len(a.along-rig.last.arms[i].along));
                ankle=std::max(ankle,len((l.end-l.root)-(old.end-old.root)));
            }
            if(touch>=0&&j>=touch+28)break;
        }
        if(touch<0||plants<3)errors++;
    }
    printf("Speed vaults %d/%d, errors %d, sides %d, knee %.3f gap %.4f slip %.4f pressure %.4f eye %.4f foot %.3f wrist %.3f ankle %.3f\n",
        landed,count,errors,sides,hinge,gap,slip,drift,eye,heel,arm,ankle);
    return errors||landed!=count||sides!=3||hinge<.7f||gap<0||slip>.015f||drift>.019f||
        flat>.058f||eye>.159f||heel>.416f||arm>.377f||ankle>.158f;
}

// Releasing as the knee folds used to reset the entire reach. Exercise
// both sides of that decision and the instant the foot pushes off.
int heldVaults(){
    int starts=0,leaps=0,steps=0,missed=0;
    float lens=0,turn=0,clearance=1,heel=0,wrist=0,ankle=0;
    for(float h:{.771f,.9275f,1.108f})for(float angle:{-.117f,.086f})
    for(int gait=0;gait<4;gait++)for(int hold:{1,9,11,12,15,25,33,56}){
        Solid strip[]={{{0,-1,8},{16,2,16}},{{0,-2.12f,-16},{20,2,32}},
                       {{0,h-.0575f,0},{13,.115f,.105f},Basis{},Kind::Rail}};
        Runner r;PoseTrack rig;Events ev;
        r.forward=r.torso=r.gait=V{sinf(angle),0,-cosf(angle)};
        r.v=r.forward*11.9f;r.stride=(gait+.31f)*tau/4.f;
        r.p=Y*.0002f-r.forward*(2.604f+54*11.9f*tick);
        V eye{},before{},toe{};int hit=0;
        for(int j=-54;j<80;j++){
            Input in;in.advance=1;in.jump=j==0;in.jumpDown=j>=0&&j<hold;
            r.tick(strip,{},in,ev);
            rig.advance(r,strip,j*tick);
            V now=eyes(r,74.f,1.f).p;
            auto& path=r.reach;
            if(j==0){
                if(!path.fast()||!path.spring){missed++;break;}
                starts++;
            }
            if(j>=0){
                lens=std::max(lens,len(now-eye));
                turn=std::max(turn,len((now-eye)-(eye-before)));
                auto& p=rig.now;
                clearance=std::min({clearance,legRoom(p),legRoom(rig.sample(.5f))});
                for(int i=0;i<2;i++){
                    auto& a=p.arms[i];auto& b=rig.last.arms[i];
                    auto& l=p.legs[i];auto& last=rig.last.legs[i];
                    if(!naturalArm(p,i))missed++;
                    wrist=std::max(wrist,len(a.along-b.along));
                    ankle=std::max(ankle,len((l.end-l.root)-(last.end-last.root)));
                }
                if(path.left>0&&path.gather>=.99f){
                    auto& l=p.legs[path.lead<0];
                    V ball=l.end-l.normal*Posture::sole+l.along*.148f;
                    if(len(ball-path.hand-path.stepOn)<.017f){
                        if(!hit)toe=ball;
                        heel=std::max(heel,len(ball-toe));
                        hit++;
                    }
                }
            }
            before=eye;eye=now;
        }
        if((hold==56)!=r.reach.pushed())missed++;
        if(hold>=15){
            if(hit<2)missed++;
            if(r.reach.pushed())leaps++;else steps++;
        }
    }
    printf("Vault holds %d step %d leap %d missed %d eye %.4f turn %.4f legs %.4f toe %.4f wrist %.4f ankle %.4f\n",
        starts,steps,leaps,missed,lens,turn,clearance,heel,wrist,ankle);
    return missed||steps<48||leaps<20||lens>.186f||turn>.067f||clearance<0||heel>.023f||wrist>.422f||ankle>.174f;
}

int vaultEntries(){
    int vaulted=0,pushed=0,late=0,missed=0,invalid=0;
    float clearance=1,lift=0,turn=0,glove=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    struct Edge { float height,depth;Kind kind=Kind::Counter; };
    const Edge edges[]={{1.073f,.115f,Kind::Rail},{.74f,.365f},{1.13f,.872f},{1.229f,2.6f},{1.448f,.293f}};
    for(auto [h,d,kind]:edges)for(int road:{-2,0,2})for(int tap:{0,1,2})
    for(int start:{0,9,15,30})for(int side:{-1,1}){
        float thick=kind==Kind::Rail?.126f:h;
        Solid scene[]={{{0,-1,0},{76,2,146}},{{0,h-.5f*thick,-.5f*d},{48,thick,d},Basis{},kind}};
        Runner r;PoseTrack track;Events ev;
        r.forward=norm(V{road*.302f,0,-1});
        r.p={0,.001f,(4.01f+.094f*start)*-r.forward.z};
        r.v=r.forward*11.94f;
        bool pressed=false,sprang=false;
        int entry=-1;
        for(int k=0;k<224;k++){
            Input in{.sideways=side*.134f,.advance=1};
            if(tap&&!pressed&&r.p.z<(tap==2?2.238f:2.686f)*-r.forward.z)pressed=in.jump=true;
            in.jumpDown=tap==2&&pressed;
            if(entry>=0&&k-entry>18&&k-entry<45)in.lookX=side*.036f;
            r.tick(scene,{},in,ev);
            track.advance(r,scene,k*tick);
            if(entry<0){
                if(r.reach.left<=0){
                    if(r.p.z<-.6f||k>170)break;
                    continue;
                }
                entry=k;vaulted++;late+=r.reach.takeoffDrop>.08f;
            }
            if(k-entry>156)break;
            auto& p=track.now;
            clearance=std::min({clearance,legRoom(p),legRoom(track.sample(.5f))});
            if(k-entry<14)lift=std::max(lift,p.pelvis.y-track.last.pelvis.y);
            if(r.spring>0&&!sprang){
                pushed++;sprang=true;
                auto& rim=r.reach;
                if(fabsf((rim.hand+rim.stepOn).y-h)>.01f||
                   fabsf(dot(rim.stepOn,rim.edge))<.245f)missed++;
            }
            for(int i=0;i<2;i++){
                auto& a=p.legs[i];auto& b=track.last.legs[i];
                if(!naturalArm(p,i))invalid++;
                turn=std::max({turn,angle(a.joint-a.root,b.joint-b.root),angle(a.end-a.joint,b.end-b.joint)});
                glove=std::max(glove,angle(p.arms[i].along,track.last.arms[i].along));
            }
        }
    }
    printf("Vaults %d, late %d, pushed %d, missed %d, invalid %d, leg gap %.4f, lift %.4f, hinge %.1f wrist %.1f\n",
           vaulted,late,pushed,missed,invalid,clearance,lift,turn,glove);
    return vaulted<250||late<20||pushed<70||missed||invalid||clearance<0||lift>.136f||turn>29.f||glove>25.f;
}

int counters(){
    int passed=0,total=0;
    float low=100,peak=0;
    for(Cell id:{Cell{5,0,1},Cell{0,0,-4},Cell{},Siphon::aqueduct}){
        auto city=City::build(id,homeSeed);
        for(auto& bay:city.shortcuts)if(bay.passage==Shortcut::Counter)for(int side:{-1,1})for(int mode:{0,1,2,3}){
            auto f=bay.floor;
            V dir=f.b.z*float(side),center=f.p+Y*bay.lip;
            V from=f.p-dir*(id==Siphon::aqueduct?13.f:8.32f)+Y*.012f;
            Game g;g.restart(homeSeed,{id,from,dir});
            auto& r=g.r;
            Check c;
            bool asked=false;
            int plant=0,seen=0,visible=0;
            float top=0,clear=100;
            for(int k=0;k<550;k++){
                float gap=dot(f.p-r.p,dir);
                if(gap< -4.7f)break;
                Input in;
                in.advance=1;in.walk=mode==2;
                if((mode==1||mode==3)&&!asked&&gap<2.146f)asked=in.jump=in.jumpDown=true;
                if(mode==3&&asked)in.jumpDown=true;
                g.step(in);
                c.sample(r,g.city.near);
                auto& b=c.track.now;
                // Holding jump under the canopy must still clear the stall
                // without pushing the runner up through the roof.
                if(r.spring>0)c.errors++;
                top=std::max(top,b.pelvis.y-center.y);
                for(auto& foot:b.legs)for(float u:{-.073f,.083f,.227f})for(float v:{-.052f,.052f}){
                    V p=foot.end+foot.along*u+cross(foot.along,foot.normal)*v-foot.normal*Posture::sole;
                    V q=f.b.local(p-center);
                    float d=std::max({q.y,fabsf(q.x)-bay.width*.5f,fabsf(q.z)-bay.depth*.5f});
                    clear=std::min(clear,d);
                }
                if(r.reach.left<=0||r.reach.high)continue;
                int i=r.reach.lead>0;
                auto& hand=b.arms[i];
                V palm=hand.end-hand.normal*Posture::palm+hand.along*.061f;
                bool fixed=r.palms[i].fixed&&len(palm-r.palms[i].at)<.03f;
                plant+=fixed;
                auto lens=eyes(r,74.f,1.f);
                V v=palm-lens.p;
                float h=dot(v,lens.dir)*tanf(.5f*rad*lens.fov);
                if(h>.05f&&fabsf(dot(v,lens.up))<.98f*h&&fabsf(dot(v,lens.right()))<1.67f*h){
                    visible+=fixed;
                    seen+=hand.open>.75f;
                }
            }
            low=std::min(low,clear);peak=std::max(peak,top);
            total++;
            bool ok=clear>.009f&&top<.695f&&plant>=6&&seen>=6&&visible>=1&&c.errors==0&&c.holdError<.018f;
            passed+=ok;
            if(!ok)printf("counter %d, gap %.3f rise %.3f hold %.3f errors %d contact %d seen %d in view %d\n",
                          total,clear,top,c.holdError,c.errors,plant,seen,visible);
        }
    }
    printf("Counters %d/%d, least shoe clearance %.3f, highest hip %.3f\n",passed,total,low,peak);
    return total<32||passed!=total;
}

// Vary the jump phase as well as the angle. A good pose on either
// side of a catch can hide a hinge flipping in a single tick.
int transfers(){
    int caught=0,errors=0,pushes=0,steps=0;
    float toeSlip=0,landingSlip=0,unsupported=0,handSpeed=0,entryTurn=0;
    float turn=0,glove=0,gap=0,head=0;
    auto angle=[](V a,V b){return acosf(std::clamp(dot(norm(a),norm(b)),-1.f,1.f))/rad;};
    for(float height:{1.61f,2.2f,2.82f,3.2f,3.44f,4.1f,4.8f}){
        Solid scene[]={{{0,-1,0},{30,2,60}},{{0,height*.5f,-6},{24,height,12},Basis{},Kind::Wall}};
        for(int jump=23;jump<=59;jump+=2)for(int bank:{-3,-1,0,1,3}){
            Runner r;Events ev;PoseTrack track;
            r.p={0,.001f,7.5f};r.forward=norm(V{.094f*bank,0,-1});r.v=r.forward*11.9f;
            auto prior=eyes(r,74,1);
            int exit=-1;
            bool climbing=false;
            // A tall wall adds a loaded step. Sample the full release
            // and the following twenty ticks at the highest sill too.
            for(int j=0;j<304;j++){
                r.tick(scene,{},Input{.advance=1,.jump=j==jump,.jumpDown=j>=jump},ev);
                track.advance(r,scene,j*tick);
                if(!legsClear(track))errors++;
                auto lens=eyes(r,74,1);
                if(!climbing&&r.reach.high&&r.reach.left>0){caught++;climbing=true;}
                if(r.scramble.active){
                    // A tall wall can catch the free knee before the
                    // hands reach the edge.
                    for(int i=0;i<2;i++){
                        auto& leg=track.now.legs[i];
                        auto& old=track.last.legs[i];
                        entryTurn=std::max({entryTurn,angle(leg.joint-leg.root,old.joint-old.root),
                                                       angle(leg.end-leg.joint,old.end-old.joint)});
                    }
                    if(dot(track.now.legs[1].joint-track.now.legs[0].joint,track.now.x)<.089f)errors++;
                }
                if(r.reach.left>0&&!r.reach.high)for(int i=0;i<2;i++){
                    // A low catch at the apex of a jump has to come
                    // down from the overhead reach before the lock.
                    auto& a=track.now.arms[i];auto& b=track.last.arms[i];
                    if(angle(a.joint-a.root,b.joint-b.root)>27.f||
                       angle(a.end-a.joint,b.end-b.joint)>27.f)errors++;
                }
                if(!climbing){prior=lens;continue;}
                auto& edge=r.reach;
                if(edge.left<=0&&exit<0){
                    exit=j;
                    if(!r.grounded||fabsf(r.p.y-height)>.012f)errors++;
                }
                if(exit>=0&&j-exit>=20)break;
                head=std::max(head,angle(prior.dir,lens.dir));
                prior=lens;
                float closest=100.f;
                for(int i=0;i<2;i++){
                    auto& pose=track.now;auto& before=track.last;
                    auto check=[&](const auto& limb,const auto& last){
                        turn=std::max({turn,angle(limb.joint-limb.root,last.joint-last.root),
                                           angle(limb.end-limb.joint,last.end-last.joint)});
                    };
                    const auto& arm=pose.arms[i];
                    const auto& leg=pose.legs[i];
                    check(arm,before.arms[i]);check(leg,before.legs[i]);
                    if(!naturalArm(pose,i))errors++;
                    if(exit>=0)continue;
                    handSpeed=std::max(handSpeed,len(arm.end-before.arms[i].end)/tick);
                    if(edge.drive(i)>.995f){
                        V push=leg.end-leg.normal*.078f+leg.along*.217f;
                        toeSlip=std::max(toeSlip,len(push-edge.hand-edge.foothold[i]));
                        pushes++;
                    }
                    glove=std::max(glove,angle(arm.along,before.arms[i].along));
                    auto space=[&](V p){
                        return std::max(dot(p-edge.lip(),edge.out()),dot(p-edge.lip(),edge.normal));
                    };
                    V ball=leg.end-leg.normal*Posture::sole+leg.along*.148f;
                    bool pushing=i==(edge.lead>0)&&edge.phase()>=edge.plantTime()&&len2(edge.stepOn)>.001f;
                    V tip=ball+(pushing?-edge.out():leg.along)*.036f;
                    if(space(leg.joint)<.085f||space(arm.joint)<.064f||
                       space(tip)<.003f)errors++;
                    V palm=arm.end-arm.normal*Posture::palm+arm.along*.061f;
                    // At least one palm stays loaded until the ball of
                    // the first foot takes the weight on the roof.
                    closest=std::min(closest,fabsf(space(palm)));
                    if(pushing){
                        float slip=len(ball-(edge.hand+edge.stepOn-edge.out()*.148f));
                        landingSlip=std::max(landingSlip,slip);
                        closest=std::min(closest,slip);
                        steps++;
                    }
                    if(edge.phase()>.25f&&edge.phase()<.45f){
                        if(!r.palms[i].fixed)errors++;
                        gap=std::max(gap,len(palm-r.palms[i].at));
                    }
                }
                if(exit<0&&edge.phase()>.239f)unsupported=std::max(unsupported,closest);
            }
            if(climbing&&exit<0)errors++;
        }
    }
    printf("Wall transfers %d, bone %.1f glove %.1f head %.1f deg/tick, slip %.4f, %d invalid\n",
           caught,turn,glove,head,gap,errors);
    printf("Wall pressure %d, slip %.4f, deck %d, slip %.4f, gap %.4f, hand %.1f m/s, knee %.1f deg/tick\n",
           pushes,toeSlip,steps,landingSlip,unsupported,handSpeed,entryTurn);
    return caught<500||turn>27.f||glove>21.f||head>3.3f||gap>.018f||errors||
           pushes<16000||toeSlip>.008f||steps<10000||landingSlip>.006f||
           unsupported>.015f||handSpeed>20.f||entryTurn>22.f;
}

int splitCoping(){
    // On a bank the shin ray and the top ray can land on different
    // boxes. Measure both shoes against the actual wall and deck.
    int caught=0,errors=0,loaded=0,steps=0;
    float drift=0,slip=0;
    for(float bank:{-.173f,0.f,.173f})for(int jump:{35,42,49,56}){
        Solid scene[]={
            {{0,-1,0},{32,2,60}},
            {{0,1.5f,-.071f},{20,3,.142f},Basis{},Kind::Wall},
            {{0,3.10f,-.071f},{20,.20f,.142f},Basis{},Kind::Wall},
            {{0,3.09f,-5.142f},{20,.22f,10},Basis{},Kind::Concrete}};
        Runner r;PoseTrack track;Events ev;
        V up=Basis{}.turn(X,bank).y;
        r.p={0,.009f,7.5f};r.forward=norm(reject(-Z,up));r.up=up;r.v=-Z*11.9f;
        bool seen=false;
        for(int j=0;j<294;j++){
            r.tick(scene,{},Input{.advance=1,.jump=j==jump,.jumpDown=j>=jump},ev,tick,up);
            track.advance(r,scene,j*tick);
            if(!legsClear(track))errors++;
            auto& edge=r.reach;
            if(edge.left<=0){
                if(seen)break;
                continue;
            }
            if(!edge.high)continue;
            if(!seen){
                if(len2(edge.stepOn)<.01f||fabsf(edge.lip().z)>.005f||
                   (edge.rise>1.37f&&(len2(edge.foothold[0])<.01f||len2(edge.foothold[1])<.01f)))errors++;
                seen=true;
                caught++;
            }
            for(int i=0;i<2;i++){
                auto& leg=track.now.legs[i];
                if(edge.drive(i)>.995f){
                    V toe=leg.end-leg.normal*.078f+leg.along*.217f;
                    drift=std::max(drift,fabsf(toe.z));
                    loaded++;
                }
                if(i==(edge.lead>0)&&edge.phase()>edge.plantTime()){
                    V ball=leg.end-leg.normal*Posture::sole+leg.along*.148f;
                    slip=std::max(slip,len(ball-edge.hand-edge.stepOn+edge.out()*.148f));
                    steps++;
                }
            }
        }
    }
    printf("Split coping %d, %d on wall %.4f, %d on deck %.4f, %d invalid\n",caught,loaded,drift,steps,slip,errors);
    return caught<11||loaded<280||steps<200||drift>.009f||slip>.006f||errors;
}

int movingLip(){
    Runner r;Events e;Check c;
    r.p={0,0,.45f};r.v=-Z*9.f;
    V points[2]{};bool held[2]{};
    int touches=0;
    for(int j=0;j<43;j++){
        float t=(j+1)*tick;
        Solid lip({t*2.f,-.57f+t*.83f,-2.21f},{5.67f,4.27f,4.17f},Basis{}.turn(Y,t*.73f),Kind::Carrier,649);
        lip.angular=Y*.73f;lip.speed={2.f,.83f,0};
        Scene scene(&lip,1);
        r.tick(scene,{},Input{.advance=1,.jump=j==0},e);
        c.sample(r,scene);
        for(int k=0;k<2;k++){
            auto& palm=r.palms[k];
            V at=lip.b.local(palm.at-lip.c);
            if(palm.fixed){
                if(palm.carrier!=lip.key||fabsf(at.y-lip.r.y)>.0001f)c.errors++;
                if(held[k]){
                    if(len(points[k]-at)>.0001f)c.errors++;
                    touches++;
                }
            }
            held[k]=palm.fixed;
            points[k]=at;
        }
    }
    if(touches<48||c.ledge<4)c.errors++;
    return c.result("moving lip");
}
}
int main(){
    int failed=oneHandVaults()+speedVaults()+heldVaults()+vaultEntries()+reverseCuts()+changesOfDirection()+runningJumps()+runCorners()+wallHands()+transfers()+splitCoping()+landingRolls()+rollClearance()+slideBanks()+slideInterruptions()+slideTakeoffs()+slideRedirects()+slideStops()+stopClearance()+slideGates()+counters()+laundry()+entrances()+banister()+pivots()+corner()+pillars()+carrier()+movingLip()+printRun()+actual(Gallery,true);
    failed+=levelGait()+runningSteps()+runAcrossGaps()+stepInterruptions()+standingJumps()+runOffEdge()+jumpRecovery()+jumpClearance()+coveredJumps();
    for(Route route:{RailVault,Lamp,Kiosk,Stairs,Gallery})failed+=actual(route);
    for(int s:{-1,1})for(float angle:{-.24f,0.f,.24f})
        failed+=inclined(s,angle,Basis{}.turn(Y,s*.3f).turn(X,1.237f*s));
    printf("%d posture failures\n",failed);
    return failed!=0;
}
