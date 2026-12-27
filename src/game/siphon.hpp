#pragma once
#include "stonework.hpp"

namespace gs {

// Two rack cars work opposite ends of the same haul cable. Distance is
// surveyed on the fold, not along an axis of the current floating origin.
struct Siphon {
    static constexpr Cell head{-1,0,-7},tail{-1,0,-16};
    static constexpr float spanLength=720,deck=-6.25f,gauge=6.88f,width=6.67f,length=16.68f;
    static constexpr float axle=5.77f,rail=4.84f,flange=1.872f;
    static constexpr double dwell=8.,ramp=4.,run=27.,period=dwell+run;
    static constexpr double cruise=spanLength/(run-ramp);
    static constexpr u32 ticket=0x76ba0010u;
    static bool car(u32 key){return key==ticket||key==(ticket+1);}
    static int bank(u32 key){return key==ticket?1:-1;}
    static bool terminal(Cell c){return c==head||c==tail;}
    static bool crossing(Cell c){return !c.y&&c.x==head.x&&c.z<=head.z&&c.z>=tail.z;}
    static V island(int end){return {0,deck,7.52f*end};}
    static V gate(int lane){return {lane*2.44f,deck,0};}
    struct Trip {
        int lane=1,from=1;
        float distance=0,rate=0;
        double age=0;
        bool stopped()const{return age<dwell;}
        double remaining()const{return (stopped()?dwell:period)-age;}
    };
    static Trip trip(double time,int lane){
        double phase=fmod(time,period*2.);
        if(phase<0.)phase+=period*2.;
        int from=phase<period?lane:-lane;
        double age=phase<period?phase:phase-period;
        double t=std::max(0.,age-dwell);
        // Zero acceleration at both ends of the traction ramp.
        double a=std::min(t,run-t)/ramp;
        double scaled=a>=1.?1.:(3.-2.*a)*a*a;
        double d=t-ramp*.5;
        if(a<1.){
            double start=ramp*a*a*a*(1.-.5*a);
            d=t*2.<=run?start:run-ramp-start;
        }
        double at=cruise*d;
        return {lane,from,float(from>0?at:spanLength-at),float(cruise*scaled*from),age};
    }
    static Trip next(double time,int end){
        auto a=trip(time,1);
        return (a.from==end)==a.stopped()?a:trip(time,-1);
    }
    static Frame3 point(Cell origin,float survey){
        int n=std::clamp(int(floorf(survey/80.f+.5f)),0,9);
        Cell tile=head-Cell{0,0,n};
        float z=n*80.f-survey;
        float u=sat((survey-32.f)/(spanLength-64.f));
        float bow=sq(sinf(pi*u));
        float height=deck+bow*(59.f*sinf(tau*u)+8.f);
        Frame3 q=Fold::street(tile,z,height);
        // The straight length of rail inside each station is long enough
        // for a whole carriage, so its edge meets the sill without a step.
        if(n==0||n==9){
            float t=ease(12.f,32.f,fabsf(z));
            q.p=lerp(V{0,deck,z},q.p,t);
            q.b=Basis::along(lerp(Z,q.b.z,t));
        }
        q.p.x=15.18f*bow*cosf(tau*u+.54f);
        return Fold::frame(origin,tile)*q;
    }
    static Frame3 pose(Cell origin,float survey,int lane){
        auto p=point(origin,survey);
        V back=point(origin,survey-axle).p;
        V front=point(origin,survey+axle).p;
        return {(back+front)*.5f+X*(gauge*lane),Basis::along(back-front,p.b.y)};
    }
    struct Coach {
        Frame3 frame;
        Trip trip;
        V delta{},spin{};
        u32 key()const{return ticket+(trip.lane<0);}
        Solid hull()const{
            Solid s(frame.p-frame.b.y*1.967f,{width,3.934f,length},frame.b,Kind::Carrier,key());
            s.angular=spin;
            s.speed=delta+cross(spin,s.c-frame.p);
            return s;
        }
    };
    template<class Emit> static void traffic(Cell origin,V p,double time,double last,float range,Emit emit){
        float dx=(head.x-origin.x)*span.x-p.x;
        if(fabsf(dx)>range+23.f)return;
        for(int lane:{1,-1}){
            Trip now=trip(time,lane);
            Frame3 at=pose(origin,now.distance,lane);
            if(len2(at.p-p)>sq(range+10.f))continue;
            Coach coach{at,now};
            if(time>last){
                Trip was=trip(last,lane);
                if(was.distance!=now.distance){
                    Frame3 prev=pose(origin,was.distance,lane);
                    float rate=float(1./(time-last));
                    coach.delta=(at.p-prev.p)*rate;
                    coach.spin=(cross(prev.b.x,at.b.x)+cross(prev.b.y,at.b.y)+cross(prev.b.z,at.b.z))*(.5f*rate);
                }
            }
            emit(coach);
        }
    }
};

// The island, both ends of the haul line and the power frames below it
// are ordinary world geometry. Walkways join the tram street on the east.
struct Ropeway:Stonework {
    using Line=Siphon;
    static constexpr float deck=Line::deck,street=Borough::street;
    static constexpr float inner=3.406f,edge=10.361f;
    static constexpr V boardSize{6.758f,1.617f,.419f},legSize{.172f,4.481f,.164f};
    static V board(int k){return {0,deck+3.851f,k*-10.194f};}
    static V leg(int k,int side){return {side*2.968f,deck+2.136f,k*-9.841f};}
    void bridge(){
        Cell id=b.ch.id;
        int i=int(Line::head.z-id.z);
        int first=i? -4:-1,last=i==9?1:4;
        bool close=!b.broad();
        // Railheads follow the two wheelsets. The diagonal lattice
        // under them changes its roll continuously across parcel seams.
        auto station=[&](int k,int bank){
            return Line::pose(id,i*80.f+k*10.f,bank);
        };
        for(int lane:{-1,1}){
            Frame3 q=station(first,lane);
            for(int j=first+1;j<=last;++j){
                Frame3 p=q;
                q=station(j,lane);
                for(int k:{-1,1}){
                    V bearing={k*Line::flange,-Line::rail,0};
                    V a=p.point(bearing),c=q.point(bearing);
                    b.tube(a,c,.264f,Kind::Pipe,Bay);
                    if(close){
                        V foot={0,-Line::rail-2.271f,0};
                        V start=p.point(foot),end=q.point(foot);
                        if(k==1)b.tube(start,end,.434f,Kind::Pipe,Spine);
                        b.bar(a,start,.279f,.437f,Kind::Girder,Steam);
                        b.bar(a,end,.255f,.314f,Kind::Girder,Bay);
                    }
                }
                if(b.level<3){
                    V a=p.point({-2.764f,-Line::rail-.491f,0});
                    b.bar(a,a+p.b.x*5.528f,.528f,.638f,Kind::Girder,Spine,p.b.y);
                }
            }
        }
        if(i==0||i==9)return;
        auto f=Line::pose(id,i*80.f,1);
        f.p-=X*Line::gauge;
        V bottom=f.point({0,-Line::rail-3.311f,0});
        // Unequal pairs of tidal pylons. Load is taken at the cross bearer,
        // well below the suspended saloons.
        float deep=b.bottomAt(-141.f,bottom.z<0?-1:1,fabsf(bottom.z)+6.f);
        float top=bottom.y;
        for(float side:{1.f,-1.f}){
            V seat=bottom+f.b.x*(side*10.041f);
            V joint=bottom+f.b.x*(side*2.641f);
            V pier={bottom.x+side*3.756f,top-17.46f,bottom.z};
            b.bar(joint,seat,2.737f,2.297f,Kind::Girder,Spine,f.b.y);
            b.bar(pier,seat,2.039f,2.671f,Kind::Support,Bay);
            b.bar(pier,joint,3.12f,3.54f,Kind::Support,Bay);
            b.clad({pier.x,deep,pier.z},{5.543f,pier.y+.863f-deep,6.132f},i%3==0?F::Fired:F::Shale);
            if(b.level<3){
                V end={pier.x,pier.y-1.926f,pier.z};
                b.clad(end,{6.112f,2.842f,6.864f},F::Warm);
                b.bar(seat,joint+f.b.y*2.294f,1.869f,1.23f,Kind::Girder,Steam);
                V p=V{pier.x,deep,pier.z}+X*(side*3.328f);
                b.tube(p,{p.x,top-15.771f,p.z},.681f,Kind::Pipe,Steam);
            }
        }
        b.bar(bottom-f.b.x*9.926f,bottom+f.b.x*9.926f,2.269f,2.528f,Kind::Girder,Bay,f.b.y);
    }
    void landing(){
        Cell id=b.ch.id;
        int k=id==Line::head?1:-1;
        bool hot=k>0;
        b.ch.name=hot?"Brine Station":"Springhead";
        b.ch.hub=Line::island(k);
        F cap=hot?F::Fired:F::Tile;
        F face=hot?F::Warm:F::Stucco;
        slab(-inner,inner,-10.426f,10.426f,deck,1.274f,hot?F::Terrazzo:F::Tile);
        slab(-edge,edge,hot?10.426f:-20.514f,hot?20.514f:-10.426f,deck,1.267f,face);
        slab(edge,16.493f,-20.514f,31.672f,deck,1.374f,hot?F::Terrazzo:F::StoneCap);
        slab(-24.738f,-edge,-20.514f,20.514f,deck,1.349f,face);
        // Freight ramps and the passenger entrance both pass the machinery;
        // their winding drums sit behind the rail buffers.
        slab(34.682f,40,24.824f,31.672f,street,1.496f,F::Zinc);
        flight({34.682f,street,28.248f},{16.493f,deck,28.248f},6.848f,Z);
        if(!b.broad())b.railing({34.646f,street,24.975f},{16.538f,deck,24.975f});
        for(int side:{-1,1}){
            float x=side>0?13.245f:-15.148f;
            for(float z:{12.073f,-13.387f}){
                b.pier(x,z,-140.f,deck-1.397f,4.125f,4.641f);
                b.bar({x,deck-18.628f,z},{x,deck-2.237f,0},2.497f,1.846f,Kind::Girder,Steam);
            }
            b.bar({x,deck-2.093f,-20.173f},{x,deck-2.093f,side>0?31.581f:20.193f},3.71f,1.614f,Kind::Girder,Bay);
        }
        b.pier(37.513f,28.493f,-128.f,street-1.52f,4.387f,4.f);
        for(float x:{-13.328f,12.566f}){
            b.bar({x,deck-18.942f,k*12.531f},{0,deck-2.574f,k*12.468f},2.602f,2.196f,Kind::Support,Bay);
        }
        b.clad({0,-103.721f,0},{4.395f,deck+101.461f,5.881f},F::Basalt);
        b.bar({0,deck-2.116f,-10.113f},{0,deck-2.116f,10.783f},5.317f,1.747f,Kind::Girder,Bay);
        // The platform narrows into two bright ceramic bullnoses.
        if(b.level<3){
            for(int sign:{1,-1}){
                for(float x:{sign*(inner-.158f),sign*(edge+.158f)})
                    b.clad({x,deck,0},{.316f,.037f,20.647f},F::Straw);
                b.clad({sign*(inner-.126f),deck-.783f,0},{.315f,.597f,20.601f},cap);
            }
        }
        if(!b.broad()){
            b.ch.fittings.emplace_back(board(k),boardSize,Basis{},Kind::Signal);
            for(int side:{1,-1})
                b.ch.fittings.emplace_back(leg(k,side),legSize,Basis{},Kind::Support);
            b.railing({-inner+.132f,deck,-10.254f*k},{inner-.132f,deck,-10.254f*k},.92f);
            b.railing({-10.239f,deck,k*20.372f},{10.173f,deck,k*20.372f},.96f);
            b.railing({10.539f,deck,-20.326f},{16.336f,deck,-20.326f},.88f);
            b.railing({16.363f,deck,-19.936f},{16.363f,deck,hot?-13.238f:-11.549f},.91f);
            b.railing({10.523f,deck,20.768f},{10.523f,deck,31.526f},.91f);
        }
    }
    void approach(){
        bool spring=b.ch.id.z==Line::tail.z;
        b.ch.hub={-4,street,28.25f};
        b.ch.name=spring?"East Baths":"Weigh House";
        float end=40.f-Borough::avenueWidth(b.ch.id);
        slab(-40.f,end,24.824f,31.672f,street,1.269f,spring?F::Warm:F::Tile);
        for(float x:{-31.48f,-3.874f,24.62f}){
            b.pier(x,28.66f,-124.f,street-1.318f,4.512f,4.292f);
            for(float dir:{1.f,-1.f}){
                float offset=std::clamp(x+dir*13.378f,-39.76f,30.175f);
                b.bar({x,street-12.983f,28.223f},{offset,street-2.512f,28.223f},1.518f,1.886f,Kind::Support,Bay);
            }
        }
        b.bar({-39.967f,street-2.189f,28.255f},{end,street-2.189f,28.255f},3.026f,1.926f,Kind::Girder,Spine);
    }
    void make(){
        bridge();
        if(Line::terminal(b.ch.id))landing();
        else b.ch.name="The Siphon";
    }
};
} // namespace gs
