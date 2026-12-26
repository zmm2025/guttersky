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
void main(){
    mat3 basis=mat3(axis[0],axis[1],axis[2]);
    ink=int(rawMaterial.a*255.+.5);
    vec3 rest=vertexPosition;
    if(ink>=32&&ink<=36){
        float gust=clockTime*1.91+dot(rest.xz,vec2(.738,.311));
        float bend=sin(gust)+.27*sin(gust*2.24+rest.z*2.12);
        rest.x+=.056*bend;
        rest.z+=.022*sin(gust*.93+rest.y*1.09);
        rest.y+=.021*cos(gust+rest.x*.67);
    }
    if(ink>=59&&ink<=62){
        vec2 st=rawMaterial.gb;
        float phase=clockTime*1.764+rest.y*.357+.315*rest.x+.142*rest.z;
        float ripple=(.16*sin(phase)+.057*sin(phase*2.57+st.x*6.))*st.y*st.y;
        rest.x+=ripple;
        rest.z+=ripple*.446;
    }
    // Load-bearing awnings use the same dye as the hanging silk.
    // Their tensioned corners stay at the real collision coordinates.
    if(ink>=70&&ink<=73)ink-=11;
    p=basis*rest+shift;
    local=vertexPosition;
    wash=rawMaterial.gb;
    vermilion=rawMaterial.r;
    norm=basis*rawNormal;
    surfaceNormal=rawNormal;
    sunPos=lightVP*vec4(p,1.);
    tone=rawMaterial.r*255./180.;
    gl_Position=vp*vec4(p-eye,1.);
}
