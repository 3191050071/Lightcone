#include "video.hpp"
#include <iostream>
using namespace lc;
int wmain(int argc,wchar_t** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();Renderer re(gpu);re.init();
        Desk d;d.cv.init();d.script=true;
        VideoJob job;
        if(argc<2)return 2;
        for(int i=1;i<argc;i++){
            fs::path f=argv[i];
            double start=now();
            job.begin(f);
            job.task.join();
            auto& c=job.clip;
            if(!job.error.empty())throw std::runtime_error(job.error);
            const int count=int(c.frames.size());
            std::cout<<utf8(f.wstring())<<" "<<c.w<<"x"<<c.h<<" rot="<<c.rotation<<" frames="<<count
                    <<" seconds="<<c.duration()<<" decode ms="<<(now()-start)*1000<<"\n";
            start=now();
            c.upload(re,d,f);
            d.noticeEnd=-1;
            auto target=gpu.target(1440,810);
            d.a.projector.scrub(.123);
            d.render(re,target,4);
            gpu.png(target,fs::path("qa")/(f.stem().wstring()+L"-video.png"));
            auto raw=gpu.target(c.w,c.h);
            Draw shot=d.visible;
            shot.view={float(c.w),float(c.h),0,0};
            double worst=0;
            for(int k:{0,1,count/2,count-1}){
                shot.display.w=float(double(k)/Clip::hz);
                re.quad(raw,re.filmShader.Get(),shot);
                auto frame=gpu.read<uint32_t>(raw);
                for(UINT j=0;j<c.w*c.h;j++)for(UINT n=0;n<24;n+=8)
                    worst=std::max(worst,std::abs(double((c.frames[k][j]>>n)&255)-double((frame[j]>>n)&255)));
                if(k==0)gpu.png(raw,fs::path("qa")/(f.stem().wstring()+L"-frame.png"));
            }
            std::cout<<"max GPU 8-bit code error = "<<worst<<", upload+test time="<<(now()-start)*1000<<" ms\n";
            if(worst>3)return 1;
            if(f.stem()==L"tall"&&count!=Clip::cap)return 1;
        }
        std::cout<<"VIDEO_OK\n";
        return 0;
    }catch(const std::exception& exc){std::cout<<"EXCEPTION "<<exc.what()<<"\n";return 1;}
}

