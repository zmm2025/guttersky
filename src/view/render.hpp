#pragma once
#include "works.hpp"
#include "clothesline.hpp"
#include "lamps.hpp"
#include "transit.hpp"
#include "air.hpp"
#include "depth.hpp"
#include "tile.hpp"
#include "tile_storage.hpp"
#include "platform/files.hpp"
#include "camera.hpp"
#include "ribbon.hpp"

namespace gs {
struct Weather {
    V haze,shade,warm,accent;
    static V color(u32 c){return {float(c>>16)/255,float(c>>8&255)/255,float(c&255)/255};}
    static Weather mood(int i){
        using P=std::array<u32,4>;
        constexpr P tones[]={
            {0x88bfd3,0x153963,0xffdb9c,0xff4023},
            {0xf0915e,0x4f1e2d,0xffdd86,0xff4323},
            {0x69bdac,0x0a3444,0xe9fddc,0xff652d},
            {0x64839f,0x0a1733,0xe8f2ff,0xff5523},
            {0xf1b573,0x381823,0xffedaf,0xfc2b12},
            {0x1e405b,0x091123,0x639798,0xff7046}
        };
        auto &p=tones[i%6];
        return {color(p[0]),color(p[1]),color(p[2]),color(p[3])};
    }
    void update(int i,float dt){
        auto w=mood(i);
        haze=damp(haze,w.haze,.64f,dt);shade=damp(shade,w.shade,.64f,dt);
        warm=damp(warm,w.warm,.64f,dt);accent=damp(accent,w.accent,.64f,dt);
    }
    Color air()const{return {u8(haze.x*255),u8(haze.y*255),u8(haze.z*255),255};}
};
struct Frame {
    RenderTexture t{};
    void reset(int w,int h,ViewDepth* view=nullptr){
        if(t.id&&t.texture.width==w&&t.texture.height==h)return;
        clear();
        t.id=rlLoadFramebuffer();
        rlEnableFramebuffer(t.id);
        t.texture={rlLoadTexture(nullptr,w,h,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,1),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        t.depth={rlLoadTextureDepth(w,h,false),w,h,1,19};
        if(view)view->precision(t.depth.id,w,h);
        rlFramebufferAttach(t.id,t.texture.id,RL_ATTACHMENT_COLOR_CHANNEL0,RL_ATTACHMENT_TEXTURE2D,0);
        rlFramebufferAttach(t.id,t.depth.id,RL_ATTACHMENT_DEPTH,RL_ATTACHMENT_TEXTURE2D,0);
        if(view&&view->reversed&&!rlFramebufferComplete(t.id)){
            view->reversed=false;
            rlUnloadTexture(t.depth.id);
            t.depth.id=rlLoadTextureDepth(w,h,false);
            rlFramebufferAttach(t.id,t.depth.id,RL_ATTACHMENT_DEPTH,RL_ATTACHMENT_TEXTURE2D,0);
        }
        if(!rlFramebufferComplete(t.id))TraceLog(LOG_ERROR,"Framebuffer unsupported");
        rlDisableFramebuffer();
        SetTextureFilter(t.texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(t.texture,TEXTURE_WRAP_CLAMP);
    }
    void clear(){if(t.id)UnloadRenderTexture(t);t={};}
    ~Frame(){clear();}
};
struct Program {
    Shader program{};
    int shift=-1,rotation=-1,basin=-1;
    bool low=false;
    void load(Bundle &files,std::string name,bool fragment=false){
        std::string vs=fragment?"":files.text(name+".vert"),fs=files.text(name+".frag");
        constexpr char cue[]="#include \"breeze.vert\"";
        if(auto where=vs.find(cue);where!=std::string::npos)
            vs.replace(where,sizeof(cue)-1,files.text("breeze.vert"));
        program=LoadShaderFromMemory(fragment?nullptr:vs.c_str(),fs.c_str());
        if(!program.id||program.id==rlGetShaderIdDefault()){
            std::fprintf(stderr,"Could not compile %s\n",name.c_str());std::exit(3);
        }
        if(!fragment){shift=GetShaderLocation(program,"shift");rotation=GetShaderLocation(program,"axis[0]");basin=GetShaderLocation(program,"lowBank");}
    }
    void begin(){rlEnableShader(program.id);}
    void at(V v,Basis b={},bool valley=false){
        if(basin>=0&&low!=valley){
            float active=valley?1.f:0.f;
            rlSetUniform(basin,&active,RL_SHADER_UNIFORM_FLOAT,1);low=valley;
        }
        rlSetUniform(shift,&v,RL_SHADER_UNIFORM_VEC3,1);
        rlSetUniform(rotation,&b.x,RL_SHADER_UNIFORM_VEC3,3);
    }
    int loc(const char *name){return GetShaderLocation(program,name);}
    void set(const char* name,float n){int l=loc(name);if(l>=0)rlSetUniform(l,&n,RL_SHADER_UNIFORM_FLOAT,1);}
    void set(const char* name,V v){int l=loc(name);if(l>=0)rlSetUniform(l,&v,RL_SHADER_UNIFORM_VEC3,1);}
    void set(const char* name,V2 v){int l=loc(name);if(l>=0)rlSetUniform(l,&v,RL_SHADER_UNIFORM_VEC2,1);}
    void set(const char* name,Matrix mat){int l=loc(name);if(l>=0)rlSetUniformMatrix(l,mat);}
    ~Program(){if(program.id)UnloadShader(program);}
};
struct Tile {
    TileStorage::Mesh mesh;
    std::vector<Site> rotors;
    std::vector<TileSection> sections;
    int lod=4;
    V center{},half{};
    void publish(const TileGeometry& geometry,int detail){
        lod=detail;
        center=geometry.center;half=geometry.half;
        rotors=geometry.rotors;
        sections=geometry.sections;
    }
    void upload(const TileGeometry& geometry,int detail,TileStorage& store){
        store.upload(mesh,geometry.mesh);
        publish(geometry,detail);
    }
    bool visible(Frame3 pose,V eye,const std::array<V,5>& planes)const{
        if(!mesh.vertices())return false;
        V p=pose.point(center)-eye;
        for(V n:planes){
            V a=pose.b.local(n);
            if(dot(p,n)+half.x*fabsf(a.x)+half.y*fabsf(a.y)+half.z*fabsf(a.z)<-.1f)return false;
        }
        return true;
    }
};
struct Visible {Tile* tile;Frame3 pose;bool camera;bool cast;float nearZ,farZ;bool valley;};
struct Stream {
    struct Need {Cell id;Frame3 pose;float depth;int lod;bool visible,shadow;};
    // Declared first so the pages outlive every mesh that uses them.
    TileStorage store;
    // Transfer detail over several frames. The old geometry and all its
    // metadata stay together until the last vertex is in place. The
    // worker can keep preparing the skyline throughout the transfer.
    struct Stage {
        TileGeometry shape;
        TileStorage::Mesh mesh;
        Cell id{};
        int lod=4;
        bool active()const{return lod!=4;}
        void cancel(){lod=4;mesh.reset();}
        void begin(Cell cell,int level,TileGeometry& prepared){
            id=cell;lod=level;
            std::swap(shape,prepared);
        }
        bool advance(TileStorage& store,Tile& tile){
            if(!store.append(mesh,shape.mesh))return false;
            mesh.swap(tile.mesh);
            tile.publish(shape,lod);
            cancel();
            return true;
        }
    } stage;
    std::unordered_map<Cell,Tile,Hasher> tiles;
    std::vector<Need> order;
    struct Candidate {Cell id;float score;};
    std::vector<Candidate> fringe;
    std::vector<Visible> draws;
    struct Dial {Site site;Frame3 pose;double offset;};
    std::vector<Dial> clocks;
    std::vector<Placed<Site>> washing,cleaners,waterworks;
    std::vector<Placed<Site>> fans;
    std::vector<Placed<Hauler>> freight;
    std::vector<Placed<Scout>> scouts;
    std::vector<Placed<Cutter>> cutters;
    std::vector<Placed<LiftCar>> lifts;
    std::vector<Placed<BaleLift>> bales;
    std::vector<Placed<Porter>> porters;
    std::vector<Placed<DropForge>> presses;
    std::vector<Placed<Noria>> wheels;
    std::vector<Placed<ParcelHoist>> sorters;
    std::vector<Placed<WarpHoist>> spindles;
    TileGeometry scratch;
    TileWorker prep;
    PanelCuts panels;
    u64 seed=0;
    Cell focus{};
    float radius=0;
    int made=0,vertices=0,submitted=0,casters=0,pending=0,live=0,upgrades=0;
    bool background=true;
    float nearestGap=0;
    Cell atGap{};
    void update(City &city,Lens cam,float aspect,float range,bool prime){
        draws.clear();clocks.clear();washing.clear();cleaners.clear();fans.clear();freight.clear();scouts.clear();cutters.clear();lifts.clear();bales.clear();porters.clear();wheels.clear();presses.clear();sorters.clear();spindles.clear();order.clear();
        waterworks.clear();
        if(city.seed!=seed){seed=city.seed;stage.cancel();tiles.clear();}
        Cell mid=Fold::nearest(city.origin,cam.p);
        V x=cam.right(),y=norm(cross(x,cam.dir));
        float v=tanf(cam.fov*rad*.5f),u=v*aspect;
        float wPad=sqrtf(1.f+u*u),hPad=sqrtf(1.f+v*v);
        std::array<V,5> planes={cam.dir,cam.dir*u+x,cam.dir*u-x,cam.dir*v+y,cam.dir*v-y};
        float nearDetail=std::max(92.f,range*.091f),midDetail=range*.165f;
        int extent=int(ceilf(range/80))+2;
        // Turning round should not rebuild the other half of the skyline.
        // Recycle the cache by distance, independently of view direction or FPS.
        if(focus!=mid||radius!=range){
            focus=mid;radius=range;
            std::erase_if(tiles,[&](const auto &p){
                Cell d=p.first-mid;
                if(p.first.y)return len2(placement(city.origin,p.first,seed).p-cam.p)>sq(range+300.f);
                return std::abs(d.z)>Fold::repeat||std::abs(d.x)>extent+2||
                    len2(Fold::frame(city.origin,p.first).p-cam.p)>sq(range+295.f);
            });
        }
        fringe.clear();
        auto anticipate=[&](Cell id,float d,float forward){
            if(background&&!prime&&!tiles.contains(id))fringe.push_back({id,.43f*d-forward});
        };
        // Steps in the survey are not a distance bound. At mid-height the
        // nearest address changes by almost thirty rows in one tick. A full
        // turn in each direction keeps the same physical skyline available
        // across that change. Reject whole columns in the camera frame.
        for(int k=-Fold::repeat;k<=Fold::repeat;k++){
            Cell column{mid.x,0,mid.z+k};
            Frame3 z=Fold::frame(city.origin,column);
            if(len2(z.p-cam.p)>sq(range+170))continue;
            for(int i=-extent;i<=extent;i++){
                Cell id=column+Cell{i,0,0};
                Frame3 at=z;at.p.x+=span.x*i;
                V to=at.p-cam.p;
                float dist2=len2(to);
                if(dist2>sq(range+201))continue;
                float depth=dot(to,cam.dir);
                float pad=214.f;
                bool seen=depth>=-pad&&fabsf(dot(to,x))<=depth*u+pad*wPad&&fabsf(dot(to,y))<=depth*v+pad*hPad;
                bool shadow=dist2<sq(171.f);
                if(!seen&&!shadow){anticipate(id,sqrtf(dist2),depth);continue;}
                float dist=sqrtf(dist2);
                int lod=dist<nearDetail?0:dist<midDetail?1:dist<range*.31f?2:3;
                order.push_back({id,at,dist,lod,seen,shadow});
            }
        }
        auto addSurface=[&](Cell id,Frame3 at){
            V to=at.p-cam.p;
            float d=len(to),depth=dot(cam.dir,to);
            constexpr float pad=162.f;
            if(d>range+pad)return;
            bool seen=depth>=-pad&&fabsf(dot(to,x))<=depth*u+pad*wPad&&fabsf(dot(to,y))<=depth*v+pad*hPad;
            if(!seen&&d>=171.f){anticipate(id,d,depth);return;}
            order.push_back({id,at,d,d<nearDetail?0:d<midDetail?1:d<range*.31f?2:3,seen,d<171.f});
        };
        Weir::patches(city.origin,cam.p,range,seed,addSurface);
        Cradle::patches(city.origin,cam.p,range,seed,addSurface);
        std::sort(order.begin(),order.end(),[](auto &a,auto &b){return a.depth<b.depth;});
        int work=0;
        made=vertices=submitted=casters=pending=upgrades=0;nearestGap=range+500;
        auto wants=[&](Cell id,int lod){
            auto want=std::find_if(order.begin(),order.end(),[&](const Need& n){return n.id==id;});
            return want!=order.end()&&want->lod==lod;
        };
        if(stage.active()&&(prime||!tiles.contains(stage.id)||!wants(stage.id,stage.lod)))stage.cancel();
        prep.collect([&](Cell id,u64 key,int lod,TileGeometry& prepared,Chunk& chunk){
            auto entry=tiles.find(id);
            if(key!=seed)return;
            if(entry==tiles.end()){
                if(lod!=3)return;
                Frame3 pose=placement(city.origin,id,key);
                if(len2(pose.p-cam.p)>sq(range+242.f))return;
                tiles[id].upload(prepared,lod,store);made++;
                return;
            }
            if(entry->second.lod==lod||!wants(id,lod))return;
            if(lod<2)city.chunks.try_emplace(id,std::move(chunk));
            if(!prime&&!stage.active()&&lod<3&&prepared.mesh.data.size()>TileStorage::step){
                stage.begin(id,lod,prepared);
                return;
            }
            entry->second.upload(prepared,lod,store);
            made++;
        });
        if(stage.active()&&stage.advance(store,tiles.at(stage.id)))made++;
        for(auto &n:order){
            auto &tile=tiles[n.id];
            float limit=tile.lod==0?nearDetail:tile.lod==1?midDetail:range*.31f;
            bool generate=n.lod<tile.lod || (n.lod>tile.lod&&n.depth>limit+21);
            if(generate){
                bool urgent=n.depth<nearDetail-16.f&&tile.lod>1;
                if(background&&tile.lod<4&&!prime&&!urgent){
                    if(tile.lod>n.lod)upgrades++;
                    if(!prep.occupied()&&!stage.active())prep.submit(n.id,seed,n.lod);
                }else if(prime||work<45||urgent){
                    if(stage.active()&&n.id==stage.id)stage.cancel();
                    // A new view always gets a silhouette. Promote its
                    // existing geometry incrementally as the runner nears.
                    int lod=background&&!prime&&!urgent&&tile.lod==4?std::max(n.lod,2):n.lod;
                    if(lod<2)scratch.bake(city.get(n.id),seed,lod,panels);
                    else scratch.bake(City::build(n.id,seed,lod),seed,lod,panels);
                    tile.upload(scratch,lod,store);
                    work+=lod==0?14:lod==1?5:1;made++;
                }else{
                    pending++;
                    if(n.depth<nearestGap){nearestGap=n.depth;atGap=n.id;}
                }
            }
            if(tile.lod>3)continue;
            if(tile.lod<2){
                const auto &ch=city.get(n.id);
                for(auto& cart:ch.porters)porters.emplace_back(cart,n.pose);
                for(auto& press:ch.presses)presses.emplace_back(press,n.pose);
                for(auto& wheel:ch.wheels)wheels.emplace_back(wheel,n.pose);
                for(auto& mill:ch.cutters)cutters.emplace_back(mill,n.pose);
                for(auto& chain:ch.spindles)spindles.emplace_back(chain,n.pose);
                for(auto& chain:ch.sorters)sorters.emplace_back(chain,n.pose);
                for(auto& car:ch.lifts)lifts.emplace_back(car,n.pose);
                for(auto& bale:ch.bales)bales.emplace_back(bale,n.pose);
                if(ch.inspector)scouts.emplace_back(ch.inspector,n.pose);
                if(ch.activeFreight)freight.emplace_back(ch.route,n.pose);
                for(Site site:ch.sites){
                    if(site.type==Monument::Drying)
                        washing.emplace_back(site,n.pose);
                    if(site.type==Monument::Cleaners||site.type==Monument::LaundryWall)
                        cleaners.emplace_back(site,n.pose);
                    if(site.type==Monument::Condenser||site.type==Monument::SluiceDial)
                        waterworks.emplace_back(site,n.pose);
                    if(site.type==Monument::Roundel||site.type==Monument::ClockFace)
                        clocks.push_back({site,n.pose,Tramway::clockOffset(n.id,seed)});
                }
            }
            bool inside=n.visible&&tile.visible(n.pose,cam.p,planes);
            if(inside||n.shadow){
                for(const auto& rotor:tile.rotors)
                    if(n.shadow||len2(n.pose.point(rotor.at)-cam.p)<sq(rotor.size*59.f))
                        fans.emplace_back(rotor,n.pose);
                float z=dot(n.pose.point(tile.center)-cam.p,cam.dir);
                float half=dot(abs3(n.pose.b.local(cam.dir)),tile.half);
                draws.push_back({&tile,n.pose,inside,n.shadow,z-half-.02f,z+half+.02f,n.id.y==0});
            }
            if(inside)vertices+=tile.mesh.vertices();
        }
        // Prepare the blocks just outside the view cone in spare worker
        // time. Turning across a landing can reveal both sides of a folded
        // street at once. Prefer the nearer and more exposed silhouettes.
        if(!prep.occupied()&&!fringe.empty()){
            int count=std::min(int(fringe.size()),TileWorker::strip);
            std::partial_sort(fringe.begin(),fringe.begin()+count,fringe.end(),
                              [](auto a,auto b){return a.score<b.score;});
            Cell ids[TileWorker::strip];
            int needed=0;
            for(int i=0;i<count;i++)if(!tiles.contains(fringe[i].id))ids[needed++]=fringe[i].id;
            prep.skyline({ids,size_t(needed)},seed);
        }
        store.trim();
        live=int(tiles.size());
    }
    void draw(Program& prog,const Matrix& vp,V eye,bool shadow=false,float begin=0,float end=1660){
        int& total=shadow?casters:submitted;
        for(auto &d:draws)if(shadow?d.cast:d.camera&&d.farZ>begin&&d.nearZ<end){
            const auto& tile=*d.tile;
            prog.at(d.pose.p,d.pose.b,d.valley);
            total+=tile.mesh.draw([&](auto emit){
                if(!tile.sections.empty())return TileClip(vp,d.pose,eye).ranges(tile.sections,emit);
                emit(0,tile.mesh.vertices());
                return tile.mesh.vertices();
            });
        }
    }
};
struct Renderer {
    Program paint,depth,post,bloom;
    Frame color,shadow,figure,lightA,lightB;
    Stream stream;
    std::array<MeshBuffer,3> changes;
    unsigned frame=0;
    Batch dynamic;
    int shadowOnly=0,runnerEnd=0,runnerCount=0;
    V runnerCenter{};
    Clothesline lines;
    // Four poses form a short damped trail of the shoulders, hips, hands
    // and shoes. Rebase it across seams just like the runner's skeleton.
    struct Motion {
        V joints[24]{};
        double clock=-1.;
        Cell frame{};
        void advance(const Drape::Body& runner,const Vector4 *contact,City& city,double t){
            auto xyz=[](Vector4 a){return V{a.x,a.y,a.z};};
            V current[]={runner.head,runner.hip,xyz(contact[2]),xyz(contact[5]),xyz(contact[0]),xyz(contact[3])};
            float dt=float(t-clock);
            bool reset=clock<0.||dt<0.f||dt>.213f;
            if(!reset&&frame!=city.origin){
                Frame3 next=placement(city.origin,frame,city.seed);
                for(V& p:joints)p=next.point(p);
            }
            reset|=len2(current[1]-joints[1])>sq(4.8f);
            int steps=reset?1:std::clamp(int(ceilf(dt*120)),1,26);
            float blend=reset?1.f:1.f-expf(-dt/(steps*.079f));
            for(int k=0;k<steps;k++){
                for(int i=0;i<6;i++)joints[i]=lerp(joints[i],current[i],1.f/(steps-k));
                for(int i=6;i<24;i++)joints[i]=lerp(joints[i],joints[i-6],blend);
            }
            clock=t;frame=city.origin;
        }
        void apply(Program& pass){
            pass.set("brushing",clock<0.?0.f:1.f);
            if(clock>=0.)rlSetUniform(pass.loc("motion[0]"),joints,RL_SHADER_UNIFORM_VEC3,24);
        }
    } motion;
    Ribbon ribbon;
    Vector4 contact[6]{};
    Vector4 rings[12]{};
    int nrings=0;
    void shallows(const Runner& r){
        for(const auto& hit:r.wakes){
            float t=hit.age;
            if(t>=Runner::Wake::life)continue;
            V p=hit.at,n=hit.normal,f=hit.along;
            rings[2*nrings]={p.x,p.y,p.z,t};
            rings[2*nrings+1]={f.x,f.y,f.z,hit.strength};
            ++nrings;
            // Two small fans on either side of the sole. Each drop
            // follows a ballistic arc back into the local water plane.
            if(t>.491f)continue;
            V x=cross(f,n);
            Rng pick{hash64(hit.seed)};
            int count=int(9+hit.strength*16);
            for(int i=0;i<count;i++){
                float age=t-pick.range(0,.063f);
                float side=pick.side(),push=pick.range(.53f,1.91f)*hit.strength;
                float launch=pick.range(.864f,2.82f)*hit.strength;
                V along=(x*(side*push)+f*pick.range(-1.14f,1.018f));
                float size=pick.range(.011f,.035f)*hit.strength;
                V toe=p+x*(.051f*side)+f*pick.range(-.106f,.097f);
                float h=age*(launch-9.64f*age);
                if(age<=0||h<=0)continue;
                V center=toe+n*h+along*age;
                V speed=along+n*(launch-19.28f*age);
                Basis axes=Basis::along(speed,n);
                size*=ease(0,.042f,h);
                V arc=axes.z*size*(1.38f+.42f*len(speed));
                V a=axes.x*size,b=axes.y*size;
                Color dye=Batch::mat(Spindrift,.72f+.44f*sat(4.f*h));
                for(int k=0;k<4;k++){
                    dynamic.tri(center+arc,center+a,center+b,dye);
                    dynamic.tri(center-arc,center+b,center+a,dye);
                    V next=-a;a=b;b=next;
                }
            }
        }
    }
    void imprint(int i,V ankle,V toe,V sole,V hand){
        auto mark=[](V p)->Vector4{return {p.x,p.y,p.z,1.f};};
        V heel=ankle-sole*.052f-toe*.048f;
        contact[i*3]=mark(heel);
        contact[i*3+1]=mark(heel+toe*.21f);
        contact[i*3+2]=mark(hand);
    }
    Weather pal=Weather::mood(0);
    float scale=1,detail=1,ink=1;
    double travel=0,uploadMs=0;
    bool cast=true;
    int shadowSize=2048;
    bool prime=true;
    Texture2D silk{};
    ~Renderer(){if(silk.id)UnloadTexture(silk);}
    ViewDepth viewDepth;
    void init(Bundle& files){
        viewDepth.init();
        auto art=files.get("art/double-flight.png");
        Image image=LoadImageFromMemory(".png",art.data,art.size);
        if(image.data){
            silk=LoadTextureFromImage(image);
            UnloadImage(image);
            GenTextureMipmaps(&silk);
            SetTextureFilter(silk,TEXTURE_FILTER_TRILINEAR);
            SetTextureFilter(silk,TEXTURE_FILTER_ANISOTROPIC_8X);
            SetTextureWrap(silk,TEXTURE_WRAP_CLAMP);
        }
        paint.load(files,"print");depth.load(files,"shadow");post.load(files,"printpost",true);
        bloom.load(files,"bloom",true);
        dynamic.data.reserve(85000);
    }
    void begin(int w,int h){
        color.reset(std::max(64,int(w*scale)),std::max(64,int(h*scale)),&viewDepth);
        if(cast){
            shadow.reset(shadowSize,shadowSize);
            int n=shadowSize/2;
            figure.reset(n,n);
        }
        if(cast){
            int bw=color.t.texture.width/4,bh=color.t.texture.height/4;
            lightA.reset(bw,bh);lightB.reset(bw,bh);
        }
        dynamic.clear();shadowOnly=runnerEnd=runnerCount=nrings=0;ribbon.count=0;contact[0].w=0;
    }
    void glint(){
        int w=lightA.t.texture.width,h=lightA.t.texture.height;
        auto pass=[&](const Frame& src,const Frame& out,V2 d,float first){
            BeginTextureMode(out.t);
            BeginShaderMode(bloom.program);
            bloom.begin();bloom.set("stepUV",d);bloom.set("threshold",first);
            DrawTexturePro(src.t.texture,{0,0,float(src.t.texture.width),float(-src.t.texture.height)},
                {0,0,float(w),float(h)},{},0,WHITE);
            EndShaderMode();EndTextureMode();
        };
        pass(color,lightA,{1.f/w,1.f/h},1);
        pass(lightA,lightB,{1.f/w,0},0);
        pass(lightB,lightA,{0,1.f/h},0);
    }
    void interiors(const City& city,V eye){
        // A building on the dam can turn its floor onto either wall.
        // Send two full axes so the shade stays inside its own room.
        struct Candidate {const Placed<Enclosure>* room;float range;};
        constexpr int limit=6;
        Candidate closest[limit];
        int found=0;
        for(const auto& space:city.halls){
            V gap=abs3(space.pose.local(eye)-space.center)-space.half;
            float range=std::max({gap.x,gap.y,gap.z});
            if(range>=78.f)continue;
            if(found==limit&&range>=closest[limit-1].range)continue;
            int i=std::min(found,limit-1);
            for(;i>0&&closest[i-1].range>range;--i)closest[i]=closest[i-1];
            closest[i]={&space,range};
            found=std::min(found+1,limit);
        }
        Vector4 bounds[limit*5];
        int count=0;
        for(int i=0;i<found;i++){
            const auto& space=*closest[i].room;
            V c=space.pose.point(space.center),h=space.half;
            V mouth=space.outlet-space.center;
            float gain=ease(78,49,closest[i].range);
            bounds[count++]={c.x,c.y,c.z,space.pose.b.y.y};
            bounds[count++]={h.x,h.y,h.z,space.pose.b.y.z};
            bounds[count++]={space.light.x,space.light.y,space.light.z,gain};
            if(space.lantern)mouth={space.bendRadius,space.half.x-3-space.bendRadius,space.half.y-3-space.bendRadius};
            bounds[count++]={mouth.x,mouth.y,mouth.z,space.lantern?-6.f:space.market?-1.f-space.market:space.mill?-1.f:space.radius};
            V x=space.pose.b.x;
            bounds[count++]={x.x,x.y,x.z,space.pose.b.y.x};
        }
        if(count)rlSetUniform(paint.loc("chambers[0]"),bounds,RL_SHADER_UNIFORM_VEC4,count);
        rlSetUniform(paint.loc("boundsCount"),&count,RL_SHADER_UNIFORM_INT,1);
    }
    void lamps(const City& city,Lens camera){
        // Keep a short list of lights from physical fixtures. Their intensity
        // fades out before the collision neighbourhood is recycled.
        struct Point {V at;float radius;float rank;};
        std::array<Point,10> lamps{};
        int count=0;
        auto add=[&](V at,float radius){
            V delta=at-camera.p;
            float d=len2(delta);
            if(d>sq(22.f)||dot(delta,camera.dir)<-fabsf(radius))return;
            float rank=d/sq(radius);
            int slot=std::min(count,int(lamps.size())-1);
            if(count==int(lamps.size())&&lamps[slot].rank<=rank)return;
            while(slot&&lamps[slot-1].rank>rank){
                lamps[slot]=lamps[slot-1];slot--;
            }
            lamps[slot]={at,radius,rank};
            count=std::min(count+1,int(lamps.size()));
        };
        for(const auto &s:city.targets){
            if(s.kind==Kind::Lamp){
                if(s.key&Shelter)add(s.c-s.b.y*(s.r.y+.33f),s.key&Reverse?-9.7f:10.67f);
                else if(s.key&Overlook)add(s.c+s.b.y*(s.r.y-.19f),6.08f);
                else if(s.key&Station)add(s.c+Y*.5f,4.86f);
            }else if(s.kind==Kind::Shopfront&&s.key!=12){
                add(s.c+s.b.z*.79f+s.b.y*.38f,3.7f);
            }else if(s.kind==Kind::Cabin){
                add(s.c+s.b.z*(s.r.z+.89f)+Y*(std::min(2.91f,1.62f*s.r.y)-s.r.y),4.78f);
            }else if(s.kind==Kind::Power&&(s.key&Reverse))add(s.c,-4.65f);
        }
        for(auto &f:city.fields)if(!f.type)add(f.at+Y*.78f,-4.3f);
        for(auto& inspector:stream.scouts){
            auto pose=inspector.at(travel);
            if(pose.scan>.03f)add(inspector.pose.point(pose.look+Y*.493f),-2.96f*pose.scan);
        }
        Vector4 positions[10]{};
        for(int i=0;i<count;i++){
            auto &p=lamps[i];
            positions[i]={p.at.x,p.at.y,p.at.z,p.radius};
        }
        int l=paint.loc("fixture");
        if(l>=0)rlSetUniform(l,positions,RL_SHADER_UNIFORM_VEC4,count);
        int loc=paint.loc("fixtureCount");
        if(loc>=0)rlSetUniform(loc,&count,RL_SHADER_UNIFORM_INT,1);
    }
    void render(City &city,Lens camera,float time,float rush,float impact,float power,float dim=0){
        int w=color.t.texture.width,h=color.t.texture.height;
        float range=std::max(915.f,1330.f*detail);
        double start=GetTime();
        stream.update(city,camera,float(w)/h,range,prime);prime=false;
        uploadMs=(GetTime()-start)*1000.;
        auto place=[&](Frame3 pose,auto bake){
            size_t first=dynamic.data.size();
            bake();
            for(size_t i=first;i<dynamic.data.size();i++){
                auto &v=dynamic.data[i];v.pos=pose.point(v.pos);v.normal=pose.b*v.normal;
            }
        };
        if(runnerCount)motion.advance(lines.body,contact,city,travel);
        else motion.clock=-1.;
        lines.draw(dynamic,stream.washing,camera.p,travel,runnerCount!=0);
        for(auto& s:stream.cleaners)place(s.pose,[&]{
            WashArt(dynamic,s,0).laundry(travel,s.pose.local(camera.p));
        });
        for(auto& s:stream.waterworks)if(s.type==Monument::SluiceDial)place(s.pose,[&]{
            CondensingRoom(dynamic,s,0).needle(travel);
        });
        for(auto &s:stream.clocks)place(s.pose,[&]{
            MarketArt dial(dynamic,s.site,0);
            if(s.site.type==Monument::ClockFace)dial.towerHands(BellCourt::clock(travel));
            else dial.hands(Tramway::phase(travel,s.offset));
        });
        for(auto &s:stream.fans)place(s.pose,[&]{
            if(s.type==Monument::Exhaust){
                Architecture::rotor(dynamic,s,travel);
                return;
            }
            float t=time*(.12f+float(s.key%200)*.001f);
            float d=len(s.pose.point(s.at)-camera.p)/detail;
            int lod=d<65.f?0:d<201.f?1:2;
            Landmark(dynamic,s,lod).fan(t,9+int(s.key%5),lod);
        });
        for(auto &s:stream.freight)place(s.pose,[&]{
            float distance=len(s.pose.point(s.at(travel))-camera.p);
            Foundry(dynamic,s,travel,distance/detail).bake();
        });
        // Occlusion from the hull and each articulated pad stays local
        // to the stone it crosses, even in fully enclosed parts of the shaft.
        Vector4 prints[36]{};
        int nprints=0;
        auto footprint=[&](V foot,float radius){
            if(nprints==int(std::size(prints))||len2(foot-camera.p)>sq(39.f))return;
            prints[nprints++]={foot.x,foot.y,foot.z,radius};
        };
        Cradle::nearby(city.origin,camera.p,369.f,city.seed,[&](const Cradle& shaft,Frame3 pose){
            V eye=pose.local(camera.p);
            Lamplighter::traffic(shaft,travel,eye,371.f,[&](const Lamplighter& guard,int i,Frame3 f,float distance){
                if(dot(camera.dir,pose.point(f.p)-camera.p)<-19.f)return;
                if(distance<49.f){
                    footprint(pose.point(f.p-f.b.y*guard.platform),7.713f);
                    for(int leg=0;leg<4;leg++)footprint(pose.point(guard.leg(travel,i,leg).pad.p),2.749f);
                }
                place(pose,[&]{LighterArt(dynamic,guard,travel,i,distance/detail).bake();});
            });
        });
        Siphon::traffic(city.origin,camera.p,travel,travel,range,[&](const Siphon::Coach& car){
            place(car.frame,[&]{TransitArt{dynamic}.cableCar(car,len(camera.p-car.frame.p)/detail);});
        });
        for(int k:{-1,1}){
            auto f=Fold::frame(city.origin,k>0?Siphon::head:Siphon::tail);
            float d=len(camera.p-f.p);
            if(d<231.f)place(f,[&]{TransitArt{dynamic}.departures(k,travel,d);});
        }
        Tramway::traffic(city.origin,camera.p,travel,travel,city.seed,375.f,[&](const Tramway::Car &car){
            place(car.frame,[&]{
                TransitArt{dynamic}.coach(car,len(camera.p-car.frame.p)/detail);
            });
        });
        for(auto& chain:stream.spindles)place(chain.pose,[&]{
            TransitArt{dynamic}.winder(chain,travel,chain.pose.local(camera.p));
        });
        for(auto& sorter:stream.sorters)place(sorter.pose,[&]{
            TransitArt{dynamic}.mail(sorter,travel,sorter.pose.local(camera.p));
        });
        for(auto& press:stream.presses)place(press.pose,[&]{
            TransitArt{dynamic}.forge(press,travel,press.pose.local(camera.p));
        });
        for(auto& wheel:stream.wheels)place(wheel.pose,[&]{
            TransitArt{dynamic}.noria(wheel,travel,wheel.pose.local(camera.p));
        });
        for(auto& cart:stream.porters)place(cart.pose,[&]{
            TransitArt{dynamic}.porter(cart,travel,cart.pose.local(camera.p));
        });
        for(auto& bale:stream.bales)place(bale.pose,[&]{
            TransitArt{dynamic}.bale(bale,travel,bale.pose.local(camera.p));
        });
        for(auto &s:stream.lifts)place(s.pose,[&]{
            TransitArt{dynamic}.winch(s,travel,s.pose.local(camera.p));
        });
        for(auto &s:stream.cutters)place(s.pose,[&]{
            TransitArt{dynamic}.miner(s,travel,s.pose.local(camera.p));
        });
        for(auto &s:stream.scouts)place(s.pose,[&]{
            Survey{dynamic}.draw(s,travel,s.pose.local(camera.p));
        });
        Air drift{dynamic,time};
        drift.air(camera.p,city.origin,district(city.origin+sector(camera.p),city.seed),detail,city);
        for(const Field &f:city.fields){
            V along=f.axis*std::clamp(dot(camera.p-f.at,f.axis),0.f,f.height);
            if(len2(f.at+along-camera.p)<sq(f.silk?78.f:46.f))drift.zone(f,camera.p);
        }
        const int opaque=int(dynamic.data.size());
        for(auto& s:stream.waterworks)if(s.type==Monument::Condenser)place(s.pose,[&]{
            CondensingRoom(dynamic,s,0).fall(travel,s.pose.local(camera.p));
        });
        auto& live=changes[frame++%changes.size()];
        live.upload(dynamic,true);
        Basis axes=Weir::read(city.origin,camera.p,city.seed).axes;
        V zenith=axes.y;
        V sun=axes*norm(V{.58f,.79f,-.38f});
        constexpr float halfMap=61.f,lightNear=.5f,lightFar=298.f;
        V center=camera.p+camera.dir*19;
        if(cast){
            float step=2.f*halfMap/shadowSize;
            V axis=norm(cross(sun,zenith));
            for(V normal:{axis,cross(axis,sun)}){
                float u=dot(center,normal);
                center+=normal*(roundf(u/step)*step-u);
            }
        }
        Matrix light=MatrixMultiply(MatrixLookAt(center+sun*141,center,zenith),MatrixOrtho(-halfMap,halfMap,-halfMap,halfMap,lightNear,lightFar));
        rlDrawRenderBatchActive();
        rlDisableColorBlend();
        rlEnableDepthTest();rlEnableDepthMask();rlEnableBackfaceCulling();
        Matrix modelLight{};
        if(cast){
            BeginTextureMode(shadow.t);
            ClearBackground(WHITE);
            depth.begin();depth.set("lightVP",light);depth.set("clockTime",time);
            motion.apply(depth);
            stream.draw(depth,light,zero,true);
            depth.at(zero);live.draw(runnerEnd,opaque);
            rlDisableShader();EndTextureMode();
            // Reserve a small light frustum for the courier. A whole
            // district per map texel used to leave a hand just one pixel wide.
            if(runnerCount){
                modelLight=MatrixMultiply(MatrixLookAt(runnerCenter+sun*3.f,runnerCenter,zenith),
                                          MatrixOrtho(-1.76,1.76,-1.76,1.76,.25,24.25));
                BeginTextureMode(figure.t);
                ClearBackground(WHITE);
                depth.begin();depth.set("lightVP",modelLight);
                depth.at(zero);live.draw(0,runnerCount);
                rlDisableShader();EndTextureMode();
            }
        }
        BeginTextureMode(color.t);
        viewDepth.begin();
        ClearBackground(pal.air());
        paint.begin();
        motion.apply(paint);
        lamps(city,camera);
        rlSetUniform(paint.loc("markCount"),&ribbon.count,RL_SHADER_UNIFORM_INT,1);
        if(ribbon.count)rlSetUniform(paint.loc("mark[0]"),ribbon.contact.data(),RL_SHADER_UNIFORM_VEC4,3*ribbon.count);
        int contacts=paint.loc("contact[0]");
        if(contacts>=0)rlSetUniform(contacts,contact,RL_SHADER_UNIFORM_VEC4,6);
        rlSetUniform(paint.loc("ringCount"),&nrings,RL_SHADER_UNIFORM_INT,1);
        if(nrings)rlSetUniform(paint.loc("rings[0]"),rings,RL_SHADER_UNIFORM_VEC4,nrings*2);
        int list=paint.loc("prints"),total=paint.loc("printCount");
        if(total>=0)rlSetUniform(total,&nprints,RL_SHADER_UNIFORM_INT,1);
        if(list>=0&&nprints)rlSetUniform(list,prints,RL_SHADER_UNIFORM_VEC4,nprints);
        interiors(city,camera.p);
        paint.set("shadowProjection",2.f*halfMap*halfMap/(lightFar-lightNear));
        paint.set("lightVP",light);paint.set("eye",camera.p);paint.set("sun",sun);paint.set("gravityUp",zenith);
        paint.set("haze",pal.haze);paint.set("shade",pal.shade);paint.set("warm",pal.warm);paint.set("accent",pal.accent);
        paint.set("pressPhase",PrintHouse::phase(travel));
        paint.set("clockTime",time);paint.set("focusRange",range);paint.set("shadows",cast?1.f:0.f);
        paint.set("runnerCast",cast&&runnerCount?1.f:0.f);
        if(cast){
            int subject=4;rlSetUniform(paint.loc("runnerMap"),&subject,RL_SHADER_UNIFORM_INT,1);
            paint.set("runnerVP",modelLight);
            rlActiveTextureSlot(subject);rlEnableTexture(figure.t.depth.id);
            int unit=3;rlSetUniform(paint.loc("shadowMap"),&unit,RL_SHADER_UNIFORM_INT,1);
            rlActiveTextureSlot(3);rlEnableTexture(shadow.t.depth.id);rlActiveTextureSlot(0);
        }
        int cloth=2;
        rlSetUniform(paint.loc("silk"),&cloth,RL_SHADER_UNIFORM_INT,1);
        rlActiveTextureSlot(cloth);rlEnableTexture(silk.id);rlActiveTextureSlot(0);
        // An infinite reversed projection needs only one pass. Older GL
        // contexts get bounded near, street and skyline intervals instead.
        auto pass=[&](float nearClip,float farClip,bool water){
            bool reversed=viewDepth.reversed;
            Matrix vp=camera.vp(w,h,nearClip,farClip,reversed);
            paint.set("vp",vp);
            if(!water)stream.draw(paint,vp,camera.p,false,nearClip,farClip);
            paint.at(zero);
            if(water)live.draw(opaque);
            else live.draw(shadowOnly,opaque);
        };
        auto layers=[&](bool water){
            if(viewDepth.reversed||!viewDepth.range)return pass(.052f,1660.f,water);
            viewDepth.range(0.,.26);
            pass(.052f,1.66f,water);
            viewDepth.range(.26,.62);
            pass(1.6599f,52.57f,water);
            viewDepth.range(.62,1.);
            pass(52.569f,1660.f,water);
        };
        layers(false);
        if(live.vertices()>opaque){
            // Keep the depth of the walls and railings behind the falling
            // water. Otherwise the ink pass outlines each drop in black.
            rlDisableDepthMask();
            layers(true);
            rlEnableDepthMask();
        }
        viewDepth.end();
        rlActiveTextureSlot(cloth);rlDisableTexture();rlActiveTextureSlot(0);
        if(cast){rlActiveTextureSlot(3);rlDisableTexture();rlActiveTextureSlot(4);rlDisableTexture();rlActiveTextureSlot(0);}
        rlDisableShader();rlDisableDepthTest();rlEnableColorBlend();
        EndTextureMode();
        if(cast)glint();
        BeginShaderMode(post.program);
        post.begin();post.set("viewport",V2{float(w),float(h)});
        post.set("time",time);post.set("rush",rush);post.set("impact",impact);post.set("power",power);
        post.set("menuFade",dim);post.set("intensity",ink);
        post.set("enhanced",cast?1.f:0.f);
        post.set("depthMode",viewDepth.reversed?-1.f:viewDepth.range?1.f:0.f);
        post.set("viewTan",tanf(camera.fov*rad*.5f));
        post.set("sky",pal.haze);post.set("keyLight",pal.warm);
        post.set("frameX",axes.local(camera.right()));post.set("frameY",axes.local(norm(cross(camera.right(),camera.dir))));post.set("frameZ",axes.local(camera.dir));
        SetShaderValueTexture(post.program,post.loc("depths"),color.t.depth);
        if(cast)SetShaderValueTexture(post.program,post.loc("lightHaze"),lightA.t.texture);
        DrawTexturePro(color.t.texture,{0,0,float(w),float(-h)},{0,0,float(GetScreenWidth()),float(GetScreenHeight())},{},0,WHITE);
        EndShaderMode();
    }
};
} // namespace gs
