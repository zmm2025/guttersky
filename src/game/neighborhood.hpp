#pragma once
#include "catchment.hpp"
namespace gs {

enum class Place {Street, Habitats, Purifier, Substation, Causeway, Switchworks, Kilns};
struct Land {
    Place place=Place::Street;
    V front{};
    float angle=0.f;
    float skyline=16.f;
    float footing=-150.f;
    int model=0;
    bool empty=false;
    static bool thoroughfare(i64 x){return imod(x,5)==0;}
    static Land at(Cell c,u64 seed){
        using enum Place;
        u64 k=hashCell(c,seed+1093);
        Rng r{k};
        int row=Fold::phase(c);
        auto pick=[&](){
            // The first waterworks shares a street with a given group of
            // addresses. Behind it the masonry falls away into an air well.
            if(c==Cell{}||c==-CZ)return Street;
            if(c.x==0&&c.z==-2)return Switchworks;
            if(c.x==0&&c.z==-3)return Causeway;
            if(c==Cell{0,0,-9})return Causeway;
            if(c==Cell{1,0,-9})return Switchworks;
            if(c==CX)return Habitats;
            if(c==-CX)return Substation;
            if(c==CZ)return Habitats;
            if(c==CX-CZ)return Substation;
            if(c==-CX-CZ)return Habitats;
            if(c.x==-1&&c.z==-2)return Purifier;
            if(c.x==1&&c.z==-2)return Kilns;
            if(c.x==-1&&c.z==-3)return Causeway;
            if(c.x==0&&c.z==-4)return Purifier;
            if(c.x==0&&c.z==-5)return Causeway;
            if(c.x==1&&c.z==-4)return Habitats;
            if(c.x==-2&&c.z==0)return Habitats;
            if(c.x==-1&&c.z==-5)return Substation;
            if(c.x==1&&c.z==-3)return Switchworks;
            if(c.x==-1&&c.z==-4)return Kilns;
            auto q=hashCell({floorDiv(c.x+imod(c.z,3)/2,3),0,floorDiv(c.z+1,4)},seed+381);
            unsigned v=k%20;
            if(row>=5&&row<=14){
                if(Catchment::activity(c,seed)>.46f)return v<10?Habitats:v<13?Substation:v<17?Purifier:Kilns;
                return v<5?Causeway:v<10?Switchworks:v<12?Purifier:v<17?Kilns:Habitats;
            }
            if(row>17&&row<27)return v<7?Street:v<16?Habitats:v<18?Substation:Kilns;
            if(row>=35&&row<40)return v<13?Kilns:v<16?Causeway:Switchworks;
            switch(q%7){
                case 0:return v<12?Street:v<18?Habitats:Substation;
                case 1:return v<11?Purifier:v<15?Substation:Causeway;
                case 2:return v<10?Kilns:v<17?Substation:Switchworks;
                case 3:return v<8?Switchworks:v<16?Causeway:Habitats;
                default:return v<12?Habitats:v<16?Street:v<18?Purifier:Substation;
            }
        };
        Land out;
        out.empty=Catchment::cut(c,seed);
        out.place=pick();out.model=r.pick(13);
        float x=r.range(-9.3f,9.3f);
        float z=r.range(-8.7f,7.2f);
        float level=r.range(-21.74f,15.31f);
        if(c==Cell{}){x=0;z=-3.1f;level=0;}
        else if(c==-CZ){x=0;z=0;level=-1.f;}
        else if(c.x==0&&c.z==-2){x=-3.22f;z=3.11f;level=-5.6f;}
        else if(c.x==0&&c.z==-3){x=-8.51f;level=-18.f;}
        else if(c.x==0&&c.z==-4){x=-7.3f;level=-8.f;}
        else if(c==Cell{0,0,-9}){x=-9.8f;z=0;level=-3.55f;}
        else if(c==Cell{1,0,-9}){x=-1.95f;z=0;level=-3.55f;}
        else if(c==CX){x=6.2f;level=5.3f;z=-5.1f;}
        else if(c==-CX){x=5.f;level=-5.7f;z=4.82f;}
        else if(out.place==Street)level=-15.86f;
        if(c!=Cell{}&&c!=-CZ&&Borough::yard(c,seed))out.place=Street;
        out.front={x,level,z};
        out.angle=r.range(-.69f,.69f);
        if(c.z==-9&&(c.x==0||c.x==1))out.angle=0.f;
        bool flat=Fold::turn(c,1)==0&&Fold::turn(c,-1)==0;
        float max=flat?193.f:93.f;
        out.skyline=r.range(.29f,1.f)*max;
        if(c.x==0&&c.z>=-6&&c.z<0)out.skyline=17.f;
        if(c==CX)out.skyline=129.f;
        if(c==-CX)out.skyline=87.f;
        if(c==-CX-CZ)out.skyline=73.f;
        if(c==CZ)out.skyline=176.f;
        out.footing=flat?-296.f:-131.f;
        return out;
    }
};
struct Fabric : Borough {
    Land land;
    V at,axis,along;
    Rng rng2;
    Basis faces;
    Fabric(Cell id,u64 seed,int level=0):Borough(id,seed,level),land(Land::at(id,seed)),at(land.front),
        axis(rotate(X,Y,land.angle)),along(rotate(Z,Y,land.angle)),rng2{ch.key+129},
        faces{axis,Y,along}{}
    bool far()const{return level==3;}
    void block(V foot,V size,Kind k,unsigned tag=0,Basis b={}){
        box(foot+Y*(size.y*.5f),size,k,tag,b);
    }
    void brace(V a,V b,float width,Kind k=Kind::Girder,unsigned tag=Spine){
        bar(a,b,width,width*.846f,k,tag);
    }
    float heightCap(V p,float radius)const{
        float y=land.skyline;
        for(int sign:{1,-1}){
            auto g=Fold::grade(ch.id,sign);
            if(g.theta>0)y=std::min(y,g.radius-(p.z*sign+radius)/g.ratio);
        }
        return std::max(at.y+7.46f,y);
    }
    void serviceTower(V center,float w,float d,float h,Basis b,int scheme){
        // Vertical circulation, storage reservoirs and relay aerials occupy
        // the solid core of each tower, above the last inhabited floor.
        V foot=center+Y*h;
        float r=std::min(w,d);
        if(r<3)return;
        if(scheme%3==1){
            tube(foot,foot+Y*(r*.64f),r*.39f,Kind::Tank,Intake);
        }else{
            block(foot,{w*.62f,r*.33f,d*.57f},Kind::Cabin,Steam,b);
        }
        if(scheme%4==1)return;
        float extra=scheme%3==1?r*.64f:r*.33f;
        V p=foot+Y*extra;
        float tall=std::max(5.f,std::min(18.f,h*.136f));
        tube(p,p+Y*tall,.254f,Kind::Pipe);
        if(!far()){
            tube(p+Y*tall,p+Y*(tall+4.82f),.089f,Kind::Pipe,Steam);
            for(int s:{-1,1})brace(p+b.z*(s*d*.21f),p+Y*(tall*.48f),.137f);
        }
    }
    void ledge(V q,float w,float d,float depth,unsigned tag=0){
        block(q-Y*depth,{w,depth,d},Kind::Cornice,tag,faces);
    }
    void stores(V q,float w,float d,int rows,bool panes,Basis b){
        if(rows<1)return;
        float h=rows*3.38f;
        block(q,{w,h,d},panes?Kind::Store:Kind::Housing,panes?Main:Spine,b);
        if(!far()&&rows>1){
            for(int side:{-1,1}){
                V p=q+b.x*((.5f*w-.61f)*side);
                block(p,{.94f,h+.12f,d+.64f},Kind::Masonry,panes?Bay:Steam,b);
            }
            block(q+Y*(h-.52f),{w+.54f,.38f,d+.58f},Kind::Cornice,Bay,b);
        }
    }


