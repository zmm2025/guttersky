#pragma once
#include "neighborhood.hpp"

namespace gs {

// A catchment is laid out on the developed surface of a weir. Every
// measurement is taken from the same lower lip, including the upper bank.
struct Sluice : Borough {
    Weir weir;
    int row,strip;
    float from,to,across;
    Frame3 local;
    Sluice(Cell id,u64 seed,int level=0):
        Borough(id,seed,level),weir(Weir::from(id,seed)),
        row(Weir::band(id)),strip(Weir::lane(id)),
        from(weir.end(row)),to(weir.end(row+1)),across(strip*Weir::across),
        local(weir.patch(row,strip).inverse()){
        ch.district=row<5?2:row<12?3:5;
    }
    Frame3 plane(float s,float x=0,float h=0)const{
        return local*weir.surface(lerp(from,to,s),across+x,h);
    }
    V site(float x,float t,float h=0)const{return plane(t,x,h).p;}
    void bed(float a,float b,float lo,float hi,float rise,float depth,unsigned marks){
        Road path;
        path.half=.5f*(b-a);path.thick=depth;path.marks=marks;
        bool straight=row>=Weir::arcs&&row<Weir::count-Weir::arcs;
        int steps=straight?1:std::max(1,int(ceilf((hi-lo)*(level==3?4:level==2?8:22))));
        for(int i=0;i<=steps;i++){
            auto q=plane(lerp(hi,lo,float(i)/steps),.5f*(a+b),rise);
            path.points.push_back({q.p,q.b});
        }
        path.finish();
        ch.roads.push_back(std::move(path));
    }
    void banks(){
        bed(-40.f,40.f,0,1,0,8.3f,Block|Courtyard);
    }
    Chunk make(){
        banks();
        return std::move(ch);
    }
};
} // namespace gs
