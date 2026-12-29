#include "view/body.hpp"
#include "view/camera.hpp"
#include "game/practice.hpp"
#include "game/survey_run.hpp"
#include "game/route.hpp"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace gs;

namespace {
struct SleeveSection {
    std::vector<size_t> ring;
    float narrow=1,wide=0,ratio=1,clearance=1;
    // Pick a band of fabric on an outstretched arm. Follow the same
    // vertices as it turns, even when they overlap the ribs in profile.
    void mark(const Batch& mesh,const Posture::Limb& a,float start,float end){
        V bone=norm(a.joint-a.root);
        for(size_t i=0;i<mesh.data.size();i++){
            V d=mesh.data[i].pos-a.root;
            float at=dot(d,bone),r=len(reject(d,bone));
            if(at>start&&at<end&&r>.027f&&r<.094f)ring.push_back(i);
        }
    }
    bool check(const Batch& mesh,const Posture::Limb& a,const Runner& r,float width){
        V bone=norm(a.joint-a.root);
        V across=norm(reject(a.bearing,bone));
        if(ring.empty())return false;
        if(r.wall)for(auto i:ring)
            clearance=std::min(clearance,dot(mesh.data[i].pos-r.wallPoint,r.wallN));
        float small=1,large=0;
        for(int j=0;j<8;j++){
            V axis=rotate(across,bone,j*tau/16);
            float lo=1,hi=-1;
            for(auto i:ring){
                V p=mesh.data[i].pos;
                float x=dot(p-a.root,axis);
                if(!std::isfinite(x))return false;
                lo=std::min(lo,x);hi=std::max(hi,x);
            }
            small=std::min(small,hi-lo);large=std::max(large,hi-lo);
        }
        if(large<=0)return false;
        narrow=std::min(narrow,small);wide=std::max(wide,large);
        ratio=std::min(ratio,small/large);
        return small>width&&large<.198f&&small>.59f*large&&clearance>-.005f;
    }
};

// Measure both the soft part of the sleeve and its stitched hem.
// The hem alone stays round even if the upper arm collapses in a slide.
struct Sleeve {
    SleeveSection upper,hem;
    void mark(const Batch& mesh,const Posture::Limb& a){
        upper.mark(mesh,a,.080f,.146f);
        hem.mark(mesh,a,.172f,.216f);
    }
    bool check(const Batch& mesh,const Posture::Limb& a,const Runner& r){
        bool push=r.grounded&&r.slidePalm()>.9f;
        return upper.check(mesh,a,r,push?.096f:.084f)&&hem.check(mesh,a,r,.104f);
    }
};

// Check the skinned triangles, too. A boot can catch the opposite
// cuff between frames even though both soles and knees are separated.
struct Extent {
    V lo{1e6f,1e6f,1e6f},hi=-lo;
    void include(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    bool overlaps(const Extent& b)const{
        return lo.x<b.hi.x&&lo.y<b.hi.y&&lo.z<b.hi.z&&
               hi.x>b.lo.x&&hi.y>b.lo.y&&hi.z>b.lo.z;
    }
};
struct Face {
    size_t index;
    V v[3],n;
    Extent box;
    void update(const Batch& mesh,Extent& section){
        box={};
        for(int j=0;j<3;j++){
            v[j]=mesh.data[index+j].pos;
            box.include(v[j]);section.include(v[j]);
        }
        n=cross(v[1]-v[0],v[2]-v[0]);
    }
    bool pierced(V a,V b)const{
        float da=dot(a-v[0],n),db=dot(b-v[0],n);
        if(da*db>0||fabsf(da-db)<1e-11f)return false;
        V p=lerp(a,b,da/(da-db));
        for(int j=0;j<3;j++)if(dot(n,cross(v[(j+1)%3]-v[j],p-v[j]))<0)return false;
        return true;
    }
};
struct Panel {
    std::vector<Face> faces;
    Extent box;
    void update(const Batch& mesh){
        box={};
        for(auto& face:faces)face.update(mesh,box);
    }
    bool cuts(const Panel& other)const{
        if(!box.overlaps(other.box))return false;
        for(auto& a:faces)if(a.box.overlaps(other.box))
        for(auto& b:other.faces)if(a.box.overlaps(b.box))
            for(int j=0;j<3;j++)if(a.pierced(b.v[j],b.v[(j+1)%3])||
                                    b.pierced(a.v[j],a.v[(j+1)%3]))return true;
        return false;
    }
};
struct Clothing {
    // Group faces once while the legs hang straight and the arms
    // extend sideways. Exclude the common seam at the seat.
    Panel legs[2][6],gloves[2];
    bool mark(const Batch& mesh,V hips){
        for(size_t i=0;i<mesh.data.size();i+=3){
            V p{};
            for(int j=0;j<3;j++)p+=(mesh.data[i+j].pos-hips)/3.f;
            int side=p.x>0;
            if(fabsf(p.x)>.606f)gloves[side].faces.push_back({i});
            else if(p.y<-.116f&&fabsf(p.x)<.275f){
                int band=std::clamp(int((-p.y-.062f)/.16f),0,5);
                legs[side][band].faces.push_back({i});
            }
        }
        for(auto& side:legs)for(auto& piece:side)if(piece.faces.empty())return false;
        return !gloves[0].faces.empty()&&!gloves[1].faces.empty();
    }
    bool clear(const Batch& mesh){
        for(auto& side:legs)for(auto& piece:side)piece.update(mesh);
        for(auto& glove:gloves)glove.update(mesh);
        for(auto& left:legs[0])for(auto& right:legs[1])if(left.cuts(right))return false;
        for(auto& glove:gloves)for(auto& side:legs)for(auto& piece:side)if(glove.cuts(piece))return false;
        return true;
    }
};

// Track the rendered fingertips as the palm rolls over the lip. The
// glove can fold past the far face, but not through the top. The same
// action on a wide cap needs a flat brace.
int fingerContact(Courier& courier,Clothing& suit){
    Batch mesh;
    int tested=0,errors=0,sides=0;
    float nearest=1,wrap=1,wall=1;
    for(float width:{.078f,.105f,.162f,.217f,.265f,.331f,.438f,.564f,.671f,.879f,.981f,1.12f})for(int k=0;k<4;k++){
        constexpr float high=.9275f;
        float h=width<.2f?.115f:high;
        Solid scene[]={{{0,-1,0},{25,2,46}},
                       {{0,high-.5f*h,0},{14,h,width},Basis{},width<.2f?Kind::Rail:Kind::Vault}};
        Runner r;PoseTrack track;Events ev;
        r.p=Z*(2.5475f+width*.5f+54*11.9f*tick)+Y*.0002f;
        r.v=-Z*11.9f;r.stride=(k+.31f)*tau/4.f;
        int holds=0;
        for(int j=-54;j<65;j++){
            Input in{.advance=1,.jump=j==0,.jumpDown=j==0};
            r.tick(scene,{},in,ev);track.advance(r,scene,j*tick);
            if(!r.reach.fast()||r.reach.left<=0)continue;
            float t=r.reach.handTime();
            if(t<-.24f||t>.941f)continue;
            int i=r.reach.lead>0;sides|=1<<i;
            for(float time:{.5f,1.f}){
                mesh.clear();
                courier.draw(mesh,track.sample(time),r,j*tick,false,false);
                float near=1,low=1;
                for(auto& tri:suit.gloves[i].faces)for(int f=0;f<3;f++){
                    V p=mesh.data[tri.index+f].pos;
                    float h=p.y-high;
                    near=std::min(near,std::max(h,fabsf(p.z)-width*.5f));
                    if(-p.z>width*.5f)low=std::min(low,h);
                }
                nearest=std::min(nearest,near);tested++;
                if(t>.087f&&t<.243f){
                    holds++;
                    if(fabsf(near)>.006f)errors++;
                    if(width<.12f)wrap=std::min(wrap,-low);
                    if(width>.5f)wall=std::min(wall,near);
                }
            }
        }
        if(holds<4)errors++;
    }
    printf("Palm %d poses, %d errors, sides %d. Nearest %.4f m, wrap %.4f m, wall %.4f m\n",tested,errors,sides,nearest,wrap,wall);
    return errors||tested<900||sides!=3||nearest<-.004f||wrap<.023f||wall<-.003f;
}

// A late jump straightens the inside knee just as the other shoe
// comes level with the seat. Inspect both directions at the lip.
int diagonal(Courier& courier,Clothing& suit){
    Solid scene[]={{{0,-1,0},{76,2,146}},{{0,.724f,-.1465f},{48,1.448f,.293f},Basis{},Kind::Counter}};
    Batch mesh;
    int tested=0,cuts=0;
    for(int start:{0,9,15,30})for(int side:{-1,1}){
        Runner r;PoseTrack track;Events ev;
        r.forward=norm(V{.604f*side,0,-1});
        r.p={0,.001f,(4.01f+.094f*start)*-r.forward.z};
        r.v=r.forward*11.94f;
        bool jump=false;
        for(int k=0;k<96;k++){
            Input in{.sideways=.134f*side,.advance=1};
            if(!jump&&r.p.z<2.238f*-r.forward.z)in.jump=jump=true;
            in.jumpDown=jump;
            r.tick(scene,{},in,ev);
            track.advance(r,scene,k*tick);
            if(r.reach.left<=0||r.reach.high)continue;
            for(float t:{.5f,1.f}){
                mesh.clear();
                courier.draw(mesh,track.sample(t),r,k*tick,false,false);
                if(!suit.clear(mesh))cuts++;
                tested++;
            }
        }
    }
    printf("Diagonal jumps %d poses, %d intersections\n",tested,cuts);
    return tested<240||cuts;
}

float throughBox(const Batch& mesh,const Game& game){
    float clip=0;
    for(const auto& box:game.city.near){
        if(!box.near(game.r.p,1.8f)||box.form!=Solid::Form::Box||box.stairs())continue;
        for(const auto& vertex:mesh.data){
            V d=box.r-abs3(box.b.local(vertex.pos-box.c));
            clip=std::max(clip,std::min({d.x,d.y,d.z}));
        }
    }
    return clip;
}
int narrowPassages(Courier& courier){
    using namespace gs::routes;
    // Test both approaches to the column and both exits from the
    // porters' rail. The body capsule can be clear while the trailing
    // arm is still passing a post or the outside of a corner.
    struct Pass {Cell cell;V start,end;Move move;};
    constexpr V floor={18.619f,PostHouse::sacks,9.245f};
    constexpr V porter={23.414f,3.198f,-21.512f};
    constexpr Cell market={0,0,-4};
    constexpr Pass corners[]={
        {Stillhouse::first,{0,Stillhouse::street,0},{0,Stillhouse::pit,0},Move::Drop},
        {{},{18.689f,PostHouse::letters,9.163f},floor,Move::Drop},
        {{},{11.58f,NightWash::east,17.59f},floor,Move::Drop},
        {market,porter,{21.5f,-16.f,26.72f},Move::Rail},
        {market,porter,{28.17f,-16.f,31.5f},Move::Rail}
    };
    int errors=0;
    Batch mesh;
    for(auto [cell,a,q,move]:corners){
        Atlas city(Request{cell,homeSeed,a});
        auto line=Plot(city).find(a,{q,city.vertical(q),cell,true,q});
        if(!line.arrived||line.steps.size()<2||
            std::none_of(line.steps.begin(),line.steps.end(),[&](auto& s){return s.move==move;}))return 1;
        Game g;
        g.restart(homeSeed,{cell,a+Y*.02f,norm(line.steps[1].p-a)});
        PoseTrack track;
        SurveyRun run;
        int seats=0;
        float clip=0;
        for(int i=0;i<1140&&!run.done;i++){
            g.step(run.input(g,line));g.events.sounds.clear();
            if(g.r.seat.active)seats++;
            track.advance(g.r,g.city.near,g.clock);
            mesh.clear();
            courier.draw(mesh,track.now,g.r,g.clock,false,false);
            clip=std::max(clip,throughBox(mesh,g));
        }
        printf("Corner %.1f %.1f to %.1f %.1f, rail %d, clip %.4f\n",a.x,a.z,q.x,q.z,seats,clip);
        errors+=!run.done||clip>.009f||(move==Move::Rail&&seats<490);
    }
    return errors;
}

int ventLaunch(){
    constexpr Cell cell=Stillhouse::first;
    Fabric block(cell,homeSeed);
    Stillhouse plant(block);
    V start={0,plant.roof+.227f,6.623f*(plant.shift%2?-1:1)};
    V heading=start.z>0?-Z:Z;
    float peak=0,lag=0,frame=0;
    for(int delay:{0,26,48}){
        Game g;
        g.restart(homeSeed,{cell,start,heading});
        PoseTrack body;Chase lens;
        bool landed=false;
        int leading=0;
        for(int t=-45;t<274;++t){
            Input in;
            in.jump=t==0;in.jumpDown=t>=0&&t<25;
            in.advance=t>=delay;
            g.step(in);g.events.sounds.clear();
            auto& r=g.r;
            float previous=body.now.pelvis.y;
            body.advance(r,g.city.near,g.clock);
            Runner looking=r;
            looking.pitch=lerp(.65f,-.32f,ease(4.f,9.f,r.p.y-start.y));
            auto view=lens.view(looking,g.city.near,16.f/9,74,1,tick);
            if(t<0)continue;
            if(t>10&&r.grounded){
                landed=fabsf(r.p.y-plant.roof-Stillhouse::airwalk)<.12f;
                break;
            }
            // A delayed two-foot push can strand the visible runner
            // on the intake even when the physical jump lands cleanly.
            V hip=body.now.pelvis;
            if(t>23&&t<96){
                // The shoulder on the push side leads the airborne reach.
                // The opposite knee comes forward as the heels separate.
                const auto& pose=body.now;
                int i=r.kickOff>0;
                V wrists=pose.arms[i].end-pose.arms[1-i].end;
                V shoes=pose.legs[1-i].end-pose.legs[i].end;
                if(dot(wrists,heading)>.379f&&dot(shoes,heading)>.27f)leading++;
            }
            V d=hip-view.p;
            float span=dot(d,view.dir)*tanf(.5f*view.fov*rad);
            if(!lens.external||span<=0)return 1;
            frame=std::max(frame,fabsf(dot(d,view.up))/span);
            peak=std::max(peak,(hip.y-previous)/tick);
            lag=std::max(lag,r.p.y+.91f-hip.y);
        }
        printf("Vent start %d, reach %d ticks\n",delay,leading);
        if(!landed||leading<24)return 1;
    }
    printf("Vent launch %.2f m/s, separation %.3f, frame %.3f\n",peak,lag,frame);
    return peak>17.5f||lag>.52f||frame>.79f;
}

int curvedRail(Courier& courier){
    using namespace gs::routes;
    V start={0,0,3.5f},end={10.612f,NightWash::street,17.47f};
    Atlas city(Request{{},homeSeed,start});
    auto line=Plot(city).find(start,{end,Y,{},true,end});
    if(!line.arrived||line.steps.size()<2)return 1;
    Game g;
    g.restart(homeSeed,{{},start+Y*.02f,norm(line.steps[1].p-start)});
    SurveyRun run;
    PoseTrack track;
    Batch mesh;
    int poses=0;
    float clearance=1,clip=0,flex=1;
    for(int i=0;i<1140&&!run.done;++i){
        g.step(run.input(g,line));
        g.events.sounds.clear();
        const auto& r=g.r;
        track.advance(r,g.city.near,g.clock);
        const auto& pose=track.now;
        if(r.seated>.1f){
            // Check the whole forearm and fingers against the rising
            // thigh, including the slope changes at both landings.
            auto& a=pose.arms[1];
            auto& leg=pose.legs[1];
            flex=std::min(flex,dot(norm(a.end-a.joint),a.along));
            for(int j=0;j<=14;j++){
                V p=j<9?lerp(a.joint,a.end,j/9.f):a.end+a.along*((j-9)*.031f);
                V d=leg.joint-leg.root;
                V near=leg.root+d*std::clamp(dot(p-leg.root,d)/len2(d),0.f,1.f);
                clearance=std::min(clearance,len(p-near));
            }
        }
        if(!r.seat.active)continue;
        ++poses;
        mesh.clear();
        courier.draw(mesh,pose,r,g.clock,false,false);
        // A boot can clear the rail it follows and hit the end post
        // of the next walkway. Test the clothed surface against both.
        clip=std::max(clip,throughBox(mesh,g));
    }
    printf("Descending rail %d poses, thigh %.4f, wrist %.2f deg, clip %.4f\n",
           poses,clearance,acosf(std::clamp(flex,-1.f,1.f))*180/pi,clip);
    return !run.done||poses<352||clearance<.147f||flex<cosf(29*pi/180)||clip>.004f;
}

enum Take { Slide, Wall, Post, Bar, WallStep, RailVault };
int underBeam(Courier& courier){
    int clips=0,crossed=0;
    Batch mesh;
    // A late entry can clear the chest while the swinging glove hits
    // the leading edge. In a long tunnel the runner may already be
    // walking out of the slide while the hood is still under the roof.
    for(bool tunnel:{false,true})for(float lip:{1.09f,1.238f})for(int phase=0;phase<4;phase++){
        float width=tunnel?5.8f:1.242f,lead=tunnel?3.89f:2.63f;
        Solid level[]={Solid(-Y,{18,2,90}),Solid({0,lip+.31f,-width*.5f},{2.7f,.62f,width})};
        Scene scene(level,2);
        Runner r;Events events;PoseTrack track;
        r.p={0,.003f,lead+3.5f+.552f*phase};r.v=-Z*(tunnel?7.3f:11.9f);
        int age=-1;
        bool entered=false;
        for(int j=0;j<360;j++){
            if(r.p.z<=lead)age++;
            Runner before=r;
            r.tick(scene,{},Input{.advance=1,.duck=age>=0&&age<3,.walk=tunnel},events);
            events.sounds.clear();
            track.advance(r,scene,j*tick);
            entered|=r.slide;
            if(r.p.z>1.36f)continue;
            if(r.p.z< -width-1.07f){crossed+=entered;break;}
            if(r.skid>.857f&&r.p.z<-.61f&&r.p.z>1.f-width)continue;
            for(float alpha:{.5f,1.f}){
                mesh.clear();
                courier.draw(mesh,track.sample(alpha),tween(before,r,alpha),(j-1+alpha)*tick,false,false);
                for(auto& v:mesh.data)
                    if(v.pos.z<0&&v.pos.z>-width&&v.pos.y>lip+.0003f&&fabsf(v.pos.x)<1.35f){
                        clips++;
                        break;
                    }
            }
        }
    }
    printf("Low beams, %d crossings, %d intersecting poses\n",crossed,clips);
    return clips||crossed!=16;
}
int watch(Courier& courier,Sleeve (&sleeves)[2],Clothing& suit,Take take){
    Game g;Footwork steps;CornerRun turn;RoofRun roof;
    auto start=take==Slide?steps.start():take==Wall?WallPass::start():take==Post?turn.start():Anchor{};
    g.restart(homeSeed,start);
    auto& r=g.r;
    if(take==Bar||take==WallStep){r.forward=roof.approach(take==Bar);r.pitch=.118f;}
    Batch mesh;
    PoseTrack track;
    int samples=0,bad=0,cuts=0;
    for(int i=0;i<(take==Slide?549:329);i++){
        Cell cell=g.city.origin;
        auto in=take==Slide?steps.input(g,true):take==Wall?WallPass{}.input(g):
                take==Post?turn.input(g):take==RailVault?rehearsal(g):roof.input(g,take==Bar);
        g.step(in);g.events.sounds.clear();
        if(g.city.origin!=cell)track.rebase(Fold::frame(g.city.origin,cell));
        track.advance(r,g.city.near,g.clock);
        if(r.skid==0&&!r.wall&&r.swing==0&&!r.scramble.active&&r.reach.left<=0)continue;
        if(i%3&&!r.wall&&r.skid<.84f)continue;
        for(float alpha:{.5f,1.f}){
            auto pose=track.sample(alpha);
            mesh.clear();courier.draw(mesh,pose,r,g.clock,false,false);
            if(!suit.clear(mesh))cuts++;
            for(int side=0;side<2;side++)if(!sleeves[side].check(mesh,pose.arms[side],r))bad++;
            samples++;
        }
    }
    printf("Take %d, %d poses, %d invalid, %d intersections\n",int(take),samples,bad,cuts);
    return samples<8||bad||cuts;
}
}

int main(){
    std::ifstream file("assets/art/courier.bin",std::ios::binary);
    std::vector<u8> data{std::istreambuf_iterator<char>(file),{}};
    Courier courier;
    if(!courier.init({data.data(),int(data.size())})){
        fprintf(stderr,"Unable to load assets/art/courier.bin\n");
        return 1;
    }
    Sleeve sleeves[2];
    Runner r;PoseTrack track;Batch mesh;
    track.advance(r,{},0);
    auto& base=track.now;
    for(int i=0;i<2;i++){
        auto& arm=base.arms[i];
        V axis=base.x*(i?1.f:-1.f);
        arm.joint=arm.root+axis*Posture::humerus;
        arm.end=arm.joint+axis*Posture::forearm;
        arm.aim(axis,base.y);arm.bearing=base.f;arm.twist=0;
        auto& leg=base.legs[i];
        leg.joint=leg.root-base.y*Posture::thigh;
        leg.end=leg.joint-base.y*Posture::shin;
        leg.aim(base.f,base.y);leg.orient(base.waist,0);
    }
    courier.draw(mesh,base,r,0,false,false);
    for(int i=0;i<2;i++)sleeves[i].mark(mesh,base.arms[i]);
    Clothing suit;
    if(!suit.mark(mesh,base.pelvis))return 1;
    int bad=underBeam(courier)+diagonal(courier,suit)+fingerContact(courier,suit)
           +curvedRail(courier)+narrowPassages(courier)+ventLaunch();
    for(Take take:{Slide,Wall,Post,Bar,WallStep,RailVault})bad+=watch(courier,sleeves,suit,take);
    for(const auto& sleeve:sleeves)for(auto s:{&sleeve.upper,&sleeve.hem})
        printf("Sleeve %zu points, width %.4f to %.4f ratio %.3f wall %.4f\n",
               s->ring.size(),s->narrow,s->wide,s->ratio,s->clearance);
    return bad!=0;
}