    // The stacks are occupied at every scale. A pair of inhabited lifts
    // bracket an outside court; setbacks at the wash floors carry streets
    // high above and underneath the court.
    void elevator(V floor,float height,Basis face,float delay,float guideBase);
    void postLift();

    static constexpr float skywalk=31.82f;
    static V cage(const Land& l){
        V along=rotate(Z,Y,l.angle),axis=rotate(X,Y,l.angle);
        return l.front-axis*20.32f+along*4.43f;
    }
    static bool stackService(Cell id,const Land& l){
        V p=cage(l);
        return l.place==Place::Habitats&&!Fold::turn(id,1)&&!Fold::turn(id,-1)&&
            l.skyline-l.front.y>=27.f&&std::abs(p.x)<=27.6f&&std::abs(p.z)<=26.f;
    }
    void stackLift(float breadth,float length){
        if(!stackService(ch.id,land))return;
        V car=cage(land);
        float level=std::min(at.y+40.56f,land.skyline-7.f);
        if(ch.id==CX)level=skywalk;
        float up=level-at.y;
        V upper=car+Y*up;
        elevator(car,up,faces,float(ch.key%134)*.251f,-34.f);
        V center=car+axis*1.97f;
        V corner=at+along*4.43f-axis*(breadth-.23f);
        plank(center,corner,7.22f,.42f,Kind::Grate,Side);
        V end=corner+Y*up+axis*2.65f;
        plank(center+Y*up,end,7.64f,.48f,Kind::Grate,Side);
        for(float side:{-1.f,1.f}){
            V a=upper+along*(3.29f*side)+axis*2.07f;
            brace(a-Y*.28f,end+along*(3.29f*side)-Y*4.42f,.37f);
        }
        // The outside balcony connects the unloading level to the open
        // stairwell around the shorter end of the building.
        V start=at-axis*16.25f+Y*up+along*7.34f;
        V far=start+along*(length*.49f-5.83f);
        plank(start,far,4.12f,.37f,Kind::Grate,Side);
        plank(far-axis*2.06f,far+axis*29.f,4.92f,.37f,Kind::Grate,Side);
        for(int j=0;j<5;j++){
            V post=far+axis*(5.91f*j);
            brace(post-Y*.25f,post-along*8.f-Y*5.12f,.482f,Kind::Girder,Steam);
        }
        if(!broad()){
            railing(far+along*2.26f,far+axis*23.6f+along*2.26f,.91f);
            railing(start-axis*1.81f,far-axis*1.81f,.93f);
        }
    }
    void highStreet(){
        Land east=Land::at(CX,seed);
        V balcony=cage(east)+X*80.f;
        V stop=balcony-rotate(X,Y,east.angle)*2.11f;
        stop.y=skywalk;
        V a={30.22f,skywalk,14.67f};
        float width=4.29f;
        V c=stop-rotate(X,Y,east.angle)*11.5f;
        sweep(a,a+X*11.56f,c,stop,width,.76f,Bay|Side,0,far()?5:16);
        const auto& street=ch.roads.back();
        for(float sign:{-1.f,1.f}){
            int n=int(street.points.size())-1;
            V previous{};
            for(int j=0;j<=n;j++){
                V curb=street.points[j].point(sign*2.18f,-.48f);
                V bow=curb-Y*(3.74f*sinf(pi*j/n));
                if(j)brace(previous,bow,.38f,Kind::Girder,Steam);
                if(j%2&&j<n-1)tube(curb,bow,.11f,Kind::Pipe);
                previous=bow;
            }
            if(!broad()){
                for(int k=1;k<16;k+=2){
                    auto a=street.points[k],b=street.points[std::min(16,k+2)];
                    V x=a.point(sign*1.97f,0),y=b.point(sign*1.97f,0);
                    if(sign>0&&k>=7&&k<=9)continue;
                    railing(x,y,.98f);
                }
            }
        }
    }

