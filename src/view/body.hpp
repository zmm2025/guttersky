#pragma once
#include "geometry.hpp"
#include "platform/files.hpp"
#include "game/skeleton.hpp"

namespace gs {

// The courier's bind mesh uses anatomy adapted from Blender Studio's
// Human Base Meshes v1.4.1 (CC0), with a new costume, portrait and weights.
class Courier {
    using Frames=Skeleton::Frames;
    using Index=std::uint16_t;
    struct Point {
        V p,n;
        u8 bone[4],weight[4];
        Color dye;
    };
    struct Header {char tag[4];u32 vertices,indices,hidden;};
    static_assert(sizeof(Point)==36 && sizeof(Skeleton::Frame)==48 && sizeof(Header)==16);
    Frames rest{};
    std::vector<Point> points;
    std::vector<Index> triangles;
    std::vector<Vertex> moving;
    u32 hidden=0,folded=0;

    // Blend rigid motions as dual quaternions. Linear position blending
    // collapses the wrist when a palm turns through half a revolution.
    struct Spin {
        V v;
        float w;
        Spin operator+(Spin b)const{return {v+b.v,w+b.w};}
        Spin operator*(float f)const{return {v*f,w*f};}
        V turn(V p)const{return p+2.f*cross(v,cross(v,p)+p*w);}
        static Spin from(Basis b){
            float xx=b.x.x,yy=b.y.y,zz=b.z.z;
            V skew{b.y.z-b.z.y,b.z.x-b.x.z,b.x.y-b.y.x};
            Spin q;
            if(xx+yy+zz>0)q={skew,1+xx+yy+zz};
            else if(xx>=yy&&xx>=zz)q={{1+xx-yy-zz,b.x.y+b.y.x,b.z.x+b.x.z},skew.x};
            else if(yy>=zz)q={{b.x.y+b.y.x,1-xx+yy-zz,b.z.y+b.y.z},skew.y};
            else q={{b.z.x+b.x.z,b.z.y+b.y.z,1-xx-yy+zz},skew.z};
            return q*(1.f/sqrtf(len2(q.v)+q.w*q.w));
        }
    };
    struct Motion {
        Spin q,d;
        static Motion between(const Skeleton::Frame& bind,const Skeleton::Frame& target){
            auto move=[&](V v){return target.b*bind.b.local(v);};
            auto q=Spin::from({move(X),move(Y),move(Z)});
            V offset=target.p-move(bind.p);
            return {q,{offset*q.w+cross(offset,q.v),-dot(offset,q.v)}};
        }
        V shift()const{return d.v*q.w-q.v*d.w+cross(q.v,d.v);}
        void add(Motion b,float weight){
            if(dot(q.v,b.q.v)+q.w*b.q.w<0)weight=-weight;
            q=q+b.q*weight;
            d=d+b.d*weight;
        }
        void normalize(){
            float f=1.f/sqrtf(len2(q.v)+q.w*q.w);
            q=q*f;d=d*f;
        }
    };
public:
    bool init(Bytes file){
        Header h{};
        if(!file||file.size<int(sizeof h))return false;
        memcpy(&h,file.data,sizeof h);
        if(memcmp(h.tag,"RUN1",4)||!h.vertices||h.vertices>65535||h.hidden>h.indices||
           h.hidden%3||h.indices%3||sizeof h+sizeof rest+h.vertices*sizeof(Point)+
            h.indices*sizeof(Index)!=size_t(file.size))return false;
        auto data=file.data+sizeof h;
        memcpy(&rest,data,sizeof rest);
        data+=sizeof rest;
        points.resize(h.vertices);
        memcpy(points.data(),data,points.size()*sizeof(Point));
        triangles.resize(h.indices);
        memcpy(triangles.data(),data+points.size()*sizeof(Point),triangles.size()*sizeof(Index));
        hidden=h.hidden;
        for(auto& p:points){
            unsigned sum=0;
            for(int i=0;i<4;i++){
                if(p.bone[i]>=rest.size())return false;
                sum+=p.weight[i];
            }
            if(!p.weight[0]||sum!=255)return false;
        }
        for(auto i:triangles)if(i>=points.size())return false;
        // During a roll the outside view follows the shoulder through
        // a full turn. The stabilized eye stays above the ground. Keep
        // the jacket and thighs that pass through that eye in shadow only.
        auto nearEye=[&](Index index){
            int bone=points[index].bone[0];
            int part=(bone-10)%25;
            return bone<10||part==Skeleton::Thigh||part==Skeleton::Upper||
                   part==Skeleton::Clavicle||part==Skeleton::Elbow;
        };
        folded=hidden;
        for(size_t i=hidden;i<triangles.size();i+=3){
            if(!nearEye(triangles[i])&&!nearEye(triangles[i+1])&&!nearEye(triangles[i+2]))continue;
            for(int j=0;j<3;j++)std::swap(triangles[i+j],triangles[folded+j]);
            folded+=3;
        }
        moving.resize(h.vertices);
        return true;
    }
    int draw(Batch& m,const Posture& body,const Runner& r,float time,bool first,bool shadows){
        Skeleton rig(rest,body,r,time);
        std::array<Motion,Skeleton::count> motions;
        for(int i=0;i<Skeleton::count;i++)motions[i]=Motion::between(rest[i],rig.pose[i]);
        for(size_t i=0;i<points.size();i++){
            auto& p=points[i];
            Motion m=motions[p.bone[0]];
            if(p.weight[0]!=255){
                float f=1.f/p.weight[0];
                for(int j=1;j<4&&p.weight[j];j++)m.add(motions[p.bone[j]],f*p.weight[j]);
                m.normalize();
            }
            moving[i]={body.pelvis+m.shift()+m.q.turn(p.p),m.q.turn(p.n),p.dye};
        }
        // Keep the head in the shadow pass when looking through its eyes.
        auto mask=r.roll>0?folded:hidden;
        auto skip=first&&!shadows?mask:0;
        auto start=m.data.size();
        m.data.resize(start+triangles.size()-skip);
        for(size_t i=skip;i<triangles.size();i++)m.data[start+i-skip]=moving[triangles[i]];
        return first&&shadows?int(start+mask):0;
    }
};
} // namespace gs
