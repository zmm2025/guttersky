#version 330 core
layout(location=0) in vec3 vertexPosition;
layout(location=2) in vec4 rawMaterial;
uniform float clockTime;
uniform mat4 lightVP;
uniform vec3 shift;
uniform vec3 axis[3];
#include "breeze.vert"
void main(){
    mat3 basis=mat3(axis[0],axis[1],axis[2]);
    int ink=int(rawMaterial.a*255.+.5);
    if(ink==84||ink==85){gl_Position=vec4(3.,3.,3.,1.);return;}
    vec3 world=(ink&128)!=0?breeze(basis,ink&127):basis*vertexPosition+shift;
    ink&=127;
    gl_Position=lightVP*vec4(world,1.);
}
