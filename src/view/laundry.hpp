#pragma once
#include "interior.hpp"
#include "game/nightwash.hpp"
namespace gs {

// Fired enamel, pressure doors and ticket lockers in the return aisle.
struct WashArt:Interior {
    using Interior::Interior;
    void plate(){
        tile(0,0,0,w,h,Peacock);
        for(float k:{-1.f,1.f}){
            tile(0,k*.355f,.011f,w-.116f,.033f,Suncloth);
            tile(k*(.5f*w-.063f),0,.014f,.036f,.709f,Suncloth);
            if(lod<2){
                V c=at(k*1.489f,0,.019f);
                m.band(c,x,y,.21f,.044f,Opal,24);
                m.band(c+z*.008f,x,y,.135f,.068f,Marigold,11,0,pi);
                for(float t:{-.092f,-.02f})m.rect(c+y*t+z*.016f,x*.127f,y*.015f,Opal);
            }
        }
        lettering(m,at(0,0,.023f),x,y,.322f,"NIGHT WASH",Opal);
    }
    void wall(){
        if(lod>1)return;
        bool desk=site.dims.y<0;
        auto& edges=NightWash::frontages;
        for(int j=0;j<5;j++){
            float center=(.5f*(edges[j]+edges[j+1])+1.477f)*(desk?1.f:-1.f);
            float span=edges[j+1]-edges[j]-.426f;
            int k=desk?j:4-j;
            bool washer=NightWash::drum(desk,j);
            bool lockers=desk?k==1:k==3;
            Ink rim=washer?Porcelain:lockers?Ultramarine:Verdigris;
            tile(center,1.593f,.004f,span,2.193f,Cinder);
            tile(center,3.135f,.009f,span,.448f,desk?Peacock:Bronze);
            const char* labels[]={"RINSE","LOCKERS","RETURN","HOT WASH","PRESS"};
            const char* other[]={"LATE SHIFT","REPAIRS","SPIN","PICK UP","COLD WASH"};
            if(!lod)lettering(m,at(center,3.129f,.029f),x,y,.187f,desk?labels[k]:other[k],Opal);
            if(washer){
                int n=int(span/1.074f);
                float pitch=span/n;
                for(int i=0;i<n;i++){
                    float u=center+(i+.5f-n*.5f)*pitch;
                    tile(u,1.564f,.013f,pitch-.039f,2.061f,rim);
                    V axle=at(u,1.429f,.029f);
                    m.pipe(axle,axle+z*.061f,.479f,.453f,Steel,lod?12:24);
                    m.band(axle+z*.067f,x,y,.442f,.1f,Cinder,lod?12:24);
                    m.band(axle+z*.077f,x,y,.369f,.366f,SlateGlass,lod?12:24);
                    if(lod)continue;
                    // The bright collar and crescent of rinse water are
                    // visible from the doorway, even at street level.
                    m.band(axle+z*.074f,x,y,.426f,.026f,Zinc,24);
                    m.band(axle+z*.085f,x,y,.337f,.053f,(i+j)%3?Lagoon:Coral,13,pi+.24f,2.717f);
                    m.band(axle+z*.094f,x,y,.294f,.043f,SeaGlass,9,.959f,1.679f);
                    cut(u+.401f,1.456f,.108f,.084f,.229f,.109f,Bronze);
                    tile(u,2.237f,.024f,pitch-.123f,.327f,Deep);
                    for(int n=0;n<3;n++)tile(u-.302f+n*.128f,2.254f,.041f,.066f,.066f,n==i%3?Lime:Metal);
                    numeral(m,at(u+.271f,2.242f,.046f),x,y,.192f,i+1,Vermilion);
                    for(int n=0;n<3;n++)tile(u,.681f+n*.064f,.024f,.539f,.021f,Steel);
                }
            }else if(lockers){
                int n=int(span/.618f);
                float pitch=span/n;
                for(int i=0;i<n;++i)for(int row=0;row<3;row++){
                    float u=center+(i+.5f-n*.5f)*pitch,t=.879f+.716f*row;
                    tile(u,t,.019f,pitch-.039f,.692f,(i+row*4)%7==1?Marigold:rim);
                    if(lod)continue;
                    tile(u,t+.197f,.033f,.311f,.071f,Zinc);
                    tile(u-.214f,t,.046f,.038f,.141f,Opal);
                    tile(u+.119f,t-.197f,.045f,.177f,.036f,Cinder);
                    numeral(m,at(u,t-.012f,.052f),x,y,.162f,(i+row*n)%10,Opal);
                }
            }else{
                tile(center,1.59f,.012f,span-.087f,2.11f,rim);
                int n=int(span/.387f);
                float width=(span-.237f)/n;
                for(int i=0;i<n;++i){
                    float u=center+(i+.5f-n*.5f)*width;
                    tile(u,1.821f,.024f,width-.029f,1.283f,(i+2*k)%5==3?Suncloth:Plank);
                    if(!lod)tile(u,2.394f,.038f,width-.047f,.073f,Fir);
                }
                cut(center,1.114f,.046f,span-.078f,.105f,.127f,Cinder);
                tile(center,1.85f,.048f,1.733f,.341f,Cinder);
                if(!lod)lettering(m,at(center,1.856f,.068f),x,y,.173f,desk&&j==2?"OPEN":"CLOSED",Opal);
            }
        }
    }
    void tumblers(double time){
        // The reflection stays on the window. A wet bundle rides the
        // drum partway up, falls free and settles in the pool of dye.
        bool desk=site.dims.y<0;
        auto& edges=NightWash::frontages;
        for(int j=0;j<5;++j){
            if(!NightWash::drum(desk,j))continue;
            float center=(.5f*(edges[j]+edges[j+1])+1.477f)*(desk?1.f:-1.f);
            float span=edges[j+1]-edges[j]-.426f;
            int count=int(span/1.074f);
            for(int i=0;i<count;++i){
                float u=center+(i+.5f-count*.5f)*span/count;
                V c=at(u,1.429f,.117f);
                bool right=(i+j)%2;
                int pick=i+3*j+int(desk);
                double rate=8./NightWash::cycle*(1.+(.048*(pick%5-2)));
                float phase=float(std::fmod(time*rate+pick*.338,1.));
                float rise=ease(.031f,.654f,phase),fall=ease(.634f,.942f,phase);
                float damp=sinf(phase*tau-.381f)*.095f;
                V side=right?x:-x;
                float sweep=lerp(-1.41f,.464f,rise);
                V rag=lerp(side*cosf(sweep)*.188f+y*sinf(sweep)*.178f,-y*.184f,fall);
                Ink cloth=(i+j)%3?Lagoon:Coral;
                V a=side*cosf(sweep)+y*sinf(sweep);
                V b=side*-sinf(sweep)+y*cosf(sweep);
                V tangent=right?b:-b;
                m.band(c+rag,a,tangent,.101f,.099f,cloth,10);
                m.band(c+rag+b*.071f+z*.004f,a,tangent,.076f,.074f,cloth,8);
                m.band(c+rag-a*.073f+z*.009f,a,tangent,.067f,.064f,pick%3?SeaGlass:Marigold,9);
                m.band(c+z*.015f,x,y,.296f,.071f,cloth,14,pi+.343f+damp,2.462f);
            }
        }
    }
    // Follow both straights and the return pulleys at constant speed.
    float circuit()const{return 2*w+tau*site.dims.y;}
    Frame3 carrier(float distance)const{
        float u,v,angle,r=site.dims.y,d=std::fmod(distance,circuit());
        if(d<w){u=d-w*.5f;v=-r;angle=0;}
        else if((d-=w)<pi*r){angle=d/r;u=w*.5f+r*sinf(angle);v=-r*cosf(angle);}
        else if((d-=pi*r)<w){angle=pi;u=w*.5f-d;v=r;}
        else{angle=pi+(d-w)/r;u=-w*.5f+r*sinf(angle);v=-r*cosf(angle);}
        return {at(u,0,v),Basis::along(x*cosf(angle)+z*sinf(angle),y)};
    }
    void runner(){
        if(lod>1)return;
        float r=site.dims.y;
        for(float side:{-1.f,1.f}){
            cut(0,0,side*r,w,.102f,.115f,Cinder);
            V hub=at(.5f*side*w,0,0);
            m.pipe(hub-y*.094f,hub+y*.105f,r+.062f,r+.062f,Bronze,24);
            m.pipe(hub-y*.117f,hub-y*.085f,r*.761f,r*.761f,Deep,24);
            m.pipe(hub-y*.155f,hub+y*.584f,.109f,.109f,Zinc,12);
            m.band(hub-y*.123f,x,z,r*.596f,.041f,Suncloth,24);
        }
    }
    void laundry(double time,V eye){
        if(site.type==Monument::LaundryWall){
            if(len2(eye-p)<sq(29.f))tumblers(time);
            return;
        }
        if(len2(eye-p)>sq(64.f))return;
        bool near=len2(eye-p)<sq(32.f);
        using N=NightWash;
        float phase=float(std::fmod(time*N::speed,double(circuit())));
        constexpr Ink coat[]={Suncloth,SeaGlass,SaltVein,Hibiscus,Peacock,Opal,Fir};
        for(int i=0;i<N::slots;i++){
            if(!N::loaded(i))continue;
            Frame3 f=carrier(phase+circuit()*(float(i)/N::slots));
            V hook=f.p-y*.312f,across=f.b.x,ahead=f.b.z;
            m.pipe(f.p,hook,.015f,.012f,Steel,near?8:5,true,1,across);
            m.box(f.p-y*.077f,{.184f,.123f,.134f},Zinc,f.b);
            float a=.32f+.046f*(i%3),drop=.663f+.101f*(i%5);
            Ink ink=coat[(i*5+i/5)%7];
            float swing=.093f*sinf(float(time)*2.426f+float(i))-.098f;
            V down=norm(-y+ahead*swing);
            V seam=hook+down*.126f;
            V hem=seam+down*drop;
            for(float s:{-1.f,1.f}){
                m.bar(hook,seam+across*(a*s),.036f,.035f,Plank,1,ahead);
                V center=seam+down*(drop*.5f)+ahead*(s*.079f);
                V u=across*s;
                if(near){
                    m.rect(center+down*(drop*.337f)+ahead*(s*.009f),u*a,-down*.039f,i%3?Zinc:Peacock);
                    m.rect(center+u*(a*.546f)-down*(drop*.261f)+ahead*(s*.011f),u*.083f,-down*.076f,Newsprint);
                }
            }
            m.bar(seam,hem,a*1.985f,.145f,ink,.898f,ahead);
        }
    }
};
} // namespace gs
