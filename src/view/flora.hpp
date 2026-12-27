#pragma once
#include "geometry.hpp"

namespace gs {

// A crown is a group of offset leaf masses. Branches, new growth, pendants
// and flowers follow the same local up vector as the soil beneath the tree.
struct Botany {
    Batch& m;
    const Site& site;
    int lod;
    Rng r;
    V p,u,v,w;
    float h;
    Botany(Batch& dst,const Site& s,int level):m(dst),site(s),lod(level),
        r{s.key},p(s.at),u(s.frame.x),v(s.frame.y),w(s.frame.z),h(s.size){}
    V radial(float a)const{return u*cosf(a)-w*sinf(a);}
    void blade(V root,V tip,V fold,float width,Ink tint,float light){
        V d=tip-root;
        V x=norm(cross(fold,d),u)*width;
        V knee=root+d*.42f,spine=knee+fold*(width*.54f);
        V a=knee-x,b=knee+x;
        m.tri(root,a,spine,Batch::mat(tint,light*.84f));
        m.tri(root,spine,b,Batch::mat(tint,light));
        m.tri(spine,a,tip,Batch::mat(tint,light));
        m.tri(spine,tip,b,Batch::mat(tint,light*1.09f));
        m.tri(root,tip,a,Batch::mat(tint,light*.72f));
        m.tri(root,b,tip,Batch::mat(tint,light*.79f));
    }
    void crown(V c,float radius,float height,Ink tint,bool flowers){
        const int n=lod>1?5:lod?6:8;
        V top=c+v*(height*.69f),bottom=c-v*(height*.71f);
        V ridge[8],edge[8],low[8];
        float start=r.uniform();
        for(int j=0;j<n;++j){
            float a=j*(tau/n)+start;
            V d=radial(a);
            ridge[j]=c+radial(a+.28f)*radius*r.range(.46f,.82f)+v*height*r.range(.36f,.67f);
            edge[j]=c+d*radius*r.range(.88f,1.12f)+v*height*r.range(-.169f,.19f);
            low[j]=c+radial(a-.057f)*radius*r.range(.47f,.91f)-v*height*r.range(.28f,.56f);
        }
        for(int j=0;j<n;++j){
            int k=(j+1)%n;
            Ink highlight=tint;
            if(r.chance(.24f))highlight=flowers?Apricot:tint==Evergreen?Herb:Leaf;
            float tone=r.range(.79f,1.16f);
            m.tri(top,ridge[j],ridge[k],Batch::mat(highlight,tone));
            m.quad(ridge[j],edge[j],edge[k],ridge[k],tint,tone);
            m.quad(low[j],low[k],edge[k],edge[j],flowers?Petal:Evergreen,tone*.89f);
            m.tri(bottom,low[k],low[j],Batch::mat(flowers?Petal:Evergreen,.63f));
            if(lod)continue;
            for(int l=0;l<3;++l){
                V base=lerp(edge[j],edge[k],r.range(.08f,.95f));
                V d=norm(base-c);
                V tip=base+norm(d+v*r.range(-.91f,1.6f)+cross(d,v)*r.side()*.53f)*radius*r.range(.13f,.33f);
                blade(base-d*radius*.1f,tip,v,radius*r.range(.052f,.127f),l?tint:highlight,tone);
            }
            V tail=low[j];
            V fringe=norm(tail-c)*radius*.231f;
            for(int l=0;l<3;l++){
                V side=radial(j+l*1.762f);
                V end=tail+fringe+(side*.164f-v*r.range(.081f,.231f))*radius;
                blade(tail-fringe*.21f,end,side,radius*.092f,l==0?highlight:tint,.94f);
            }
            if(flowers||r.chance(.35f)){
                V q=ridge[j]+v*.016f;
                V d=norm(q-c);
                for(int l=0;l<4;l++){
                    V step=(radial(l*2.42f)*.72f+v*r.range(.32f,1.03f)+d*.28f)*radius*.24f;
                    blade(q-d*radius*.05f,q+step,d,radius*.068f,flowers?Petal:Leaf,1.12f);
                }
            }
        }
    }
    void tree(){
        bool red=site.type==Monument::Flowering;
        float a=r.range(0,tau);
        if(lod>1){
            crown(p+v*h*.79f,h*.526f,h*.595f,red?Petal:Herb,red);
            return;
        }
        // Main trunk is a physical cylinder. Secondary wood forks above
        // head height and is embedded in the canopy.
        int count=lod?5:8;
        for(int i=0;i<count;++i){
            float climb=float(i)/count;
            V dir=radial(a+float(i)*2.39996f);
            V anchor=p+v*h*(.36f+climb*.278f);
            V joint=anchor+(dir*r.range(.098f,.199f)+v*.132f)*h;
            V end=p+(v*(.596f+.448f*climb)+dir*(1.04f-climb*.77f)*r.range(.25f,.51f))*h;
            m.pipe(anchor,joint,.034f*h,.02f*h,Bark,5,false);
            m.pipe(joint,end,.021f*h,.006f*h,Bark,5,false);
            float s=h*r.range(.171f,.286f);
            Ink tint=red?Petal:climb>.59f?Leaf:i%2?Herb:Evergreen;
            crown(end,s,s*.96f,tint,red);
            if(i%3==0&&!lod){
                V fork=joint+cross(dir,v)*h*.19f+v*h*.062f;
                m.pipe(joint,fork,.021f*h,.005f*h,Bark,4,false);
                crown(fork,s*.68f,s*.51f,tint,red);
            }
        }
    }
    // Trained trees grow in the plane of a wire frame. Leave the
    // aisle clear even where the crown hangs over a low planter.
    void citrus(){
        int levels=lod?3:4;
        float span=site.dims.x;
        for(int i=0;i<levels;i++){
            float f=(i+.5f)/levels;
            for(float k:{-1.f,1.f}){
                V root=p+v*(h*(.194f+.517f*f));
                V knuckle=root+(u*k*.716f+v*.681f)*(.76f+.39f*f);
                V tip=root+u*(span*k*r.range(.326f,.456f)*(1.f-.366f*f))+v*h*(.189f+.113f*f);
                tip+=w*r.range(-.16f,.216f);
                Ink tint=i==levels-1?Leaf:i%2?Herb:Evergreen;
                m.pipe(root,knuckle,.083f,.061f,Bark,5,false);
                m.pipe(knuckle,tip,.061f,.021f,Bark,5,false);
                V o=lerp(knuckle,tip,.78f);
                if(lod){crown(o,.982f,.841f,tint,false);continue;}
                for(int j=0;j<6;j++){
                    V q=lerp(knuckle,tip,j*.195f);
                    V shoot=q+v*r.range(.154f,.593f)+w*r.range(-.226f,.294f);
                    m.pipe(q,shoot,.023f,.014f,Herb,4,false);
                    for(int l=0;l<4;l++){
                        V d=radial(2.4f*l+j)*r.range(.259f,.493f)+v*r.range(-.319f,.321f);
                        blade(shoot,shoot+d,v,r.range(.083f,.173f),l%3?tint:Leaf,1.043f);
                    }
                    if(j==0||r.chance(.36f))continue;
                    float a=r.range(.087f,.158f);
                    V fruit=shoot-v*(a+.213f)+w*r.range(-.351f,.363f);
                    m.pipe(shoot,fruit,.016f,.013f,Herb,4,false);
                    Ink flesh=r.chance(.75f)?OchreCanvas:Apricot;
                    for(int l=0;l<4;l++){
                        float b=pi*(l*.25f-.5f),t=b+.25f*pi;
                        m.pipe(fruit+v*(.923f*a*sinf(b)),fruit+v*(.923f*a*sinf(t)),
                               a*std::max(.014f,cosf(b)),a*std::max(.014f,cosf(t)),
                               flesh,7,false,.921f+.113f*l);
                    }
                    blade(fruit+v*(a*.81f),fruit+u*(a*1.853f)+v*(a*1.19f),v,a*.473f,Herb,1.21f);
                }
                // Heart leaves remain visible behind the fruit.
                V centre=lerp(root,tip,.438f)+v*.39f;
                for(int l=0;l<5;l++){
                    V d=radial(2.4f*l)*r.range(.473f,.849f)+v*r.range(-.428f,.456f);
                    blade(centre-v*.218f,centre+d,w,.21f,tint,.862f);
                }
            }
        }
    }
    void reeds(){
        int count=lod>1?5:lod?9:21;
        for(int i=0;i<count;i++){
            float t=float(i)/count;
            V d=radial(i*2.4f);
            V base=p+d*.03f;
            V end=base+(v*(1.f-.77f*t)+d*(.11f+.61f*t))*h*r.range(.65f,1.29f);
            if(!lod&&i%3==1){
                V arc=lerp(base,end,.58f)+v*h*.23f;
                blade(base,arc,v-d,h*.089f,Herb,.81f);
                blade(arc-v*.04f,end-v*h*.12f,v,h*.131f,Leaf,.91f);
            }else blade(base,end,v-d,h*r.range(.046f,.117f),t>.3f?Herb:Leaf,r.range(.81f,1.21f));
        }
        if(lod||!r.chance(.48f))return;
        for(int i=0;i<3;++i){
            V bud=p+(v*r.range(.68f,1.13f)+radial(1.17f*i)*.24f)*h;
            m.bar(p,bud,.018f,.017f,Herb);
            for(int j=0;j<3;++j)blade(bud,bud+(radial(2.09f*j)*.14f+v*.182f)*h,v,h*.057f,j?Apricot:Petal,1.f);
        }
    }
    void curtain(){
        // A creeping vine is rooted in a trough on the rim of a balcony.
        float half=site.dims.x*.5f;
        int count=std::max(1,int(site.dims.x*(lod?1.79f:4.46f)));
        for(int j=0;j<count;j++){
            float t=(j+.5f)/count;
            V anchor=p+u*(lerp(-half,half,t))+w*r.range(.044f,.158f);
            float reach=h*(.47f+.34f*sinf(t*tau*1.49f)+r.range(.03f,.46f));
            if(lod>1){
                V q=anchor-v*reach;
                m.tri(anchor+u*.41f,anchor-u*.41f,q,Batch::mat(Herb));
                continue;
            }
            V q=anchor;
            int n=std::clamp(int(reach*5.f),2,16);
            for(int i=0;i<n;i++){
                V next=q-v*(reach/n)+u*r.range(-.118f,.118f)+w*r.range(-.005f,.034f);
                Ink shade=(i+j)%7==0?Leaf:i>n/2?Herb:Evergreen;
                V side=u*((i+j)%2?.15f:-.15f);
                float wd=lod?.21f:r.range(.08f,.195f);
                blade(q+v*.024f,next+side-v*.082f,w,wd,shade,r.range(.86f,1.23f));
                if(!lod&&r.chance(.109f)){
                    // The blossom turns out of the leaf plane on a short
                    // stem. A flat back here flickers against the next leaf.
                    V out=next+w*(.093f+.029f*sinf(i+j*.36f));
                    blade(next,out-v*.141f-side,w+v*.29f,.058f,Petal,1.16f);
                }
                q=next;
            }
        }
    }
    void window(){
        float length=site.dims.x;
        int n=std::max(1,int(length*(lod?1.f:1.8f)));
        for(int i=0;i<n;i++){
            V q=p+u*((float(i)+.5f)/n-.5f)*length+w*site.dims.z*r.range(-.27f,.27f);
            float size=h*r.range(.68f,1.22f);
            if(lod||r.chance(.42f))crown(q+v*size*.29f,size*.74f,size*.76f,i%2?Herb:Evergreen,false);
            else{
                Site herbs{Monument::Reed,q,site.frame,size*1.49f,hash64(site.key+i)};
                Botany(m,herbs,lod).reeds();
            }
        }
    }
    void grow(){
        auto start=m.data.size();
        switch(site.type){
            case Monument::Fig:case Monument::Flowering:tree();break;
            case Monument::Citrus:citrus();break;
            case Monument::Reed:reeds();break;
            case Monument::Vine:curtain();break;
            case Monument::HerbBox:window();break;
            default:break;
        }
        for(size_t i=start;i<m.data.size();i++){
            auto& vertex=m.data[i];
            if(vertex.rgba.a<Evergreen||vertex.rgba.a>Apricot)continue;
            float distance=dot(vertex.pos-p,v);
            if(site.type==Monument::Vine)distance=-distance;
            float yield=ease(.024f,std::max(.23f,h*.37f),distance);
            vertex.rgba.b=u8(.5f+255.f*yield);
            vertex.rgba.a|=flexible;
        }
    }
};
} // namespace gs
