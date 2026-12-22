#include "diagram.hpp"
using namespace lc;
int main(){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();Renderer re(gpu);re.init();Canvas cv;cv.init();
        auto out=gpu.target(1480,832);
        OrbitPlot chart;
        gr::Camera c{22,.18,0,.72};
        gr::Lens lens;lens.build(c);
        auto paths=lens.images(gr::beacon(c,{.18,.084}),4);
        chart.setup(c,{0,0,1480,832},1.46,.91,1.42,0);
        chart.render(re,out,1,40,.62f);
        cv.start(out);
        chart.axis(cv);
        for(int i=0;i<int(paths.size());i++)
            chart.trace(cv,paths[i].ray,pathColor(i),84,true);
        chart.marker(cv,chart.eye(),L"观测者",frost());
        chart.marker(cv,chart.screen(paths.front().ray.pts.back().p),L"光源",amber(),true);
        chart.insetCompass(cv,{50,782});
        cv.text(L"回声    /    一次闪光的四条路径",42,48,22,frost(),Face::Medium);
        cv.end();
        gpu.png(out,"qa/plot.png");
        return 0;
    }catch(const std::exception& e){printf("%s\n",e.what());return 1;}
}
