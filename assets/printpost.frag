#version 330 core
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform sampler2D depths;
uniform vec2 viewport;
uniform float time;
uniform float rush;
uniform float impact;
uniform float power;
uniform float menuFade;
uniform float intensity;
float grain(vec2 p){
    return fract(52.982*fract(.06711056*p.x+.00583715*p.y));
}
void main(){
    vec2 p=fragTexCoord;
    vec2 q=p*2.-1.;
    vec2 dx=vec2(1./viewport.x,0.),dy=vec2(0.,1./viewport.y);
    float corner=dot(q,q);
    float n=grain(floor(gl_FragCoord.xy));
    vec2 drift=(n-.5)*vec2(dx.x,dy.y)*.52;
    vec3 base=texture(texture0,p).rgb;
    float d=texture(depths,p).r;
    float z=.052/(1.000104-d);
    vec4 other=vec4(texture(depths,p+dx+drift).r,texture(depths,p-dx+drift).r,
                   texture(depths,p+dy+drift).r,texture(depths,p-dy+drift).r);
    vec4 gap=clamp((vec4(d)-other)/max(.000002,1.-d),vec4(-1.),vec4(1.));
    float edge=max(abs(gap.x+gap.y),abs(gap.z+gap.w));
    float ink=smoothstep(.022,.118,edge)*(1.-smoothstep(28.,155.,z));
    float l=dot(base,vec3(.26,.65,.09));
    if(intensity>.1){
        // A sparse screen print in the middle ink values. Keep the sky quiet.
        vec2 uv=gl_FragCoord.xy/max(3.65,viewport.y/219.);
        vec2 rot=mat2(.866,-.5,.5,.866)*uv;
        float dots=length(fract(rot)-.5);
        float toner=smoothstep(.1,.28,l)*(1.-smoothstep(.51,.77,l))*(1.-smoothstep(32.,117.,z));
        float dotMask=1.-smoothstep(.16,.34,dots);
        float hatch=smoothstep(.83,1.,sin((rot.x-rot.y)*3.14+n*.27));
        base-=(dotMask*.078+hatch*.036)*toner*intensity;
        base=mix(base,vec3(.016,.027,.061),ink*.88*intensity);
        float offset=1.12+corner*(.18+4.*rush+4.*impact);
        float red=texture(texture0,p+dx*offset).r;
        base.r=mix(base.r,red,(.13+.26*rush)*intensity);
        base+=(n-.5)*.033*intensity;
    }
    float t=smoothstep(.34,1.65,corner);
    base*=1.-.158*t;
    if(rush>.02){
        float a=atan(q.y,q.x);
        float tseg=floor(time*13.);
        float r=grain(vec2(floor(a*138.),tseg));
        float line=smoothstep(.81,1.,r)*smoothstep(.5+r*.26,1.55,corner);
        base+=vec3(.95,.97,1.)*line*rush*.75;
    }
    base+=vec3(.97,.235,.08)*impact*t*.18;
    base+=vec3(.12,.7,.82)*power*t*.32;
    base=mix(base,vec3(.025,.045,.093),menuFade);
    finalColor=vec4(base,1.);
}
