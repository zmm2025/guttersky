#version 330 core
in vec3 p;
in vec3 local;
in vec3 norm;
in vec4 sunPos;
flat in int ink;
flat in float tone;
out vec4 finalColor;
uniform sampler2D shadowMap;
uniform vec3 eye;
uniform vec3 sun;
uniform vec3 haze;
uniform vec3 shade;
uniform vec3 warm;
uniform vec3 accent;
uniform float clockTime;
uniform float focusRange;
uniform float shadows;

float hash(vec2 v) {
    vec3 r=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
    r+=dot(r,r.yzx+33.33);
    return fract((r.x+r.y)*r.z);
}
float line(float pos,float size,float aa){
    return 1.-smoothstep(size,size+max(.0001,aa),abs(fract(pos+.5)-.5));
}
float block(vec2 v,vec2 rad,vec2 aa){
    vec2 s=1.-smoothstep(rad,rad+max(aa,vec2(.0001)),abs(v));
    return s.x*s.y;
}
float lighting(vec3 n){
    vec3 a=sunPos.xyz*.5+.5;
    vec2 d=abs(a.xy-.5);
    if(shadows<.5 || max(d.x,d.y)>.498||abs(a.z-.5)>.499)return 1.;
    vec2 stepSize=1./vec2(textureSize(shadowMap,0));
    float z=a.z-(.00018+.00035*(1.-max(0.,dot(n,sun))));
    float value=0.;
    for(int i=0;i<4;i++){
        vec2 o=vec2(i%2,i/2)-.5;
        value+=step(z,texture(shadowMap,a.xy+o*stepSize*1.15).r);
    }
    return mix(.25*value,1.,smoothstep(.40,.49,max(d.x,d.y)));
}
vec3 mist(vec3 dir){
    float key=pow(max(0.,dot(dir,normalize(vec3(sun.x,.18,sun.z)))),6.);
    vec3 pal=mix(haze,warm,key*.64);
    return mix(pal,shade,smoothstep(.12,1.,abs(dir.y-.035))*.42);
}
void main(){
    vec3 n=normalize(norm);
    vec3 view=p-eye;
    float dist=length(view);
    vec3 ray=view/max(.001,dist);
    float up=max(0.,n.y);
    vec3 plate=abs(n);
    vec2 uv=plate.y>.56?local.xz:vec2(plate.x>plate.z?local.z:local.x,local.y);
    vec2 aa=max(fwidth(uv),vec2(.0001));
    float pixel=max(aa.x,aa.y);
    float a=.42;
    if(ink==0)a=.055;
    if(ink==1)a=.17;
    if(ink==2)a=.33;
    if(ink==3)a=.54;
    if(ink==4)a=.78;
    if(ink==5)a=.96;
    if(ink==6)a=.012;
    if(ink==14)a=.245;
    if(ink==15)a=.88;
    if(ink==16)a=.68;
    if(ink==17)a=.43;
    if(ink==18)a=.49;
    if(ink==19)a=.215;
    if(ink==20)a=.073;
    if(ink==21)a=.64;
    float emitting=0.;
    float inkEdge=0.;
    if(ink>=14 && ink<=18){
        vec2 size=ink==15?vec2(3.,4.):ink==16?vec2(1.56,3.15):ink==17?vec2(1.1,2.4):vec2(2.6,3.6);
        vec2 cell=uv/size;
        vec2 id=floor(cell);
        vec2 q=fract(cell)-.5;
        vec2 w=aa/size;
        float rand=hash(id);
        a*=.91+.14*rand;
        float detail=1.-smoothstep(.025,.19,pixel);
        float seam=max(line(cell.x,.003,w.x),line(cell.y,.005,w.y));
        float seamLight=max(line(cell.x+.008,.002,w.x),line(cell.y-.012,.002,w.y));
        a+=detail*(seamLight*.07-seam*.32);
        vec2 corner=abs(q)-.455;
        float bolt=block(corner,vec2(.008,.0045),w);
        a-=.42*detail*bolt;
        if(ink==17){
            float hole=block(vec2(fract(uv.x*5.)-.5,fract(uv.y*2.)-.5),vec2(.29,.38),aa*vec2(5.,2.));
            a-=.27*hole*detail;
        }
        if((ink==14||ink==18)&&plate.y<.64){
            vec2 r=uv*vec2(.34,.305);
            float h=hash(floor(r)+24.52);
            vec2 f=fract(r)-.5;
            float recess=block(f,vec2(.385,.255),aa*.3);
            float slats=line(uv.y*4.,.12,aa.y*4.);
            if(h>.52)a-=recess*(.132+slats*.1*detail);
            if(h>.84){
                float slit=block(f+vec2(.0,-.16),vec2(.35,.037),aa*.3);
                emitting=slit*(.6+.37*hash(id*3.+7.));
            }
        }
        float s=hash(floor(uv*vec2(14.,.98)));
        a-=.08*step(.914,s)*detail;
        a+=.046*(hash(floor(uv*vec2(93.,55.)))-.5)*detail;
    }
    float key=dot(sun,n);
    float vis=lighting(n);
    float face=clamp(.47+.40*key+.21*n.y+.06*n.x,0.,1.);
    float lit=max(0.,key)*vis;
    float value=clamp(.1+face*.57+lit*.48,.0,1.);
    value=mix(value,floor(value*6.+.5)/6.,.5);
    a=clamp(a*tone,0.,1.15);
    vec3 black=vec3(.023,.038,.073);
    vec3 paper=mix(shade*.83+vec3(.23,.28,.32),warm*.85+vec3(.24,.23,.20),value);
    vec3 base=mix(black,paper,a*(.56+.52*value));
    base+=mix(shade*.12,warm*.095,lit)*a;
    base+=vec3(.014,.022,.04)*up;
    if(ink==7)base=vec3(1.,.685,.17)*(.72+.37*value);
    if(ink==8)base=accent*(.47+.55*value);
    if(ink==9)base=vec3(1.,.958,.75);
    if(ink==10)base=vec3(.33,.99,.99);
    if(ink==11)base=accent*(.88+.22*value);
    if(ink==12)base=mix(shade,haze,.47+.33*value);
    if(ink==13)base=vec3(1.,.32,.13);
    if(ink==19)base=mix(base,shade,.18);
    if(ink==21)base=vec3(.89,.49,.29)*(.48+.45*value);
    base=mix(base,mix(vec3(1.,.75,.41),vec3(.89,.98,1.),up),emitting);
    float glow=pow(max(0.,dot(ray,sun)),12.);
    vec3 air=mist(ray);
    float fog=1.-exp(-max(0.,dist-6.)*(.0085+.002*max(0.,-ray.y))*(175./focusRange));
    fog=mix(fog,1.,smoothstep(focusRange*.83,focusRange*1.5,dist));
    vec3 color=mix(base,air,fog);
    color+=warm*glow*min(.27,dist*.0017);
    float high=1.-smoothstep(0.,1.,abs(n.y));
    color+=air*high*.018;
    finalColor=vec4(color,1.);
}
