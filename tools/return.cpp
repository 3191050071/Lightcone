#include "story.hpp"
#include <fcntl.h>
#include <io.h>
#include <cstdio>
using namespace lc;
int main(int argc,char** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        _setmode(_fileno(stdout),_O_BINARY);
        bool proof=argc<2||std::string_view(argv[1])=="proof";
        int w=argc>2?std::atoi(argv[2]):896,h=w*9/16;
        int frames=argc>3?std::atoi(argv[3]):60,spp=argc>4?std::atoi(argv[4]):4;
        if(w%32||w<320||w>7680||frames<1||frames>120||spp<1||spp>64)return 2;
        fs::create_directories("qa/letter");
        Graphics g;g.init();Renderer re(g);re.init();
        RenderSet scene;Canvas cv;cv.init();auto surface=g.target(w,h);
        fall::Transmission t(fall::Recording::score());
        if(proof){
            for(int i:{21,64,124,164,195,224,254,276,315,350,366,382,406,421,430,438}){
                fall::renderMoment(re,cv,scene,surface,t,i*.1,spp,frames);
                g.png(surface,fs::path("qa/letter")/fmt(L"view%04d.png",i));
            }
        }else{
            if(std::string_view(argv[1])!="video")return 2;
            int begin=argc>5?std::atoi(argv[5]):0,end=argc>6?std::atoi(argv[6]):frames*45;
            double start=now();
            for(int k=begin;k<end;k++){
                fall::renderMoment(re,cv,scene,surface,t,double(k)/frames,spp,frames);
                auto bgra=g.read<uint32_t>(surface);
                if(std::fwrite(bgra.data(),4,bgra.size(),stdout)!=bgra.size())throw std::runtime_error("Video pipe closed");
                if((k+1)%frames==0){
                    std::fprintf(stderr,"Frame %d/%d  %.2f fps  %.1f s\n",k+1,end,(k-begin+1)/(now()-start),now()-start);
                    std::fflush(stderr);
                }
            }
        }
        std::fflush(stdout);return 0;
    }catch(const std::exception& e){std::fprintf(stderr,"Error %s\n",e.what());return 1;}
}
