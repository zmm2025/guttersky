#pragma once

// Compare short approaches against a conservative run-up from rest.
// A stall counts even on a flight too short to reach top speed.
static bool lostPace(float elapsed,float actual){
    return actual+.35f<16.95f*(1.f-expf(-.748f*std::max(0.f,elapsed-.052f)));
}
static void measurePace(float &minimum,float elapsed,float actual){
    if(elapsed>=1.6f||lostPace(elapsed,actual))minimum=std::min(minimum,actual);
}
