#pragma once
#include "cradle.hpp"
namespace gs {

// The weirs join two distant stretches of the survey. A walk across one
// can reach the other side of a fold without following its long axis.
struct Weir {
    Cell foot{};
    int direction=-1;
    float radius=181.f;
    bool second()const{return Fold::phase(foot)==46;}
    Cell crown()const{return foot-Cell{0,0,second()?29:24};}
    static constexpr int arcs=4,vertical=8,count=2*arcs+vertical;
    static constexpr float across=80.f,berth=120.f,street=-16.f;
    static constexpr int stride=25;
    static Weir plan(i64 group,i64 bottom,u64 seed){
        u64 pick=hashCell({group,47,bottom},seed+14274);
        bool first=group==0&&bottom==0;
        i64 x=first?0:stride*group+5*(int(pick%3)-1);
        return {{x,0,bottom},first||((pick>>6)&1)?-1:1,first?178.f:float(147+(pick>>8)%44)};
    }
    static Weir from(Cell id,u64 seed){
        return plan(floorDiv(id.x+stride/2,stride),id.z,seed);
    }
    // Only four rows at each bank give up their usual lots. The existing
    // railway and the street behind the dam both continue underneath it.
    // Locate the two street frontages beneath a single weir. Compute
    // the upstream end in the *receiving* survey frame. Its local north
    // is reversed and the centre has drifted along the folded district.
    static bool adjoining(Cell id,u64 seed,Weir& w){
        int phase=Fold::phase(id);
        i64 bottom;
        if(phase<=2||phase==95)bottom=id.z+(phase==95?-1:phase);
        else if(phase>=22&&phase<=25)bottom=id.z+phase;
        else if(phase>=45&&phase<=48)bottom=id.z+(phase-46);
        else if(phase>=73&&phase<=76)bottom=id.z+(phase-46);
        else return false;
        w=from({id.x,0,bottom},seed);
        return true;
    }
    static bool claims(Cell id,u64 seed){
        Weir w;
        if(!adjoining(id,seed,w))return false;
        auto col=w.direction*(id.x-w.foot.x);
        return col>=2&&col<=4;
    }
    struct Landing {
        int side=0;
        float centre=0,river=0;
        bool upper=false;
        explicit operator bool()const{return side!=0;}
        float offset()const{return (upper?-1.f:1.f)*side;}
        float section(float u)const{return centre+u*offset();}
    };
    static Landing landing(Cell id,u64 seed){
        int mod=imod(id.x,5);
        if(mod!=1&&mod!=4)return {};
        Weir w;
        if(!adjoining(id,seed,w)||w.direction*(id.x-w.foot.x)!=1)return {};
        bool upper=id.z<w.foot.z-12;
        auto bank=Fold::frame(id,w.foot)*w.surface(upper?w.length():0);
        if(fabsf(bank.p.z)>149.f||bank.b.y.y<.9999f||fabsf(bank.p.y-street)>.025f)return {};
        return {w.direction,bank.p.z,bank.p.z-55.f*bank.b.x.z,upper};
    }
    V base()const{return {berth*direction,street,second()?-37.f:-54.f};}
    float height()const{return Fold::frame(foot,crown()).p.y-2.f*street;}
    float shoulder()const{return radius*pi*.5f;}
    float mast()const{return height()-2.f*radius;}
    float length()const{return 2*shoulder()+mast();}
    float end(int j)const{
        if(j<=arcs)return shoulder()*(float(j)/arcs);
        if(j<=arcs+vertical)return shoulder()+mast()*(float(j-arcs)/vertical);
        return length()-shoulder()*(float(count-j)/arcs);
    }
    Cell tile(int step,int lane)const{return {foot.x,step*3+lane+2,foot.z};}
    static int band(Cell id){return (int(id.y)-1)/3;}
    static int lane(Cell id){return (int(id.y)-1)%3-1;}
    // Across is the local X axis. Up follows the entire developed district.
    // Local -Z leads uphill from the lower receiving pond.
    Frame3 surface(float distance,float side=0,float elevation=0)const{
        float h=height(),bend=shoulder();
        float x=radius,y=radius+distance-bend;
        float s=1,c=0;
        bool high=distance>h-2*radius+bend;
        if(distance<bend||high){
            float a=(high?2.f*bend+(h-2.f*radius)-distance:distance)/radius;
            a=std::max(a,0.f);s=sinf(a);c=cosf(a);
            x=radius*s;y=radius*(1.f-c);
            if(high){y=h-y;c=-c;}
        }
        Basis basis{Z*direction,{-direction*s,c,0},{-direction*c,-s,0}};
        V p=base()+V{direction*x,y,0}+basis.x*side+basis.y*elevation;
        return {p,basis};
    }
    Frame3 patch(int j,int strip)const{return surface(.5f*(end(j)+end(j+1)),strip*across);}
    Frame3 pose(Cell origin,Cell id)const{
        return Fold::frame(origin,foot)*patch(band(id),lane(id));
    }
    struct Position {
        float distance=0,side=0,lift=0,weight=0;
    };
    Position project(V inFoot)const{
        V q=inFoot-base();
        float x=direction*q.x;
        float side=direction*q.z;
        if(x<=0||x>=radius+35.f||fabsf(side)>147.f)return {};
        float h=height();
        if(q.y< -35.f||q.y>h+35.f)return {};
        bool top=q.y>.5f*h;
        float y=top?h-q.y:q.y;
        float rise=std::max(0.f,radius-y);
        float lift=radius-sqrtf(x*x+rise*rise);
        float s=y>=radius?shoulder()+y-radius:radius*atan2f(x,rise);
        // The return street passes under the lip of the earthworks.
        // Keep the meadow's field on its exposed face. Beneath the
        // outer bank the pavements belong to the city below it.
        float rim=ease(106.f,125.f,fabsf(side));
        float depth=ease(lerp(-35.f,-11.f,rim),lerp(-13.f,-5.7f,rim),lift);
        float weight=ease(0.f,18.f,std::max(x,radius-y-41.f))*depth*ease(147.f,122.f,fabsf(side));
        return {top?length()-s:s,side,lift,weight};
    }

