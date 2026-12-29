#pragma once
#include "game/city.hpp"
#include "rlgl.h"

namespace gs {
enum Ink:u8 {
    Carbon, Deep, Slate, Steel, Chalk, China, Black, Yellow, Vermilion, Light, Ice,
    Route, Glass, Coral, DarkPlate, Stone, Metal, Grating, Panel, Cloth, Rubber, Skin,
    Flats, Kiln, Offices, Oxide, Canvas, Porcelain, Louver, Tarmac, Tint, Uniform,
    Evergreen, Herb, Leaf, Petal, Apricot, Bark, Fir, Lime, Enamel, Ultramarine,
    Sandstone, Moss, Lagoon, Foam, SlateGlass, Suncloth, Mosaic, Hibiscus, Cinder, SeaGlass, Fieldstone, Runoff, Newsprint, SaltVein, Crust,
    Verdigris, Bronze, Madder, Peacock, Marigold, Violet, Skylight, Terrazzo, Fired, Plaster, Zinc, Shale, Plank,
    RedCanvas, GreenCanvas, OchreCanvas, BlueCanvas, Opal, Mullion, SwiftSilk, Transom,
    Current=86, Spindrift, FloodMark, RedBrick
};
// The upper bit marks a flexible surface. The blue channel measures
// how far a vertex is from the pinned seam or the root of the plant.
constexpr u8 flexible=128;
struct Vertex { V pos,normal;Color rgba; };
struct Batch {
    std::vector<Vertex> data;
    void clear(){data.clear();}
    static constexpr Color mat(Ink ink,float tone=1){
        u8 x=u8(std::clamp(tone*180.f,0.f,255.f));
        if(ink==Moss||ink==Lagoon||ink==Foam)return {x,118,0,u8(ink)};
        return {x,x,x,u8(ink)};
    }
    void tri(V a,V b,V c,Color col){
        V n=norm(cross(b-a,c-a),Y);
        data.push_back({a,n,col});data.push_back({b,n,col});data.push_back({c,n,col});
    }
    void quad(V a,V b,V c,V d,V n,Color col){
        data.push_back({a,n,col});data.push_back({b,n,col});data.push_back({c,n,col});
        data.push_back({c,n,col});data.push_back({d,n,col});data.push_back({a,n,col});
    }
    void quad(V a,V b,V c,V d,Ink ink,float tone=1){
        quad(a,b,c,d,norm(cross(b-a,c-a),Y),mat(ink,tone));
    }
    void mapped(Ink ink,V a,V b,V c,V d,float u0=0,float u1=1,float v0=0,float v1=1,u8 seed=180){
        V normal=norm(cross(b-a,d-a));
        auto vert=[&](V pos,float u,float v){
            Color col={seed,0,0,u8(ink)};
            col.g=u8(.5f+255*sat(u));col.b=u8(.5f+255*sat(v));
            data.push_back({pos,normal,col});
        };
        vert(a,u0,v1);vert(b,u1,v1);vert(c,u1,v0);
        vert(c,u1,v0);vert(d,u0,v0);vert(a,u0,v1);
    }
    void rect(V p,V dx,V dy,Ink ink,float tone=1){
        quad(p-dx-dy,p+dx-dy,p+dx+dy,p-dx+dy,ink,tone);
    }
    void box(V p,V size,Ink ink,Basis base={},float tone=1){
        V a=base.x*(size.x*.5f),b=base.y*(size.y*.5f),c=base.z*(size.z*.5f);
        Color col=mat(ink,tone);
        auto face=[&](V t,V x,V y,V n){quad(t-x-y,t+x-y,t+x+y,t-x+y,n,col);};
        face(p+a,b,c,base.x);face(p-a,c,b,-base.x);
        face(p+b,c,a,base.y);face(p-b,a,c,-base.y);
        face(p+c,a,b,base.z);face(p-c,b,a,-base.z);
    }
    void casing(V p,V size,float bevel,Ink ink,Basis base={},float tone=1.f){
        V r=size*.5f;
        float d=std::min({bevel,r.x*.89f,r.y*.89f});
        V z=base.z*r.z;
        V edge[8]={
            {-r.x+d,-r.y,0},{r.x-d,-r.y,0},{r.x,-r.y+d,0},{r.x,r.y-d,0},
            {r.x-d,r.y,0},{-r.x+d,r.y,0},{-r.x,r.y-d,0},{-r.x,-r.y+d,0}};
        Color col=mat(ink,tone);
        for(int i=0;i<8;i++){
            V a=p+base*edge[i],b=p+base*edge[(i+1)%8];
            tri(p+z,a+z,b+z,col);tri(p-z,b-z,a-z,col);
            quad(a-z,b-z,b+z,a+z,ink,tone);
        }
    }
    void bar(V a,V b,float w,float height,Ink ink,float tone=1,V up=Y){
        box((a+b)*.5f,{w,height,len(b-a)},ink,Basis::along(b-a,up),tone);
    }
    void pipe(V a,V b,float r,float rr,Ink ink,int sides=7,bool cap=true,float tone=1,V up=Y){
        Basis base=Basis::along(b-a,up);
        V old=base.x;
        for(int i=1;i<=sides;i++){
            float theta=tau*i/sides;
            V d=base.x*cosf(theta)+base.y*sinf(theta);
            V v0=a+old*r,v1=a+d*r,v2=b+d*rr,v3=b+old*rr;
            quad(v0,v1,v2,v3,ink,tone);
            if(cap){tri(a,v1,v0,mat(ink,tone));tri(b,v3,v2,mat(ink,tone));}
            old=d;
        }
    }
    void band(V p,V x,V y,float radius,float size,Ink ink,int count=32,float start=0,float extent=tau){
        V last=x*cosf(start)+y*sinf(start);
        for(int i=1;i<=count;i++){
            float a=start+extent*i/count;
            V d=x*cosf(a)+y*sinf(a);
            quad(p+last*(radius-size),p+last*radius,p+d*radius,p+d*(radius-size),ink);
            last=d;
        }
    }
    void cable(V a,V b,float sag,float width,Ink ink,int n=10){
        V prev=a;
        for(int i=1;i<=n;i++){
            float t=float(i)/n;
            V p=lerp(a,b,t)-Y*(4*sag*t*(1-t));
            V side=norm(cross(b-a,Y),X)*width*.5f;
            V u=Y*width*.5f;
            quad(prev-u,p-u,p+u,prev+u,ink);quad(prev+u,p+u,p-u,prev-u,ink);
            quad(prev-side,p-side,p+side,prev+side,ink);quad(prev+side,p+side,p-side,prev-side,ink);
            prev=p;
        }
    }
};
class MeshBuffer {
    unsigned vao=0,vbo=0;
    int count=0,capacity=0;
public:
    static void attributes(){
        rlSetVertexAttribute(0,3,RL_FLOAT,false,sizeof(Vertex),0);rlEnableVertexAttribute(0);
        rlSetVertexAttribute(1,3,RL_FLOAT,false,sizeof(Vertex),12);rlEnableVertexAttribute(1);
        rlSetVertexAttribute(2,4,RL_UNSIGNED_BYTE,true,sizeof(Vertex),24);rlEnableVertexAttribute(2);
    }
    MeshBuffer()=default;
    MeshBuffer(const MeshBuffer&)=delete;
    MeshBuffer& operator=(const MeshBuffer&)=delete;
    ~MeshBuffer(){release();}
    void release(){
        if(vao)rlUnloadVertexArray(vao);
        if(vbo)rlUnloadVertexBuffer(vbo);
        vao=vbo=0;capacity=count=0;
    }
    void upload(const Batch &src,bool dynamic=false){
        int total=int(src.data.size())*sizeof(Vertex);
        if(!total){count=0;return;}
        if(total>capacity||(!dynamic&&total<capacity/2)){
            release();
            capacity=dynamic?total+total/2:total;
            vao=rlLoadVertexArray();
            rlEnableVertexArray(vao);
            vbo=rlLoadVertexBuffer(dynamic?nullptr:src.data.data(),capacity,dynamic);
            rlEnableVertexBuffer(vbo);
            attributes();
            rlDisableVertexArray();rlDisableVertexBuffer();
            if(dynamic)rlUpdateVertexBuffer(vbo,src.data.data(),total,0);
        }else rlUpdateVertexBuffer(vbo,src.data.data(),total,0);
        count=int(src.data.size());
    }
    void draw(int first=0,int end=-1) const{
        int last=end<0?count:std::min(count,end);
        if(last<=first)return;
        rlEnableVertexArray(vao);rlDrawVertexArray(first,last-first);rlDisableVertexArray();
    }
    int vertices()const{return count;}
};
} // namespace gs
