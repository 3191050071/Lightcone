#include <chrono>
#include <cstdio>
#include "shoot.hpp"
using namespace lc;
using namespace lc::gr;
static double ms(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(){
    int fail=0;
    for(double a:{.0,.3,.72,-.85,.98}) {
        Camera c{22,.18,0,a};
        Lens l;
        double start=ms();l.build(c);printf("a=%.3f, table %.2fms\n",a,ms()-start);
        start=ms();
        auto images=l.images(beacon(c,{.18,.084}));
        printf("%d solutions, %.2f ms\n",int(images.size()),ms()-start);
        for(auto& im:images){
            auto& p=im.ray;
            printf("[%+.6f,%+.6f] t=%.6f (%.4fs), loops=%.3f error %.2grad d=%.3g area %.2g\n",p.screen.x,p.screen.y,
                p.time,(p.time-images.front().ray.time)*c.staticRate()*1e5*sunSeconds,p.turns(),im.error,std::exp(im.logDist),im.areaFactor);
        }
        double worst=0,largest=0,maxt=0;int count=0,mi=100;
        start=ms();
        for(int i=0;i<45;i++){
            double rot=tau*i/45;
            V2 off=circle(rot)*(.012+.285*fract(.7536*i));
            auto paths=l.images(beacon(c,off),4);
            mi=std::min(mi,int(paths.size()));
            if(paths.size()<3){printf("FAIL insufficient images %.3f %.3f\n",off.x,off.y);++fail;}
            for(auto& path:paths){
                worst=std::max(worst,path.error);largest=std::max(largest,norm(path.ray.screen));
                maxt=std::max(maxt,path.ray.time-paths.front().ray.time);
                ++count;
            }
        }
        printf("45 sources, min found %d, total %d, avg solve %.3fms, max offset=%.4f time diff=%.3f max miss %.3grad\n",
            mi,count,(ms()-start)/45,largest,maxt,worst);
    }
    printf("Result %s\n",fail?"FAIL":"PASS");return fail?1:0;
}
