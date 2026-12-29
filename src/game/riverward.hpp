#pragma once
#include "weir.hpp"

namespace gs {

// Each catchment has its own trades, building heights and pattern of
// occupied banks. The channel bends around the dry part of each yard.
// A worker can follow the water right through, or cross the unloading
// floor. Surface generation and the route survey share these dimensions.
struct RiverWard {
    enum Trade { Wild, Fish, Vats, Paper, Nursery, Granary, Filter };
    enum Crossing { Counter, Shutter, Raceway };
    Trade trade=Wild;
    Crossing crossing=Counter;
    float mid=0,half=0,shift=0,bed=0,bank=1,divert=0,deck=0,gap=0;
    int bays=0,storeys=0;
    u64 key=0;
    static constexpr float line=-55,apron=12.4f,toe=21.65f,join=29.f;
    static constexpr float sluice=-2.12f,runner=sluice+.472f;
    static constexpr float railSide=1.346f,head=11.83f,tail=20.72f,seat=.935f;
    float drop()const{return (deck+.21f)*((tail-apron)/(toe-apron));}
    explicit operator bool()const{return trade!=Wild;}
    static RiverWard plan(const Weir& w,u64 seed,int band){
        RiverWard a;
        if(band<Weir::arcs||band>=Weir::arcs+Weir::vertical)return a;
        float first=w.end(band),last=w.end(band+1);
        a.mid=.5f*(first+last);
        a.half=.5f*(last-first);
        if(a.half<33.f)return a;
        // Draw without replacement so the rooflines differ even within
        // one valley. Preserve stretches of wet meadow between the works.
        Rng order{hashCell(w.foot,seed+217459)};
        Trade queue[]={Fish,Vats,Paper,Nursery,Granary,Filter,Wild,Wild};
        for(int i=7;i>0;--i)std::swap(queue[i],queue[order.pick(i+1)]);
        int i=band-Weir::arcs;
        a.trade=queue[i];
        if(!a)return a;
        a.key=hashCell(w.tile(band,-1),seed+83311);
        Rng r{a.key};
        a.crossing=a.trade==Fish||a.trade==Paper?Counter:
                   a.trade==Vats||a.trade==Granary?Shutter:Raceway;
        a.shift=r.range(-3.41f,3.41f);
        a.bed=r.range(-1.81f,1.63f);
        a.bank=r.side();
        a.divert=r.range(10.95f,12.53f);
        a.deck=r.range(1.69f,2.373f);
        a.bays=r.integer(3,6);
        a.storeys=r.integer(2,5);
        a.gap=a.trade==Filter?r.range(4.646f,4.938f):r.range(1.81f,2.49f);
        return a;
    }
    float blend(float s)const{return ease(half,23.4f,fabsf(s-mid));}
    float arm(float t)const{return divert*ease(join,11.2f,fabsf(t));}
    float channel(float s,float u,float natural)const{
        float d=u-line;
        float pull=ease(34.f,5.f,fabsf(d));
        return lerp(natural,u+pull*(shift+bank*arm(s-mid)),blend(s)*ease(63.f,32.f,fabsf(d)));
    }
    float floor(float s,float u,float natural)const{
        float d=fabsf(u-line);
        float rim=.612f*ease(5.f,12.f,d);
        if(crossing==Raceway)rim*=ease(gap+4.63f,gap+8.611f,fabsf(s-mid));
        if(trade==Vats)rim*=ease(8.93f,14.f,fabsf(s-mid));
        if(trade==Fish)rim*=1.f-ease(15.71f,10.58f,fabsf((mid-s)*bank-5.3f))*ease(13.f,8.4f,d);
        return lerp(natural,bed+rim,blend(s)*ease(47.f,22.f,d));
    }
    bool mooring(float s,float u)const{
        float t=(mid-s)*bank,d=(u-line)*bank;
        return d<0&&((trade==Fish&&t>-3.f&&t<14.8f&&d>-8.35f)||
                    (trade==Vats&&fabsf(t)<8.4f&&d>-9.31f));
    }
    // X points to the bypass channel. Local Z reverses when the wharf
    // is on the other bank. Earth, stairs and hand contacts remain in
    // a right-handed frame on both halves of a folded city.
    Frame3 frame(const Weir& w)const{
        auto f=w.surface(mid,line+shift,bed);
        f.b.x*=bank;f.b.z*=bank;
        return f;
    }
};

// The old ropewalk follows the dry lip of the valley. A long, nearly
// straight run of open floor is needed to lay strands out for twisting.
// Its level changes at the packing floors, away from the working lengths.
struct Ropewalk {
    enum Use { Stoop, Reel, Slip, Laundry, Bridge, Drying, Lamps, Garden };
    enum Opening { Clear, Well, Beam, Bench };
    static constexpr float walk=-94.56f,rim=-88.f,base=2.26f;
    static constexpr float pad=14.82f,landing=6.315f,halfWidth=2.573f;
    static constexpr float shelf=5.13f,centre=3.153f;
    int bay=0;
    float mid=0,half=0,low=0,high=0,hall=0;
    float cut=0,hole=0;
    unsigned pattern=0;
    Use use=Stoop;
    Opening opening=Clear;
    u64 key=0;
    static bool built(const Weir& w){
        return w.mast()/Weir::vertical>66.2f;
    }
    static float terrace(const Weir& w,float s){
        return built(w)?ease(w.shoulder()-39.f,w.shoulder(),std::min(s,w.length()-s)):0.f;
    }
    static bool on(const Weir& w,int row){
        return row>=Weir::arcs&&row<Weir::arcs+Weir::vertical&&built(w);
    }
    static Ropewalk plan(const Weir& w,u64 seed,int row){
        int i=row-Weir::arcs;
        Ropewalk a;
        if(!on(w,row))return a;
        a.bay=i;
        float start=w.end(row),end=w.end(row+1);
        a.mid=.5f*(end+start);
        a.half=.5f*(end-start);
        a.key=hashCell(w.tile(row,-1),seed+251233);
        Rng order{hashCell(w.foot,seed+7167)};
        // Keep the two public spans well apart. Rotate the trades on
        // either side, including the open stretches between the sheds.
        Use trades[]={Stoop,Reel,Slip,Laundry,Bridge,Drying,Lamps,Garden};
        for(int j=7;j>0;--j)std::swap(trades[j],trades[order.pick(j+1)]);
        int first=1+order.pick(2),last=5+order.pick(2);
        auto seat=[&](Use t,int k){
            for(int j=0;j<8;j++)if(trades[j]==t){std::swap(trades[j],trades[k]);break;}
        };
        seat(Bridge,first);
        seat(Lamps,last);
        a.use=trades[i];
        a.opening=a.use==Slip||a.use==Drying?Well:a.use==Reel?Beam:
                  a.use==Laundry||a.use==Stoop?Bench:Clear;
        auto boundary=[&](int k){
            if(k==0||k==Weir::vertical)return base+.103f;
            Rng blocks{hashCell(w.tile(Weir::arcs+k,-1),seed+3917)};
            if(k==first||k==last)return blocks.range(14.41f,16.563f);
            return blocks.range(8.185f,12.16f);
        };
        a.low=boundary(i);
        a.high=boundary(i+1);
        Rng details{a.key};
        a.pattern=details.pick(4);
        a.hall=details.range(8.41f,14.12f);
        if(i==0||i==7)a.hall=std::min(a.hall,8.87f);
        a.cut=details.range(-4.28f,4.28f);
        a.hole=details.range(1.854f,2.435f);
        return a;
    }
    // In patch space +Z leads back to the lower landing.
    float level(float z)const{
        float ramp=sat((fabsf(z)-pad)/(half-landing-pad));
        return lerp(hall,z>0?low:high,ramp);
    }
    static int row(const Weir& w,float s){
        int i=int((s-w.shoulder())*Weir::vertical/w.mast());
        return std::clamp(i,0,Weir::vertical-1)+Weir::arcs;
    }
    Frame3 floor(const Weir& w,float s,float lift=0)const{
        return w.surface(s,walk,level(mid-s)+lift);
    }
    float localX()const{return walk+Weir::across;}
    bool span()const{return use==Bridge||use==Lamps;}
    float reach()const{return mid-half+centre;}
    const char* name()const{
        constexpr const char* titles[]={"Ropers' Court","Cable Loft","The Slip","Washhouse",
                                     "Twine Exchange","Drying Green","Lamplighters","The Trellis"};
        return titles[int(use)];
    }
};
} // namespace gs
