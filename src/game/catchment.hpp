#pragma once
#include "urban.hpp"
#include "weir.hpp"

namespace gs {

struct Catchment {
    static float field(i64 col,i64 row,int width,int height,u64 seed){
        auto sample=[&](int i,int j){
            return Rng{hashCell({floorDiv(col,width)+i,0,floorDiv(row,height)+j},seed)}.uniform();
        };
        float u=smooth(float(imod(col,width))/width),v=smooth(float(imod(row,height))/height);
        return lerp(lerp(sample(0,0),sample(1,0),u),lerp(sample(0,1),sample(1,1),u),v);
    }
    static float activity(Cell id,u64 seed){
        // Broad catchments cut out the inhabited islands. A narrower
        // tributary leaves irregular notches along each waterfront.
        i64 x=2*id.x-1,z=2*id.z+7;
        float n=field(x,z,9,7,seed+81)*.64f+field(x+z/3,z,4,5,seed+192)*.36f;
        if(id.z>-18&&id.z<0){
            float d=float(id.x)+1.84f*sinf(float(id.z)*.502f);
            float side=ease(.15f,2.63f,fabsf(d));
            n=lerp(n,.154f+.66f*side,.72f*ease(-1.f,-6.f,float(id.z))*ease(-18.f,-13.f,float(id.z)));
        }
        return n;
    }

    static bool cut(Cell id,u64 seed){
        // Reserve both ends of the crossing from the first quay to the
        // ventilation works, including on a freshly rolled survey.
        if(id.z==-24&&(id.x==0||id.x==1))return true;
        if(Weir::claims(id,seed))return true;
        if(Cradle::foundation(id,seed))return false;
        if(Weir::landing(id,seed))return false;
        if(std::abs(id.x)<=2&&std::abs(id.z)<=5)return false;
        if(id.z<=-6&&id.z>=-17&&std::abs(id.x)<=6){
            if(id.x>=0&&id.x<=2&&id.z==-9)return false;
            // The river cuts diagonally through the first ridge. The artery
            // crosses on the downstream side of the headland.
            float depth=(float(id.z)+11.87f)*.216f;
            float x=(float(id.x)-1.71f*sinf(depth*2.84f)+.79f)*.472f;
            return x*x+depth*depth<1.18f;
        }
        return activity(id,seed)<.306f;
    }
    static float datum(Cell id,u64 seed){
        float t=field(id.x*2+1,id.z*2-1,4,7,seed+128);
        return -33.21f-25.92f*t;
    }
};

} // namespace gs
