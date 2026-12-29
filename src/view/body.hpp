#pragma once
#include "geometry.hpp"
#include "platform/files.hpp"
#include "game/skeleton.hpp"

namespace gs {

// The courier's bind mesh uses anatomy adapted from Blender Studio's
// Human Base Meshes v1.4.1 (CC0), with a new costume, portrait and weights.
class Courier {
    using Frames=Skeleton::Frames;
    using Index=std::uint16_t;
    struct Point {
        V p,n;
        u8 bone[4],weight[4];
        Color dye;
    };
    struct Header {char tag[4];u32 vertices,indices,hidden;};
    static_assert(sizeof(Point)==36 && sizeof(Skeleton::Frame)==48 && sizeof(Header)==16);
    Frames rest{};
    std::vector<Point> points;
    std::vector<Index> triangles;
    std::vector<Vertex> moving;
    std::vector<float> collar;
    u32 hidden=0;

    // Blend rigid motions as dual quaternions. Linear position blending
    // collapses the wrist when a palm turns through half a revolution.
    struct Spin {
        V v;
        float w;
        Spin operator+(Spin b)const{return {v+b.v,w+b.w};}
        Spin operator*(float f)const{return {v*f,w*f};}
        V turn(V p)const{return p+2.f*cross(v,cross(v,p)+p*w);}
        static Spin from(Basis b){
            float xx=b.x.x,yy=b.y.y,zz=b.z.z;
            V skew{b.y.z-b.z.y,b.z.x-b.x.z,b.x.y-b.y.x};
            Spin q;
            if(xx+yy+zz>0)q={skew,1+xx+yy+zz};
            else if(xx>=yy&&xx>=zz)q={{1+xx-yy-zz,b.x.y+b.y.x,b.z.x+b.x.z},skew.x};
            else if(yy>=zz)q={{b.x.y+b.y.x,1-xx+yy-zz,b.z.y+b.y.z},skew.y};
            else q={{b.z.x+b.x.z,b.z.y+b.y.z,1-xx-yy+zz},skew.z};
            return q*(1.f/sqrtf(len2(q.v)+q.w*q.w));
        }
    };
    struct Motion {
        Spin q,d;
        static Motion between(const Skeleton::Frame& bind,const Skeleton::Frame& target){
            auto move=[&](V v){return target.b*bind.b.local(v);};
            auto q=Spin::from({move(X),move(Y),move(Z)});
            V offset=target.p-move(bind.p);
            return {q,{offset*q.w+cross(offset,q.v),-dot(offset,q.v)}};
        }
        V shift()const{return d.v*q.w-q.v*d.w+cross(q.v,d.v);}
        float agreement(Motion b)const{return dot(q.v,b.q.v)+q.w*b.q.w;}
        void add(Motion b,float weight){
            if(agreement(b)<0)weight=-weight;
            q=q+b.q*weight;
            d=d+b.d*weight;
        }
        void normalize(){
            float f=1.f/sqrtf(len2(q.v)+q.w*q.w);
            q=q*f;d=d*f;
        }
    };
public:
    bool init(Bytes file){
        Header h{};
        if(!file||file.size<int(sizeof h))return false;
        memcpy(&h,file.data,sizeof h);
        if(memcmp(h.tag,"RUN1",4)||!h.vertices||h.vertices>65535||h.hidden>h.indices||
           h.hidden%3||h.indices%3||sizeof h+sizeof rest+h.vertices*sizeof(Point)+
            h.indices*sizeof(Index)!=size_t(file.size))return false;
        auto data=file.data+sizeof h;
        memcpy(&rest,data,sizeof rest);
        data+=sizeof rest;
        points.resize(h.vertices);
        memcpy(points.data(),data,points.size()*sizeof(Point));
        triangles.resize(h.indices);
        memcpy(triangles.data(),data+points.size()*sizeof(Point),triangles.size()*sizeof(Index));
        hidden=h.hidden;
        for(auto& p:points){
            unsigned sum=0;
            for(int i=0;i<4;i++){
                if(p.bone[i]>=rest.size())return false;
                sum+=p.weight[i];
            }
            if(!p.weight[0]||sum!=255)return false;
        }
        for(auto i:triangles)if(i>=points.size())return false;
        moving.resize(h.vertices);
        // Taper the first-person adjustment from the yoke to the hem
        // and cuffs in bind space. Never shift a planted hand or foot.
        collar.resize(h.vertices);
        for(size_t i=0;i<points.size();i++)collar[i]=ease(-.027f,.436f,points[i].p.y);
        return true;
    }
    int count()const{return int(triangles.size());}
    int draw(Batch& m,const Posture& body,const Runner& r,float time,bool first,bool shadows,
             V eye={},float fov=0){
        Skeleton rig(rest,body,r,time);
        std::array<Motion,Skeleton::count> motions;
        for(int i=0;i<Skeleton::count;i++)motions[i]=Motion::between(rest[i],rig.pose[i]);
        bool planting=std::max(rig.contact[0],rig.contact[1])>0;
        // The fabric on the insides of the thighs compresses before
        // the bones reach their limits. Resolve it on the mid-surface
        // of the two moving femurs, away from the shared crotch seam.
        float tuck=r.grounded?ease(.626f,.904f,r.skid):0.f;
        float curl=r.roll>0?ease(.261f,.353f,r.rollAge())*ease(1.071f,.901f,r.rollAge()):0.f;
        V ground=r.p+(r.up-r.floorN)*radius;
        float riding=r.seat.stair()?ease(.862f,.984f,r.seated):0.f;
        V crown=r.p-r.up*r.seat.clearance(r.up)-body.pelvis;
        float fold=r.reach.crossingWeight();
        V socket[2],femur[2];
        if(fold>0)for(int j=0;j<2;j++){
            socket[j]=body.legs[j].root-body.pelvis;
            femur[j]=norm(body.legs[j].joint-body.legs[j].root);
        }
        for(size_t i=0;i<points.size();i++){
            auto& p=points[i];
            Motion m=motions[p.bone[0]];
            float match=1;
            if(p.weight[0]!=255){
                float f=1.f/p.weight[0];
                for(int j=1;j<4&&p.weight[j];j++){
                    const Motion& b=motions[p.bone[j]];
                    match=std::min(match,fabsf(motions[p.bone[0]].agreement(b)));
                    m.add(b,f*p.weight[j]);
                }
                m.normalize();
            }
            V pos=m.shift()+m.q.turn(p.p),n=m.q.turn(p.n);
            // Above the head, the arm can turn half a revolution
            // relative to the rib cage. Both quaternion signs are then
            // equally valid, so blend the two positions directly.
            if(match<.31f){
                V blend{},normal{};
                for(int j=0;j<4&&p.weight[j];j++){
                    auto& bone=motions[p.bone[j]];
                    float w=p.weight[j]*(1.f/255.f);
                    blend+=(bone.shift()+bone.q.turn(p.p))*w;
                    normal+=bone.q.turn(p.n)*w;
                }
                float w=ease(.31f,.061f,match);
                pos=lerp(pos,blend,w);
                n=norm(lerp(n,normal,w),n);
            }
            if(fold>0&&p.p.y<-.064f&&p.p.y>-.42f&&fabsf(p.p.x)<.166f){
                int side=p.p.x>0;
                auto away=[&](int j){
                    V d=pos-socket[j];
                    return d-femur[j]*std::clamp(dot(d,femur[j]),.013f,Posture::thigh);
                };
                V a=away(side),b=away(1-side);
                float gap=len(b)-len(a);
                if(gap<.036f){
                    float form=ease(-.064f,-.112f,p.p.y)*ease(-.42f,-.339f,p.p.y);
                    V gradient=norm(b)-norm(a);
                    float need=(r.reach.fast()?.013f:.007f)-gap;
                    float give=.5f*(need+sqrtf(need*need+.000079f));
                    pos+=limit(gradient*(form*fold*give/std::max(.62f,len2(gradient))),.036f);
                }
            }
            // On a feet-first slide the trousers take weight over the
            // outside of the hip. Compress only the loaded fabric, along
            // the local surface normal, including banked ground.
            bool seat=tuck>0&&p.p.y<.043f&&p.p.y>-.399f&&fabsf(p.p.x)<.247f;
            if(seat||(curl>0&&p.p.y>-.511f)){
                float h=dot(body.pelvis+pos-ground,r.floorN);
                if(h<.013f){
                    float give=.5f*(sqrtf(h*h+.000019f)-h)*std::max(tuck,curl);
                    pos+=r.floorN*std::min(curl>0?.048f:.033f,give);
                    V flat=lerp(n,-r.floorN,ease(.0f,.019f,give)*.551f);
                    n=norm(flat,n);
                }
            }
            // Compress the padding below the thumb as the runner leans
            // on it. Use the actual contact plane, including moving lips.
            if(planting&&p.bone[0]>=Skeleton::start(0)+Skeleton::Cuff){
                int side=p.bone[0]>=Skeleton::start(1);
                int joint=p.bone[0]-Skeleton::start(side);
                float weight=rig.contact[side];
                if(weight>0&&joint>=Skeleton::Cuff&&joint<Skeleton::Elbow){
                    const auto& hand=r.palms[side];
                    bool sliding=r.roll>0||(r.grounded&&r.slidePalm()>.49f&&side==(r.slideLead<0));
                    V axis=sliding?r.floorN:hand.normal;
                    V at=sliding?r.p+(r.up-axis)*radius:hand.at;
                    float h=dot(body.pelvis+pos-at,axis);
                    // Beyond the far face the fingers can curl down.
                    // Compressing them against an infinite plane would
                    // flatten the tips during the roll off a rail.
                    if(rig.rim.hand==Skeleton::start(side))
                        weight*=ease(.009f,.0005f,rig.rim.beyond(pos));
                    if(h<.007f&&weight>0){
                        float depth=std::min(.012f,.5f*(sqrtf(h*h+.000001f)-h));
                        pos+=axis*(weight*depth);
                        n=norm(n+axis*(dot(n,axis)*weight*depth*116.f),n);
                    }
                }
            }
            // A narrow bar compresses only the strip of cloth and glove
            // resting on it. The fingers and thighs pass on either side.
            if(riding>0){
                V delta=pos-crown;
                if(len2(delta)<sq(.661f)){
                    V along=r.seat.axis,normal=r.seat.normal;
                    if(dot(delta,along)<-r.seat.line){
                        delta+=along*r.seat.line;
                        along=r.seat.previous;
                        normal=norm(reject(r.up,along),normal);
                    }
                    float gap=dot(delta,normal);
                    float side=fabsf(dot(delta,cross(normal,along)));
                    if(gap<.007f&&gap>-.056f&&side<.094f){
                        float pressure=riding*ease(.094f,.06f,side)*ease(-.056f,-.019f,gap);
                        float give=.5f*(sqrtf(gap*gap+.000014f)-gap)*pressure;
                        pos+=normal*std::min(.021f,give);
                        n=norm(lerp(n,-normal,.366f*ease(.0f,.017f,give)),n);
                    }
                }
            }
            moving[i]={body.pelvis+pos,n,p.dye};
        }
        // The body leans farther than the stabilized lens on a hard start,
        // landing or swing. Fit the collar to that lens. Advancing the
        // camera itself would let the player look through a wall.
        V fit{};
        if(first&&fov>0){
            V to=eye-body.chest;
            float down=ease(.36f,1.45f,-r.pitch);
            float spread=ease(62.f,113.f,fov);
            float reach=lerp(.107f,.323f+.15f*spread,down);
            // Keep the near shoulder behind the eye as the chest
            // rotates away from the hand carrying the runner's weight.
            if(r.skid>0){
                float advance=.193f*fabsf(dot(body.shoulders,r.forward));
                float room=ease(.196f,.625f,r.skid)*(1.f-down);
                reach+=room*(.044f+.925f*advance);
            }
            if(r.roll>0){
                float near=fabsf(dot(body.shoulders,r.forward));
                reach+=.213f*ease(.327f,.971f,near)*ease(.933f,1.24f,r.rollAge());
            }
            float back=std::max(0.f,reach-dot(to,r.forward));
            float low=std::max(0.f,.148f-dot(to,r.up));
            fit=-r.forward*back-r.up*low;
            if(r.roll>0){
                // The jacket crosses the stabilized eye twice as the
                // rib cage turns. Carry the entire collar around that
                // arc with continuous sleeves down to the loaded palms.
                static constexpr MotionKey yoke[]={
                    {0,{0,0,0}}, {.105f,{-.044f,0,0}}, {.226f,{-.142f,.062f,0}},
                    {.312f,{-.146f,.182f,0}}, {.41f,{.032f,.253f,.032f}}, {.527f,{.061f,.182f,.056f}},
                    {.607f,{.059f,.016f,.064f}}, {.723f,{.017f,-.069f,.005f}},
                    {.864f,{-.055f,-.087f,.005f}}, {.989f,{-.081f,-.032f,.018f}}, {1.268f,{0,0,0}}
                };
                RollMotion body(r);
                float t=body.t;
                V d=MotionKey::sample(yoke,t);
                V shift=body.f*d.x+body.n*d.y+body.right*d.z;
                fit=lerp(fit,shift,ease(.014f,.123f,t)*ease(1.292f,1.064f,t));
            }
        }
        // The sun still sees the complete, unadjusted runner, including
        // the hood, even when a different set of vertices is needed here.
        auto mask=hidden;
        bool adjust=len2(fit)>.000001f;
        size_t split=first&&shadows?(adjust?triangles.size():mask):0;
        size_t cut=first?mask:0,start=m.data.size(),view=start+split;
        m.data.resize(view+triangles.size()-cut);
        for(size_t i=0;i<split;i++)m.data[start+i]=moving[triangles[i]];
        if(adjust)for(size_t i=0;i<moving.size();i++)moving[i].pos+=fit*collar[i];
        for(size_t i=cut;i<triangles.size();i++)m.data[view+i-cut]=moving[triangles[i]];
        return int(view);
    }
};
} // namespace gs
