#pragma once
namespace gs {

// Both handrails follow the survey of the deck. Keep the crown of each
// rail separate from its stringers so a runner can slide over the posts.
struct Footbridge {
    static constexpr unsigned spanTag=Main|Branch,shadeTag=Shelter|Branch;
    static bool fixture(const Solid& s){
        return (s.kind==Kind::Rail||s.kind==Kind::Girder||s.kind==Kind::Pipe)&&
               (s.key&spanTag)==spanTag;
    }
    static unsigned use(Place a,Place b,u64 pattern,float length){
        auto links=[&](Place p){return a==p||b==p;};
        if(links(Place::Switchworks))return Station;
        if(links(Place::Causeway)||length>46.f)return Drum;
        if(links(Place::Street))return Shop;
        if(links(Place::Habitats)&&pattern%3!=0)return Overlook;
        return Steam;
    }

    Planner& plan;
    const Road& road;
    V landing;
    unsigned useMark;
    u64 key;
    float length;

    V up(int i)const{return norm(lerp(Y,landing,float(i)/(road.points.size()-1)));}
    void build(bool overhead){
        const auto& path=road.points;
        int end=int(path.size())-1;
        constexpr int maxParts=84;
        std::array<int,maxParts+1> posts{};
        int intervals=0;
        float spacing=useMark==Drum?3.53f:useMark==Shop?2.69f:3.11f;
        for(int i=1;i<=end;++i){
            auto& a=path[posts[intervals]];
            if(i==end||len2(path[i].p-a.p)>sq(spacing-.48f)||dot(a.b.x,path[i].b.x)<.987f)
                posts[++intervals]=i;
        }
        if(intervals>2&&len2(path[posts[intervals-1]].p-path.back().p)<sq(1.07f))
            posts[--intervals]=end;
        int first=1,last=intervals-1;
        while(first<last&&len2(path[posts[first]].p-path.front().p)<sq(3.39f))++first;
        while(last>first&&len2(path[posts[last]].p-path.back().p)<sq(3.39f))--last;
        bool station=useMark==Station,market=useMark==Shop;
        bool roof=overhead&&last-first>=2&&(station||(market&&key%5)||((key>>8)%5==0&&useMark==Overlook));
        bool suspension=overhead&&useMark==Drum&&last-first>=4;
        bool factory=useMark==Steam;
        // Clear the seated runner's approach and an upright landing on the crown.
        float height=station?3.977f:market?3.697f:3.826f;
        float arch=std::min(station?2.97f:2.31f,.056f*length);
        float top=factory?1.052f:market?.917f:.988f;
        float rail=road.half-.157f;
        constexpr float outset=.527f;
        unsigned tag=road.marks;
        auto strut=[&](V a,V b,float w,float depth,unsigned mark,V vertical){
            plan.bar(a,b,w,depth,Kind::Girder,tag|mark,vertical);
        };
        auto column=[&](int j){return roof&&(j==first||j==last||(j-first)%2==0)&&j>=first&&j<=last;};
        auto portal=[&](int j){return column(j)||(suspension&&(j==first||j==last));};
        for(int j=0;j<=intervals;++j){
            int i=posts[j];
            const auto& a=path[i];
            V y=up(i);
            if(portal(j)){
                V p=a.p+y*(height-.18f);
                strut(p-a.b.x*(rail+outset),p+a.b.x*(rail+outset),.213f,.238f,Bay,y);
            }
            if(!(j%2)||j==intervals){
                V p=a.point(0,-road.thick-.077f);
                strut(p-a.b.x*(rail+.151f),p+a.b.x*(rail+.151f),.274f,.315f,Spine,y);
            }
        }
        for(float side:{1.f,-1.f}){
            V heel{},bottom{},cap{},mid{},foot{},back{},line{},service{};
            for(int j=0;j<=intervals;++j){
                int i=posts[j];
                const auto& a=path[i];
                V y=up(i),x=a.b.x*side;
                V p=a.p+x*rail;
                float t=float(i)/end;
                V low=a.point(rail*side,-road.thick-.076f);
                V girder=low-y*(.111f+arch*sinf(pi*t));
                V crown=p+y*top,lower=p+y*.479f;
                V conduit=low-x*.3f-y*.157f;
                Basis axes=Basis::along(reject(a.b.z,y),y);
                plan.box(p+y*(.5f*top-.061f),{.102f,top+.046f,.102f},Kind::Rail,tag|Pylon,axes);
                V mast=p+x*outset;
                if(portal(j)){
                    V socket=mast+y*(height-.253f);
                    float h=height-.126f;
                    plan.box(mast+y*((h-.438f)*.5f),{.178f,h+.438f,.178f},Kind::Rail,tag|Pylon,axes);
                    strut(p-y*.285f,mast-y*.285f,.216f,.29f,Bay,y);
                    strut(socket-y*.41f,socket-x*std::min(.89f,rail*.76f),.113f,.147f,Bay,y);
                }
                V wire{};
                if(suspension){
                    float pos=sat(float(j-first)/(last-first));
                    float lift=j<first||j>last?-.224f:lerp(height-.081f,1.219f,4.f*pos*(1.f-pos));
                    wire=mast+y*lift;
                    if(j>first&&j<last)plan.tube(mast-y*.31f,wire,.039f,Kind::Pipe,tag|Intake);
                    if(!portal(j))strut(p-y*.291f,mast-y*.291f,.192f,.218f,Bay,y);
                }
                if(j>0){
                    V delta=norm(crown-cap);
                    plan.bar(cap-delta*.034f,crown+delta*.034f,.109f,.11f,Kind::Rail,tag,y);
                    plan.bar(mid,lower,.063f,.067f,Kind::Rail,tag|Under,y);
                    plan.bar(foot,p+y*.086f,.158f,.175f,Kind::Rail,tag|Under|Lip,y);
                    if(factory||station||market){
                        V rise=p+y*(top-.06f);
                        V start=heel+y*.136f;
                        if(j%2){rise=cap-y*.06f;start=p+y*.136f;}
                        strut(start,rise,.052f,.074f,Under,y);
                    }
                    strut(bottom,girder,.266f,.417f,Spine,y);
                    if(suspension||factory||j%2==0)
                        strut(j%2?bottom:back,j%2?low:girder,.13f,.198f,Bay,y);
                    if(factory)plan.tube(service,conduit,.183f,Kind::Pipe,tag);
                    if(suspension)plan.tube(line,wire,.072f,Kind::Pipe,tag|Intake);
                }
                if(j&&j<intervals)strut(low,girder,.159f,.188f,Spine,a.b.z);
                heel=p;bottom=girder;cap=crown;mid=lower;foot=p+y*.086f;back=low;
                line=wire;service=conduit;
            }
        }
        if(!roof)return;
        Road cover;
        cover.half=road.half+.509f;cover.thick=.127f;
        cover.kind=Kind::Glazing;
        cover.marks=shadeTag|useMark|(tag&Reverse);
        for(int i=posts[first];i<=posts[last];++i){
            auto ceiling=path[i];
            ceiling.p+=up(i)*height;
            cover.points.push_back(ceiling);
        }
        cover.finish();
        plan.ch.roads.push_back(std::move(cover));
    }
};

} // namespace gs
