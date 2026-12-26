#pragma once
namespace gs {

inline void Planner::details(){
    const bool start=ch.id==Cell{},receiver=ch.id==-CZ;
    const bool siding=trench(ch.id,seed);
    Rng facade{ch.key+9308};
    // The freight tram and its pumping station are bracketed by a common
    // service frame. Leave an uninterrupted void over every fan throat.
    const float base=-22.f;
    const float upper=22.f;
    for(float z:{-6.f,-30.1f,-57.f}){
        float x=z>-10?-6.54f:-4.64f;
        if(z>-10&&receiver)x=-6.51f;
        V foot={x,-18.7f,z};
        if(z!=-57.f||!start){
            V high={x,upper,z};
            if(z< -10)high.x-=1.52f;
            if(z< -50){foot.x=-6.32f;high.x=-6.32f;}
            float width=z<-50?1.14f:1.27f;
            // Run coolant through the building core rather than across
            // pedestrian surfaces, keeping the alignment between floors.
            if(z>-10 || start || receiver){
                tube(foot,high,width*.5f,Kind::Pipe,Steam|Spine);
                if(z>-10)tube(foot+X*.83f,high+X*.83f,.203f,Kind::Pipe,Spine);
            }
        }
        if(z<-15&&z>-38){
            column(10.65f,z,base,upper,1.28f,1.57f,Spine);
        }
    }
    for(float z:{-30.1f,-57.f}){
        if(!siding){
            bar({10.65f,-20.43f,z},{44.13f,-20.43f,z},1.93f,1.72f,Kind::Support,Spine);
        }
        tube({-21.4f,-19.71f,z+1.16f},{12.87f,-19.71f,z+1.16f},.432f,Kind::Pipe,Steam);
    }
    if(start){
        // Wrap the accessible face of the cylindrical settling tank. Its
        // inspection road drops to the next roof in a continuous bank.
        Road path;path.half=1.46f;path.thick=.41f;path.marks=Bay|Side;path.kind=Kind::Bend;
        constexpr int count=24;
        auto level=[&](float t){
            float theta=lerp(.5f,pi-.5f,t);
            return V{9.32f-6.79f*sinf(theta),lerp(6.64f,2.84f,smooth(t)),-46.43f+6.79f*cosf(theta)};
        };
        for(int j=0;j<=count;j++){
            float t=float(j)/count;
            float theta=lerp(.5f,pi-.5f,t);
            V outward={-sinf(theta),0,cosf(theta)};
            V tangent=norm(level(t+.001f)-level(t-.001f));
            Basis frame=Basis::along(tangent,rotate(Y,tangent,.079f*sinf(pi*t)));
            V q=level(t);
            path.points.push_back({q,frame});
            if(j%4==0&&j>0&&j<count){
                bar(q-Y*1.87f-outward*2.11f,q-Y*.36f+outward*.79f,.23f,.21f,Kind::Support);
                bar(q-Y*.41f-outward*1.92f,q-Y*.41f+outward*1.44f,.26f,.37f,Kind::Support);
            }
        }
        path.finish();
        for(int i=3;i<count-4;i+=3){
            V a=path.points[i].point(path.half-.046f,0),b=path.points[i+3].point(path.half-.046f,0);
            bar(a+Y*.87f,b+Y*.87f,.087f,.088f,Kind::Rail);
            bar(a+Y*.36f,b+Y*.36f,.048f,.053f,Kind::Rail,Under);
            unit(a,{.085f,.86f,.094f},Kind::Rail,Pylon);
            if(i==18)unit(b,{.085f,.86f,.094f},Kind::Rail,Pylon);
        }
        ch.roads.push_back(std::move(path));
        sweep(level(1),level(1)+V{1.66f,0,-1.19f},{7.95f,.12f,-57.f},{6.36f,-.55f,-60.13f},2.92f,.47f,Side|Bay,-.049f,10);
        // Service enclosure and ducts are bolted into the left headwall.
        unit({-3.99f,0,-8.82f},{2.21f,.72f,1.06f},Kind::Counter,Shop);
        box({-4.74f,3.92f,-8.9f},{1.06f,.19f,7.75f},Kind::Awning,Shop,Basis{}.turn(Z,-.127f));
        for(float dz:{-5.54f,-12.13f}){
            bar({-5.24f,3.11f,dz},{-4.28f,3.83f,dz},.087f,.087f,Kind::Support);
        }
        for(int k=0;k<2;k++){
            float x=-8.13f+k*.46f;
            conduit({{x,6.72f,-4.24f},{x,8.22f,-4.24f},{x,8.22f,-10.2f},{x,6.72f,-10.2f}},.182f);
        }
        volume(7.21f,11.38f,-14.36f,-9.18f,-13.46f,2.16f,Kind::Workshop,Intake);
        unit({9.32f,2.16f,-11.75f},{3.69f,3.46f,4.1f},Kind::Cabin,Intake,-X);
        for(int i=0;i<3;i++)tube({9.21f+.46f*i,5.62f,-11.1f},{9.21f+.46f*i,8.12f+i*.39f,-11.1f},.152f,Kind::Pipe);
        railing({5.08f,2.15f,-18.16f},{5.08f,6.63f,-25.65f},.81f);
        railing({4.13f,6.65f,-26.27f},{4.13f,6.65f,-38.82f},.99f);
        railing({-20.48f,0,5.11f},{-20.48f,0,7.82f},.89f);
        railing({-17.34f,0,-8.82f},{-19.77f,0,-8.82f},.86f);
        // Conduit risers along the wall, leaving the hand strip smooth.
        tube({-1.72f,8.62f,-39.83f},{-1.72f,14.14f,-39.83f},.412f,Kind::Pipe,Steam);
        tube({-1.72f,13.82f,-39.83f},{-3.37f,13.82f,-39.83f},.381f,Kind::Pipe,Steam);
        unit({1.31f,-.15f,-20.42f},{.84f,.62f,.88f},Kind::Load);
        // A hoist and side gate let the crew walk between the furnace and
        // the suspended catwalk without crossing the intake.
        for(float x:{-3.64f,3.56f}){
            V q={x,2.19f,-33.4f};
            bar(q,q+Y*4.65f,.32f,.29f,Kind::Support,Steam);
        }
        bar({-3.82f,6.68f,-33.4f},{4.13f,6.68f,-33.4f},.63f,.79f,Kind::Duct,Steam);
        for(float h:{4.1f,4.71f})
            tube({-3.64f,h,-33.4f},{4.08f,h,-33.4f},.202f,Kind::Pipe,Steam);
        // Assembly lamps hang over work surfaces, never over the jump line.
        unit({6.735f,1.15f,-8.31f},{.112f,2.61f,.112f},Kind::Lamp,Overlook);
        unit({3.63f,-.15f,-27.74f},{.112f,2.61f,.112f},Kind::Lamp,Overlook);
        unit({-3.58f,-.55f,-56.57f},{.112f,2.61f,.112f},Kind::Lamp,Overlook);
    }
    // Decorative trims share the facade plane. Anything extending into
    // running space gets a solid, including each AC case and balcony rail.
    const size_t initial=ch.shapes.size();
    auto room=[&](V p,V half,size_t excluded){
        if(p.x+half.x>58.f||p.x-half.x<-20.94f||p.z-half.z<-69.9f||p.z+half.z>10.4f)return false;
        auto intersects=[&](V center,V bounds){
            V d=abs3(center-p)-bounds-half;
            return std::max({d.x,d.y,d.z})<-.009f;
        };
        for(size_t i=0;i<ch.shapes.size();i++){
            auto &s=ch.shapes[i];
            if(i!=excluded&&intersects(s.c,s.bound))return false;
        }
        for(auto& path:ch.roads)if(intersects(path.center,path.extent))return false;
        for(auto& f:ch.fields){
            V d=p-f.at;
            if(d.y+half.y>0&&d.y-half.y<f.height&&len2(reject(d,Y))<sq(f.radius+std::max(half.x,half.z)))return false;
        }
        if(siding&&intersects({25.5f,0,-35.f},{13,19,25}))return false;
        return true;
    };
    for(size_t i=0;i<initial;i++){
        auto shell=ch.shapes[i];
        bool homes=shell.kind==Kind::Housing;
        if(!homes&&shell.kind!=Kind::Workshop)continue;
        if(shell.r.y<3.45f)continue;
        V n=shell.b.z,x=shell.b.x;
        float w=shell.r.x;
        for(int orientation=0;orientation<2;orientation++,n=shell.b.x,x=-shell.b.z,w=shell.r.z){
            if(w<2.12f||(!homes&&!facade.chance(.43f)))continue;
            if(shell.key&Rail)continue;
            float edge=orientation?shell.r.x:shell.r.z;
            V center=shell.c+n*edge;
            int rows=int(shell.r.y*2.f/3.23f);
            float offset=facade.range(-.53f,.53f)*w;
            unsigned tone=facade.chance(.37f)?Steam:facade.chance(.4f)?Bay:Plain;
            for(int j=0;j<rows;j++){
                if(!homes&&j%2)continue;
                V row=center+Y*(shell.r.y-(j+1)*3.23f);
                bool bay=homes&&facade.chance(.51f);
                float depth=bay?.94f:homes?1.11f:.71f;
                float width=bay?std::min(3.1f,w*.78f):homes?std::min(3.44f,w*.79f):1.64f;
                float at=bay?offset:facade.range(-1,1)*(w-width*.5f-.29f);
                V q=row+x*at+n*(depth*.5f);
                V half=abs3(x)*(.51f*width)+abs3(n)*(depth*.5f)+Y*(bay?1.42f:.76f);
                if(!room(q+Y*half.y,half,i))continue;
                if(bay){
                    unit(q,{width,2.8f,depth},Kind::Hatch,Overlook|tone,n);
                }else if(homes&&facade.chance(.74f)){
                    unit(q,{width,.214f,depth},Kind::Awning,Overlook|tone,n);
                    V front=q+n*(depth*.5f-.077f)+Y*.218f;
                    unit(front,{width,.79f,.078f},Kind::Parapet,tone,n);
                    if(facade.chance(.48f))ch.shapes.back().key|=Laundry;
                    for(float k:{-1.f,1.f})unit(q+x*(k*(width*.5f-.05f))+Y*.214f,{.08f,.79f,depth},Kind::Parapet,Plain,n);
                }else{
                    unit(q,{std::min(1.44f,width),.73f,depth},Kind::Vent,Bay,n);
                }
            }
        }
    }
    // A curved service crown and continuous overpass follow the same
    // occupied lots as the heavy equipment below.
    if(ch.id==Cell{}||ch.id==-CZ||(!siding&&(ch.key%3)==0)){
        float y=ch.id==Cell{}?14.71f:facade.range(11.4f,15.4f);
        float dx=ch.id==Cell{}?0:1.31f;
        V a={-6.3f,y,-39.86f},b={10.64f,y-1.74f,-30.26f};
        if(start){
            // An overhead return flue, clear of the inspection road and the
            // top of the slide gate. Corners are made of replaceable elbows.
            for(float z:{-19.36f,-20.64f}){
                float offset=z>-20.f?-6.12f:-7.42f;
                conduit({{4.48f,1.74f,z},{4.48f,8.26f,z},{offset,8.26f,z},
                    {offset,8.26f,-11.81f},{offset,6.71f,-11.81f}},.341f);
            }
        }else if(!siding){
            sweep(a,a+V{6+dx,0,-4.65f},b+V{-4,0,-3.1f},b,3.67f,.88f,Side|Circulation,.098f);
            for(auto p:{a,b})column(p.x,p.z,-22.f,p.y-.66f,1.19f,1.21f,Spine);
        }
    }
}
} // namespace gs
