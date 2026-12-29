
#pragma once
namespace gs {

// The west flight turns away from the roof before it dives between two
// buildings. Roll the outside railing round that corner and ease both
// changes of pitch at the landing so there is one uninterrupted crown.
inline void westFlight(Borough& b,V top,V bend,V next,V bottom){
    auto& rail=b.ch.handrails.emplace_back();
    auto& line=rail.crown;
    rail.foot={-11.271f,top.y,-9.205f};
    rail.street=bottom;
    line.push_back(rail.foot+Y*1.152f);
    V a={-13.408f,top.y+.891f,-9.443f};
    V d=top+Y*.962f+(bend-top)*(1.394f/(bend.z-top.z));
    V c=d-norm(bend-top)*1.314f;
    V p=a+norm(a-line.front())*1.421f;
    for(int i=0;i<=7;i++){
        float t=float(i)/7;
        line.push_back(lerp(lerp(lerp(a,p,t),lerp(p,c,t),t),
                            lerp(lerp(p,c,t),lerp(c,d,t),t),t));
    }
    V grade=(bend-top)/(bend.z-top.z);
    constexpr float round=1.032f;
    V rise=Y*.962f;
    line.push_back(bend+rise-grade*round);
    line.push_back(bend+rise-Y*(grade.y*round*.25f));
    line.push_back((bend+next)*.5f+rise);
    line.push_back(next+rise+Y*(grade.y*round*.25f));
    line.push_back(next+rise+grade*round);
    line.push_back(bottom+rise);
    constexpr unsigned tag=StairRail::tag;
    auto post=[&](V q){
        float drop=std::clamp(q.z-top.z,0.f,bend.z-top.z)+std::max(0.f,q.z-next.z);
        float base=top.y+grade.y*drop;
        b.unit({q.x,base-.071f,q.z},{.119f,q.y-base-.004f,.114f},Kind::Rail,tag|Pylon);
    };
    post(line[0]);
    for(size_t i=1;i<line.size();i++){
        V u=line[i-1],v=line[i];
        V n=Basis::along(v-u).y;
        b.bar(u-n*.058f,v-n*.058f,.119f,.116f,Kind::Rail,tag);
        b.bar(u-Y*.526f,v-Y*.526f,.062f,.067f,Kind::Rail,tag|Under);
        int count=std::max(1,int(ceilf(len(v-u)/2.746f)));
        for(int k=1;k<count;k++)post(lerp(u,v,float(k)/count));
        if(i==1||i==4||i==8||i==10||i==12||i+1==line.size())post(v);
    }
}

inline void Borough::access(){
    constexpr float walk=street+.13f;
    // Open stairs use actual risers for contact and a smooth envelope for
    // the legs. The landings are bolted into the corresponding party wall.
    auto flight=[&](float x,float z,float upper,float reach,float edge,float wd,float sign){
        float h=upper-walk;
        float d=h*1.51f;
        V top{x,upper,z};
        V finish=top+Z*(1.46f*sign);
        V bottom=top-Z*(sign*(d+2.24f))-Y*h;
        V drift=(top-bottom-Z*(2.24f*sign))*.5f;
        V post=bottom+drift;
        V resume=post+Z*(2.24f*sign);
        bool open=home&&sign<0;
        if(open){
            // A runner turning back to the store needs a full tread
            // between the inside stringer and the curved top rail.
            top.z+=1.096f;
            float left=x-wd*.5f,right=-13.2f;
            clad({(left+right)*.5f,upper-.337f,(top.z-9.5f)*.5f},{right-left,.337f,top.z+9.5f},Finish::Wood);
        }
        steps(bottom,post,wd);
        steps(resume,top,wd);
        plank(post,resume,wd,.36f,Kind::Grate,Side);
        float left=std::min(reach,edge),right=std::max(reach,edge);
        if(!open)volume(left,right,z,z+2.92f*sign,upper-.38f,upper,Kind::Grate,Side);
        float railSide=gs::sign(edge-x);
        V hand=X*((wd*.5f-.099f)*railSide);
        if(!broad()){
            if(open)westFlight(*this,top+hand,resume+hand,post+hand,bottom+hand);
            else{
                railing(bottom+hand,post+hand,.88f);
                if(!home)railing(post+hand,resume+hand,.88f);
                railing(resume+hand,top+hand,.88f);
                railing(top+hand,top+hand+Z*(2.92f*sign),.88f);
            }
            V inner=post+Z*(1.12f*sign);
            for(V q:{inner,finish}){
                column(q.x,q.z,walk,q.y-.29f,.21f,.27f,Spine);
                bar(q-Y*1.72f,q+hand-Y*.28f,.128f,.148f,Kind::Support);
            }
            for(V q:{bottom,post,resume,top})bar(q-hand-Y*.235f,q+hand-Y*.235f,.21f,.22f,Kind::Support);
        }
    };
    if(home){
        // Retain a through walk to the upper baths behind the rolled end.
        clad({-11.0875f,-.342f,-12.586f},{4.225f,.342f,1.828f},Finish::Wood);
        clad({-15.3375f,-.337f,-13.138f},{4.28f,.337f,.732f},Finish::Wood);
        if(!broad()){
            railing({-17.449f,0,-13.393f},{-9.109f,0,-13.393f},.917f);
            railing({-9.109f,0,-13.393f},{-9.109f,0,-11.517f},.917f);
            bar({-8.98f,-.444f,-13.127f},{-17.48f,-.444f,-13.127f},.309f,.33f,Kind::Girder);
            for(float x:{-9.454f,-12.808f})
                bar({x,-1.947f,-11.318f},{x,-.424f,-13.122f},.199f,.188f);
        }
        flight(-14.69f,-9.46f,0,-13.15f,-15.84f,2.28f,-1);
        flight(14.61f,15.25f,3.42f,15.86f,13.59f,1.98f,1);
        if(broad())return;
        // The air exchange has a real blower on the alley floor and an
        // open throat all the way up to a high landing on the baths.
        blower({12.92f,walk+.29f,-23.62f},1.998f,19.29f);
        box({12.92f,walk+.14f,-23.62f},{4.13f,.28f,4.13f},Kind::Plate,Spine);
        for(float d:{-1.f,1.f}){
            tube({15.36f,walk,-23.62f+d*2.22f},{15.36f,3.12f,-23.62f+d*2.22f},.228f,Kind::Pipe,Steam);
        }
        return;
    }
    if(yard(ch.id,seed)){
        auto h=worker(ch.id,seed);
        flight(-29.61f,-18.7f,h.rise-.29f,-28.46f,-30.65f,1.96f,-1);
        flight(29.61f,16.6f,h.rise+2.98f,28.43f,30.65f,1.93f,1);
        return;
    }
    for(int k:{-1,1}){
        const float x=k>0?40-avenueWidth(ch.id)-1.08f:-40+avenueWidth(ch.id-CX)+1.08f;
        float edge=x+k*.984f;
        int end=(ch.key&8192)?k:-k;
        float mount=0,side=0,upper=0;
        float best=-1.e9f;
        for(auto &lot:ch.shapes){
            if(lot.kind!=Kind::Workshop&&lot.kind!=Kind::Housing&&lot.kind!=Kind::Store)continue;
            float height=lot.c.y+lot.bound.y;
            if(lot.c.x*k<1.f||lot.c.y>1.f||height>10.f||height< -10.4f)continue;
            float target=lot.c.x+k*lot.bound.x;
            if(fabsf(target-x)>5.4f)continue;
            float z=lot.c.z+end*(lot.bound.z-3.65f);
            float foot=z-end*((height-walk)*1.51f+2.24f);
            if(fabsf(foot)>31.4f||end*z<best)continue;
            best=end*z;mount=z;upper=height;side=target;
        }
        if(best>0)flight(x,mount,upper,side,edge,1.91f,end);
    }
}

inline bool Borough::clearance(V p,V extent,size_t skip)const{
    if(p.x+extent.x>39.86f||p.x-extent.x< -39.86f||fabsf(p.z)+extent.z>34.85f)return false;
    auto touches=[&](V c,V r){
        V d=abs3(c-p)-r-extent;
        return std::max({d.x,d.y,d.z})<-.008f;
    };
    for(size_t i=0;i<ch.shapes.size();i++){
        auto &s=ch.shapes[i];
        if(i!=skip&&touches(s.c,s.bound))return false;
    }
    for(const auto &r:ch.roads)if(touches(r.center,r.extent))return false;
    for(auto &f:ch.fields){
        V d=p-f.at;
        if(d.y+extent.y>0&&d.y-extent.y<f.height&&len2(reject(d,Y))<sq(f.radius+std::max(extent.x,extent.z)))return false;
    }
    for(const auto& lift:ch.lifts){
        V cavity{2.1f,.5f*lift.rise+4.f,3.96f};
        if(touches(lift.foot+Y*(.5f*lift.rise),abs3(lift.face.x)*cavity.x+Y*cavity.y+abs3(lift.face.z)*cavity.z))return false;
    }
    for(const auto& chain:ch.sorters){
        auto guard=chain.boundary();
        if(touches(guard.c,guard.bound))return false;
    }
    if(ch.activeFreight&&touches({0,0,0},{14,22,25.8f}))return false;
    return true;
}

inline void Borough::facades(){
    const size_t initial=ch.shapes.size();
    Rng pick{hash64(ch.key+7431)};
    for(size_t i=0;i<initial;i++){
        const Solid s=ch.shapes[i];
        bool homes=s.kind==Kind::Housing;
        bool shops=s.kind==Kind::Store&&(s.key&Shop);
        bool mill=s.kind==Kind::Workshop;
        if((!homes&&!shops&&!mill)||s.c.y+ s.r.y<street+.05f)continue;
        if(s.r.y<1.4f)continue;
        for(int face=0;face<4;face++){
            V normal=face==0?s.b.z:face==1?s.b.x:face==2?-s.b.z:-s.b.x;
            V x=cross(Y,normal);
            float w=face%2?s.r.z:s.r.x;
            if(w<1.91f)continue;
            V center=s.c+normal*(face%2?s.r.x:s.r.z);
            V side=abs3(x),forward=abs3(normal);
            if(shops){
                // Projected shop fronts sit between columns on the public
                // pavement. No shop or equipment is stamped through a wall.
                int count=std::max(1,int(2.f*w/5.28f));
                float pitch=(2.f*w-.26f)/count;
                for(int j=0;j<count;++j){
                    V at=center-Y*s.r.y+x*((j-.5f*(count-1))*pitch);
                    unsigned trade=pick.pick(13);
                    V half=Y*1.88f+side*(.5f*pitch-.04f)+forward*.336f;
                    if(!clearance(at+Y*1.89f+normal*.347f,half,i))continue;
                    unit(at+normal*.091f,{pitch-.08f,3.74f,.182f},Kind::Shopfront,trade,normal);
                    if(pick.chance(.56f)){
                        // Fabric or a folded shutter projects over the stall.
                        V awning=at+normal*.87f+Y*2.84f;
                        V half=Y*.289f+side*(.5f*pitch-.09f)+forward*.68f;
                        if(clearance(awning,half,i)){
                            unsigned fabric=trade%4==1?Steam:trade%4==3?Shop:Plain;
                            box(awning,{pitch-.21f,.135f,1.48f},Kind::Awning,fabric|Shelter,Basis::along(normal).turn(x,.214f));
                        }
                    }
                    if(pick.chance(.44f)){
                        V shelf=at+x*(pitch*.255f)+normal*.651f;
                        if(clearance(shelf+Y*.54f,side*1.01f+Y*.53f+forward*.446f,i)){
                            unit(shelf,{1.92f,.86f,.84f},Kind::Counter,Shop,normal);
                            if(pick.chance())unit(shelf+Y*.86f+x*.51f,{.61f,.51f,.56f},Kind::Load,trade&1?Steam:Plain,normal);
                        }
                    }
                }
                continue;
            }
            int height=int(s.r.y*2.f/(homes?3.23f:4.48f));
            if(height<2)continue;
            bool bay=homes&&pick.chance(.4f);
            bool duct=mill&&pick.chance(.76f);
            int rows=int(std::clamp(w/6.f,1.f,3.f));
            for(int k=0;k<rows;k++){
                float margin=std::min(2.18f,w*.51f);
                float left=-(w-margin),right=-left;
                float slot=lerp(left,right,(k+pick.range(.15f,.85f))/rows);
                bool down=duct&&k==0;
                if(down){
                    V centerLine=center+x*slot+normal*.29f;
                    V dy=Y*(s.r.y-.64f);
                    if(clearance(centerLine,Y*(s.r.y-.61f)+(forward+side)*.247f,i)){
                        tube(centerLine-dy,centerLine+dy,.216f,Kind::Pipe,Steam);
                        bar(centerLine+dy,centerLine+dy-normal*.321f,.51f,.52f,Kind::Support,Bay);
                        bar(centerLine-dy,centerLine-dy-normal*.321f,.51f,.52f,Kind::Support,Bay);
                    }
                    continue;
                }
                int step=height>9?3:1;
                for(int j=1;j<height;j+=step){
                    if(!bay&&!pick.chance(homes?.58f:.42f))continue;
                    bool balcony=homes&&!bay&&pick.chance(.63f);
                    float depth=bay?.86f:balcony?1.16f:.63f;
                    float span=std::min(margin*1.86f,bay?2.92f:balcony?3.82f:1.54f);
                    float h=bay?2.48f:balcony?1.31f:.74f;
                    V origin=center+Y*(s.r.y-j*(homes?3.23f:4.48f))+normal*(depth*.5f)+x*slot;
                    V half=side*(span*.5f)+forward*(depth*.5f)+Y*(h*.5f);
                    if(!clearance(origin+Y*half.y,half,i))continue;
                    if(bay){
                        unit(origin,{span,h,depth},Kind::Hatch,Overlook|Bay,normal);
                    }else if(balcony){
                        unit(origin,{span,.172f,depth},Kind::Awning,Overlook,normal);
                        V front=origin+normal*(depth*.5f-.048f)+Y*.172f;
                        unit(front,{span,.83f,.089f},Kind::Parapet,pick.chance(.35f)?Laundry:Plain,normal);
                        for(float sign:{-1.f,1.f})
                            unit(origin+x*(sign*(span*.5f-.05f))+Y*.172f,{.092f,.83f,depth},Kind::Parapet,Plain,normal);
                    }else{
                        unit(origin,{span,h,depth},Kind::Vent,Bay,normal);
                    }
                }
            }
        }
    }
}

} // namespace gs
