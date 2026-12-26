#version 330 core
layout(location=0) in vec3 vertexPosition;
uniform mat4 lightVP;
uniform vec3 shift;
uniform vec3 axis[3];
void main(){
    mat3 basis=mat3(axis[0],axis[1],axis[2]);
    gl_Position=lightVP*vec4(basis*vertexPosition+shift,1.);
}
