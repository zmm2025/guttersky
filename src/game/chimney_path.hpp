#pragma once

namespace gs::routes {
// The rear of a chimney is visible from the far water wall. A mark
// there belongs to the street on the inside of that same piece of
// masonry, even where the sightline hits pipes outside the gravity field.
inline Path Plot::chimney(V from,Pin pin,int budget){
    auto c=Cradle::from(pin.owner,atlas.seed);
    int band=Cradle::band(pin.owner);
    if(!c||band<0||band>=c.count()||!c.upright(band))return {};
    auto base=Fold::frame(atlas.origin,c.foot);
    auto local=base*c.face(c.middle(band));
    V q=local.local(pin.target);
    if(q.y>1.48f)return {};
    float stop=std::clamp(c.middle(band)-q.z,c.start(band)+.78f,c.start(band+1)-.78f);
    auto water=bank(from);
    auto origin=c.project(base.local(from));
    auto entranceCost=[&](bool top){
        auto home=top?c.crown():c.foot;
        float wall=fabsf(stop-c.run()-(top?c.leg():0));
        float around=std::min(wall,c.length()-wall);
        if(water.direction){
            auto& a=water.wall;
            float here=water.focus.distance;
            auto curb=[&](Cell end){return hypotf(float(home.x-end.x)*span.x,float(home.z-end.z)*span.z);};
            return around+std::min(here+curb(a.foot),a.length()-here+curb(a.crown()));
        }
        return around+len(Fold::frame(atlas.origin,home).p-from);
    };
    if(origin.mix>.88f)return {};
    bool top=entranceCost(true)<entranceCost(false);
    Cell home=top?c.crown():c.foot;
    float start=c.run()+(top?c.leg():0);
    float span=remainderf(stop-start,c.length());
    float shift=sign(span)*(c.run()-.86f);
    start+=shift;
    span-=shift;
    auto lane=[&](float d){return base*c.face(d);};
    auto door=lane(start);
    Pin entry{door.p,door.b.y,home,true,door.p,{},true};
    Plot approach(atlas);
    Path walk;
    if(water.direction)walk=approach.leaveRiver(from,entry,water,budget);
    if(!walk.arrived&&!atlas.stopped())walk=approach.street(from,entry,budget);
    visited+=approach.visited;
    if(!walk.arrived||walk.steps.empty()||len2(walk.steps.back().p-door.p)>sq(.91f))return {};
    course=std::move(walk);
    course.pin=pin;course.pin.fixed=true;
    Search floor(atlas);
    int n=std::max(1,int(ceilf(fabsf(span)/1.375f)));
    for(int i=1;i<=n;i++){
        if(atlas.stopped())return {};
        auto f=lane(start+span*(float(i)/n));
        auto hit=floor.drop(f.p,f.b.y,.86f,1.576f);
        if(!floor.standing(hit,f.b.y))return {};
        append({hit.point,f.b.y,Move::Walk,{},{},0,hit.hit->kind});
    }
    // Keep the original hit for the marker. Search the opposite side
    // of this exact wall panel for a usable loading bay or arcade.
    auto end=course.steps.back().p;
    auto f=lane(stop);
    float x=std::clamp(q.x,-c.spanZ+1.36f,c.spanZ-1.36f);
    Search shop(atlas);
    V across=f.point({x,0,0});
    auto last=shop.find(end,{across,f.b.y,pin.owner,true,across},std::min(6700,budget));
    visited+=shop.visited;
    if(!last.arrived&&last.steps.empty()){
        Search sweep(atlas);
        last=sweep.find(end,{across,f.b.y,pin.owner,true,across,-f.b.x*sign(x)},std::min(6700,budget));
        visited+=sweep.visited;
    }
    if(last.steps.empty()||len2(last.steps.back().p-across)>sq(13.2f)){
        // Some doors on the water side open only on the mezzanine.
        V balcony=across+f.b.y*Lantern::tier;
        Search upper(atlas);
        auto landing=upper.find(end,{balcony,f.b.y,pin.owner,true,balcony},std::min(10300,budget));
        visited+=upper.visited;
        if(landing.arrived&&(last.steps.empty()||
                len2(landing.steps.back().p-across)<len2(last.steps.back().p-across)))last=std::move(landing);
    }
    if(last.steps.empty())return {};
    V delta=f.b.local(last.steps.back().p-across);
    // A deep shop runs from the gallery out to the casing. The
    // public door may be one whole shop depth in from the outer skin.
    if(fabsf(delta.z)>9.5f||fabsf(delta.y)>Lantern::tier+1.2f||
       fabsf(delta.x)>std::max(7.45f,fabsf(x)-42.f))return {};
    for(auto s:last.steps)append(s);
    return finish();
}
} // namespace gs::routes
