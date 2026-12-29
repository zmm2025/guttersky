#pragma once
#include "neighborhood.hpp"
#include "lockyard.hpp"
#include "highbank.hpp"

namespace gs {

// Survey coordinates are measured on the developed surface. The same two
// coordinates describe a point on the lower bank, the cliff or the crown.
// Continuity across the mesh depends on the whole weir, never a tile seed.
struct Wetland {
    Weir weir;
    float phase;
    std::array<RiverWard,Weir::vertical> wards{};
    std::array<float,2> viaducts{};
    Wetland(Weir map,u64 seed):weir(map),phase(Rng{hashCell(map.foot,seed+47391)}.range(-pi,pi)){
        int spans=0;
        for(int i=0;i<Weir::vertical;i++){
            wards[i]=RiverWard::plan(map,seed,Weir::arcs+i);
            auto lot=Ropewalk::plan(map,seed,Weir::arcs+i);
            if(lot.span())viaducts[spans++]=lot.reach();
        }
    }
    float toBridge(float s)const{
        if(!viaducts[0])return 1.e6f;
        return std::min(fabsf(s-viaducts[0]),fabsf(s-viaducts[1]));
    }
    const RiverWard* works(float s)const{
        float h=s-weir.shoulder();
        if(h<=0||h>=weir.mast())return nullptr;
        int band=std::min(Weir::vertical-1,int(h*Weir::vertical/weir.mast()));
        return wards[band]?&wards[band]:nullptr;
    }
    float shore(float s)const{return std::min(s,weir.length()-s);}
    static float channel(float u){return u< -15.f?-55.f:25.f;}
    float feeder(float s)const{
        return ease(.145f,.206f,shore(s)/weir.length());
    }
    float course(float s,float u)const{
        float t=ease(0,58,shore(s));
        float meander=7.5f*sinf(s*.023f+phase)+5.25f*sinf(.037f*s-.7f*phase);
        float eddy=4.1f*sinf(s*.052f+u*.043f+1.75f*phase);
        float side=sign(u);
        float cut=9.f+7.f*sinf(s*.036f+side*3.f*phase)+2.27f*cosf(s*.081f+side);
        float taper=ease(74.f,132.f,fabsf(u));
        // Widen only the bay. Fall back to the original survey on both
        // shoulders so the next valley and the ridge can move independently.
        float arm=channel(u);
        float delta=u-arm,d=fabsf(delta);
        float width=.371f*sinf(s*.039f+arm*.078f+phase)+.148f*sinf(s*.104f-phase);
        if(arm>0)width=width*feeder(s);
        float swell=std::clamp(delta,-5.f,5.f)*width*ease(17.f,5.f,d);
        float free=u+t*(lerp(meander+eddy,-side*cut,taper*.665f)+swell);
        if(auto yard=works(s))return yard->channel(s,u,free);
        return free;
    }
    float lateral(float s,float u)const{
        if(u>=-65.f)return course(s,u);
        // Join the measured position of the water to the edge of the
        // cut. Interpolating a noisy offset into a flat one can turn
        // the terrain back on itself where a meander is at its widest.
        float f=Ropewalk::terrace(weir,s);
        if(f<=0)return course(s,u);
        float cut=u<=Ropewalk::rim?u:
            lerp(course(s,-65.f),Ropewalk::rim,(u+65.f)/(Ropewalk::rim+65.f));
        return f>=1?cut:lerp(course(s,u),cut,f);
    }
    float bankHeight(float s,float u)const{
        float near=shore(s),t=ease(0,76,near);
        float mid=.5f+.5f*cosf(.014f*s-1.48f*phase);
        float bluff=5.6f+8.23f*mid;
        auto plain=[&](float x){
            return 3.4f*sinf(s*.052f-.017f*x+phase)+1.76f*cosf(s*.023f+.046f*x);
        };
        float wave=4.26f*cosf(.077f*u+.017f*s)+2.56f*sinf(.111f*u-.028f*s+phase);
        float ridge=5.8f*ease(49,98,u)+bluff*ease(21,0,fabsf(u+11.f));
        float valley=ease(7.f,30.f,fabsf(u+55.f))*lerp(1.f,ease(7.f,34.f,fabsf(u-25.f)),feeder(s));
        float relief=plain(u)+2.21f+(wave*(1.f-.39f*ease(31.f,54.f,u))+ridge)*valley;
        float arm=channel(u),d=fabsf(u-arm);
        float wet=arm<0?1.f:feeder(s);
        float bank=ease(5.f,9.9f,d);
        float pool=.5f+.5f*sinf(.067f*s+phase+arm*.039f);
        float surface=plain(arm)+.11f-1.73f*pool;
        float raised=surface+bank*(2.15f+.36f*pool+.31f*sinf(.082f*s+u*.47f));
        float ground=t*lerp(relief,raised,wet*ease(22.f,8.4f,d));
        if(auto yard=works(s))return yard->floor(s,u,ground);
        return ground;
    }
    float grade(float s,float u)const{
        if(u>=-65.f){
            float y=bankHeight(s,u);
            if(u>=9.f||u<=-47.f||toBridge(s)>=26.f)return y;
            // Cut a level foot for the steps on the receiving ridge.
            // The spine of the ridge can meander by more than a bay.
            float x=lateral(s,u);
            float f=ease(26.f,10.f,toBridge(s))*ease(-37.f,-29.f,x)*ease(8.f,-6.f,x);
            return lerp(y,Ropewalk::shelf,f);
        }
        float f=Ropewalk::terrace(weir,s);
        if(f<=0)return bankHeight(s,u);
        float cut=u<=Ropewalk::rim?Ropewalk::base:
            lerp(bankHeight(s,-65.f),Ropewalk::base,ease(-65.f,Ropewalk::rim,u));
        return f>=1?cut:lerp(bankHeight(s,u),cut,f);
    }
    bool wet(float s,float u)const{
        if(auto yard=works(s);yard&&yard->mooring(s,u))return true;
        return fabsf(u+55.f)<5.f||(fabsf(u-25.f)<5.f&&feeder(s)>.422f);
    }
    Finish earth(float s,float u)const{
        float dist=shore(s);
        if(dist<8.f)return Finish::Stucco;
        if(fabsf(u)>117.f)return Finish::Basalt;
        if(u< -90.f&&Ropewalk::terrace(weir,s)>.975f)return Finish::Fired;
        if(dist<57.f&&fabsf(u+55.f)<6.7f)return Finish::Tile;
        return Finish::Leafage;
    }
    // Two masks are interpolated across each face. At the water they
    // carry depth and foam. On land they blend moss, silt and stone.
    Pigment sample(float s,float u,bool brook)const{
        float d=fabsf(u-channel(u));
        float h=.5f+.29f*sinf(.063f*u+.027f*s+phase)+.213f*cosf(s*.069f-u*.147f);
        float wetness=u< -15.f?1.f:feeder(s);
        if(brook){
            float shoal=ease(1.73f,5.04f,d);
            return Pigment::make(.11f+.56f*shoal+.32f*h,shoal*(.65f+.342f*h));
        }
        float seam=.51f+.31f*sinf(s*.043f+u*.21f)+.185f*sinf(u*.092f-s*.101f+phase);
        float worn=ease(9.6f,5.25f,d)*wetness+.8f*ease(103,120,fabsf(u));
        worn+=ease(18.f,3.2f,fabsf(u+10.f+4.f*sinf(s*.037f)))*ease(.17f,.61f,seam);
        float hue=.16f+.48f*h+.291f*seam+.06f*cosf(s*.39f-u*.87f);
        return Pigment::make(hue,worn);
    }
    Frame3 place(float s,float u,float rise=0)const{
        return weir.surface(s,lateral(s,u),grade(s,u)+rise);
    }
};

struct Sluice : Borough {
    Weir weir;
    Wetland marsh;
    int row,strip;
    float from,to,across;
    Frame3 local;
    Sluice(Cell id,u64 seed,int level=0):
        Borough(id,seed,level),weir(Weir::from(id,seed)),marsh(weir,seed),
        row(Weir::band(id)),strip(Weir::lane(id)),
        from(weir.end(row)),to(weir.end(row+1)),across(strip*Weir::across),
        local(weir.patch(row,strip).inverse()){
        ch.district=row<5?2:row<12?3:5;
    }
    Frame3 plane(float s,float x=0,float h=0)const{
        return local*marsh.place(lerp(from,to,s),across+x,h);
    }
    V site(float x,float t,float h=0)const{return plane(t,x,h).p;}
    void face(V a,V b,V c,Finish coat,bool brook=false){
        ch.shapes.push_back(Solid::face(a,b,c,brook?Kind::Channel:Kind::Cladding,brook?0:unsigned(coat)));
    }
    void ground(){
        // Retain the same boundary samples at every viewing distance. Each
        // triangle is both the physical floor and its visible surface.
        constexpr int n=16;
        constexpr float profile[]={-40,-35,-30,-25,-20,-15,-10,-5,0,5,10,15,
                                    17.04f,18.79f,20,21.61f,23.7f,25,26.29f,28.3f,30,31.21f,32.96f,35,40};
        constexpr int count=int(std::size(profile));
        V edge[count],rib[count];
        int last=strip==1?n:count-1;
        float interval=(to-from)/n;
        for(int i=0;i<=n;++i){
            float f=float(i)/n;
            float s=lerp(from,to,f);
            V before{},prev{},prior{},base{};
            V up=plane(f).b.y;
            float drop=13.f+4.5f*sinf(.0231f*s+marsh.phase);
            float prevX=0;
            for(int j=0;j<=last;++j){
                float x=strip==1?5.f*(j-n/2):profile[j];
                V p=site(x,f);
                V behind=(!i?p:edge[j]);
                V root=p-up*drop,oldRoot=i?rib[j]:root;
                if(i&&j){
                    float mid=s-interval*.5f;
                    float u=across+(x+prevX)*.5f;
                    Finish soil=marsh.earth(mid,u);
                    bool brook=marsh.wet(mid,u);
                    face(prior,base,root,Finish::Basalt);
                    face(root,oldRoot,prior,Finish::Basalt);
                    Pigment sw=marsh.sample(s-interval,across+prevX,brook);
                    Pigment se=marsh.sample(s-interval,across+x,brook);
                    Pigment nw=marsh.sample(s,across+prevX,brook);
                    Pigment ne=marsh.sample(s,across+x,brook);
                    // Interpolate along the flow, not a projection onto
                    // horizontal ground. Both shores agree on every seam.
                    sw.reach=se.reach=u8((255*(i-1)+n/2)/n);
                    nw.reach=ne.reach=u8((255*i+n/2)/n);
                    auto top=[&](V a,V b,V c,Pigment l,Pigment m,Pigment r){
                        if(brook||soil==Finish::Leafage)
                            ch.washes.push_back({ch.shapes.size(),{l,m,r}});
                        face(a,b,c,soil,brook);
                    };
                    if(len2(prev-behind)>len2(p-before)){
                        top(before,behind,p,sw,se,ne);
                        top(before,p,prev,sw,ne,nw);
                    }else{
                        top(before,behind,prev,sw,se,nw);
                        top(behind,p,prev,se,ne,nw);
                    }
                }
                prevX=x;
                if(i&&((j==0&&strip==-1)||(j==last&&strip==1))){
                    // The retaining wall follows the varying edge of the
                    // bluff. Turquoise coping gives way to dark cut basalt.
                    V v=plane(f,x).b.y;
                    V old=plane(float(i-1)/n,x).b.y;
                    float depth=13.f+4.5f*sinf(.0231f*s+marsh.phase);
                    float oldDepth=13.f+4.5f*sinf(.0231f*(s-interval)+marsh.phase);
                    V a=p,b=behind;
                    for(float k:{.681f,4.43f,27.f}){
                        V c=p-v*std::min(k,depth),d=behind-old*std::min(k,oldDepth);
                        Finish coat=k<1?Finish::Glazed:k<8?Finish::Stucco:Finish::Basalt;
                        if(!j){face(a,c,d,coat);face(d,b,a,coat);}
                        else{face(a,b,d,coat);face(d,c,a,coat);}
                        a=c;b=d;
                    }
                }
                prev=p;before=behind;edge[j]=p;
                base=root;prior=oldRoot;rib[j]=root;
            }
        }
    }
    // Each of the three basins has a different job. The channel turns
    // under a lintel, beds are cut into the slope and the dry bank carries
    // the machinery. No change of gravity is triggered at those crossings.
    void gazebo(float x,float f,float spread,float depth,float rise,bool shade){
        Frame3 a=plane(f,x,-1.41f);
        auto [u,v,w]=a.b;
        V base=a.p;
        auto q=[&](float l,float y,float d){return base+u*l+v*y+w*d;};
        // A thin vaulted roof is built in transverse sections. Its top
        // and the shaded lower arcade are both available to the runner.
        const float hip=rise+(shade?2.f:0.f);
        const float crown=hip+spread*(shade?.166f:.116f);
        auto ceiling=[&](float t,float z,float bias=0.f){
            float l=t*2-1.f;
            return q(l*spread*.5f,lerp(crown,hip,l*l)+bias,z);
        };
        int n=level==3?8:20;
        Road shell;
        shell.half=depth*.5f;shell.thick=shade?.424f:.81f;shell.marks=Roof|Courtyard|(shade?Shelter:Steam);
        shell.kind=Kind::Bend;
        for(int k=0;k<=n;++k){
            float t=float(k)/n;
            V along=norm(ceiling(t+.003f,0)-ceiling(t-.003f,0));
            Basis b=Basis::along(along,v);
            shell.points.push_back({ceiling(t,0),b});
        }
        shell.finish();ch.roads.push_back(std::move(shell));
        for(float side:{-1.f,1.f}){
            float dx=side*(spread*.5f-1.774f);
            for(float sign:{-1.f,1.f}){
                float z=sign*(depth*.5f-1.66f);
                V root=q(dx,-8.f,z),head=q(dx,hip+.18f,z);
                clad(root,{.93f,hip+8.18f,1.01f},shade?Finish::Glazed:Finish::Basalt,a.b);
                bar(head-v*4.88f,head-u*side*3.13f+v*.67f,.67f,.49f,Kind::Girder,Bay,v);
                if(!broad()){
                    tube(root+u*side*.633f,head+u*side*.633f,.182f,Kind::Pipe,Steam);
                    clad(q(dx,hip-.922f,z),{1.61f,.75f,1.514f},Finish::Warm,a.b);
                }
            }
            V sill=q(dx,hip-.481f,0);
            clad(sill,{.772f,.46f,depth-.734f},Finish::Wood,a.b);
            if(!broad()){
                // Concrete benches at the edge of the crop beds.
                V foot=plane(f,x+side*(spread*.5f-3.87f),-1.25f).p;
                clad(foot,{1.46f,2.08f,depth*.485f},Finish::Stucco,a.b);
                trough(foot+v*2.08f,depth*.481f,1.33f,.387f,Basis::along(u*side,v),0,.667f);
            }
            float z=(depth*.5f-.29f)*side;
            if(level>1)continue;
            for(int k=0;k<n;k++){
                V l=ceiling(float(k)/n,z,.093f),r=ceiling(float(k+1)/n,z,.093f);
                bar(l,r,.32f,.231f,Kind::Girder,Steam,v);
                if(shade&&k%4==0){
                    float xz=.5f*(depth-1.18f);
                    V start=ceiling((k+.5f)/n,side*xz,-.587f);
                    V end=start-v*.273f;
                    bar(start,end,.523f,.372f,Kind::Girder,Bay,v);
                }
            }
        }
        if(shade||broad())return;
        for(int i=-2;i<=2;++i){
            V foot=ceiling(.5f,depth*.158f*i,-1.58f);
            tube(foot,foot+v*1.291f,.086f,Kind::Pipe,Steam);
            box(foot,{3.62f,.251f,.671f},Kind::Glazing,Main,a.b);
        }
    }
    void header(float x,float f,float radius,float height,bool tower){
        auto a=plane(f,x);
        V v=a.b.y,u=a.b.x,w=a.b.z;
        V root=a.p,lip=root+v*height;
        float sump=radius*1.29f;
        tube(root-v*(radius+2),lip-v*.28f,radius,Kind::Tank,Intake);
        tube(root-v*2.1f,root+v*1.121f,sump,Kind::Tank,Steam);
        tube(lip-v*1.46f,lip,radius+1.15f,Kind::Tank,Steam);
        tube(lip,lip+v*.258f,radius*.86f,Kind::Channel);
        for(int k=0;k<(level>1?4:8);k++){
            float theta=tau*k/(level>1?4.f:8.f);
            V d=u*sinf(theta)+w*cosf(theta);
            Basis frame=Basis::along(d,v);
            V l=root+d*(radius+.48f);
            clad(l-v*radius,{.74f,height+radius-.91f,.834f},k%2?Finish::Glazed:Finish::Stucco,frame);
            if(tower&&k%2==0){
                V shoulder=lip+d*(radius+.56f);
                V neck=shoulder-d*(radius*.334f);
                V brim=neck+v*(height*.512f);
                tube(shoulder-v*.25f,brim,.211f+radius*.036f,Kind::Pipe,Steam);
                if(!k){
                    tube(brim-v*.24f-d*(radius*.667f+.22f),brim+v*.46f-d*(radius*.667f+.22f),
                         radius*.825f,Kind::Tank);
                }
            }
        }
        if(!broad()){
            V end=root-u*(radius+.911f)-w*1.74f;
            for(int i=0;i<3;i++){
                float h=height*(i+1)*.22f;
                tube(root+v*h,root+v*(h+.35f),radius+.59f,Kind::Pipe);
            }
            tube(end-v*1.18f,end+v*(height-.732f),.421f,Kind::Pipe,Steam);
        }
    }
    void archSite(){
        if(strip==-1){
            auto ward=marsh.works((from+to)*.5f);
            if(ward)Lockyard(*this,weir,*ward).build();
            if(Ropewalk::on(weir,row)){
                Highbank(*this,Ropewalk::plan(weir,seed,row)).build();
                return;
            }
            if(ward)return;
        }
        if(strip==-1){
            // Wheel houses sit beyond the far bank, while public shade
            // and access both span the water itself.
            if(row==0||row==6||row==14)
                gazebo(23.f,row==0?.63f:.5f,32.3f,row==6?26.92f:15.563f,row==0?6.98f:8.62f,true);
            if(row==3||row==9||row==12)
                gazebo(17.f,.462f,41.2f,17.82f,6.03f,false);
            if(row==1||row==2||row==7||row==8||row==10||row==15)
                header(-12.85f,.48f,8.1f,row==7?49.f:17.3f,row==1||row==7||row==10);
        }
        if(strip==0){
            if(row==0||row==15||((row==5||row==11)&&!marsh.works((from+to)*.5f)))
                header(-17.28f,row==5?.32f:.69f,9.8f,row==11?84.1f:31.74f,true);
            if(row==4||row==13)gazebo(15.26f,.41f,31.61f,27.43f,10.76f,true);
        }
        if(strip==1){
            if(row==1||row==5||row==12)
                gazebo(-12.3f,.48f,36.72f,25.36f,9.65f,false);
            if(row==2||row==6||row==11||row==14)
                header(11.68f,.68f,11.72f,row==6?61.8f:27.46f,row!=14);
        }
    }
    // Short, irregular basalt outcrops have landable caps. Splitting the
    // rim into faces keeps their actual silhouette usable as a foothold.
    void basalt(Frame3 root,float radius,float tall,Rng shape){
        auto [u,v,w]=root.b;
        V center=root.p+v*tall;
        int n=level>=2?6:8;
        V cap[8],low[8],hip[8];
        float start=shape.range(0,tau);
        V tilt=(u*shape.side()+w*shape.side())*.094f;
        for(int i=0;i<n;++i){
            float a=start+tau*i/n;
            V d=(u*cosf(a)+w*(sinf(a)*.737f))*radius*shape.range(.88f,1.18f);
            cap[i]=center+d*.76f+v*dot(tilt,d);
            hip[i]=center+d-v*radius*.381f;
            low[i]=root.p+d*1.155f-v*radius*1.341f;
        }
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            face(center,cap[j],cap[i],Finish::Leafage);
            face(cap[j],hip[i],cap[i],Finish::Basalt);
            face(hip[i],cap[j],hip[j],Finish::Basalt);
            face(hip[j],low[i],hip[i],Finish::Basalt);
            face(low[i],hip[j],low[j],Finish::Basalt);
        }
    }
    void hillside(size_t natural){
        Rng grove{ch.key+10365};
        // A clear channel at the water and two bridle paths farther up
        // the bank remain open. Lines between them are left unmarked.
        float path=(strip==-1?-55.f:strip==0?11.f:66.f)-across;
        bool wood=row<=3||row==8||row>=12;
        bool copper=row==2||row==8||row==9||row==13;
        auto clear=[&](V p,float radius){
            for(size_t k=natural;k<ch.shapes.size();++k){
                const auto& s=ch.shapes[k];
                if(s.near(p,radius))return false;
            }
            for(auto& roof:ch.roads)if(roof.near(p,radius))return false;
            return true;
        };
        int count=wood?24:13;
        for(int i=0;i<count;++i){
            Rng growth{hash64(grove.state+i+39)};
            float x=growth.range(-35.3f,35.3f),f=growth.range(.11f,.88f);
            float s=lerp(from,to,f);
            float u=marsh.lateral(s,across+x);
            if(strip<0&&Ropewalk::on(weir,row)&&u< -81.f)continue;
            if(marsh.toBridge(s)<13.42f&&u< -5.f)continue;
            float gap=fabsf(x-path);
            float high=growth.range(4.1f,8.76f);
            bool crag=i%5==3||(!wood&&i%3==0);
            float foot=crag?growth.range(2.65f,5.68f):high*.26f;
            if(gap<foot*1.45f+4.f||marsh.wet(s,across+x)||fabsf(x+across)>113.f)continue;
            auto root=plane(f,x,-.24f);
            if(auto yard=marsh.works(s)){
                auto site=yard->frame(weir).local(marsh.place(s,across+x).p);
                if(fabsf(site.x)<28.f+foot&&fabsf(site.z)<21.f+foot)continue;
            }
            if(!clear(root.p,foot+1.68f))continue;
            if(crag){
                float height=foot*growth.range(.41f,1.41f);
                basalt(root,foot,height,growth);
                if(level==0)prop(Monument::Reed,root.p+root.b.y*(height-.079f),root.b,1.37f);
            }else{
                if(!wood&&i>6)continue;
                bool bloom=copper?growth.chance(.67f):growth.chance(.145f);
                tree(root.p,high,bloom,root.b);
            }
        }
        if(broad())return;
        int sprays=strip<0?23:12;
        for(int i=0;i<sprays;++i){
            float f=grove.range(.061f,.943f);
            float x=strip<0?path+grove.side()*grove.range(6.04f,9.6f):grove.range(-36.66f,36.66f);
            if(fabsf(x-path)<4.97f)continue;
            if(strip==0&&marsh.toBridge(lerp(from,to,f))<4.7f&&x<1.f)continue;
            auto p=plane(f,x,-.134f);
            if(clear(p.p,.297f))prop(Monument::Reed,p.p,p.b,grove.range(.66f,1.92f));
        }
    }
    Chunk make(){
        ground();
        size_t natural=ch.shapes.size();
        archSite();
        hillside(natural);
        return std::move(ch);
    }
};
} // namespace gs
