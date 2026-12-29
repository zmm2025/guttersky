#version 330 core
layout(location=0) in vec3 vertexPosition;
layout(location=1) in vec3 rawNormal;
layout(location=2) in vec4 rawMaterial;
uniform mat4 vp;
uniform mat4 lightVP;
uniform vec3 shift;
uniform float clockTime;
uniform vec3 axis[3];
uniform vec3 eye;
out vec3 p;
out vec3 local;
out vec2 wash;
out float vermilion;
out vec3 norm;
out vec3 surfaceNormal;
out vec4 sunPos;
flat out int ink;
flat out float tone;
#include "breeze.vert"
void main(){
    mat3 basis=mat3(axis[0],axis[1],axis[2]);
    ink=int(rawMaterial.a*255.+.5);
    vec3 world=(ink&128)!=0?breeze(basis,ink&127):basis*vertexPosition+shift;
    ink&=127;
    // Load-bearing awnings use the same dye as the hanging silk.
    // Their tensioned corners stay at the real collision coordinates.
    if(ink>=70&&ink<=73)ink-=11;
    p=world;
    local=vertexPosition;
    wash=rawMaterial.gb;
    vermilion=rawMaterial.r;
    norm=basis*rawNormal;
    surfaceNormal=rawNormal;
    sunPos=lightVP*vec4(p,1.);
    tone=rawMaterial.r*255./180.;
    if(ink==86)tone=1.;
    gl_Position=vp*vec4(p-eye,1.);
}
