#pragma once
namespace gs {

// The air handler has two faces. The flat intake takes a running wall
// step. A passage behind its cheek wall serves the upper laundry room.
inline void Borough::airway(){
    constexpr float lid=4.32f,clear=3.934f;
    // Sink the faceplate into the wall. Its slats and lettering sit on
    // the same plane that takes the heel and hand, below the coping.
    constexpr float recess=.118f;
    clad({-10.3f-recess*.5f,0,-.84f},{5.8f-recess,clear,5.18f},Finish::Stucco);
    ch.fittings.emplace_back(V{-7.4f-recess*.5f,clear*.5f,-.84f},
                             V{recess,clear,5.18f},Basis{},Kind::Wall);
    for(float side:{-1.f,1.f})
        clad({-7.457f,0,-.84f+side*2.498f},{.114f,clear,.184f},Finish::Glazed);
    clad({-10.3f,clear,1.87f},{5.8f,lid-clear,10.6f},Finish::Glazed);
    clad({-10.3f,0,7.051f},{5.8f,clear,.238f},Finish::Tile);
    clad({-7.628f,0,5.55f},{.375f,clear,.323f},Finish::Indigo);
    clad({-12.954f,0,6.48f},{.387f,clear,.384f},Finish::Indigo);
    // The stair can be taken straight from the dispatch roof. The high
    // crossing above leaves room to turn onto the bathhouse balcony.
    V foot={-13.2f,0,4.26f},top={-18.42f,3.45f,4.26f};
    steps(foot,top,3.27f,18);
    plank(foot-Y*.649f,top-Y*.649f,3.272f,.582f,Kind::Plate,Spine);
    clad({-21.425f,3.073f,4.994f},{6.01f,.377f,2.832f},Finish::Stucco);
    clad({-19.974f,3.073f,2.994f},{3.108f,.377f,1.168f},Finish::Stucco);
    steps({-22.979f,3.45f,3.578f},{-22.979f,3.9675f,2.41f},2.9f,3);
    if(broad())return;
    prop(Monument::Aperture,{-7.396f-recess,0,-.84f},Basis::along(X),clear,{5.18f,0,0});
    railing(foot+Z*1.536f,top+Z*1.536f,.896f);
    railing(foot-Z*1.536f,top-Z*1.536f,.896f);
    for(float x:{-23.75f,-19.1f}){
        clad({x,street+.13f,5.76f},{.483f,3.073f-street-.13f,.483f},Finish::Glazed);
        bar({x,-.71f,5.76f},{x,2.93f,3.18f},.341f,.352f,Kind::Girder);
    }
    for(float x:{-11.43f,-9.94f})tube({x,lid,1.86f},{x,7.63f,1.86f},.53f,Kind::Pipe,Steam);
    for(float x:{-9.49f,-11.88f}){
        box({x,3.847f,3.979f},{.741f,.174f,2.74f},Kind::Glazing,Main);
        bar({x,2.41f,1.964f},{x,3.934f,1.964f},.216f,.171f,Kind::Girder,Steam);
    }
    for(float y:{2.26f,2.67f})
        tube({-13.16f,y,1.885f},{-7.51f,y,1.885f},.148f,Kind::Pipe,Steam);
}

// The dispatch roof catches runoff from the condenser and supplies seedlings
// to the west baths. Leave the loading lane open in both directions.
inline void Borough::nursery(){
    Basis east=Basis::along(X);
    Basis west=Basis::along(-X);
    auto planter=[&](V p,float width,float depth,float h,Basis facing,float trail,float size){
        trough(p,width,depth,h,facing,broad()?0:trail,broad()?0:size);
    };
    planter({-4.82f,0,-3.45f},3.14f,1.27f,.684f,east,0,.52f);
    if(!broad()){
        trough({-7.017f,0,-10.78f},3.034f,.73f,.73f,Basis::along(-Z),1.86f,.52f);
        trough({5.96f,0,-6.03f},2.29f,.91f,.716f,west,0,.64f);
    }
    planter({7.31f,5.72f,9.08f},2.63f,1.32f,.68f,west,0,.73f);
    planter({-8.21f,0,8.49f},6.01f,1.72f,.58f,{},0,.83f);
    if(!broad()){
        trough({-4.361f,0,13.64f},3.37f,1.44f,.88f,Basis::along(Z),3.22f,.51f);
        // A narrow irrigation header with a maintenance step.
        clad({-7.48f,0,6.34f},{8.95f,.448f,1.19f},Finish::Glazed);
        box({-7.48f,.47f,6.34f},{8.62f,.085f,.97f},Kind::Channel);
        for(float z:{5.80f,6.88f})clad({-7.48f,.448f,z},{8.95f,.171f,.134f},Finish::Wood);
        for(int j=0;j<6;++j)
            prop(Monument::Reed,{-11.56f+1.22f*j,.51f,6.28f},{},.74f+j%3*.31f);
        // Hang over the rear wall, leaving a clear landing at the intake.
        trough({-10.32f,4.32f,-3.01f},4.63f,.84f,.47f,Basis::along(-Z),2.38f,.39f);
        trough({-9.46f,4.32f,4.21f},3.62f,.86f,.42f,{},1.41f,.39f);
        trough({-12.23f,-1.12f,-22.57f},8.8f,1.49f,.77f,west,4.34f,.65f);
    }
    planter({-5.14f,-1.12f,-16.45f},5.02f,1.14f,.73f,{},2.86f,.611f);
    if(!broad())trough({4.65f,-1.12f,-30.27f},5.72f,1.24f,.59f,Basis::along(-Z),2.76f,.571f);
    planter({-6.88f,3.24f,-20.62f},8.45f,1.23f,.49f,{},3.07f,.77f);
    tree({-4.82f,.646f,-3.48f},4.86f,false);
    tree({-8.07f,.53f,8.58f},6.96f,true);
    tree({7.31f,6.31f,9.41f},5.51f,false);
    tree({-5.88f,-.42f,-16.62f},6.15f,true);
    tree({-8.25f,3.66f,-20.62f},5.62f,false);
    if(broad())return;
    // Two taps and a drain, mounted clear of the climbable face.
    for(float i:{-1.f,1.f}){
        V valve={-9.42f+i*1.48f,1.43f,6.932f};
        tube(valve,valve-Z*.18f,.18f,Kind::Pipe);
        conduit({valve-Z*.18f,valve-Z*.61f,valve-Z*.61f-Y*.51f},.077f);
    }
    for(float x:{-10.26f,-8.52f}){
        clad({x,0,7.42f},{.84f,.47f,.54f},Finish::Wood);
        clad({x,.47f,7.42f},{.79f,.06f,.49f},Finish::Onyx);
    }
}
} // namespace gs
