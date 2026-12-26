#include "game/run.hpp"
#include <cstdio>
#include "pace.hpp"
using namespace gs;
int main(){
    int passed=0;
    for(int j=0;j<4;j++){
        Game g;g.restart(homeSeed);
        Runner& r=g.r;
        r.p={j%2?42.f:38.f,-15.999f,0.f};
        if(j>=2)r.forward=Z;
        g.city.refresh(r.p,true);
        int joins=0,air=0,loss=0;
        float error=0,upChange=1.f,slow=30.f,jump=0;
        V prev=r.up;
        bool left=false,ceiling=false;
        for(int i=0;i<=85500;i++){
            Input in;in.advance=1.f;
            Cell old=g.city.origin;
            V before=r.p;
            g.step(in);
            Cell id=g.city.origin;
            if(id!=old){
                if(id.z!=old.z)joins++;
                if(std::abs(id.z-old.z)>1)loss++;
                jump=std::max(jump,len(Fold::frame(old,id).point(r.p)-before));
            }
            V next=g.reference().b*r.up;
            ceiling|=next.y<-.999f;
            left|=fabsf(next.z)>.999f;
            upChange=std::min(upChange,dot(prev,next));
            prev=next;
            error=std::max(error,1.f-dot(Fold::normal(id,r.p),r.up));
            air+=!r.grounded;
            measurePace(slow,i*tick,r.speed());
            if(i>100&&r.speed()<2.f)break;
            if(joins>=Fold::repeat+1)break;
        }
        printf("Street %d   blocks %d  air %d  skipped %d  field error %.8f  up dot %.8f  minimum %.2f m/s  step %.4f\n",
            j,joins,air,loss,error,upChange,slow,jump);
        passed+=joins==Fold::repeat+1&&air==0&&loss==0&&error<.00001f&&upChange>.99999f&&slow>11.6f&&jump<.112f&&left&&ceiling;
    }
    return passed!=4;
}
