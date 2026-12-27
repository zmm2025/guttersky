#pragma once
#include "geometry.hpp"

namespace gs {

// Geometry from distinct workshops can meet in the same plane, including
// angled roofs, round tank caps and the end of a ramp. Cut out the covered
// area once when streaming the tile. The last skin laid down owns the join.
struct PanelCuts {
    using Triangle=std::array<V,3>;
    static constexpr float tolerance=.00029f;
    struct Face {V lo,hi;int next,index;};
    std::array<int,8192> head;
    std::vector<Face> faces;
    std::vector<Triangle> pieces;
    std::vector<int> holes;
    static bool same(Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;}
    static bool touches(V a,V b){
        return a.x<=b.x+tolerance&&a.y<=b.y+tolerance&&a.z<=b.z+tolerance;
    }
    static unsigned bucket(int axis,int plane){
        return ((unsigned(plane)*2654435761u)^(unsigned(axis)*3185691047u))>>19;
    }
    // Clip a convex polygon against the three inside half planes. Keep the
    // exterior fragments and discard the intersection. A triangle clipped
    // by three lines has at most six vertices.
    struct Poly {
        V v[7];
        int n=0;
        void add(V p){v[n++]=p;}
    };
    bool subtract(Triangle src,const Vertex* cover){
        Poly p{{src[0],src[1],src[2]},3},outside[3];
        for(int k=0;k<3;k++){
            V a=cover[k].pos;
            V inward=cross(cover->normal,cover[(k+1)%3].pos-a);
            float epsilon=lengthEpsilon(inward);
            Poly keep{};
            V last=p.v[p.n-1];
            auto distance=[&](V q){
                float d=dot(q-a,inward);
                return fabsf(d)<epsilon?0.f:d;
            };
            float d=distance(last);
            for(int j=0;j<p.n;j++){
                V q=p.v[j];
                float e=distance(q);
                if((d<0&&e>0)||(e<0&&d>0)){
                    V point=lerp(last,q,d/(d-e));
                    keep.add(point);outside[k].add(point);
                }
                if(e>=0)keep.add(q);
                if(e<=0)outside[k].add(q);
                d=e;last=q;
            }
            if(keep.n<3)return false;
            p=keep;
        }
        for(auto& out:outside)for(int j=2;j<out.n;j++){
            Triangle t={out.v[0],out.v[j-1],out.v[j]};
            if(len2(cross(t[1]-t[0],t[2]-t[0]))>1.e-15f)pieces.push_back(t);
        }
        return true;
    }
    static float lengthEpsilon(V edge){
        return .000012f*(fabsf(edge.x)+fabsf(edge.y)+fabsf(edge.z));
    }
    void solve(Batch& mesh){
        auto& data=mesh.data;
        head.fill(-1);faces.clear();holes.clear();
        for(int at=int(data.size())-3;at>=0;at-=3){
            const Vertex *v=data.data()+at;
            Color ink=v->rgba;
            // Swaying leaves and varying dye on the river bank need their
            // original vertices for animation and interpolation.
            if((ink.a&flexible)||(ink.a>=Evergreen&&ink.a<=Bark)||!same(ink,v[1].rgba)||!same(ink,v[2].rgba))continue;
            V a=v[0].pos,b=v[1].pos,c=v[2].pos,n=v->normal;
            if(dot(cross(b-a,c-a),n)<1.e-7f||fabsf(dot(b-a,n))>tolerance||fabsf(dot(c-a,n))>tolerance)continue;
            V r=abs3(n);
            int k=r.x>r.y&&r.x>r.z?0:r.y>r.z?1:2;
            if(component(r,k)<.56f)continue;
            int axis=k+3*(component(n,k)<0);
            V lo={std::min({a.x,b.x,c.x}),std::min({a.y,b.y,c.y}),std::min({a.z,b.z,c.z})};
            V hi={std::max({a.x,b.x,c.x}),std::max({a.y,b.y,c.y}),std::max({a.z,b.z,c.z})};
            float h=dot(a,n);
            bool changed=false;
            // Include the adjacent bucket at borders. Check the actual
            // vertices against the plane before cutting anything.
            float pad=component(r,k)==1.f?tolerance:.006f;
            int left=int(floorf((h-pad)*16)),right=int(floorf((h+pad)*16));
            for(int j=left;j<=right;j++){
                for(int i=head[bucket(axis,j)];i!=-1;i=faces[i].next){
                    const Face& f=faces[i];
                    if(!touches(lo,f.hi)||!touches(f.lo,hi))continue;
                    const Vertex *q=data.data()+f.index;
                    if(same(ink,q->rgba)||len2(n-q->normal)>1.e-7f)continue;
                    if(fabsf(dot(q[0].pos-a,n))>tolerance||fabsf(dot(q[1].pos-a,n))>tolerance||
                       fabsf(dot(q[2].pos-a,n))>tolerance)continue;
                    if(!changed){
                        pieces.clear();
                        changed=subtract({a,b,c},q);
                    }else{
                        for(int u=int(pieces.size())-1;u>=0;u--){
                            if(!subtract(pieces[u],q))continue;
                            pieces[u]=pieces.back();pieces.pop_back();
                        }
                    }
                }
            }
            auto& slot=head[bucket(axis,int(floorf(h*16)))];
            faces.push_back({lo,hi,slot,at});slot=int(faces.size())-1;
            if(!changed)continue;
            holes.push_back(at);
            for(auto& t:pieces)for(V p:t)data.push_back({p,n,ink});
        }
        if(holes.empty())return;
        int write=holes.back(),read=write;
        for(auto it=holes.rbegin();it!=holes.rend();++it){
            if(*it>read)std::memmove(data.data()+write,data.data()+read,(*it-read)*sizeof(Vertex));
            write+=*it-read;read=*it+3;
        }
        std::memmove(data.data()+write,data.data()+read,(data.size()-read)*sizeof(Vertex));
        data.resize(write+data.size()-read);
    }
};
} // namespace gs