    void stacks(){
        float breadth=rng2.range(13.4f,17.7f);
        float width=breadth*2;
        float length=rng2.range(27.64f,34.83f);
        bool glazing=land.model%4==3;
        float foot=std::max(land.footing,-170.f);
        V center=at+Y*(foot-at.y);
        block(center,{width-5,at.y-foot-9,length-6},Kind::Housing,Spine,faces);
        block(at-Y*9.f,{width,8.92f,length},Kind::Store,Station,faces);
        ledge(at,width+1.42f,length+2,.68f,Bay);
        bool skinny=land.model%5==1;
        for(int side:{-1,1}){
            auto k=hash64(ch.key+905+side);
            V foot=at+axis*(side*(breadth-.42f*breadth));
            float w=breadth*(skinny?.49f:.702f);
            float d=length*.72f;
            float cap=heightCap(foot,.52f*sqrtf(w*w+d*d));
            int total=std::max(2,int((cap-foot.y)/3.38f*(side>0?.61f:1.f)));
            int segment=4+int(k%5);
            int remaining=total;
            int storey=0;
            float shift=0;
            while(remaining){
                int rows=std::min(segment,remaining);
                V p=foot+Y*(storey*3.38f)+along*shift;
                float depth=d-(storey>0?float(k%4):.16f);
                stores(p,w,depth,rows,glazing,faces);
                storey+=rows;remaining-=rows;
                V top=p+Y*(rows*3.38f);
                if(remaining>0){
                    ledge(top,w+2.13f,depth+2.86f,.61f,Steam);
                    shift=shift<0.f?1.67f:-2.2f;
                }else serviceTower(p,w,depth,rows*3.38f,faces,int(k%6));
            }
            if(!far()){
                V root=foot+axis*(.34f*w*side)-along*(d*.56f);
                block(root,{2.4f,total*3.38f+2.63f,4.4f},Kind::Masonry,side>0?Spine:Relief,faces);
                for(int j=4;j<total;j+=6){
                    V balcony=foot+Y*(j*3.38f)+along*(d*.51f);
                    block(balcony-Y*.48f,{w+1.36f,.48f,5.86f},Kind::Cornice,Main,faces);
                }
            }
        }
        stackLift(breadth,length);
        int floors=std::min(4,int((land.skyline-at.y)/26.f));
        for(int k=0;k<floors;k++){
            V p=at+Y*(10.14f+16.9f*k)+along*(k%2?6.71f:-4.37f);
            block(p,{breadth*1.55f,3.12f,4.6f},Kind::Store,Overlook,faces);
            if(!far())ledge(p+Y*3.12f,breadth*1.57f,5.41f,.45f,Steam);
        }
        if(!broad()){
            for(float k:{-1.f,1.f}){
                V p=at+along*((length*.5f-.29f)*k);
                for(float side:{-1.f,1.f})
                    railing(p+axis*(side*3.6f),p+axis*(side*(breadth-.4f)),.85f);
            }
            for(int j=0;j<3;j++){
                V low=at+along*(-10.f+j*7.f)+Y*(j*3.38f);
                V high=low+along*5.23f+Y*3.38f;
                steps(low,high,2.32f);
                plank(high,high+along*1.77f,2.32f,.32f,Kind::Grate,Side);
                railing(low+axis*1.06f,high+axis*1.06f,.91f);
                brace(high-Y*.28f,high+axis*6.f-Y*.71f,.32f);
            }
            unit(at-along*12.f-axis*2.68f,{1.64f,.86f,1.2f},Kind::Counter);
        }
    }
    void arc(V center,float r,float a,float b,float climb,float w,float depth,unsigned flags,int count){
        Road road;
        road.half=w*.5f;road.thick=depth;
        road.marks=flags;
        int n=far()?std::max(5,count/3):broad()?std::max(6,count/2):count;
        for(int i=0;i<=n;i++){
            float t=float(i)/n;
            float angle=lerp(a,b,t);
            V dir=(along*cosf(angle)-axis*sinf(angle))*(r*(b-a))+Y*climb;
            V pos=center+(axis*cosf(angle)+along*sinf(angle))*r+Y*(climb*t);
            road.points.push_back({pos,Basis::along(dir)});
        }
        road.finish();
        ch.roads.push_back(std::move(road));
    }
    void purifier(){
        // Walkable galleries spiral round the service apron of a draught
        // plant. The annular shell is open, with pressure pipes below.
        float r=rng2.range(10.f,14.3f);
        float low=std::max(land.footing,-166.f);
        float high=heightCap(at,r+2.f);
        bool open=land.model%3!=0;
        float h=open?10.22f:std::max(14.86f,high-at.y-5.77f);
        V foot=at-Y*(at.y-low);
        tube(foot,at-Y*1.f,r*.88f,Kind::Tank,Intake);
        tube(at-Y*3.45f,at,r+4.13f,Kind::Tank);
        tube(at,at+Y*h,r-1.65f,Kind::Tank,Intake);
        float path=r+1.38f;
        arc(at,path,-.89f,tau-.89f,10.24f,5.84f,.82f,Side|Bay,44);
        if(!far()){
            for(int i=0;i<8;i++){
                float a=tau*(i+.5f)/8-.89f;
                V v=axis*cosf(a)+along*sinf(a);
                V q=at+Y*((i+.5f)*(10.24f/8));
                brace(q+v*(r-2.f)-Y*3.41f,q+v*(r+3.61f)-Y*.81f,.64f);
                V inlet=at+v*(r+1.29f);
                tube(inlet-Y*38.f,inlet-Y*3.42f,i%2?.74f:1.38f,Kind::Pipe,Steam);
            }
            for(int j=1;j<3;j++){
                V s=at-Y*(j*18.8f+2.6f);
                tube(s-Y*2.11f,s,r+3.36f,Kind::Tank,Steam);
            }
        }
        if(open){
            blower(at+Y*(h+.21f),r-2.14f,18.f);
            for(int j=0;j<4;j++){
                V p=at+(j%2?axis:along)*(j<2?r+.6f:-r-.6f);
                const float extra=7.41f+j*2.31f;
                tube(p-Y*2.f,p+Y*(h+extra),.64f,Kind::Pipe,Steam);
            }
        }else{
            V top=at+Y*h;
            tube(top-Y*2.6f,top+Y*.3f,r+.62f,Kind::Pipe,Reverse);
            for(int side:{-1,1}){
                V q=top+axis*(r*.41f*side);
                tube(q,q+Y*7,r*.25f,Kind::Tank);
            }
        }
        if(!broad()){
            auto &road=ch.roads.back();
            for(size_t i=0;i+2<road.points.size();i+=2){
                V a=road.points[i].point(2.66f,0),b=road.points[i+2].point(2.66f,0);
                if(i%10>=6)continue;
                railing(a,b,.87f);
            }
        }
    }


