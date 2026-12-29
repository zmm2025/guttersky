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
uniform float enhanced;
uniform sampler2D lightHaze;
uniform vec3 frameX;
uniform vec3 frameY;
uniform vec3 frameZ;
uniform vec3 sky;
uniform vec3 keyLight;
uniform float viewTan;
uniform float depthMode;
float linearZ(float depth){
    if(depthMode<0.)return .052/max(.052/1660.,depth);
    if(depthMode==0.)return .052/(1.0000313-depth);
    vec2 clip;
    float d;
    if(depth<=.26){clip=vec2(.052,1.66);d=depth/.26;}
    else if(depth<=.62){clip=vec2(1.6599,52.57);d=(depth-.26)/.36;}
    else{clip=vec2(52.569,1660.);d=(depth-.62)/.38;}
    return (clip.x*clip.y)/(clip.y-d*(clip.y-clip.x));
}
float sampleZ(vec2 p){return linearZ(texture(depths,p).r);}
float horizon(float dz,float size){
    // Keep contact shade local. A distant wall or a stream behind an
    // airborne foot must not receive a second silhouette of the shoe.
    return dz/(size+abs(dz))*(1.-smoothstep(size*1.18,size*3.32,abs(dz)));
}
float occlusion(vec2 p,float z,vec2 stepVec,float size){
    float a=horizon(z-sampleZ(p+stepVec),size);
    float b=horizon(z-sampleZ(p-stepVec),size);
    return max(0.,a+b-.065);
}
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
    vec4 surface=texture(texture0,p);
    vec3 base=surface.rgb;
    float d=texture(depths,p).r;
    float z=linearZ(d);
    vec4 other=vec4(texture(depths,p+dx+drift).r,texture(depths,p-dx+drift).r,
                   texture(depths,p+dy+drift).r,texture(depths,p-dy+drift).r);
    vec4 surrounding=vec4(linearZ(other.x),linearZ(other.y),linearZ(other.z),linearZ(other.w));
    vec4 gap=clamp(vec4(1.)-vec4(z)/surrounding,vec4(-1.),vec4(1.));
    float edge=max(abs(gap.x+gap.y),abs(gap.z+gap.w));
    float ink=smoothstep(.022,.118,edge)*(1.-smoothstep(28.,155.,z));
    if(enhanced>.5&&z<60.){
        float texel=2.*viewTan*z/viewport.y;
        float radius=clamp(.218/texel,2.,13.);
        float size=radius*texel;
        vec2 stepVec=vec2(dx.x,dy.y)*radius;
        float shade=occlusion(p,z,vec2(stepVec.x,0),size)+occlusion(p,z,vec2(0,stepVec.y),size);
        shade+=occlusion(p,z,stepVec*.38,size*.53)+occlusion(p,z,vec2(-1.,1.)*stepVec*.38,size*.53);
        base*=1.-min(.46,shade*.162)*(1.-smoothstep(24.,60.,z));
    }
    float l=dot(base,vec3(.26,.65,.09));
    if(intensity>.1){
        // A sparse screen print in the middle ink values. Keep the sky quiet.
        vec2 uv=gl_FragCoord.xy/max(3.65,viewport.y/219.);
        vec2 rot=mat2(.866,-.5,.5,.866)*uv;
        float dots=length(fract(rot)-.5);
        // Let coloured surfaces and the subject carry their own detail.
        // Reserve halftones for shadowed middle distances.
        float chroma=max(base.r,max(base.g,base.b))-min(base.r,min(base.g,base.b));
        float toner=smoothstep(.095,.219,l)*(1.-smoothstep(.354,.568,l))*
                    smoothstep(.93,4.36,z)*(1.-smoothstep(16.,59.,z))*
                    (1.-.77*smoothstep(.07,.4,chroma));
        float dotMask=1.-smoothstep(.16,.34,dots);
        float hatch=smoothstep(.83,1.,sin((rot.x-rot.y)*3.14+n*.27));
        float chip=dotMask*(.028+.019*smoothstep(.11,.48,1.-l));
        base-=(chip+hatch*.012)*toner*intensity;
        base=mix(base,vec3(.016,.027,.061),ink*.88*intensity);
        float offset=1.12+corner*(.18+4.*rush+4.*impact);
        float red=texture(texture0,p+dx*offset).r;
        base.r=mix(base.r,red,(.045+.18*rush)*intensity);
    }
    if(enhanced>.5){
        vec3 glow=texture(lightHaze,p).rgb;
        base+=glow*.55*(1.-min(vec3(1.),base));
    }
    if(z>1100.||surface.a<.999){
        vec3 eyeRay=normalize(frameZ+viewTan*(frameX*q.x*viewport.x/viewport.y+frameY*q.y));
        vec3 star=normalize(vec3(.58,.175,-.38));
        vec3 skyTone=mix(sky,keyLight,.46*pow(max(.0,dot(eyeRay,star)),6.));
        skyTone*=1.-.35*smoothstep(.06,.98,abs(eyeRay.y));
        base=mix(base,skyTone,max(1.-surface.a,smoothstep(1100.,1500.,z)));
    }
    base+=(n-.5)*.011*intensity;
    base=(base-.28)*1.047+.28;
    float t=smoothstep(.34,1.65,corner);
    base*=1.-.142*t;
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
