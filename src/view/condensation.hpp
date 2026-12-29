#pragma once
#include "interior.hpp"
namespace gs {

// The marks on the gauges are fired into the back plates. Only
// the needles, rivulets and impacts need rebuilding as the city runs.
struct CondensingRoom : Interior {
    using Interior::Interior;
    void stripe(V a,V q,float thick,Ink glaze){
        V n=norm(cross(z,q-a))*thick;
        m.quad(a-n,q-n,q+n,a+n,glaze);
    }
    void drop(float u,float v,float d,float r,Ink color){
        V c=at(u,v,d);
        m.band(c,x,y,r,r*.219f,color,18,pi*.737f,pi*1.536f);
        for(float k:{-1.f,1.f})
            stripe(c+x*(k*r*.69f)+y*(r*.672f),c+y*(r*1.797f),r*.108f,color);
    }
    void lintel(){
        if(lod>2)return;
        cut(0,0,.087f,w,h,.163f,Bronze);
        tile(0,0,.183f,w-.153f,h-.162f,site.dims.y?DarkPlate:Peacock);
        for(float s:{-1.f,1.f}){
            tile(0,s*(h*.5f-.155f),.191f,w-.356f,.039f,Suncloth);
            if(lod>1)continue;
            cut(s*(w*.5f-.33f),0,.193f,.074f,h-.41f,.049f,Verdigris);
            drop(s*(w*.5f-.975f),-.107f,.206f,.343f,Suncloth);
        }
        if(lod<=1)lettering(m,at(0,.05f,.202f),x,y,.826f,"STILLHOUSE",Opal);
        cut(0,-h*.5f-.014f,.241f,w*.594f,.086f,.403f,Cinder);
        tile(0,-h*.5f-.012f,.452f,w*.558f,.072f,Opal);
    }
    void canopy(){
        // The sill fits between the two landings. The inner arch is in
        // the stairwell, so keep the grille flush with its masonry.
        float relief=site.dims.z>0?.385f:.044f;
        float r=w*.364f,top=h-r-1.394f;
        float base=.893f;
        cut(0,h*.5f,.5f*relief,w,h,relief,Cinder);
        float d=relief+.018f;
        V c=at(0,top,d);
        tile(0,(top+base)*.5f,d,2*r,top-base,Skylight,.875f);
        m.band(c,x,y,r,r,Skylight,20,0,pi);
        m.band(c+z*.024f,x,y,r+.274f,.332f,Bronze,20,0,pi);
        for(float s:{-1.f,1.f}){
            tile((r+.108f)*s,(top+base)*.5f,d+.024f,.332f,top-base,Bronze);
            cut(s*(w*.5f-.189f),h*.478f,d+.026f,.102f,h*.916f,.079f,Verdigris);
        }
        tile(0,base,d+.035f,r*2+.556f,.285f,Bronze);
        if(lod>1)return;
        float middle=top-4.718f;
        for(int j=-3;j<=3;++j){
            float u=j*r*.245f;
            float y=top+sqrtf(r*r-u*u)-.074f;
            tile(u,(y+base)*.5f,d+.045f,j%2?.067f:.137f,y-base,DarkPlate);
        }
        for(int j=1;j<11;++j){
            float v=lerp(base,top,j*.1f);
            tile(0,v,d+.054f,2*r-.088f,j%3?.072f:.154f,j%3?DarkPlate:Bronze);
        }
        // Fanlight over the intake, with a single amber teardrop.
        tile(0,top,d+.079f,2*r,.134f,Verdigris);
        m.band(c+z*.087f,x,y,r*.629f,.142f,Bronze,24,0,pi);
        for(int j=1;j<8;j++){
            float t=j*pi*.125f;
            V axis=x*cosf(t)+y*sinf(t);
            stripe(c+z*.095f,c+z*.095f+axis*(r-.068f),.047f,Peacock);
        }
        m.band(at(0,middle,d+.121f),x,y,2.037f,2.037f,Peacock,32);
        m.band(at(0,middle,d+.136f),x,y,1.95f,.092f,Suncloth);
        drop(0,middle-.316f,d+.157f,.986f,Opal);
        // Reading from the street, follow the pipes to the two stacks.
        if(site.dims.z){
            for(float k:{-1.f,1.f}){
                float post=k*(r+.619f),hi=h-1.472f;
                cut(post,hi*.5f+.252f,d+.155f,.279f,hi,.47f,Bronze);
                cut(post,hi*.5f+.189f,d+.392f,.092f,hi-.547f,.064f,Opal);
                for(int j=1;j<8;j++)
                    cut(post,j*hi/8,d+.214f,.428f,.301f,.536f,Verdigris);
            }
        }else{
            float floor=site.dims.y>0?1.f:-1.f;
            for(int j=0;j<2;j++){
                float v=j?top-9.3f:3.197f;
                tile(0,v,d+.135f,w-.922f,1.827f,Peacock);
                tile(0,v-.881f,d+.144f,w-.966f,.066f,Suncloth);
                lettering(m,at(0,v,d+.159f),x,y,.69f,j?"ROOF":"BASINS",Opal);
                for(float k:{-1.f,1.f}){
                    V vdir=(j?1.f:-1.f)*floor*x;
                    arrow(m,at(2.858f*k,v,d+.159f),cross(vdir,z),vdir,.378f,Suncloth);
                }
            }
        }
    }
    void loading(){
        // A scuffed brass nosing around the shaft catches light from
        // below. Stop the paint at the timber bypass.
        m.rect(at(0,-h*.5f,.012f),x*(w*.5f),y*(h*.487f),Cinder);
        m.rect(at(0,-.121f,.027f),x*(w*.499f),y*.079f,Opal);
        m.rect(at(0,.011f,-.414f),x*(w*.497f),-z*.414f,DarkPlate);
        m.rect(at(0,.021f,-.091f),x*(w*.499f),-z*.089f,Suncloth);
        m.rect(at(0,.018f,-.906f),x*(w*.496f),-z*.057f,Bronze);
        for(int i=-6;i<=6;i++){
            V center=at(i*.332f,.019f,-.492f);
            m.rect(center,x*.081f,x*.14f-z*.278f,Suncloth);
        }
    }
    void registerPlate(){
        if(lod>=3)return;
        float r=2.708f;
        V c=at(0,0,.211f);
        cut(0,0,.074f,7.934f,7.664f,.131f,Verdigris);
        tile(0,0,.153f,7.714f,7.42f,DarkPlate);
        for(int j=0;j<2;j++)
            m.band(c-z*(.026f*j),x,y,r+.491f*j,j?.102f:.198f,j?Marigold:Bronze,32);
        if(lod>1)return;
        for(int j=0;j<=26;j++){
            float a=pi*(1.188f-j*.053f);
            V axis=x*cosf(a)+y*sinf(a),tangent=cross(z,axis);
            V seat=c+axis*(r-.512f);
            m.rect(seat,axis*(j%2?.097f:.227f),tangent*.028f,j>21?Vermilion:Chalk);
        }
        m.band(c+z*.012f,x,y,r-.132f,.299f,Hibiscus,11,-.779f,.74f);
        drop(0,-1.086f,.187f,.371f,SeaGlass);
        float sign=site.dims.y;
        for(float s:{-1.f,1.f}){
            tile(s*3.642f,0,.163f,.059f,7.175f,Lime);
            for(int j=0;j<6;j++)cut(s*3.512f,-3.37f+j*1.341f,.194f,.095f,.095f,.079f,Metal);
        }
        cut(0,4.836f,.034f,7.73f,1.421f,.088f,Cinder);
        lettering(m,at(0,4.851f,.097f),x,y,.641f,sign>0?"LOW WATER":"RETURN",Suncloth);
        tile(0,-4.272f,.038f,7.622f,.158f,Marigold);
        if(lod==0){
            for(int k=0;k<=8;k++){
                float t=k*(pi/8);
                numeral(m,at(-1.561f*cosf(t),1.561f*sinf(t),.233f),x,y,.238f,k,SaltVein);
            }
        }
    }
    void needle(double time){
        float a=.41f+1.14f*(.736f+.614f*sinf(float(time*.213)+site.dims.y))
                +.026f*sinf(float(time*3.6)+site.dims.y)+.184f*cosf(float(time*.47));
        V s=x*cosf(a)+y*sinf(a),edge=cross(z,s);
        V c=at(0,0,.298f);
        m.rect(c+s*.854f,s*1.279f,edge*.053f,Vermilion);
        m.rect(c+s*1.386f+z*.009f,s*.683f,edge*.021f,Opal);
        m.pipe(c-z*.023f,c+z*.103f,.184f,.167f,Bronze,14,true,1,y);
    }
    void bank(){
        if(lod>=3)return;
        float cap=h-.591f;
        m.rect(at(0,.789f,0),x*5.174f,-z*2.754f,Lagoon);
        for(float k:{-1.f,1.f}){
            m.rect(at(0,.805f,k*2.651f),x*5.141f,-z*.064f,SeaGlass);
            m.rect(at(k*5.09f,.81f,0),x*.043f,-z*2.49f,Spindrift);
            m.rect(at(0,cap+.295f,k*2.938f),x*5.128f,y*.201f,DarkPlate);
            cut(0,cap+.262f,k*2.975f,9.902f,.128f,.053f,Ice);
        }
        if(lod>1)return;
        // The slats project only a few centimetres from the underside.
        for(int k=-6;k<=6;k++){
            cut(k*.791f,cap-.052f,0,.282f,.113f,4.92f,Cinder);
            cut(k*.791f,cap-.118f,0,.093f,.017f,4.672f,SeaGlass);
        }
        for(float k:{-1.f,1.f}){
            for(int a=-3;a<=3;a++){
                float u=a*1.383f;
                m.rect(at(u,.819f,k*2.39f),x*.654f,-z*.139f,SlateGlass);
                for(int t=0;t<5;t++)
                    m.rect(at(u+(t-2)*.224f,.826f,k*2.391f),x*.036f,-z*.127f,Metal);
            }
            float beam=site.dims.z-.313f;
            cut(0,beam+.842f,k*3.386f,11.731f,1.291f,.103f,Verdigris);
            cut(0,beam+.414f,k*3.452f,11.544f,.183f,.03f,Ice);
            for(int j=-4;j<=4;j++)
                cut(1.208f*j,beam+.964f,k*3.456f,.891f,.478f,.041f,SlateGlass);
        }
    }
    void fall(double time,V eye){
        float dist=len2(eye-p);
        if(dist>sq(77.f))return;
        bool close=dist<sq(31.f);
        int n=close?39:17;
        // Each slit sheds a narrow ribbon. A change of pressure runs
        // down it before the next ripple appears on the receiving tray.
        float head=h-1.439f;
        for(int j=0;j<n;j++){
            float u=sinf((j+1)*53.48f)*4.516f;
            float d=cosf((j+17)*19.76f)*1.838f;
            float period=.764f+.196f*cosf(j*4.515f);
            float t=float(std::fmod(time/period+float(j)*.61803,1.));
            float stride=.078f+.413f*sq(sinf(j*31.46f));
            float r=close?.017f:.037f;
            auto point=[&](float a){
                return at(u+.057f*a, .847f+head*(1-a*a), d+.18f*a*a);
            };
            Ink ink=(j%3==2)?SlateGlass:j%3?SeaGlass:Ice;
            float f=t*(1+stride);
            V first=point(std::max(0.f,f-stride)),last=point(std::min(1.f,f));
            V axis=norm(cross(eye-first,y),x)*r;
            m.quad(first-axis,first+axis,last+axis*.53f,last-axis*.53f,ink,.947f);
            if(close&&t>.432f){
                float q=(t-.432f)/.568f;
                V hit=point(1)-y*(.009f+.012f*(j%3));
                m.band(hit,x,-z,.091f+q*.395f,.046f*(1-q),j%2?Foam:SeaGlass,10);
                if(f>1.f)for(int k:{-1,1}){
                    V fall=hit+x*(k*.158f*q)+y*(.62f*q*(1-q));
                    m.rect(fall,-axis*.951f,y*.047f,Ice);
                }
            }
        }
    }
};
} // namespace gs
