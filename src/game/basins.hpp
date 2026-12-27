#pragma once


namespace gs {


// Reserve a strip for the eaves and the supply riser as well as the
// building. The same footprint works on a quay turned away from the grid.
// Buildings can still stack when their floors are at different heights.
struct BankLots {
    const Chunk& ch;
    bool vacant(V p,V r,Basis f={},bool shaftsOnly=false)const{
        auto touches=[&](V q,V half,Basis local){
            V d=q-p;
            if(fabsf(d.y)>=half.y+r.y)return false;
            auto separate=[&](V axis){
                float gap=fabsf(dot(axis,d))-dot(abs3(f.local(axis)),r);
                return gap>=dot(abs3(local.local(axis)),half);
            };
            return !(separate(f.x)||separate(f.z)||separate(local.x)||separate(local.z));
        };
        for(auto& lift:ch.lifts){
            // Include the headstock, the bearings below the lower stop
            // and the full return stroke of the weight on the back rail.
            V mid=lift.foot+lift.face.z*.86f+Y*(lift.rise*.5f+2.f);
            if(touches(mid,{2.32f,lift.rise*.5f+7.12f,3.18f},lift.face))return false;
        }
        if(auto& stair=ch.entrance;stair&&touches(stair.xz,stair.radius,{}))return false;
        if(shaftsOnly)return true;
        for(auto& s:ch.shapes){
            if(s.form!=Solid::Form::Box)continue;
            switch(s.kind){
                case Kind::Housing:case Kind::Store:case Kind::Workshop:
                    if(touches(s.c,s.r,s.b))return false;
                    break;
                default:break;
            }
        }
        return true;
    }
};

inline void Fabric::undercity(){
    Cell id=ch.id;
    Rng plan{ch.key+16474};
    float density=Catchment::activity(id,seed);
    bool nearHome=(id.z>=-1&&id.z<=1&&id.x>=-1&&id.x<=1);
    bool gap=density<.398f&&!nearHome;
    bool coast=land.place==Place::Causeway;
    float bottom=land.footing;
    float apron=std::min(at.y-11.f,Catchment::datum(id,seed));
    if(gap&&coast){
        if(len2(outward)>.8f)ExchangeStair{*this,nullptr,ch.entrance}.make();
        // The main leaves the cliff on pylons. Cross-bracing happens over
        // several stories, with no false ground visible through the cut.
        for(int sign:{-1,1}){
            V x=at+axis*sign*5.33f;
            V y=x+along*12.f;
            brace(x+along*7.f-Y*31.f,y-Y*11.f,1.6f);
            brace(x-along*7.f-Y*31.f,x-along*12.f-Y*11.f,1.6f);
            tube(x+along*7.f+Y*(bottom-x.y),x+along*7.f-Y*8.f,2.67f,Kind::Pipe,Steam);
        }
        return;
    }
    // The substructure follows the same curved datum as the streets.
    // Varying the breadth and floor elevation creates connected banks of
    // tenements below the raised streets, interrupted by tall, open slots.
    float weight=sat((density-.258f)/.277f);
    float half=gap?plan.range(16.43f,24.72f):lerp(24.5f,40.f,weight);
    if(nearHome)half=39.99f;
    float drift=std::clamp(at.x,half-40.f,40.f-half);
    int n=far()?2:broad()?4:8;
    Road plinth;
    plinth.half=half;
    plinth.thick=std::min(apron-bottom,128.f);
    plinth.marks=Block;
    plinth.batter=.73f+float(ch.key%103)*.0091f;
    float extent=nearHome?40.f:gap?21.42f:lerp(31.02f,40.f,weight);
    for(int k=0;k<=n;k++){
        float z=(2.f*k/n-1.f)*extent;
        Frame3 anchor=Fold::street(id,z,apron);
        plinth.points.push_back({anchor.p+X*drift,anchor.b});
    }
    plinth.finish();
    if(len2(outward)>.8f)ExchangeStair{*this,&plinth,ch.entrance}.make();
    ch.roads.push_back(std::move(plinth));

    if(ch.id==CX-CZ)return;
    bool town=land.place==Place::Street;
    // Houses at the waterline can be reached along the lower promenade.
    // Masts, façades and roofs climb in steps towards the service street.
    int count=gap?1:density<.54f?2:4;
    for(int i=0;i<count;i++){
        int side=i%2?1:-1;
        int end=i<2?-1:1;
        float w=plan.range(10.5f,18.4f);
        float depth=plan.range(11.4f,27.7f);
        float x=drift+side*(half-.5f*w+plan.range(-1.82f,2.93f));
        float z=end*(extent*.57f+plan.range(-5.2f,3.51f));
        float y=apron-5.43f;
        float top=std::min(-21.36f,apron+plan.range(5.f,27.f));
        float inset=plan.range(2.4f,4.07f);
        if(top-y<1.1f)continue;
        Basis front=Basis{}.turn(Y,plan.range(-.311f,.311f));
        float low=std::max(bottom+4.f,apron-50.8f);
        // Keep the corner address. Try either side of its cross street
        // and then a narrower plot before giving it back to the alley.
        float verge=Loom::ward(id-CX)?37.63f:39.93f;
        float bank=std::min(Fold::side(id,end,low),Fold::side(id,end,top+1.5f));
        V q{};
        auto locate=[&](){
            V reserve{.5f*w+1.413f,.5f*(top+1.61f-low),.5f*depth+.59f};
            V reach=abs3(front.x)*reserve.x+abs3(front.z)*reserve.z;
            float limit=bank-reach.z-.16f;
            if(limit<reach.z*.45f)return false;
            for(V d:{zero,Z*(end*5.63f),-Z*(end*6.2f),-X*(side*8.74f),
                    X*(side*7.14f),-X*(side*6.2f)+Z*(end*7.67f)}){
                q={std::clamp(x+d.x,reach.x-verge,39.93f-reach.x),y,
                   end*std::clamp((z+d.z)*end,reach.z*.45f,limit)};
                if(BankLots{ch}.vacant({q.x,low+reserve.y,q.z},reserve,front))return true;
            }
            return false;
        };
        if(!locate()){
            w*=.77f;depth*=.64f;
            if(!locate())continue;
        }
        x=q.x;z=q.z;
        V cap={x,top,z};
        block({x,low,z},{w,top-low,depth},i%2?Kind::Housing:Kind::Workshop,i==2?Steam:Spine,front);
        if(far())continue;
        block(cap-Y*.72f,{w+.82f,.68f,depth+.81f},Kind::Cornice,Steam,front);
        if(!broad()){
            block(cap-front.z*2.f,{w*.55f,1.19f,depth*.362f},Kind::Vent,Spine,front);
            V intake=q+front.x*(side*(w*.5f+.52f))-front.z*inset;
            tube(intake-Y*23.f,intake+Y*(top-y+.2f),.784f,Kind::Pipe,Steam);
        }
    }
    if(!town&&!gap){
        float anchor=land.place==Place::Switchworks?14.f:land.place==Place::Causeway?7.03f:16.f;
        float s=land.model%2?1.f:-1.f;
        float verge=at.x+s*(anchor+3.4f);
        if(fabsf(verge)>27.f)verge=s*26.92f;
        float top=std::min(at.y-1.64f,-21.2f);
        // The stair towers bring shafts and cross braces down to the bank.
        float span=top-apron+3.5f;
        // Fit the stair tower against the service floor. Keep a passage
        // past the lift and its counterweight.
        float base=apron-3.5f;
        auto fits=[&](float x,float height){
            return BankLots{ch}.vacant({x,base+.5f*height,at.z},{3.067f,.5f*height+.347f,7.41f});
        };
        if(span<=3)return;
        if(!fits(verge,span)){
            float outer=std::clamp(verge+s*6.9f,-35.34f,35.34f);
            if(fits(outer,span))verge=outer;
            else{
                verge=outer;
                while(span>4&&!fits(verge,span))span-=3.38f;
                if(span<=4)return;
                top=base+span;
            }
        }
        block({verge,base,at.z},{4.8f,span,13.8f},Kind::Store,Climb);
        V anchorPoint=at+X*(s*(anchor-2.f))-Y*1.4f;
        if(BankLots{ch}.vacant((anchorPoint+V{verge,top-6.f,at.z})*.5f,
                {.5f*fabsf(anchorPoint.x-verge)+1.15f,.5f*fabsf(top-6.f-anchorPoint.y)+1.15f,1.16f},{},true))
            brace({verge,top-6.f,at.z},anchorPoint,1.98f);
        if(!broad()&&span>6){
            float x=verge+s*4.61f;
            V b={x,apron,at.z};
            if(fabsf(x)<30&&fabsf(at.z)<6.f&&BankLots{ch}.vacant(b+Y*(span*.5f),{2.27f,span*.5f+5.88f,2.65f},{},true)){
                blower(b+Y*.23f,1.96f,std::min(60.f,at.y-apron+6.f));
                for(int k:{-1,1}){
                    V p=b-X*s*2.f+Z*(k*2.f);
                    tube(p-Y*3.f,p+Y*(top-apron+.46f),.16f,Kind::Pipe,Steam);
                }
            }
        }
    }
}


inline void Fabric::bank(){
    // The riverbanks collect workshops under the high streets. Their
    // fronts face along the quay rather than the survey axes.
    Cell id=ch.id;
    if(land.place==Place::Street||land.place==Place::Causeway)return;
    bool housing=land.place==Place::Habitats;
    bool low=land.place==Place::Purifier;
    float density=Catchment::activity(id,seed);
    if(density<.404f||(!housing&&!low&&density<.507f))return;
    Rng pick{ch.key+372};
    float apron=Catchment::datum(id,seed);
    for(int edge:{-1,1}){
        bool nearWall=Catchment::cut(id+(edge>0?CX:-CX),seed);
        if(!nearWall&&!housing&&pick.chance(.42f))continue;
        // Each wing opens towards a cross street. Offset and turn the wing
        // to follow the lot, so the remaining spaces are courts and alleys.
        float x=float(edge)*pick.range(22.f,24.22f);
        float side=(at.z*edge>0.f?-1.f:1.f)*edge;
        float z=side*pick.range(17.6f,24.72f);
        float size=std::min(std::abs(x-at.x),std::abs(z-at.z));
        if(size<17.7f)continue;
        if(stackService(id,land)&&len2(reject(cage(land)-V{x,0,z},Y))<sq(17.f))continue;
        float angle=-land.angle*.48f+pick.range(-.21f,.24f);
        Basis b=Basis{}.turn(Y,angle);
        float w=pick.range(7.73f,11.54f);
        float depth=pick.range(12.6f,19.45f);
        float grade=heightCap({x,0,z},.5f*depth+.51f);
        float crest=std::min(grade,at.y+(housing?pick.range(3.f,27.f):pick.range(-7.f,9.f)));
        float crown=std::max(-18.3f,crest);
        float y=std::max(apron-18.f,-74.f);
        V foot={x,y,z};
        float height=crown;
        if(housing&&nearWall&&grade-crown>16.f)height+=(grade-crown)*.86f;
        float halfRise=.5f*(height+3.681f-y);
        if(!BankLots{ch}.vacant(foot+Y*halfRise,{.5f*w+.834f,halfRise,.5f*depth+.787f},b))continue;
        block(foot,{w,crown-y,depth},housing?Kind::Housing:Kind::Store,Bay,b);
        if(housing&&nearWall&&grade-crown>16.f){
            float upper=(grade-crown)*.86f;
            block({x,crown,z},{w*.8f,upper,depth*.68f},Kind::Housing,Relief,b);
            crown+=upper;
        }
        if(far())continue;
        block({x,crown-.61f,z},{w+.74f,.53f,depth+.72f},Kind::Cornice,Steam,b);
        if(!broad()){
            V rim={x,crown,z};
            block(rim+b.z*(depth*.19f),{w*.47f,3.28f,depth*.345f},Kind::Cabin,Shop,b);
            V fan=rim-b.z*(depth*.28f);
            tube(fan,fan+Y*1.04f,1.48f,Kind::Tank,Reverse);
        }
    }
}

} // namespace gs