    template<class Fn>static void nearby(Cell origin,V point,float range,u64 seed,Fn visit){
        i64 x=origin.x+i64(floorf(point.x/span.x+.5f));
        int reach=range>600.f?2:1;
        i64 center=floorDiv(x+stride/2,stride);
        i64 cycle=floorDiv(origin.z+Fold::repeat/2,Fold::repeat);
        for(int k=-1;k<=1;k++)for(int bottom:{0,46}){
            i64 z=(cycle+k)*Fold::repeat-bottom;
            if(range<180.f&&(z-origin.z>78||z-origin.z< -46))continue;
            for(i64 i=center-reach;i<=center+reach;i++){
                Weir w=plan(i,z,seed);
                float dx=(w.foot.x-origin.x)*span.x+w.direction*(berth+w.radius*.5f)-point.x;
                if(fabsf(dx)>range+w.radius*.5f+61.f)continue;
                Frame3 start=Fold::frame(origin,w.foot);
                V q=start.local(point)-w.base();
                if(fabsf(q.z)>range+185.f||q.y< -range-135.f||q.y>w.height()+range+135.f)continue;
                visit(w,start);
            }
        }
    }
    struct Reading {
        Cell cell{};
        Basis axes{};
        float affinity=0,distance=0,shaft=0;
    };
    static Reading read(Cell origin,V p,u64 seed){
        Reading sample;
        sample.cell=Fold::nearest(origin,p);
        V up=Fold::normal(origin,p);
        sample.axes={X,up,cross(X,up)};
        nearby(origin,p,0,seed,[&](Weir w,Frame3 from){
            auto t=w.project(from.local(p));
            if(t.weight<=0)return;
            float life=t.distance/w.length();
            // Switch coordinate systems half way across the wall. The field
            // and the runner stay in the same physical space on that frame.
            if(t.weight>.999f){
                Cell bank=life>.5f?w.crown():w.foot;
                Frame3 other=Fold::frame(origin,bank);
                sample.cell=Fold::nearest(bank,other.local(p));
            }
            Frame3 surface=from*w.surface(t.distance);
            V y=norm(lerp(up,surface.b.y,t.weight),surface.b.y);
            V along=surface.b.z*(-w.direction);
            V right=rotate(along,surface.b.y,pi*ease(.24f,.76f,life));
            right=norm(reject(lerp(X,right,t.weight),y),norm(cross(y,Z),X));
            sample.axes={right,y,cross(right,y)};
            sample.affinity=t.weight;
            sample.distance=life;
        });
        Cradle::nearby(origin,p,0,seed,[&](const Cradle& w,Frame3 from){
            auto t=w.project(from.local(p));
            if(t.mix<=0)return;
            if(t.mix>.999f){
                Cell level=t.upper?w.crown():w.foot;
                sample.cell=Fold::nearest(level,Fold::frame(origin,level).local(p));
            }
            V y=norm(lerp(up,from.b*t.up,t.mix),from.b*t.up);
            V across=norm(cross(y,from.b.z),X);
            sample.axes={across,y,cross(across,y)};
            sample.shaft=t.mix;
        });
        return sample;
    }
    template<class Fn>static void patches(Cell origin,V point,float range,u64 seed,Fn emit){
        nearby(origin,point,range,seed,[&](Weir w,Frame3 start){
            V q=start.local(point);
            for(int row=0;row<count;row++){
                auto mid=w.patch(row,0);
                V d=mid.local(q);
                if(fabsf(d.z)>range+76||fabsf(d.y)>range+134)continue;
                for(int strip=-1;strip<=1;strip++){
                    if(fabsf(d.x-across*strip)>range+63)continue;
                    Frame3 at=mid;at.p+=at.b.x*(strip*across);
                    emit(w.tile(row,strip),start*at);
                }
            }
        });
    }
};
inline bool Cradle::clear(u64 seed)const{
    // A spillway can occupy the same three addresses at the other end.
    // Its presence takes precedence over a new shaft in either direction.
    return !Weir::claims(foot,seed);
}

inline Frame3 placement(Cell origin,Cell id,u64 seed){
    if(id.y<0)return Cradle::from(id,seed).pose(origin,id);
    if(id.y>0)return Weir::from(id,seed).pose(origin,id);
    return Fold::frame(origin,id);
}
} // namespace gs
