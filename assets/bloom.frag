#version 330 core
in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec2 stepUV;
uniform float threshold;

vec3 expose(vec2 p){
    vec3 c=texture(texture0,p).rgb;
    float hot=max(c.r,max(c.g,c.b));
    float luma=dot(c,vec3(.25,.62,.13));
    // Retain coloured signals through a pool of white reflected light.
    return c*smoothstep(.67,.986,hot*.72+.28*luma)*
        mix(.37,1.,smoothstep(.05,.29,hot-min(c.r,min(c.g,c.b))));
}
void main(){
    vec2 uv=fragTexCoord;
    if(threshold>.5){
        vec2 d=stepUV*.28;
        vec3 light=expose(uv);
        light+=expose(uv+d)+expose(uv-d)+expose(uv+vec2(d.x,-d.y))+expose(uv+vec2(-d.x,d.y));
        finalColor=vec4(light*.2,1.);
    }else{
        vec3 light=texture(texture0,uv).rgb*.1995;
        for(int i=1;i<=3;i++){
            float dist=float(i*2-1);
            float a=exp(-dist*dist*.125);
            float b=exp(-(dist+1.)*(dist+1.)*.125);
            vec2 stepVec=stepUV*(dist+b/(a+b));
            light+=(texture(texture0,uv+stepVec).rgb+texture(texture0,uv-stepVec).rgb)*(.1995*(a+b));
        }
        finalColor=vec4(light,1.);
    }
}