    void plant(bool furnace){
        // Split the generators into a low service wing and the stack itself.
        // Chopped corners and open pipe racks expose the change in section.
        float side=land.model&1?1.f:-1.f;
        V cross=axis*side;
        V feet=at+cross*8.36f;
        float depth=std::min(181.f,at.y-land.footing);
        float h=heightCap(feet,14.f)-feet.y;
        h=std::max(16.47f,h*.84f);
        float span=std::min(22.7f,h*.63f);
        block(at-Y*depth,{26.21f,depth,30.75f},Kind::Workshop,Spine,faces);
        ledge(at,35.6f,32.98f,1.2f,Steam);
        if(furnace){
            for(int j=-1;j<=1;j++){
                V root=feet+along*(8.73f*j);
                float top=h*(j?.56f:1);
                tube(root,root+Y*(top*.41f),4.19f,Kind::Tank,Intake);
                tube(root+Y*(top*.41f),root+Y*top,2.37f,Kind::Pipe,Steam);
                tube(root+Y*(top-.87f),root+Y*(top+.13f),2.63f,Kind::Pipe,Reverse);
                for(float sign:{1.f,-1.f}){
                    V p=root+cross*sign*3.68f;
                    tube(p,p+Y*(top*.86f),.45f,Kind::Pipe,Steam);
                    brace(p+Y*(top*.85f),p+Y*(top*.85f)-cross*(1.37f*sign),.54f);
                }
            }
            V shed=at-cross*11.22f;
            block(shed,{7.41f,3.5f,21.5f},Kind::Workshop,Steam,faces);
            for(int k=-2;k<=2;++k){
                V p=shed+along*(4.22f*k)+Y*3.5f;
                bar(p+along*1.96f,p+Y*1.55f-along*1.86f,7.41f,.28f,Kind::Glazing,Bay);
                block(p-along*1.86f,{7.37f,1.57f,.19f},Kind::Glazing,Reverse,faces);
            }
        }else{
            block(feet,{12.3f,h,23.47f},Kind::Masonry,Spine,faces);
            block(feet+Y*(h*.42f),{16.5f,h*.43f,28.31f},Kind::Workshop,Intake,faces);
            block(feet+Y*h,{9.15f,6.28f,13.49f},Kind::Masonry,Bay,faces);
            for(float side:{-1.f,1.f}){
                V toe=feet+along*(side*13.67f);
                brace(toe-Y*.23f,toe+Y*(h*.777f)+cross*1.42f,3.38f,Kind::Girder,Steam);
                tube(toe-Y*1.27f-cross*4.f,toe+Y*(h*.74f)-cross*4.f,1.31f,Kind::Pipe,Steam);
            }
            V face=feet+Y*(h*.612f)-cross*8.39f;
            turbine(face,-cross,std::min(9.3f,.16f*h));
            for(int i=0;i<3;i++){
                V p=at-cross*(9.31f+i*2.32f);
                tube(p-along*8.f+Y*1.1f,p+along*8.f+Y*1.1f,1.09f,Kind::Pipe,Steam);
            }
        }
        for(int j=0;j<3;j++){
            V below=feet+along*((j-1)*6.74f);
            V peak=below+Y*(span+12.1f+j*4.66f)-cross*2.11f;
            if(far())continue;
            conduit({peak,peak-cross*21.13f,below-cross*23.24f},.76f+j*.21f);
        }
        if(!broad()){
            V q=at-cross*2.21f+along*7.81f;
            unit(q,{1.03f,.84f,.91f},Kind::Load);
            for(float k:{-1.f,1.f}){
                V p=at+along*(k*15.46f);
                railing(p+axis*4.f,p+axis*16.39f,.91f);
                railing(p-axis*4.f,p-axis*16.39f,.91f);
            }
        }
    }
    void pierhead(bool depot){
        bool station=ch.id==Cell{0,0,-2};
        float rise=station?7.78f:rng2.range(6.f,16.f);
        float width=depot?31.f:16.31f;
        float depth=depot?32.8f:23.3f;
        // Service houses and passenger concourses, open on all four sides.
        V p=at-Y*12;
        block(p,{width-1.1f,12,depth-2},depot?Kind::Store:Kind::Workshop,Intake,faces);
        ledge(at,width,depth,.58f,Bay);
        for(float side:{-1.f,1.f}){
            V root=at+axis*(side*(.5f*width-2.84f));
            for(float k:{-1.f,1.f}){
                V q=root+along*(k*depth*.31f);
                block(q-Y*(at.y-land.footing),{2.72f,at.y-land.footing,3.87f},Kind::Masonry,Spine,faces);
                brace(q-Y*17.f,q+axis*(side*3.6f)-Y*2.f,1.84f,Kind::Girder,Bay);
            }
            if(depot){
                for(int i=-2;i<=2;i++)
                    block(root+along*(i*6.42f),{.62f,rise,.68f},Kind::Girder,Steam,faces);
                block(root-along*4.6f-axis*side*1.8f,{5.17f,3.46f,8.71f},Kind::Store,Shop,faces);
            }
        }
        if(depot){
            // The relief plenum bleeds air through a broad grille. The
            // flow offsets weight, without firing a standing person upwards.
            if(!broad()&&(station||land.model%3==1)){
                V bleed=at+Y*.087f;
                tube(bleed-Y*.3f,bleed,4.17f,Kind::Vent,Lift);
                ch.fields.push_back({bleed,4.12f,7.41f,1});
                for(float k:{-1.f,1.f}){
                    V p=at+axis*(k*4.38f);
                    block(p,{.46f,2.59f,1.02f},Kind::Power,Drum|Spine,faces);
                    tube(p-Y*11,p,.78f,Kind::Pipe,Steam);
                }
            }
            // A barrel canopy carries daylight through the station hall.
            float r=width*.423f;
            int count=far()?7:16;
            auto roof=[&](float t){
                return at+Y*(rise+r*.422f*sinf(t*pi))+axis*(r*cosf(t*pi));
            };
            for(int j=0;j<count;j++){
                V a=roof(j/float(count)),b=roof((j+1.f)/count);
                bar(a,b,depth+1,.24f,Kind::Glazing,j%4==1?Main:Bay);
                if(!broad())for(int k=-2;k<=2;k++){
                    V off=along*(k*depth*.232f)-Y*.19f;
                    brace(a+off,b+off,.266f,Kind::Girder,Steam);
                }
            }
        }else{
            V rib=at+axis*(.5f*width-2.84f);
            block(rib,{2.1f,rise,4.12f},Kind::Masonry,Spine,faces);
            tube(rib+Y*rise,rib+Y*(rise+8),.18f,Kind::Pipe);
            tube(rib+Y*rise,rib+Y*(rise+1.28f),.84f,Kind::Pipe,Steam);
            if(!broad()){
                unit(at-axis*5.76f+along*5.3f,{2.76f,2.54f,3.12f},Kind::Cabin,Shop);
                unit(rib-Y*.01f+along*4.66f,{1.4f,1.02f,1.95f},Kind::Vent);
            }
        }
    }


