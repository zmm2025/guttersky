#pragma once
namespace gs {

// Occupy the strip between the two fire walks. The usable width comes from
// the stair survey, so a narrow wing gets the same clear route as a wide one.
struct RoofYard {
    Fabric& b;
    V foot;
    float half;
    int use;
    using F=Finish;
    V p(float x,float y,float z)const{return foot+b.faces*V{x,y,z};}
    void part(float x,float y,float z,float w,float h,float d,F skin){
        b.clad(p(x,y,z),{w,h,d},skin,b.faces);
    }
    void cap(float z,float base,float width,float depth,F skin){
        part(0,base,z,width,.206f,depth,skin);
        if(b.broad())return;
        for(int i:{-1,1})
            part(i*(width*.5f-.041f),base+.132f,z,.118f,.146f,depth+.131f,F::Copper);
    }
    void plaquette(float z,float y,float wide,int kind){
        if(b.broad())return;
        float side=sign(z);
        V pin=p(0,y,z);
        b.clad(pin,{wide,.833f,.126f},F::CastIron,b.faces);
        b.trim(Monument::CourtSign,p(0,y,z+side*.066f),Basis::along(b.along*side),.819f,
               {wide-.026f,float(kind)});
    }
    void bed(float z,float depth,bool grown){
        V seat=p(0,0,z);
        b.trough(seat,half*1.81f,depth,.54f,b.faces,0,b.broad()?0:.58f);
        if(grown&&b.level<3){
            b.tree(seat+Y*.54f,4.26f+half*.444f,use==0,b.faces);
        }
        if(!b.broad())for(int k:{-1,1}){
            part(k*half*.898f,.49f,z,.106f,.105f,depth+.085f,F::Fired);
            part(k*half*.756f,.093f,z+depth*.51f,.126f,.273f,.113f,F::Copper);
        }
    }
    void orchard(){
        bed(-7.319f,3.39f,true);
        bed(7.319f,3.39f,true);
        // Rainwater from the pergola feeds the two citrus beds.
        for(float s:{-1.f,1.f}){
            part(s*half*.842f,2.816f,0,.244f,.251f,9.13f,F::Wood);
            for(float k:{-1.f,1.f})part(s*half*.842f,0,k*4.429f,.21f,2.816f,.226f,F::StoneCap);
            b.tube(p(s*half*.842f,2.955f,-4.361f),p(s*half*.842f,2.955f,4.361f),.124f,Kind::Pipe,Steam);
            if(!b.broad())for(float k:{-1.f,1.f}){
                V f=p(s*half*.842f,.074f,k*4.31f);
                b.tube(f,f+Y*2.864f,.12f,Kind::Pipe,Steam);
                b.tube(f,f+b.along*(k*1.354f),.12f,Kind::Pipe,Steam);
            }
            plaquette(s*4.58f,2.433f,std::min(3.41f,half*1.75f),0);
        }
        for(int i=0;i<7;i++){
            float z=i*1.476f-4.428f;
            part(0,3.056f,z,half*2.04f,.217f,.193f,F::Wood);
            if(i==6||b.broad())continue;
            part(0,3.278f,z+.738f,half*1.93f,.083f,1.296f,i%2?F::OchreCanvas:F::GreenCanvas);
            if(i%2==0)b.prop(Monument::Vine,p(half*.95f,3.338f,z+.736f),
                              Basis::along(b.axis),1.337f,{1.321f,0,0});
        }
        for(float s:{-1.f,1.f})b.trough(p(0,0,s*2.487f),half*1.49f,2.841f,.732f,b.faces,0,b.broad()?0:1.14f);
    }
    void laundry(){
        // An open drying loft on a frame of four double posts. Cloth
        // moves independently of the posts and takes the runner's wake.
        for(float s:{-1.f,1.f}){
            for(int i=0;i<4;i++)part(s*(half-.166f),0,-6.9f+i*4.6f,.184f,4.282f,.268f,F::CastIron);
            part(s*(half-.166f),3.854f,0,.254f,.34f,14.46f,F::Fired);
            if(!b.broad())for(int i=0;i<3;i++){
                V origin=p(s*(half-.166f),.063f,-4.6f+i*4.6f);
                b.prop(Monument::Drying,origin,Basis::along(b.axis*s),3.354f,{4.673f,0,0});
            }
            plaquette(s*6.946f,2.99f,half*1.88f,1);
            part(0,3.799f,s*6.946f,half*1.934f,.326f,.311f,F::Copper);
            part(0,0,s*8.193f,half*1.487f,.784f,1.338f,F::Tile);
            part(0,.784f,s*8.193f,half*1.563f,.159f,1.434f,F::Terrazzo);
            if(!b.broad()){
                part(0,.943f,s*8.193f,half*1.341f,.037f,1.017f,F::Glazed);
                for(float k:{-1.f,1.f}){
                    V foot=p(k*half*.55f,.95f,s*7.589f);
                    b.tube(foot,foot+Y*.463f,.053f,Kind::Pipe,Steam);
                    b.tube(foot+Y*.462f,foot+Y*.462f+b.along*(s*.451f),.053f,Kind::Pipe,Steam);
                }
            }
        }
        for(float k:{-1.f,1.f}){
            V a=p(k*(half+.26f),4.16f,0),c=p(0,5.143f,0);
            b.bar(a,c,14.773f,.164f,Kind::Cladding,unsigned(k>0?F::Skylight:F::Zinc));
            if(!b.broad())for(int i=-3;i<=3;i++){
                V edge=b.along*(i*2.376f);
                b.bar(a+edge,c+edge,.134f,.261f,Kind::Girder,Side);
            }
        }
    }
    void relay(){
        // A tapered lattice mast is braced into the radio room. The
        // upper ladder and the banks of horizontal dipoles share a spine.
        float h=10.f+float((b.ch.key>>8)%11);
        part(0,0,0,half*1.942f,3.34f,8.89f,F::Indigo);
        cap(0,3.34f,half*2.054f,9.33f,F::Zinc);
        float r=std::min(1.742f,half*.84f);
        for(float s:{-1.f,1.f}){
            plaquette(s*4.473f,2.45f,std::min(half*1.8f,4.18f),2);
            V a=p(0,.023f,s*7.271f);
            b.block(a-Y*.023f,{half*1.646f,1.22f,3.028f},Kind::Vent,Flue,b.faces);
            if(!b.broad()){
                for(float x:{-.44f,.44f})b.tube(p(x*half,.82f,4.194f*s),p(x*half,.82f,5.89f*s),.192f,Kind::Pipe,Steam);
                b.prop(Monument::Shutter,p(0,.01f,4.454f*s),Basis::along(s*b.along),2.27f,{half*1.47f,0,0});
            }
        }
        auto truss=[&](int n,float t){
            float x=(n&2)?-1.f:1.f,z=((n+1)&2)?-1.f:1.f;
            return p(x*lerp(r,.239f,t),3.5f+h*t,z*lerp(r,.239f,t));};
        for(int n=0;n<4;n++){
            b.brace(truss(n,0),truss(n,1),.201f,Kind::Girder,Steam);
            if(b.far())continue;
            int bays=std::max(4,int(h/2.3f));
            for(int i=0;i<bays;i++){
                float a=float(i)/bays,c=float(i+1)/bays;
                b.brace(truss(n,a),truss(n+1,a),.146f);
                b.brace(truss(n,i%2?a:c),truss(n+1,i%2?c:a),.11f,Kind::Girder,Side);
            }
        }
        V top=p(0,h+3.53f,0);
        b.tube(top-Y*.75f,top+Y*5.1f,.167f,Kind::Pipe,Reverse);
        for(int i=0;i<5;i++){
            V center=top+Y*(.38f+i*.787f);
            V end=rotate(b.axis,Y,.785398f*(i%3))*(2.4f-i*.29f);
            b.brace(center-end,center+end,.112f,Kind::Girder,Side);
        }
        part(0,h+8.54f,0,.376f,.503f,.376f,F::Opal);
    }
    void tearoom(){
        // Two counters share a central galley. The outer tables and
        // garden walk stay open when the timber shutters are down.
        float w=half*1.844f;
        part(0,0,0,w*.914f,3.52f,5.28f,F::Fired);
        cap(0,3.52f,w+.33f,11.847f,F::GreenCanvas);
        part(0,3.726f,0,w*.918f,1.035f,6.756f,F::Skylight);
        cap(0,4.761f,w,7.256f,F::GreenCanvas);
        for(float k:{-1.f,1.f}){
            V out=b.along*k;
            auto face=Basis::along(out);
            V service=p(0,0,2.673f*k);
            part(0,0,3.418f*k,w*.816f,.956f,1.486f,F::Wood);
            part(0,.956f,3.418f*k,w*.849f,.105f,1.528f,F::Terrazzo);
            part(0,2.549f,5.609f*k,w+.128f,.989f,.18f,F::Wood);
            plaquette(5.707f*k,2.657f,w*.91f,3);
            if(!b.broad()){
                b.prop(Monument::Counter,service,face,3.47f,{w*.808f,k<0?5.f:10.f,5});
                for(int i=-2;i<=2;i++){
                    float x=i*w*.158f;
                    V hook=p(x,3.572f,4.501f*k);
                    b.tube(hook,hook-Y*.654f,.027f,Kind::Bar);
                    b.tube(hook-Y*.634f,hook-Y*.766f,.159f,Kind::Pipe,Steam);
                    part(x,2.527f,4.501f*k,.223f,.286f,.222f,F::Opal);
                    b.tube(hook-Y*1.04f,hook-Y*1.092f,.131f,Kind::Pipe,Intake);
                }
            }
            for(float s:{-1.f,1.f}){
                part(s*w*.472f,0,k*5.616f,.174f,3.54f,.189f,F::Wood);
                part(s*w*.331f,0,k*7.661f,.437f,.483f,1.893f,F::Wood);
                part(s*w*.331f,.483f,k*7.661f,.539f,.089f,1.972f,F::Plank);
            }
            part(0,0,k*7.661f,w*.31f,.84f,1.42f,F::Tile);
            part(0,.84f,k*7.661f,w*.374f,.126f,2.087f,F::Terrazzo);
        }
    }
    void reservoir(){
        // Each tank sits on its own continuous plinth, with a smaller
        // collection head and overflow pipe on the inlet side.
        float r=std::min(half*.874f,2.463f);
        for(int j=-1;j<=1;j++){
            float z=j*6.13f;
            float h=j==0?8.65f:j<0?5.48f:4.38f;
            part(0,0,z,2*half,.65f,std::min(5.89f,2*half),F::Basalt);
            V base=p(0,.65f,z),top=p(0,h,z);
            b.tube(base,top,r,Kind::Tank,Drum);
            b.tube(top,top+Y*.336f,r+.13f,Kind::Pipe,Steam);
            b.tube(top+Y*.336f,top+Y*.847f,r*.497f,Kind::Tank,Intake);
            if(!b.broad()){
                for(float y:{.88f,h*.589f,h-.34f})
                    b.tube(p(0,y,z),p(0,y+.132f,z),r+.092f,Kind::Pipe,Reverse);
                for(float s:{-1.f,1.f}){
                    float x=s*(r+.131f);
                    b.tube(p(x,.649f,z),p(x,h+.558f,z),.107f,Kind::Pipe,Steam);
                    b.tube(p(x,h+.558f,z),p(x*.43f,h+.558f,z),.108f,Kind::Pipe,Steam);
                }
            }
            if(j){
                b.tube(p(0,2.641f,z),p(0,2.641f,0),.286f,Kind::Pipe,Steam);
                plaquette(z+j*(r+.016f),1.865f,half*1.505f,4);
            }
        }
    }
    void build(){
        switch(use){
            case 0:orchard();break;
            case 1:laundry();break;
            case 2:relay();break;
            case 3:tearoom();break;
            case 4:reservoir();break;
        }
    }
};
} // namespace gs
