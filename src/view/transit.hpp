#pragma once
#include "architecture.hpp"
namespace gs {
struct TransitArt {
    Batch &m;
    void forge(const DropForge& h,double time,V eye){
        if(len2(h.base-eye)>sq(159.f))return;
        float t=h.phase(time),y=DropForge::die+DropForge::travel*h.stroke(time);
        bool near=len2(h.base-eye)<sq(65.f);
        V x=h.facing.x,z=h.facing.z;
        V head=h.at(0,y,0);
        m.casing(head+Y*.731f,{3.894f,1.274f,2.971f},.228f,Zinc,h.facing);
        m.box(head+Y*.11f,{2.673f,.22f,2.417f},Cinder,h.facing);
        m.box(head+Y*.972f,{3.944f,.317f,3.039f},Bronze,h.facing);
        m.pipe(head+Y*1.357f,h.at(0,9.342f,0),.798f,.789f,Steel,near?16:8);
        m.pipe(head+Y*1.293f,head+Y*1.723f,1.042f,1.091f,Cinder,near?16:8);
        V p=h.platform(time);
        m.casing(p-Y*.246f,{2.291f,.346f,2.382f},.079f,Vermilion,h.facing);
        m.box(p-Y*.051f,DropForge::load-X*.044f-Z*.047f-Y*.309f,Grating,h.facing);
        m.box(p-Y*.21f,{2.372f,.174f,2.504f},Cinder,h.facing);
        for(float k:{-1.f,1.f}){
            V chain=p+x*(k*1.008f)-z*1.144f;
            m.pipe(chain-Y*.034f,chain+Y*(h.base.y-p.y+9.244f),.041f,.041f,Black,6);
            m.box(p+z*.947f-Y*.029f+x*(k*.857f),{.397f,.067f,.13f},Yellow,h.facing);
            m.box(head+Y*.526f+x*(k*1.142f)+z*1.498f,{1.183f,.233f,.053f},Light,h.facing);
        }
        if(!near)return;
        V axle=h.at(-1.629f,10.389f,2.011f);
        float a=pi*h.stroke(time)+1.133f;
        for(int j=0;j<6;j++){
            V d=x*cosf(a)+Y*sinf(a);
            m.bar(axle+d*.141f,axle+d*1.498f,.173f,.091f,Bronze,1.f,z);
            a+=tau/6;
        }
        for(float f:{1.f,-1.f})m.band(axle+z*(.083f*f),x*f,Y,1.653f,.306f,Vermilion,22);
        m.pipe(axle-z*.631f,axle+z*.188f,.39f,.31f,Zinc,10);
        m.pipe(axle+z*.184f,axle+z*.216f,.224f,.224f,Apricot,10);
        // Each fleck starts at the die and cools before the next lift.
        if(t>.773f)return;
        Rng r{hash64(h.id+u64(floor(h.cycle(time))))};
        for(int i=0;i<61;i++){
            float age=t-r.range(0,.091f);
            if(age<0||age>r.range(.24f,.676f))continue;
            V v=x*r.range(-6.1f,6.1f)+Y*r.range(2.17f,7.8f)+z*r.range(1.16f,5.58f);
            V o=h.at(r.range(-1.127f,1.127f),DropForge::die,1.177f);
            V q=o+v*age-Y*(9.82f*age*age);
            if(q.y<h.base.y+.057f)continue;
            V tip=q+(v-Y*(19.64f*age))*.022f;
            m.bar(q,tip,.026f,.023f,age>.275f?Vermilion:age>.172f?Yellow:Light);
        }
    }
    void spray(const Noria& w,double time,int i,V seat){
        float level=w.axle.y-w.radius-Noria::offset+.5f*Noria::tray.y+Noria::water;
        V out=w.side();
        float a=w.angle(time,i),high=-cosf(a),dy=seat.y-level;
        // Spray from the leading edge as the scoop enters the race.
        // Each bead follows its own parabola before falling below the water.
        if(dy<2.1f){
            float t=std::remainder(a+w.contact(),tau)*float(Noria::turn/tau);
            if(t>0&&t<.996f)for(int j=0;j<18;++j){
                float dt=t-.021f*j;
                if(dt<0)continue;
                V pick=w.seat(time-dt,i);
                V root={seat.x+(j%7-3)*.529f,level,pick.z+1.531f*w.drive};
                float up=dt*((j%4)*.743f+1.841f-6.88f*dt);
                if(up<0.f)continue;
                V bead=root+Z*(dt*4.913f*w.drive)+Y*up+out*(dt*cosf(4.241f*j));
                m.pipe(bead,bead+Z*(w.drive*.139f)+Y*(.074f-.163f*dt),.054f,.018f,Foam,4,false);
            }
        }
        if(high>.954f){
            float spread=ease(.954f,.995f,high);
            V lip=seat+out*1.824f+Y*.813f;
            V a=lip;
            for(int j=1;j<=6;j++){
                float t=j/6.f;
                V d=lip+out*(3.191f-1.824f)*t-Y*(.697f*t*t)+Z*(t*.468f*w.drive);
                V edge=Z*(.873f*spread);
                m.quad(a-edge,a+edge,d+edge,d-edge,Runoff);
                m.quad(a+edge,a-edge,d-edge,d+edge,Runoff);
                a=d;
            }
        }
        if(sinf(a)>.11f&&dy>-.045f){
            for(int n=0;n<9;n++){
                float t=float(fmod(time*1.647+i*.137+n*.32156,1.));
                V root=w.seat(time-t*.46f,i)+out*((n%5-2)*.737f)+Y*(-.38f)+Z*(1.417f*w.drive);
                float rate=cosf(a-.249f*t)*w.radius*float(tau/Noria::turn);
                V end=root+Z*(w.drive*rate*.46f*t)-Y*(1.091f*t*t);
                if(end.y>level)m.pipe(end,end-Y*(.068f+.13f*t),.033f,.016f,Ice,4,false);
            }
        }
    }
    void noria(const Noria& w,double time,V eye){
        V p=w.axle,x=w.side();
        float r=w.radius,dist=len(p-eye);
        bool near=dist<62.f;
        int count=near?32:14;
        // Form the wheel as annular strips. The mitres follow a single
        // continuous circle, even as the spokes turn past their uprights.
        auto rim=[&](float inside,float outer,float mid,float width,Ink skin){
            V center=p+x*mid,half=X*(width*.5f);
            V a=w.radial(w.angle(time,0));
            for(int j=1;j<=Noria::links;++j){
                V d=w.radial(w.angle(time,0)+tau*j/Noria::links);
                V ai=center+a*inside,ao=center+a*outer;
                V di=center+d*inside,doo=center+d*outer;
                V h=half*(-w.drive);
                m.quad(ao-h,doo-h,doo+h,ao+h,skin);
                m.quad(ai+h,di+h,di-h,ai-h,skin,.782f);
                m.quad(ai+h,ao+h,doo+h,di+h,skin);
                m.quad(ao-h,ai-h,di-h,doo-h,skin);
                a=d;
            }
        };
        rim(r-.258f,r+.251f,0,.499f,Verdigris);
        rim(r-1.518f,r-1.262f,0,.32f,Bronze);
        m.pipe(p-x*.316f,p+x*1.136f,1.013f,1.013f,Zinc,count);
        m.pipe(p-x*.373f,p+x*.328f,1.378f,1.378f,Bronze,count);
        m.pipe(p-x*.403f,p-x*.349f,1.144f,1.163f,Cinder,count);
        m.band(p-x*.421f,Y,-Z*w.bank,.908f,.093f,Ice,count);
        m.pipe(p-x*.489f,p-x*.397f,.511f,.59f,Verdigris,10);
        for(int i=0;i<Noria::buckets;++i){
            float a=w.angle(time,i);
            V radial=w.radial(a);
            V brace=p+radial*r;
            m.bar(p+radial*.694f,brace,.382f,.442f,Zinc,1,X);
            if(near){
                V end=p+w.radial(a+pi/Noria::buckets)*(r-1.31f);
                m.bar(brace,end,.135f,.273f,Verdigris,1,X);
                V foot=p+radial*(r-1.38f);
                m.bar(foot,p+w.radial(a+pi/Noria::buckets)*(r-.132f),.108f,.257f,Bronze,1,X);
                m.bar(p+radial*.77f-x*.219f,foot-x*.219f,.098f,.071f,Verdigris,1,X);
                V bolt=p+radial*1.246f;
                m.pipe(bolt-x*.396f,bolt-x*.298f,.086f,.092f,Lime,6);
            }
            m.pipe(brace-x*.589f,brace+x*.293f,.364f,.366f,Bronze,10);
            // The basket floor pivots independently of the rim. The
            // raised back carries the dipper and its pouring lip.
            V seat=w.seat(time,i);
            Ink paint=i%5==0?Hibiscus:i%2==0?Ultramarine:Enamel;
            m.casing(seat-Y*.076f,{3.621f,.638f,3.177f},.183f,paint);
            V tread=seat+Y*.327f;
            m.box(tread,{3.743f,.164f,3.286f},Bronze);
            m.box(tread+Y*.046f,{3.541f,.103f,3.092f},Grating);
            V lip=seat+x*1.798f;
            m.box(lip+Y*.377f,{.144f,.927f,2.793f},Verdigris);
            for(float k:{-1.f,1.f}){
                m.box(seat+Z*(1.547f*k)-Y*.074f,{3.657f,.179f,.188f},Cinder);
                if(!near)continue;
                m.box(tread+Z*(1.595f*k)+Y*.069f,{3.659f,.063f,.081f},Suncloth);
                m.bar(brace-x*.353f,lip+Z*(k*1.25f)+Y*.719f,.134f,.132f,Bronze,1,x);
                m.box(seat+Z*(k*1.601f)-Y*.201f,{2.144f,.051f,.062f},Ice);
            }
            if(!near)continue;
            V front=seat-x*1.832f;
            m.box(front-Y*.05f,{.091f,.471f,2.83f},Zinc);
            for(float k:{-1.f,1.f}){
                m.box(front-x*.069f+Z*(k*.859f)-Y*.024f,{.054f,.113f,.88f},Ice);
                V rivet=front+Z*(k*1.136f)-Y*.192f;
                m.pipe(rivet-x*.091f,rivet,.044f,.046f,Bronze,6);
            }
            numeral(m,front-x*.08f-Y*.06f,Z*w.bank,Y,.326f,i,Suncloth);
            spray(w,time,i,seat);
        }
    }
    void porter(const Porter& cart,double time,V eye){
        auto s=cart.at(time);
        V a=s.base,bin=cart.load(s);
        float distance=len(a-eye);
        if(distance>122.f)return;
        V out=X*cart.bank;
        constexpr Ink shell[]={Suncloth,Enamel,Ultramarine,Fired};
        Ink paint=shell[cart.cargo];
        // Ceramic bumper with a recessed strip of proximity sensors.
        m.casing(a+Y*.461f,{1.829f,.653f,2.589f},.211f,Zinc);
        m.casing(a+Y*.984f,{1.767f,1.047f,2.613f},.263f,paint);
        m.casing(a+Y*1.525f,{1.83f,.209f,2.387f},.043f,Cinder);
        m.casing(bin,{1.184f,.473f,1.969f},.078f,Fir);
        m.box(bin+Y*.19f,{1.201f,.091f,1.986f},Lime);
        if(distance>76.f)return;
        float wave=sinf(float(fmod(time,18.0))*tau/3.f+cart.delay);
        for(float k:{-1.f,1.f}){
            V f=a+Z*(k*1.307f)+Y*.984f;
            m.casing(f,{1.362f,.462f,.153f},.163f,Cinder);
            m.casing(f+Z*(.092f*k)+X*(.317f*wave),{.437f,.236f,.114f},.08f,s.handing?Light:Ice);
            for(float u:{-1.f,1.f}){
                V foot=a+Z*(k*.803f)+X*(u*.736f)+Y*.328f;
                V axle=X*u;
                m.pipe(foot-axle*.134f,foot+axle*.24f,.326f,.326f,Rubber,10);
                m.pipe(foot+axle*.241f,foot+axle*.275f,.216f,.216f,Bronze,9);
                if(distance<26.f){
                    float t=a.z/.326f;
                    m.rect(foot+axle*.281f,(Y*cosf(t)+Z*sinf(t))*.177f,(Z*cosf(t)-Y*sinf(t))*(.042f*u),Cinder);
                }
                V tip=f+X*(u*.753f)-Y*.528f;
                m.box(tip,{.124f,.184f,.043f},k>0?Coral:Light);
            }
            V rail=bin+Z*(.722f*k);
            m.box(rail,{1.216f,.451f,.119f},Bronze);
            if(distance>36.f)continue;
            m.rect(rail+Y*.244f,X*.598f,-Z*.061f,Zinc);
            V panel=a+Y*1.038f+X*(.918f*k);
            m.casing(panel,{.116f,.622f,1.818f},.049f,paint);
            m.rect(panel+X*(.064f*k),-Z*(.528f*k),Y*.164f,Zinc);
            for(int j=0;j<=4;j++)
                m.rect(panel+X*(.078f*k)+Z*((j-2)*.191f),-Z*(.072f*k),Y*.107f,j==4?Cinder:Ice);
            numeral(m,panel+X*(k*.068f)-Z*.742f,-Z*k,Y,.327f,int(cart.id%10),Lime);
        }
        // A telescoping fork and two folding stays follow the actual tray.
        V shelf=a+Y*1.667f+out*(.992f*s.arm);
        m.box(shelf,{1.31f+s.arm*1.976f,.137f,1.63f},Verdigris);
        for(float k:{-1.f,1.f}){
            V anchor=a+out*.931f+Y*1.138f+Z*(k*.438f);
            V plate=bin+out*.43f-Y*.301f+Z*(k*.438f);
            V d=plate-anchor;
            V elbow=(anchor+plate)*.5f+norm(cross(d,Z*cart.bank))*sqrtf(std::max(.001f,.765f-.25f*len2(d)));
            m.bar(anchor,elbow,.193f,.18f,Cinder,1,Z);
            m.bar(elbow,plate,.138f,.144f,Yellow,1,Z);
            m.pipe(elbow-Z*.121f,elbow+Z*.121f,.117f,.117f,Bronze,7);
        }
        if(distance<39.f){
            V tag=bin+Y*.248f;
            m.rect(tag,Z*.433f,X*.297f,Plaster);
            for(int j=0;j<8;++j)
                m.rect(tag+Z*((j-3.7f)*.086f)+Y*.008f,Z*(j%3?.017f:.033f),X*.225f,Carbon);
        }
    }
    void tracks(Cell id,u64 seed,int lod){
        if(!Land::thoroughfare(id.x)||lod>1)return;
        // Each moulded rail is one continuous extrusion. Use the same six
        // bend samples as the pavement so the head never dives into the bed.
        for(int sign:{-1,1}){
            float trim=Borough::aisle(sign<0?id:id+CZ,seed);
            int bend=Fold::turn(id,sign);
            auto grade=Fold::grade(id,sign);
            float edge=Borough::streetEdge(id,sign);
            float seat=bend?edge-trim:edge;
            V across=X*sign,up=Y;
            V p={40.f,Borough::street,0};
            auto advance=[&](V q,V next){
                for(float side:{-1.f,1.f}){
                    V a=p+across*(side*.837f),b=q+across*(side*.837f);
                    auto strip=[&](float l,float y,float r,float h,Ink ink){
                        m.quad(a+across*l+up*y,b+across*l+next*y,
                               b+across*r+next*h,a+across*r+up*h,ink);
                    };
                    strip(-.17f,0,-.14f,.026f,Deep);
                    strip(-.14f,.026f,-.052f,.026f,Deep);
                    strip(-.052f,.026f,-.052f,.043f,Steel);
                    strip(-.052f,.043f,.052f,.043f,Steel);
                    strip(.052f,.043f,.052f,.026f,Steel);
                    strip(.052f,.026f,.14f,.026f,Deep);
                    strip(.14f,.026f,.17f,0,Deep);
                }
                p=q;up=next;
            };
            advance({40.f,Borough::street,sign*seat},Y);
            if(bend){
                float radius=trim/grade.ratio;
                for(int i=1;i<=Borough::bedSteps;i++){
                    float a=fabsf(grade.theta)*.5f*i/Borough::bedSteps;
                    advance({40.f,Borough::street+2.f*bend*radius*sq(sinf(.5f*a)),sign*(seat+radius*sinf(a))},
                            rotate(Y,X,-sign*bend*a));
                }
            }
            if(Tramway::station(id))for(float side:{-1.f,1.f})
                m.rect({40.f+side*1.755f,Borough::street+.043f,sign*9.f},X*.043f,-Z*9.f,Yellow);
        }
    }
    void miner(const Cutter& rig,double time,V eye){
        auto [x,y,z]=rig.rail;
        V p=rig.at(time),q=rig.tool(time);
        if(len2(p-eye)>sq(172.f))return;
        bool close=len2(p-eye)<sq(68.f);
        float bite=rig.bite(time);
        float angle=rig.phase(time)*tau*9.f;
        m.casing(p-y*1.543f,{6.12f,3.06f,7.376f},.382f,Yellow,rig.rail);
        m.casing(p-y*1.64f,{6.188f,1.846f,7.447f},.39f,Cinder,rig.rail);
        m.casing(p+x*2.161f+y*.562f,{1.782f,1.124f,4.152f},.14f,Vermilion,rig.rail);
        m.rect(p-x*.661f,x*1.86f,-z*3.325f,DarkPlate);
        m.rect(p-x*2.733f+y*.012f,x*.081f,-z*3.36f,Ice);
        m.box(p+x*4.33f-y*1.61f,{2.76f,1.87f,3.14f},Steel,rig.rail);
        m.pipe(q-z*2.54f,q+z*2.54f,1.717f,1.717f,DarkPlate,18);
        for(float side:{-1.f,1.f}){
            V face=p+z*(side*3.746f)-y*1.59f;
            m.rect(face,x*(side*2.751f),y*.662f,Deep);
            for(float u:{-2.18f,2.18f})
                m.rect(face+x*u+z*(side*.029f),x*(side*.283f),y*.228f,Light);
            for(float u:{-2.012f,1.903f}){
                V hub=p-y*2.924f+z*(side*2.527f)+x*u;
                m.pipe(hub-x*.53f,hub+x*.53f,.494f,.494f,Carbon,12);
                m.pipe(hub-x*.54f,hub+x*.54f,.28f,.28f,Enamel,10);
            }
            V pivot=p+x*3.07f-y*1.576f+z*(side*2.94f);
            V wrist=q+z*(side*2.841f);
            m.bar(pivot,wrist,1.047f,.896f,Yellow);
            m.pipe(pivot+y*.62f,wrist+y*.51f,.179f,.146f,Steel,7);
            m.pipe(wrist-z*.413f,wrist+z*.413f,.732f,.732f,Vermilion,12);
            if(close){
                m.band(wrist+z*(side*.422f),x*side,y,.51f,.116f,Chalk,16,angle*side,pi*1.36f);
                lettering(m,face+z*(side*.041f),x*side,y,.682f,"CUT",Suncloth);
                if(side>0)for(int i=-5;i<=5;i++){
                    V g=p+x*1.224f+y*.634f+z*(i*.328f);
                    m.rect(g,z*.064f,y*.367f,Carbon);
                }
                m.rect(p-y*1.641f-x*3.104f+z*(side*2.614f),z*.399f,y*.428f,Ice);
            }
        }
        if(close)lettering(m,p-x*.732f+y*.021f,x,-z,.914f,"SALT",Chalk);
        for(int row=-3;row<=3;row++){
            V at=q+z*(row*.711f);
            m.pipe(at-z*.189f,at+z*.189f,1.952f,1.952f,row%2?Coral:Steel,close?18:9);
            if(!close)continue;
            for(int j=0;j<10;j++){
                float a=angle+j*tau/10.f+row*.258f;
                Basis wheel=rig.rail.turn(z,a);
                m.box(at+wheel.x*2.041f,{.478f,.254f,.382f},j%3?Chalk:Yellow,wheel);
            }
        }
        if(close&&bite>.05f){
            Rng grit{rig.id};
            for(int i=0;i<44;i++){
                float t=fmodf(2.71f*rig.phase(time)*20.4f+grit.uniform(),1.f);
                V along=x*grit.range(.843f,2.26f)+z*grit.range(-1.13f,1.13f);
                V dust=q+x*1.793f+z*grit.range(-2.14f,2.14f)-along*t-y*(.32f+t*(1.271f+6.14f*t));
                float w=grit.range(.021f,.105f)*bite*(1.f-t);
                m.tri(dust+z*w,dust-z*w,dust+y*(w*3.19f),Batch::mat(i%5?Chalk:Light));
            }
        }
    }
    void cableCar(const Siphon::Coach& coach,float distance){
        constexpr float x=Siphon::width*.5f,z=Siphon::length*.5f;
        const auto& car=coach.trip;
        Ink trim=car.lane>0?Vermilion:Peacock;
        bool near=distance<116;
        m.casing(-Y*2.162f,{6.38f,3.483f,16.348f},.622f,trim);
        m.casing(-Y*3.407f,{6.032f,1.047f,16.123f},.338f,Black);
        m.casing(-Y*1.681f,{6.436f,1.938f,16.443f},.281f,Deep);
        m.casing(-Y*.373f,{6.52f,.726f,16.568f},.184f,China);
        m.box(-Y*.125f,{2*x,.25f,2*z},trim);
        if(distance>410.f)return;
        m.rect(Y*.012f,X*(x-.186f),-Z*(z-.182f),Zinc);
        for(int k:{-1,1}){
            V n=X*k,u=-Z*k;
            V side=n*3.23f-Y*1.623f;
            m.rect(side,u*8.124f,Y*.718f,Tint);
            V axle=Z*(k*Siphon::axle)-Y*3.958f;
            m.pipe(axle-X*2.176f,axle+X*2.176f,.381f,.381f,Steel,8);
            m.rect(n*3.218f-Y*2.773f,u*8.139f,Y*.142f,China);
            V end=Z*(k*8.235f)-Y*1.627f;
            m.rect(end,X*(k*2.913f),Y*.663f,SeaGlass);
            for(float sign:{-1.f,1.f}){
                V hub=axle+X*(sign*Siphon::flange);
                m.pipe(hub-X*.314f,hub+X*.314f,.639f,.639f,Carbon,near?16:8);
                m.pipe(hub+X*(sign*.237f),hub+X*(sign*.41f),.491f,.491f,Zinc,near?12:6);
                if(!near)continue;
                V lamp=V{sign*2.294f,-2.826f,k*8.164f};
                m.pipe(lamp,lamp+Z*(k*.101f),.291f,.26f,Black,10);
                m.pipe(lamp+Z*(k*.094f),lamp+Z*(k*.118f),.197f,.179f,
                       k==car.from?Vermilion:Light,10);
                m.box({sign*2.036f,-.402f,k*8.288f},{1.713f,.194f,.14f},Light);
                V press=hub+X*(sign*.424f);
                float angle=-car.distance/.643f;
                V a=V{0,cosf(angle),sinf(angle)};
                m.bar(press-a*.386f,press+a*.386f,.084f,.071f,Bronze,1.f,X);
            }
            if(distance>180.f)continue;
            m.rect(end+Z*(k*.028f),X*(k*.081f),Y*.687f,Deep);
            m.rect(end+Z*(k*.131f)+Y*1.143f,X*(k*.832f),Y*.128f,Carbon);
            lettering(m,end+Z*(k*.14f)+Y*1.143f,X*k,Y,.133f,"SIPHON",Light);
            for(int i=-4;i<=4;i++){
                V rim=side+u*(i*1.792f);
                m.rect(rim+n*.014f,u*.056f,Y*.758f,Black);
                if(i==4||!near)continue;
                V pane=rim+u*.895f+n*.023f;
                m.rect(pane+Y*.415f,u*.806f,Y*.059f,Ice);
                m.rect(pane+Y*.582f,u*.808f,Y*.025f,Chalk);
                m.rect(pane-Y*.582f,u*.79f,Y*.032f,Black);
                if(i!=-3&&i!=2)continue;
                V leaf=pane-Y*.312f+n*.027f;
                m.rect(leaf,u*.741f,Y*1.156f,China);
                m.rect(leaf+n*.01f+Y*.365f,u*.69f,Y*.681f,SlateGlass);
                m.rect(leaf+n*.022f,u*.023f,Y*1.162f,Carbon);
                m.rect(leaf+n*.032f-Y*.888f,u*.671f,Y*.087f,trim);
            }
            m.rect(n*(x-.408f)+Y*.022f,X*.086f,-Z*(z-.314f),Yellow);
            m.rect(n*(x-.628f)+Y*.027f,X*.07f,-Z*(z-.318f),DarkPlate);
            m.rect(Z*(k*7.856f)+Y*.021f,X*2.538f,-Z*.293f,Deep);
            if(!near)continue;
            for(int l=-5;l<=5;l++)
                m.rect(n*2.338f+Y*.031f+Z*(l*1.38f),X*.18f,-Z*.632f,Grating);
            V notice=Z*(k*6.517f)+Y*.031f;
            m.rect(notice,X*1.768f,-Z*.856f,trim);
            m.rect(notice+Y*.009f,X*1.698f,-Z*.786f,Carbon);
            lettering(m,notice+Y*.024f,X*(-k),Z*k,.421f,car.lane==1?"ALBATROSS":"PETREL",China);
            for(int j=-3;j<=3;j++){
                V vent=V{k*2.883f,.028f,2.044f*j};
                for(int l=-2;l<=2;l++)
                    m.rect(vent+Z*(l*.183f),X*.112f,-Z*.038f,Black);
            }
            for(int j=0;j<6;j++){
                V seam=n*(j+1.f)*.351f+Y*.026f;
                if(j==5)continue;
                m.rect(seam,X*.012f,-Z*5.331f,Steel);
            }
            m.rect(n*1.955f+Y*.032f,X*.151f,-Z*5.477f,Louver);
            V door=Z*(k*3.501f)+Y*.041f;
            m.rect(door,X*1.438f,-Z*.973f,DarkPlate);
            m.rect(door+Y*.012f,X*1.354f,-Z*.893f,Grating);
            m.rect(door+Y*.024f,X*.018f,-Z*.76f,Black);
            for(int sign:{-1,1}){
                V handle=door+X*(sign*.416f)+Y*.034f;
                m.rect(handle,X*.14f,-Z*.306f,Carbon);
                m.box(handle+Y*.018f,{.058f,.045f,.479f},Bronze);
            }
        }
        if(near){
            V center=Y*.032f;
            m.band(center,X,-Z,1.716f,.026f,Carbon,40);
            m.band(center,X,-Z,1.604f,.059f,China,40);
            m.band(center,X,-Z,1.421f,.145f,trim,40);
            m.band(center,X,-Z,.857f,.804f,Deep,40);
            // Winged badge inset into the cargo hatch.
            for(int k:{1,-1}){
                V root=center+Y*.02f;
                m.quad(root+Z*.362f,root+X*(k*.584f)-Z*.384f,root+X*(k*.156f)-Z*.249f,root,China);
            }
        }
    }
    void departures(int end,double time,float distance){
        constexpr float deck=Siphon::deck;
        auto trip=Siphon::next(time,end);
        int count=std::max(0,int(ceil(trip.remaining())));
        bool berth=trip.stopped();
        Ink lamp=berth?(count<=2?Vermilion:Light):Yellow;
        V u=X*end,n=Z*end;
        V top=Ropeway::board(end);
        m.casing(top,Ropeway::boardSize,.136f,Carbon);
        if(distance>144.f)return;
        V sign=top+n*.228f;
        m.rect(sign,u*3.25f,Y*.721f,Deep);
        V name=sign-u*1.147f+Y*.291f+n*.035f;
        lettering(m,name,u,Y,.408f,end>0?"SPRINGHEAD":"BRINE",Light);
        lettering(m,name-Y*.608f,u,Y,.254f,berth?"DEPARTS":"ARRIVES",Light);
        V dial=sign+u*2.408f+n*.018f;
        m.rect(dial,u*.768f,Y*.637f,Black);
        numeral(m,dial-u*.318f+n*.016f,u,Y,.897f,count/10,lamp);
        numeral(m,dial+u*.318f+n*.016f,u,Y,.897f,count%10,lamp);
        V flag=sign+u*1.051f+n*.014f;
        int dir=trip.lane*end;
        m.rect(flag,u*.433f,Y*.637f,trip.lane>0?Vermilion:Deep);
        arrow(m,flag+n*.023f,Y*(-dir),u*dir,.485f,Light);
        for(int side:{1,-1}){
            V p=Ropeway::leg(end,side);
            m.box(p,Ropeway::legSize,Bronze);
            m.box(p+Y*.897f,{.307f,.22f,.634f},Deep);
            V sill=X*(side*(Ropeway::inner-.159f))+Y*(deck+.043f);
            for(int i=-4;i<=4;i++)
                m.rect(sill+Z*(i*1.988f),X*.087f,-Z*.612f,side==trip.lane?lamp:Carbon);
        }
    }
    void mailVan(const Tramway::Car& car,float distance){
        constexpr float w=Tramway::width*.5f,h=Tramway::apron,d=Tramway::length*.5f;
        constexpr float bay=Tramway::opening,sill=Tramway::threshold;
        Ink trim=Tramway::direction(car.line)>0?Vermilion:Yellow;
        m.casing(Y*(sill*.5f),{w*2,sill,d*2},.044f,DarkPlate);
        m.casing(Y*(h-.14f),{w*2,.28f,d*2-.061f},.072f,trim);
        m.box(Y*(h-.292f),{w*2-.13f,.06f,2*bay+.51f},China);
        for(float k:{-1.f,1.f}){
            V n=Z*k,x=X*k;
            float depth=d-bay;
            V locker=n*(bay+.5f*depth)+Y*1.391f;
            m.casing(locker,{w*2-.022f,2.53f,depth-.007f},.082f,China);
            m.casing(n*(d+.157f)+Y*1.52f,{2.06f,2.36f,.45f},.123f,Rubber);
            V face=n*(bay-.009f);
            m.rect(face+Y*1.421f,-x*1.156f,Y*1.136f,Slate);
            m.rect(face+Y*1.86f-n*.007f,-x*1.064f,Y*.459f,Tint);
            m.rect(face+Y*.709f-n*.008f,-x*1.06f,Y*.348f,Louver);
            V beam=x*w;
            m.rect(beam+Y*(h-.14f)+x*.004f,-n*2.842f,Y*.069f,car.stopped?Ice:DarkPlate);
            if(distance>143)continue;
            for(float j:{-1.f,1.f}){
                V casing=locker+X*(j*(w-.004f));
                m.rect(casing,-Z*(j*(.5f*depth-.094f)),Y*.777f,trim);
                m.rect(casing+X*(j*.006f)+Y*.39f,-Z*(j*.422f),Y*.189f,Black);
                m.rect(casing+X*(j*.013f)+Y*.39f,-Z*(j*.331f),Y*.057f,car.stopped?Light:Yellow);
                V grip=n*(bay-.074f)+X*(j*1.137f);
                m.pipe(grip+Y*.376f,grip+Y*2.622f,.036f,.036f,Yellow,6);
                V wheel=n*3.39f+X*(j*.917f)+Y*.282f;
                m.pipe(wheel-X*.227f,wheel+X*.227f,.36f,.36f,Carbon,10);
            }
            V edge=Y*(sill+.011f)+x*(w-.152f);
            m.rect(edge,x*.082f,-n*(bay-.071f),Yellow);
            V strip=Y*(h-.329f)+x*.718f;
            m.rect(strip,x*.065f,n*(bay-.13f),Light);
            if(distance>65.f)continue;
            m.rect(face-n*.013f+Y*2.395f,-x*1.117f,Y*.102f,DarkPlate);
            lettering(m,face-n*.021f+Y*2.396f,-x,Y,.139f,"PARCELS",Chalk);
            m.rect(face-n*.016f+Y*1.243f,-x*1.146f,Y*.061f,Yellow);
            for(float j:{-.54f,0.f,.54f})
                m.rect(face-n*.016f+Y*1.86f+x*j,-x*.014f,Y*.458f,Steel);
            V plate=beam+Y*(h-.14f)+x*.011f;
            m.rect(plate,-n*1.37f,Y*.116f,Carbon);
            lettering(m,plate+x*.01f,-n,Y,.156f,"NIGHT POST",Light);
            m.rect(edge+Y*.007f-x*.246f,x*.023f,-n*(bay-.073f),Chalk);
        }
        if(distance>163)return;
        m.rect(Y*(sill+.005f),X*.948f,-Z*(bay-.057f),Grating);
        m.rect(Y*(h+.004f),X*1.083f,-Z*3.928f,Steel);
        m.rect(Y*(h+.01f),X*.738f,-Z*.769f,Black);
        numeral(m,Y*(h+.018f),X,-Z,.88f,car.n+1,Chalk);
    }
    void coach(const Tramway::Car& car,float distance){
        if(car.open()){mailVan(car,distance);return;}
        constexpr float a=Tramway::width*.5f,b=Tramway::apron,c=Tramway::length*.5f;
        bool close=distance<78,nearby=distance<159;
        Ink trim=imod(car.line,10)==0?Vermilion:Yellow;
        m.casing(Y*1.64f,{2*a,2.44f,2*c-.12f},.19f,China);
        m.casing(Y*.52f,{2*a-.08f,.73f,2*c-.034f},.13f,Deep);
        m.casing(Y*(b-.13f),{2*a-.16f,.26f,2*c},.1f,trim);
        if(!nearby)return;
        for(int k:{-1,1}){
            V n=X*k,u=-Z*k;
            V p=n*(a+.01f);
            m.rect(p+Y*1.9f,u*(c-.11f),Y*.61f,Carbon);
            m.rect(p+Y*.87f,u*(c-.096f),Y*.184f,trim);
            m.rect(p+Y*2.56f,u*(c-.12f),Y*.047f,trim);
            for(int i=-2;i<=2;i++){
                float z=i*1.476f;
                V glass=p+Y*1.964f+u*z+n*.007f;
                bool door=(std::abs(i)==1);
                if(door){
                    V panel=glass-Y*.33f;
                    m.rect(panel,u*.72f,Y*1.09f,Slate);
                    m.rect(panel+n*.006f,u*.673f,Y*1.04f,trim);
                    m.rect(glass+n*.011f,u*.58f,Y*.475f,Tint);
                    if(close){
                        m.rect(panel+n*.018f,u*.038f,Y*1.04f,Carbon);
                        m.rect(panel+n*.022f+Y*.964f,u*.42f,Y*.056f,car.stopped?Light:Yellow);
                    }
                }else{
                    m.rect(glass,u*.65f,Y*.513f,Tint);
                    m.rect(glass+n*.005f+Y*.368f,u*.6f,Y*.07f,Light);
                    if(close){
                        m.rect(glass+n*.008f+u*.21f,u*.016f,Y*.52f,Deep);
                        m.rect(glass+n*.017f-Y*.35f,u*.57f,Y*.035f,Yellow);
                    }
                }
            }
            if(!close)continue;
            V route=p+Y*1.157f+n*.009f;
            lettering(m,route,u,Y,.168f,car.line?"WEST":"NINE",Deep);
            for(float track:{-1.f,1.f}){
                V wheel=Z*track*2.81f+n*.8f+Y*.299f;
                m.pipe(wheel-n*.21f,wheel+n*.21f,.367f,.367f,Carbon,11);
                m.pipe(wheel+n*.19f,wheel+n*.27f,.192f,.192f,Metal,9);
                V box=p*.84f+Z*track*2.54f+Y*.35f;
                m.box(box,{.15f,.33f,1.77f},Slate);
            }
        }
        for(float k:{-1.f,1.f}){
            V hub=Z*(k*(c-.039f));
            V n=Z*k,x=X*k;
            if((k<0&&car.first)||(k>0&&car.last)){
                V pane=hub+Y*1.923f+n*.02f;
                m.rect(pane,x*1.183f,Y*.74f,Deep);
                m.rect(pane+n*.01f-Y*.09f,x*1.084f,Y*.487f,Glass);
                m.rect(pane+n*.018f+Y*.498f,x*.94f,Y*.151f,Black);
                if(close)lettering(m,pane+n*.027f+Y*.498f,x,Y,.178f,
                    k<0?"RESERVOIR":"FERRY",Yellow);
                for(float edge:{1.f,-1.f}){
                    V foot=hub+x*(edge*.87f)+Y*.864f;
                    m.casing(foot,{.555f,.397f,.127f},.081f,Black);
                    m.casing(foot+n*.065f,{.378f,.12f,.072f},.039f,
                        k*float(imod(car.line,10)==0?1:-1)<0?Light:Vermilion);
                }
                m.box(hub+Y*.352f,{2.21f,.18f,.117f},Metal);
            }else{
                m.casing(hub+Y*1.52f+n*.174f,{2.06f,2.36f,.481f},.148f,Rubber);
                if(close)m.casing(hub+Y*1.52f+n*.182f,{2.15f,2.4f,.065f},.112f,Metal);
            }
        }
        if(!close)return;
        V top=Y*(b+.004f);
        m.rect(top,X*1.041f,-Z*3.89f,Steel);
        m.rect(top+Y*.004f,X*.823f,-Z*2.628f,DarkPlate);
        for(float k:{-1.f,1.f}){
            m.rect(top+Y*.012f+X*.964f*k,X*.047f,-Z*3.84f,Chalk);
            m.rect(top+Y*.009f+Z*1.82f*k,X*.684f,-Z*.687f,Grating);
            m.rect(top+Y*.012f+Z*3.423f*k,X*.91f,-Z*.061f,Yellow);
        }
        m.rect(top+Y*.012f,X*.685f,-Z*.681f,Deep);
        numeral(m,top+Y*.014f,X,-Z,.795f,car.n+1,Chalk);
    }

