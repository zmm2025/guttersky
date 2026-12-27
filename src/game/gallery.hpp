#pragma once
#include "survey.hpp"
namespace gs::routes {

// Only connect surveyed junctions. Two walkways that happen to pass
// close in plan may be on different storeys, or separated by a handrail.
struct Gallery {
    struct Edge {int a,b;};
    std::vector<V> points;
    std::vector<Edge> edges;
    int vertex(V p){
        for(int i=0;i<int(points.size());++i)if(len2(points[i]-p)<sq(.041f))return i;
        points.push_back(p);
        return int(points.size())-1;
    }
    void add(const std::vector<V>& path){
        int prev=-1;
        for(V q:path){
            int at=vertex(q);
            if(prev>=0&&at!=prev)edges.push_back({prev,at});
            prev=at;
        }
    }
    explicit Gallery(const PublicStair& stair){
        add(stair.up);
        add(stair.down);
        for(auto& branch:stair.branches)add(branch);
    }
    // Split the edge at the projected footfall. A second mark on the
    // same flight can now reach it without running to the next landing.
    int join(V p){
        int best=-1;
        V at{};
        float dist=1.e16f;
        for(int i=0;i<int(edges.size());i++){
            auto [a,b]=edges[i];
            V d=points[b]-points[a];
            V q=points[a]+d*sat(dot(p-points[a],d)/len2(d));
            if(float value=len2(p-q);value<dist){best=i;at=q;dist=value;}
        }
        if(best<0)return -1;
        int hit=vertex(at);
        auto [a,b]=edges[best];
        if(hit!=a&&hit!=b){
            edges[best].b=hit;
            edges.push_back({hit,b});
        }
        return hit;
    }
    std::vector<V> between(V from,V to){
        int start=join(from),end=join(to);
        if(start<0||end<0)return {};
        std::vector<float> cost(points.size(),1.e19f);
        std::vector<int> previous(points.size(),-1);
        using Arrival=std::pair<float,int>;
        std::priority_queue<Arrival,std::vector<Arrival>,std::greater<Arrival>> open;
        cost[start]=0;
        open.emplace(0,start);
        while(!open.empty()){
            auto [distance,i]=open.top();
            open.pop();
            if(distance>cost[i])continue;
            if(i==end){
                std::vector<V> path;
                for(int j=end;j>=0;j=previous[j])path.push_back(points[j]);
                std::reverse(path.begin(),path.end());
                return path;
            }
            for(auto [a,b]:edges){
                if(a!=i&&b!=i)continue;
                int j=i==a?b:a;
                V d=points[j]-points[i];
                float next=distance+len(d)+std::max(d.y,0.f);
                if(next>=cost[j])continue;
                cost[j]=next;previous[j]=i;
                open.emplace(next,j);
            }
        }
        return {};
    }
};
} // namespace gs::routes
