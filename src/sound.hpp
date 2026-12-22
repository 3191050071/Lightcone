#pragma once
#include "letter.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <deque>
#include <memory>
#pragma comment(lib,"winmm.lib")
namespace lc {
// Original procedural sound design, not a recording of astronomical waves.
// The sound of the four light arrivals is panned by their image positions.
struct SoundField {
    static constexpr int rate=48000;
    struct Partial {
        double angle=0,inc=0,gain=0,damping=0,attack=0;
        float left=0,right=0;
    };
    struct Delay {
        std::vector<float> tape;
        size_t index=0;
        float low=0;
        Delay(int n):tape(n){}
        float pop()const{return tape[index];}
        void push(float value){
            low+=.29f*(value-low);tape[index]=low;
            index++;if(index>=tape.size())index=0;
        }
    };
    std::array<Delay,6> lines{{6131,8501,9533,11383,15739,19843}};
    std::array<Partial,80> voices{};
    double t=0,phase=0,shadow=0,fader=0,tilt=0,barTime=0;
    float air=0,deep=0;
    double beaconPhase=0,beaconGain=0,beaconHz=0;
    fall::Tape lastTape;
    int play=0;
    double toFilm=0,signalLevel=0;
    bool wasHeld=false;
    uint32_t rng=0x12cc85;
    int tick=0;
    struct Control {
        double spin=.32,elev=.084,pitch=0,volume=1;
        bool lab=false;
        fall::Tape tape;
        double playhead=0;
        bool held=false;
    } input;
    double random(){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return double(rng)/4294967296.0;
    }
    void tone(double hz,double amplitude,double life,double pan,double fade=.006){
        auto iter=std::min_element(voices.begin(),voices.end(),[](auto& a,auto& b){return a.gain<b.gain;});
        pan=clamp(pan,-.97,.97);
        *iter={0,tau*hz/rate,amplitude,std::exp(-6.5/(life*rate)),1/(fade*rate),
            float(std::sqrt(.5-.5*pan)),float(std::sqrt(.5+.5*pan))};
    }
    void chime(double hz,double amp,double life,double pan){
        tone(hz,amp,life,pan);
        tone(hz*1.0017,amp*.31,life*1.14,-pan*.8,.02);
        tone(hz*2.002,amp*.22,life*.68,pan,.004);
        tone(hz*3.99,amp*.06,life*.21,-pan*.7);
    }
    void effect(int id,float pan=0){
        if(id>=10&&id<14){
            const double f[]={293.665,440.,587.33,879.46};
            chime(f[id-10],.186,3.5,pan);
            tone(f[id-10]*.5,.096,1.1,-pan*.7);
        }else if(id==4){
            chime(146.835,.13,3.5,0);
            tone(55,.19,2.4,.05,.019);
        }else if(id==1){
            tone(293.665,.072,.74,-.25);
            tone(440.0,.063,1.18,.15);
        }else if(id==2){
            chime(493.88,.075,2.2,.2);
        }else if(id==0){
            tone(585.0,.063,.235,-.1,.003);
            tone(876.,.031,.186,.22,.0026);
        }
    }
    void pulse(){
        constexpr int notes[]={0,7,14,16,19,12,9,7, -3,4,12,16,19,16,12,4, -5,2,7,11,14,16,14,7, -2,5,9,12,14,9,5,2};
        int slot=tick%32;
        double f=73.4162*std::exp2(notes[slot]/12.);
        if(slot%8==0){
            tone(f,.098,17.5,-.32,1.85);
            tone(f*1.003,.085,16.,.58,2.2);
            tone(f*1.5,.037,19.2,.23,2.3);
            tone(f*2.996,.038,18.3,-.19,2.7);
        }
        if(tick%4==1||tick%8==6){
            double oct=(tick%11<=5?1.:2.);
            double pos=(random()-.5)*1.35;
            tone(oct*f,.042,6.4,pos,.21);
            tone(oct*f*1.0008,.023,6.85,-pos,.197);
            tone(oct*f*2.,.009,3.2,.12,.10);
        }
        ++tick;barTime+=1.36;
    }
    void samples(short* out,int count){
        // Three 20 ms blocks are normally ahead of us on the output device.
        // Play at exactly 48 kHz. Re-anchor on seeks or after a long stall.
        if(input.tape){
            int target=int(std::lround((input.playhead+.060)*rate));
            if(input.tape!=lastTape||input.held!=wasHeld||std::abs(target-play)>.092*rate){
                play=target;signalLevel=0.;
            }
        }
        lastTape=input.tape;wasHeld=input.held;
        for(int i=0;i<count;i++){
            if(t>=barTime)pulse();
            fader+=(input.volume-fader)*.00034;
            shadow+=(input.spin-shadow)*.000093;
            tilt+=(input.elev-tilt)*.000054;
            double s=0;
            if(input.lab)s=.56;
            phase+=tau*(36.7081+.16*std::sin(t*.52)+.34*shadow)/rate;
            if(phase>tau)phase-=tau;
            double noise=(random()-.5);
            air+=.035f*(float(noise)-air);deep+=.002f*(float(noise)-deep);
            double wind=(air-deep)*(.082+.058*std::cos(.51*t+tilt));
            double pulseTone=std::sin(phase)*(.055+.021*std::sin(t*.53))+
                std::sin(phase*3.+std::sin(.7*t))*.009;
            double left=(pulseTone+wind)*(1.-s);
            double right=(pulseTone-wind*.46)*(1.-s);
            for(auto& v:voices)if(v.gain>1.e-5){
                const double sample=v.gain*std::sin(v.angle)*std::min(1.,v.angle/v.inc*v.attack);
                left+=sample*v.left;right+=sample*v.right;
                v.angle+=v.inc;
                v.gain*=v.damping;
            }
            // The uplink tone uses the instantaneous radial frequency shift.
            // Interpolation keeps manual seeking and source toggles click-free.
            beaconGain+=((input.pitch>0?1.:0.)-beaconGain)*.0011;
            if(input.pitch>0){
                if(beaconGain<.002||beaconHz<=0)beaconHz=input.pitch;
                beaconHz+=(input.pitch-beaconHz)*.0018;
            }
            if(beaconGain>1.e-5){
                beaconPhase+=tau*beaconHz/rate;
                if(beaconPhase>=tau)beaconPhase-=tau;
                double link=.12*beaconGain*(std::sin(beaconPhase)+.068*std::sin(beaconPhase*2.));
                left=left*(1-.72*beaconGain)+link;right=right*(1-.72*beaconGain)+link;
            }
            float sum=0,l=0,r=0;
            for(size_t k=0;k<lines.size();k++){
                auto v=lines[k].pop();sum+=v;
                if(k%2)l+=v;else r+=v;
            }
            for(size_t k=0;k<lines.size();k++){
                const float f=float(k%2?right:left);
                lines[k].push(.57f*(sum/3-lines[k].pop())+.32f*f);
            }
            left=(left+.39*l)*fader;right=(right+.39*r)*fader;
            toFilm+=((input.tape?1.:0.)-toFilm)*.0025;
            signalLevel+=((input.held?0.:1.)-signalLevel)*.006;
            double lOut=30720*std::tanh(left*1.22)*(1-toFilm);
            double rOut=30720*std::tanh(right*1.22)*(1-toFilm);
            if(input.tape){
                auto frame=input.tape->sample(play++);
                double gain=(input.tape->own?.81:.50)*signalLevel*toFilm*fader;
                lOut+=gain*frame.l;rOut+=gain*frame.r;
            }
            out[2*i]=short(std::round(clamp(lOut,-32767.,32767.)));
            out[2*i+1]=short(std::round(clamp(rOut,-32767.,32767.)));
            t+=1./rate;
        }
    }
};
struct LiveSound {
    using Ctrl=SoundField::Control;
    Ctrl target;
    std::mutex lock;
    std::vector<std::pair<int,float>> cues;
    std::atomic_bool quit=false;
    std::thread worker;
    bool started=false;
    ~LiveSound(){finish();}
    void launch(){
        if(started)return;
        started=true;
        worker=std::thread([this](){play();});
    }
    void finish(){
        quit=true;
        if(worker.joinable())worker.join();
    }
    void event(int id,float pan){
        std::lock_guard<std::mutex> held(lock);
        if(cues.size()<16)cues.emplace_back(id,pan);
    }
    void targetMix(double spin,double el,double vol,bool lab,double hz=0,
        const fall::Tape& tape={},double playhead=0,bool holdSignal=false){
        std::lock_guard<std::mutex> held(lock);
        target.spin=spin;target.elev=el;target.volume=vol;target.lab=lab;target.pitch=hz;
        target.tape=tape;target.playhead=playhead;target.held=holdSignal;
    }
    void play(){
        WAVEFORMATEX fmt{};
        fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=2;fmt.nSamplesPerSec=SoundField::rate;
        fmt.nAvgBytesPerSec=SoundField::rate*4;fmt.nBlockAlign=4;fmt.wBitsPerSample=16;
        HANDLE done=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!done)return;
        HWAVEOUT wave=nullptr;
        if(waveOutOpen(&wave,WAVE_MAPPER,&fmt,DWORD_PTR(done),0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){CloseHandle(done);return;}
        constexpr int frames=960;
        std::array<std::array<short,frames*2>,4> data{};
        std::array<WAVEHDR,4> headers{};
        SoundField sf;
        for(int i=0;i<4;i++){
            auto& h=headers[i];
            h.lpData=(LPSTR)data[i].data();h.dwBufferLength=frames*4;
            if(waveOutPrepareHeader(wave,&h,sizeof h)!=MMSYSERR_NOERROR){quit=true;break;}
        }
        int id=0;
        while(!quit){
            auto& h=headers[id];
            if(h.dwFlags&WHDR_INQUEUE){WaitForSingleObject(done,28);continue;}
            {
                std::lock_guard<std::mutex> held(lock);
                sf.input=target;
                for(auto event:cues)sf.effect(event.first,event.second);
                cues.clear();
            }
            sf.samples(data[id].data(),frames);
            if(waveOutWrite(wave,&h,sizeof h)!=MMSYSERR_NOERROR)break;
            id=(id+1)%4;
        }
        waveOutReset(wave);
        for(auto& h:headers)waveOutUnprepareHeader(wave,&h,sizeof h);
        waveOutClose(wave);CloseHandle(done);
    }
};
} // namespace lc
