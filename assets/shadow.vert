#version 330 core
layout(location=0) in vec3 vertexPosition;
uniform mat4 lightVP;
uniform vec3 shift;
uniform vec2 roll;
void main(){
    mat3 basis=mat3(1.,0.,0.,0.,roll.x,roll.y,0.,-roll.y,roll.x);
    gl_Position=lightVP*vec4(basis*vertexPosition+shift,1.);
}
