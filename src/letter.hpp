#pragma once
#include "descent.hpp"
#include <memory>
#include <atomic>
namespace lc::fall {
// A stationary transmitter at 80M emits a stereo waveform by modulating
// radial ingoing light. A recording is aligned so its last source sample
// arrives at r=.12M. No time-stretch or artificial pitch envelope is used.
struct Stereo { short l=0,r=0; };
static_assert(sizeof(Stereo)==4);
struct Recording {
    std::vector<Stereo> data;
    int rate=48000;
    std::wstring name=L"回信";
    bool own=false;
    double duration()const{return double(data.size())/rate;}
    static Recording score(){
        Recording a;
        HMODULE mod=GetModuleHandleW(nullptr);
        HRSRC bytes=FindResourceW(mod,MAKEINTRESOURCEW(202),RT_RCDATA);
        constexpr size_t len=48000*24;
        a.data.resize(len);
        if(bytes){
            const void* ptr=LockResource(LoadResource(mod,bytes));
            if(!ptr||SizeofResource(mod,bytes)!=len*4)throw std::runtime_error("Invalid audio resource");
            std::memcpy(a.data.data(),ptr,len*4);
        }else{
            std::ifstream input("data/letter.pcm",std::ios::binary);
            if(!input.read((char*)a.data.data(),len*4))throw std::runtime_error("Missing audio resource");
        }
        return a;
    }
};
// Windowed-sinc interpolation with 24 taps. For high-rate audio the
// cutoff uses the largest derivative of the emission-time mapping.
struct Kernel {
    static constexpr int radius=12,phases=1024;
    std::vector<std::array<float,2*radius>> weights;
    explicit Kernel(double ratio):weights(phases+1){
        double f=std::min(1.,.96/std::max(.001,ratio));
        for(int n=0;n<=phases;n++){
            auto& k=weights[n];double total=0;
            for(int i=0;i<2*radius;i++){
                double x=i+1-radius-double(n)/phases;
                double win=.42+.5*std::cos(pi*x/radius)+.08*std::cos(2*pi*x/radius);
                k[i]=float(win*(x==0?f:std::sin(pi*x*f)/(pi*x)));
                total+=k[i];
            }
            for(auto& v:k)v=float(v/total);
        }
    }
    Stereo at(const Recording& source,double u,double gain)const{
        int i=int(std::floor(u));
        int first=i+1-radius;
        auto& k=weights[int((u-i)*phases+.5)];
        float l=0,r=0;
        int hi=std::min(2*radius,int(source.data.size())-first);
        for(int j=std::max(0,-first);j<hi;j++){
            auto s=source.data[first+j];
            l+=k[j]*s.l;r+=k[j]*s.r;
        }
        return {short(std::lround(clamp(l*gain,-32767.,32767.))),
                short(std::lround(clamp(r*gain,-32767.,32767.)))};
    }
};
struct Transmission {
    static constexpr int rate=48000;
    static constexpr double intro=.65;
    std::vector<Stereo> pcm;
    std::array<float,420> wave{};
    std::wstring title;
    bool own=false;
    double dist=0,sent=0,heard=0,total=0,horizon=0,atEnd=0,units=0;
    double sourceAt(double r)const{return sent-(atEnd-ingoing(r))*units;}
    double radiusAt(double t)const{
        double left=untilZero(endR)+(heard-clamp(t,0.,heard))/seconds();
        return std::cbrt(4.5*left*left);
    }
    double clock(double t)const{return clamp(t-intro,0.,heard);}
    double source(double age)const{return clamp(sourceAt(radiusAt(age)),0.,sent);}
    double inverse(double fraction)const{
        double lo=0,hi=heard;
        for(int i=0;i<36;i++){
            double mid=.5*(lo+hi);
            if(source(mid)<fraction*sent)lo=mid;
            else hi=mid;
        }
        return (intro+.5*(lo+hi))/total;
    }
    Stereo sample(int i)const{return i>=0&&i<int(pcm.size())?pcm[i]:Stereo{};}
    explicit Transmission(const Recording& in,const std::atomic_bool* cancel=nullptr){
        if(in.rate<8000||in.rate>192000)throw std::runtime_error("Unsupported sampling frequency");
        sent=in.duration();own=in.own;title=in.name;
        if(sent<.25||sent>30.001)throw std::runtime_error("Invalid duration");
        units=seconds()*std::sqrt(1.-2./shipR);atEnd=ingoing(endR);
        double lo=endR,hi=startR;
        for(int j=0;j<64;j++){
            double mid=(lo+hi)*.5;
            if(sourceAt(mid)>0)lo=mid;else hi=mid;
        }
        dist=(hi+lo)*.5;
        heard=(untilZero(dist)-untilZero(endR))*seconds();
        horizon=(untilZero(dist)-untilZero(2.))*seconds();
        total=std::ceil(intro+heard+1.65);
        pcm.resize(size_t(total*rate));
        Kernel sinc(pitch(dist)*in.rate/rate);
        double maxValue=0;
        int first=int(intro*rate);
        size_t num=size_t(std::ceil(rate*heard));
        for(size_t i=0;i<num;i++){
            if((i&8191)==0 && cancel && cancel->load())return;
            double elapsed=double(i)/rate;
            double a=source(elapsed);
            double gain=own?.87*smooth(0.,.04,elapsed)*smooth(0.,.068,heard-elapsed):1.;
            Stereo h=sinc.at(in,a*in.rate,gain);
            pcm[first+i]=h;
        }
        // A short RMS window at each tick, on the emitter's own time axis.
        int span=std::min(int(in.data.size()/wave.size()/2),in.rate/200);
        for(size_t i=0;i<wave.size();i++){
            int j=int((i+.5)*in.data.size()/wave.size());
            double square=0;
            for(int k=j-span;k<j+span;++k){
                auto ab=in.data[size_t(k)];
                square+=sq(double(ab.l))+sq(double(ab.r));
            }
            wave[i]=float(square/(4.*span*32768.*32768.));
            maxValue=std::max(maxValue,double(wave[i]));
        }
        for(auto& v:wave)v=float(std::pow(v/std::max(.000001,maxValue),.57));
    }
    // The observing worldline is fixed. Only the camera orientation and
    // angular field of view are choreographed here.
    Drop pose(double playhead)const{
        Drop p;
        double t=clock(playhead),progress=t/heard;
        p.pos=depth(radiusAt(t));
        p.zoom=.834+.27*ease(progress*1.23);
        double wind=ease((progress-.345)/.40);
        p.yaw=pi*wind-.19*std::sin(progress*tau*1.4)*(1-wind)*smooth(.072,.243,progress);
        p.pitchAngle=.111*std::sin(4.3*progress+.2)*(1-.79*wind);
        p.bank=-.165+.255*std::sin(5.*progress+.24);
        p.goalPitch=p.pitchAngle;p.goalYaw=p.yaw;p.view=3;
        p.signal=1;
        return p;
    }
    Draw shot(double playhead,float aspect)const{
        auto d=pose(playhead).draw(aspect);
        d.camera.z=3.51f;
        d.display.x=float(source(clock(playhead)));
        d.lens.w-=.22f;
        return d;
    }
};
using Tape=std::shared_ptr<const Transmission>;
struct Letter {
    Tape tape;
    double time=0;
    bool free=false;
    Drop pose;
    bool active()const{return bool(tape);}
    bool finished()const{return tape&&time>=tape->total-1.e-6;}
    void begin(Tape data){
        tape=std::move(data);time=0;free=false;
        pose=tape->pose(0.);
    }
    void close(){tape.reset();free=false;time=0.;}
    void seek(double x){
        time=tape->total*sat(x);
        if(!free)pose=tape->pose(time);
        else pose.pos=tape->pose(time).pos;
    }
    void update(double dt,bool& paused){
        if(!tape)return;
        seek((time+(paused?0.:dt))/tape->total);
        pose.relax(dt);
        if(time>=tape->total-1.e-8)paused=true;
    }
    Draw draw(float aspect)const{
        if(finished()){
            auto d=tape->shot(.88*tape->heard,aspect);
            d.lens.w-=.78f;d.back.z=0;return d;
        }
        if(!free)return tape->shot(time,aspect);
        auto d=pose.draw(aspect);
        d.camera.z=3.51f;
        d.display.x=float(tape->source(tape->clock(time)));
        d.lens.w-=.22f;
        return d;
    }
};
} // namespace lc::fall
