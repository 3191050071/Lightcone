#include "settings.hpp"
#include <cstdio>
using namespace lc;
int main(int argc,char** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();
        Renderer r(gpu);r.init();
        Desk ui;ui.cv.init();
        ui.script=true;
        std::string adapter=utf8(gpu.adapter);
        printf("GPU: %s. Off-screen, vsync off, UI on. Timed in blocks of 12 with an explicit GPU fence.\n",adapter.c_str());
        int count=argc>1?clamp(std::atoi(argv[1]),2,24):6;
        int index=0;
        auto run=[&](int width,int grade,int id){
            auto surface=gpu.target(width,width*9/16);
            ui.quality=grade;
            ui.change(Mode(id));
            if(id==5){ui.a.micro.setup(3);ui.a.paused=false;}
            if(id==6)ui.a.drop.pos=fall::depth(2.);
            auto render=[&](){
                if(id==0)ui.a.aim.camera.z+=.0034f;
                if(id==3)ui.a.sky.camera.z+=.0034f;
                ui.tick(1./60);ui.render(r,surface);
            };
            for(int i=0;i<12;++i)render();
            gpu.flush();
            double begin=now();double maxMs=0;
            for(int j=0;j<count;j++){
                double t=now();
                for(int k=0;k<12;++k)render();
                gpu.flush();
                maxMs=std::max(maxMs,(now()-t)*1000/12);
            }
            double avg=(now()-begin)*1000/(12.*count);
            printf("Mode %d  quality %d  %dx%d  traced %ux%u  %.2f ms/frame  %.1f fps  worst block %.2f ms/frame\n",
                id+1,grade,width,width*9/16,ui.scene.a.width,ui.scene.a.height,avg,1000/avg,maxMs);fflush(stdout);
            ui.cv.detach();
            index++;
        };
        for(int m=0;m<7;m++)run(1920,1,m);
        for(int grade=0;grade<3;grade++)run(2560,grade,0);
        if(index!=10||FAILED(gpu.dev->GetDeviceRemovedReason()))return 1;
        printf("PERF_OK\n");return 0;
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 2;}
}

