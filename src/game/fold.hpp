#pragma once
#include "math.hpp"

namespace gs {

// A block has its own rigid survey frame. Origin changes only convert
// coordinates. The buildings, moving bodies, gravity and rays share one space.
struct Frame3 {
    V p{};
    Basis b{};
    V point(V q) const {return p+b*q;}
    V local(V q) const {return b.local(q-p);}
    Frame3 inverse() const {
        return {b.local(-p),{b.local(X),b.local(Y),b.local(Z)}};
    }
    Frame3 operator*(const Frame3 &relative)const{
        return {point(relative.p),b*relative.b};
    }
};
inline i64 floorDiv(i64 i,i64 n){return i/n-(i%n<0);}
inline int imod(i64 i,int n){return int((i%n+n)%n);}

// A survey is a sequence of tangent blocks joined at varying grades. The
// centre line is integrated in double precision. Only a short, relative
// displacement ever goes to physics, even thousands of kilometres out.
struct Fold {
    static constexpr int arc=20;
    static constexpr int grades[]={
        0,0,0,6,13,20,24,18,10,0,0,-7,-7,3,13,20,23,22,14,8,
        0,0,0,0,0,-12,-18,-18,-14,3,9,0,-8,-18,-17,-14,-8,-5,0,0,-10,-17,-18,-12,-3,
        0,0,0,11,15,6,-6,-12,-9,0,7,20,23,23,20,17,15,11,0,-8,0,0,0,8,16,17,6,
        0,0,0,0,0,-11,-22,-24,-23,-22,-19,-16,-6,-4,-5,0,0,-9,-14,-5,0,0,0,0
    };
    static constexpr int repeat=sizeof(grades)/sizeof(grades[0]);
    static constexpr double unit=3.14159265358979323846/180.;
    struct Slice {double y,z,c,s;};
    struct Bend {float theta,radius,ratio;};
    struct Survey {
        std::array<Slice,repeat+1> ground{};
        std::array<Bend,repeat> turns{};
        Survey(){
            ground[0]={0,0,1,0};
            int angle=0;
            for(int i=0;i<repeat;i++){
                double delta=grades[i]*unit;
                angle+=grades[i];
                auto [y,z,c,s]=ground[i];
                double cn=std::cos(angle*unit),sn=std::sin(angle*unit);
                if(grades[i]){
                    double radius=span.z/delta;
                    y+=radius*(c-cn);z+=radius*(s-sn);
                    turns[i]={float(delta),float(fabs(radius)),float(std::tan(.5*fabs(delta)))};
                }else{y+=span.z*s;z-=span.z*c;}
                ground[i+1]={y,z,cn,sn};
            }
        }
    };
    static const Survey& map(){static const Survey survey;return survey;}
    static Slice section(int i){return map().ground[i];}
    static int phase(Cell c){return imod(-c.z,repeat);}
    static Frame3 frame(Cell a,Cell b){
        if(a.z==b.z)return {offset(b-a),{}};
        auto p=section(phase(a)),q=section(phase(b));
        i64 turns=floorDiv(-b.z,repeat)-floorDiv(-a.z,repeat);
        const auto &step=map().ground.back();
        double dy=q.y-p.y+step.y*double(turns),dz=q.z-p.z+step.z*double(turns);
        float c=float(p.c*q.c+p.s*q.s),s=float(p.c*q.s-p.s*q.c);
        Basis axes{X,{0,c,s},{0,-s,c}};
        V position={float(b.x-a.x)*span.x,float(p.c*dy+p.s*dz),float(-p.s*dy+p.c*dz)};
        return {position+axes.y*(float(b.y)*span.y)-Y*(float(a.y)*span.y),axes};
    }
    static Bend grade(Cell a,int step){
        return map().turns[imod(-a.z-(step>0),repeat)];
    }
    static int turn(Cell a,int step){
        auto t=grade(a,step).theta;
        return (t>0.f)-(t<0.f);
    }
    static float side(Cell a,int step,float height){
        auto g=grade(a,step);
        int bend=turn(a,step);
        return bend?g.ratio*(g.radius-bend*(height+span.y*a.y)):span.z*.5f;
    }
    static Cell nearest(Cell origin,V p){
        Cell id=origin;
        id.x+=i64(floorf(p.x/span.x+.5f));
        // Tangent parcels meet on the bisector of adjacent foundation decks.
        // A sightline can cross more blocks than a physics step.
        // Retain the early exit at the first containing survey plane.
        for(int i=0;i<32;i++){
            V q=frame(origin,id).local(p);
            if(q.z>side(id,1,q.y)+.0002f){id.z++;continue;}
            if(q.z< -side(id,-1,q.y)-.0002f){id.z--;continue;}
            break;
        }
        return id;
    }
    static V normal(Cell origin,V pos){
        Cell id=nearest(origin,pos);
        Frame3 lot=frame(origin,id);
        V q=lot.local(pos);
        int k=turn(id,q.z>0.f?1:-1);
        if(!k)return lot.b.y;
        // The field is radial even in mid-air, alleys and rooms. Crossing
        // a block boundary changes coordinate systems but not the force.
        return lot.b*norm(V{0,grade(id,q.z>0.f?1:-1).radius-k*(q.y+span.y*id.y),-k*q.z},Y);
    }
    // Actual curved street datum between two block centres.
    static Frame3 street(Cell a,float z,float height=0){
        int bend=turn(a,z>0.f?1:-1);
        if(!bend)return {{0,height,z},{}};
        float wall=grade(a,z>0.f?1:-1).radius;
        float u=-z/wall;
        float s=bend*sinf(u),c=cosf(u);
        Basis axes{X,{0,c,s},{0,-s,c}};
        float r=wall-bend*span.y*a.y;
        // The sag of a shallow arc is much smaller than its radius.
        // Avoid cancellation at the join between two vertical quay walls.
        V point={0,2.f*bend*r*sq(sinf(.5f*u)),-r*sinf(u)};
        return {point+axes.y*height,axes};
    }
};
} // namespace gs
