#pragma once
#include "geometry.hpp"
namespace gs {
struct Air {
    Batch &m;
    float t;
    void fleck(V p,V axis,float length,float width,Ink ink,V eye){
        V right=norm(cross(axis,eye-p),X)*width;
        m.quad(p-right,p+right,p+right+axis*length,p-right+axis*length,ink);
        m.quad(p-right+axis*length,p+right+axis*length,p+right,p-right,ink);
    }
    void zone(Field f,V eye){
        V vertical=f.axis;
        V tangent=norm(reject(fabsf(vertical.x)>.8f?Z:X,vertical));
        V across=cross(tangent,vertical);
        const bool wind=!f.type;
        const int count=wind?67:68;
        {
            V center=f.at-vertical*.121f;
            for(int j=0;j<10;j++){
                float angle=t*(wind?5.33f:1.81f)+j*tau/10;
                V a=tangent*cosf(angle)-across*sinf(angle),b=cross(vertical,a);
                m.quad(center+a*.29f-b*.11f,center+a*(f.radius*.78f)-b*.13f,
                    center+a*(f.radius*.77f)+b*.57f,center+a*.38f+b*.09f,j%3?Steel:Yellow);
            }
            m.pipe(center-vertical*.036f,center+vertical*.074f,.43f,.36f,Deep,12);
            m.band(center+vertical*.08f,tangent,-across,.28f,.062f,Ice,16);
        }
        Rng rnd{4712};
        float span=wind?f.height:std::min(f.height,7.2f);
        float rate=wind?13.4f:.43f;
        for(int i=0;i<count;i++){
            float d=f.radius*rnd.range(.64f,1.03f);
            float a=i*tau/count+(wind?.32f:.046f)*t;
            float h=fmodf(rnd.range(.05f,span)+t*rate*rnd.range(.62f,1.32f),span);
            float w=rnd.range(1,2.8f)*ease(0,1,h)*ease(span,span-1,h);
            V along=tangent*cosf(a)+across*sinf(a);
            V p=f.at+vertical*h+along*d;
            V dir=norm(vertical+cross(along,vertical)*(wind?.17f:.46f));
            if(wind)fleck(p,dir,.26f*w,.011f*w,i%4?Ice:Light,eye);
            else{
                float angle=rnd.range(-1,1)+t*rnd.range(-.63f,.57f);
                float s=.048f*w;
                m.box(p,{s*.38f,s*.78f,s*.34f},i%5==0?Light:Ice,Basis::along(along).turn(along,angle));
            }
        }
        if(!wind){
            for(int i=0;i<18;i++){
                float start=(i+.1f)*tau/18;
                V q=f.at+vertical*.054f;
                float a=i%2?.078f:.183f;
                m.band(q,tangent,-across,f.radius,.057f,Ice,4,start,a);
                m.band(q,tangent,across,f.radius,.057f,Ice,4,-start-a,a);
            }
        }
    }
    void spray(const Placed<Enclosure>& room,V eye,float scale){
        V base=room.outlet;
        base.y=room.center.y-room.half.y+.39f;
        V sight=room.pose.local(eye)-base;
        float rise=room.outlet.y-base.y;
        if(len2(reject(sight,Y))>sq(42.f)||sight.y>rise+9.f)return;
        Rng dice{61389};
        for(int j=0;j<int(136*scale);j++){
            float a=dice.uniform()*tau;
            float step=t*dice.range(.61f,1.17f)+dice.uniform();
            float u=step-floorf(step);
            float strength=ease(0,.12f,u)*ease(1.f,.7f,u);
            V dir=X*cosf(a)+Z*sinf(a);
            float r=room.radius+dice.range(-1.21f,.34f);
            V q=dir*r,v=-Y;
            float length,width;
            if(j%3){
                // Spray drifts outwards and falls back into the basin.
                float spread=dice.range(.8f,3.71f);
                float h=dice.range(.43f,2.98f);
                q+=dir*(spread*u)+Y*(4*h*u*(1.f-u));
                v=norm(dir*spread+Y*(4*h*(1.f-2.f*u)));
                length=.097f;width=.026f;
            }else{
                q.y=rise*(1.f-u*u);
                length=.76f;width=.019f;
            }
            float fade=ease(43.f,19.f,len(q-sight))*strength;
            if(fade>.038f)fleck(room.pose.point(base+q),room.pose.b*v,length*fade,width*fade,
                               j%5?SeaGlass:Ice,eye);
        }
    }
    void air(V eye,Cell base,int ward,float scale,const City& city){
        for(const auto& room:city.halls)if(room.radius>0)spray(room,eye,scale);
        bool wet=ward==3;
        bool ember=ward==1||ward==4;
        int n=int(scale*(wet?440:153));
        float range=wet?23.f:35.f;
        Rng rnd{8237};
        V space=offset({base.x%91,base.y%91,base.z%91});
        V c=eye+space;
        auto cycle=[&](float p){
            return p-floorf(p/(range*2)+.5f)*(range*2);
        };
        for(int i=0;i<n;i++){
            float v=rnd.range(.74f,1.23f);
            V dir=wet?V{.41f,-1,.16f}:V{1,ember?.7f:-.27f,.2f};
            V q=V{rnd.range(-range,range),rnd.range(-range,range),rnd.range(-range,range)}+dir*(v*t*(wet?11.f:1.42f))-c;
            V d=V{cycle(q.x),cycle(q.y),cycle(q.z)};
            if(len2(d)<1.f||len2(d)>sq(range))continue;
            float s=ease(range,range*.56f,len(d))*v;
            // Weather stays outside the roof. Only a little lint and
            // dust remain suspended in the still air of a large hall.
            if(!city.halls.empty()){
                s*=1.f-(wet?1.f:.82f)*city.cover(eye+d);
                if(s<.04f)continue;
            }
            float size=wet?.25f:.08f;
            if(!wet)dir.y+=.47f*sinf(t*v+i);
            Ink k=wet?Glass:ember?(i%2?Yellow:Coral):i%3?Light:Slate;
            fleck(eye+d,dir,size*s,(wet?.006f:.012f)*s,k,eye);
        }
    }
};
} // namespace gs
