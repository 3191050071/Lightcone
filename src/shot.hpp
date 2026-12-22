#pragma once
// Two held camera poses and a deterministic subframe sampler. Kept distinct
// from the observer's live state so that playback, export and user input can
// coexist. A job owns a snapshot and never samples the desktop or microphone.
namespace lc {
struct CameraCut {
    Draw key[2];
    static constexpr int seconds[]={4,8,12,20};
    static constexpr int sizes[]={720,1080,2160};
    int length=1,quality=1,style=0;
    bool initialized=false,sound=true;
    double timeline=68,speed=1;
    int duration()const{return seconds[length];}
    int height()const{return sizes[quality];}
    int width()const{return height()*16/9;}
    int spp()const{return quality==2?4:quality==1?3:2;}
    int frames()const{return duration()*30;}
    double progress(double t)const{
        double f=sat(t/duration());
        if(style==1)f=1.-std::abs(2.*f-1.);
        return style==2?f:ease(f);
    }
    Draw sample(double secondsFromStart)const{
        const Draw& a=key[0];const Draw& b=key[1];
        Draw z=a;
        const double f=progress(secondsFromStart);
        mixPose(z,b,f);
        // Interpolate distance and angular scale in log space for smoother
        // push-ins. Rotations take the shorter way around the axis.
        z.camera.x=float(std::exp(mix(std::log(double(a.camera.x)),std::log(double(b.camera.x)),f)));
        z.lens.x=float(std::exp(mix(std::log(double(a.lens.x)),std::log(double(b.lens.x)),f)));
        z.lens.z=16.f/9;
        z.clock.x=float(timeline+speed*6.2*secondsFromStart);
        if(a.flags.x==4||b.flags.x==4)z.flags.x=a.flags.x==4&&b.flags.x==4?4.f:a.flags.x;
        else z.flags.x=z.clock.z<.00001f?1.f:0.f;
        return z;
    }
    void begin(Draw a,double time,double rate){
        initialized=true;timeline=time;speed=rate;
        key[0]=a;
        Draw b=a;
        b.camera.y=std::abs(a.camera.y)<.36f?(a.camera.y>=0?.82f:-.82f):.085f;
        b.camera.z+=1.2f;
        b.camera.x=clamp(a.camera.x*.89f,10.f,46.f);
        b.lens.x=clamp(a.lens.x*1.48f,.16f,.62f);
        b.lens.y=clamp(a.lens.y+.28f,-.52f,.52f);
        b.shift.x=b.shift.y=0;
        key[1]=b;
    }
    void capture(int slot,Draw d,double time,double rate){
        if(slot==0)timeline=time;
        speed=rate;
        key[slot]=d;
        // A frequency map is a categorical choice, not a blend of two gas
        // temperatures. Keep the visualization of either endpoint consistent.
        auto& other=key[1-slot];
        if(d.flags.x==4&&other.flags.x!=4){other.flags.x=4;other.clock.z=1;other.lens.w=d.lens.w;}
        if(d.flags.x!=4&&other.flags.x==4){other.flags.x=d.flags.x;other.clock.z=d.clock.z;other.lens.w=d.lens.w;}
    }
};
} // namespace lc

