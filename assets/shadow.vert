#version 330 core
layout(location=0) in vec3 vertexPosition;
uniform mat4 lightVP;
uniform vec3 shift;
void main(){gl_Position=lightVP*vec4(vertexPosition+shift,1.);}
