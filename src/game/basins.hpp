#pragma once


namespace gs {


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
        // Project the turned block and its projecting intake onto the lot.
        // Adjacent roofs can share a water level, never a patch of paving.
        V reach=abs3(front.x)*(.5f*w+1.38f)+abs3(front.z)*(.5f*depth+.496f);
        float verge=Loom::ward(id-CX)?37.63f:39.93f;
        x=std::clamp(x,reach.x-verge,39.93f-reach.x);
        float bank=std::min(Fold::side(id,end,low),Fold::side(id,end,top+1.5f));
        z=end*std::max(0.f,std::min(fabsf(z),bank-reach.z-.16f));
        V q={x,y,z};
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
        if(span>3){
            block({verge,apron-3.5f,at.z},{4.8f,span,13.8f},Kind::Store,Climb);
            brace({verge,top-6.f,at.z},at+X*(s*(anchor-2.f))-Y*1.4f,1.98f);
        }
        if(!broad()&&span>6){
            float x=verge+s*4.61f;
            V b={x,apron,at.z};
            if(fabsf(x)<30&&fabsf(at.z)<6.f){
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
