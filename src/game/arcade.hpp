#pragma once
#include "saltcut.hpp"

namespace gs {

// A station occupies both sides of a real tram line. A neighbouring
// market street can continue across either boundary. All banks use the
// same heights and curvature, even when streamed at different resolutions.
struct Concourse {
    enum Trade { Citrus,Water,Spices,Foundry };
    enum Cover { Nave,Sawtooth,Tenement,Court };
    Cell centre{};
    u64 key=0;
    int bank=0,bay=0;
    Trade trade=Citrus;
    Cover roof=Nave;
    float deck=0,arch=0,rise=0,walk=0,arm=0;
    int sign=1;
    explicit operator bool()const{return bank!=0;}
    bool first()const{return centre==Cell{0,0,-4};}
    bool locks()const{return centre==Cell{0,0,4};}
    static bool room(Cell line,u64 seed){
        if(line.x==0&&line.z>=-3&&line.z<=2)return false;
        if(line.x==0&&line.z>=-10&&line.z<=-7)return false;
        if(SaltCut::measure(line,seed))return false;
        for(Cell c:{line,line+CX}){
            if(Weir::landing(c,seed)||Weir::claims(c,seed)||Borough::yard(c,seed))return false;
            if(Catchment::cut(c,seed))return false;
        }
        return true;
    }
    static Concourse plan(Cell cell,u64 seed){
        int bank=imod(cell.x,5);
        if(bank>1||cell.y)return {};
        int offset=imod(cell.z+1,4)-1;
        if(offset==2)return {};
        Cell line=cell-Cell{bank,0,0};
        Cell root=line-Cell{0,0,offset};
        u64 key=hashCell(root,seed+392713);
        bool first=root==Cell{0,0,-4},locks=root==Cell{0,0,4};
        if(!first&&!locks&&key%13<4)return {};
        if(!room(root,seed))return {};
        if(offset){
            if(!room(line,seed))return {};
            if(!first&&!locks&&hashCell(line,seed+1463)%11<5)return {};
        }
        Rng r{key+1963};
        Trade industry=first?Citrus:locks?Water:Trade(r.pick(4));
        float street=first?3.182f:locks?1.67f:r.range(-.43f,5.23f);
        float promenade=r.range(9.31f,11.28f);
        if(industry==Water)promenade=6.523f;
        Rng bay{hashCell(line,key)};
        Cover type=Cover(bay.pick(4));
        if(first)type=offset?Court:Nave;
        if(locks)type=offset==0?Sawtooth:offset<0?Tenement:Court;
        if(!offset&&type==Court)type=Cover(bay.pick(3));
        float high=street+bay.range(17.47f,24.25f);
        float arc=bay.range(12.12f,22.06f);
        int approach=first?-1:locks?1:(key&16)?-1:1;
        return {root,key,bank?1:-1,offset,industry,type,street,high,arc,promenade,
            bay.range(14.9f,17.17f),bank?-approach:approach};
    }
    const char* name()const{
        if(first())return "Orange Market";
        if(locks())return "East Cistern";
        static constexpr const char* names[][5]={
            {"The Groves","Sun Market","Citron Row","High Gardens","Quince Hill"},
            {"River Gate","North Basin","Old Harbour","Cold Springs","Slate Wharf"},
            {"The Bourse","Pepper Steps","Saffron Quay","Spice House","Tea Exchange"},
            {"Steam Works","Forge Hill","Brass Yard","Copper Row","The Furnaces"}
        };
        return names[trade][(key>>27)%5];
    }
};

struct Arcade:Stonework {
    Concourse c;
    static constexpr float ground=Borough::street,gate=18.117f,end=25.48f;
    static constexpr float railWidth=6.582f,stair=18.484f,balcony=21.575f,sill=30.948f;
    float x(float u)const{return (u-40)*c.bank;}
    V side()const{return X*c.bank;}
    V at(float u,float y,float z)const{return {x(u),y,z};}
    Frame3 face(float u,float y,float z,V n)const{return {at(u,y,z),Basis::along(n)};}
    bool near()const{return !b.broad();}
    bool far()const{return b.level>=3;}
    float width()const{return Borough::avenueWidth(b.ch.id-Cell{c.bank>0,0,0});}
    float bend()const{return (c.bank>0?1.f:-1.f)*float(c.sign);}
    float depth(float height,float z)const{
        return Fold::side(b.ch.id,z>0?1:-1,height);
    }
    void block(float u,float v,float a,float d,float low,float high,F ink){
        b.clad(at(.5f*(u+v),low,.5f*(a+d)),{fabsf(v-u),high-low,fabsf(d-a)},ink);
    }
    void deck(float u,float v,float a,float d,float y,float thick,F ink){
        block(u,v,a,d,y-thick,y,ink);
    }
    void beam(V p,V q,float w,float h,F ink,V head=Y){
        b.box(.5f*(p+q),{w,h,len(q-p)},Kind::Cladding,unsigned(ink),Basis::along(q-p,head));
    }
    void glow(V p,V size,bool cool=false,Basis axes={}){
        b.box(p,size,Kind::Lamp,Shelter|Branch|(cool?Reverse:Plain),axes);
    }
    unsigned pavingMarks()const{
        return Laundry|Shelter|(c.trade==Concourse::Water?Intake:
            c.trade==Concourse::Spices?Shop:c.trade==Concourse::Foundry?Drum:Plain);
    }
    bool goes(int s)const{
        auto next=Concourse::plan(b.ch.id+Cell{0,0,s},b.seed);
        return next&&next.centre==c.centre;
    }
    // A pair of tangent fillets meet on the plane midway between two
    // survey blocks. The pedestrian span sits higher than the tram and
    // therefore needs its own radius on the inside of a bend.
    void connect(int s){
        if(!goes(s))return;
        Road path;
        path.half=railWidth*.5f;path.thick=.86f;
        path.marks=pavingMarks();
        int bend=Fold::turn(b.ch.id,s);
        auto grade=Fold::grade(b.ch.id,s);
        float width=depth(c.deck,float(s))-end;
        float r=bend?width/grade.ratio:0;
        int steps=bend?(far()?4:10):4;
        for(int i=0;i<=steps;i++){
            float t=i/float(steps),a=t*fabsf(grade.theta)*.5f;
            float z=end+(bend?r*sinf(a):width*t);
            float h=c.deck+2.f*bend*r*sq(sinf(a*.5f));
            path.points.push_back({at(c.walk,h,s*z),Basis::along(Z*s).turn(X,-s*bend*a)});
        }
        path.finish();
        if(!far())for(float k:{-1.f,1.f}){
            float out=k*(path.half-.193f);
            // Cut the girder on the same bisector as the road. A box
            // squared off to the chord overlaps its neighbour on a bend.
            Road girder,rail;
            girder.half=.255f;girder.thick=.593f;
            rail.half=.0535f;rail.thick=.161f;
            // The thinner handrail needs the same mitre as the girder.
            // End caps at the district boundary would share a plane.
            if(near())for(int i=0;i<=steps;i+=2){
                const auto &section=path.points[i];
                rail.points.push_back({section.point(out,.9585f),section.b});
            }
            for(const auto& section:path.points)
                girder.points.push_back({section.point(out,-.8235f),section.b});
            for(int i=0;i<steps;i++){
                auto& p=path.points[i];
                girder.walls(i,[&](V a,V q,V r,V tail,int wall){
                    if(wall!=4||!i)quad(a,q,r,tail,F::Copper);
                });
                if(near()&&i%2==0){
                    V post=p.point(out,0);
                    beam(post,post+p.b.y*1.171f,.214f,.186f,F::Wood,p.b.x);
                    glow(post+p.b.y*1.325f,{.211f,.326f,.192f},c.trade==Concourse::Water,p.b);
                    rail.walls(i/2,[&](V a,V q,V r,V tail,int wall){
                        if(wall!=4||!i)quad(a,q,r,tail,F::CastIron);
                    });
                }
            }
        }
        b.ch.roads.push_back(std::move(path));
    }
    float lead()const{return (float(int((c.key>>33)%5)-2)*1.22f+c.bay*.31f)*c.bank;}
    // Cut through the pavement for the paddles. The tram slab, the
    // running stair and the suspended lane keep their full width.
    bool intake()const{
        return c.trade==Concourse::Water&&!c.bay&&c.bank==(c.locks()||c.key%2?-1:1);
    }
    void inlet(F pavement){
        float r=.5f*(c.deck-ground);
        V axle=at(Noria::pivot,c.deck-r+Noria::offset-.5f*Noria::tray.y,0);
        b.ch.wheels.push_back({axle,r,c.bank,c.sign,(u32(b.ch.key)&0xffffff00u)|128u});
        constexpr float lip=9.679f,wall=15.337f,reach=6.017f;
        float mid=.5f*(lip+wall);
        deck(width(),lip,-end,end,ground,1.373f,pavement);
        deck(wall,sill,-end,end,ground,1.373f,pavement);
        for(float k:{-1.f,1.f})
            deck(lip,wall,k*reach,k*end,ground,1.373f,pavement);
        b.box(at(mid,ground+Noria::water-.66f,0),{wall-lip,1.32f,2*reach},Kind::Channel);
        for(float k:{-1.f,1.f}){
            V top=at(14.929f,axle.y,0),post=at(14.929f,ground-2.44f,k*4.375f);
            beam(top,post,.586f,.972f,F::CastIron);
            V leg=at(14.917f,c.deck-1.13f,k*5.478f);
            beam(top,leg,.584f,.664f,F::Copper);
            if(far())continue;
            beam(at(lip+.031f,ground-.032f,k*(reach+.136f)),
                 at(wall-.027f,ground-.032f,k*(reach+.136f)),.236f,.117f,F::Copper);
            b.tube(at(14.915f,c.deck-.481f,k*5.519f),at(14.915f,ground-7.61f,k*5.519f),
                   .282f,Kind::Pipe,Steam);
            if(!near())continue;
            for(int i=0;i<=4;i++){
                V p=at(14.915f,ground+1.188f+r*.422f*i,k*5.519f);
                b.tube(p-Y*.12f,p+Y*.12f,.361f,Kind::Pipe,Reverse);
            }
        }
        b.tube(axle-side()*.336f,axle+side()*1.131f,1.053f,Kind::Power,Intake);
        // The cups tip across the rim into a pair of return pipes.
        deck(14.519f,15.296f,-5.84f,5.84f,c.deck-.344f,.316f,F::Zinc);
        for(float u:{14.562f,15.259f})block(u-.049f,u+.049f,-5.812f,5.812f,c.deck-.349f,c.deck+.061f,F::Copper);
        b.box(at(14.912f,c.deck-.248f,0),{.671f,.227f,11.427f},Kind::Channel);
        if(near())for(float k:{-1.f,1.f}){
            glow(at(9.473f,ground+.041f,k*4.94f),{.368f,.081f,1.967f},true);
            glow(at(9.21f,c.deck-.224f,k*3.369f),{.686f,.124f,1.728f},true);
        }
    }
    void marketBanister(V bottom,V top){
        // A second rail separates the porters' narrow flight from
        // the public stairs. Leave the gallery landing unobstructed.
        V across=-side()*1.37f;
        V level=top+across,end=bottom+across;
        V offset=Y*.951f;
        V cap=Basis::along(end-level).y*.058f;
        constexpr unsigned tag=StairRail::tag;
        auto& rail=b.ch.handrails.emplace_back();
        rail.foot=level;
        rail.street=end;
        // Keep a waypoint at every third post. Otherwise the tram
        // platform below gets closer than either end of the long rail.
        for(int k=0;k<=5;k++)rail.crown.push_back(lerp(level,end,k/5.f)+offset);
        b.bar(level+offset-cap,end+offset-cap,.127f,.116f,Kind::Rail,tag);
        b.bar(level+Y*.411f,end+Y*.411f,.067f,.065f,Kind::Rail,tag|Under);
        for(int k=0;k<=15;k++){
            V post=lerp(level,end,k/15.f);
            b.unit(post-Y*.102f,{.122f,.973f,.114f},Kind::Rail,tag|Pylon);
        }
    }
    void streets(){
        const float h=c.deck;
        Rng r{b.ch.key+1372};
        F paving=c.trade==Concourse::Water?F::Shale:c.trade==Concourse::Foundry?F::Zinc:
                 c.trade==Concourse::Spices?F::Plank:F::Terrazzo;
        if(intake())inlet(paving);
        else deck(width(),sill,-end,end,ground,1.373f,paving);
        b.ch.hub=at(stair,ground,-c.sign*(gate+3.23f));
        for(float s:{-1.f,1.f}){
            // A crossing is either continuous across the rails or ends in
            // a balcony. The two banks make that decision from one address.
            bool bridge=(s==(c.first()?-1.f:c.key%2?1.f:-1.f))||c.roof==Concourse::Tenement;
            float first=bridge?0:c.walk-railWidth*.5f;
            deck(first,sill,s*gate,s*end,h,.86f,paving);
            connect(int(s));
            V pier=at(balcony+.939f,ground,s*23.978f);
            b.clad(pier,{1.826f,h-ground-.86f,1.767f},F::Fired);
            V abut=at(sill,ground,s*23.98f);
            beam(pier+Y*2.42f,abut+Y*(h-ground-1.224f),.686f,.642f,F::Copper);
            if(!far()){
                beam(at(first,h-1.208f,s*22.373f),at(sill,h-1.208f,s*22.373f),1.461f,.771f,F::Wood);
                beam(at(balcony,h-1.42f,s*22.373f),at(balcony*.56f,h-1.42f,s*22.373f),1.524f,.852f,F::Copper);
                beam(at(balcony+.879f,ground+5.18f,s*23.53f),at(4.78f,h-1.326f,s*22.418f),1.091f,.973f,F::Glazed);
                if(!bridge)beam(at(first,h-1.289f,s*22.42f),at(11.23f,h-1.346f,s*22.42f),1.068f,1.011f,F::Copper);
            }
            if(!near())continue;
            bool through=goes(int(s));
            if(!bridge)b.railing(at(first+.19f,h,s*(gate+.26f)),at(first+.19f,h,s*(end-.34f)),.863f);
            if(!through)b.railing(at(first+.37f,h,s*(end-.257f)),at(stair+1.524f,h,s*(end-.257f)),.864f);
            else if(bridge)b.railing(at(.162f,h,s*(end-.221f)),at(c.walk-railWidth*.5f-.214f,h,s*(end-.221f)),.883f);
            for(float u:{24.507f,28.741f})
                glow(at(u,h-1.431f,s*19.63f),{2.217f,.33f,.417f},s<0);
        }
        deck(balcony,sill,-gate,gate,h,.86f,paving);
        // The grocery stalls sit over a loading street. Each side has a
        // stair of its own, one rising in each direction of travel.
        V bottom=at(stair,ground,-gate*c.sign);
        V top=at(stair,h,gate*c.sign);
        float stepWidth=2.f*(balcony-stair)-.048f;
        if(c.bay&&r.chance(.65f)){
            V a=at(stair,ground,-11.46f*c.sign);
            V d=at(stair,h,11.46f*c.sign);
            b.sweep(bottom,a,d,top,stepWidth,.893f,pavingMarks(),0,far()?7:18);
            // Keep the outer rail continuous through the last turn.
            // Between this ramp and the balcony is a full-height drop.
            if(!far()){
                V offset=-side()*(stepWidth*.5f-.131f);
                auto& run=b.ch.roads.back().points;
                for(size_t i=0;i<run.size();i++){
                    V p=run[i].p+offset;
                    b.unit(p,{.134f,.876f,.14f},Kind::Rail,Pylon);
                    if(i==0)continue;
                    V a=run[i-1].p+offset;
                    b.bar(a+Y*.876f,p+Y*.876f,.105f,.115f,Kind::Rail);
                    b.bar(a+Y*.377f,p+Y*.377f,.067f,.065f,Kind::Rail,Under);
                }
            }
        }else{
            flight(bottom,top,stepWidth,-side());
            if(near()&&c.first()&&!c.bay&&c.bank<0)marketBanister(bottom,top);
        }
        // Both ends must be square to the landing, including on the
        // banked span. Offset and slope both vanish at the abutments.
        auto& walk=b.ch.roads.emplace_back();
        walk.half=railWidth*.5f;walk.thick=intake()?.173f:.86f;walk.marks=pavingMarks();
        int n=far()?8:20;
        float rise=r.range(-1.249f,2.447f);
        float drift=std::min(11.717f-c.walk,lead());
        if(c.trade==Concourse::Water)drift=std::clamp(drift,-1.834f,1.834f);
        if(intake())rise=drift=0;
        for(int j=0;j<=n;j++){
            float t=float(j)/n;
            float a=sq(sinf(pi*t)),slope=pi*sinf(tau*t);
            V v=norm(Z*(2*gate)+(side()*drift+Y*rise)*slope);
            V p=at(c.walk+drift*a,h+rise*a,lerp(-gate,gate,t));
            walk.points.push_back({p,Basis::along(v,intake()?Y:rotate(Y,v,.091f*a*c.bank))});
        }
        walk.finish();
        if(far())return;
        for(float k:{-1.f,1.f}){
            float out=k*(walk.half-.272f);
            for(int j=0;j<20;j++){
                auto a=walk.points[j],q=walk.points[j+1];
                if(intake()){
                    // Cantilever a thin steel lip over the boarding side.
                    // A deep edge girder would pass right in front of a
                    // rider's face on the last part of the ascent.
                    if(j==0){
                        float u=c.walk+k*1.285f;
                        block(u-.214f,u+.214f,-gate,gate,h-1.349f,h-.173f,F::CastIron);
                        block(u-.317f,u+.317f,-gate,gate,h-1.417f,h-1.298f,F::Copper);
                    }
                    if(j%3==1&&near()){
                        V rib=at(c.walk,h,lerp(-gate,gate,(j+.5f)/20));
                        beam(rib+side()*(k*1.259f)-Y*1.178f,rib+side()*(k*2.831f)-Y*.266f,.223f,.259f,F::Copper);
                    }
                }else beam(a.point(out,-1.31f),q.point(out,-1.31f),.53f,.91f,F::Wood);
                if(j%4!=0||!near())continue;
                if((j==8||((j==12||j==4)&&intake()))&&k==c.bank)continue;
                V f=a.point(out,0),v=walk.points[j+3].point(out,0);
                b.railing(f,v,.849f);
                glow(f+a.b.y*.916f,{.139f,.154f,.156f},k==c.bank,a.b);
            }
        }
        if(near()){
            // The inboard rail is also a high launch onto the stairs.
            b.railing(at(balcony+.098f,h,-12.37f*c.sign),at(balcony+.098f,h,6.27f*c.sign),.814f);
        }
    }
    void station(){
        if(c.bay||far())return;
        // The counterweight sits up in a truss, above the elevated arcade
        // and clear of both the footbridge and the pantographs.
        constexpr float radius=3.674f;
        float y=c.deck+11.772f;
        for(float s:{-1.f,1.f}){
            float z=s*22.83f;
            V p=at(0,y,z);
            if(c.bank<0){
                b.tube(p-Z*.693f,p+Z*.693f,radius,Kind::Power,Intake);
                b.prop(Monument::Roundel,p,{},radius);
            }
            V anchor=at(30.671f,y+.107f,z);
            beam(at(radius-.23f,y,z),anchor,.861f,.918f,F::CastIron);
            beam(at(radius-.21f,y+1.526f,z),anchor+Y*1.478f,.519f,.427f,F::Copper);
            beam(anchor-Y*5.419f,at(22.667f,y-.194f,z),.71f,.824f,F::Wood);
            if(!near())continue;
            for(int i=0;i<9;i++){
                float u=radius+2.99f*i;
                V a=at(u,y+.228f,z),d=at(u+1.495f,y+1.518f,z);
                beam(a,d,.251f,.188f,F::CastIron);
                beam(d,a+side()*2.99f,.251f,.188f,F::CastIron);
            }
            if(c.roof==Concourse::Nave){
                V crown=at(0,c.arch-.894f,z);
                beam(crown+side()*1.08f,p+Y*3.187f+side()*1.08f,.339f,.266f,F::Wood,side());
                beam(crown+side()*12.717f,p+Y*1.411f+side()*7.98f,.316f,.316f,F::Copper);
            }
        }
    }
    void bazaarShades(){
        if(c.trade!=Concourse::Spices)return;
        // The heavy woven sunshades are tied off to the masonry on
        // both banks. The collision and the printed weave share the sag.
        Rng r{c.key+u64(c.bay+2)*52961};
        for(int row:{-2,-1,1,2}){
            float bolt=std::abs(row)==1?6.163f:18.125f;
            float z=row<0?-bolt:bolt;
            bool outside=bolt>12.f;
            float half=outside?r.range(3.063f,3.672f):r.range(3.434f,4.077f);
            float hem=c.deck+(outside?r.range(9.876f,11.267f):r.range(13.745f,14.43f));
            float sag=r.range(2.682f,4.383f);
            F tint=F(unsigned(F::RedCanvas)+r.pick(4));
            int n=far()?5:10,d=far()?2:4;
            struct Knot{V at;Pigment print;};
            auto tie=[&](int i,int j,float gap){
                float t=float(i)/n,v=float(j)/d;
                float u=sill*t;
                float h=hem-sag*(1-t*t)+gap-.641f*(1-t)*sinf(pi*v);
                return Knot{at(u,h,z+(v*2-1)*half),Pigment::make(v,t)};
            };
            auto stitch=[&](Knot a,Knot p,Knot d){
                b.ch.washes.push_back({b.ch.shapes.size(),{a.print,p.print,d.print}});
                facet(a.at,p.at,d.at,tint);
            };
            for(float sign:{1.f,-1.f}){
                float gap=sign*.051f;
                for(int j=0;j<d;j++){
                    Knot low=tie(0,j,gap),high=tie(0,j+1,gap);
                    for(int i=1;i<=n;i++){
                        Knot next=tie(i,j,gap),up=tie(i,j+1,gap);
                        if(c.bank==sign){stitch(low,high,up);stitch(up,next,low);}
                        else{stitch(low,next,up);stitch(up,high,low);}
                        low=next;high=up;
                    }
                }
            }
            if(outside){
                // The framers use these flights to take in the canvas.
                // Finish flush with the tensioned edge and leave the
                // loading lane outside the stair clear for the cart.
                float s=row<0?-1.f:1.f,u=23.258f,t=u/sill;
                // Leave room for the hem under the nosing. A projecting
                // edge here made the shoe step up twice onto one tread.
                float lip=hem-sag*(1.f-t*t)+.112f;
                V a=at(u,c.deck,s*.781f),tip=at(u,lip,z-s*(half+.091f));
                flight(a,tip,2.714f,side());
                for(float f:{.329f,.691f,.939f}){
                    V seat=lerp(a,tip,f);
                    b.clad({seat.x,c.deck,seat.z},{.775f,seat.y-c.deck-.789f,.811f},F::Wood);
                }
                beam(tip-Y*1.18f,at(sill,lip-.484f,z-s*half),.626f,.831f,F::Copper);
            }
            if(far())continue;
            beam(tie(n,0,0).at,tie(n,d,0).at,.46f,.392f,F::Wood);
            for(int j:{0,d}){
                V pin=tie(n,j,0).at;
                beam(pin-side()*.347f,pin+side()*.744f,.581f,.73f,F::Copper);
                for(int i=0;i<n;i++){
                    V a=tie(i,j,0).at,q=tie(i+1,j,0).at;
                    float tuck=outside&&j==(row<0?d:0)?.085f:0.f;
                    beam(a-Y*tuck,q-Y*tuck,.183f,.181f,F::Wood);
                    if(!near()||(i+row)%2==0)continue;
                    V root=.5f*(a+q),weight=root-Y*.896f;
                    b.tube(root,weight,.043f,Kind::Pipe,Branch);
                    b.prop(Monument::Lantern,weight,{},.872f,{0,float(c.trade),0});
                }
            }
        }
    }
    void lamps(float across,float top,float length,float radius){
        for(int i=-1;i<=1;i++){
            float z=i*12.495f;
            float drop=length+(i!=0?1.013f:0.f);
            V core=at(across,top-drop,z);
            b.tube(core+Y*(radius*.371f),core+Y*drop,.073f,Kind::Pipe);
            b.tube(core-Y*(radius*.391f),core+Y*(radius*.363f),radius*.278f,Kind::Power,Intake);
            b.prop(Monument::Lantern,core,{},radius,{0,float(c.trade),0});
            if(i==0){
                for(float s:{-1.f,1.f}){
                    V bracket=core+Y*(radius*.816f);
                    beam(bracket,at(across+s*2.19f,top-.23f,z),.139f,.151f,F::Copper);
                }
            }
        }
    }
    void arcade(){
        constexpr float lintel=5.719f;
        float ceiling=c.arch;
        F coat=c.trade==Concourse::Foundry?F::CastIron:c.trade==Concourse::Water?F::Glazed:F::Fired;
        for(float s:{-1.f,1.f}){
            block(sill,sill+4.767f,s*lintel,s*end,ground,ceiling,coat);
            V pillar=at(sill-.821f,ground,s*19.868f);
            b.clad(pillar,{1.857f,ceiling-ground+.417f,1.972f},F::Wood);
        }
        deck(sill,sill+4.767f,-lintel,lintel,c.deck,.86f,F::Warm);
        deck(sill,sill+4.767f,-lintel,lintel,ground,1.373f,F::Warm);
        // Columns go all the way down to a second street below the rails.
        for(float s:{-1.f,1.f}){
            float low=b.bottomAt(-144.73f,int(s),end);
            block(sill,sill+4.767f,s*lintel,s*end,low,ground,F::Basalt);
            float pier=b.bottomAt(-191.14f,int(s),14.61f);
            block(23.367f,26.989f,s*9.824f,s*14.57f,pier,ground-1.373f,F::Basalt);
            beam(at(24.38f,ground-1.861f,s*12.51f),at(width(),ground-1.861f,s*12.51f),1.229f,.986f,F::Wood);
        }
        station();bazaarShades();
        if(c.roof==Concourse::Court)return;
        // Two pitched boxes would protrude through the centre line and
        // leave overlapping end faces. Sweep a closed section instead.
        float radius=sill+1.782f;
        auto roof=[&](float t,float inset){
            if(c.roof==Concourse::Sawtooth)
                return at(radius*t,ceiling+c.rise*(.681f-.452f*t+.313f*sinf(tau*t))-inset,0);
            if(c.roof==Concourse::Tenement)
                return at(radius*t,ceiling+4.73f*(1.f-t)-inset,0);
            float angle=t*pi*.5f;
            return at((radius-inset)*sinf(angle),ceiling+(c.rise-inset)*cosf(angle),0);
        };
        int panels=c.roof==Concourse::Tenement?2:far()?6:!near()?10:18;
        auto arch=[&](float z,float half,float outer,float inner,F surface,F trim){
            V shift=Z*z,d=Z*(half*c.bank);
            V a=roof(0,outer)+shift,l=roof(0,inner)+shift;
            for(int j=1;j<=panels;j++){
                V q=roof(float(j)/panels,outer)+shift,r=roof(float(j)/panels,inner)+shift;
                quad(a-d,a+d,q+d,q-d,surface);
                quad(l+d,l-d,r-d,r+d,surface);
                quad(a+d,l+d,r+d,q+d,trim);
                quad(a-d,q-d,r-d,l-d,trim);
                a=q;l=r;
            }
            quad(a-d,a+d,l+d,l-d,trim);
        };
        arch(0,end,0,.574f,c.roof==Concourse::Nave?F::Skylight:coat,F::CastIron);
        if(!far()){
            for(int k=-2;k<=2;k++){
                float z=12.495f*k;
                arch(z,.369f,.541f,1.684f,F::CastIron,F::Copper);
                if(near())arch(z,.526f,1.531f,1.821f,F::Copper,F::CastIron);
            }
        }
        if(c.roof==Concourse::Nave){
            // A fanlight spans each gable. Its mouldings share the same
            // ellipse and spring line as the glass panels behind them.
            for(float s:{-1.f,1.f}){
                float z=24.861f*s,level=ceiling-1.073f;
                V a=roof(0,.948f)+Z*z;
                V o=at(0,level,z);
                beam(o,at(sill,level,z),.846f,.873f,F::Copper);
                for(int j=1;j<=panels;j++){
                    V next=roof(float(j)/panels,.948f)+Z*z;
                    V delta=-Z*(.185f*c.bank);
                    facet(o+delta,a+delta,next+delta,F::Skylight);
                    facet(o-delta,next-delta,a-delta,F::Skylight);
                    float t=float(j)/panels;
                    auto spoke=[&](float fraction){
                        return lerp(o,roof(fraction,.948f)+Z*z,.263f);
                    };
                    V from=spoke(float(j-1)/panels),to=spoke(t);
                    if(!far()&&j%2==1)beam(to,next,.263f,.568f,F::CastIron,Z);
                    if(!far()){
                        // Mitre the curved opening at each ray instead of
                        // overlapping rectangular ends around its hub.
                        V f=lerp(o,from,1.124f),g=lerp(o,to,1.124f);
                        V near=-Z*(.362f*c.bank);
                        quad(from+near,f+near,g+near,to+near,F::Copper);
                        quad(from-near,to-near,g-near,f-near,F::Copper);
                        quad(from+near,to+near,to-near,from-near,F::CastIron);
                        quad(f-near,g-near,g+near,f+near,F::CastIron);
                    }
                    a=next;
                }
                if(!far())beam(lerp(o,a,.003f),a,.672f,1.124f,F::CastIron,Z);
            }
        }
        if(near()){
            // The hooks land in the deep ribs, even under a sawtooth roof.
            float reach=c.roof==Concourse::Nave?.331f:.358f;
            V hook=roof(reach,1.357f);
            lamps(fabsf(hook.x-x(0)),hook.y,hook.y-c.deck-12.75f,3.718f);
        }
        if(c.roof!=Concourse::Nave)
            block(sill,sill+4.21f,-end,end,ceiling,roof(1,0).y+.613f,F::Glazed);
        if(c.bank>0)return;
        V mid=at(0,ground-2.47f,0);
        float height=ceiling+c.rise*(c.roof==Concourse::Tenement?.19f:.75f)-mid.y;
        V colour=c.trade==Concourse::Citrus?V{.38f,.19f,.116f}:c.trade==Concourse::Water?
                 V{.084f,.228f,.304f}:c.trade==Concourse::Spices?V{.337f,.223f,.141f}:V{.157f,.134f,.188f};
        b.ch.halls.push_back({mid+Y*(height*.5f),{36.634f,height*.5f,end+.72f},colour,.889f,
                              at(0,ground,0),0,false,false,1+int(c.trade)});
    }
    void make(){
        b.ch.name=c.name();
        streets();arcade();
    }
};
} // namespace gs
