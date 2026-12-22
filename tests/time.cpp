#include "lab.hpp"
#include <cstdio>
using namespace lc;
int main(){
    Lab l;
    l.go(Mode::Time);
    auto& t=l.projector;
    printf("Default: delta=%.9f s tA=%.9f tB=%.9f\n",t.delta(),t.frameTime(0),t.frameTime(1));
    int attempts=0,fail=0,hidden=0;
    double maxError=0,maxStep=0,t0=now();
    for(double ar:{.5625,1.,16./9,2.35})for(double size:{.52,1.,1.24}){
        t.video=true;t.videoAspect=ar;t.videoDuration=8;t.videoFrames=192;
        t.size=size;
        double rx=0,ry=0;
        int misses=0;
        double dMax=0;
        for(int i=0;i<10;i++)for(int j=0;j<7;j++){
            auto start=now();attempts++;
            bool ok=t.aim({i/9.,j/6.});
            maxStep=std::max(maxStep,now()-start);
            if(!ok){fail++;continue;}
            auto d=l.renderDraw(986.f/810);
            for(int q=0;q<2;q++){
                auto& image=t.images[q];
                auto p=d.project(image.ray.screen,{0,0,986,810});
                rx=std::max(rx,std::abs(p.x-493));ry=std::max(ry,std::abs(p.y-405+23));
                if(p.x<11||p.x>975||p.y<70||p.y>678){misses++;hidden++;}
                maxError=std::max(maxError,norm(t.uv(image.ray.exit)-t.probe));
            }
            t.mass=140000.;t.scrub(.61);
            double A=t.frameTime(0),B=t.frameTime(1);
            if(std::abs(A-.61*t.period())>1.e-8||std::abs(std::remainder(B-A+t.delta(),t.period()))>1.e-9)fail++;
            dMax=std::max(dMax,t.delta());
        }
        printf("aspect %.4f x %.2f  max image radius %.1f,%.1f px  hidden %d  max delta %.6f s\n",ar,size,rx,ry,misses,dMax);fflush(stdout);
    }
    printf("Attempts %d failed %d out of bounds %d. Worst probe offset %.4g. Mean %.3f ms. Slowest %.3f ms\n",
        attempts,fail,hidden,maxError,1000*(now()-t0)/attempts,1000*maxStep);
    t.video=true;t.videoDuration=12./24.;t.videoFrames=12;
    t.reset();
    bool valid=t.phase>=0&&t.phase<t.videoDuration&&t.frameTime(0)<t.videoDuration;
    printf("Paused reset on 0.5 s movie: phase %.9f s, %s\n",t.phase,valid?"OK":"FAIL");
    if(!valid||fail||hidden||maxError>1.e-5)return 1;
    printf("TIME_OK\n");return 0;
}
