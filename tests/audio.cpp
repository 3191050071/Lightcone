#include "radio.hpp"
#include "sound.hpp"
#include <cstdio>
using namespace lc;
int wmain(int argc,wchar_t** argv){
    try{
        std::atomic_bool stop=false;
        for(int i=1;i<argc;++i){
            std::filesystem::path f=argv[i];
            auto source=audioFile(f,stop);
            auto dst=std::make_shared<fall::Transmission>(source);
            double error=0,energy=0;
            for(size_t j=0;j<dst->pcm.size();j+=193){
                auto d=dst->pcm[j];
                energy+=sq(double(d.l))+sq(double(d.r));
            }
            for(int n=0;n<=1024;n++){
                double k=double(n)/1024;
                double t=dst->inverse(k)*dst->total;
                error=std::max(error,std::abs(dst->source(dst->clock(t))-dst->sent*k));
            }
            printf("%s %d Hz %.6f s -> %.6f s  max seek error %.4g s\n",utf8(f.extension().wstring()).c_str(),source.rate,source.duration(),dst->heard,error);
            if(error>1.e-8||energy<1.e6)return 1;
        }
        auto tape=std::make_shared<fall::Transmission>(fall::Recording::score());
        SoundField sounds;
        sounds.input.tape=tape;
        sounds.input.volume=.79;
        std::vector<short> stream(1920);
        int peak=0;
        long total=0;
        for(int n=0;n<550;n++){
            sounds.input.playhead=n*.02;
            sounds.samples(stream.data(),960);
            if(n>32){
                for(int j=0;j<960;j++){
                    int idx=(n+3)*960+j;
                    auto s=tape->sample(idx);
                    peak=std::max(peak,std::abs(int(std::lround(s.l*.395))-stream[2*j]));
                    peak=std::max(peak,std::abs(int(std::lround(s.r*.395))-stream[2*j+1]));
                    ++total;
                }
            }
        }
        printf("%ld stereo samples, waveOut mixer max error vs source (16-bit code) %d\n",total,peak);
        if(peak>1)return 1;
        sounds.input.held=true;
        for(int n=0;n<11;n++)sounds.samples(stream.data(),960);
        if(*std::max_element(stream.begin(),stream.end())||*std::min_element(stream.begin(),stream.end()))return 1;
        printf("Muted while held. AUDIO_OK\n");
        return 0;
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 1;}
}
