#version 330 core
layout(location=0) in vec3 vertexPosition;
layout(location=2) in vec4 rawMaterial;
uniform float clockTime;
uniform mat4 lightVP;
uniform vec3 shift;
uniform vec3 axis[3];
void main(){
    mat3 basis=mat3(axis[0],axis[1],axis[2]);
    int ink=int(rawMaterial.a*255.+.5);
    if(ink==84||ink==85){gl_Position=vec4(3.,3.,3.,1.);return;}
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
    gl_Position=lightVP*vec4(basis*rest+shift,1.);
}
