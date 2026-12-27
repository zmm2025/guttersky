// The same calculation runs in the ink and shadow passes. Only loose
// material carries the bend flag. A walkway cut from the same bolt is fixed.
uniform vec3 motion[24];
uniform float brushing;

vec3 press(vec3 d,float size){
    float l=dot(d,d);
    float x=max(0.,1.-l/(size*size));
    return x*x*d*inversesqrt(.018+l);
}
vec3 flex(vec3 p,int i,vec3 push){
    vec3 a=motion[i+1];
    vec3 trunk=motion[i]-a;
    vec3 rel=p-a;
    if(dot(rel,rel)>5.76)return vec3(0.);
    float t=clamp(dot(rel,trunk)/max(.0001,dot(trunk,trunk)),0.,1.);
    vec3 axis=rel-t*trunk;
    vec3 move=.59*press(axis+push,.847-.17*t);
    for(int k=2;k<6;++k){
        vec3 off=p-motion[i+k];
        move+=.33*press(off+push,.492);
    }
    return move*inversesqrt(1.+dot(move,move)*2.42);
}
vec3 breeze(mat3 frame,int mat){
    vec3 q=vertexPosition;
    bool plant=mat>=32&&mat<=36;
    float freeEdge=rawMaterial.b;
    if(plant){
        float gust=clockTime*1.91+dot(q.xz,vec2(.738,.311));
        float bend=sin(gust)+.27*sin(gust*2.24+q.z*2.12);
        q+=vec3(.056*bend,.021*cos(gust+q.x*.67),.022*sin(gust*.93+q.y*1.09))*freeEdge;
    }else{
        float phase=clockTime*1.764+dot(q,vec3(.315,.357,.142));
        float wave=(.16*sin(phase)+.057*sin(phase*2.57+rawMaterial.g*6.))*freeEdge*freeEdge;
        q+=vec3(wave,0.,wave*.446);
    }
    vec3 p=frame*q+shift;
    vec3 offset=p-motion[1];
    if(brushing>0.&&dot(offset,offset)<42.25&&freeEdge>0.){
        // Material stays swept back for a few strides. The last sample
        // supplies a small counter-stroke when the stem springs upright.
        vec3 flow=motion[1]-motion[7];
        vec3 push=flow*.17*inversesqrt(.32+dot(flow,flow));
        vec3 now=flex(p,0,push);
        vec3 wake=flex(p,6,push)+.49*flex(p,12,push)-.32*flex(p,18,push);
        vec3 d=now+.72*wake;
        float give=plant?.571:1.19;
        p+=give*freeEdge*d*inversesqrt(1.+dot(d,d)*2.21);
    }
    return p;
}
