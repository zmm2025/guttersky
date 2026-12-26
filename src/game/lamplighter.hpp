#pragma once
#include "collision.hpp"
#include "cradle.hpp"

namespace gs {

// A travelling lamp works. All the boilers on a train follow the same
// survey line. They articulate independently through the four elbows.
struct Lamplighter {
    Cradle hall;
    int train=0;
    static constexpr int fleet=6;
    static constexpr float lane=-18.486f;
    static constexpr float pitch=12.117f;
    static constexpr float speed=14.79f;
    static constexpr float platform=6.427f;
    static constexpr V size{9.142f,3.418f,9.684f};
    static bool cargo(int i){return i%3==1;}
    int cars()const{return 6+int(hash64(hall.key+train*832)%3);}
    u32 token(int i)const{
        return (u32(hash64(hall.key+train*11243))&0xfffff000u)|u32((i+1)*64);
    }
    double distance(double clock,int i=0)const{
        // Reduce the clock before converting to float. A step spans an
        // integer fraction of a circuit, including the closing joint.
        double len=hall.length();
        double start=hall.first()?hall.run()-63.:double(hall.key%535)*.1;
        double travel=fmod(clock*speed,len)+start-i*pitch+(train*len)/fleet;
        return travel-floor(travel/len)*len;
    }
    double gait()const{return hall.length()/round(hall.length()/9.412);}
    Frame3 deck(double clock,int i)const{
        double s=distance(clock,i);
        float wave=float(sin(2*tau*s/gait())*.038);
        return hall.face(float(s),lane,platform+wave);
    }
    struct Leg {
        V hip,knee,ankle;
        Frame3 pad;
        float phase;
        bool planted;
    };
    Leg leg(double clock,int i,int index)const{
        float sign=(index&1)?1.f:-1.f;
        float z=index<2?-3.258f:3.258f;
        double s=distance(clock,i),stride=gait();
        // Stance is a fixed point of the street. Only swing moves the
        // point of contact. Opposite pairs take the load in turn.
        double lag=.5*((i+index+index/2)%2)+.123*i;
        double q=s/stride+lag;
        float t=float(q-floor(q));
        float kick=ease(.537f,1.f,t);
        float move=1.f-sq(2.f*kick-1.f);
        float home=float((floor(q)+.2685+kick-lag)*stride-z);
        Frame3 shoe=hall.face(home,lane+sign*(6.232f+.554f*move),.081f+move*1.874f);
        Frame3 body=deck(clock,i);
        V a=body.point({sign*3.884f,-1.639f,z});
        V b=shoe.point({0,.672f,0});
        V line=norm(b-a);
        V pole=norm(reject(body.b*V{sign,1.047f,.136f*z},line));
        constexpr float femur=3.331f,shin=4.657f;
        float d=len(b-a);
        float x=(d*d+sq(femur)-sq(shin))/(2*d);
        V knee=a+line*x+pole*sqrtf(std::max(0.f,sq(femur)-sq(x)));
        return {a,knee,b,shoe,t,t<=.537f};
    }
    template<class Emit>void parts(double clock,double last,int i,bool limbs,Emit emit)const{
        auto now=deck(clock,i),prior=deck(last,i);
        float dt=float(clock-last);
        float rate=dt>0?1.f/dt:0.f;
        u32 id=token(i);
        auto part=[&](Frame3 frame,Frame3 before,V dimensions,u32 name){
            Solid shape(frame.p,dimensions,frame.b,Kind::Carrier,name);
            shape.speed=(frame.p-before.p)*rate;
            float turn=atan2f(dot(cross(before.b.y,frame.b.y),frame.b.x),dot(before.b.y,frame.b.y));
            shape.angular=frame.b.x*(turn*rate);
            emit(shape);
        };
        auto hull=[&](Frame3 f){return Frame3{f.p-f.b.y*(size.y*.5f),f.b};};
        part(hull(now),hull(prior),size,id);
        if(cargo(i)){
            auto vat=[](Frame3 f){
                f.p+=f.b.y*1.994f;return f;
            };
            part(vat(now),vat(prior),{4.482f,3.988f,4.413f},id+19);
        }
        if(!limbs)return;
        for(int l=0;l<4;l++){
            Leg next=leg(clock,i,l),old=leg(last,i,l);
            auto sole=[](const Leg& leg){
                auto foot=leg.pad;foot.p+=foot.b.y*.277f;return foot;
            };
            u32 first=id+4*l+1;
            part(sole(next),sole(old),{1.38f,.625f,2.164f},first);
            auto hinge=[&](V a,V b,V x,V y,float radius,u32 key){
                Solid arm=Solid::cylinder(a,b,radius,Kind::Carrier,key);
                arm.speed=(a+b-x-y)*(.5f*rate);
                V rot=cross(norm(y-x),arm.b.z);
                float sine=len(rot);
                arm.angular=sine>1.e-6f?rot*(asinf(std::min(1.f,sine))*rate/sine):zero;
                emit(arm);
            };
            hinge(next.hip,next.knee,old.hip,old.knee,.639f,first+1);
            hinge(next.knee,next.ankle,old.knee,old.ankle,.445f,first+2);
        }
    }
    template<class Visit>static void traffic(const Cradle& c,double t,V eye,float radius,Visit visit){
        for(int k=0;k<fleet;k++){
            Lamplighter worker{c,k};
            int n=worker.cars();
            if(len2(eye-worker.deck(t,n/2).p)>sq(radius+pitch*((n+1)/2)+2.f))continue;
            for(int h=0;h<n;h++){
                Frame3 deck=worker.deck(t,h);
                float d2=len2(deck.p-eye);
                if(d2<sq(radius))visit(worker,h,deck,sqrtf(d2));
            }
        }
    }
};
} // namespace gs
