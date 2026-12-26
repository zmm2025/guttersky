#pragma once
namespace gs {

inline void Fabric::elevator(V floor,float height,Basis face,float delay,float guideBase){
    LiftCar lift{floor,face,height,delay,(u32(hash64(ch.key+827))&0xfffffffcu)|4u};
    ch.lifts.push_back(lift);
    V cross=face.x,up=face.y,side=face.z;
    V top=floor+up*(height+5.83f);
    V base=V{floor.x,guideBase,floor.z};
    float line=top.y-guideBase;
    // Guide rails straddle the running roof. The ballast travels between
    // the outer pair of guides, below the service cabling.
    for(float k:{1.f,-1.f}){
        V q=base+side*(k*(LiftCar::depth*.5f+.13f));
        block(q,{.361f,line,.231f},Kind::Girder,Steam,face);
        if(!broad()){
            block(q+side*k*.174f,{.64f,line,.137f},Kind::Girder,Spine,face);
            for(float x:{-1.f,1.f})block(q+side*k*.441f+cross*(x*1.47f),
                {.13f,line,.18f},Kind::Girder,Bay,face);
        }
        V support=floor+side*(2.38f*k);
        brace(support-Y*.74f,support+cross*4.33f-Y*.74f,.52f);
        brace(top+side*k*2.34f,top+cross*4.33f+side*k*2.34f-Y*5.9f,.42f);
    }
    for(float k:{1.f,-1.f}){
        V q=base+cross*(k*1.47f)+side*3.72f;
        block(q,{.25f,line,.28f},Kind::Girder,Spine,face);
    }
    block(top,{4.42f,.54f,7.84f},Kind::Cornice,Bay,face);
    block(top+Y*.54f,{3.72f,2.91f,4.41f},Kind::Cabin,Side,face);
    if(!broad()){
        tube(top+side*2.72f+Y*1.23f-cross*1.56f,top+side*2.72f+Y*1.23f+cross*1.56f,.68f,Kind::Pipe,Steam);
        for(float k:{-1.f,1.f})tube(top+side*2.72f+Y*1.23f+cross*1.53f*k,top+side*2.72f+Y*1.23f+cross*1.73f*k,.85f,Kind::Pipe);
    }
}
inline void Fabric::postLift(){
    // The post car services the sorting room and the upper collection floor.
    // Side clearances leave its roof open to both buildings.
    V foot={13.04f,1.80f,22.28f};
    elevator(foot,30.02f,Basis{},0.f,street+.13f);
    volume(10.18f,11.06f,19.72f,24.83f,1.37f,1.8f,Kind::Grate,Side);
    volume(15.02f,16.18f,19.72f,24.83f,3.02f,3.42f,Kind::Grate,Side);
    volume(15.02f,19.12f,18.27f,26.31f,31.24f,31.82f,Kind::Grate,Side);
    for(float z:{18.48f,26.11f}){
        brace({15.36f,31.49f,z},{16.48f,27.48f,z},.42f);
        railing({15.32f,31.82f,z},{18.25f,31.82f,z},.82f);
    }
    // A gallery wraps the upper tank, opening onto the east bridge.
    volume(18.6f,28.62f,23.52f,26.32f,31.39f,31.82f,Kind::Grate,Side);
    volume(27.88f,30.47f,12.46f,25.97f,31.39f,31.82f,Kind::Grate,Side);
    for(float z:{13.f,17.7f,24.74f})
        brace({29.91f,31.49f,z},{27.28f,25.17f,z},.35f,Kind::Girder,Steam);
    if(!broad()){
        railing({18.34f,31.82f,26.19f},{28.44f,31.82f,26.19f},.96f);
        railing({30.2f,31.82f,17.14f},{30.2f,31.82f,25.72f},.96f);
        unit({16.22f,31.82f,25.67f},{.154f,3.15f,.154f},Kind::Lamp,Overlook);
    }
}


inline void Fabric::waterTower(){
    // The first ridge carries a common header tank for the works on both
    // banks. Its pipe crown is visible beyond the crest of the avenue.
    V heart={19.f,16.f,0};
    tube({19.f,-84.f,0},heart,5.14f,Kind::Pipe,Reverse);
    tube(heart,heart+Y*36.12f,10.46f,Kind::Tank,Drum);
    tube(heart-Y*2.54f,heart,11.62f,Kind::Pipe,Steam);
    tube(heart+Y*36.12f,heart+Y*38.31f,11.77f,Kind::Pipe,Steam);
    tube(heart+Y*36.f,heart+Y*49.32f,3.94f,Kind::Tank,Intake);
    for(float sign:{-1.f,1.f}){
        V p=heart+Z*sign*9.48f;
        V start={27.f,-76.f,sign*9.6f};
        tube(start,p+Y*.74f,1.17f,Kind::Pipe,Steam);
        V top=heart+Y*68.f+Z*sign*2.64f;
        tube(heart+Y*38.3f+Z*sign*6.15f,top,.476f,Kind::Pipe);
        tube(top,top+Y*1.14f,.95f,Kind::Pipe,Reverse);
        V ground={54.f,-82.f,sign*5.56f};
        V gate={54.f,-5.61f,sign*5.56f};
        tube(ground,gate,1.85f,Kind::Pipe,Steam);
        V pipe={23.5f,-5.61f,sign*5.56f};
        tube(pipe,gate,1.74f,Kind::Pipe,Steam);
        if(!far()){
            for(int i=0;i<=4;i++){
                V ring=lerp(pipe,gate,i*.25f);
                tube(ring-X*.43f,ring+X*.43f,2.04f,Kind::Pipe,Reverse);
            }
        }
    }
    // A traversable connection under the pressure gauge.
    volume(25.74f,55.8f,-5.67f,5.67f,-4.24f,-3.55f,Kind::Grate,Under);
    volume(-4.62f,27.18f,-8.28f,8.28f,-5.06f,-3.55f,Kind::Workshop,Steam);
    volume(54.46f,67.63f,-4.14f,4.16f,-4.43f,-3.55f,Kind::Grate,Under);
    if(!broad()){
        for(float side:{-1.f,1.f}){
            for(float x:{34.26f,45.74f}){
                V p={x,street,side*1.34f};
                unit(p,{.344f,8.34f,.441f},Kind::Power,Spine|Drum);
            }
            volume(34.16f,45.84f,side*1.32f-.22f,side*1.32f+.22f,-8.26f,-7.14f,Kind::Power,Drum|Station);
            railing({29.53f,-3.55f,side*4.82f},{50.35f,-3.55f,side*4.82f},1.f);
        }
        steps({32.49f,street,22.28f},{32.49f,-3.55f,4.98f},2.71f);
        railing({33.76f,street,22.28f},{33.76f,-3.55f,4.98f},.9f);
    }
}

} // namespace gs
