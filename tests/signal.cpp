#include "letter.hpp"
#include <cstdio>
using namespace lc;
using namespace lc::fall;
inline void wave(const char* file,const Transmission& t){
    std::ofstream f(file,std::ios::binary);
    f.exceptions(std::ios::failbit|std::ios::badbit);
    unsigned header[]={0x46464952,36u+unsigned(t.pcm.size())*4,0x45564157,0x20746D66,16,0x20001,48000,192000,0x100004,0x61746164,unsigned(t.pcm.size())*4};
    f.write((const char*)header,sizeof header);
    f.write((const char*)t.pcm.data(),t.pcm.size()*4);
}
int main(){
    try{
        fs::create_directories("qa/letter");
        auto start=now();
        Recording song=Recording::score();
        Transmission t(song);
        printf("r start %.10f M, emitted %.8f s, received %.9f s, total %.3f s, elapsed %.3f s\n",t.dist,t.sent,t.heard,t.total,now()-start);
        printf("Horizon %.9f s after first sample (%.9f s on ship), %.9f s left from transmitter, %.9f s left to hear\n",t.horizon,t.source(t.horizon),t.sent-t.source(t.horizon),t.heard-t.horizon);
        wave("qa/letter/Received.wav",t);
        double err=0;
        for(int i=1;i<5000;i++){
            double a=i*t.heard/5000.;
            double b=(t.source(a+.000002)-t.source(a-.000002))/.000004;
            err=std::max(err,std::abs(b-pitch(t.radiusAt(a))));
        }
        printf("Maximum rate error (central difference) %.5g\n",err);
        if(err>1.e-7||std::abs(t.source(t.heard)-24.)>.00001||std::abs(t.radiusAt(t.horizon)-2.)>1.e-8)return 1;
        // Generate a true 440 Hz source at different sample rates and locate
        // each received crossing with sub-sample precision. Verify both
        // channels and the time of the last complete period.
        for(int rate:{8000,44100,48000,96000,192000}){
            Recording p;p.rate=rate;
            for(int i=0;i<rate*4;i++){
                auto h=short(std::lround(std::sin(tau*i*440./rate)*19500));
                p.data.push_back({h,short(-h)});
            }
            Transmission q(p);
            int n=0,diff=0;
            double peak=0;
            for(int i=1;i<int(q.pcm.size());i++){
                auto a=q.pcm[i-1],b=q.pcm[i];
                diff=std::max(diff,std::abs(b.l+b.r));
                if(a.l<0&&b.l>=0){
                    double when=(i-1+double(a.l)/(a.l-b.l))/48000.-q.intro;
                    double phase=q.source(when)*440.;
                    if(phase>2.&&phase<1758.)peak=std::max(peak,std::abs(phase-std::round(phase)));
                    n++;
                }
            }
            printf("Input %6d Hz  440 Hz x4s -> %.7f s. Rising edges %d  max phase error %.3g cycles  channel sum %d\n",rate,q.heard,n,peak,diff);
            if(n<1758||n>1762||peak>.0002||diff)return 2;
        }
        printf("SIGNAL_OK\n");
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 1;}
    return 0;
}
