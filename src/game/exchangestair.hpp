#pragma once

namespace gs {
// A return stair fits between the workshops and the pavement. Both
// flights share the same sheltered landing at street level. The bridge
// on the inside meets the building at its own angle and elevation.
struct ExchangeStair {
    Fabric& b;
    const Road* quay;
    PublicStair& stair;
    static constexpr float street=Borough::street;
    static constexpr float run=7.239f,pad=3.426f,half=2.948f;
    static constexpr float lane=1.466f,width=2.853f;
    static constexpr unsigned trim=Side|Courtyard;
    float z,x,turn,end;
    V door,normal;

    V p(float d,float h,float side=0)const{return {x+turn*d,h,z+end*side};}
    void rail(V a,V c,float h=.911f){
        if(!b.broad()&&len2(c-a)>.136f)b.railing(a,c,h);
    }
    void deck(float d,float y,bool gate,bool bay){
        V q=p(d,y);
        b.unit(q-Y*.39f,{pad,.39f,2*half},Kind::Grate,trim);
        if(b.broad())return;
        float rim=d+(d>0?1:-1)*(pad*.5f-.157f);
        rail(p(rim,y,-half+.186f),p(rim,y,half-.186f),1.03f);
        for(float s:{-1.f,1.f}){
            if(s>0?gate:bay)continue;
            float edge=s*(half-.147f);
            rail(p(d-pad*.5f+.31f,y,edge),p(d+pad*.5f-.31f,y,edge),1.03f);
        }
    }
    void member(V a,V c){
        if(b.broad())b.plank(a,c,width,.52f);
        else if(a.y<c.y)b.steps(a,c,width);
        else b.steps(c,a,width);
        for(float s:{-1.f,1.f}){
            V v=Z*(s*(width*.5f-.121f));
            rail(a+v,c+v);
        }
    }
    // Each pair ends on the entrance side. Continue below the pavement
    // in the opposite lane so the two staircases never share a tread.
    void flights(float low,float high,std::vector<V>& guide){
        float rise=high-low;
        int n=2*std::max(1,int(ceilf(fabsf(rise)/8.041f)));
        for(int i=0;i<n;i++){
            float u=lerp(low,high,float(i)/n),v=lerp(low,high,float(i+1)/n);
            bool out=i%2==0;
            float s=(out?lane:-lane)*sign(rise);
            V a=p(pad*.5f+(out?0.f:run),u,s);
            V c=p(pad*.5f+(out?run:0.f),v,s);
            V along=X*(turn*(out?1.f:-1.f));
            member(a,c);
            guide.insert(guide.end(),{a-along*1.488f,a,c,c+along*1.488f});
            if(i<n-1)deck(out?run+pad:0,v,false,false);
        }
    }
    void bridge(V a,V c,V across,float span,std::vector<V>& guide){
        // Set out both edges from the two different building normals.
        // The end section sits flush on the sill, even at a rotated gate.
        Road path;
        path.half=span*.5f;path.thick=.55f;path.marks=trim;
        int n=std::clamp(int(ceilf(len(a-c)/2.77f)),3,9);
        for(int i=0;i<=n;i++){
            float t=float(i)/n;
            V u=norm(lerp(X,across,t));
            V v=lerp(a,c,t);
            path.points.push_back({v,{u,Y,cross(u,Y)}});
            if(!b.broad()&&i>0)for(float s:{-1.f,1.f}){
                auto edge=[&](int j){return path.points[j].point(s*(path.half-.118f),0);};
                V m=edge(i-1),q=edge(i);
                b.bar(m+Y*.96f,q+Y*.96f,.091f,.101f,Kind::Rail);
                b.bar(m+Y*.443f,q+Y*.443f,.069f,.072f,Kind::Rail,Under);
                if(i<n)b.unit(q,{.11f,.956f,.112f},Kind::Rail,Pylon);
            }
        }
        path.finish();
        b.ch.roads.push_back(std::move(path));
        guide.push_back(a);guide.push_back(c);
    }
    float ground(float here)const{
        if(!quay)return -1000;
        auto& sections=quay->points;
        for(size_t i=1;i<sections.size();i++){
            V a=sections[i-1].p,c=sections[i].p;
            if(here>=a.z&&here<=c.z)return lerp(a.y,c.y,(here-a.z)/(c.z-a.z));
        }
        return -1000;
    }
    // Keep the inside of the street open only at actual entrances.
    // The outside edge needs a balustrade when the next plot is water.
    void parapet(V a,V c,V up=Y){
        float length=len(c-a);
        if(length<.46f||b.far())return;
        V along=(c-a)/length;
        bool brick=b.land.place==Place::Kilns||b.land.place==Place::Habitats;
        float kerb=brick?.624f:.319f;
        b.bar(a+up*(kerb*.5f),c+up*(kerb*.5f),.263f,kerb,Kind::Parapet,brick?Steam:Side,up);
        b.bar(a+up*.972f,c+up*.972f,.119f,.126f,Kind::Rail,Lip,up);
        if(b.broad())return;
        int n=std::max(1,int(ceilf(length/4.311f)));
        for(int i=0;i<=n;i++){
            V base=lerp(a+along*.107f,c-along*.107f,float(i)/n);
            b.bar(base+up*(kerb-.023f),base+up*.933f,.138f,.13f,Kind::Rail,Lip|Pylon,up);
        }
        if(!brick)b.bar(a+up*.617f,c+up*.617f,.066f,.068f,Kind::Rail,Under,up);
    }
    void streets(){
        auto id=b.ch.id;
        float l=-40+Borough::avenueWidth(id-CX),r=40-Borough::avenueWidth(id);
        float front=-Borough::streetEdge(id,-1)+Borough::aisle(id,b.seed);
        float rear=Borough::streetEdge(id,1)-Borough::aisle(id+CZ,b.seed);
        for(int k:{-1,1}){
            float a=k<0?front:rear;
            V stop=Y*street+Z*(a+k*.188f);
            V from=stop+X*(l+.12f),until=stop+X*(r-.12f);
            if(k==end){
                // The street lights are spaced before the sloping lots
                // have chosen an entrance. Keep the whole gate clear.
                for(auto& post:b.ch.shapes)if(post.kind==Kind::Lamp&&
                        fabsf(post.c.z-a-k*.43f)<.021f&&fabsf(post.c.x-x)<2.51f)
                    post.c.x=x+(x<0?2.63f:-2.63f);
                parapet(from,stop+X*(x-2.138f));
                parapet(stop+X*(x+2.138f),until);
            }else parapet(from,until);
            float edge=k<0?l:r;
            V side=Y*street+X*(edge+.19f*k);
            // The tram platform, its kiosk and stairs own the centre bay.
            bool kiosk=k==1&&Land::thoroughfare(id.x)&&!imod(id.z,4)&&Borough::avenueWidth(id)>=6.f;
            if(kiosk){
                parapet(side+Z*(front+.18f),side+Z*5.77f);
                parapet(side+Z*20.78f,side+Z*(rear-.18f));
            }else parapet(side+Z*(front+.18f),side+Z*(rear-.18f));
            Cell next=id+Cell{0,0,k};
            if(Land::at(next,b.seed).empty&&!Tideglass::stop(next,b.seed)){
                float width=Borough::aisle(k>0?next:id,b.seed);
                V lip=Y*street+Z*(a+k*(width-.287f)),up=Y;
                if(Fold::turn(id,k)){
                    for(auto& strip:b.ch.roads)if((strip.marks&Avenue)&&
                       strip.points.back().p.z*k>0&&strip.half>=39.99f){
                        auto& tail=strip.points.back();
                        lip=tail.p-tail.b.z*.285f;up=tail.b.y;
                        break;
                    }
                }
                float low=Land::thoroughfare(id.x-1)?l:-39.91f;
                float high=Land::thoroughfare(id.x)?r:39.91f;
                parapet(lip+X*low,lip+X*high,up);
            }
            Cell neighbour=id+Cell{k,0,0};
            if(!Land::thoroughfare(k<0?id.x-1:id.x)&&Land::at(neighbour,b.seed).empty&&
               !Tideglass::stop(neighbour,b.seed)){
                V lip=Y*street+X*(k*39.81f);
                if(neighbour==Siphon::aqueduct&&!Land::at(neighbour-CX,b.seed).empty){
                    parapet(lip+Z*(front-.013f),lip+Z*(Siphon::wash-Siphon::promenade+.126f));
                    parapet(lip+Z*(Siphon::wash+Siphon::promenade-.126f),lip+Z*(rear+.013f));
                }else parapet(lip+Z*(front-.013f),lip+Z*(rear+.013f));
            }
        }
    }
    void gates(float low,float high,float spread){
        using F=Finish;
        Basis streetFace=Basis::along(Z*end);
        const auto& lot=b.land;
        bool water=lot.place==Place::Purifier;
        bool flats=lot.place==Place::Habitats;
        bool court=flats||lot.place==Place::Causeway;
        F accent=water?F::Glazed:flats?F::Wood:lot.place==Place::Substation?F::Indigo:F::Fired;
        float lip=half+.27f;
        auto frame=[&](V base,float w,float h,float depth,F skin){
            b.clad(base,{w,h,depth},skin);
        };
        if(!b.broad()){
            for(float s:{-1.f,1.f}){
                V toe=p(s*1.872f,street,lip);
                frame(toe,.323f,2.58f,.46f,accent);
                frame(toe,.539f,.738f,.683f,F::Basalt);
                frame(toe+Y*2.19f,.49f,.319f,.55f,F::Copper);
            }
            // A physical lintel carries the enamel board. Directions
            // are painted on the front facing the approaching runner.
            V name=p(0,street+2.482f,lip+.069f);
            frame(name,4.196f,.687f,.543f,F::CastIron);
            b.trim(Monument::Passage,name+streetFace.z*.285f,streetFace,.643f,
                   {4.097f,float(lot.place),float(lot.model)});
            float length=water?2.168f:court?2.46f:1.216f;
            V top=p(0,street+3.156f,lip+length*.35f);
            frame(top,4.629f,.16f,length,court?F::RedCanvas:water?F::Skylight:F::Zinc);
            frame(top+Z*(end*(length*.5f-.089f))-Y*.111f,4.7f,.255f,.226f,accent);
            for(float s:{-1.f,1.f}){
                V pivot=p(1.841f*s,street+2.444f,lip);
                b.bar(pivot,pivot+Y*.724f+streetFace.z*(length*.746f),.092f,.088f,Kind::Girder,Steam);
            }
        }
        if(!spread)return;
        // A weatherproof back for the street directory. Its coping
        // is flush with the shelter, with clear pavement for a wall step.
        if(high==street){
            float width=4.573f;
            V wall=p(spread*.548f,street-.197f,half+.385f);
            // Keep the pavement lights beside the map, clear of its
            // handhold and the space needed for a shoulder on either side.
            for(auto& post:b.ch.shapes)if(post.kind==Kind::Lamp&&
                    fabsf(post.c.z-wall.z)<.11f&&fabsf(post.c.x-wall.x)<width*.5f+.413f)
                post.c.x=wall.x+turn*3.184f;
            float y=street+PublicStair::rise;
            b.block(wall,{width,y-wall.y,.338f},Kind::Wall,Climb|Station,streetFace);
            stair.cover={p(spread*.5f,y),{(spread+pad+1.21f)*.5f,0,half+.215f},
                         p(spread*.548f,y,half+.554f),streetFace.z};
        }
        // A pierced screen on the return side, outside the guardrail.
        // Furnace stairs are open to shed heat. The water plant uses
        // blue glass to keep spray off its landings.
        float outer=spread+pad*.5f+.463f;
        float floor=low-.246f,span=high-floor+2.36f;
        int n=std::max(1,int(ceilf(span/5.796f)));
        float rise=span/n;
        for(int i=0;i<n;i++){
            float s=floor+i*rise;
            if(water||court){
                frame(p(outer,s+.065f),.273f,rise-.13f,4.916f,water?F::Clear:accent);
                frame(p(outer,s-.086f),.351f,.192f,5.37f,F::Copper);
                if(!b.broad()){
                    for(float d:{-.86f,.86f})
                        frame(p(outer+.144f,s,d),.173f,rise,.114f,F::Mullion);
                    if(water)frame(p(outer+.18f,s+rise*.668f),.162f,.163f,5.16f,F::Opal);
                    else for(int j=0;j<4;j++)
                        frame(p(outer+.185f,s+rise*.163f+j*.217f),.161f,.077f,4.764f,F::CastIron);
                }
            }else{
                float hand=i%2?-1.f:1.f;
                b.bar(p(outer,s,-hand*2.46f),p(outer,s+rise,hand*2.46f),.32f,.227f,Kind::Girder,Bay);
                if(!b.broad())b.tube(p(outer+.34f,s,1.746f),p(outer+.34f,s+rise,1.746f),.327f,Kind::Pipe,Steam);
            }
        }
        if(!b.broad()){
            for(float k:{-1.f,1.f}){
                float d=k<0?-pad*.5f-.134f:outer-.33f;
                for(float side:{-1.f,1.f})
                    frame(p(d,high+1.091f,side*(half-.46f)),.343f,1.916f,.387f,F::CastIron);
                frame(p(d,high+2.811f),.471f,.427f,2*half+.581f,F::Copper);
            }
        }
        float center=spread*.5f;
        float wide=spread+pad+1.21f;
        frame(p(center,high+3.207f),wide,.233f,2*half+.43f,water?F::Skylight:court?F::Plank:F::Zinc);
        for(float s:{-1.f,1.f})
            frame(p(center,high+2.913f,s*(half+.101f)),wide+.03f,.387f,.244f,accent);
    }
    void make(){
        door=b.door;
        normal=b.outward;
        end=sign(normal.z);
        int side=int(end);
        auto id=b.ch.id;
        float edge=Borough::streetEdge(id,side)-Borough::aisle(side<0?id:id+CZ,b.seed);
        z=end*(edge-half-.014f);
        float lo=-40+Borough::avenueWidth(id-CX)+.74f;
        float hi=40-Borough::avenueWidth(id)-.74f;
        float clear=run+1.5f*pad;
        x=std::clamp(door.x+normal.x*1.86f,lo+pad*.5f,hi-pad*.5f);
        turn=sign(fabsf(normal.x)<.084f?-x:normal.x);
        if(x+turn*clear<lo||x+turn*clear>hi)turn=-turn;
        V inside=p(0,street,-half);
        float gap=end*(inside.z-door.z);
        if(gap<1.42f)return;
        float store=door.y;
        if(fabsf(store-street)<std::max(3.42f,std::min(gap*.419f,5.31f)))store=street;
        float first=std::min(store,street);
        float apex=std::max(store,street);
        float landing=first;
        V exit{};
        if(quay&&fabsf(x-quay->points.front().p.x)<quay->half-2.16f){
            float top=ground(inside.z);
            for(float q:{z,z+half,z-half})top=std::max(top,ground(q));
            float limit=end<0?-quay->points.front().p.z:quay->points.back().p.z;
            float out=std::min(limit-1.488f,end*inside.z-4.26f);
            float target=ground(end*out);
            if(out>12.f&&target>-200){
                top=std::max(top,target)+.138f;
                if(first-top>4.28f&&edge<Fold::side(id,side,top)-.02f){
                    landing=top;
                    exit={x,target+.056f,end*out};
                }
            }
        }
        auto& upper=stair.up;
        auto& lower=stair.down;
        upper.push_back(p(0,street,half+1.869f));
        // Turn at the stringer on the near side. Walking through the
        // centre first would immediately double back across this landing.
        upper.push_back(p(0,street,store>street?lane:0.f));
        deck(0,street,true,store==street);
        if(store!=street){
            flights(street,store,upper);
            deck(0,store,false,true);
        }
        V across=norm(cross(Y,normal))*end;
        bridge(p(0,store,-half),door,across,2.91f,upper);
        if(landing!=first){
            if(store<street)lower=std::vector<V>(upper.begin(),upper.end()-2);
            else lower={upper[0],upper[1]};
            flights(first,landing,lower);
            deck(0,landing,false,true);
            bridge(p(0,landing,-half),exit,X,2.852f,lower);
        }
        float spread=first!=landing||apex!=first?run+pad:0.f;
        stair.xz=p(.5f*spread,.5f*(landing+apex));
        stair.radius={(pad+spread)*.5f+.293f,(apex-landing)*.5f+1.35f,half+.12f};
        streets();
        gates(landing,apex,spread);
        for(float d:{0.f,run+pad}){
            if(d>spread)break;
            for(float s:{-1.f,1.f}){
                V toe=p(d+(d>0?1:-1)*(pad*.5f+.134f),landing,(half-.46f)*s);
                float floor=ground(toe.z);
                float low=floor> -200?floor-.51f:std::max(b.land.footing,-95.f);
                float cap=apex+1.118f;
                b.unit({toe.x,low,toe.z},{.368f,cap-low,.476f},Kind::Girder,Steam);
                if(!b.broad()){
                    V head={toe.x,cap,toe.z};
                    b.bar(head-Y*1.682f,head-Y*3.57f+X*((d>0?-1.f:1.f)*turn*2.44f),.284f,.246f,Kind::Girder,Bay);
                }
            }
        }
    }
};
} // namespace gs
