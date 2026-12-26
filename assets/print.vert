#version 330 core
layout(location=0) in vec3 vertexPosition;
layout(location=1) in vec3 rawNormal;
layout(location=2) in vec4 rawMaterial;
uniform mat4 vp;
uniform mat4 lightVP;
uniform vec3 shift;
uniform vec2 roll;
uniform vec3 eye;
out vec3 p;
out vec3 local;
out vec3 norm;
out vec3 surfaceNormal;
out vec4 sunPos;
flat out int ink;
flat out float tone;
void main(){
    mat3 basis=mat3(1.,0.,0.,0.,roll.x,roll.y,0.,-roll.y,roll.x);
    p=basis*vertexPosition+shift;
    local=vertexPosition;
    norm=basis*rawNormal;
    surfaceNormal=rawNormal;
    sunPos=lightVP*vec4(p,1.);
    ink=int(rawMaterial.a*255.+.5);
    tone=rawMaterial.r*255./180.;
    gl_Position=vp*vec4(p,1.);
}
