#pragma once
#include "tenements.hpp"

namespace gs {

// Air from the river enters at pavement level. Four banks of vertical
// fins wring the water out over deep settling floors. The stairs belong
// to the outside walls so the public walk can cross under the machinery.
struct Stillhouse : Houses {
    static constexpr float street=Borough::street+.101f,centre=3.91f,well=16.487f;
    static constexpr float door=20.416f,edge=25.394f,stair=21.127f;
    static constexpr float depth=7.908f,pit=street-depth;
    static constexpr float width=4.748f;
    static constexpr float airwalk=9.27f,crossing=2.176f,runway=11.782f;
    static constexpr float start=18.194f,finish=24.16f;
    static constexpr Cell first={-1,0,2};
    Rng parts;
    float stage,roof;
    int shift;
    float side;
    explicit Stillhouse(Borough& city):Houses{city},parts{b.ch.key+84383}{
        stage=parts.range(8.486f,10.121f);
        roof=street+stage*4.f;
        side=b.ch.id==first?1.f:parts.side();
        shift=parts.pick(12);
    }
    static bool fits(Cell id){
        for(int s:{-1,1})
            if(Fold::side(id,s,28.f)<28.f||Fold::side(id,s,62.f)<17.f||Fold::side(id,s,pit-3.f)<24.f)return false;
        return true;
    }
    void deck(float x,float u,float z,float v,float y,float thick,F skin){
        b.clad({(x+u)*.5f,y-thick,(z+v)*.5f},{fabsf(x-u),thick,fabsf(z-v)},skin);
    }
    void footings(){
        float l=-40+Borough::avenueWidth(b.ch.id-CX);
        float r=40-Borough::avenueWidth(b.ch.id);
        float n=-Borough::streetEdge(b.ch.id,-1)+Borough::aisle(b.ch.id,b.seed);
        float s=Borough::streetEdge(b.ch.id,1)-Borough::aisle(b.ch.id+CZ,b.seed);
        // Leave the middle of each quadrant open all the way down.
        deck(l,-well,n,s,street,2.354f,F::Basalt);
        deck(well,r,n,s,street,2.354f,F::Basalt);
        deck(-well,well,n,-door,street,2.354f,F::Terrazzo);
        deck(-well,well,door,s,street,2.354f,F::Terrazzo);
        deck(-centre,centre,-door,door,street,1.451f,F::Shale);
        for(float i:{-1.f,1.f}){
            deck(i*centre,i*well,-centre,centre,street,1.451f,F::Plank);
            for(float j:{-1.f,1.f}){
                b.pier(21.73f*i,22.386f*j,Borough::base,street-2.343f,4.88f,5.154f);
                b.pier(7.85f*i,14.286f*j,Borough::base,pit-1.121f,5.326f,5.622f);
                deck(i*centre,i*well,j*centre,j*door,pit,1.137f,F::Zinc);
                deck(i*well,i*(well+.814f),j*centre,j*door,street-2.34f,depth-2.34f,F::Fired);
                deck(i*centre,i*well,j*door,j*(door+.854f),street-2.322f,depth-2.322f,F::Fired);
            }
        }
        // The lower ring joins all four catch basins.
        deck(-centre,centre,-door,door,pit,1.137f,F::Plank);
        for(int s:{-1,1})deck(s*centre,s*well,-centre,centre,pit,1.137f,F::Plank);
    }
    void gallery(){
        // Windows in the plinth look into the gap between foundations.
        // Trace the edge with a continuous sill above the drop.
        float ceiling=street-2.354f;
        for(V axis:{X,-X,Z,-Z}){
            bool longSide=axis.x==0;
            V end=axis*(longSide?door:well)+Y*pit;
            Basis frame=Basis::along(axis);
            b.clad(end+axis*.156f,{centre*2,1.069f,.546f},F::CastIron,frame);
            b.clad(end+axis*.149f+Y*1.069f,{centre*2,.136f,.715f},F::Wood,frame);
            b.clad(end+axis*.093f+Y*(ceiling-pit-.468f),{centre*2,.515f,.638f},F::Fired,frame);
            for(float i:{-1.f,1.f}){
                V jamb=end+axis*.117f+frame.x*(i*3.612f);
                b.clad(jamb,{.651f,ceiling-pit,.698f},F::Fired,frame);
                if(!close())continue;
                truss(jamb+Y*3.747f,jamb+Y*5.369f-frame.x*(i*1.637f),.632f,.232f,F::Copper);
                b.clad(jamb-axis*.392f+Y*.392f,{.154f,4.691f,.127f},F::Opal,frame);
            }
            if(!close())continue;
            for(int j=-3;j<=3;j++){
                V point=end+frame.x*(j*.838f);
                b.clad(point+Y*1.181f,{.087f,4.023f,.154f},F::Zinc,frame);
            }
            b.clad(end+Y*4.193f,{7.032f,.102f,.227f},F::Zinc,frame);
            V high=Y*(street-1.773f);
            for(float s:{-1.f,1.f}){
                float span=(longSide?door:well);
                V base=high+frame.x*(s*3.537f);
                b.tube(base+axis*3.426f,base+axis*(span-.28f),.193f,Kind::Pipe,Steam);
                for(int j=0;j<5;++j){
                    V bolt=base+axis*lerp(4.472f,span-1.541f,j*.25f);
                    b.tube(bolt-axis*.078f,bolt+axis*.078f,.239f,Kind::Pipe,Bay);
                    b.clad(bolt,{.115f,.426f,.109f},F::Copper,frame);
                }
            }
            for(float u:{3.654f,10.26f,15.436f}){
                V beam=Y*(street-1.794f)+axis*u;
                b.clad(beam,{6.695f,.361f,.461f},F::CastIron,frame);
                b.clad(beam-Y*.072f,{4.83f,.076f,.241f},F::Opal,frame);
                for(float s:{-1.f,1.f})
                    b.clad(beam-Y*.094f+frame.x*(s*2.476f),{.289f,.127f,.387f},F::Copper,frame);
            }
        }
    }
    void condenser(float i,float j,int type){
        float x=9.164f*i,z=12.34f*j;
        V point={x,pit,z};
        float low=street+(type==0?4.61f:type==1?9.723f:6.43f);
        float high=roof-2.562f;
        if(b.level<3)b.trim(Monument::Condenser,point,Basis::along(-i*X),low-pit,
                             {5.574f,float(type),high-pit});
        // A sluice, a rack of removable plates, and the deep copper
        // hood they hang from. Both long sides leave a service walk.
        b.clad(point,{6.071f,.538f,10.967f},F::Onyx);
        b.clad(point+Y*.538f,{5.574f,.236f,10.469f},F::Clear);
        for(float k:{-1.f,1.f}){
            b.clad(point+X*(k*2.891f)+Y*.531f,{.224f,.461f,10.746f},F::StoneCap);
            V pipe=point+Z*(k*5.224f)+X*(1.634f*i);
            b.tube(pipe+Y*.543f,{pipe.x,roof-.87f,pipe.z},.547f,Kind::Pipe,Steam);
            if(!close())continue;
            for(float h:{1.389f,6.84f,15.267f,26.754f,37.23f}){
                auto p=pipe+Y*h;
                b.tube(p,p+Y*.247f,.673f,Kind::Pipe,Bay);
            }
        }
        b.clad({x,high,z},{6.708f,1.765f,12.443f},F::Fired);
        b.clad({x,high-.474f,z},{6.054f,.474f,11.92f},F::Copper);
        b.clad({x,low-.591f,z},{5.824f,.591f,10.514f},F::CastIron);
        if(b.broad())b.clad({x,low,z},{4.927f,high-low-.474f,9.632f},F::Glazed);
        else{
            int count=type==1?7:9;
            for(int k=0;k<count;k++){
                float t=float(k)/(count-1)-.5f;
                float tilt=(type?i:-j)*(.154f+.24f*t);
                Basis yaw=Basis::along(rotate(Z,Y,tilt));
                float lo=low+(k%2?.796f:0.f);
                b.clad({x,lo,z+8.476f*t},{4.903f,high-lo-.452f,.414f},k%2?F::Glazed:F::Zinc,yaw);
                if(k%2)b.clad({x,low-.052f,z+8.476f*t},{1.537f,.857f,.359f},F::Fired,yaw);
            }
            for(float k:{-1.f,1.f}){
                float u=x+k*2.679f;
                b.clad({u,low-.038f,z},{.315f,high-low-.39f,.567f},F::Copper);
                for(int a=1;a<=4;a++){
                    float y=lerp(low,high,a/5.f);
                    b.clad({u,y,z},{.427f,.324f,10.158f},F::CastIron);
                }
            }
        }
        // Halfway down each of the opposing wells is a cleaning stage.
        // Its short flight faces along the beam, clear of the long public
        // stairs. Leave an open mouth at both sides of the landing.
        bool service=i==j*side;
        flight({14.666f*i,pit,j*(service?7.548f:6.384f)},{14.666f*i,street,j*door},3.208f,-X*i);
        if(service){
            float y=street-4.279f,low=3.96f,high=6.672f,axis=(low+high)*.5f;
            deck(i*centre,i*7.862f,j*low,j*high,y,.434f,F::Plank);
            flight({i*14.474f,pit,j*axis},{i*7.862f,y,j*axis},high-low,Z*j);
            for(float a:{4.172f,7.559f})
                b.clad({a*i,pit,(high-.167f)*j},{.321f,y-pit-.36f,.286f},F::Copper);
            if(close()){
                b.railing({i*4.158f,y,j*(high-.128f)},{i*7.731f,y,j*(high-.128f)},.834f);
                b.clad({i*5.881f,y-.259f,j*3.932f},{3.871f,.199f,.061f},F::Opal);
            }
        }
        if(close()){
            b.railing({well*i,street,j*(centre+.137f)},{well*i,street,j*(door-.17f)},.921f);
            b.railing({centre*i,street,j*(service?6.727f:centre+2.132f)},{centre*i,street,j*(door-.149f)},.971f);
            b.railing({centre*i,street,j*door},{12.782f*i,street,j*door},.914f);
            b.railing({8.163f*i,street,centre*j},{(well-.087f)*i,street,centre*j},.872f);
        }
    }
    void flights(){
        // A long figure of eight, with the two halves linked at every
        // change of direction. All the roofs open onto the same walk.
        for(int floor=0;floor<4;++floor){
            float y=street+floor*stage;
            for(float s:{1.f,-1.f}){
                float z0=(floor&1?centre:-door)*side*s;
                float z1=(floor&1?door:-centre)*side*s;
                V a={s*stair,y,z0},q={s*stair,y+stage,z1};
                flight(a,q,width,X*s);
                if(close())b.railing(a-X*(s*(width*.5f-.125f)),q-X*(s*(width*.5f-.125f)),.847f);
                if(!(floor&1))continue;
                deck(-finish,finish,z1,s*side*edge,y+stage,.713f,F::Terrazzo);
                if(close()){
                    if(floor==1)b.railing({-18.412f,y+stage,z1},{18.412f,y+stage,z1},.938f);
                    if(floor==3)b.railing({-23.45f,y+stage,z1+s*side*4.687f},
                                          {23.45f,y+stage,z1+s*side*4.687f},.914f);
                }
            }
            if(floor&1)continue;
            float beach=y+stage;
            for(float s:{-1.f,1.f})
                deck(start*s,finish*s,-centre,centre,beach,.772f,F::Plank);
            if(!floor){
                // Straight across the sorting gap, or follow the
                // continuous edge behind the pressure cases.
                float p=1.031f;
                deck(-start,start,-centre,p-1.773f,beach,.527f,F::Wood);
                deck(-start,-2.343f,p-1.773f,centre,beach,.527f,F::CastIron);
                deck(2.343f,start,p-1.773f,centre,beach,.527f,F::CastIron);
                b.ch.shortcuts.push_back({{{0,beach,(centre+p-1.773f)*.5f},Basis::along(X)},
                                          centre-p+1.773f,4.686f,0,Shortcut::Gap});
                if(close())for(float s:{-1.f,1.f}){
                    b.trim(Monument::SortingLip,{2.343f*s,beach,1.584f},Basis::along(-s*X),.527f,{4.61f,s,0});
                }
            }else deck(-start,start,-centre,centre,beach,.617f,F::Plank);
            if(close()){
                for(float k:{-1.f,1.f}){
                    b.railing({-start+.133f,beach,k*3.81f},{start-.133f,beach,k*3.81f},.857f);
                }
                for(float a:{-8.464f,8.464f})
                    b.clad({a,beach-1.039f,0},{1.32f,.561f,7.791f},F::Fired);
            }
        }
    }
    void casing(){
        // Ribs between the fins rise past the public flights and
        // carry the shed. Separate cross streets pass through the
        // bottoms of the four walls.
        for(float i:{-1.f,1.f}){
            for(float j:{-1.f,1.f}){
                float x=24.876f*i, z=24.852f*j;
                b.clad({x,street,z},{1.627f,roof-street+2.893f,2.11f},F::Fired);
                V foot={17.339f*i,street,19.461f*j};
                b.clad(foot,{1.47f,roof-street,1.52f},F::Fired);
                b.clad(foot,{1.769f,2.35f,1.697f},F::Basalt);
                // Split the wall around the long clerestory band.
                float a=4.983f,bay=14.398f,chord=roof-8.53f;
                b.clad({x,street,j*bay},{1.17f,chord-street,18.83f},F::Zinc);
                b.clad({x,chord,j*bay},{.571f,4.429f,18.83f},F::Skylight);
                b.clad({x,chord+4.429f,j*bay},{1.146f,4.101f,18.83f},F::Copper);
                // A service door on either side of the collection floor.
                b.clad({i*10.166f,street,z},{11.212f,roof-street,.917f},F::Shale);
                b.clad({i*19.878f,street+6.3f,z},{8.248f,roof-street-6.3f,.86f},F::Terrazzo);
                if(b.level>=3)continue;
                for(float y:{street+6.135f,street+2*stage-1.63f,roof-4.71f}){
                    V at={i*10.386f,y,z};
                    b.clad(at,{11.733f,.564f,1.376f},F::Wood);
                    for(float t:{.8f,-.8f}){
                        if(!close())continue;
                        V out=Z*t*j;
                        V root=at+out*.619f-Y*4.677f;
                        b.trim(Monument::Tenement,root,Basis::along(out),4.48f,{10.814f,1,float(shift)});
                    }
                }
                for(float r:{a,11.31f,17.68f,23.53f}){
                    V post={x,street,j*r};
                    bool passage=b.ch.id==first&&i<0&&j>0&&r>16.f&&r<20.f;
                    b.clad(post,{1.399f,roof-street+(passage?0.f:1.045f),1.068f},F::Fired);
                    if(!close())continue;
                    float height=passage?roof-street-2.559f:stage*3.78f;
                    b.clad(post+X*(i*.721f)+Y*2.111f,{.113f,height,.479f},F::Warm);
                }
                if(!close())continue;
                for(int k=0;k<3;k++){
                    V shell={x+i*.597f,street+k*(stage*.93f),j*14.379f};
                    b.trim(Monument::Tenement,shell,Basis::along(i*X),stage*.91f,
                            {17.34f,2,float(shift+k)});
                }
                // The hangers follow the horizontal landing beams.
                for(float z:{3.346f,17.532f}){
                    float at=street+stage*(z<5?1.f:2.f)-1.144f;
                    V plate={i*17.466f,at,j*z};
                    b.clad(plate,{1.34f,roof-at-.68f,.513f},F::Fired);
                    truss(plate+Y*5.318f,plate-i*X*5.827f,.71f,.487f,F::Copper);
                }
            }
            float lintel=street+6.118f;
            b.clad({24.876f*i,lintel,0},{1.168f,roof-lintel,9.966f},F::Shale);
            b.clad({0,lintel,24.852f*i},{9.12f,roof-lintel,.911f},F::Fired);
            if(b.level>2)continue;
            b.trim(Monument::Clerestory,{24.28f*i,lintel+2.642f,0},
                   Basis::along(-X*i),roof-lintel-3.235f,{8.557f,side,0});
            b.trim(Monument::Clerestory,{25.474f*i,lintel+2.921f,0},
                   Basis::along(X*i),roof-lintel-3.756f,{8.292f,-i,1});
            b.trim(Monument::StillSign,{25.47f*i,lintel+1.435f,0},
                   Basis::along(X*i),2.094f,{10.271f,0,0});
            b.trim(Monument::StillSign,{0,lintel+1.435f,25.331f*i},
                   Basis::along(Z*i),2.094f,{10.277f,1,0});
            b.trim(Monument::SluiceDial,{0,street+2*stage+3.251f,24.383f*i},
                   Basis::along(-Z*i),7.66f,{7.934f,i,0});
            for(float x:{-1.f,1.f}){
                float y=roof-2.185f;
                truss({x*24.154f,y,i*3.587f},{x*17.61f,y,i*3.587f},.657f,1.212f,F::Copper);
                truss({x*24.348f,y-4.712f,i*3.587f},{x*20.177f,y,i*3.587f},.435f,.834f,F::Wood);
            }
            for(float jamb:{-1.f,1.f}){
                // Deep reveals keep the doors readable from below.
                b.clad({24.142f*i,street,jamb*4.687f},{.993f,6.454f,.646f},F::Copper);
                b.clad({jamb*4.443f,street,24.379f*i},{.661f,6.547f,1.384f},F::Copper);
            }
            b.clad({24.683f*i,street+5.678f,0},{1.931f,.579f,9.845f},F::StoneCap);
            b.clad({0,street+5.667f,24.689f*i},{10.02f,.578f,1.848f},F::StoneCap);
        }
    }
    void loft(){
        // Open to the sky over the top stair, glazed strips above the
        // hanging plates. The warm roof slabs alternate with the glass.
        deck(-start,start,-centre,centre,roof,.814f,F::Terrazzo);
        for(float i:{-1.f,1.f}){
            float end=side*i;
            deck(i*start,i*finish,-centre,centre,roof,.768f,F::Plank);
            deck(i*start,i*finish,-centre*end,-door*end,roof,.687f,F::Terrazzo);
            for(float j:{-1.f,1.f}){
                deck(i*start,i*2.929f,j*centre,j*door,roof,.856f,F::Basalt);
                deck(i*2.929f,0,j*centre,j*door,roof,.362f,F::Skylight);
            }
            if(close()){
                b.railing({i*(start-.123f),roof,end*4.131f},{i*(start-.123f),roof,end*(door+.116f)},.907f);
                b.railing({i*start,roof,end*4.12f},{i*(finish-.124f),roof,end*4.12f},.904f);
                if(i<0&&b.ch.id==first){
                    float x=i*(finish-.114f);
                    b.railing({x,roof,-3.592f},{x,roof,16.12f},.853f);
                    b.railing({x,roof,21.769f},{x,roof,23.894f},.853f);
                }else b.railing({i*(finish-.114f),roof,-end*23.894f},{i*(finish-.114f),roof,end*3.592f},.853f);
            }
        }
        for(int k:{-1,1}){
            float f=shift%2?-1.f:1.f;
            float near=12.263f;
            float far=parts.range(6.598f,8.359f);
            V door={k*9.319f,roof,f*(k<0?8.463f:-8.153f)};
            int flats=parts.integer(3,7)+(k==1&&b.ch.id==first?4:0);
            float height=parts.range(3.637f,4.577f);
            house(door,X*-k,near,far,flats,height,imod(shift+k,12),k<0?2:1);
            float tree=parts.range(5.87f,8.69f);
            if(!close())continue;
            b.trough({k*5.411f,roof,door.z-k*3.12f},3.651f,2.512f,.624f,Basis::along(X*k));
            b.tree({k*5.411f,roof+.619f,door.z-k*3.12f},tree,k<0);
        }
    }
    // Each chimney spans a stair. The street under the two intakes
    // stays open to the apartment doors, even when the shutters close.
    void chimney(float hand,float f){
        float z=hand*f*10.626f,axle=hand*9.893f;
        float base=roof+11.469f,mouth=base+5.865f;
        float top=mouth+6.128f;
        V out=-hand*f*Z;
        float front=z-out.z*1.643f;
        for(float s:{-1.f,1.f}){
            float x=axle+s*5.709f;
            V root={x,roof,z};
            b.clad(root,{1.089f,top-roof,3.718f},F::Fired);
            b.clad(root,{1.211f,2.287f,3.834f},F::CastIron);
            if(b.level==3)continue;
            for(float t:{-1.f,1.f}){
                V brace=root+Z*(1.565f*t);
                truss(brace+Y*5.968f,brace-s*X*2.143f+Y*11.905f,.462f,.572f,F::Copper);
            }
        }
        b.clad({axle,base,z},{12.804f,.794f,4.196f},F::CastIron);
        b.clad({axle,base+.794f,front},{11.061f,top-base-.794f,.853f},F::Zinc);
        b.turbine({axle,mouth,z+out.z*.21f},out,4.768f);
        // A stepped cowl sheds water on the long side, with a bank
        // of narrow exhaust slots facing down the avenue.
        int fins=(hand>0?7:3)+shift%3;
        float cap=top+.907f;
        b.clad({axle,top,z},{13.511f,.907f,4.556f},F::Copper);
        float depth=2.917f;
        for(int j=0;j<5;j++){
            float x=axle+hand*(j-2)*2.277f,y=fins*(j+2)*.278f;
            b.clad({x,cap,z},{2.264f,y,depth},j%2?F::CastIron:F::Fired);
            b.clad({x,cap+y,z},{2.394f,.439f,depth+.537f},F::Zinc);
            if(b.level>1)continue;
            for(float k:{-1.f,1.f}){
                V high={x,cap+y-.612f,z+(depth*.5f+.021f)*k};
                b.clad(high,{1.97f,.413f,.095f},F::Onyx);
                b.clad(high+Y*.416f,{1.974f,.092f,.139f},F::Opal);
            }
        }
        if(!close())return;
        for(int k=0;k<9;++k){
            V sill={axle,base+1.428f+k*1.127f,front};
            b.clad(sill-out*.478f,{10.517f,.249f,.624f},F::Copper);
            b.clad(sill-out*.789f+Y*.1f,{10.489f,.135f,.133f},F::Clear);
        }
        b.clad({axle,base-.114f,z},{11.224f,.135f,.481f},F::Opal);
    }
    void intake(){
        float f=shift%2?-1.f:1.f;
        float level=roof+airwalk;
        for(float s:{-1.f,1.f}){
            chimney(s,f);
            float end=f*s;
            flight({runway*s,roof,end*19.178f},{runway*s,level,end*crossing},4.144f,X*s);
            deck(s*8.39f,s*14.569f,end*crossing,-end*1.56f,level,.646f,F::Plank);
            if(!close())continue;
            b.railing({14.454f*s,level,end*2.104f},{14.454f*s,level,-end*1.469f},.896f);
            b.railing({14.359f*s,level,-end*1.475f},{8.467f*s,level,-end*1.475f},.896f);
        }
        deck(-8.39f,8.39f,-2.764f,2.764f,level,.79f,F::Zinc);
        b.blower({0,roof+.214f,6.623f*f},2.467f,airwalk-.797f,.756f);
        b.ch.fields.back().outlet={0,airwalk-.214f,-4.927f*f};
        for(float s:{-1.f,1.f}){
            V stub={s*7.381f,roof,0};
            b.clad(stub,{.751f,airwalk-.493f,1.972f},F::Fired);
            truss(stub+Y*(airwalk-4.787f),stub+Y*(airwalk-.447f)-X*(s*4.025f),.627f,.741f,F::Copper);
        }
        if(!close())return;
        // The narrow side remains passable without a slide.
        Basis gate=Basis::along(X);
        // The outlet opens onto a clear landing with a view downriver.
        // Put the wash screen over the east passage, away from the jet.
        V filter={3.356f,level,-f*.818f};
        constexpr float lip=1.192f,span=3.246f;
        b.box(filter+Y*(lip+.425f),{span,.85f,1.084f},Kind::Gate,Bay|Steam,gate);
        for(float s:{-1.f,1.f}){
            V foot=filter+Z*(s*1.577f);
            b.tube(foot,foot+Y*2.448f,.113f,Kind::Pipe,Steam);
            b.clad(foot,{.357f,.364f,.328f},F::Copper);
            b.clad(foot+Y*2.376f,{.428f,.183f,.414f},F::CastIron);
        }
        b.clad(filter+Y*2.298f,{.667f,.182f,3.679f},F::Copper);
        for(float k:{-1.f,1.f})
            b.clad(filter+Y*2.332f+X*(k*.352f),{.063f,.099f,2.828f},F::Opal);
        b.ch.shortcuts.push_back({{filter,gate},span-.221f,1.084f,lip,Shortcut::Shutter});
        b.railing({-8.26f,level,-f*2.652f},{8.26f,level,-f*2.652f},.872f);
        for(float s:{1.f,-1.f})
            b.railing({8.264f*s,level,f*2.662f},{2.276f*s,level,f*2.662f},.873f);
    }
    void yard(){
        // The ice seller works right on the corner. The little gap
        // behind the insulated trunk lets you cut inside the awning.
        float x=40-Borough::avenueWidth(b.ch.id);
        if(x<35.8f||!close())return;
        V spot={27.592f,street,26.372f};
        Basis f=Basis::along(norm(Z-X));
        b.box(spot+Y*.481f,{4.291f,.962f,.942f},Kind::Vault,Bay|Steam|Shop|Dock,f);
        b.ch.shortcuts.push_back({{spot,f},4.291f,.942f,.962f,Shortcut::Counter});
        b.clad(spot+f.x*1.209f+Y*4.568f,{8.057f,.183f,4.261f},F::GreenCanvas,f);
        b.clad(spot+f.x*4.987f+Y*4.117f,{.157f,.473f,4.349f},F::OchreCanvas,f);
        for(float s:{-1.f,1.f}){
            V post=spot+f.x*4.467f+f.z*(s*1.858f);
            b.clad(post,{.238f,4.493f,.227f},F::Wood,f);
            b.clad(post-f.x*3.14f+Y*4.238f,{7.674f,.346f,.23f},F::Copper,f);
            b.clad(post-f.x*3.139f+f.z*(s*.247f)+Y*4.126f,{7.829f,.521f,.174f},F::GreenCanvas,f);
            b.clad(post-f.x*3.141f+f.z*(s*.345f)+Y*4.118f,{7.827f,.068f,.061f},F::Opal,f);
        }
        b.clad(spot+f.x*3.878f,{1.367f,.714f,3.763f},F::Fired,f);
        b.clad(spot+f.x*3.874f+Y*.714f,{1.516f,.115f,3.807f},F::StoneCap,f);
        b.clad(spot+f.x*4.496f+Y*1.267f,{.173f,2.632f,3.342f},F::GreenCanvas,f);
    }
    void make(){
        footings();gallery();
        b.ch.name="The Stillhouse";
        b.ch.hub={0,street,0};
        b.ch.halls.push_back({{0,(pit+roof)*.5f,0},{24.758f,(roof-pit)*.5f,24.961f},
                              {.492f,.664f,.758f},.983f});
        b.ch.halls.back().condensing=true;
        for(float i:{-1.f,1.f})for(float j:{-1.f,1.f})condenser(i,j,parts.pick(3));
        flights();casing();loft();intake();yard();
    }
};
} // namespace gs
