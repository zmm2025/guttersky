#pragma once
#include "interior.hpp"
namespace gs {

// All dimensions are local to the face of a rack. A bolt can be hung
// over an edge, threaded through a creel or displayed in the buying hall.
struct Textile:Interior {
    using Interior::Interior;
    Ink yarn(int n)const{
        constexpr Ink skeins[]={Hibiscus,Suncloth,SeaGlass,Enamel,Petal,Apricot,Ultramarine,Lime};
        return skeins[imod(n,8)];
    }
    void sign(){
        m.casing(at(0,0,.283f),{w+.04f,h+.037f,.58f},.614f,Bronze,site.frame);
        m.casing(at(0,0,.608f),{w-.37f,h-.38f,.133f},.421f,Cinder,site.frame);
        lettering(m,at(w*.077f,.49f,.718f),x,y,h*.361f,"SELVEDGE",Light);
        if(lod>1)return;
        lettering(m,at(w*.079f,-1.431f,.717f),x,y,.6f,"SILK MILL",Suncloth);
        // The reed symbol is present on the upper parcel shop too.
        V q=at(-w*.39f,0,.732f);
        for(int j=-1;j<=1;j++){
            V a=q+x*(.784f*j);
            m.quad(a-y*1.828f,a+x*.297f-y*.191f,a+y*1.828f,a-x*.297f+y*.191f,j?Hibiscus:Suncloth);
        }
        for(int k:{-1,1}){
            tile(1.435f+k*4.514f,-1.403f,.736f,3.716f,.067f,Bronze);
            tile(1.435f+k*4.514f,-1.562f,.739f,3.716f,.052f,Bronze);
        }
    }
    // Store the weave coordinates on the moving surface. The tabs on the
    // timber rod have zero displacement. Only the free hem catches a draft.
    void drape(V top,V u,V drop,V out,Ink color,float pleat,int nx,int ny){
        struct Corner {V q;Color tint;};
        auto knot=[&](int a,int b){
            float s=float(a)/nx,t=float(b)/ny;
            float e=cosf(7.43f*pi*s+.871f*t);
            float d=(.496f*e+.24f*sinf(12.1f*pi*s-.45f*t)+.197f*sinf(4.46f*s+3.f*t));
            float scallop=sinf(pi*s)*.113f*t;
            V pin=top+u*(s-.5f)+drop*t+out*(pleat*d)-Y*(pleat*scallop);
            Color mat=Batch::mat(color,1.f);
            mat.a|=flexible;
            mat.g=u8(.5f+255.f*s);mat.b=u8(.5f+255.f*t);
            return Corner{pin,mat};
        };
        auto panel=[&](Corner a,Corner b,Corner c){
            V n=norm(cross(b.q-a.q,c.q-a.q));
            m.data.push_back({a.q,n,a.tint});
            m.data.push_back({b.q,n,b.tint});
            m.data.push_back({c.q,n,c.tint});
            m.data.push_back({c.q,-n,c.tint});
            m.data.push_back({b.q,-n,b.tint});
            m.data.push_back({a.q,-n,a.tint});
        };
        for(int j=0;j<ny;j++){
            Corner a=knot(0,j),b=knot(0,j+1);
            for(int i=1;i<=nx;i++){
                Corner c=knot(i,j+1),d=knot(i,j);
                panel(a,b,c);panel(c,d,a);a=d;b=c;
            }
        }
    }
    void banner(){
        if(lod>2)return;
        Ink silk=Ink(unsigned(Madder)+unsigned(site.dims.y)%4);
        float pleat=std::min(1.164f,w*.097f);
        drape(p,x*w,-y*h,z,silk,pleat,lod?8:19,lod?5:11);
        m.pipe(at(-.57f*w,.07f,0),at(.57f*w,.07f,0),.161f,.161f,Bronze,lod?6:10);
        if(lod)return;
        for(int j=-3;j<=3;j++){
            float a=w*j*.154f;
            m.pipe(at(a,.164f,.075f),at(a,-.23f,.015f),.09f,.07f,Suncloth,6);
        }
        for(int side:{-1,1}){
            V q=p+x*(side*.506f*w);
            m.pipe(q,q-y*h,.048f,.047f,Suncloth,6);
            m.pipe(q-y*h,q-y*(h+.428f),.082f,.139f,Bronze,6);
        }
    }
    void skein(){
        if(lod>1)return;
        int n=std::max(3,int(w/.696f));
        m.pipe(at(-w*.505f,.053f,0),at(w*.505f,.053f,0),.105f,.105f,Bronze,8);
        for(int i=0;i<n;i++){
            float u=((i+.5f)/n-.5f)*w;
            V start=at(u,.12f,.06f);
            float height=h*rng.range(.613f,1.f);
            Ink dye=yarn(int(site.key%5)+i/2);
            int lines=lod?1:3;
            for(int k=0;k<lines;k++){
                float offset=(k-(lines-1)*.5f)*.163f;
                V tip=start+x*offset-z*(.048f*k);
                V bend=tip-y*(height*.316f)+x*.049f+z*.13f;
                V end=tip-y*height+x*(.043f*k-.036f)+z*.158f;
                float r=lod?.227f:.103f;
                m.pipe(tip,bend,r*.74f,r*1.067f,dye,5,false,.86f+.11f*k);
                m.pipe(bend,end,r*1.067f,r*.844f,dye,5,true,.829f+.119f*k);
            }
            V wrap=start-y*(height*.247f)+z*.087f;
            m.box(wrap,{.526f,.096f,.341f},i%3?Lime:Suncloth,site.frame);
        }
    }
    void rack(){
        if(lod>=2)return;
        // Wool in a creel runs over a comb. The same colour appears on a
        // spindle below and on its tension line above.
        int rolls=std::max(2,int(w/1.74f)),rows=std::max(1,int(h/2.43f));
        int n=lod?7:12;
        float spacing=w/rolls,pitch=h/rows;
        for(int j=0;j<rows;j++){
            float low=j*pitch;
            cut(0,low+.148f,.39f,w,.26f,.78f,Bronze);
            cut(0,low+pitch-.21f,.38f,w,.154f,.65f,Verdigris);
            for(int k=0;k<rolls;k++){
                V o=at((float(k+.5f)/rolls-.5f)*w,low+pitch*.47f,.566f);
                Ink cotton=yarn(int(site.key%8)+j*2+k/2);
                float r=spacing*rng.range(.26f,.376f);
                m.pipe(o-z*.579f,o+z*.322f,r,r*.97f,cotton,n);
                m.pipe(o+z*.322f,o+z*.396f,r*1.117f,r*1.117f,Bronze,n);
                m.pipe(o+z*.397f,o+z*.452f,r*.767f,r*.767f,cotton,n);
                m.pipe(o+z*.453f,o+z*.496f,.137f,.117f,Cinder,n);
                if(lod)continue;
                V tip=o+y*(.53f*pitch-.211f)-x*(spacing*.264f);
                for(int g=-1;g<=1;g++){
                    V q=o+x*(r-.03f)+z*(.198f*g);
                    m.bar(q,tip+z*(.051f*g),.026f,.026f,cotton);
                }
            }
        }
        // The brass guards sit proud of the spindle tips. Their outer
        // edge is the contact plane along the front of the cabinet.
        constexpr float guard=Site::guard;
        for(float k:{-1.f,1.f})cut((w*.5f-.072f)*k,.5f*h,.545f,.144f,h,1.09f,Fir);
        for(int j=0;j<=rows;j++){
            float y=.063f+(h-.126f)*float(j)/rows;
            cut(0,y,guard-.131f,w-.032f,.126f,.262f,Bronze);
            if(!lod)tile(0,y,guard+.003f,w-.109f,.033f,Suncloth);
        }
        for(int k=0;k<=rolls;k++){
            float u=(w-.181f)*(float(k)/rolls-.5f);
            cut(u,h*.5f,guard-.046f,.078f,h-.195f,.079f,Verdigris);
        }
        if(!lod)for(int j=0;j<rows;j++){
            for(float v:{.24f,.703f})cut(0,(j+v)*pitch,guard-.022f,w-.104f,.032f,.052f,Bronze);
        }
    }
    void shop(){
        if(lod>=2)return;
        // The cutting bench in front of this cabinet has its own solid
        // cap. Leave the front edge clear for a hand plant.
        cut(0,h*.796f,.119f,w-.18f,h*.257f,.232f,Cinder);
        const char *shops[]={"DARN","REPAIR","LOANS","PLEAT","THREAD","SPIN"};
        const bool tracing=site.dims.y>0;
        const char* label=tracing?"PROOFS":shops[(site.key/7)%6];
        Ink tint=yarn(int(site.key%7));
        lettering(m,at(-.04f,h*.801f,.252f),x,y,.532f,label,Light);
        tile(.02f,h*.683f,.258f,w-.42f,.04f,tint);
        if(tracing){
            float u=w*.433f;
            m.mapped(SwiftSilk,at(-u,h*.319f,.195f),at(u,h*.319f,.195f),
                       at(u,h*.633f,.195f),at(-u,h*.633f,.195f),.127f,.908f,.211f,.628f);
        }
        cut(0,h*.337f,.04f,w-.19f,h*.637f,.081f,Fir);
        for(int j=-1;j<=1;j++){
            V q=at(w*.308f*j,h*.345f,.089f);
            m.rect(q,x*(.149f*w),y*(.276f*h),j?SlateGlass:Verdigris);
            for(int k=0;k<3;k++)m.box(q+y*(h*(k-1)*.164f)+z*.045f,{.295f*w,.044f,.084f},Bronze,site.frame);
        }
        for(int j=0;j<6;j++){
            float u=.421f*w*(j/2.5f-1);
            V q=at(u,.272f,.392f);
            float height=h*rng.range(.273f,.47f);
            float radius=w*.054f;
            m.pipe(q,q+y*height,radius,radius,yarn(j+int(site.key%7)),9);
            m.pipe(q+y*height,q+y*(height+.149f),radius*.61f,radius*.61f,Sandstone,8);
            m.pipe(q+y*(height*.611f),q+y*(height*.622f+.085f),radius*1.031f,radius*1.031f,Lime,9);
        }
        cut(0,h-.117f,.86f,w+.019f,.235f,1.751f,Bronze);
        cut(0,h-.272f,1.519f,w-.32f,.067f,.239f,Light);
        int count=std::max(3,int(w/1.316f));
        for(int j=0;j<count;j++){
            float step=w/count;
            V q=at((j+.5f)*step-w*.5f,h-.134f,1.747f);
            drape(q,x*(step-.033f),-y*(j%3?.826f:.907f),z,Ink(Madder+unsigned(site.key%4)),.077f,6,2);
        }
    }
    // A full width silk proof and a cut from the same batch at the
    // merchant's counter. Store the print coordinates in the dye channels.
    void proof(){
        const float side=.5f*w;
        const float selvedge=side-.185f;
        m.mapped(SwiftSilk,at(-selvedge,.129f,.009f),at(selvedge,.129f,.009f),
                   at(selvedge,h-.135f,.009f),at(-selvedge,h-.135f,.009f));
        // Pass the same sheet around the take-up drum. Front and back
        // meet behind the bearing, where the next length wraps under it.
        constexpr float radius=.384f;
        // The free sheet meets the cylinder on its tangent, not at a
        // secant where the two printed surfaces would intersect.
        const float start=atan2f(-.389f,.773f)-asinf(radius/hypotf(.773f,.389f));
        auto drum=[&](float u,float a){
            a+=start;
            return at(u,h+.638f+radius*sinf(a),.398f+radius*cosf(a));
        };
        m.mapped(SwiftSilk,at(-selvedge,h-.135f,.009f),at(selvedge,h-.135f,.009f),
                   drum(selvedge,0),drum(-selvedge,0),0,1,.2f,.31f);
        int pieces=lod>1?12:lod?24:48;
        for(int j=0;j<pieces;j++){
            float lo=tau*j/pieces,hi=tau*(j+1)/pieces;
            float a=.2f-.4f*j/pieces,t=.2f-.4f*(j+1)/pieces;
            if(a<=0){a+=1;t+=1;}
            m.mapped(SwiftSilk,drum(-selvedge,lo),drum(selvedge,lo),drum(selvedge,hi),drum(-selvedge,hi),0,1,t,a);
        }
        if(lod>1)return;
        for(float s:{-1.f,1.f}){
            V q=at(s*side,h+.638f,.398f);
            V out=x*s;
            m.pipe(q-out*.186f,q+out*.063f,.419f,.419f,China,18);
            m.pipe(q-out*.172f,q-out*.137f,.457f,.457f,Bronze,18);
            m.pipe(q+out*.074f,q+out*.339f,.282f,.249f,Vermilion,15);
            m.pipe(q+out*.347f,q+out*.417f,.151f,.139f,Suncloth,9);
            cut(s*(side+.127f),h+.281f,.298f,.105f,.737f,.248f,Steel);
            if(!lod)for(int j=0;j<5;j++){
                float a=tau*j/5.f;
                V nut=q+(y*sinf(a)+z*cosf(a))*.348f+out*.048f;
                m.pipe(nut,nut+out*.05f,.04f,.036f,Bronze,6);
            }
        }
        // Pin rails and the hand wheels that tension both ends. All the
        // hardware that projects beyond the print sits above head height.
        for(float sign:{-1.f,1.f}){
            float u=sign*(side-.089f);
            cut(u,h*.49f,.023f,.168f,h*.98f,.042f,Bronze);
            tile(u,h*.497f,.05f,.037f,h*.942f,Lime);
            float v=sign<0?.068f:h-.061f;
            cut(0,v,.018f,w-.403f,.114f,.032f,Fir);
            tile(0,v,.038f,w-.659f,.032f,Suncloth);
            if(lod)continue;
            for(int k=0;k<20;k++){
                float u=lerp(-side+.366f,side-.366f,(k+.5f)/20.f);
                cut(u,v,.038f,.089f,.151f,.028f,k%5?Bronze:Steel);
            }
            V axle=at(u-sign*.091f,h-.158f,.048f);
            m.pipe(axle,axle+z*.191f,.127f,.107f,Bronze,9);
            m.band(axle+z*.208f,x,y,.237f,.044f,Vermilion,20);
            for(int k=0;k<3;k++){
                V o=axle+z*.195f;
                V ray=x*cosf(tau*k/3.f)+y*sinf(tau*k/3.f);
                m.bar(o,o+ray*.211f,.027f,.029f,Steel,1,z);
            }
        }
        if(lod)return;
        const Ink patch[]={Ultramarine,SeaGlass,Hibiscus,Suncloth,China,Cinder};
        for(int j=0;j<6;j++)tile(.5f*w-.577f-.219f*j,h-.066f,.055f,.192f,.082f,patch[j]);
    }
    void pattern(){
        if(lod>1)return;
        // The punched-card storey. Each card records a row of the weave.
        int count=std::max(1,int(h/2.213f));
        float pitch=h/count;
        cut(0,0,.19f,w,h,.38f,Cinder);
        for(int j=0;j<count;j++){
            float u=(j+.5f)*pitch-h*.5f;
            Ink k=j%6==0?Suncloth:j%2?Sandstone:Lime;
            tile(0,u,.41f,w-.23f,pitch-.163f,k,.911f);
            for(int i=0;i<8;i++){
                float v=w*((i+.5f)/8-.5f);
                int bars=lod?1:2;
                for(int n=0;n<bars;n++){
                    if(!rng.chance(.53f))continue;
                    tile(v,u+(n?1:-1)*.197f*pitch,.43f,w*.06f,.213f*pitch,Cinder);
                }
            }
        }
        for(float sign:{-1.f,1.f})cut(sign*(w*.5f-.039f),0,.451f,.192f,h,.172f,Bronze);
    }
    void pinion(){
        if(lod>1)return;
        bool right=site.dims.y>.5f;
        Ink enamel=right?Verdigris:Hibiscus;
        auto plate=[&](V at,float r,int teeth,float offset){
            int count=lod?14:28;
            m.pipe(at-z*.237f,at+z*.041f,r*.966f,r*.925f,Bronze,count);
            m.band(at+z*.055f,x,y,r*.907f,r*.077f,Suncloth,count);
            m.band(at+z*.061f,x,y,r*.809f,r*.766f,Cinder,count);
            m.pipe(at+z*.049f,at+z*.213f,r*.276f,r*.216f,Steel,12);
            m.pipe(at+z*.212f,at+z*.295f,r*.137f,r*.122f,Apricot,8);
            for(int j=0;j<teeth;j++){
                float a=offset+j*tau/teeth;
                V e=x*cosf(a)+y*sinf(a),f=cross(z,e);
                if(!lod)m.box(at+e*(.992f*r),{.114f*r,3.132f*r/teeth,.127f},Bronze,{e,f,z});
                if(j%4==0)m.bar(at+z*.101f+e*(.2f*r),at+z*.101f+e*(.858f*r),.069f*r,.084f,enamel,1,z);
            }
        };
        cut(0,h*.5f,.072f,w-.2f,h,.211f,Cinder);
        tile(0,h*.5f,.187f,w-.458f,h-.257f,Verdigris,.624f);
        cut(0,4.718f,.322f,w-.386f,1.457f,.318f,enamel);
        tile(0,4.713f,.484f,w-.574f,1.313f,Cinder);
        lettering(m,at(0,4.728f,.508f),x,y,right?.615f:.683f,right?"WINDING":"CARD ROOM",Light);
        float side=right?-1.f:1.f;
        plate(at(side*.916f,1.961f,.469f),1.701f,28,.127f);
        plate(at(-side*1.688f,2.621f,.45f),.929f,16,.033f);
        plate(at(-side*1.311f,.996f,.426f),.672f,12,.184f);
        if(lod)return;
        for(int k=0;k<5;k++){
            float a=(k+.5f)*.19f;
            tile(-side*2.443f,.503f+a,.268f,.69f,.081f,k==3?Light:Bronze);
        }
        for(int k:{1,-1}){
            m.pipe(at(k*2.891f,0,.371f),at(k*2.891f,h,.371f),.054f,.054f,Apricot,6);
            tile(k*2.873f,4.737f,.516f,.063f,.772f,Suncloth);
        }
    }
    void jacquard(){
        if(lod>1)return;
        int n=lod?20:44;
        int tone=int(site.key%6);
        Ink selvedge=yarn(tone);
        for(float side:{-1.f,1.f}){
            cut(3.329f*side,2.817f,.401f,.46f,4.71f,.81f,Verdigris);
            tile(3.329f*side,2.819f,.824f,.111f,4.13f,Suncloth);
        }
        for(float v:{.947f,4.661f}){
            V hub=at(0,v,.366f);
            m.pipe(hub-x*3.17f,hub+x*3.17f,.173f,.173f,Bronze,9);
            m.pipe(hub-x*2.726f,hub+x*2.726f,.34f,.34f,selvedge,lod?8:14);
            for(float sign:{-1.f,1.f}){
                V q=hub+x*(sign*2.837f);
                m.pipe(q-x*.08f,q+x*.081f,.399f,.399f,Suncloth,10);
            }
        }
        tile(0,1.439f,.69f,5.44f,1.112f,selvedge);
        for(int k=0;k<9;k++){
            V c=at((k-4)*.6f,1.596f,.701f);
            m.quad(c-x*.217f,c-y*.288f,c+x*.217f,c+y*.288f,k%2?Lime:Suncloth);
        }
        for(int i=0;i<n;i++){
            float u=(float(i+.5f)/n-.5f);
            Ink colour=i%4==2?selvedge:i%4==3?Lime:Suncloth;
            V top=at(u*5.414f,4.681f,.697f);
            V last=at(u*4.977f,2.101f,i%2?.457f:.637f);
            V rib=x*(1.35f/n);
            m.quad(last-rib,last+rib,top+rib,top-rib,colour);
            if(!lod)tile(u*5.73f,3.613f,.876f,.051f,.257f,i%3?Steel:Apricot);
        }
        cut(0,3.742f,.768f,6.213f,.122f,.199f,Bronze);
        cut(0,1.989f,.728f,6.221f,.124f,.27f,Steel);
        cut(0,2.712f,.713f,6.238f,.091f,.256f,Verdigris);
    }
    void dryingBed(){
        // The heat screens are held on the frames by short leather
        // straps. Indicate the bays with a swatch of the dye in use.
        V d=site.dims;
        int j=int(h);
        for(float side:{-1.f,1.f}){
            V delta=X*(side*2.217f);
            V a=p+delta,b=a+d;
            if(!lod)for(int k=0;k<6;k++){
                V eye=lerp(a,b,(k+.5f)/6.f);
                float drop=.1f+(.204f*d.z)*((k+.5f)/6.f)*(1.f-(k+.5f)/6.f);
                m.bar(eye-Y*drop,eye+Y*.092f,.094f,.099f,Fir,1,Z);
                m.pipe(eye+X*.072f,eye-X*.079f,.101f,.1f,Bronze,8);
            }
            if(j%2==(side>0)){
                V cloth=lerp(a,b,.5f)+X*side*.164f;
                drape(cloth,d*.93f,-Y*(side>0?1.537f:3.196f),side*X,Ink(Madder+(3+j)%4),.128f,lod?7:18,lod?4:8);
            }
        }
        for(int s:{-1,1}){
            V c=p+X*(s*1.48f);
            m.bar(c,c-Y*.377f,.079f,.087f,Bronze,1,Z);
        }
    }
    void servicePlate(){
        const auto name=MillLabel(int(site.dims.y));
        const char* caption="";
        Ink color=Suncloth;
        switch(name){
            case MillLabel::Rise:caption="ROOF LIFT";break;
            case MillLabel::Dock:caption="DOCK LIFT";break;
            case MillLabel::Stairs:caption="LOFT STAIR";color=SeaGlass;break;
            case MillLabel::Packing:caption="PACKING";color=Hibiscus;break;
            case MillLabel::Pattern:caption="PATTERNS";color=Hibiscus;break;
            case MillLabel::Air:caption="AIR BANK";color=Apricot;break;
        }
        tile(0,0,.017f,w-.047f,h-.057f,Verdigris);
        tile(.089f*w,0,.028f,.792f*w,h*.868f,Cinder);
        tile(-w*.398f,0,.032f,w*.167f,h*.83f,color);
        if(lod>1)return;
        float size=std::min(h*.423f,w*.91f/float(std::strlen(caption)));
        lettering(m,at(w*.089f,.013f,.052f),x,y,size,caption,Light);
        if(name==MillLabel::Rise||name==MillLabel::Dock||name==MillLabel::Stairs){
            float dir=name==MillLabel::Dock?-1.f:1.f;
            for(float k:{1.f,-1.f})arrow(m,at(-w*.398f,k*h*.14f,.06f),x*dir,y*dir,w*.058f,Cinder);
        }else for(int i=-1;i<2;i++){
            V top=at(-w*.398f+i*.041f*w,0,.058f);
            m.quad(top-y*h*.279f,top+x*w*.014f,top+y*h*.279f,top-x*w*.014f,Cinder);
        }
        if(!lod)for(float k:{1.f,-1.f})for(float end:{1.f,-1.f})
            tile(k*(w*.5f-.067f),end*(h*.5f-.079f),.06f,.037f,.036f,Zinc);
    }
    void decorate(){
        switch(site.type){
            case Monument::Selvedge:sign();break;
            case Monument::ServicePlate:servicePlate();break;
            case Monument::Proof:proof();break;
            case Monument::DryingBed:dryingBed();break;
            case Monument::Skein:skein();break;
            case Monument::Banner:banner();break;
            case Monument::WeaveShop:shop();break;
            case Monument::Creel:rack();break;
            case Monument::Jacquard:jacquard();break;
            case Monument::Pinion:pinion();break;
            case Monument::Pattern:pattern();break;
            default:break;
        }
    }
};
} // namespace gs