    // Lower municipal thoroughfare. Only a few long arteries cross the
    // whole district. Other streets split and climb with the local lots.
    void serviceStreet(){
        for(int edge:{-1,1}){
            auto east=edge>0?ch.id:ch.id-CX;
            bool main=Land::thoroughfare(east.x);
            if(!main)continue;
            float w=avenueWidth(east),x=edge*(40-w*.5f);
            float lo=-streetEdge(ch.id,-1)+aisle(ch.id,seed),hi=streetEdge(ch.id,1)-aisle(ch.id+CZ,seed);
            float underside=street-2.f;
            volume(x-.5f*w,x+.5f*w,lo,hi,underside,street,Kind::Concrete,Avenue|Viaduct|(edge<0?Reverse:Plain));
            for(int end:{-1,1}){
                float width=aisle(end<0?ch.id:ch.id+CZ,seed);
                float farSeat=end*streetEdge(ch.id,end),near=farSeat-end*width;
                auto grade=Fold::grade(ch.id,end);
                int bend=Fold::turn(ch.id,end);
                if(!bend){
                    volume(x-.5f*w,x+.5f*w,near,farSeat,underside,street,Kind::Concrete,Avenue|Viaduct|(edge<0?Reverse:Plain));
                }else{
                    Road strip;
                    strip.half=w*.5f;strip.thick=2.f;
                    strip.marks=Avenue|Track;
                    int n=broad()?2:6;
                    float radius=width/grade.ratio;
                    for(int i=0;i<=n;i++){
                        float a=fabsf(grade.theta)*.5f*i/n;
                        V center={x,street+bend*radius*(1.f-cosf(a)),near+end*radius*sinf(a)};
                        strip.points.push_back({center,Basis::along(Z*end).turn(X,-end*bend*a)});
                    }
                    strip.finish();
                    ch.roads.push_back(std::move(strip));
                }
            }
            if(land.empty){
                float keel=edge*(40.f-.58f*w);
                volume(keel-.61f,keel+.61f,lo,hi,underside-2.87f,underside,Kind::Girder,Bay);
                if(!far())for(int i=0;i<6;i++){
                    float z=lerp(lo,hi,float(i)/6);
                    float z2=lerp(lo,hi,(i+1)/6.f);
                    brace({keel,underside-2.46f,z},{edge*(40.f-.882f*w),underside,z2},.76f,Kind::Girder,Steam);
                }
                continue;
            }
            for(float side:{-1.f,1.f}){
                float z=side*24.f;
                pier(x,z,land.footing,underside,w*.48f,3.52f);
                brace({x,underside-13.4f,z},{x,underside,z-side*12.f},1.6f);
            }
            if(level<=1){
                float rail=edge*(40.f-w+.14f);
                railing({rail,street,lo+.48f},{rail,street,-7.f},.79f);
                railing({rail,street,7.f},{rail,street,hi-.48f},.79f);
                for(int k:{-1,1}){
                    unit({rail,street,k*13.38f},{.162f,4.15f,.162f},Kind::Lamp,Overlook);
                }
            }
        }
    }
    struct Landing {V p;float extent;};
    static Landing anchor(Cell c,Land plot,Cell dir,u64 seed){
        if(c==Cell{}){
            if(dir==CZ)return {{1.26f,1.8f,30.47f},0};
            if(dir==CX)return {{28.f,.4f,-4.7f},0};
            return {{-32.f,-2.21f,-5.46f},0};
        }
        if(yard(c,seed)){
            auto h=worker(c,seed);
            if(dir.z)return {{-2.54f,h.rise-.29f,dir.z>0?31.7f:-36.8f},0};
            return dir.x>0?Landing{{27.75f,h.rise+2.98f,-8.6f},0}:Landing{{-27.82f,h.rise-.29f,11.3f},0};
        }
        if(plot.place==Place::Street){
            float edge=dir.x>0?40.f-avenueWidth(c):-40.f+avenueWidth(c-CX);
            return {{dir.x?edge:0.f,street+.13f,dir.z*31.f},0};
        }
        if(stackService(c,plot)&&dir==-CX)return {cage(plot)-rotate(X,Y,plot.angle)*2.23f,0};
        if(c==Cell{0,0,-2}&&dir==CZ)return {plot.front+Z*12.48f,0};
        float spread=plot.place==Place::Purifier?14.03f:plot.place==Place::Causeway?6.72f:11.36f;
        return {plot.front,spread};
    }
    // Transverse branches use shared abutments. Local streets are wide enough
    // for a row of stalls; maintenance runs carry discharge pipes underfoot.
    void junction(Landing from,float kerb,int flank,float width,float z){
        // Flare the street before it meets the pavement. The load-bearing
        // deck stops at the kerb, leaving an open crossroads in the middle.
        V target={kerb-flank*.26f,street+.045f,z};
        V dir=norm(reject(target-from.p,Y));
        V a=from.p+dir*from.extent;
        if((target.x-a.x)*flank>-.46f)return;
        float span=len(reject(target-a,Y));
        V b=target+X*(flank*std::min(5.f,.23f*span));
        V c=lerp(a,b,.38f);
        sweep(a,c,b,target,width,1.17f,Main|Viaduct,0,far()?4:11);
        if(span>18.6f&&!far()){
            float x=kerb+flank*1.8f;
            pier(x,z,land.footing,street-.96f,2.45f,width*.73f);
            brace({x,street-11.f,z},lerp(c,b,.62f)-Y*1.3f,1.73f);
        }
    }
    void link(Cell dest){
        Cell id=ch.id,d=dest-id;
        Land other=Land::at(dest,seed);
        if(other.empty||(id==Cell{}&&dest==-CZ))return;
        if(land.place==Place::Street&&other.place==Place::Street&&!yard(id,seed)&&!yard(dest,seed))return;
        auto start=anchor(id,land,d,seed),finish=anchor(dest,other,-d,seed);
        Rng layout{ch.key+(d.x?204:179)};
        Frame3 out=Fold::frame(id,dest);
        V goal=out.point(finish.p);
        V course=norm(reject(goal-start.p,Y));
        V a=start.p+course*start.extent;
        V b=goal-norm(reject(goal-start.p,out.b.y))*finish.extent;
        V lateral=norm(cross(Y,course));
        float bend=(layout.range(5.18f,15.72f)*layout.side());
        bool market=land.place==Place::Switchworks||other.place==Place::Switchworks;
        float width=market?layout.range(7.9f,11.65f):layout.range(4.63f,8.6f);
        if(id==-CZ&&d==-CZ){bend=-3.2f;width=8.52f;}
        float dist=len(b-a);
        V u=norm(reject(b-a,Y));
        V v=norm(reject(b-a,out.b.y));
        float crown=std::min(3.f,.034f*dist);
        V c=a+u*(.33f*dist)+lateral*bend+Y*crown;
        V e=b-v*(.33f*dist)+lateral*(bend*.49f)+out.b.y*crown;
        if(d==CX&&stackService(dest,other)){
            // Meet the cage squarely so even the outer edge of a wide,
            // banked street stops short of the sliding guides.
            v=out.b*rotate(X,Y,other.angle);
            e=b-v*std::min(.38f*dist,13.86f);
        }
        bool trunk=d.x&&Land::thoroughfare(id.x);
        if(trunk&&std::min(a.y,b.y)<street+7.78f){
            float widthRoad=avenueWidth(id);
            float z=std::clamp((a.z+b.z)*.5f,-2.5f,2.5f);
            junction(start,40-widthRoad,-1,width,z);
            junction({goal,finish.extent},40+widthRoad,1,width,z);
            return;
        }
        int segments=far()?5:broad()?9:21;
        sweep(a,c,e,b,width,market?1.5f:1.06f,Main|(market?Courtyard:Viaduct),0.f,segments);
        auto& street=ch.roads.back();
        for(int i=1;i<segments-1;i++){
            Section& q=street.points[i];
            V normal=norm(lerp(Y,out.b.y,float(i)/segments));
            q.b=Basis::along(q.b.z,normal).turn(q.b.z,.069f*sinf(i*pi/segments)*gs::sign(bend));
        }
        street.points.back().b=Basis::along(v,out.b.y);
        street.finish();
        V p=street.points[segments/2].p;
        if(!trunk&&dist>31.f){
            // Piers touch the underside of the deck, not the running face.
            float low=std::min(-62.f,p.y-52.f);
            pier(p.x,p.z,low,p.y-(market?1.47f:1.02f),2.94f,2.72f);
            tube({p.x,land.footing,p.z},{p.x,low,p.z},1.9f,Kind::Pipe);
            if(!far())for(float side:{1.f,-1.f})brace(p-Y*9.f,p+course*side*6.1f-Y*1.6f,1.13f);
        }
        if(broad())return;
        for(int i=2;i+1<segments-1;i+=2){
            const auto& p=street.points[i];
            const auto& q=street.points[i+2];
            for(int k:{-1,1}){
                float offset=k*(width*.5f-.13f);
                V f=p.point(offset,0),g=q.point(offset,0);
                if(i%6==2&&k==1)unit(f,{.115f,3.27f,.115f},Kind::Lamp,Overlook);
                if((i/2+(k==1))%5==0)continue;
                if(market){
                    railing(f,g,.89f);
                }else bar(f+Y*.29f,g+Y*.29f,.29f,.64f,Kind::Parapet,Bay);
                if(k<0)tube(f-Y*1.41f,g-Y*1.41f,.28f,Kind::Pipe,Steam);
            }
        }
    }


