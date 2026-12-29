#version 330 core
in vec3 p;
in vec3 local;
in vec2 wash;
in float vermilion;
in vec3 norm;
in vec3 surfaceNormal;
in vec4 sunPos;
flat in int ink;
flat in float tone;
out vec4 finalColor;
uniform sampler2D shadowMap;
uniform sampler2D runnerMap;
uniform mat4 runnerVP;
uniform float runnerCast;
uniform sampler2D silk;
uniform mat4 lightVP;
uniform float shadowProjection;
uniform vec3 eye;
uniform vec3 axis[3];
uniform vec3 gravityUp;
uniform vec3 sun;
uniform vec3 haze;
uniform vec3 shade;
uniform vec3 warm;
uniform vec3 accent;
uniform float clockTime;
uniform float pressPhase;
uniform float focusRange;
uniform float lowBank;
uniform float shadows;
uniform int fixtureCount;
uniform vec4 fixture[10];
uniform int printCount;
uniform vec4 contact[6];
uniform int ringCount;
uniform vec4 rings[12];
uniform vec4 prints[36];
uniform int markCount;
uniform vec4 mark[12];
uniform int boundsCount;
uniform vec4 chambers[30];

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
float runnerVisibility(vec3 n){
    if(runnerCast<.5)return 1.;
    vec3 a=(runnerVP*vec4(p,1.)).xyz*.5+.5;
    if(max(abs(a.x-.5),abs(a.y-.5))>.495||a.z<=0.||a.z>.99)return 1.;
    vec2 dims=vec2(textureSize(runnerMap,0));
    vec2 pos=a.xy*dims-.5;
    ivec2 center=ivec2(floor(pos+.5));
    vec2 phase=pos-vec2(center);
    float bias=.00014+.00019*(1.-abs(dot(n,sun)));
    float lit=0.,total=0.;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x){
        vec2 w=max(vec2(0.),1.55-abs(vec2(x,y)-phase));
        float weight=w.x*w.y;
        lit+=weight*step(a.z-bias,texelFetch(runnerMap,center+ivec2(x,y),0).r);
        total+=weight;
    }
    return mix(lit/total,1.,smoothstep(.34,.95,a.z));
}
float lighting(vec3 n){
    vec3 a=sunPos.xyz*.5+.5;
    vec2 d=abs(a.xy-.5);
    if(shadows<.5 || max(d.x,d.y)>.498||abs(a.z-.5)>.499)return 1.;
    // Compare at the centre of each texel on the receiver plane. A single
    // depth shared by all four samples leaves stripes on sunlit surfaces,
    // especially with the smaller shadow texture.
    ivec2 dims=textureSize(shadowMap,0);
    vec2 grid=a.xy*vec2(dims)-.5;
    ivec2 base=ivec2(floor(grid));
    vec2 frac=fract(grid);
    float facing=dot(n,sun);
    vec2 slope=(lightVP*vec4(n,0.)).xy*shadowProjection/max(.09,abs(facing));
    slope*=sign(facing)/vec2(dims);
    float z=a.z-(.000049+.000073*(1.-abs(facing)));
    float value=0.;
    for(int i=0;i<4;i++){
        ivec2 offset=ivec2(i%2,i/2);
        vec2 c=vec2(offset)-frac;
        vec2 weight=1.-abs(c);
        float test=z+dot(c,slope);
        value+=weight.x*weight.y*step(test,texelFetch(shadowMap,base+offset,0).r);
    }
    return min(runnerVisibility(n),mix(value,1.,smoothstep(.40,.49,max(d.x,d.y))));
}
vec3 mist(vec3 dir){
    float key=pow(max(0.,dot(dir,normalize(sun-.55*gravityUp))),6.);
    vec3 pal=mix(haze,warm,key*.64);
    return mix(pal,shade,smoothstep(.12,1.,abs(dot(dir,gravityUp)-.035))*.42);
}
// Hand-dyed cloth, skin, hair, hardware, leather and the eye catchlight.
// The courier carries the local light of each room into the foreground.
vec3 runnerSurface(vec3 n,vec3 ray,float d){
    vec3 dye=vec3(vermilion,wash);
    float vis=lighting(n);
    float sky=dot(n,gravityUp);
    float key=dot(n,sun);
    float edge=pow(1.-clamp(dot(-ray,n),0.,1.),3.5);
    float print=ink==79?.28:.133;
    float wrap=smoothstep(-print,.57,key);
    vec3 ambient=mix(vec3(.52,.62,.76),vec3(.964,.968,1.),sky*.45+.5);
    ambient*=mix(vec3(.885,.91,.97),vec3(.97,1.,1.),wrap);
    vec3 bounce=mix(shade,haze,.68);
    vec3 light=ambient+warm*(.27*vis*wrap+.11*max(0.,key));
    vec3 glint=normalize(sun-ray);
    float shine=clamp(dot(n,glint),0.,1.);
    float spec=ink==81?.65:ink==82?.153:ink==80?.104:ink==79?.063:.037;
    float power=ink==81?58.:ink==79?23.:13.;
    vec3 fill=vec3(0.);
    for(int i=0;i<fixtureCount;i++){
        vec4 src=fixture[i];
        vec3 delta=src.xyz-p;
        float dd=dot(delta,delta);
        float f=max(0.,1.-dd/(src.w*src.w));
        float incident=clamp(dot(n,delta)*inversesqrt(dd+.019),0.,1.);
        fill+=f*f*(.125+incident)*(src.w>0.?vec3(.93,.48,.26):vec3(.16,.55,.68));
    }
    vec3 pigment=dye*(light+fill*.61);
    pigment+=warm*(pow(shine,power)*spec*(.21+.79*vis));
    pigment+=mix(bounce,warm,wrap)*edge*(ink==80?.235:.106);
    if(ink==79)pigment+=vec3(.051,.012,.004)*smoothstep(-.3,.55,key);
    if(ink==83)pigment=dye;
    return pigment;
}
void main(){
    vec3 n=normalize(norm);
    vec3 view=p-eye;
    float dist=length(view);
    vec3 ray=view/max(.001,dist);
    if(ink==87){
        float glint=.43+.34*dot(n,sun)+.196*abs(dot(ray,n));
        finalColor=vec4(tone*mix(vec3(.122,.473,.536),vec3(.905,.981,.881),glint),1.);
        return;
    }
    if(ink==84||ink==85){
        float edge=abs(wash.x*2.-1.);
        float head=fract(wash.y-clockTime*.75);
        float flash=1.-smoothstep(.027,.158,abs(head-.793+edge*.043));
        float arrow=1.-smoothstep(.014,.033,abs(wash.y-.517+edge*.029));
        if(ink==85&&fract(wash.y*9.)>.696)discard;
        vec3 clay=mix(vec3(1.0,.113,.057),vec3(1.,.837,.475),flash*.87);
        clay=mix(clay,vec3(1.,.925,.729),arrow*.76);
        vec3 burn=mix(clay,vec3(.357,.019,.012),smoothstep(.688,.98,edge));
        finalColor=vec4(mix(burn,vec3(1.,.425,.216),.42*smoothstep(11.,39.,dist)),1.);
        return;
    }
    if(ink>=78&&ink<=83){
        finalColor=vec4(runnerSurface(n,ray,dist),1.);
        return;
    }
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
    // Enclose the surface being shaded. A sunlit street through a
    // doorway must stay bright when the viewer moves into the building.
    float cover=0.,weft=0.,bazaar=0.,trade=0.,shaft=0.;
    vec3 well=vec3(0.),elbow=vec3(0.);
    vec3 aisle=vec3(0.);
    vec3 mill=vec3(0.);
    vec3 interior=vec3(0.);
    if(dist<766.)for(int i=0;i<boundsCount;i+=5){
        vec4 mouth=chambers[i+3];
        if(dist>=157.&&mouth.w!= -6.)continue;
        vec3 d=p-chambers[i].xyz;
        vec3 right=chambers[i+4].xyz, up=vec3(chambers[i+4].w,chambers[i].w,chambers[i+1].w);
        d=vec3(dot(d,right),dot(d,up),dot(d,cross(right,up)));
        vec3 gaps=chambers[i+1].xyz-abs(d);
        if(mouth.w>0. && d.y>mouth.y-8.){
            float r=length(d.xz-mouth.xz);
            float rel=max(0.,1.-max(0.,r-mouth.w)/15.6);
            float top=chambers[i+1].y;
            gaps.y=min(gaps.y,top-d.y-(top-mouth.y)*rel*rel);
            if(r<mouth.w)gaps.y=min(gaps.y,(mouth.y-d.y)*.21);
        }
        float inside=smoothstep(-.16,6.24,min(gaps.x,gaps.z))*smoothstep(.036,1.02,gaps.y);
        float weight=inside*chambers[i+2].w*(1.-smoothstep(104.,157.,dist));
        if(mouth.w== -6.){
            float inner=smoothstep(-4.12,1.1,min(gaps.x,gaps.z))*smoothstep(-2.61,.72,gaps.y);
            weight=inner*chambers[i+2].w*(1.-smoothstep(548.,766.,dist));
            if(weight>shaft){
                shaft=weight;
                well=d;elbow=mouth.xyz;
            }
        }else if(mouth.w< -1.5 && weight>bazaar){
            bazaar=weight;
            trade=-mouth.w;
            aisle=d-mouth.xyz;
        }
        if(mouth.w== -1. && weight>weft){
            weft=weight;
            mill=d-mouth.xyz;
        }
        if(weight>cover){
            cover=weight;
            interior=chambers[i+2].rgb;
        }
    }
    float key=dot(sun,n)*(1.-.52*cover);
    float vis=lighting(n)*(1.-.96*cover);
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
    // The nursery uses a separate set of screen inks. Foliage has a
    // cool underside and a little backlight instead of metallic glints.
    if(ink>=32&&ink<=36){
        vec3 dye=ink==32?vec3(.021,.225,.172):ink==33?vec3(.051,.481,.272):
                 ink==34?vec3(.54,.817,.239):ink==35?vec3(1.,.249,.262):vec3(1.,.687,.148);
        float scattered=.15+.28*max(0.,-key)+.17*up;
        base=dye*(.41+.44*value+.57*lit+scattered)*tone+shade*.071;
        base+=vec3(.46,.53,.16)*pow(clamp(dot(ray,sun),0.,1.),6.)*vis*.51;
        base=mix(base,shade,.135*(1.-vis));
        // Variegated pairs of leaflets, narrow at the stem. Sample the
        // rest pose so the pattern travels with the wind deformation.
        vec2 branch=uv*vec2(4.38,5.62);
        branch.x+=.5*mod(floor(branch.y),2.);
        vec2 id=floor(branch);
        float dyeKey=hash(id+2.14);
        vec2 q=fract(branch)-.5;
        q.y+=q.x*(dyeKey-.5)*1.08;
        float blade=abs(q.x)*.52+pow(abs(q.y)*1.73,1.46);
        float leaf=(1.-smoothstep(.291,.371,blade))*(1.-smoothstep(.026,.15,pixel));
        vec3 lightLeaf=ink==35?vec3(1.,.51,.36):ink==36?vec3(1.,.96,.5):
                      ink==34?vec3(.96,.93,.297):ink==33?vec3(.52,.77,.161):vec3(.038,.49,.279);
        base=mix(base,lightLeaf*(.47+.52*value+.29*lit),leaf*step(.49,dyeKey)*(.38+.46*step(.01,q.y)));
        base*=1.-leaf*step(dyeKey,.33)*.36;

    }
    if(ink>=37&&ink<=52){
        vec3 tint=vec3(.46);
        float patina=hash(floor(uv*vec2(3.17,.58)));
        float grain=hash(floor(uv*vec2(24.,3.12))+.5);
        float detail=1.-smoothstep(.02,.32,pixel);
        float d=(.54+.26*face+.31*lit)*tone;
        if(ink==37){
            tint=vec3(.235,.115,.091);
            d*=.79+.22*patina+.27*grain;
        }
        if(ink==38){
            vec2 q=uv*vec2(.49,6.1);
            q.x+=hash(vec2(15.,floor(q.y)));
            tint=vec3(.81,.458,.218);
            float strip=hash(vec2(floor(q.y),.32));
            d*=.79+.18*strip+.09*hash(floor(q))+.08*grain;
            float joint=max(line(q.y,.028,aa.y*6.1),line(q.x,.004,aa.x*.49));
            d-=.17*joint*detail;
        }
        if(ink==39){
            tint=vec3(.947,.892,.718);
            float pores=hash(floor(uv*vec2(61.,46.)));
            d*=.948+.035*patina+.03*grain+.069*pores*detail;
            float cut=max(line(uv.x*.227,.001,aa.x*.227),line(uv.y*.512,.003,aa.y*.512));
            d-=.129*cut*detail;
        }
        if(ink==40)tint=vec3(.039,.562,.523);
        if(ink==41)tint=vec3(.059,.251,.69);
        if(ink==42){
            tint=vec3(.85,.598,.333);
            d*=.87+.145*patina+.064*grain;
        }
        if(ink==43){
            // Large patches follow the slope. Fine strokes stay in the
            // surface frame as the runner rolls through the bend.
            float freckles=hash(floor(uv*vec2(2.36,3.74)));
            float mottled=.54*sin(uv.y*.63+.72*sin(uv.x*.39))+.46*sin(uv.x*1.1-uv.y*.87);
            float heat=clamp(wash.x+.072*mottled+.093*(freckles-.5),0.,1.);
            float exposed=smoothstep(.24,.87,wash.y+.1*mottled+.061*(patina-.5));
            vec3 meadow=mix(vec3(.043,.223,.194),vec3(.32,.568,.278),heat);
            meadow=mix(meadow,vec3(.774,.681,.352),smoothstep(.64,.97,heat)*.68);
            vec3 stone=mix(vec3(.114,.211,.219),vec3(.454,.461,.394),.49*heat+.31*freckles+.16*grain);
            tint=mix(meadow,stone,exposed);
            vec2 q=uv*vec2(10.,6.4);
            q.x+=floor(q.y)*.378;
            float k=hash(floor(q));
            q=fract(q)-.5;
            float scratch=(1.-smoothstep(.01,.142+pixel,abs(q.x+q.y*(k-.5))))*
                          (1.-smoothstep(.14,.4,abs(q.y)))*detail;
            d*=.946+.079*freckles+.066*grain*detail;
            d+=scratch*(step(.54,k)-.48)*.43*(1.-exposed);
        }
        if(ink==46){
            tint=vec3(.043,.265,.353)+vec3(.19,.36,.325)*rim;
            d=.35+.41*value+.67*rim+.97*glint;
        }
        if(ink==47)tint=vec3(.99,.694,.095);
        if(ink==48){
            vec2 q=uv*vec2(5.5,5.5);
            float joint=max(line(q.x,.023,aa.x*5.5),line(q.y,.023,aa.y*5.5));
            tint=mix(vec3(.036,.348,.384),vec3(.023,.741,.63),hash(floor(q))*.7);
            tint=mix(tint,vec3(.814,.94,.827),joint*detail*.52);
        }
        if(ink==49)tint=vec3(.892,.169,.174);
        if(ink==50)tint=vec3(.079,.101,.169);
        if(ink==51)tint=vec3(.542,.839,.807);
        if(ink==52){
            vec2 row=uv*vec2(.86,1.42);
            row.x+=.44*mod(floor(row.y),2.);
            tint=mix(vec3(.168,.218,.254),vec3(.44,.48,.508),.31*grain+.05*patina+.55*hash(floor(row)));
            float seam=max(line(row.x,.007,aa.x*.86),line(row.y,.012,aa.y*1.42));
            d-=.142*seam*detail;
        }
        if(ink>=46&&ink<=49)d+=glint*vis*.56;
        base=tint*d+shade*(.074+.063*(1.-lit))+haze*rim*.079;
        if(ink==44||ink==45){
            bool fall=ink==45||plate.y<.39;
            vec2 q=uv*(fall?vec2(2.1,.438):vec2(.683,1.09));
            q.y+=clockTime*(fall?3.86:.81);
            q+=.12*vec2(sin(q.y*2.3+clockTime),sin(q.x*3.71-clockTime));
            float a1=sin(4.43*q.y+sin(2.*q.x))+sin(7.3*q.x+q.y*.6+clockTime*.34);
            float edge=1.-smoothstep(.026,.079+pixel*1.61,abs(a1));
            float streak=step(.824,hash(floor(q*vec2(5.,1.))))*line(q.x*5.,.18,aa.x*6.);
            vec3 deep=vec3(.012,.179,.246),sky=vec3(.14,.833,.731);
            float reflection=clamp(.065+.273*value+.079*a1+.31*rim+.38*wash.x,0.,1.);
            float foam=smoothstep(.28,.894,wash.y+.232*a1)*.86;
            base=mix(deep,sky,reflection)*(.76+tone*.24);
            base=mix(base,mix(haze,vec3(.832,.991,.872),.83),foam);
            base+=vec3(.288,.427,.348)*detail*(fall?.32+streak:edge*.463+.38*step(1.71,a1));
            base+=warm*(.086+.49*glint*vis)*max(.4,rim);
        }
    }
    if(ink==88){
        // A fired gauge panel. Its scale and painted current share the
        // exact depth of the masonry, including at grazing angles.
        vec2 dial=(wash-vec2(.5))*vec2(9.36,-3.14);
        vec2 fw=max(fwidth(dial)*.72,vec2(.001));
        vec2 q=vec2(abs(dial.x),dial.y);
        float enamel=.025*hash(floor(uv*23.))+.028*sin(uv.x*3.+uv.y*6.2);
        vec3 paint=vec3(.034,.378,.405)+enamel*.49;
        vec3 cane=vec3(.046,.119,.171);
        vec3 gold=vec3(.992,.687,.187);
        vec3 white=vec3(.931,.892,.726);
        float crest=.128*sin(dial.x*2.64);
        float rise=dial.y-crest;
        float dy=.061+.49*abs(fwidth(rise));
        float field=1.-smoothstep(3.334,3.342+fw.x,q.x);
        paint=mix(paint,gold,field*(1.-smoothstep(.061,dy+.007,abs(rise-.389))));
        paint=mix(paint,white,field*(1.-smoothstep(.061,dy+.007,abs(rise))));
        paint=mix(paint,vec3(.015,.594,.63),field*(1.-smoothstep(.061,dy+.007,abs(rise+.389))));
        paint=mix(paint,cane,block(q-vec2(3.99,0.),vec2(.427,1.55),fw));
        float j=clamp(floor(q.y/.325+.5),-4.,4.);
        float dv=q.y-j*.325;
        bool big=mod(j,2.)==0.;
        float graduation=block(vec2(q.x-3.799,dv),vec2(big?.16:.072,.019),fw);
        paint=mix(paint,j==2.?gold:white,graduation);
        if(big&&q.x>3.95){
            // Seven-segment stencils for the even graduations, 2 to 6.
            int level=int(.5*j)+4;
            vec2 r=vec2(dial.x-sign(dial.x)*4.173,dv);
            float stroke=block(r,vec2(.058,.011),fw);
            if(level!=4)stroke=max(stroke,block(vec2(r.x,abs(r.y)-.096),vec2(.053,.009),fw));
            bool right=r.y>0.?level<5:level!=2;
            bool left=r.y>0.?level>=4:level==2||level==6;
            vec2 bar=vec2(.009,.042);
            if(right)stroke=max(stroke,block(vec2(r.x-.051,abs(r.y)-.049),bar,fw));
            if(left)stroke=max(stroke,block(vec2(r.x+.051,abs(r.y)-.049),bar,fw));
            paint=mix(paint,white,stroke*(1.-smoothstep(.025,.103,fw.x)));
        }
        float trim=block(vec2(q.x,abs(q.y)-1.516),vec2(4.65,.017),fw);
        paint=mix(paint,vec3(.362,.688,.627),trim);
        base=paint*(.552+.563*value+.36*lit)+warm*vis*glint*.29;
    }
    if(ink==86){
        // Use full turns along the reach so a change of address cannot
        // split a ripple, even around the curved parts of a weir.
        float v=vermilion*6.2831853;
        float t=clockTime;
        float x=local.x+.43*sin(5.*v+.372*local.x-.764*t);
        float shoal=wash.y;
        float shelf=wash.x-.42*shoal;
        float major=sin(7.*v+1.276*t+x*.75)+.46*cos(x*2.21-3.*v-.428*t);
        float trace=cos(21.*v+2.148*t+2.04*major-.69*x)
                   +.46*sin(47.*v+1.307*t-x*.93+major);
        float detail=1.-smoothstep(.056,.281,pixel);
        float reflection=clamp(.153+.316*value+.174*rim+.47*shelf+.097*major+.09*trace,0.,1.);
        vec3 deep=vec3(.018,.184,.216),light=vec3(.116,.564,.517);
        vec3 silt=mix(vec3(.132,.27,.197),vec3(.337,.591,.443),value);
        base=mix(mix(deep,light,reflection),silt,shoal*.65);
        base=mix(base,mix(haze,interior,cover),(.082+.27*rim)*(.67+.236*major));
        float ripple=smoothstep(1.06,1.36,trace)*smoothstep(-.37,1.25,major);
        float foam=smoothstep(.51,.902,shoal+.12*major+.102*trace);
        float dash=.39*ripple+.53*foam*smoothstep(-.17,.93,trace);
        base=mix(base,vec3(.693,.914,.772),dash*detail);
        base+=warm*vis*(.035+.146*glint)*(.59+.307*trace);
        base*=.753+.35*value;
    }
    if((ink==44||ink==86)&&dist<22.&&ringCount>0){
        float crest=0.,trough=0.;
        for(int i=0;i<ringCount;i++){
            vec4 mark=rings[2*i],foot=rings[2*i+1];
            vec3 delta=p-mark.xyz;
            float age=mark.w;
            float peak=.085+age*(1.73-.688*age)*(.532+.51*foot.w);
            if(dot(delta,delta)>pow(peak+.292,2.))continue;
            float stretch=dot(delta,foot.xyz);
            float along=dot(delta,cross(foot.xyz,n));
            vec3 localStep=delta-foot.xyz*stretch*.113;
            float d=length(localStep)+.016*sin(32.*along+19.*stretch)+.009*sin(25.*stretch);
            float thick=.026+min(.042,pixel*.641);
            float fade=(1.-smoothstep(.231,.913,age))*min(1.,foot.w);
            float ridge=1.-smoothstep(.008,thick,abs(d-peak));
            float wake=(1.-smoothstep(.018,thick+.016,abs(d-.63*peak)))*smoothstep(.08,.26,age);
            float shade=1.-smoothstep(.014,thick*2.3,abs(d-peak+.059));
            float broken=smoothstep(-.813,.406,sin(16.*stretch+11.*along)+.427*sin(39.*along));
            crest=max(crest,fade*(ridge+.417*wake)*(.346+.553*broken));
            trough=max(trough,fade*shade);
        }
        base=mix(base*(1.-.29*trough),vec3(.814,.989,.915),crest);
    }
    if(ink==55||ink==56){
        // Follow the same buried layers through both sides of the cut.
        // The two local X coordinates at the rail differ by exactly 80 m.
        float x=local.x*.07853981634;
        float z=local.z;
        float y=local.y;
        float drift=sin(2.*x+z*.176)+.35*sin(z*.516-3.*x);
        float fold=sin(x+.093*z+.034*y+drift*.363);
        float bed=y*.193+z*.089+fold*.83+.17*drift+.091*sin(z*.271+5.*x+.396*y);
        float wave=bed+.019*sin(7.*x-.426*z+.822*y);
        float w=max(.0004,fwidth(wave));
        float veins=line(wave,.029,w*.64)*(1.-smoothstep(.076,.4,w));
        float fine=line(wave*5.+.37,.047,w*2.8)*(1.-smoothstep(.018,.09,w));
        float blue=smoothstep(-.82,.76,sin(bed*3.14159)+.41*drift);
        float sand=smoothstep(.017,.893,cos(x*3.+z*.12+y*.049));
        vec3 rock=mix(vec3(.097,.117,.233),vec3(.202,.444,.521),blue);
        rock=mix(rock,vec3(.485,.181,.302),sand*.49);
        vec3 quartz=mix(vec3(.496,.926,.927),vec3(.988,.693,.561),sand);
        if(ink==56){
            float pool=.56+.21*drift+.27*fold;
            rock=mix(vec3(.194,.403,.286),vec3(.862,.714,.604),smoothstep(.21,.81,pool));
            rock=mix(rock,vec3(.614,.776,.717),.31*blue);
            quartz=vec3(.962,.914,.728);
        }
        vec3 deposit=mix(rock,quartz,.84*veins+.108*fine);
        float fleck=hash(floor(uv*vec2(31.,41.)));
        deposit+=(fleck-.5)*.078*(1.-smoothstep(.005,.075,pixel));
        base=deposit*(.55+.39*value+.26*lit)*tone+rim*quartz*(.046+.124*veins);
    }
    if(ink==54){
        // Thirty-two front pages circulate around the two drums. The
        // printed web is a continuous mesh around both ends of the roll.
        vec2 q=vec2(wash.x*4.,(wash.y-pressPhase)*8.);
        vec2 edge=min(fwidth(q),vec2(.12));
        vec2 face=fract(q)-.5;
        vec2 id=mod(floor(q),vec2(4.,8.));
        float edition=hash(id);
        vec3 dye=edition<.35?vec3(.827,.109,.119):edition<.69?vec3(.078,.221,.55):vec3(.017,.43,.346);
        vec3 paper=vec3(.911,.826,.594);
        vec3 carbon=vec3(.04,.066,.126);
        float mask=block(face,vec2(.466,.477),edge);
        vec3 print=mix(vec3(.54,.466,.331),paper,mask);
        float topic=block(face-vec2(0.,.376),vec2(.418,.061),edge);
        float mark=block(face-vec2(.079,.376),vec2(.292,.028),edge);
        print=mix(print,carbon,topic);
        print=mix(print,paper,mark);
        float image=block(face-vec2(0.,.116),vec2(.417,.171),edge);
        float disc=1.-smoothstep(.148,.164+edge.y,length((face-vec2(.164,.176))*vec2(.68,1.)));
        float hill=1.-smoothstep(.124,.127+edge.y,face.y+.134*sin(face.x*7.86+edition*3.61));
        vec3 crest=mix(dye,paper,disc*.91);
        print=mix(print,mix(crest,carbon,hill*.81),image);
        vec2 col=vec2((face.x+.43)*3.5,face.y*42.);
        float measure=hash(floor(col)+id);
        float narrow=1.-smoothstep(.646,.66+edge.x*3.5,fract(col.x)-measure*.219);
        float copy=line(col.y,.185,edge.y*42.)*narrow;
        copy=mix(copy,.382,smoothstep(.005,.021,edge.y));
        print=mix(print,carbon,copy*block(face-vec2(0.,-.263),vec2(.414,.177),edge));
        base=print*(.42+.54*value+.24*lit)*tone;
    }
    if(ink==53){
        // Water accelerates away from the copper lips. Use the local
        // height so a running strand never swims when the origin shifts.
        vec2 surface=local.xz;
        float column=dot(surface,vec2(.886,.619))+sin(dot(surface,vec2(-1.7,1.3)))*.32;
        float strands=column*12.8;
        float striation=mix(hash(vec2(floor(strands),.78)),hash(vec2(floor(strands)+1.,.78)),smoothstep(.18,.92,fract(strands)));
        striation=mix(striation,.53,smoothstep(.016,.14,pixel));
        float fall=local.y*.49+clockTime*(2.33+striation*.742);
        float flicker=(1.-smoothstep(.19,.62,pixel))*sin(column*12.01+sin(fall*1.771)*.774)+sin(fall+column*2.13);
        float foam=smoothstep(1.1,1.89,flicker)+.43*striation;
        float nearWater=1.-smoothstep(.38,1.84,dist);
        float shape=.18+.51*striation+.19*flicker;
        vec3 aqueous=mix(vec3(.031,.386,.502),vec3(.33,.832,.866),clamp(shape,.04,.94));
        base=mix(aqueous,vec3(.782,1.,.97),clamp(.25*rim+.47*foam,.02,.85))*tone;
        base*=1.-.12*nearWater;
    }
    if(ink==57||ink==58){
        // Riveted plates and the dark, oily recesses of the ribs. The
        // plates are large so the grain stays subordinate to the building.
        vec2 grid=uv*vec2(.214,.296);
        vec2 grain=aa*vec2(.214,.296);
        vec2 seams=abs(fract(grid)-.5);
        float joint=max(line(grid.x,.009,grain.x),line(grid.y,.011,grain.y));
        float rimLight=max(line(grid.x+.017,.004,grain.x),line(grid.y-.02,.004,grain.y));
        float rivet=1.-smoothstep(.009,.012+length(grain),length(seams-vec2(.451,.441)));
        float age=hash(floor(grid));
        float drip=hash(floor(uv*vec2(3.27,.129)));
        float detail=1.-smoothstep(.054,.31,pixel);
        float speck=hash(floor(uv*vec2(17.7,3.93)))-.5;
        float stain=smoothstep(.57,.91,.76*drip+.24*hash(floor(uv*vec2(12.51,.16))));
        vec3 pigment=ink==57?mix(vec3(.064,.144,.19),vec3(.188,.382,.379),age):
                                  mix(vec3(.49,.18,.077),vec3(.86,.516,.229),age);
        pigment=mix(pigment,vec3(.089,.301,.278),stain*(ink==57?.31:.467));
        pigment*=.88+.11*drip+(.152*speck-.38*joint+.18*rimLight+.32*rivet)*detail;
        base=pigment*(.47+.55*value+.41*lit)*tone+(.1*glint+.047*rim)*warm;
    }
    if(ink>=59&&ink<=62){
        // The print follows the cut of the cloth. Across the folds the
        // dye wraps around the creases, pinned to its rest position.
        vec2 warp=wash*vec2(6.,11.);
        vec2 blur=max(fwidth(warp),vec2(.0001));
        float ribbon=abs(wash.x-.5);
        vec2 d=abs(fract(warp*.5)-.5);
        float rhombus=d.x+d.y;
        float feather=.013+.52*max(blur.x,blur.y);
        float lozenge=1.-smoothstep(.052,.063+feather,abs(rhombus-.387));
        float edge=1.-smoothstep(.012,.018+blur.x*.16,abs(ribbon-.426));
        float dotRow=1.-smoothstep(.078,.11+feather,length(d));
        float motif=max(edge,max(lozenge,dotRow)*(1.-smoothstep(.366,.407,ribbon)));
        motif*=1.-smoothstep(.102,.661,feather);
        float stitch=(sin(warp.x*31.)*sin(warp.y*29.))*(1.-smoothstep(.038,.152,max(blur.x,blur.y)));
        vec3 dye=ink==59?vec3(.827,.079,.106):ink==60?vec3(.028,.493,.496):
                 ink==61?vec3(.972,.471,.087):vec3(.342,.231,.62);
        vec3 gold=ink==61?vec3(1.,.929,.661):vec3(.997,.7,.263);
        dye=mix(dye,gold,motif*.76);
        float fold=.79+.09*cos(29.*wash.x+1.4*wash.y)+.092*stitch;
        base=dye*fold*(.63+.536*value+.337*lit+.162*rim)*tone;
    }
    if(ink==63){
        // Daylight through rolled glass. Both sides are referenced to the
        // same ridge, so the muntins follow the turn in the vault.
        bool gable=abs(surfaceNormal.z)>.99;
        vec2 pane=gable?local.xy*vec2(.379,.414):
            vec2(local.z*(8./12.495),(.793*abs(local.x)+local.y)*.523);
        vec2 id=floor(pane);
        vec2 edge=abs(fract(pane)-.5);
        vec2 grad=max(.0001*vec2(1.),fwidth(pane));
        float bar=max(line(pane.x,.024,grad.x*.42),line(pane.y,.018,grad.y*.42));
        float wear=hash(id);
        float blur=max(grad.x,grad.y);
        float roundel=1.-smoothstep(.012,.026+blur*.48,abs(length(edge)-.305));
        float lead=1.-smoothstep(.012,.017+blur*.48,abs(edge.x+edge.y-.49));
        vec3 blue=mix(vec3(.136,.486,.553),vec3(.514,.865,.753),wear);
        vec3 amber=mix(vec3(.961,.431,.15),vec3(1.,.919,.597),wear);
        float cut=abs(fract(pane.x*.125)-.5);
        float medallion=1.-smoothstep(.154,.189+blur*.03,cut);
        float inner=1.-smoothstep(.21,.264+blur*.42,length(edge));
        vec3 glass=mix(blue,amber,clamp(.14+medallion*.74+inner*.41,.0,1.));
        glass=mix(glass,vec3(.995,.894,.613),roundel*(1.-medallion)*.94);
        float filigree=max(bar,max(.76*lead,.72*roundel*medallion));
        base=mix(glass*(.88+.24*sin(local.z*.279+local.y*1.63)+.144*rim),
                 vec3(.064,.095,.127),filigree*(1.-smoothstep(.11,.44,blur)));
        emitting=.87;
    }
    if(ink==64){
        vec2 q=vec2(uv.x-uv.y,uv.x+uv.y)*.649;
        vec2 id=floor(q),edge=abs(fract(q)-.5);
        vec2 blur=max(vec2(.0001),fwidth(q));
        float grain=hash(floor(uv*vec2(46.,54.)));
        float fleck=hash(id);
        float joint=max(line(q.x,.009,blur.x*.4),line(q.y,.009,blur.y*.4));
        float trim=smoothstep(.649,.669+length(blur)*.33,edge.x+edge.y);
        float cream=step(.5,mod(id.x+id.y,2.));
        vec3 marble=mix(vec3(.721,.458,.25),vec3(.906,.794,.565),.38+cream*.32+fleck*.28);
        marble=mix(marble,vec3(.196,.369,.334),trim*.842);
        float fade=1.-smoothstep(.069,.447,pixel);
        marble=mix(vec3(.714,.609,.451),marble*(.958+.132*grain-.31*joint),fade);
        base=marble*(.342+.537*value+.361*lit)*tone+warm*vis*(.051*rim+.18*glint);
    }
    if(ink==89){
        // Old red brick in running bond. Fade mortar before it falls below
        // a pixel so distant stacks keep their colour in motion.
        vec2 module=vec2(3.37,8.88);
        vec2 course=uv*module;
        float offset=mod(floor(course.y),2.)*.5;
        course.x+=offset;
        vec2 id=floor(course),edge=fract(course);
        vec2 blur=aa*module;
        float salt=hash(id+vec2(17.7,2.93));
        float load=hash(vec2(25.7,floor(id.y*.167)));
        float grit=hash(floor(uv*vec2(62.,84.)));
        float age=hash(floor(uv*vec2(.275,.543)));
        float fade=1.-smoothstep(.21,1.068,max(blur.x,blur.y));
        float dust=1.-smoothstep(.003,.014,pixel);
        float joint=max(line(course.x,.019,blur.x*.44),line(course.y,.043,blur.y*.44));
        vec3 clinker=mix(vec3(.272,.106,.083),vec3(.656,.289,.141),salt);
        clinker=mix(clinker,vec3(.344,.215,.187),.419*smoothstep(.763,.934,salt));
        clinker*=.899+.145*load+.112*age+dust*(grit-.5)*.167;
        clinker+=vec3(.067,.041,.028)*smoothstep(.762,.983,edge.y);
        vec3 mortar=mix(vec3(.567,.448,.367),vec3(.731,.605,.508),load);
        vec3 brick=mix(vec3(.463,.222,.144)*(.93+.092*age),mix(clinker,mortar,joint*.817),fade);
        base=brick*tone*(.503+.564*value+.478*lit)+warm*(.041*rim+.113*vis*glint);
    }
    if(ink>=65&&ink<=67){
        bool brick=ink==65;
        vec2 grid=uv*(brick?vec2(1.63,3.77):ink==66?vec2(.279,.482):vec2(.721,.289));
        grid.x+=brick?.5*mod(floor(grid.y),2.):0.;
        vec2 id=floor(grid);
        vec2 grad=aa*(brick?vec2(1.63,3.77):vec2(.579,.482));
        float mortar=max(line(grid.x,.012,grad.x*.44),line(grid.y,.026,grad.y*.44));
        float flake=hash(floor(uv*vec2(12.,25.)));
        float stain=hash(floor(uv*vec2(4.54,.196)));
        float fade=1.-smoothstep(.029,brick?.103:.309,pixel);
        float part=hash(id);
        vec3 paint=brick?mix(vec3(.417,.156,.088),vec3(.683,.317,.176),part):
                   ink==66?mix(vec3(.76,.631,.432),vec3(.984,.903,.641),part):
                           mix(vec3(.044,.129,.192),vec3(.137,.33,.382),part);
        paint*=.88+.149*stain+(.103*flake+(brick?.29:-.28)*mortar)*fade;
        base=paint*tone*(.411+.613*value+.432*lit)+warm*(.059*rim+(ink==67?.45:.13)*vis*glint);
    }
    if(ink==68){
        // Split slate. Each row has a different bond, with small flecks of
        // quartz in the grain and a moving reflection from the race.
        vec2 q=uv*vec2(1.223,.758);
        float bed=hash(vec2(floor(q.y),8.13));
        q.x=q.x*(.736+bed*.509)+2.344*bed;
        vec2 tile=floor(q);
        float mineral=hash(tile);
        float edge=max(line(q.x,.009,aa.x*.79),line(q.y,.007,aa.y*.58));
        float run=uv.y*5.4+1.535*uv.x+mineral*7.;
        float grain=sin(run+1.18*sin(run*.736+uv.x*.74));
        float veil=1.-smoothstep(.031,.231,pixel);
        float ore=hash(floor(uv*vec2(15.6,43.)));
        vec3 pigment=mix(vec3(.122,.233,.297),vec3(.429,.578,.542),mineral);
        pigment=mix(pigment,vec3(.529,.542,.473),.282*bed);
        pigment=mix(vec3(.296,.423,.471),pigment*(.85+.071*grain+.18*ore-.348*edge),veil);
        float glimmer=sin(uv.y*.847+clockTime*.713+sin(uv.x*2.11+clockTime));
        glimmer=pow(max(0.,glimmer),8.);
        base=pigment*tone*(.492+.514*value+.484*lit)+warm*vis*(.124*rim+.487*glint);
        base+=vec3(.058,.159,.171)*glimmer*clamp(rim*1.8,.194,1.)*veil;
    }
    if(ink==69){
        vec2 q=uv*vec2(1.957,.526);
        q.y+=hash(vec2(floor(q.x),.712))*.831;
        vec2 id=floor(q);
        float shade=hash(id);
        float edge=max(line(q.x,.013,aa.x*1.41),line(q.y,.006,aa.y*.48));
        float fade=1.-smoothstep(.04,.296,pixel);
        float fibre=uv.x*64.81+sin(uv.y*6.8+shade*7.)*2.157;
        float grain=sin(fibre)+.612*sin(fibre*.762+uv.y*4.18);
        vec3 oak=mix(vec3(.443,.183,.106),vec3(.861,.562,.243),shade);
        vec3 plank=mix(vec3(.612,.347,.164),oak*(.947+.071*grain-.416*edge),fade);
        base=plank*tone*(.453+.619*value+.525*lit)+warm*(.07*rim+.181*vis*glint);
    }
    if(ink==75||ink==77){
        // Look through the mullions at an interior cell. Taking the
        // first side hit gives the jambs, floor and ceiling real parallax
        // as the eye goes past, including in the inverted district.
        vec3 N=normalize(surfaceNormal);
        vec3 H=abs(N.y)>.9?vec3(1.,0.,0.):normalize(cross(vec3(0.,1.,0.),N));
        vec3 V=cross(N,H);
        bool sash=ink==77;
        vec2 dim=sash?vec2(4.014,4.61):vec2(3.753,4.265);
        vec2 room=vec2(dot(local,H),dot(local,V)-.014)/dim;
        if(sash)room=vec2(wash.x,1.-wash.y);
        vec2 blur=max(fwidth(room),vec2(.00001));
        vec2 q=fract(room)-.5;
        vec2 address=sash?vec2(floor(tone*180.+.5),62.531):floor(room);
        float salt=hash(address+.37);
        float glow=hash(address+3.981);
        vec3 path=ray*mat3(axis[0],axis[1],axis[2]);
        vec3 dir=vec3(dot(path,H),dot(path,V),max(.035,-dot(path,N)));
        vec2 range=(vec2(.5)-sign(dir.xy)*q)*dim/max(abs(dir.xy),vec2(.001));
        float end=4.628/dir.z;
        float dist=min(end,min(range.x,range.y));
        vec2 wall=q+dir.xy*dist/dim;
        float depth=dir.z*dist/4.628;
        bool side=range.x<min(end,range.y),floorHit=range.y<min(end,range.x);
        float face=side?.488:floorHit?(dir.y<0.?.21:.634):1.;
        float cone=smoothstep(-.535,.203,wall.y);
        float middle=smoothstep(.223,.991,depth);
        vec3 fire=mix(vec3(.95,.315,.081),vec3(1.,.833,.445),salt);
        if(glow>.786)fire=mix(vec3(.238,.58,.607),vec3(.752,1.,.887),salt);
        float level=glow<.32?.074:1.;
        vec3 litRoom=fire*(.38+.572*cone+.238*middle)*face;
        // Staggered shades, a work lamp, shelves, and the dark silhouettes
        // of objects on the sill break up the lit faces of adjacent flats.
        float edgeStroke=1.-smoothstep(.012,.021+blur.x,abs(wall.y-.111));
        float shelf=step(wall.x,.049)*step(.512,depth)*edgeStroke;
        float column=1.-smoothstep(.013,.027+blur.x,abs(wall.x-.258));
        float pool=1.-smoothstep(.069,.172+blur.x,length((wall-vec2(.154,.239))*vec2(1.,1.417)));
        litRoom*=1.-.58*shelf-.16*column;
        litRoom+=vec3(.97,.831,.538)*pool*step(.691,depth)*step(.31,salt);
        float shadePanel=smoothstep(.207+salt*.206,.218+salt*.206+blur.x,abs(q.x));
        float blind=smoothstep(.559-glow*.521,.586-glow*.521+blur.y,q.y);
        litRoom=mix(litRoom,fire*(.235+.137*cos(q.x*118.)),max(blind,shadePanel)*.69);
        vec2 edge=abs(q);
        float detail=1.-smoothstep(.031,.351,max(blur.x,blur.y));
        float frame=max(line(room.x*3.,.026,blur.x*1.37),line(room.y*2.,.018,blur.y));
        frame=max(frame,max(smoothstep(.441,.454+blur.x,edge.x),smoothstep(.315,.336+blur.y,edge.y)));
        if(sash){
            // Double hung panes have their own timber frame and sill.
            // Silhouettes sit at three depths behind the glass. A passing
            // eye can see between the drying clothes and the table.
            frame=max(smoothstep(.481,.493+blur.x,edge.x),smoothstep(.481,.493+blur.y,edge.y));
            vec2 shift=dir.xy/(dim*dir.z);
            vec2 laundry=q+shift*1.02;
            float index=floor((laundry.x+.47)*5.);
            vec2 cord=vec2(fract((laundry.x+.47)*5.)-.5,laundry.y);
            float choice=hash(address+index*7.);
            float lengthY=.05+.086*choice;
            float panel=block(cord-vec2(0.,.19-lengthY),vec2(.33,lengthY),blur*vec2(6.,1.));
            float tie=block(laundry-vec2(0.,.193),vec2(.5,.006),blur);
            float hung=max(tie,panel)*step(1.02,dist*dir.z)*step(.47,salt);
            vec2 furniture=q+shift*2.19;
            float table=block(furniture-vec2(.18,-.224),vec2(.321,.016),blur);
            table=max(table,block(vec2(abs(furniture.x-.18)-.248,furniture.y+.35),vec2(.025,.139),blur));
            float jar=block(furniture-vec2(.337,-.151),vec2(.047,.056),blur);
            litRoom*=1.-.793*max(table,jar)*step(2.19,dist*dir.z)*detail;
            litRoom=mix(litRoom,vec3(.147,.192,.24)*(.67+choice),hung*detail);
            litRoom*=.72;
            level=mix(.19,.911,smoothstep(.186,.68,glow));
        }
        vec3 oil=vec3(.025,.067,.089);
        base=mix(fire*level*.342+oil,litRoom*level+oil,detail);
        base=mix(base,oil,frame*detail);
        base+=vec3(.033,.15,.204)*(.184+.891*rim);
        emitting=(1.-detail*frame)*level;
    }
    if(ink==74){
        // Frosted borosilicate over the radiant heat vessels. Long
        // channels of moving vapour are behind the fixed glass ribs.
        vec2 q=vec2(uv.x*.867,local.z*1.766);
        vec2 dd=max(vec2(.0001),fwidth(q));
        float flow=sin(local.z*.42+clockTime*.28+1.42*sin(q.x*.469+clockTime*.16));
        float slit=1.-smoothstep(.022,.104+dd.y,abs(fract(q.y)-.5));
        float seam=max(line(q.x,.059,dd.x*.47),line(q.y*.109,.023,dd.y*.054));
        float veil=1.-smoothstep(.06,.718,length(dd));
        float cloud=sin(uv.x*.481+flow*.973+local.y*.197);
        float heat=smoothstep(-1.4,1.97,cloud+flow+.453*sin(local.y*.41));
        vec3 gas=mix(vec3(.968,.204,.036),vec3(1.,.963,.439),heat);
        gas+=vec3(.065,.311,.26)*slit*veil;
        base=gas*(.88+.32*rim-.41*seam*veil)+.068;
        emitting=1.;
    }
    if(ink==76){
        // The tracing frame is lit from behind. At arm's length, alternate
        // the light on the threads. Fade to the dye before the weave aliases.
        vec2 loom=wash*vec2(1720.,642.);
        vec2 blur=fwidth(loom);
        vec3 dye=texture(silk,wash).rgb;
        vec2 threads=sin(6.2831853*loom)*(1.-smoothstep(.18,.48,blur));
        float weave=.035*threads.x+.042*threads.y+.013*threads.x*threads.y;
        float selvedge=smoothstep(.84,1.,abs(wash.y*2.-1.));
        float bar=.5+.5*sin(37.6991*wash.x);
        float beam=.5+.5*cos(5.26*wash.y+3.51*wash.x-.7);
        base=dye*(.963+.044*bar+.052*beam-.174*selvedge+weave);
        base+=vec3(.022,.047,.072)*(.289+rim);
        if(tone<.9){
            base*=.626+.269*lit+.116*rim;
            emitting=.362;
        }else emitting=.927;
    }
    if(cover>0. && ink!=9 && ink!=10 && ink!=13){
        float indirect=.53+.21*up+.14*rim;
        vec3 pigment=base*(vec3(.7,.772,.85)+interior*.72);
        vec3 wallLight=interior*indirect*(.148+.26*a);
        base=mix(base,pigment+wallLight,cover*(1.-.72*emitting));
    }
    if(weft>0.){
        // Slots between the high trusses cast long diagonal bands over
        // the looms. They continue across both blocks in one local frame.
        float height=mill.y;
        float nearLine=mill.z-.271*height+.167*mill.x;
        float highLine=mill.x+.263*height+.056*mill.z;
        float pool=1.-smoothstep(.03,.266,abs(fract(nearLine*.0614+.43)-.5));
        float stripe=1.-smoothstep(.084,.368,abs(fract(highLine*.0473+.63)-.5));
        float suspended=smoothstep(-32.,46.,height);
        float dry=smoothstep(38.,84.,mill.z);
        float centre=1.-smoothstep(5.,27.7,abs(mill.x+1.74));
        float depth=smoothstep(18.,107.,-height);
        float side=clamp(.193+.571*ny+.178*abs(n.z)+.14*rim,.06,1.);
        float shine=(.21+.79*pool)*(.46+.54*stripe)*(.55+.45*suspended);
        vec3 door=vec3(1.,.73,.446)*(1.-smoothstep(-32.,5.,mill.z))*centre;
        vec3 shaft=mix(vec3(.984,.622,.287),vec3(.473,.983,.911),dry);
        vec3 penumbra=mix(vec3(.393,.455,.588),vec3(.309,.519,.578),dry);
        vec3 moody=base*(penumbra+shaft*shine*(.334+.718*side)+door*.57+.154*centre+.047*rim);
        moody+=shaft*shine*(.014+.154*side)+.077*door;
        moody=mix(moody,moody*vec3(.28,.528,.648)+vec3(.024,.046,.085),depth);
        float tube=float(ink==9||ink==10||ink==13);
        float source=max(tube,clamp(emitting,0.,1.));
        base=mix(base,moody,weft*(1.-source));
    }
    if(bazaar>0.){
        float damp=1.-step(.5,abs(trade-3.));
        vec3 honey=mix(vec3(1.,.684,.372),vec3(.382,.923,1.),damp);
        vec3 night=mix(vec3(.241,.439,.538),vec3(.194,.419,.666),damp);
        vec2 rays=vec2(aisle.z-.372*aisle.y+.091*aisle.x,aisle.x+.521*aisle.y);
        float rib=smoothstep(.032,.09,abs(fract(rays.x/12.495+.5)-.5));
        float spill=1.-smoothstep(.11,.36,abs(fract(rays.y*.0691+sin(.024*rays.x))-.5));
        float noon=smoothstep(6.,26.,aisle.y);
        float side=smoothstep(16.,29.,abs(aisle.x));
        float skylight=(.266+.731*rib)*(.331+.54*spill)*(.691+.309*noon);
        float scatter=.238+.562*up+.224*abs(n.z)+.154*rim;
        float pools=1.-smoothstep(.08,.417,abs(fract(aisle.z/12.495+.5)-.5));
        float shop=side*(.365+.683*pools)*(.841+.159*sin(aisle.y*.343));
        vec3 reflected=mix(vec3(.372,.436,.577),vec3(.694,.477,.379),side);
        vec3 drift=base*(reflected+skylight*(night+.413)*(.46+.694*scatter)+shop*honey*.824);
        drift+=honey*(.026+.085*skylight+.141*shop)*scatter;
        float source=max(float(ink==9||ink==10||ink==13),clamp(emitting,0.,1.));
        base=mix(base,drift,bazaar*(1.-source));
    }
    if(shaft>0.){
        if(ink==68){
            // Develop the stone along the curved street. Wear follows the
            // actual lateral offset and stance of the vehicle, through all
            // four bends and reversal of the apparent vertical.
            vec2 v=abs(well.xy)-elbow.yz;
            float radius=elbow.x;
            float polar=atan(max(0.,v.x),max(.0001,v.y));
            float across=abs(well.z+18.486);
            float s=min(0.,v.x)-min(0.,v.y)+radius*polar;
            float verge=abs(across-6.232);
            float joint=abs(across-8.114);
            float smoothness=1.-smoothstep(71.,218.,dist);
            float antialias=min(.27,.011+pixel);
            float seal=1.-smoothstep(.315,.315+antialias,joint);
            float brass=1.-smoothstep(.046,.046+antialias,abs(joint-.256));
            float along=s+.034*sin(6.*well.z+sin(.53*s));
            float slat=line(along*2.67,.106,.017+antialias*1.94);
            float access=(1.-smoothstep(.481,.481+antialias,abs(across-1.153)));
            float inset=(1.-smoothstep(.046,.046+antialias,abs(across-2.991)));
            float grit=hash(floor(vec2(along*.71,well.z*7.89)));
            float scrape=abs(sin(s*.43+well.z*19.+sin(s*1.18)));
            float stripe=sin(s*.528+well.z*2.2);
            float foot=1.-smoothstep(.449,1.166+.223*stripe,verge);
            float dust=mix(.861,1.05,scrape)*mix(.834,1.238,grit);
            float worn=(.22+.25*stripe*stripe)*smoothness;
            vec3 umber=vec3(.461,.216,.106);
            vec3 enamel=vec3(.936,.779,.489);
            vec3 ground=base*mix(vec3(1.),vec3(.998,.753,.737),1.-smoothstep(7.86,8.181,across));
            ground=mix(ground,vec3(.119,.153,.163),foot*.373);
            ground+=umber*(.32+.38*scrape+.71*grit)*foot*worn;
            float grate=max(.774*seal,access*.644);
            ground=mix(ground,vec3(.051,.114,.154)*(.28+.72*dust),grate);
            float hatch=seal*slat*(1.-smoothstep(.04,.16,pixel));
            float strength=(.26+.52*dust);
            ground=mix(ground,vec3(.038,.067,.098),hatch);
            float infill=max(brass,inset*step(.18,fract(s*.133)));
            ground=mix(ground,enamel*(.381+.426*up)*strength,infill*.819);
            base=mix(base,ground,shaft*smoothness);
        }
        // Each light well throws a long, broken fan over the opposite
        // terraces. Their reference frame remains fixed through a bend.
        float y=well.y;
        float h=abs(y);
        float distanceToSide=abs(well.x);
        float rayA=well.z-.231*y+.459*well.x;
        float rayB=y+.39*well.x-.211*well.z;
        float through=1.-smoothstep(.071,.291,abs(fract(rayA*.034+.39)-.5));
        float cone=1.-smoothstep(.07,.393,abs(fract(rayB*.00673+.5)-.5));
        float shutters=smoothstep(.018,.064,abs(fract(rayB*.084)-.5));
        float penumbra=.266+.734*shutters;
        float solid=.15+.85*through;
        float pool=cone*solid*penumbra;
        float falloff=smoothstep(33.,82.,distanceToSide);
        float heat=.5+.5*sin(.017*y+.0084*well.x);
        float west=smoothstep(8.,55.,well.z);
        float old=1.-smoothstep(73.,338.,h);
        vec3 hazeLit=mix(vec3(.241,.893,.986),vec3(1.,.669,.282),heat*.639+west*.361);
        vec3 nearColor=mix(vec3(.234,.471,.531),vec3(.394,.249,.437),old*.85);
        float scatter=.182+.488*up+.384*abs(n.z)+.34*rim+.11*falloff;
        vec3 sky=mix(vec3(.119,.416,.421),vec3(.163,.263,.384),old);
        vec3 bounced=base*(nearColor+.36*scatter+.27*through+pool*hazeLit*(1.11+.74*scatter));
        bounced+=hazeLit*(.055*through+.166*pool+.036*rim)*scatter;
        bounced+=sky*(.016+.081*scatter);
        float source=max(float(ink==9||ink==10||ink==13),clamp(emitting,0.,1.));
        base=mix(base,bounced,shaft*(1.-source));
    }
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
    // Near-field shade under a sole or a planted palm remains legible in
    // the halls, where the sun cannot cast a directional shadow.
    if(dist<6.&&contact[0].w>0.){
        float weight=0.;
        for(int i=0;i<2;i++){
            vec3 a=contact[3*i].xyz-p;
            vec3 b=contact[3*i+1].xyz-p;
            vec3 sole=mix(a,b,clamp(dot(-a,b-a)/.0441,0.,1.));
            vec3 palm=contact[3*i+2].xyz-p;
            float floorFace=smoothstep(.004,.042,dot(sole,n));
            float wallFace=smoothstep(.002,.021,dot(palm,n));
            float falloff=dot(sole,sole);
            float shoe=exp(-27.*falloff)*.31+exp(-221.*falloff)*.63;
            weight=max(weight,max(shoe*floorFace,.619*wallFace*exp(-190.*dot(palm,palm))));
        }
        base*=1.-weight*(1.-smoothstep(4.,6.,dist))*vec3(.97,.91,.83);
    }
    if(ink==68&&dist<38.&&printCount>0){
        float shadow=0.;
        for(int i=0;i<printCount;i++){
            vec3 off=(p-prints[i].xyz)/prints[i].w;
            float pad=float(prints[i].w<4.);
            float d2=dot(off,off);
            float soft=1.-smoothstep(.012,.992,d2);
            float contact=1.-smoothstep(.092,.389,d2);
            shadow=max(shadow,.467*soft+(.072+.326*pad)*contact);
        }
        base*=1.-shadow*(1.-smoothstep(24.,38.,dist))*vec3(1.,.942,.836);
    }
    float glow=pow(max(0.,dot(ray,sun)),12.);
    vec3 air=mix(mist(ray),interior*.79,cover);
    float fog=1.-exp(-max(0.,dist-5.)*(.00171+.0022*max(0.,-dot(ray,gravityUp)))*(850./focusRange));
    fog*=.88+.12*smoothstep(21.,237.,dist);
    fog=mix(fog,1.,smoothstep(focusRange*.78,focusRange,dist));
    if(weft>0.){
        float loft=smoothstep(-59.,66.,mill.y);
        vec3 dust=mix(vec3(.047,.153,.225),vec3(.517,.374,.242),loft);
        dust=mix(dust,vec3(.091,.412,.433),.83*smoothstep(51.,98.,mill.z));
        air=mix(air,dust,weft);
        fog=mix(fog,1.-exp(-.0081*max(0.,dist-2.)),.79*weft);
    }
    if(bazaar>0.){
        vec3 beams=mix(vec3(.167,.296,.387),vec3(.551,.391,.242),smoothstep(9.,26.,aisle.y));
        if(trade==3.)beams=vec3(.117,.416,.467);
        air=mix(air,beams,bazaar);
        fog=mix(fog,1.-exp(-.0063*max(0.,dist-3.)),bazaar);
    }
    if(shaft>0.){
        float gel=smoothstep(-198.,192.,well.y);
        vec3 smoke=mix(vec3(.077,.301,.339),vec3(.139,.237,.384),gel);
        float light=smoothstep(.31,.89,.5+.5*sin(.017*well.y-.004*well.z));
        smoke+=vec3(.221,.161,.014)*light*(.28+.72*smoothstep(9.,60.,well.z));
        air=mix(air,smoke,shaft);
        float rise=1.-exp(-.00585*max(0.,dist-5.));
        fog=mix(fog,rise,shaft);
    }
    vec3 color=mix(base,air,fog);
    color+=warm*glow*min(.27,dist*.0017)*(1.-cover);
    float high=1.-smoothstep(0.,1.,abs(n.y));
    color+=air*high*.012;
    color+=warm*(pow(max(.0,dot(ray,normalize(sun*vec3(1.,.57,1.)))),9.))*.076*smoothstep(7.,65.,dist);
    if(markCount>0&&dist<44.){
        for(int i=0;i<markCount;i++){
            vec4 at=mark[3*i],side=mark[3*i+1],top=mark[3*i+2];
            vec3 d=p-at.xyz;
            vec3 localMark=vec3(dot(d,side.xyz),dot(d,top.xyz),dot(d,cross(side.xyz,top.xyz)));
            vec3 q=abs(localMark);
            if(at.w<0.){
                if(q.x>-at.w||q.y>top.w||q.z>side.w)continue;
                // Follow the actual print surface, including the raised
                // interchange dots. Keep the stop names legible.
                float height=localMark.y+top.w;
                float tip=abs(height-(top.w*2.-.17)+q.x*.46);
                float launch=abs(height-.88+q.x*.51);
                float arrows=(1.-smoothstep(.021,.046,min(tip,launch)))*(1.-smoothstep(.203,.315,q.x));
                float dash=(1.-smoothstep(.042,.063,q.x))*(1.-smoothstep(.102,.134,abs(fract(height*2.44)-.5)*.41));
                float pulse=smoothstep(.73,.99,cos(height*3.41-clockTime*5.));
                vec3 dye=mix(vec3(.973,.092,.037),vec3(1.,.801,.422),pulse*.76);
                color=mix(color,dye,max(arrows,dash)*smoothstep(.71,1.92,dist)*.94);
                continue;
            }
            if(q.y>top.w||q.x>at.w||q.z>side.w)continue;
            float tint=(1.-smoothstep(at.w*.57,at.w,q.x))*(1.-smoothstep(side.w*.68,side.w,q.z));
            vec3 paint=vec3(1.,.156,.066)*(.79+.62*dot(color,vec3(.32,.51,.17)));
            color=mix(color,paint,tint*.928);
        }
    }
    color=max(color,vec3(.008,.016,.031));
    // The estuary below street level follows the foundations of each
    // fold. Shafts, the courier, and the river above have separate datums.
    // Pass depth in the mist to the final ink pass so that the silhouettes
    // of the piles disappear with their colour, even when seen from above.
    float basin=lowBank*smoothstep(45.,101.,-local.y)*smoothstep(16.,76.,dist);
    finalColor=vec4(color,1.-basin);
}
