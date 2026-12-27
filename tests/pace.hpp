#pragma once
#include "game/math.hpp"

// Compare short approaches against a conservative run-up from rest.
// A stall counts even on a flight too short to reach top speed.
static bool lostPace(float elapsed,float actual){
    return actual+.35f<16.95f*(1.f-expf(-.748f*std::max(0.f,elapsed-.052f)));
}
static void measurePace(float &minimum,float elapsed,float actual){
    if(elapsed>=1.6f||lostPace(elapsed,actual))minimum=std::min(minimum,actual);
}

// On the approach and once the runner has recovered from a flight,
// require the original level-ground speed. Demand continued acceleration
// on the landing, including when turning back through 180 degrees.
struct FlightPace {
    float recovery=12.f;
    template<typename Runner>
    bool holds(const Runner& r,float elapsed,float cruise){
        float target=cruise;
        if(r.grounded&&r.stairGrade!=0.f){
            float grade=gs::dot(gs::norm(r.v),gs::norm(r.stairStep))*r.stairGrade;
            float vertical=grade>0.f?2.19f:3.02f;
            target=std::min(target,std::max(5.15f,vertical/std::max(.1f,fabsf(grade))));
        }
        recovery=std::min(target,recovery+3.6f*Runner::tickPeriod());
        return r.speed()+.012f>=recovery||(elapsed<1.6f&&!lostPace(elapsed,r.speed()));
    }
};
