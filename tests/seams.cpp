#include "view/transit.hpp"
#include "view/panels.hpp"
#include <cstdio>
using namespace gs;

namespace {
struct Skin {
    V p[3],lo,hi,n;
    float plane;
    int major,ink,shade,parcel;
};
V lower(V a,V b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V upper(V a,V b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}

// Intersect the painted triangles themselves, after building the actual
// tile meshes and transforming them into a common neighbourhood frame.
float overlap(const Skin& a,const Skin& b){
    V x[10],y[10];int n=3;
    std::copy_n(a.p,3,x);
    for(int j=0;j<3;j++){
        V p=b.p[j],dir=b.p[(j+1)%3]-p;
        V axis=norm(cross(b.n,dir));
        int m=0;
        V prev=x[n-1];float h=dot(prev-p,axis);
        for(int k=0;k<n;k++){
            V q=x[k];float t=dot(q-p,axis);
            if((h<0)!=(t<0))y[m++]=lerp(prev,q,h/(h-t));
            if(t>=0)y[m++]=q;
            h=t;prev=q;
        }
        if(m<3)return 0;
        n=m;std::copy_n(y,n,x);
    }
    float area=0;
    for(int j=2;j<n;j++)area+=len(cross(x[j-1]-x[0],x[j]-x[0]));
    return .5f*area;
}
int inspect(std::initializer_list<Cell> ids,int first,int next=-1){
    PanelCuts cuts;
    std::vector<Skin> faces;
    Cell root=*ids.begin();
    if(root.y)root=Weir::from(root,homeSeed).foot;
    if(next<0)next=first;
    int parcel=0;
    Batch batch;
    for(Cell id:ids){
        int level=parcel?next:first;
        auto ch=City::build(id,homeSeed,level<2?0:level);
        batch.clear();
        Architecture{batch,Rng{ch.key},level,ch.district}.build(ch);
        if(!id.y)TransitArt{batch}.tracks(id,homeSeed,level);
        cuts.solve(batch);
        auto pose=id.y?Weir::from(id,homeSeed).pose(root,id):Fold::frame(root,id);
        for(size_t i=0;i<batch.data.size();i+=3){
            auto v=batch.data.data()+i;
            if(v->rgba.a>=Evergreen&&v->rgba.a<=Bark)continue;
            V n=pose.b*v->normal,r=abs3(n);
            int k=r.x>r.z&&r.x>r.y?0:r.y>r.z?1:2;
            V a=pose.point(v[0].pos),b=pose.point(v[1].pos),c=pose.point(v[2].pos);
            if(len2(cross(b-a,c-a))<4.e-10f)continue;
            // Repeated copies of the same material still have different
            // local texture origins on the far side of a cell boundary.
            faces.push_back({{a,b,c},lower(lower(a,b),c),upper(upper(a,b),c),n,
                dot(a,n),k,int(v->rgba.a),int(v->rgba.r),parcel});
        }
        parcel++;
    }
    std::sort(faces.begin(),faces.end(),[](const Skin& a,const Skin& b){
        return a.major==b.major?a.plane<b.plane:a.major<b.major;
    });
    int hits=0;
    float total=0;
    for(size_t i=0;i<faces.size();i++){
        const auto& a=faces[i];
        for(size_t j=i+1;j<faces.size();j++){
            const auto& b=faces[j];
            if(b.major!=a.major||b.plane-a.plane>.0037f)break;
            if(a.parcel==b.parcel&&a.ink==b.ink&&a.shade==b.shade)continue;
            if(a.hi.x+.0001f<b.lo.x||a.lo.x-.0001f>b.hi.x||
               a.hi.y+.0001f<b.lo.y||a.lo.y-.0001f>b.hi.y||
               a.hi.z+.0001f<b.lo.z||a.lo.z-.0001f>b.hi.z)continue;
            if(len2(a.n-b.n)>1.5e-8f)continue;
            auto gap=[&](V v){return fabsf(dot(v-a.p[0],a.n));};
            if(gap(b.p[0])>.00009f||gap(b.p[1])>.00009f||gap(b.p[2])>.00009f)continue;
            float area=overlap(a,b);
            if(area<.00012f)continue;
            if(hits++<9){
                V q=(lower(a.hi,b.hi)+upper(a.lo,b.lo))*.5f;
                printf("conflict %.5f m2 at %.3f %.3f %.3f normal %.2f %.2f %.2f paints %d/%d parcels %d/%d\n",
                    area,q.x,q.y,q.z,a.n.x,a.n.y,a.n.z,a.ink,b.ink,a.parcel,b.parcel);
            }
            total+=area;
        }
    }
    printf("Detail %d/%d, %d cells, %zu faces, %d conflicts covering %.5f m2\n",first,next,parcel,faces.size(),hits,total);
    return hits;
}
}
int main(){
    int errors=0;
    for(int level:{0,1,2,3})errors+=inspect({Cell{},-CZ,CX-CZ,CX},level);
    errors+=inspect({Cell{},-CX},0,1);
    errors+=inspect({-CX,-CX-CX},1,2);
    errors+=inspect({-CZ,{0,0,-2}},1,2);
    errors+=inspect({{0,0,-2},{0,0,-3}},1,2);
    errors+=inspect({{0,0,-4},{0,0,-5}},1,2);
    errors+=inspect({{0,0,-8},{0,0,-9}},2,3);
    auto weir=Weir::plan(0,0,homeSeed);
    errors+=inspect({-CX-CX,weir.tile(0,0),weir.tile(0,1)},0,1);
    errors+=inspect({weir.tile(3,0),weir.tile(4,0)},1,2);
    return errors!=0;
}
