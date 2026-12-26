#pragma once


namespace gs {

struct Catchment {
    static float field(i64 col,i64 row,int width,int height,u64 seed){
        auto sample=[&](int i,int j){
            return Rng{hashCell({floorDiv(col,width)+i,0,floorDiv(row,height)+j},seed)}.uniform();
        };
        float u=smooth(float(imod(col,width))/width),v=smooth(float(imod(row,height))/height);
        return lerp(lerp(sample(0,0),sample(1,0),u),lerp(sample(0,1),sample(1,1),u),v);
    }
    static float activity(Cell id,u64 seed){
        // Broad catchments cut out the inhabited islands. A narrower
        // tributary leaves irregular notches along each waterfront.
        i64 x=2*id.x-1,z=2*id.z+7;
        float n=field(x,z,9,7,seed+81)*.64f+field(x+z/3,z,4,5,seed+192)*.36f;
        if(id.z>-18&&id.z<0){
            float d=float(id.x)+1.84f*sinf(float(id.z)*.502f);
            float side=ease(.15f,2.63f,fabsf(d));
            n=lerp(n,.154f+.66f*side,.72f*ease(-1.f,-6.f,float(id.z))*ease(-18.f,-13.f,float(id.z)));
        }
        return n;
    }
    static float datum(Cell id,u64 seed){
        float t=field(id.x*2+1,id.z*2-1,4,7,seed+128);
        return -33.21f-25.92f*t;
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
    float extent=gap?21.42f:lerp(31.02f,40.f,weight);
    for(int k=0;k<=n;k++){
        float z=(2.f*k/n-1.f)*extent;
        Frame3 anchor=Fold::street(id,z,apron);
        plinth.points.push_back({anchor.p+X*drift,anchor.b});
    }
    plinth.finish();
    ch.roads.push_back(std::move(plinth));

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
        V q={x,y,z};
        V cap={x,top,z};
        Basis front=Basis{}.turn(Y,plan.range(-.311f,.311f));
        float low=std::max(bottom+4.f,apron-50.8f);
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

} // namespace gs
