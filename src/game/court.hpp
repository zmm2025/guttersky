#pragma once
#include "roofyard.hpp"

namespace gs {
// The lower building carries the common roof and the receiving floor of
// the lift. An open stair continues past it to the taller wing. Everything
// from the pavement doors to the parapets is set out in the facade frame.
struct Court {
    Fabric& b;
    float width,length;
    struct Wing {float x,span;int floors;};
    Wing west{},east{};
    using Path=std::vector<V>;
    using F=Finish;
    static constexpr float pitch=3.38f,lane=1.244f;
    static constexpr float edge=3.14f,walk=2.226f;
    float front=length*.72f*.51f-.196f,rear=-length*.5f+2.17f;
    float sign=b.land.model&2?-1.f:1.f;
    bool lift=Fabric::stackService(b.ch.id,b.land);
    PublicStair& stair=b.ch.entrance;
    V p(float x,float y,float z)const{return b.at+b.faces*V{x,y,z};}
    void slab(float x,float u,float z,float v,float h,float thickness,Kind kind=Kind::Grate,unsigned mark=Side|Courtyard){
        if(fabsf(x-u)>.007f&&fabsf(z-v)>.007f)
            b.block(p((x+u)*.5f,h-thickness,(z+v)*.5f),{fabsf(x-u),thickness,fabsf(z-v)},kind,mark,b.faces);
    }
    void rail(V a,V c,float h=.951f){
        if(b.broad()||len2(c-a)<sq(.203f))return;
        b.railing(a,c,h);
    }
    // Numbered doors share the shop plinth. Their transoms, post slots
    // and lintels face the passage, clear of both stair stringers.
    void entries(float side,float inner,float d){
        if(b.broad())return;
        Basis face=Basis::along(-b.axis*side);
        for(int j=0;j<3;++j){
            V door=p(side*inner,0,(j-1)*d*.331f);
            b.clad(door+face.z*.091f,{2.246f,2.736f,.212f},F::CastIron,face);
            int number=1+j*2+(side>0?1:0)+6*(b.land.model%9);
            b.trim(Monument::CourtDoor,door+face.z*.212f,face,2.689f,
                   {2.147f,float(number),float(b.land.model+j)});
            if(b.level==0&&j!=1){
                V lamp=door+face.x*1.494f;
                b.clad(lamp+face.z*.187f+Y*1.83f,{.347f,.672f,.281f},F::Copper,face);
                b.clad(lamp+face.z*.331f+Y*1.923f,{.174f,.488f,.087f},F::Opal,face);
            }
        }
        b.trough(p(side*(inner-.462f),0,d*.171f),2.785f,.738f,.683f,face,0,.963f);
        V row=p(side*inner,.682f,-d*.177f);
        b.clad(row+face.z*.217f,{2.948f,1.391f,.375f},F::Wood,face);
        if(!b.level)for(int i=-2;i<=2;i++)for(int j=0;j<3;++j){
            V slot=row+face.x*(i*.548f)+face.z*.417f+Y*(.062f+.427f*j);
            b.clad(slot,{.502f,.382f,.068f},(i+j)%3?F::CastIron:F::Copper,face);
            b.clad(slot+face.z*.057f+Y*.241f,{.353f,.058f,.037f},F::Opal,face);
        }
    }
    void directory(){
        if(b.broad())return;
        for(float sign:{-1.f,1.f}){
            float z=sign<0?rear-.56f:length*.36f-.39f;
            auto frame=Basis::along(b.along*sign);
            V beam=p(0,2.971f,z);
            float taper=sign<0?.339f:-.462f;
            b.bar(beam+b.axis*(west.x-taper*west.span),beam+b.axis*(east.x+taper*east.span),.286f,.335f,Kind::Girder,Bay);
            V board=beam+frame.z*.19f-Y*.535f;
            b.clad(board,{3.611f,.703f,.17f},F::CastIron,frame);
            b.trim(Monument::CourtSign,board+frame.z*.091f,frame,.699f,{3.6f,6});
        }
        if(!lift)return;
        for(float y:{0.f,stair.upperStop.y-b.at.y}){
            V q=p(-17.704f,y+2.771f,4.43f);
            b.block(q,{.311f,.388f,5.26f},Kind::Girder,Bay,b.faces);
            for(float k:{-1.f,1.f}){
                V seat=q+b.along*(2.55f*k)-Y*2.78f;
                b.block(seat,{.239f,2.89f,.242f},Kind::Girder,Bay,b.faces);
            }
            Basis face=Basis::along(b.axis);
            V sign=q+b.axis*.225f-Y*.44f;
            b.clad(sign,{3.939f,.782f,.16f},F::CastIron,face);
            b.trim(Monument::CourtSign,sign+face.z*.084f,face,.767f,{3.916f,5});
        }
    }
    void windows(V floor,float width,float depth,int rows,int style,bool corner){
        float height=rows*pitch-.686f;
        if(b.level>=3)return;
        // Recessed windows on the ends share the storey height of the
        // landings. Leave the masonry outside each reveal clear.
        for(float s:{-1.f,1.f}){
            V post=floor+b.along*(depth*.5f*s);
            float span=width-2.587f;
            if(span<1.24f)continue;
            auto face=Basis::along(s*b.along);
            b.trim(Monument::Tenement,post+face.z*.019f,face,height,{span,float(rows),float(style)});
            if(b.broad()||!corner||height<8.f)continue;
            for(int k=1;k<rows;k+=3){
                if(k+1==rows)break;
                float width=span*.836f;
                float apron=1.065f;
                V deck=post+Y*(k*pitch);
                b.clad(deck+face.z*(apron*.5f)-Y*.252f,{width,.252f,apron},F::StoneCap,face);
                V lip=deck+face.z*(apron-.123f);
                if((k+style)%3==0)b.trough(lip-face.z*.159f,width-.135f,.451f,.452f,face,1.639f,.541f);
                else{
                    rail(lip-face.x*(.5f*width-.105f),lip+face.x*(.5f*width-.105f),.806f);
                    for(float e:{-1.f,1.f}){
                        V end=lip+face.x*(e*(width*.5f-.105f));
                        rail(end,end-face.z*(apron-.22f),.806f);
                    }
                    if(k%2==0)b.prop(Monument::Drying,deck+face.z*.677f,face,2.93f,{width-.15f,0,0});
                }
            }
        }
    }
    void wing(float side){
        bool glazing=b.land.model%4==3;
        u64 k=hash64(b.ch.key+905+int(side));
        float center=width*.58f;
        float w=width*(b.land.model%5==1?.49f:.702f);
        // Clear the upper balconies, the counterweight and the stringers.
        float outer=std::min(center+w*.5f,side<0&&lift?13.061f:width-.171f);
        float inner=std::max(center-w*.5f,3.678f);
        float x=side*.5f*(outer+inner);
        w=outer-inner;
        float d=length*.72f;
        V foot=p(x,0,0);
        float cap=b.heightCap(foot,.52f*sqrtf(w*w+d*d));
        int total=std::max(2,int((cap-foot.y)/pitch*(side>0?.61f:1.f)));
        (side<0?west:east)={x,w,total};
        int segment=std::max(6,4+int(k%5));
        float shift=0;
        for(int i=0;i<total;){
            int rows=std::min(segment,total-i);
            V floor=foot+Y*(i*pitch)+b.along*shift;
            float depth=d-(i?float(k%4):.16f);
            i+=rows;
            b.stores(floor,w,depth,rows,glazing,b.faces,i==total?.443f:.61f);
            windows(floor,w,depth,rows,(b.land.model+int(k%6))%12,i>rows);
            if(i<total){
                b.ledge(floor+Y*(rows*pitch),w+2.13f,depth+2.86f,.61f,Steam);
                shift=shift<0.f?1.67f:-2.2f;
            }
        }
        if(b.far())return;
        entries(side,inner,d);
        V spine=foot+b.axis*(.34f*w*side)-b.along*(d*.56f);
        b.block(spine,{2.4f,total*pitch-.443f,4.4f},Kind::Masonry,side>0?Spine:Relief,b.faces);
    }
    // The shop doors face the first shared landing, even when a low
    // overhanging district leaves only two or three storeys to the roof.
    float porch(Wing wing,float side,int level){
        if(wing.floors<=level)return edge*side;
        float w=wing.span,d=length*.72f;
        V foot=p(wing.x,0,0);
        float end=wing.x+side*(w*.5f+.543f);
        float deck=front+3.126f;
        float sill=d*.5f-.073f;
        V mouth=foot+Y*(level*pitch);
        V balcony=mouth+b.along*((deck+sill)*.5f);
        b.block(balcony-Y*.48f,{w+1.36f,.48f,deck-sill},Kind::Cornice,Main,b.faces);
        if(b.broad())return end;
        V corner=p(end,level*pitch,0);
        rail(corner+b.along*(sill+.07f),corner+b.along*(deck-.12f));
        int trade=b.land.model%3==0?7:b.land.model%3==1?10:6;
        if(w>4.59f&&wing.floors>level+1){
            V face=mouth+b.along*(sill+.128f);
            b.unit(face,{w-2.58f,3.715f,.217f},Kind::Shopfront,trade,b.along);
            b.block(face+b.along*.74f+Y*2.831f,{w-.86f,.187f,1.42f},Kind::Awning,
                Shelter|(side>0?Shop:Steam),b.faces);
        }
        for(float k:{-.33f,.33f}){
            V low=mouth+b.axis*(k*w)-b.along*.27f;
            b.brace(low-Y*2.32f,low+b.along*2.95f-Y*.47f,.235f,Kind::Girder,Bay);
        }
        return end;
    }
    void stairway(Path& line,float x,float z,float end,int low,int high){
        float gap=1.398f;
        int flights=high-low;
        float run=(fabsf(end-z)-(flights-1)*gap)/flights;
        V dir=b.along*(end>z?1.f:-1.f);
        for(int i=0;i<flights;++i){
            V a=p(x,(low+i)*pitch,z)+dir*((run+gap)*i);
            V c=a+dir*run+Y*pitch;
            line.push_back(a);line.push_back(c);
            if(b.far())continue;
            if(b.broad())b.plank(a,c,walk,.55f,Kind::Plate);
            else b.steps(a,c,walk,18);
            if(i+1<flights){
                b.plank(c,c+dir*gap,walk,.36f,Kind::Grate,Side);
                V joist=c+dir*(gap*.5f)-Y*.493f;
                b.brace(joist-b.axis*(5.61f+x),joist+b.axis*(5.61f-x),.284f);
            }
            for(float s:{-1.f,1.f}){
                V rim=b.axis*(s*(.5f*walk-.117f));
                rail(a+rim,c+rim);
                if(i+1<flights&&!b.broad())for(float y:{.399f,.951f}){
                    V bar=c+rim+Y*y;
                    b.bar(bar,bar+dir*gap,.082f,.09f,Kind::Rail,Under);
                }
            }
        }
    }
    void ground(Path& line){
        float x=sign*lane,far=length*.5f;
        b.ch.hub=p(x,0,rear-1.513f);
        // The second lane stays open under the first return flight.
        // The route to the car and the route to the stairs share the lobby.
        V near=p(-x,0,front+.887f),back=p(-x,0,rear-1.513f);
        line.push_back(b.door);
        if(b.frontage()>0)line.push_back(near);
        line.push_back(back);
        line.push_back(b.ch.hub);
        if(!b.broad())for(int k:{-1,1}){
            V lip=p(0,0,(far+.734f)*k);
            if(k!=b.frontage()&&Land::at(b.ch.id+(k>0?CZ:-CZ),b.seed).empty)
                rail(lip-b.axis*(width+.44f),lip+b.axis*(width+.44f));
            else for(float s:{-1.f,1.f})
                rail(lip+b.axis*(s*3.6f),lip+b.axis*(s*(width+.44f)));
        }
        if(!lift)return;
        // The balcony fills only the strip outside the podium.
        float corner=far-.384f;
        float inner=-width-.71f;
        slab(-18.35f,inner,.92f,far+1.f,0,.68f);
        V exit=p(-17.6f,0,4.43f);
        stair.lowerStop=exit;
        stair.branches.push_back({b.frontage()>0?b.door:back});
        auto& spur=stair.branches.back();
        if(b.frontage()<0)spur.push_back(near);
        spur.insert(spur.end(),{p(-2.3f,0,corner),p(-16.37f,0,corner),p(-16.37f,0,4.43f),exit});
        rail(p(-18.2f,0,.996f),p(inner,0,.996f));
        rail(p(-18.2f,0,7.032f),p(-18.2f,0,far+.743f));
        rail(p(-18.2f,0,far+.743f),p(inner+.237f,0,far+.743f));
        if(!b.far())for(float z:{4.43f,corner})
            b.brace(p(-18.09f,-.66f,z),p(-width+.43f,-5.76f,z),.439f);
    }
    // The household goods bays leave a public aisle along the wall.
    // A runner coming straight through can cross the load instead.
    void sorting(Path& route,V elbow,float side,int level){
        V face=b.axis;
        V rim=b.along*side;
        V center=elbow-face*8.138f;
        Basis frame=Basis::along(face);
        bool pipe=hash64(b.ch.key+level)&1;
        float lip=pipe?1.29f:.976f;
        float depth=pipe?.808f:1.109f;
        float wide=pipe?2.139f:2.341f;
        if(pipe){
            for(float k:{-1.f,1.f}){
                V riser=center+rim*(1.136f*k);
                b.tube(riser,riser+Y*2.693f,.127f,Kind::Pipe,Steam);
                b.block(riser,{.354f,.311f,.392f},Kind::Girder,Bay,b.faces);
                b.tube(riser+Y*2.38f,riser+Y*2.51f,.257f,Kind::Pipe,Intake);
            }
            V pipeTop=center+Y*2.587f;
            b.tube(pipeTop-rim*1.137f,pipeTop+rim*1.137f,.145f,Kind::Pipe,Steam);
            b.block(center+Y*lip,{wide,.839f,depth},Kind::Gate,Steam,frame);
        }else{
            b.block(center,{wide,lip,depth},Kind::Vault,b.land.model%2?Station:Shop,frame);
        }
        b.ch.shortcuts.push_back({{center,frame},wide-.12f,depth,lip,pipe?Shortcut::Shutter:Shortcut::Counter});
        V bypass=center-rim*1.962f;
        route.insert(route.end(),{elbow,center+face*4.461f,bypass+face*2.174f,
                                  bypass-face*2.174f,center-face*4.461f});
    }
    // A walk around the outside of the taller wing joins the lift
    // landing to the stair and the lower roof across the courtyard.
    void balcony(int level,V hub,float end,float side,bool station){
        float y=pitch*level;
        float inner=(length*.36f+(side>0?3.464f:4.184f))*side;
        float outer=inner+side*4.672f;
        float middle=inner+side*3.016f;
        float start=station?4.43f-side*3.51f:-side*(length*.36f+.33f);
        float x=-16.278f;
        slab(-edge,edge,end+side*3.126f,outer,y,.478f);
        slab(-18.35f,-edge,inner,outer,y,.478f);
        slab(-18.35f,-14.206f,start,inner,y,.478f);
        V knee=p(x,y,middle);
        rail(p(-18.191f,y,outer-.154f*side),p(edge-.12f,y,outer-.154f*side));
        rail(p(-14.084f,y,inner+side*.127f),p(-edge-.168f,y,inner+side*.127f));
        rail(p(-14.328f,y,inner+side*.127f),p(-14.328f,y,start+.096f*side));
        rail(p(-14.328f,y,start+.096f*side),p(-18.193f,y,start+.096f*side));
        rail(p(-18.193f,y,station?4.43f+2.88f*side:start+.096f*side),p(-18.193f,y,outer-.16f*side));
        rail(p(-edge+.137f,y,end+.096f*side),p(-edge+.137f,y,inner+side*.084f));
        rail(p(edge-.137f,y,end+side*3.22f),p(edge-.137f,y,outer-.14f*side));
        if(!b.far()){
            for(float u:{-16.907f,-11.271f,-5.794f,-.36f})
                b.brace(p(u,y-.442f,outer-side*.35f),p(std::clamp(u,-13.f,-5.f),y-4.193f,end-side*3.17f),.361f);
            for(int j=0;j<3;j++){
                float z=lerp(start,inner,(j+.54f)/3);
                b.brace(p(-18.12f,y-.456f,z),p(west.x,y-4.51f,z),.363f);
            }
        }
        auto& spur=stair.branches.emplace_back(Path{hub});
        sorting(spur,p(0,y,middle),side,level);
        spur.push_back(knee);
        if(station){
            V foot=Fabric::cage(b.land);
            b.elevator(foot,y,b.faces,float(b.ch.key%134)*.251f,-34.f);
            stair.upperStop=p(-17.6f,y,4.43f);
            spur.push_back(p(x,y,4.43f));
            spur.push_back(stair.upperStop);
        }else spur.push_back(p(x,y,start+side*1.44f));
    }
    void crown(Wing wing,float end,float turn){
        float y=wing.floors*pitch;
        float side=wing.x<0?-1.f:1.f;
        float outer=wing.x+side*(wing.span*.5f+1.17f);
        float lo=std::min(rear-3.311f,-length*.36f-4.026f);
        float hi=std::max(front+3.38f,length*.36f+3.413f);
        float in=edge*side;
        slab(in,outer,lo,hi,y,.443f,Kind::Cornice,Steam);
        float lip=outer-side*.146f;
        rail(p(lip,y,lo+.166f),p(lip,y,hi-.166f));
        for(float z:{lo+.165f,hi-.165f})rail(p(lip,y,z),p(in+.145f*side,y,z));
        rail(p(in+.145f*side,y,lo+.165f),p(in+.145f*side,y,turn<0?end-3.126f:end));
        rail(p(in+.145f*side,y,turn<0?end:end+3.126f),p(in+.145f*side,y,hi-.165f));
        if(!b.far()){
            for(float z:{lo+.682f,hi-.682f})
                for(float f:{-.351f,.351f}){
                    float x=wing.x+wing.span*f;
                    b.brace(p(x,y-.441f,z),p(x,y-3.64f,z*.43f),.339f);
                }
        }
        // Both sides of the roof plant can be used as a through path.
        float a=side*(edge+1.269f),c=outer-side*1.373f;
        float near=end+turn*1.48f,far=turn>0?lo+1.469f:hi-1.448f;
        V gate=p(a,y,near);
        stair.branches.push_back({p(side*lane,y,near),gate,p(a,y,far),p(c,y,far),p(c,y,near),gate});
        int use=int(b.ch.key%5);
        if(side<0)use=(use+1+int((b.ch.key>>8)%4))%5;
        float half=std::clamp(.5f*fabsf(a-c)-1.413f,1.39f,3.154f);
        RoofYard{b,p((a+c)*.5f,y,0),half,use}.build();
    }
    void connect(){
        Path path;
        ground(path);
        int top=std::max(east.floors,west.floors);
        int transfer=std::min(east.floors,west.floors);
        int start=0;
        bool out=true;
        for(int stage=0;start<top;++stage){
            int next=start<transfer?transfer:top;
            int floors=std::min(4,next-start);
            if(start>0&&next-start==5)floors=3;
            int level=start+floors;
            float y=pitch*level;
            float x=(out?1.f:-1.f)*lane*sign;
            float side=out?1.f:-1.f;
            float z=out?front:rear;
            float lip=z+side*3.126f;
            float at=z+side*1.48f;
            bool left=level==west.floors,right=level==east.floors;
            bool stop=lift&&level==transfer;
            bool shops=!start;
            bool outer=stop||(level>transfer&&level<west.floors&&stage%2==1&&lift);
            stairway(path,x,out?rear:front,z,start,level);
            V hub=p(0,y,at);
            path.insert(path.end(),{p(x,y,at),hub});
            path.push_back(p(-x,y,at));
            float l=shops&&!left?west.x+west.span*.5f+.68f:-edge;
            float r=shops&&!right?east.x-east.span*.5f-.68f:edge;
            slab(l,r,z,lip,y,.478f);
            float from=shops?porch(west,-1,level):l+.18f;
            float to=shops?porch(east,1,level):r-.18f;
            float railZ=lip-side*.132f;
            if(!outer)rail(p(from,y,railZ),p(to,y,railZ));
            else if(shops){
                rail(p(from,y,railZ),p(-edge,y,railZ));
                rail(p(edge,y,railZ),p(to,y,railZ));
            }
            for(float s:{-1.f,1.f}){
                float beyond=s>0?r:l;
                rail(p(beyond,y,z),p(s*2.317f,y,z));
                if(!shops&&!(s<0?left||outer:right))
                    rail(p(beyond-s*.149f,y,z),p(beyond-s*.149f,y,lip-side*.15f));
                if(!b.far()){
                    V toe=p(s*2.77f,y-.49f,lip-.31f*side);
                    b.brace(p(s*6.337f,y-3.18f,z-side*3.116f),toe,.342f,Kind::Girder,Steam);
                }
            }
            if(level==top)rail(p(-x-1.08f,y,z),p(-x+1.08f,y,z));
            if(left)crown(west,z,side);
            if(right)crown(east,z,side);
            if(outer)balcony(level,hub,z,side,stop);
            if(shops){
                for(auto wing:{west,east})if(wing.floors>level)
                    stair.branches.push_back({p(wing.x<0?-lane:lane,y,at),p(wing.x,y,at)});
            }
            start=level;
            out=!out;
        }
        stair.branches.emplace_back(std::move(path));
    }
    void make(){
        float foot=std::max(b.land.footing,-170.f);
        b.block(p(0,foot-b.at.y,0),{width*2-5,b.at.y-foot-9,length-6},Kind::Housing,Spine,b.faces);
        b.block(p(0,-9,0),{width*2,8.32f,length},Kind::Store,Station,b.faces);
        b.ledge(b.at,width*2+1.42f,length+2,.68f,Bay);
        b.faceStreet(length*.5f+1.f);
        constexpr const char* names[]={"Citron Court","Laundry Row","Aerial House","Tea Terrace","Rain Cisterns"};
        b.ch.name=names[b.ch.key%5];
        wing(-1);wing(1);
        connect();
        directory();
    }
};

inline void Fabric::stacks(){
    Court{*this,rng2.range(13.4f,17.7f),rng2.range(27.64f,34.83f)}.make();
}
} // namespace gs
