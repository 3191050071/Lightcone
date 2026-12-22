#include "descent.hpp"
#include <cstdio>
using namespace lc;
int main(){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();
        Renderer re(gpu);re.init();
        fs::create_directories("qa/fall");
        RenderSet seq;auto surface=gpu.target(1024,576);
        fall::Drop drop;
        for(int i=0;i<8;i++){
            const double r[]={16,8,6,3,2,1,.50,.12};
            drop.pos=fall::depth(r[i]);
            for(int j=0;j<3;j++){
                drop.view=j;drop.yaw=j==1?pi:0.;
                auto d=drop.draw(16.f/9);
                d.clock.y=.1f;
                re.still(seq,d,surface,4);
                gpu.png(surface,fs::path("qa/fall")/("shot"+std::to_string(i)+std::to_string(j)+".png"));
            }
            printf("r %.8f shadow %.8f deg proper %.8f s pitch %.8f Hz\n",drop.radius(),deg(fall::shadow(drop.radius())),
                fall::seconds()*fall::untilZero(drop.radius()),440*fall::pitch(drop.radius()));fflush(stdout);
        }
        return 0;
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 1;}
}
