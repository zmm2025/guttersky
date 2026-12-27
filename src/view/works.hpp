#pragma once
#include "architecture.hpp"

namespace gs {
struct Foundry {
    Batch& m;
    Hauler h;
    double t;
    V p;
    Rng r;
    float a,b;
    Ink shell,paint;
    int lod;
    Foundry(Batch& batch,Hauler route,double clock,float dist):m(batch),h(route),t(clock),
        p(h.at(t)),r{h.key},a(h.width()),b(h.length()),shell(r.chance(.74f)?Chalk:Slate),
        paint(r.chance(.56f)?Vermilion:Yellow),lod(dist<58?0:dist<105?1:2){}
    void pivot(V q,V axis,float radius,Ink ink){
        float depth=radius*.82f;
        m.pipe(q-axis*depth,q+axis*depth,radius,radius,Carbon,9);
        if(lod>0)return;
        for(float side:{1.f,-1.f}){
            V d=axis*side;
            V base=q+d*(depth*.95f);
            m.pipe(base,base+d*(radius*.26f),radius*.81f,radius*.66f,ink,8);
            m.pipe(base+d*(radius*.23f),base+d*(radius*.39f),radius*.43f,radius*.36f,Deep,8);
            m.pipe(base+d*(radius*.37f),base+d*(radius*.431f),radius*.29f,radius*.25f,Steel,6);
        }
    }
    void piston(V a,V b,float w){
        V dir=norm(b-a);
        V sleeve=lerp(a,b,.58f);
        m.pipe(a,sleeve,w,w*.92f,Deep,7);
        m.pipe(sleeve-dir*w*.52f,sleeve+dir*w*.41f,w*1.09f,w,paint,7);
        m.pipe(sleeve,b,w*.57f,w*.57f,Steel,7);
    }
    void leg(float s,int j){
        auto foot=h.foot(t,j,s);
        auto [socket,knee,ankle]=h.linkage(t,j,s);
        V f=norm(ankle-knee);
        if(lod>1){
            m.bar(socket,knee,1.38f,1.51f,Deep);
            m.bar(knee,ankle,.94f,1.1f,Slate);
            m.box(ankle,{2.34f,1.23f,2.8f},Carbon);
            return;
        }
        m.casing(foot.p+Y*.4f,{2.37f,.78f,2.99f},.24f,Carbon);
        m.box(foot.p+Y*.166f,{2.45f,.176f,3.18f},foot.planted?Slate:Yellow);
        m.box(foot.p+Y*.75f,{1.98f,.24f,2.65f},shell);
        V hip=lerp(socket,knee,.26f);
        m.bar(socket,knee,1.43f,1.31f,Deep,1,Z);
        m.bar(hip,lerp(socket,knee,.85f),1.85f,1.64f,paint,1,Z);
        m.bar(knee,lerp(knee,ankle,.86f),1.02f,.92f,Carbon,1,Z);
        m.bar(knee+f*.8f,lerp(knee,ankle,.67f),1.36f,1.27f,shell,1,Z);
        m.bar(lerp(knee,ankle,.61f),lerp(knee,ankle,.66f),1.43f,1.32f,paint,1,Z);
        m.bar(lerp(knee,ankle,.83f),ankle,1.18f,1.06f,DarkPlate,1,Z);
        pivot(knee,Z,1.07f,Steel);
        if(lod>0)return;
        pivot(socket,Z,1.12f,paint);pivot(ankle+Y*.49f,Z,.79f,Steel);
        V flank=norm(reject(X*s,f),X*s);
        V shin=lerp(knee,ankle,.2f);
        for(float side:{1.f,-1.f}){
            V small=Z*side*.61f;
            piston(hip+small-Y*.42f,shin+small-flank*.55f,.204f);
            V offset=small-X*s*.51f;
            piston(knee+offset,ankle+offset+Y*.65f,.17f);
            m.cable(socket+small,knee+small*1.44f,r.range(1.25f,2.08f),.096f,Carbon,5);
            if(side>0)for(int k=0;k<3;k++){
                V q=foot.p+X*(s*1.176f)+Z*((k-1)*.42f)+Y*.49f;
                m.box(q,{.07f,.17f,.3f},k<2?Yellow:Light);
            }
        }
        for(int i=0;i<4;i++){
            V q=lerp(knee,ankle,.18f+i*.045f)+flank*.689f;
            m.bar(q-Z*.47f,q+Z*.47f,.16f,.096f,DarkPlate,1,f);
        }
        m.bar(lerp(knee,ankle,.4f)+flank*.697f,lerp(knee,ankle,.56f)+flank*.697f,.18f,.12f,Yellow,1,Z);
    }
    void visor(float side){
        V n=Z*side;
        V c=p+n*(b*.87f)-Y*3.79f;
        V x=X*side;
        float rot=.17f*sinf(float(t)*.79f+side*1.7f);
        Basis look=Basis{x,Y,n}.turn(Y,rot);
        m.casing(c,{a*1.32f,3.82f,1.67f},.78f,Deep);
        m.casing(c+Y*.472f+n*.71f,{a*1.21f,2.43f,.71f},.42f,shell);
        m.casing(c+Y*.24f+n*1.11f,{a*1.12f,1.18f,.25f},.29f,Black);
        m.box(c+Y*.24f+n*1.251f,{a*.86f,.15f,.084f},Coral);
        V socket=c+n*1.25f+Y*.25f+x*(sinf(float(t)*.79f+side*1.7f)*a*.27f);
        m.pipe(socket,socket+look.z*.34f,.61f,.53f,Carbon,10);
        m.pipe(socket+look.z*.32f,socket+look.z*.42f,.47f,.34f,Yellow,10);
        m.pipe(socket+look.z*.39f,socket+look.z*.47f,.32f,.31f,Light,10);
        if(lod>0)return;
        for(float s:{-1.f,1.f}){
            V q=c+x*(s*a*.581f)-Y*.353f;
            m.casing(q,{.86f,2.73f,2.04f},.23f,paint);
            m.box(q+n*1.04f-Y*.21f,{.43f,1.12f,.083f},Deep);
            m.box(q+n*1.102f-Y*.21f,{.18f,1.02f,.06f},Ice);
            for(int j=0;j<2;j++){
                V head=q+x*(s*(.42f+.29f*j));
                m.cable(head,head-n*4.1f+Y*1.45f,2.f+.87f*j,.15f,Carbon,7);
            }
        }
        for(int j=0;j<11;j++){
            V q=c+x*((j-5)*.28f)-Y*1.07f+n*.74f;
            m.bar(q,q-Y*.82f+n*.45f,.141f,.36f,Steel);
        }
    }
    void transfer(){
        float fraction=h.charge(t);
        float reach=h.working(t);
        V tank=p+V{a+.17f,-3.98f,0};
        V station=h.connector(t);
        V plug=lerp(station,tank,reach);
        m.pipe(tank-X*1.14f,tank+X*.15f,1.43f,1.36f,Deep,16);
        m.pipe(tank+X*.154f,tank+X*.32f,1.13f,1.06f,Steel,16);
        m.pipe(tank+X*.318f,tank+X*.35f,.78f,.78f,Black,14);
        m.band(tank+X*.358f,Y,Z,.71f,.092f,fraction>.4f?Coral:Ice,16);
        if(reach>.005f){
            V dir=norm(plug-station,-X);
            m.pipe(station,plug-dir*std::min(.04f,.31f*len(station-plug)),1.02f,.77f,DarkPlate,14);
            for(int i=1;i<=6;++i){
                V q=lerp(station,plug,i/7.f);
                float radius=1.04f-i*.031f;
                m.pipe(q-dir*.038f,q+dir*.038f,radius,radius,i==4?Yellow:Steel,12);
            }
            m.pipe(plug-dir*.25f,plug,1.046f,1.036f,paint,16);
        }
        if(lod==0){
            for(int i=0;i<12;i++){
                float t=float(i)*tau/12.f;
                V normal=Y*cosf(t)+Z*sinf(t);
                V q=tank+normal*1.15f+X*.34f;
                m.bar(q,q+normal*.21f,.13f,.126f,reach>.87f?Light:Yellow,1,X);
            }
            // The cargo temperature is visible on both flanks and the deck.
            for(float s:{-1.f,1.f}){
                V q=p+X*(s*(a+1.454f))-Y*2.14f;
                m.box(q-X*(s*.097f),{.121f,.368f,6.013f},Black);
                for(int i=0;i<11;i++){
                    V at=q+Z*((i-5)*.54f);
                    m.box(at,{.15f,.28f,.41f},fraction*11>i?Coral:Deep);
                }
            }
            float mist=4*reach*(1-reach);
            if(mist>.02f){
                for(int i=0;i<18;i++){
                    float k=fmodf(float(fmod(t,12.))*2.8f+i*.441f,1.f);
                    V d=norm(V{-.32f+sinf(i*3.81f),.7f+k,cosf(i*1.32f)});
                    V q=plug+d*(1.04f+k*1.74f);
                    float radius=.109f*mist*(1-k);
                    m.bar(q,q+d*radius*6,radius,radius,i%3==0?Light:Chalk);
                }
            }
        }
    }
    void roof(){
        V deck=p+Y*.021f;
        V booth=p+V{1.46f,1.02f,1.96f};
        float inset=std::min(1.f,(a-.83f)/3.27f);
        for(float k:{1.f,-1.f}){
            V edge=deck+X*(k*(a-.25f));
            m.rect(edge,X*.18f,-Z*(b-.09f),Yellow);
            m.rect(edge-X*(k*.39f),X*.043f,-Z*(b-.09f),Carbon);
            {
                V q=deck+Z*k*(b-.35f);
                m.rect(q,X*(a-.72f),-Z*.23f,Carbon);
                for(int i=-int((a-.95f)/.42f);i<=int((a-.95f)/.42f);i++)
                    m.rect(q+Y*.004f+X*(i*.42f),X*.085f,-Z*.216f+X*.124f,Yellow);
            }
            V q=booth+Z*(2.797f*k);
            m.rect(q+Y*.13f,X*(k*1.06f),Y*.61f,Carbon);
            m.rect(q+Y*.53f+Z*(k*.01f),X*(k*.79f),Y*.07f,Light);
            V face=booth+X*(1.273f*k);
            m.rect(face,-Z*(k*2.46f),Y*.74f,Carbon);
            for(int i=0;i<8;i++){
                V p=face+X*(.009f*k)+Z*(i*.56f-1.96f);
                m.rect(p,-Z*(k*.221f),Y*.62f,i%3?Glass:Deep);
            }
            m.box(booth+Y*.9f+X*k*1.27f,{.14f,.14f,5.56f},Yellow);
            V x=deck+Z*(k*(b-1.28f))-X*(1.63f*inset);
            m.rect(x,X*(1.64f*inset),-Z*.49f,Deep);
            for(int j=-7;j<=7;j++)
                m.rect(x+X*(j*.21f*inset)+Y*.008f,X*.038f,-Z*.44f,Steel);
        }
        m.rect(deck+V{-1.74f*inset,0,0},X*(1.27f*inset),-Z*2.28f,Slate);
        V gauge=booth-X*1.291f+Y*.335f;
        m.rect(gauge,Z*.9f,Y*.226f,Carbon);
        for(int j=0;j<8;j++)m.rect(gauge-X*.011f+Z*(.204f*(j-3.5f)),Z*.082f,Y*.15f,h.charge(t)*8>j?Coral:Steel);
        int code=int(h.key%89+10);
        for(int i=0;i<2;i++)
            numeral(m,deck+V{(-2.32f+1.16f*i)*inset,.003f,0},X,-Z,1.5f*inset,i?code%10:code/10,China);
        for(int i=0;i<4;i++){
            V q=deck+V{-1.72f*inset,.01f,-1.85f+i*.205f};
            m.rect(q,X*(.97f*inset),-Z*.046f,i%2?Carbon:Light);
        }
    }
    void bake(){
        int i=0;
        h.solidParts(t,t,[&](Solid s){
            if(i==0)m.box(s.c,s.r*2,Metal);
            else if(i==1)m.casing(s.c,s.r*2,.91f,DarkPlate);
            else if(i==2)m.box(s.c,s.r*2,paint);
            else if(i==3)m.box(s.c,s.r*2,Steel);
            else m.casing(s.c,s.r*2,.29f,Carbon);
            i++;
        });
        for(float side:{-1.f,1.f}){
            for(int j=0;j<h.legs;j++)leg(side,j);
            V blade=p-Y*.77f+X*(side*a);
            m.box(blade,{.096f,1.38f,2*b+.061f},paint);
            m.box(blade+X*side*.061f,{.087f,.183f,2*b-.078f},Yellow);
            if(lod>1)continue;
            visor(side);
            for(int j=0;j<9;j++){
                V q=blade+Z*((j-4)*b*.216f);
                m.box(q+X*(side*.08f),{.24f,1.48f,.37f},Deep);
                m.box(q+X*(side*.23f),{.095f,.32f,.24f},Light);
                m.box(q+X*(side*1.25f)-Y*1.53f,{.19f,.53f,.62f},j%2?Steel:Yellow);
                if(!lod){
                    // The hip caps swing beside this bank of inspection
                    // lights. Leave each bearing a clear bay on short hulls.
                    bool clear=true;
                    for(int leg=0;leg<h.legs;leg++){
                        float axle=b*1.55f*(float(leg)/(h.legs-1)-.5f);
                        if(fabsf(axle-(q.z-p.z))<1.36f)clear=false;
                    }
                    if(!clear)continue;
                    V g=q-X*(side*.46f)-Y*4;
                    m.box(g,{.55f,2.1f,.84f},j%2?Black:Carbon);
                    m.box(g+X*side*.34f,{.18f,1.7f,.32f},Coral);
                    m.pipe(g-Y*.7f,g-Y*(2.6f+r.range(0,2)),.17f,.33f,Steel,6);
                }
            }
            if(!lod)for(int k=0;k<4;k++){
                V q=p-Y*(6.22f+.28f*k)+X*(side*(1.48f-.22f*k));
                m.cable(q+Z*(b*.76f),q-Z*(b*.76f),1.5f+r.range(.5f,4.5f),.22f,Carbon);
            }
        }
        if(lod<2){roof();transfer();}
    }
};
// Inspection units read seam alignment on their own circuit.
struct Survey {
    Batch& m;
    void draw(Scout s,double t,V eye){
        auto pose=s.at(t);
        V p=pose.p;
        float scan=pose.scan;
        float d=len(eye-p);
        if(d>87.f)return;
        float a=s.size;
        Rng rng{s.key};
        Basis frame=pose.frame();
        V u=frame.x,v=frame.y,f=frame.z;
        Ink plate=rng.chance(.4f)?Yellow:Chalk;
        Ink trim=rng.chance()?Vermilion:Yellow;
        V center=p+v*.13f*a;
        if(d>44){
            m.box(center,V{.65f,.64f,1.02f}*a,plate,frame);
            m.box(p,V{1.87f,.132f,.48f}*a,Carbon,frame);
            m.box(center+f*(.54f*a),V{.28f,.16f,.07f}*a,Light,frame);
            return;
        }
        m.casing(center,V{.81f,.68f,.94f}*a,.21f*a,Carbon,frame);
        m.casing(center-f*.119f*a,V{.86f,.74f,.48f}*a,.16f*a,plate,frame);
        m.casing(center+f*.161f*a,V{.807f,.691f,.12f}*a,.16f*a,trim,frame);
        m.box(center+v*.32f*a-f*.26f*a,V{.42f,.166f,.58f}*a,Slate,frame);
        V lens=center+f*(.41f*a)+v*(.036f*a);
        m.pipe(lens,lens+f*.136f*a,.28f*a,.223f*a,Steel,10);
        m.pipe(lens+f*.12f*a,lens+f*.197f*a,.219f*a,.178f*a,Black,10);
        m.pipe(lens+f*.191f*a,lens+f*.206f*a,.146f*a,.142f*a,Ice,10);
        m.band(lens+f*.211f*a,u,v,.127f*a,.035f*a,Deep,12,1.44f+float(t),4.76f);
        m.box(lens+f*.221f*a,V{.078f,.026f,.011f}*a,scan>.67f?Light:China,frame);
        if(scan>.1f){
            V across=norm(reject(s.to-s.from,Y));
            V beam=cross(Y,across);
            m.rect(pose.look,across*.021f,beam*(.34f*scan),Ice);
            float phase=float(fmod(t*1.76,tau));
            for(int i=0;i<2;i++)m.band(pose.look+Y*.014f,across,beam,.173f*scan,.023f,
                                        Ice,11,phase+pi*i,2.19f);
        }
        for(float k:{-1.f,1.f}){
            V pivot=center+u*(k*.39f*a)-f*(.12f*a);
            auto [hub,wing]=s.wing(pose,frame,k,t);
            m.bar(pivot,hub,.145f*a,.142f*a,Deep,1,f);
            m.pipe(hub-v*a*.11f,hub+v*a*.12f,.38f*a,.337f*a,DarkPlate,9);
            m.casing(hub,V{.63f,.33f,1.04f}*a,.115f*a,plate,wing);
            m.casing(hub-f*a*.39f,V{.671f,.383f,.24f}*a,.09f*a,trim,wing);
            m.box(hub+f*a*.54f,V{.33f,.095f,.087f}*a,k<0?Light:Coral,wing);
            if(d>22)continue;
            m.pipe(hub-v*.16f*a,hub-v*.26f*a,.242f*a,.213f*a,Carbon,8);
            m.pipe(hub-v*.25f*a,hub-v*.273f*a,.195f*a,.182f*a,Ice,8);
            for(int j=0;j<5;j++){
                V q=hub+wing.y*.172f*a+f*((j*.109f-.17f)*a);
                m.box(q,V{.37f,.035f,.056f}*a,Deep,wing);
            }
            V shoulder=center-v*.29f*a+u*(k*.24f*a);
            V hand=shoulder+f*((.28f+.24f*scan)*a)-v*((.26f+.22f*scan)*a)+u*(k*(.18f-.14f*scan)*a);
            V joint=hinge(shoulder,hand,u*k*.8f-f*.6f-v,.44f*a,.416f*a);
            m.pipe(shoulder,joint,.061f*a,.054f*a,Steel,7);
            m.bar(joint,hand,.086f*a,.084f*a,trim);
            m.pipe(joint-u*.12f*a,joint+u*.12f*a,.094f*a,.092f*a,Carbon,8);
            m.cable(shoulder,hand,.226f*a,.034f*a,Carbon,6);
            for(float j:{-1.f,1.f}){
                V end=hand+f*.168f*a-u*k*.112f*a+u*.078f*a*j;
                m.bar(hand,end,.035f*a,.045f*a,Deep);
                m.bar(end,end-v*(.084f*a),.024f*a,.027f*a,Ice);
            }
            V whisker=center+u*(k*.26f*a)+v*(.33f*a)-f*(.165f*a);
            V tip=whisker+v*rng.range(.33f,.65f)*a-f*(.24f*a);
            m.bar(whisker,tip,.022f*a,.028f*a,Steel);
            m.box(tip,V{.048f,.078f,.048f}*a,Coral,frame);
        }
    }
};
} // namespace gs
