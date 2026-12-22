#pragma once
#include "kerr.hpp"
#include <atomic>

namespace lc::gr {
// A finite, stationary source and a static detector. Shoot from the detector
// in polar coordinates (angle, log distance OUTSIDE the capture boundary).
// A reusable triangulation seeds Newton solves. No pre-recorded trajectories.
struct Image {
    Trace ray;
    double error=0;
    double logDist=0;
    double positionAngle=0;
    double areaFactor=0;  // signed d(solid angle on camera)/d(source sphere angle)
};
struct Lens {
    Camera camera;
    int cols=0,rows=0;
    double floorLog=-12.,ceilLog=1.60;
    std::vector<V3> atlas;
    V2 slope(V2 w)const{
        const V2 dir=circle(w.x);
        return dir*(boundary(camera,dir)*(1+std::exp(w.y)));
    }
    V2 coord(int i,int j)const{
        return {tau*(double)i/cols,mix(floorLog,ceilLog,(double)j/(rows-1))};
    }
    bool build(Camera c,int azCount=72,int rCount=78,const std::atomic<bool>* stop=nullptr){
        camera=c;cols=azCount;rows=rCount;
        atlas.resize(cols*rows);
        for(int i=0;i<cols;i++){
            if(stop&&stop->load())return false;
            V2 dir=circle(coord(i,0).x);
            const double bc=boundary(c,dir);
            for(int j=0;j<rows;j++){
                V2 p=dir*(bc*(1+std::exp(coord(i,j).y)));
                auto tr=trace<9>(c,p,false,.213);
                atlas[i*rows+j]=tr.escape?tr.exit:V3{};
            }
        }
        return true;
    }
    // Refine with high accuracy even if a lens-map sample used a coarse step.
    bool refine(V3 target,V3 ux,V3 uy,V2 w,Image& result)const{
        auto proj=[&](V2 w0)->V2 {
            auto r=trace<12>(camera,slope(w0),false);
            if(!r.escape||dot(r.exit,target)<.1)return {2,2};
            return {dot(r.exit,ux),dot(r.exit,uy)};
        };
        V2 f=proj(w);
        double det=0;
        for(int it=0;it<16;it++){
            if(dot(f,f)>1.1||!std::isfinite(f.x+f.y))return false;
            constexpr double dx=2.5e-5;
            V2 da=(proj(w+V2{dx,0})-proj(w-V2{dx,0}))/(2*dx);
            V2 db=(proj(w+V2{0,dx})-proj(w-V2{0,dx}))/(2*dx);
            det=cross(da,db);
            if(std::abs(det)<1.e-13)return false;
            if(norm(f)<1.e-9)break;
            V2 move={-cross(f,db)/det,-cross(da,f)/det};
            move=move/std::max({1.,std::abs(move.x)/.45,std::abs(move.y)/1.4});
            bool accepted=false;
            for(int s=0;s<7;s++){
                V2 attempt=w+move;
                if(attempt.y>floorLog-.5&&attempt.y<ceilLog+.4) {
                    auto g=proj(attempt);
                    if(dot(g,g)<dot(f,f)){
                        w=attempt;f=g;accepted=true;break;
                    }
                }
                move=move*.5;
            }
            if(!accepted)break;
        }
        if(norm(f)>2.e-7)return false;
        V2 screen=slope(w);
        auto path=trace<14>(camera,screen,true,.074);
        result.error=angle(path.exit,target);
        if(!path.escape||result.error>3.e-7)return false;
        result.logDist=w.y;result.positionAngle=w.x;
        const double b=norm(screen);
        result.areaFactor=-b*b/((1.+std::exp(-w.y))*std::pow(1+b*b,1.5)*det);
        result.ray=std::move(path);
        return true;
    }
    std::vector<Image> images(V3 source,int maxCount=8,const std::atomic<bool>* stop=nullptr)const{
        source=unit(source);
        V3 ux=unit(cross(std::abs(source.z)<.85?V3{0,0,1}:V3{1,0,0},source)), uy=cross(source,ux);
        std::vector<V2> seeds;
        auto tri=[&](int i,int j,int k,int l,int m,int n){
            V3 s0=atlas[(i%cols)*rows+j],s1=atlas[(k%cols)*rows+l],s2=atlas[(m%cols)*rows+n];
            if(dot(source,s0)<.25||dot(source,s1)<.25||dot(source,s2)<.25)return;
            V3 e=s1-s0,f=s2-s0;
            const double det=dot(cross(e,f),source);
            if(std::abs(det)<1e-15)return;
            double a=dot(cross(f,s0),source)/det;
            double b=dot(cross(s0,e),source)/det;
            if(std::min({a,b,1-a-b})<-.07)return;
            V2 w=coord(i,j)*(1-a-b)+coord(k,l)*a+coord(m,n)*b;
            for(auto s:seeds) if(norm(s-w)<.002)return;
            seeds.push_back(w);
        };
        for(int j=rows-2;j>=0;j--)for(int i=0;i<cols;i++){
            tri(i,j,i+1,j,i+1,j+1);
            tri(i,j,i+1,j+1,i,j+1);
        }
        std::vector<Image> hits;
        auto solve=[&](V2 w){
            Image r;
            if(!refine(source,ux,uy,w,r))return;
            for(auto& h:hits) if(norm(h.ray.screen-r.ray.screen)<2e-8)return;
            hits.push_back(std::move(r));
        };
        for(V2 seed:seeds){
            if(stop&&stop->load())return {};
            solve(seed);
        }
        // Near a caustic two roots may lie in a single folded cell.
        // Search isolated angular-distance minima as secondary seeds.
        if(hits.size()<4){
            for(int i=0;i<cols;i++)for(int j=1;j<rows-1;j++){
                const double v=dot(atlas[i*rows+j],source);
                if(v<.993)continue;
                bool peak=true;
                for(int u=-1;u<=1;u++)for(int b=-1;b<=1;b++)
                    if(dot(atlas[((i+cols+u)%cols)*rows+j+b],source)>v)peak=false;
                if(peak)solve(coord(i,j));
            }
        }
        std::sort(hits.begin(),hits.end(),[](const Image& a,const Image& b){return a.ray.time<b.ray.time;});
        if(int(hits.size())>maxCount)hits.resize(maxCount);
        return hits;
    }
};
inline V3 beacon(Camera c,V2 offset){return unit(c.frame().xyz(-1,offset.x,offset.y));}
} // namespace lc::gr