    void tramStop(){
        if(!Land::thoroughfare(ch.id.x)||imod(ch.id.z,4)||land.empty)return;
        float w=avenueWidth(ch.id);
        float z=home?7.16f:17.8f;
        float start=home?31.31f:40-w+.08f;
        constexpr float edge=37.186f;
        float top=street+3.21f;
        // Cast steel stop with a ticket kiosk, shelter and open loading edge.
        if(!home&&w<6)return;
        float trackZ=z-4.23f;
        for(float k:{1.f,-1.f}){
            V slot={start+.316f,street,trackZ+5.12f*k};
            block(slot,{.224f,3.18f,.37f},Kind::Girder,Steam);
            brace(slot+Y*1.9f,slot+X*3.96f+Y*3.014f,.212f,Kind::Girder,Bay);
        }
        volume(start,edge,trackZ-5.76f,trackZ+5.76f,top-.24f,top,Kind::Glazing,Main);
        volume(start,start+.23f,trackZ-4.4f,trackZ+2.6f,street,street+2.96f,Kind::Glazing,Bay);
        if(!broad()){
            V bench={start+.77f,street,trackZ-1.48f};
            block(bench,{.62f,.542f,3.17f},Kind::Counter);
            unit({start+.55f,street,trackZ+3.45f},{1.47f,2.3f,1.17f},Kind::Hatch,Station,X);
            unit({edge-.4f,street,trackZ+5.34f},{.13f,4.37f,.148f},Kind::Lamp,Overlook);
            box({edge-.4f,street+3.72f,trackZ+5.34f},{.19f,.775f,1.78f},Kind::Signal,Station);
            if(home){
                steps({34.14f,street,-9.4f},{34.14f,top,-3.65f},2.34f);
                railing({35.24f,street,-9.4f},{35.24f,top,-3.65f},.8f);
                volume(31.92f,35.4f,-3.72f,-2.73f,top-.24f,top,Kind::Grate,Side);
                // The plant's outside escape stair joins the shelter.
                steps({31.27f,top,-2.8f},{31.27f,.4f,-23.45f},2.12f);
                railing({30.27f,top,-2.8f},{30.27f,.4f,-23.45f},.82f);
                volume(28.91f,32.48f,-25.22f,-23.39f,-.03f,.4f,Kind::Grate,Side);
                for(float k:{.17f,.5f,.823f}){
                    float h=lerp(top,.4f,k),q=lerp(-2.8f,-23.45f,k);
                    brace({31.41f,h-.58f,q},{28.92f,h-2.34f,q},.31f);
                }
            }
        }
    }

