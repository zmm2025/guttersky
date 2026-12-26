#include "game/run.hpp"
#include <cstdio>
using namespace gs;
int main(){
    int success=0,vaults=0,times=0,push=0;
    bool clear=true;
    for(int i=0;i<41;i++){
        Game g;g.restart(homeSeed);
        bool vault=false,land=false,flow=false;
        float in=0,min=55,peak=0;
        // Time the inputs from a real mark before the rail. The runner
        // no longer reaches top speed in the first few metres.
        int approach=-1;
        for(int j=0;j<403;j++){
            if(approach<0&&-g.r.p.z>=7.f)approach=j;
            Input move;move.advance=1;move.jump=approach>=0&&j==approach+i;move.jumpDown=move.jump;
            if(move.jump)in=-g.r.p.z;
            auto prev=g.r.speed();
            g.step(move);
            if(approach>=0)min=std::min(min,g.r.speed());
            peak=std::max(peak,g.r.speed());
            clear &= approach<0||g.r.speed()-prev<.16f;
            vault|=g.r.action==Action::Vault;
            flow|=g.r.focus>.8f;
            if(g.r.grounded&&g.r.p.z<-16.f&&g.r.p.y> -1.19f&&g.r.p.y<-.85f)land=true;
        }
        success+=land;vaults+=vault;times++;push+=flow;
        if(!land||i%5==0)printf("%.2f %d %d  %.2f %.2f  %.2f %.2f\n",11.49f-in,(int)land,(int)vault,min,peak,g.r.p.y,g.r.p.z);
    }
    printf("Trials %d clear %d vault %d reward %d steady %d\n",times,success,vaults,push,clear);
    return !(times==success&&vaults>=25&&push>=7&&clear);
}
