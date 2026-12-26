#include "game/fold.hpp"
#include <cstdio>
using namespace gs;
int main(){
    float gap=0,nerror=0,error=0,tangent=0;
    int pass=0,checks=0,frames=0;
    for(i64 layer:{0LL,-100000001LL,820000007LL}){
        for(int i=-61;i<=61;++i){
            Cell a={layer*3,0,i+layer*Fold::repeat};
            for(int at=-42;at<=42;at++){
                Cell b=a+Cell{at,0,at};
                Frame3 f=Fold::frame(a,b),g=Fold::frame(b,a);
                V p={-23.625f,7.73f,34.75f};
                error=std::max(error,len(g.point(f.point(p))-p));
                frames++;
            }
            for(int step:{-1,1}){
                Cell b=a+Cell{0,0,step};
                Frame3 f=Fold::frame(a,b);
                for(float h:{-106.f,-18.f,0.f,81.f,142.f}){
                    Frame3 m=Fold::street(a,step*40.f,h);
                    Frame3 o=f*Fold::street(b,-step*40.f,h);
                    gap=std::max(gap,len(m.p-o.p));
                    nerror=std::max(nerror,len(m.b.y-o.b.y));
                    for(int j=0;j<=80;j++){
                        V p=Fold::street(a,float(step*j),h).p;
                        V expected=Fold::street(a,float(step*j),h).b.y;
                        V up=Fold::normal(a,p),up2=f.b*Fold::normal(b,f.local(p));
                        tangent=std::max(tangent,len(up-expected));
                        nerror=std::max(nerror,len(up-up2));
                        pass+=j==40||Fold::nearest(a,p)==(j<40?a:b);checks++;
                    }
                }
            }
        }
    }
    printf("Cells %d/%d, seam %.7f m, gravity %.7f, radial %.7f, %d frame round trips %.7f m\n",pass,checks,gap,nerror,tangent,frames,error);
    auto ceiling=Fold::frame({},Cell{0,0,-Fold::arc});
    auto vertical=Fold::frame({},Cell{0,0,-Fold::arc/2});
    printf("Wall at %.1f m rises to %.1f m, overhead frame up %.2f\n",-vertical.p.z,ceiling.p.y,ceiling.b.y.y);
    return !(pass==checks&&gap<.0001f&&nerror<.00001f&&tangent<.00001f&&error<.001f&&ceiling.b.y.y<-.9999f);
}
