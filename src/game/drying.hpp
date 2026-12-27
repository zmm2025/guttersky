#pragma once
#include "blocks.hpp"
namespace gs {

// The line belongs to the building. Each towel moves in its own pin frame
// so crossing a block boundary doesn't inject a kick into the free end.
struct Linen {
    Frame3 pin;
    float width,drop;
    unsigned dye;
    u64 key;
    template<class F> static void pieces(const Site& s,F visit){
        int n=std::max(1,int(s.dims.x/.762f));
        float stride=(s.dims.x-.277f)/n;
        Rng rng{s.key};
        unsigned choose=rng.pick(5);
        for(int i=0;i<n;i++){
            V root=s.at+s.frame*V{(i+.5f-.5f*n)*stride,s.size*.767f,.212f};
            visit(Linen{{root,s.frame},stride*.816f,rng.range(.737f,1.44f),
                        (choose+i)%5,hash64(s.key^hash64(i+1))});
        }
    }
    // The same still shape is used on both sides of the simulation radius.
    V fold(float u,float v,float wind)const{
        float lean=(float(key%487)/487.f-.5f)*.088f;
        float pleat=.024f*sinf(14.57f*u+lean*31.f+v*.794f)+.013f*cosf(26.f*u-v);
        return {width*(u-.5f)*(.973f-.061f*v)+lean*v,
                -v*drop+.014f*v*cosf(8.f*u)+.011f*v*sinf(4.f*u+lean*26.f),
                pleat*(.284f+.716f*v)+v*v*wind};
    }
    float breeze(float t)const{
        float a=t*2.46f+float(key%233)*.013f+pin.p.x*.118f+pin.p.z*.087f;
        return .038f+.054f*sinf(a)+.034f*sinf(a*1.77f+.538f);
    }
    // Distance to the hanging fabric. The pole and pegs are solid.
    float gap2(V p)const{
        V q=pin.local(p);
        q.x-=std::clamp(q.x,-.5f*width,.5f*width);
        q.y-=std::clamp(q.y,-drop,0.f);
        return len2(q);
    }
};

struct Drape {
    static constexpr int across=6,rows=10,stride=across+1,points=stride*(rows+1);
    using Sheet=std::array<V,points>;
    Sheet now{},prev{},crease{};
    double last=-1.;
    struct Body {
        V head,hip,left,right;
        Body local(Frame3 pose)const{
            return {pose.local(head),pose.local(hip),pose.local(left),pose.local(right)};
        }
        Body between(const Body& b,float f)const{
            return {lerp(head,b.head,f),lerp(hip,b.hip,f),lerp(left,b.left,f),lerp(right,b.right,f)};
        }
        V closest(V p)const{
            V line=head-hip;
            return hip+line*sat(dot(p-hip,line)/std::max(.00001f,len2(line)));
        }
    } before{};
    void start(const Linen& s,const Body& body,double clock){
        float wind=s.breeze(float(clock));
        for(int j=0;j<=rows;j++)for(int i=0;i<=across;i++){
            int k=j*stride+i;
            float u=float(i)/across,v=float(j)/rows;
            crease[k]=s.fold(u,v,0);
            prev[k]=now[k]=crease[k]+Z*(wind*v*v);
        }
        last=clock;before=body;
    }
    static void press(V& p,V center,float radius,V out){
        V d=p-center;
        float r=len2(d);
        if(r<radius*radius)p=center+(r>1.e-8f?d/sqrtf(r):out)*radius;
    }
    static void edge(V& a,V& b,float span,float strength,bool pinned){
        V d=b-a;
        float n=len2(d);
        if(n<1.e-9f)return;
        // Loose woven material buckles under compression.
        float k=(1.f-span/sqrtf(n))*strength;
        if(k<0.f)k*=.32f;
        V q=d*(pinned?k:k*.5f);
        if(!pinned)a+=q;
        b-=q;
    }
    void step(const Linen& s,const Body& body,float t,float dt){
        V drift=body.head-before.head;
        V push=norm(drift,Z);
        float wind=s.breeze(t);
        float dx=s.width/across,dy=s.drop/rows,dd=sqrtf(dx*dx+dy*dy);
        bool brush=len2(body.closest(-Y*(s.drop*.5f))+Y*(s.drop*.5f))<sq(s.drop+1.114f);
        for(int k=stride;k<points;k++){
            float v=float(k/stride)/rows;
            V p=now[k];
            V target=crease[k]+Z*(wind*v*v);
            V accel=(target-p)*23.f-Y*10.93f;
            V velocity=limit(p-prev[k],dt*11.6f)*.954f;
            if(brush){
                V d=p-body.closest(p);
                float drag=ease(sq(.642f),sq(.239f),len2(d));
                velocity+=limit(drift-velocity,.093f)*(.098f*drag);
            }
            prev[k]=p;
            now[k]=p+velocity+accel*(dt*dt);
        }
        for(int pass=0;pass<5;pass++){
            for(int r=1;r<=rows;r++){
                int j=pass%2?rows+1-r:r;
                for(int col=0;col<=across;col++){
                    int i=pass%2?across-col:col;
                    int k=j*stride+i;
                    V& p=now[k];
                    if(i)edge(now[k-1],p,dx,.863f,false);
                    if(pass<3){
                        if(i)edge(now[k-stride-1],p,dd,.39f,j==1);
                        if(i<across)edge(now[k-stride+1],p,dd,.39f,j==1);
                    }
                    edge(now[k-stride],p,dy,.994f,j==1);
                    if(j>=2)edge(now[k-2*stride],p,2*dy,.37f,j==2);
                    if(brush){
                        // Propagate the load back to the pins even when
                        // the player crosses the entire width in four ticks.
                        V root=now[i];
                        float reach=dy*j;
                        p=root+limit(p-root,reach*1.028f);
                        press(p,body.left,.151f,push);
                        press(p,body.right,.151f,push);
                        press(p,body.closest(p),.323f,push);
                    }
                }
            }
        }
        before=body;
    }
    void advance(const Linen& s,const Body& body,double clock){
        double elapsed=clock-last;
        if(last<0||elapsed<-.0001||elapsed>.15||len2(body.head-before.head)>sq(3.65f)){
            start(s,body,clock);return;
        }
        if(elapsed<.005)return;
        int steps=std::max(1,int(.5+elapsed*120.));
        Body was=before;
        for(int i=1;i<=steps;i++){
            float f=float(i)/steps;
            step(s,was.between(body,f),float(last+elapsed*f),float(elapsed/steps));
        }
        last=clock;
    }
};
} // namespace gs
