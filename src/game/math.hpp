#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <utility>
#include <vector>
#include "raylib.h"

namespace gs {
using V = Vector3;
using V2 = Vector2;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;
using u8 = std::uint8_t;
constexpr V X{1,0,0}, Y{0,1,0}, Z{0,0,1}, zero{};
constexpr float pi = 3.14159265359f, tau = pi*2;
constexpr float rad = pi/180.0f;
constexpr float sq(float f) { return f*f; }
constexpr float sat(float f) { return std::clamp(f,0.f,1.f); }
constexpr float lerp(float a,float b,float t) { return a+(b-a)*t; }
constexpr float smooth(float t) { return t*t*(3-2*t); }
constexpr float ease(float a,float b,float t) { return smooth(sat((t-a)/(b-a))); }
constexpr float sign(float x) { return x>=0.f?1.f:-1.f; }
inline float approach(float a,float b,float d) { return a+std::clamp(b-a,-d,d); }
inline float damp(float cur,float target,float k,float dt) { return lerp(cur,target,1.f-expf(-k*dt)); }
constexpr V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
constexpr V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
constexpr V operator-(V a){return {-a.x,-a.y,-a.z};}
constexpr V operator*(V a,float s){return {a.x*s,a.y*s,a.z*s};}
constexpr V operator*(float s,V a){return a*s;}
constexpr V operator/(V a,float s){return a*(1.f/s);}
inline V& operator+=(V &a,V b){return a=a+b;}
inline V& operator-=(V &a,V b){return a=a-b;}
inline V& operator*=(V &a,float s){return a=a*s;}
constexpr float dot(V v,V w){return v.x*w.x+v.y*w.y+v.z*w.z;}
constexpr V cross(V v,V w){return {v.y*w.z-v.z*w.y,v.z*w.x-v.x*w.z,v.x*w.y-v.y*w.x};}
constexpr float len2(V v){return dot(v,v);}
inline float len(V v){return sqrtf(len2(v));}
inline V norm(V v,V fallback=zero){float l=len2(v);return l>.0000001f?v/sqrtf(l):fallback;}
inline V limit(V v,float speed){return len2(v)>sq(speed)?norm(v)*speed:v;}
constexpr V reject(V v,V n){return v-n*dot(v,n);}
constexpr V lerp(V a,V b,float t){return a+(b-a)*t;}
inline V damp(V a,V b,float k,float dt){return lerp(a,b,1.f-expf(-k*dt));}
inline V abs3(V v){return {fabsf(v.x),fabsf(v.y),fabsf(v.z)};}
inline V rotate(V v,V n,float theta){
    float c=cosf(theta);
    return v*c + cross(n,v)*sinf(theta) + n*(dot(v,n)*(1-c));
}
inline V clamp3(V v,V r){return {std::clamp(v.x,-r.x,r.x),std::clamp(v.y,-r.y,r.y),std::clamp(v.z,-r.z,r.z)};}
inline float component(V v,int i){return i==0?v.x:i==1?v.y:v.z;}
inline V hinge(V root,V target,V pole,float a,float b){
    V d=target-root;
    V axis=norm(d,-Y);
    V swing=norm(reject(pole,axis),norm(cross(axis,X),Z));
    float r=std::clamp(len(d),fabsf(a-b)+.001f,a+b-.0005f);
    float w=(a*a-b*b+r*r)/(2*r);
    return root+w*axis+sqrtf(std::max(0.f,a*a-w*w))*swing;
}
struct Basis {
    V x=X,y=Y,z=Z;
    constexpr V operator*(V a) const{return x*a.x+y*a.y+z*a.z;}
    constexpr V local(V a) const{return {dot(a,x),dot(a,y),dot(a,z)};}
    constexpr Basis operator*(const Basis &b) const{return {*this*b.x,*this*b.y,*this*b.z};}
    V axis(int i) const {return i==0?x:i==1?y:z;}
    Basis turn(V n,float a) const {return {rotate(x,n,a),rotate(y,n,a),rotate(z,n,a)};}
    static Basis along(V f,V up=Y){
        V z=norm(f,Z);
        if(fabsf(dot(up,z))>.999f)up=fabsf(z.x)<.9f?X:Z;
        V x=norm(cross(up,z),X);
        return {x,cross(z,x),z};
    }
};
struct Cell {
    i64 x=0,y=0,z=0;
    bool operator==(const Cell &) const = default;
    constexpr Cell operator+(Cell a) const{return {x+a.x,y+a.y,z+a.z};}
    constexpr Cell operator-(Cell a) const{return {x-a.x,y-a.y,z-a.z};}
    constexpr Cell operator-() const{return {-x,-y,-z};}
};
constexpr Cell CX{1,0,0}, CY{0,1,0}, CZ{0,0,1};
constexpr V span{80,44,80};
inline V offset(Cell a){return {float(a.x)*span.x,float(a.y)*span.y,float(a.z)*span.z};}
inline Cell sector(V a){return {i64(floorf(a.x/span.x+.5f)),i64(floorf(a.y/span.y+.5f)),i64(floorf(a.z/span.z+.5f))};}
inline u64 hash64(u64 n) {
    n=(n^(n>>30))*0xbf58476d1ce4e5b9ULL;
    n=(n^(n>>27))*0x94d049bb133111ebULL;
    return n^(n>>31);
}
inline u64 hashCell(Cell c,u64 salt=0){
    return hash64(salt ^ hash64(u64(c.x)+0x6a09e667f3bcc909ULL)
        ^hash64(u64(c.y)+0xbb67ae8584caa73bULL)^hash64(u64(c.z)+0x3c6ef372fe94f82bULL));
}
struct Hasher {size_t operator()(Cell c)const{return size_t(hashCell(c));}};
struct Rng {
    u64 state;
    u32 next(){state+=0x9e3779b97f4a7c15ULL;return u32(hash64(state)>>32);}
    float uniform(){return (next()>>8)*(1.f/16777216.f);}
    float range(float a,float b){return lerp(a,b,uniform());}
    float side(){return (next()&1)?-1.f:1.f;}
    int pick(int n){return int((u64(next())*u64(n))>>32);}
    int integer(int a,int b){return a+pick(b-a+1);}
    bool chance(float t=.5f){return uniform()<t;}
};
constexpr Color rgb(u32 v){return {u8(v>>16),u8(v>>8),u8(v),255};}
constexpr Color alpha(Color c,float f){return {c.r,c.g,c.b,u8(255*sat(f))};}
constexpr Color mix(Color c,Color d,float f){
    return {u8(lerp(c.r,d.r,f)),u8(lerp(c.g,d.g,f)),u8(lerp(c.b,d.b,f)),u8(lerp(c.a,d.a,f))};
}
} // namespace gs
