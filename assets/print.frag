#version 330 core
in vec3 p;
in vec3 local;
in vec3 norm;
in vec3 surfaceNormal;
in vec4 sunPos;
flat in int ink;
flat in float tone;
out vec4 finalColor;
uniform sampler2D shadowMap;
uniform vec3 eye;
uniform vec3 gravityUp;
uniform vec3 sun;
uniform vec3 haze;
uniform vec3 shade;
uniform vec3 warm;
uniform vec3 accent;
uniform float clockTime;
uniform float focusRange;
uniform float shadows;
uniform int fixtureCount;
uniform vec4 fixture[10];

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
    float key=pow(max(0.,dot(dir,normalize(sun-.55*gravityUp))),6.);
    vec3 pal=mix(haze,warm,key*.64);
    return mix(pal,shade,smoothstep(.12,1.,abs(dot(dir,gravityUp)-.035))*.42);
}
void main(){
    vec3 n=normalize(norm);
    vec3 view=p-eye;
    float dist=length(view);
    vec3 ray=view/max(.001,dist);
    float ny=dot(n,gravityUp);
    float up=max(0.,ny);
    vec3 plate=abs(normalize(surfaceNormal));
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
    if(ink==15)a=.765;
    if(ink==16)a=.68;
    if(ink==17)a=.43;
    if(ink==18)a=.49;
    if(ink==19)a=.215;
    if(ink==20)a=.073;
    if(ink==21)a=.64;
    float emitting=0.;
    float weathered=0.;
    if(ink>=14 && ink<=18){
        vec2 size=ink==15?vec2(3.,4.):ink==16?vec2(1.56,3.15):ink==17?vec2(1.1,2.4):vec2(2.6,3.6);
        vec2 cell=uv/size;
        vec2 id=floor(cell);
        vec2 q=fract(cell)-.5;
        vec2 w=aa/size;
        float rand=hash(id);
        a*=.91+.14*rand;
        vec2 vertical=plate.y>.56?vec2(uv.y,uv.x):uv;
        float oxide=hash(floor(vertical*vec2(2.4,.083)));
        float drip=hash(floor((vertical+11.38)*vec2(15.,.34)));
        float hair=hash(floor((vertical+41.24)*vec2(37.,.052)));
        float sand=.061*(1.-smoothstep(.015,.21,pixel));
        a-=sand*(oxide*.74+drip*.42+hair*.23)*smoothstep(.35,.85,oxide);
        weathered=smoothstep(.74,.96,oxide*.54+drip*.46)*smoothstep(.01,.22,abs(q.y))*.34;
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
    float fenestra=0., glassWarm=0., stained=0.;
    if(ink>=22&&ink<=24){
        bool flats=ink==22,office=ink==24;
        vec2 size=flats?vec2(2.45,3.23):office?vec2(1.63,3.66):vec2(4.35,4.48);
        vec2 tile=(uv+vec2(1.22,.23))/size;
        vec2 cell=floor(tile);
        vec2 v=fract(tile)-.5,w=aa/size;
        float variation=hash(cell+floor(local.xz*.002));
        float bay=hash(vec2(cell.x-.82,3.));
        float storey=hash(vec2(cell.y+.13,5.));
        float detail=1.-smoothstep(.042,.28,pixel);
        float paint=flats?.72:office?.55:.56;
        float strip=line(tile.y,.048,w.y);
        float joint=line(tile.x,.016,w.x);
        float runoff=hash(vec2(floor(uv.x*4.41),floor(uv.y*.25)));
        a=paint+.106*(bay-.5)+.095*(storey-.5)-.09*runoff;
        if(plate.y<.53){
            vec2 span=flats?vec2(.357,.251):office?vec2(.46,.331):vec2(.411,.198);
            if(ink==23)v.y-=.164;
            if(flats&&bay<.18)span.x=.175;
            float opening=block(v,span,w);
            float shadow=block(v-vec2(.012,-.026),span+vec2(.021,.031),w);
            float sill=block(v+vec2(0.,span.y+.024),vec2(span.x+.06,.019),w);
            float jamb=block(v-vec2(.0,.085),span-vec2(.025,.02),w);
            float pane=block(v,span-vec2(.021,.017),w);
            float split=flats?2.:office?1.:5.;
            float mullion=line((v.x/span.x+1.)*.5*split,.024,w.x*split);
            float crossbar=line(v.y-.09,.014,w.y);
            float blind=step(.58,variation)*smoothstep(-.19,.12,v.y-variation+.82);
            float curtains=step(.76,hash(cell+4.62))*smoothstep(.08,.19,abs(v.x));
            float reflection=.23+.16*variation+.13*cos(dot(ray,gravityUp)*6.+7.84)+.043*bay;
            if(!office&&!flats&&bay<.17){
                opening=0.;pane=0.;sill=0.;shadow=0.;
                a-=.076*line(uv.y*3.15,.22,aa.y*3.15)*detail;
            }
            a=a-.19*strip-.04*joint-.14*shadow+.22*sill;
            a=mix(a,.076,opening);
            a=mix(a,reflection-.21*jamb+.115*blind+.11*curtains,pane);
            a-=.097*max(mullion,crossbar)*opening*detail;
            float glow=hash(cell+floor(local.z*.032)+34.44);
            float litWindow=step(flats?.68:office?.82:.86,glow);
            glassWarm=hash(cell-19.7);
            fenestra=pane*(1.-.94*detail*max(mullion,crossbar));
            emitting=litWindow*fenestra*(.48+.45*variation)*(1.-.7*curtains)*(1.-.6*blind);
            if(flats){
                vec2 course=uv*vec2(2.4,5.6);
                course.x+=mod(floor(course.y),2.)*.5;
                float mortar=max(line(course.y,.044,aa.y*5.6),line(course.x,.019,aa.x*2.4));
                a-=mortar*.101*(1.-opening)*detail;
                stained=(1.-opening)*step(.4,bay)*.51;
            }
            a-=.21*hash(vec2(floor(uv.x*18.),cell.y))*sill;
            weathered=step(.66,runoff)*.19*(1.-opening);
        }
    }
    if(ink==25){
        float patina=hash(floor(uv*vec2(8.,.7)))+.31*hash(floor(uv*vec2(24.,5.)));
        a=.39+patina*.19;
        a-=line(uv.y*.71,.014,aa.y*.71)*.17;
        stained=.54+.32*smoothstep(.39,.93,patina);
    }
    if(ink==26)a=.81-.063*line(uv.x*2.32,.14,aa.x*2.32);
    if(ink==27){
        vec2 tile=uv*vec2(2.65,1.73);
        a=.86+.074*hash(floor(tile))-.16*max(line(tile.x,.012,aa.x*2.65),line(tile.y,.021,aa.y*1.73));
    }
    if(ink==28){
        float bar=line(uv.y*7.93,.18,aa.y*7.93);
        a=.15+.29*bar-.12*line(uv.x*1.2,.027,aa.x*1.2);
    }
    if(ink==29){
        float grain=hash(floor(uv*30.13));
        a=.31+.085*grain+.04*hash(floor(uv*2.3));
        a-=.15*max(line(uv.x*.23,.004,aa.x*.23),line(uv.y*.36,.004,aa.y*.36));
    }
    if(ink==30)a=.84;
    if(ink==31)a=.25;
    float key=dot(sun,n);
    float vis=lighting(n);
    float face=clamp(.47+.40*key+.21*ny+.06*n.x,0.,1.);
    float lit=max(0.,key)*vis;
    float value=clamp(.06+face*.58+lit*.62,.0,1.);
    float sky=max(0.,.45+ny*.52);
    float horizon=abs(dot(-ray,n));
    float rim=pow(clamp(1.-horizon,0.,1.),3.);
    float metal=ink==14||ink==16||ink==17||ink==3?1.:.22;
    value=mix(value,floor(value*6.+.5)/6.,.5);
    a=clamp(a*tone,0.,1.15);
    vec3 black=vec3(.014,.024,.053);
    vec3 cool=shade*.83+vec3(.1,.155,.21);
    vec3 paper=mix(cool,warm*.88+vec3(.24,.208,.18),value*value*.77+.23*value);
    vec3 base=mix(black,paper,a*(.60+.47*value));
    base+=mix(shade*.16,warm*.09,lit)*a;
    base+=haze*(.045*sky+.06*up)*(.18+a*.82);
    base=mix(base,base*vec3(1.21,.85,.66),weathered);
    float glint=pow(clamp(dot(normalize(sun-ray),n),0.,1.),22.);
    base+=warm*(.24*glint*metal*vis);
    float cold=1.-smoothstep(.16,.58,warm.r);
    base*=1.-cold*.24;
    if(ink==7)base=vec3(1.,.685,.17)*(.72+.37*value);
    if(ink==8)base=accent*(.47+.55*value);
    if(ink==9)base=vec3(1.,.958,.75);
    if(ink==10)base=vec3(.33,.99,.99);
    if(ink==11)base=accent*(.88+.22*value);
    if(ink==12)base=mix(shade,haze,.47+.33*value);
    if(ink==13)base=vec3(1.,.32,.13);
    if(ink==19)base=mix(base,shade,.18);
    if(ink==21)base=vec3(.89,.49,.29)*(.48+.45*value);
    if(ink==19||ink==20||ink==1)base+=haze*rim*.19;
    else base+=mix(haze,warm,lit)*rim*(.021+.112*metal);
    if(ink==12)base+=mix(haze,warm,lit)*(.24*rim+.13*glint);
    base=mix(base,base*vec3(1.55,.84,.51)+vec3(.097,.028,.007),stained);
    base+=fenestra*(haze*.091+.038*warm);
    if(ink==26)base=mix(base,mix(accent,warm,.21),.75);
    if(ink==30)base=mix(shade,haze,.72)*(.73+value*.3);
    if(ink==31)base=mix(black,haze,.16+.26*value);
    base=mix(base,mix(vec3(1.,.68,.31),vec3(.89,.98,1.),max(up,smoothstep(.62,.91,glassWarm))),emitting);
    if(dist<27.){
        vec3 light=vec3(0.);
        for(int i=0;i<fixtureCount;i++){
            vec4 src=fixture[i];
            vec3 d=src.xyz-p;
            float d2=dot(d,d);
            float factor=1.-d2/(src.w*src.w);
            if(factor>0.){
                float incidence=clamp(dot(n,d)*inversesqrt(d2+.035),0.,1.);
                float fade=1.-smoothstep(14.,22.,length(src.xyz-eye));
                float gain=factor*factor*(.085+incidence*.91)*fade;
                light+=gain*(src.w>0.?vec3(.85,.38,.09):vec3(.04,.38,.53));
            }
        }
        base+=light*(.11+.56*a)*(1.-clamp(base,0.,1.));
    }
    float glow=pow(max(0.,dot(ray,sun)),12.);
    vec3 air=mist(ray);
    float fog=1.-exp(-max(0.,dist-5.)*(.00171+.0022*max(0.,-dot(ray,gravityUp)))*(850./focusRange));
    fog*=.88+.12*smoothstep(21.,237.,dist);
    fog=mix(fog,1.,smoothstep(focusRange*.78,focusRange,dist));
    vec3 color=mix(base,air,fog);
    color+=warm*glow*min(.27,dist*.0017);
    float high=1.-smoothstep(0.,1.,abs(n.y));
    color+=air*high*.012;
    color+=warm*(pow(max(.0,dot(ray,normalize(sun*vec3(1.,.57,1.)))),9.))*.076*smoothstep(7.,65.,dist);
    color=max(color,vec3(.008,.016,.031));
    finalColor=vec4(color,1.);
}
