#pragma once
#include "neighborhood.hpp"

namespace gs {

// Survey metres count the nominal 80 m between parcel centres. Both axles
// read the same fillets as the running surface under them.
struct Tramway {
    static constexpr int headway=8,stationInterval=4,carriages=4;
    static constexpr float apron=2.94f;
    static constexpr float pitch=8.77f;
    static constexpr float width=2.66f;
    static constexpr float length=8.32f;
    static constexpr double dwell=4.65,accel=3.46,run=21.8,leg=dwell+run;
    static constexpr double spacing=span.z*stationInterval;
    static constexpr double cruise=spacing/(run-accel);
    static bool station(Cell id){
        return Land::thoroughfare(id.x)&&imod(id.z,stationInterval)==0;
    }
    struct Trip {
        double p;float speed;
        bool stopped;
    };
    // The roundel reads the same dispatch as the carriages. Opposite
    // directions alternate stops at the same even/odd station intervals.
    static constexpr double period=leg*headway/stationInterval;
    static_assert(headway==2*stationInterval);
    static double offset(i64 line,u64 seed){
        return line==0?0.:double(hashCell({line,0,0},seed+501)%5241)*.01;
    }
    static double clockOffset(Cell station,u64 seed){
        return offset(station.x,seed)+(imod(station.z,headway)?leg:0.);
    }
    static float phase(double t,double shift){
        double q=(t+shift)/period;
        return float(q-floor(q));
    }
    static Trip trip(double t,i64 line,u64 seed){
        double local=t+offset(line,seed);
        double n=floor(local/leg);
        double sec=std::max(0.,local-n*leg-dwell);
        double s=sec<accel?.5*cruise*sec*sec/accel:sec<run-accel?
            cruise*(sec-.5*accel):spacing-.5*cruise*(run-sec)*(run-sec)/accel;
        int direction=imod(line,10)==0?1:-1;
        double v=cruise*std::min({1.,sec/accel,(run-sec)/accel});
        return {direction*(n*spacing+s),float(v),sec<=0};
    }
    static V track(Cell origin,i64 line,double survey,u64 seed){
        i64 x=i64(floor(survey/span.z+.5));
        float z=float(x*double(span.z)-survey);
        Cell id{line,0,origin.z-x};
        int end=z<0?-1:1;
        float h=Borough::street;
        auto grade=Fold::grade(id,end);
        int bend=Fold::turn(id,end);
        if(bend){
            float trim=Borough::aisle(end<0?id:id+CZ,seed);
            float start=Borough::streetEdge(id,end)-trim;
            float radius=trim/grade.ratio;
            float half=.5f*fabsf(grade.theta);
            float m=(start+half*radius)*(fabsf(z)/40.f);
            if(m>start){
                float a=std::min(half,(m-start)/radius);
                z=end*(start+radius*sinf(a));
                h+=bend*radius*(1.f-cosf(a));
            }else z=end*m;
        }
        return Fold::frame(origin,id).point({40,h,z});
    }
    static Frame3 pose(Cell origin,i64 line,double s,u64 seed){
        constexpr float axle=2.81f;
        V a=track(origin,line,s+axle,seed);
        V b=track(origin,line,s-axle,seed);
        V z=norm(b-a,Z),y=norm(cross(z,X),Y);
        return {(a+b)*.5f+y*.088f,{X,y,z}};
    }
    struct Car{
        Frame3 frame{};
        int n=0;
        u32 key=0;
        i64 line=0;
        bool stopped=false,first=false,last=false;
        float velocity=0;
        V delta{};
        float turn=0;
        V roof()const{return frame.p+frame.b.y*apron;}
        Solid hull()const{
            Solid box(frame.point({0,apron*.5f,0}),{width,apron,length},frame.b,Kind::Carrier,key);
            box.angular=X*turn;
            box.speed=delta+cross(box.angular,box.c-frame.p);
            return box;
        }
    };

    template<class Emit> static void traffic(Cell origin,V p,double time,double last,u64 seed,float range,Emit emit){
        i64 west=floorDiv(origin.x+2,5)*5;
        int lateral=int(range/400.f)+1;
        for(i64 line=west-lateral*5;line<=west+lateral*5;line+=5){
            float dx=(line-origin.x)*span.x+40.f-p.x;
            if(fabsf(dx)>range)continue;
            Trip now=trip(time,line,seed);
            Trip prev=trip(last,line,seed);
            int direction=imod(line,10)==0?1:-1;
            // Work relative to this district, even on distant survey addresses.
            double shift=(imod(origin.z,headway)*span.z);
            double step=headway*span.z;
            i64 nearest=i64(floor((now.p+shift+p.z)/step+.5));
            int count=int((range+52)/step+.5);
            for(i64 n=nearest-count;n<=nearest+count;n++){
                double s=now.p+shift-n*step;
                if(fabs(s+p.z)>range+92)continue;
                u64 key=hashCell({line,0,n+floorDiv(origin.z,headway)},seed+462);
                for(int j=0;j<carriages;j++){
                    double middle=s+(1.5-j)*pitch*direction;
                    if(fabs(middle+p.z)>range+58.)continue;
                    Frame3 a=pose(origin,line,middle,seed);
                    if(len2(a.p-p)>sq(range+6.f))continue;
                    Car car{a,j,((u32(key)&0x1ffffff0u)|8u|u32(j))<<1,line,
                        now.stopped,j==(direction>0?0:carriages-1),j==(direction>0?carriages-1:0),now.speed};
                    if(time>last){
                        Frame3 b=pose(origin,line,middle-(now.p-prev.p),seed);
                        float rate=float(1./(time-last));
                        car.delta=(a.p-b.p)*rate;
                        car.turn=dot(cross(b.b.y,a.b.y),X)*rate;
                    }
                    emit(car);
                }
            }
        }
    }
};
} // namespace gs
