#include "view/panels.hpp"
#include "view/ribbon.hpp"
#include <cstdio>
using namespace gs;

static double area(Batch& m,Ink ink){
    double value=0;
    for(size_t i=0;i<m.data.size();i+=3){
        auto t=m.data.data()+i;
        if(t->rgba.a!=ink)continue;
        V n=cross(t[1].pos-t->pos,t[2].pos-t->pos);
        if(dot(n,t->normal)<-.0001f)return -1;
        value+=len(n)*.5;
    }
    return value;
}

// Raised lettering and map pins get their route colour from the
// surface shader. Only the road and the roof should contain strip faces.
static bool signs(){
    using routes::Move;
    Game game;
    routes::Guide guide;
    guide.path.origin=game.city.origin;
    guide.path.arrived=true;
    for(float angle:{0.f,.52f,2.01f}){
        Basis frame=Basis{}.turn(X,angle).turn(Z,-.61f*angle);
        auto [x,y,z]=frame;
        V roof=y*3.44f;
        game.r.p=-x*6.f+z*4.f;
        guide.path.steps={
            {game.r.p,y},{-x*2+z*4,y},{-x+z*4,y},{z*4.75f,y},{z*3.7f,y},{z*1.4f,y},
            {roof-z*1.24f,y,Move::Ascent,roof,x,1.f},{roof-z*2+x*.7f,y},
            {roof-z*3+x*.7f,y},{roof-z*10+x*.7f,y,Move::Slide,roof-z*6,x,1.f}
        };
        Batch strip;
        Ribbon ribbon;
        ribbon.build(strip,guide,game,game.r.p+y*1.6f);
        if(ribbon.count!=2||ribbon.contact[0].w>=0||strip.data.empty())return false;
        V prev{},last{};
        for(size_t j=0;j+5<strip.data.size();j+=6){
            auto v=strip.data.data()+j;
            V p=(v[0].pos+v[1].pos)*.5f,q=(v[2].pos+v[4].pos)*.5f;
            float clearance=dot(p,y)-(dot(p,y)>2?3.44f:0.f);
            if(clearance<.001f||clearance>.04f||fabsf(dot(q-p,y))>.025f)return false;
            if(len(q-p)<.003f)continue;
            V heading=norm(q-p);
            if(j&&len(last-p)<.01f&&dot(heading,prev)<.94f)return false;
            last=q;prev=heading;
        }
    }
    return true;
}

int main(){
    bool ok=signs();
    if(!ok)std::printf("Route left the surface or folded at a turn\n");
    PanelCuts cuts;
    for(float angle:{0.f,.314f,1.39f,2.773f}){
        Basis b=Basis{}.turn(Y,angle).turn(X,-.31f*angle);
        V u=b.x,v=b.y,w=b.z;
        V center={22.47f,53.f,-29.f};
        Batch m;
        m.rect(center,u*10,v*8,Stone);
        m.rect(center,-u*10,v*8,Deep);
        m.rect(center-w*.01f,u*10,v*8,Chalk);
        m.rect(center,u*3,v*4,Steel);
        m.rect(center+w*.00003f,u*3,v*4,Black);
        m.rect(center+u*2.f,u*2,v*1,Yellow);
        m.tri(center-u*8,center-u*6,center-u*7+v*3,Batch::mat(Coral));
        // A nonuniform dye across a terrain triangle must survive baking.
        m.tri(center-u,center+u,center+v,Batch::mat(Moss));
        m.data.back().rgba.g=23;
        for(int pass=0;pass<2;pass++){
            cuts.solve(m);
            // 320 m², with a 48 m² panel covered in part by an overlapping
            // stripe. The reverse side and a second sheet 1 cm away stay whole.
            auto expect=[&](Ink ink,float expected){
                double a=area(m,ink);
                if(std::abs(a-expected)>.005){
                    std::printf("angle %.2f pass %d ink %d area %.6f expected %.2f\n",angle,pass,int(ink),a,expected);
                    ok=false;
                }
            };
            expect(Stone,267);expect(Deep,320);expect(Chalk,320);expect(Steel,0);
            expect(Black,42);expect(Yellow,8);expect(Coral,3);expect(Moss,1);
        }
    }
    return !ok;
}
