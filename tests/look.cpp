#include "gpu.hpp"
using namespace lc;
int main(int argc,char**argv){
    try{
        double t=now();
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();Renderer render(gpu);render.init();
        gpu.flush();
        printf("GPU %ls initialized in %.2fms\n",gpu.adapter.c_str(),1e3*(now()-t));fflush(stdout);
        Draw d{};
        int w=1440,h=810,spp=2,n=1;
        std::string stem="qa/look";
        for(int i=1;i<argc-1;i+=2){
            std::string key=argv[i];
            float f=float(std::atof(argv[i+1]));
            if(key=="w")w=int(f);
            if(key=="h")h=int(f);
            if(key=="out")stem=argv[i+1];
            if(key=="r")d.camera.x=f;
            if(key=="lat")d.camera.y=f;
            if(key=="az")d.camera.z=f;
            if(key=="a")d.camera.w=f;
            if(key=="fov")d.lens.x=f;
            if(key=="roll")d.lens.y=f;
            if(key=="ev")d.lens.w=f;
            if(key=="spp")spp=int(f);
            if(key=="t")d.clock.x=f;
            if(key=="step")d.clock.y=f;
            if(key=="bloom")d.clock.w=f;
            if(key=="disk")d.clock.z=f;
            if(key=="shift")d.flags.y=f;
            if(key=="mode")d.flags.x=f;
            if(key=="temp")d.disk.w=f;
            if(key=="corona")d.fx.y=f;
            if(key=="sky")d.back.w=f;
            if(key=="x")d.shift.x=f;
            if(key=="y")d.shift.y=f;
            if(key=="n")n=int(f);
        }
        auto out=gpu.target(w,h);
        RenderSet s;
        render.still(s,d,out,1);
        gpu.flush();t=now();
        for(int i=0;i<n;i++) {
            d.clock.x+=.012f;
            render.still(s,d,out,spp);
            if(i%8==7)gpu.flush();
        }
        gpu.flush();
        printf("%dx%d x %d / %d frames %.3f ms\n",w,h,spp,n,1000*(now()-t)/n);
        gpu.png(out,fs::path(stem+".png"));
        return 0;
    }catch(const std::exception& e){
        printf("Error: %s\n",e.what());return 1;
    }
}
