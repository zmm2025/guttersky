#pragma once
#include "interior.hpp"
namespace gs {

// The cancellation stamp wraps the end of the mail room. In the
// passage a runner sees the transfer floor before the long wall.
struct ParcelRoom:Interior {
    using Interior::Interior;
    int floor()const{return int(site.dims.y);}
    Ink enamel()const{return floor()==0?Madder:floor()==1?Peacock:Bronze;}
    void stripe(float u,float v,float a,float b,float d,float width,Ink ink){
        V e=at(u,v,d),f=at(a,b,d);
        V n=norm(cross(z,f-e))*(width*.5f);
        m.quad(e-n,f-n,f+n,e+n,ink);
    }
    void envelope(float u,float v,float d,float scale,Ink paper,Ink seam){
        tile(u,v,d,scale,scale*.636f,paper);
        for(float side:{-1,1}){
            stripe(u,v-scale*.063f,u+side*scale*.477f,v+scale*.287f,d+.013f,.049f*scale,seam);
            stripe(u+side*scale*.12f,v+scale*.004f,u+side*.474f*scale,v-.279f*scale,d+.011f,.023f*scale,seam);
        }
    }
    void postmark(){
        if(lod>=2)return;
        tile(0,2.894f,.005f,3.773f,5.72f,enamel());
        tile(0,.311f,.013f,3.79f,.557f,DarkPlate);
        tile(0,5.434f,.014f,3.767f,.579f,Slate);
        for(float k:{-1,1}){
            cut(k*1.761f,2.897f,.03f,.116f,5.79f,.075f,Metal);
            tile(0,2.851f+k*2.079f,.016f,3.361f,.041f,Suncloth);
        }
        float sign=dot(site.frame.z,X)*site.dims.z;
        V c=at(-.287f*sign,3.219f,.036f);
        m.band(c,x,y,1.152f,.126f,Suncloth,32);
        m.band(c+z*.009f,x,y,.931f,.036f,Suncloth,32);
        if(floor()==1){
            for(int i=0;i<12;++i){
                V b=x*cosf(tau*i/12)+y*sinf(tau*i/12);
                m.rect(c+b*.778f,norm(cross(b,z))*.027f,b*(i%3?.071f:.114f),Opal);
            }
            float u=-.287f*sign;
            stripe(u,3.219f,u-.29f,3.544f,.053f,.116f,Opal);
            stripe(u,3.219f,u+.561f,3.493f,.067f,.077f,Opal);
        }else envelope(-.287f*sign,3.219f,.055f,1.21f,Suncloth,enamel());
        for(int i=0;i<3;++i){
            float h=1.059f+i*.238f;
            V a=at(-1.574f,h,.049f);
            for(int j=1;j<=24;++j){
                float t=j/24.f;
                V b=at(3.148f*t-1.574f,h+sinf(t*tau*2)*.102f,.049f);
                m.quad(a-y*.031f,b-y*.031f,b+y*.031f,a+y*.031f,Suncloth);
                a=b;
            }
        }
    }
    void crate(float u,float v,float a,float b,int n){
        Ink kraft=n%4==2?Fired:n%4==3?Verdigris:n%4==0?Plank:Sandstone;
        tile(u,v,.055f,a,b,kraft);
        tile(u-a*.209f,v,.067f,a*.132f,b,Bronze);
        if(!lod){
            tile(u+a*.157f,v+b*.098f,.079f,.269f,.133f,Newsprint);
            tile(u+a*.121f,v+b*.122f,.088f,.132f,.019f,DarkPlate);
            tile(u+a*.14f,v+b*.037f,.091f,.171f,.014f,Cinder);
        }
    }
    void parcels(float u){
        // Roller shutter down to the height of the topmost crate.
        tile(u,2.226f,.009f,4.063f,3.89f,Carbon);
        bool shut=site.dims.z>0;
        for(int j=0;j<(shut?1:3);++j){
            float a=3.74f/(5-j);
            for(int i=0;i<5-j;i++)crate(u-1.87f+a*(i+.5f),.793f+j*.676f,a-.029f,.582f,i+2*j+(shut?1:0));
            cut(u,.427f+j*.676f,.067f,3.95f,.1f,.071f,Zinc);
        }
        float lower=shut?1.198f:2.919f;
        tile(u,(lower+4.082f)*.5f,.117f,3.922f,4.082f-lower,Zinc);
        for(float v=lower+.094f;v<4.05f;v+=.182f)tile(u,v,.128f,3.907f,.032f,Slate);
        cut(u,lower,.116f,3.94f,.121f,.071f,enamel());
        cut(u,4.178f,.073f,4.249f,.307f,.182f,Steel);
        for(int i:{-1,1}){
            tile(u+i*2.04f,2.137f,.105f,.105f,3.77f,Plank);
            cut(u+1.861f*i,.62f,.091f,.177f,1.047f,.144f,Carbon);
            for(float v:{.289f,.687f})tile(u+1.861f*i,v,.171f,.163f,.191f,Yellow);
        }
    }
    void service(float u){
        tile(u,2.133f,.008f,3.781f,3.993f,Cinder);
        tile(u,2.179f,.023f,3.542f,1.743f,site.dims.z>0?SlateGlass:Opal);
        for(int i=0;i<4;++i){
            float a=u+(.5f*i-.767f);
            if(!i||i==3)tile(a,2.399f,.036f,.058f,1.311f,Bronze);
            tile(a,1.58f,.046f,.419f,.54f,Slate);
            if(!lod)for(int j=0;j<3;j++)tile(a-.07f,1.443f+j*.137f,.053f,.132f,.032f,Zinc);
        }
        for(int i:{-1,1})tile(u+i*1.678f,2.243f,.068f,.129f,1.996f,Bronze);
        for(int j=0;j<7;j++)tile(u+(j-3)*.493f,.77f,.032f,.464f,1.046f,enamel());
        cut(u,1.247f,.098f,3.836f,.103f,.241f,Plank);
        tile(u,3.582f,.017f,3.544f,.768f,enamel());
        if(!lod)lettering(m,at(u,3.563f,.047f),x,y,.39f,site.dims.z>0?"COLLECT":"WEIGH",Opal);
    }
    void pigeonholes(float u){
        tile(u,2.248f,.011f,3.914f,3.927f,Carbon);
        for(int i=0;i<6;i++)for(int j=0;j<6;j++){
            float a=u+(i-2.5f)*.626f,b=.697f+j*.581f;
            int k=rng.pick(7);
            tile(a,b,.023f,.586f,.548f,k==3?Cinder:k>3?Peacock:Verdigris);
            if(lod)continue;
            if(k==3){
                for(int l=0;l<4;l++)tile(a,b-.171f+l*.073f,.029f,.497f-.012f*l,.063f,l==2?Apricot:Newsprint);
            }else{
                tile(a,b+.079f,.034f,.248f,.061f,Newsprint);
                tile(a,b-.073f,.041f,.133f,.049f,Bronze);
            }
        }
    }
    void mail(){
        if(lod>=2)return;
        int level=floor();
        tile(0,.163f,.007f,9.466f,.284f,Cinder);
        tile(0,4.758f,.006f,9.39f,.763f,enamel());
        for(int i=-6;i<=6;i++){
            tile(i*.686f,5.373f,.009f,.635f,.387f,site.dims.z*i>1?Opal:SlateGlass);
        }
        for(float k:{-1,1}){
            cut(k*4.603f,2.897f,.053f,.204f,5.695f,.142f,Zinc);
            cut(k*2.27f,4.384f,.084f,4.213f,.051f,.126f,Steel);
            tile(k*4.165f,4.746f,.027f,.591f,.582f,Cinder);
            numeral(m,at(k*4.165f,4.738f,.046f),x,y,.442f,level+1,Suncloth);
        }
        cut(0,2.273f,.073f,.214f,4.004f,.152f,Bronze);
        float side=site.dims.z;
        if(!lod){
            const char* a[]={"PARCELS","LOCAL MAIL","TRANSFERS"};
            const char* b[]={"DISPATCH","REGISTERED","PRIORITY"};
            lettering(m,at(0,4.748f,.022f),x,y,.349f,side<0?a[level]:b[level],Opal);
        }
        if(level==1)pigeonholes(2.259f*side);else parcels(2.259f*side);
        if(level==2)pigeonholes(-2.259f*side);else service(-2.259f*side);
    }
    void drum(){
        if(lod>=2)return;
        tile(0,h*.5f,.007f,1.058f,h-.105f,Slate);
        float dir=site.dims.z>0?1.f:-1.f;
        for(float i:{-1.f,1.f}){
            tile(.443f*i,h*.5f,.019f,.096f,h-.124f,Zinc);
            for(int k=0;k<3;k++){
                float v=h-1.633f+k*.385f;
                stripe(.351f*i,v,0,v+.211f*dir,.027f,.085f,Marigold);
            }
        }
        for(int i=0;i<4;i++)tile(0,.23f+.148f*i,.017f,.691f,.079f,Carbon);
        envelope(0,h-2.416f,.038f,.621f,Newsprint,Peacock);
    }
};
} // namespace gs
