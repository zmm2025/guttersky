#pragma once
#include "geometry.hpp"
#include <memory>

namespace gs {

// Share vertex storage across the skyline. Each block returns its ranges
// when it leaves the cache or changes detail. All offsets are in vertices.
struct VertexRanges {
    struct Span {int start,count;};
    std::vector<Span> spans;
    int capacity;
    explicit VertexRanges(int n):spans{{0,n}},capacity(n){}
    int take(int count){
        auto best=spans.end();
        for(auto it=spans.begin();it!=spans.end();++it){
            if(it->count<count)continue;
            if(best==spans.end()||it->count<best->count)best=it;
            if(it->count==count)break;
        }
        if(best==spans.end())return -1;
        int at=best->start;
        best->start+=count;
        best->count-=count;
        if(!best->count)spans.erase(best);
        return at;
    }
    void give(int start,int count){
        auto it=std::lower_bound(spans.begin(),spans.end(),start,[](const Span& s,int a){return s.start<a;});
        if(it!=spans.end()&&it->start==start+count){
            count+=it->count;
            it=spans.erase(it);
        }
        if(it!=spans.begin()&&(it-1)->start+(it-1)->count==start)(it-1)->count+=count;
        else spans.insert(it,{start,count});
    }
    bool empty()const{return spans.size()==1&&spans.front().count==capacity;}
};
class TileStorage {
    struct Page {
        VertexRanges holes;
        unsigned vao,vbo;
        explicit Page(int n):holes(n){
            vao=rlLoadVertexArray();
            rlEnableVertexArray(vao);
            vbo=rlLoadVertexBuffer(nullptr,n*sizeof(Vertex),false);
            rlEnableVertexBuffer(vbo);
            MeshBuffer::attributes();
            rlDisableVertexArray();rlDisableVertexBuffer();
        }
        Page(const Page&)=delete;
        Page& operator=(const Page&)=delete;
        ~Page(){rlUnloadVertexArray(vao);rlUnloadVertexBuffer(vbo);}
        void write(int offset,const Vertex *p,int count){
            rlUpdateVertexBuffer(vbo,p,count*sizeof(Vertex),offset*sizeof(Vertex));
        }
    };
    std::vector<std::unique_ptr<Page>> pages;
public:
    // Split only on triangle boundaries. One page can share seven
    // transfers, so a street is usually drawn with a single call.
    static constexpr int step=147456;
    static constexpr int pageSize=step*7;
    static_assert(step%3==0);
    struct Mesh {
        struct Run {Page* page;int first,count;};
        std::vector<Run> runs;
        int count=0;
        Mesh()=default;
        Mesh(const Mesh&)=delete;
        Mesh& operator=(const Mesh&)=delete;
        ~Mesh(){reset();}
        void reset(){
            for(auto r:runs)r.page->holes.give(r.first,r.count);
            runs.clear();count=0;
        }
        void swap(Mesh& other){
            runs.swap(other.runs);std::swap(count,other.count);
        }
        int vertices()const{return count;}
        // The same visible interval can straddle upload pages. Advance
        // through the mesh in order and keep each page bound across gaps.
        template<class Draw>
        int draw(Draw issue)const{
            size_t index=0;
            int start=0;
            Page* bound=nullptr;
            int drawn=issue([&](int begin,int end){
                while(index<runs.size()&&start<end){
                    const auto& r=runs[index];
                    int l=std::max(start,begin),h=std::min(start+r.count,end);
                    if(h>l){
                        if(bound!=r.page){bound=r.page;rlEnableVertexArray(bound->vao);}
                        rlDrawVertexArray(r.first+(l-start),h-l);
                    }
                    if(start+r.count>end)break;
                    start+=r.count;
                    index++;
                }
            });
            if(bound)rlDisableVertexArray();
            return drawn;
        }
    };
    bool append(Mesh& dst,const Batch& src){
        int n=std::min(step,int(src.data.size())-dst.count);
        if(!n)return true;
        auto fill=[&](Page& page,int at){
            page.write(at,src.data.data()+dst.count,n);
            if(!dst.runs.empty()&&dst.runs.back().page==&page&&dst.runs.back().first+dst.runs.back().count==at)
                dst.runs.back().count+=n;
            else dst.runs.push_back({&page,at,n});
            dst.count+=n;
            return dst.count==int(src.data.size());
        };
        for(auto& page:pages){
            int at=page->holes.take(n);
            if(at>=0)return fill(*page,at);
        }
        auto& page=*pages.emplace_back(std::make_unique<Page>(pageSize));
        return fill(page,page.holes.take(n));
    }
    void upload(Mesh& dst,const Batch& src){
        dst.reset();
        while(!append(dst,src)){}
    }
    void trim(){
        bool spare=false;
        std::erase_if(pages,[&](const auto& page){
            if(!page->holes.empty())return false;
            if(spare)return true;
            spare=true;return false;
        });
    }
};
} // namespace gs
