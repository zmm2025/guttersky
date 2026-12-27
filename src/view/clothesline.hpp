#pragma once
#include "geometry.hpp"
#include "game/drying.hpp"
namespace gs {

struct Clothesline {
    std::unordered_map<u64,Drape> sheets;
    Drape::Body body{};
    void draw(Batch& m,const std::vector<Placed<Site>>& lines,V eye,double clock,bool present){
        for(auto& line:lines){
            V center=line.pose.point(line.at+line.frame.y*(line.size*.643f));
            if(len2(eye-center)>sq(119.f+line.dims.x))continue;
            Linen::pieces(line,[&](const Linen& s){
                Frame3 pin=line.pose*s.pin;
                V middle=pin.point(-Y*(.5f*s.drop));
                float depth=len2(eye-middle);
                const Drape* sheet=nullptr;
                if(present&&len2(body.hip-middle)<sq(4.65f)){
                    auto& cloth=sheets[s.key];
                    cloth.advance(s,body.local(pin),clock);
                    sheet=&cloth;
                }
                constexpr Ink colors[]={SeaGlass,Hibiscus,Suncloth,Lime,Ultramarine};
                Ink tint=colors[s.dye],accent=tint==Lime?Enamel:Lime;
                int nx=sheet||depth<sq(13.f)?Drape::across:depth<sq(39.f)?3:1;
                int ny=nx==Drape::across?Drape::rows:nx==3?5:1;
                float wind=s.breeze(float(clock));
                auto point=[&](int i,int j){
                    V q=sheet?sheet->now[i+j*Drape::stride]:s.fold(float(i)/nx,float(j)/ny,wind);
                    return pin.point(q);
                };
                for(int i=0;i<nx;i++){
                    V a=point(i,0),d=point(i+1,0);
                    for(int j=1;j<=ny;j++){
                        V b=point(i,j),c=point(i+1,j);
                        bool stripe=ny==10?(j==9||(s.key%3==0&&j==7)):ny==5&&j==4;
                        bool stitch=ny==10&&(j==10||j==1);
                        float tone=stitch?.81f:.949f+.043f*(i%3);
                        auto dye=Batch::mat(stripe?accent:tint,tone);
                        m.tri(a,b,c,dye);m.tri(c,d,a,dye);
                        m.tri(c,b,a,dye);m.tri(a,d,c,dye);
                        a=b;d=c;
                    }
                }
            });
        }
        std::erase_if(sheets,[&](const auto& pair){return fabs(clock-pair.second.last)>.179;});
    }
};
} // namespace gs