    void winder(const WarpHoist& line,double time,V eye){
        // The travelling cases carry a bolt of fabric. The flat lid is
        // supported by the two cheek plates, clear of the turning axle.
        // Each stroke finishes on the impact in the mill recording.
        // A short dwell lets the comb beat the weft down at the selvage.
        float angle=tau*Loom::cycle(time-.087,2);
        float c=cosf(angle),position=c*(1.382f-.382f*c*c);
        float stroke=ease(.74f,1.f,fabsf(c));
        for(float level:Loom::frames){
            V base={line.axle.x,level,line.axle.z};
            if(len2(base-eye)>sq(69.f))continue;
            for(float sign:{-1.f,1.f}){
                V n=Z*sign;
                V p=base+n*1.362f+Y*2.352f;
                V s=p+X*(2.365f*position*sign);
                m.casing(s,{1.22f,.405f,.223f},.098f,Hibiscus);
                m.pipe(s-X*.511f+n*.124f,s+X*.511f+n*.124f,.08f,.08f,Light,6);
                V reed=p+n*.192f+Y*(.936f-.52f*stroke);
                m.box(reed,{6.23f,.182f,.113f},Bronze);
                for(float k:{-1.f,1.f})
                    m.box(reed+X*(2.867f*k)+Y*.299f,{.122f,.617f,.096f},Apricot);
            }
        }
        float phase=line.angle(time);
        for(float sign:{1.f,-1.f}){
            V origin=line.axle+X*(sign*line.gauge);
            for(float h:{0.f,line.rise}){
                V p=origin+Y*h;
                if(len2(p-eye)>sq(131.f))continue;
                V out=X*sign;
                for(int j=0;j<6;j++){
                    float t=phase+j*tau/6;
                    V spoke=Y*sinf(t)-Z*cosf(t);
                    m.bar(p+spoke*.676f,p+spoke*(line.radius-.11f),.286f,.283f,Bronze,.91f,X);
                }
                for(float side:{1.f,-1.f}){
                    V c=p+out*(side*.21f);
                    m.band(c,Y,Z*(side*sign),line.radius+.187f,.649f,Verdigris,26);
                    m.band(c+out*(side*.021f),Y,Z*(side*sign),line.radius-.229f,.062f,Light,26);
                }
                m.pipe(p-out*.327f,p+out*.352f,.914f,.815f,Bronze,14);
            }
        }
        for(int j=0;j<line.slots;j++){
            V p=line.center(time,j);
            float distance=len(p-eye);
            if(distance>154.f)continue;
            Ink dye=j%6==0?Hibiscus:j%6==1?Ultramarine:j%6==2?Enamel:j%6==3?Apricot:j%6==4?SeaGlass:Petal;
            V deck=p+Y*(line.tray.y*.5f),base=p-Y*1.744f;
            m.casing(deck-Y*.226f,{line.tray.x,.452f,line.tray.z},.127f,Verdigris);
            m.casing(base+Y*.14f,{5.971f,.352f,3.428f},.149f,Bronze);
            m.pipe(p-X*2.37f,p+X*2.37f,1.254f,1.254f,dye,distance<50?18:9);
            for(float sign:{-1.f,1.f}){
                V side=X*sign,q=p+side*2.651f;
                m.casing(q-Y*.084f,{.53f,2.893f,3.172f},.132f,Cinder);
                m.pipe(q+side*.219f,q+side*.482f,.84f,.785f,Bronze,10);
                if(distance>=65.f)continue;
                m.pipe(q+side*.484f,q+side*.635f,.584f,.583f,Slate,12);
                V spin=Y*cosf(phase*.582f+j)+Z*sinf(phase*.582f+j);
                m.bar(q+side*.661f-spin*.318f,q+side*.661f+spin*.318f,.073f,.038f,Light,1,side);
                V rim=p+Z*(sign*1.825f)+Y*1.555f;
                m.rect(rim,X*(sign*2.564f),Y*.085f,dye);
                m.rect(rim+Z*(sign*.012f),X*(sign*.73f),Y*.043f,Light);
                m.pipe(p+side*2.199f,p+side*2.31f,1.29f,1.29f,Chalk,18);
            }
            if(distance>=49.f)continue;
            for(int i=-8;i<=8;i++){
                V q=p+X*(i*.24f);
                m.pipe(q-X*.025f,q+X*.025f,1.262f,1.262f,i%5?dye:Suncloth,18,false,i%3?.805f:1.131f);
            }
            m.rect(deck+Y*.006f,X*2.86f,-Z*1.513f,Grating);
            for(float k:{-1.f,1.f}){
                V q=deck+Y*.019f+Z*(k*1.622f);
                m.rect(q,X*2.581f,-Z*.046f,Suncloth);
                m.rect(deck+Y*.013f+X*(k*1.692f),X*.39f,-Z*1.215f,Bronze);
            }
        }
    }
    void mail(const ParcelHoist& chain,double t,V eye){
        V mid=chain.axle+Y*(chain.rise*.5f);
        float d=len(eye-mid);
        if(d>192.f)return;
        const bool close=d<62.f;
        float a=chain.angle(t);
        float r=chain.radius;
        for(float k:{1.f,-1.f}){
            V lower=chain.axle+X*(k*chain.gauge);
            for(V origin:{lower,lower+Y*chain.rise}){
                V pivot=origin+X*k*.151f;
                if(close){
                    m.band(pivot,Z*k,-Y,r+.046f,.283f,Hibiscus,32);
                    m.band(pivot+X*k*.012f,Z*k,-Y,r-.092f,.041f,Suncloth,32);
                }
                for(int j=0;j<8;j++){
                    float theta=a+j*pi*.25f;
                    V h=Z*cosf(theta)-Y*sinf(theta);
                    m.bar(pivot+h*.252f,pivot+h*(r-.26f),.178f,.135f,j?Enamel:Lime,1,X);
                    if(close)m.pipe(pivot+h*r-X*.059f,pivot+h*r+X*.059f,.097f,.089f,Sandstone,6);
                }
                m.pipe(pivot-X*.248f,pivot+X*.248f,.417f,.417f,Steel,12);
            }
        }
        for(int i=0;i<chain.slots;++i){
            V p=chain.center(t,i);
            V top=chain.deck(t,i);
            const Ink livery[]={Ultramarine,Enamel,Fir,Hibiscus,Enamel};
            Ink tint=livery[i%5];
            V r=chain.tray*.5f;
            m.casing(p,chain.tray,.137f,tint);
            if(!close)continue;
            for(float k:{1.f,-1.f}){
                V face=p+Z*(k*(r.z+.009f));
                m.rect(face,X*(k*1.29f),Y*.494f,Cinder);
                V at=face+Z*(k*.01f);
                m.rect(at,X*(k*1.194f),Y*.432f,Enamel);
                for(int box=0;box<3;box++){
                    float x=.781f*(box-1)*k;
                    V parcel=at+X*x-Y*.048f+Z*(k*.016f);
                    m.rect(parcel,X*(k*.363f),Y*.317f,(i+box)%3?Sandstone:Lime);
                    m.rect(parcel+Z*(k*.006f),X*(k*.046f),Y*.316f,Bark);
                    m.rect(parcel+X*(k*.17f)+Z*(k*.011f)+Y*.087f,X*(k*.098f),Y*.066f,Light);
                }
                V pin=p+X*(r.x*k);
                m.pipe(pin,pin+X*(k*(chain.gauge-r.x)),.121f,.159f,Deep,7);
                V label=pin+X*(k*.023f)-Z*.623f;
                m.rect(label,-Z*(k*.248f),Y*.294f,Lime);
                numeral(m,label+X*k*.008f,-Z*k,Y,.472f,(i+1)%10,Deep);
                m.rect(top+X*(k*1.154f)+Y*.012f,X*.072f,-Z*.924f,Suncloth);
            }
            m.rect(top+Y*.006f,X*1.046f,-Z*.971f,Grating);
        }
    }
    void bale(const BaleLift& lift,double time,V eye){
        V top=lift.top(time),head=lift.lower+Y*(lift.rise+5.527f);
        if(len2(top-eye)>sq(185.f))return;
        bool near=len2(top-eye)<sq(62.f);
        float height=lift.travel(time);
        float angle=height/.324f;
        auto tint=lift.cloth?GreenCanvas:BlueCanvas;
        m.box(top-Y*.509f,{1.493f,.15f,2.692f},Fir);
        m.casing(top-Y*.22f,{1.418f,.44f,2.607f},.096f,tint);
        for(float k:{-1.f,1.f}){
            m.box(top-Y*.416f+X*(k*.702f),{.094f,.296f,2.684f},Steel);
            V belt=top+Z*(k*.726f);
            m.rect(belt+Y*.006f,X*.684f,-Z*.05f,Lime);
            if(near)for(float side:{-1.f,1.f}){
                V a=belt+X*(side*.717f);
                m.rect(a-Y*.186f,-Z*(side*.05f),Y*.183f,Lime);
            }
            V hub=head+Z*(k*.836f);
            // Both lines wind onto the drum. End plates travel with it.
            m.pipe(hub-X*.546f,hub+X*.546f,.324f,.324f,Carbon,near?16:8);
            for(float s:{-1.f,1.f}){
                V contact=top+Z*(k*1.16f)+X*(.488f*s);
                m.pipe(contact-Y*.413f,hub+Z*(.324f*k)+X*(.488f*s),.026f,.026f,Deep,5);
                if(!near)continue;
                V end=hub+X*(.59f*s);
                m.pipe(end-X*.054f,end+X*.054f,.391f,.391f,Verdigris,14);
                V face=end+X*(.059f*s);
                V spoke=rotate(Y,X,angle*k);
                m.rect(face,spoke*.361f,cross(X*s,spoke)*.064f,Suncloth);
                m.pipe(face-X*.01f,face+X*.106f,.103f,.103f,Steel,7);
            }
            if(near){
                V q=top+Z*(k*1.314f)-Y*.215f;
                m.rect(q,X*(k*.379f),Y*.144f,Lime);
                numeral(m,q+Z*(k*.011f),X*k,Y,.218f,lift.cloth?3:8,Deep);
            }
        }
    }
    void winch(const LiftCar &lift,double t,V eye){
        auto [x,y,z]=lift.face;
        V base=lift.at(t),weight=lift.ballast(t),head=lift.foot+y*(lift.rise+5.92f);
        V mid=base-y*(lift.h*.5f);
        float a=lift.width*.5f,b=lift.h*.5f,c=lift.depth*.5f;
        bool near=len2(base-eye)<sq(71.f);
        bool stopped=lift.still(t);
        Ink coat=lift.phase==0.f?Vermilion:Yellow;
        m.casing(mid-y*.052f,{2*a,2*b-.104f,2*c-.065f},.19f,coat,lift.face);
        m.box(base-y*.088f,{2*a,.176f,2*c},Steel,lift.face);
        m.box(mid-y*(b-.17f),{2*a+.072f,.28f,2*c+.09f},Deep,lift.face);
        m.box(weight,{2.44f,4.21f,.89f},Metal,lift.face);
        for(float k:{-1.f,1.f}){
            V face=mid+x*(k*(a+.018f));
            V u=-z*k;
            m.rect(face,u*(c-.29f),y*1.28f,Deep);
            m.rect(face+x*k*.01f-y*.18f,u*(c-.48f),y*1.05f,Louver);
            m.rect(face+x*k*.027f+y*1.08f,u*(c-.46f),y*.068f,stopped?Light:Yellow);
            if(near){
                V seam=face+x*k*.03f-y*.18f;
                m.rect(seam,u*.049f,y*1.07f,Carbon);
                V sign=seam+x*k*.02f-u*.81f;
                m.rect(sign,u*.57f,y*.235f,Chalk);
                lettering(m,sign+x*k*.009f,u,y,.254f,"POST",Deep);
                for(int side:{-1,1}){
                    V corner=mid+u*(side*(c-.103f))+x*k*(a+.002f);
                    m.box(corner,{.124f,3.16f,.122f},Deep,lift.face);
                    V stripe=base+x*k*(a-.192f)+z*(side*(c-.35f));
                    m.rect(stripe+y*.008f,x*.16f,-z*.28f,coat);
                }
                m.rect(base+x*k*1.59f+y*.003f,x*.03f,-z*1.58f,Chalk);
                m.rect(base+z*k*1.79f+y*.013f,x*1.44f,-z*.06f,Yellow);
            }
            V bottom=base-y*.77f+z*(k*2.22f);
            V up=head+z*(k*2.21f);
            for(float j:{-1.f,1.f}){
                m.pipe(bottom+x*(j*.55f),up+x*(j*.55f),.049f,.049f,Black,5);
                if(k>0)m.pipe(weight+x*j,head+z*3.17f+x*j,.063f,.063f,Carbon,5);
            }
        }
        if(!near)return;
        m.rect(base+y*.002f,x*1.41f,-z*1.61f,Grating);
        m.rect(base+y*.009f,x*1.12f,-z*.47f,Deep);
        lettering(m,base+y*.019f,x,-z,.518f,"MAIL",Chalk);
        for(int j=-3;j<=3;j++)
            m.box(weight+y*(j*.533f),{2.49f,.443f,.94f},j==2?coat:Slate,lift.face);
    }
};
} // namespace gs