    void waterTower();
    void undercity();
    void bank();
    Chunk make(){
        if(land.empty){serviceStreet();return std::move(ch);}
        bool town=home||yard(ch.id,seed)||land.place==Place::Street;
        if(town){
            carriageway();
            if(home){centre();headworks();postLift();highStreet();}
            else if(yard(ch.id,seed))refinery();
            else blocks();
            if(!broad())access();
        }else{
            serviceStreet();
            ch.hub=at;
            switch(land.place){
                case Place::Habitats:stacks();break;
                case Place::Purifier:purifier();break;
                case Place::Substation:plant(false);break;
                case Place::Kilns:plant(true);break;
                case Place::Causeway:pierhead(false);break;
                case Place::Switchworks:pierhead(true);break;
                default:break;
            }
        }
        tramStop();
        bank();
        // Links belong to the lower survey address and are only built once.
        // The map can stream either side first.
        if((ch.key%7)!=3||std::abs(ch.id.x)<2)link(ch.id-CZ);
        if(ch.id==Cell{0,0,-9})waterTower();
        else if((ch.key%5)>1||std::abs(ch.id.z)<=2||ch.id.z==-9)link(ch.id+CX);
        if(!broad())facades();
        undercity();
        return std::move(ch);
    }
};
} // namespace gs

#include "basins.hpp"
#include "loading.hpp"
