#pragma once
#include "diagram.hpp"
#include "clock.hpp"
#include "story.hpp"
#include "microscope.hpp"
#include <optional>

namespace lc {
enum class Mode { Observe,Path,Echo,Lens,Time,Ring,Fall };
struct Preset {
    const wchar_t* name;
    const wchar_t* note;
    float dist,lat,lon,spin,tan,roll,ev,corona,bloom,temp;
};
constexpr Preset views[]={
    {L"赤道掠影",L"沿盘面望去，背面的光从上下两侧绕到眼前。",33,.084f,0,.32f,.336f,-.126f,-1.625f,.32f,.43f,0},
    {L"极地俯瞰",L"抬高视线，看到同一张盘接近正面的样子。",30,1.17f,.83f,.73f,.54f,.08f,-1.22f,.36f,.6f,.07f},
    {L"擦过暗面",L"从赤道下方回望，主像和倒像翻转。",25,-.059f,-.72f,.04f,.304f,.182f,-1.81f,.42f,.74f,-.11f},
    {L"高速自旋",L"顺行侧的盘内缘向视界靠拢，影子开始偏斜。",21,.285f,.31f,.959f,.42f,-.21f,-1.41f,.29f,.53f,.08f},
    {L"逆行之环",L"保持气体的轨道方向，让黑洞反向自转。",36,.144f,2.2f,-.74f,.37f,.142f,-1.77f,.33f,.48f,-.03f},
    {L"银河弯弓",L"移开气体，观察同一条银河的多重影像。",33,.14f,0,.94f,.42f,0,-.25f,.3f,.38f,0}
};
constexpr int presetCount=int(std::size(views));
constexpr double echoSpins[]={0,.32,.72,.92,-.72};
constexpr double masses[]={10.,100000.,4000000.,6.5e9};
constexpr const wchar_t* massTitles[]={L"10",L"10 万",L"400 万",L"65 亿"};
inline Draw lensShot(int preset){
    const auto& p=views[preset];
    Draw d;
    d.camera={p.dist,p.lat,p.lon,p.spin};
    d.lens={p.tan,p.roll,16.f/9,p.ev};
    d.clock={68,.14f,preset==5?0.f:1.f,p.bloom};
    d.disk.y=31;d.disk.w=p.temp;
    d.flags={preset==5?1.f:0.f,.76f,1,0};
    d.back.w=preset==5?1.f:1.07f;
    d.fx.y=p.corona;
    return d;
}
inline void mixPose(Draw& a,const Draw& b,double k){
    auto t=[&](float& v,float w){v=std::abs(w-v)<.000001f?w:float(v+(w-v)*k);};
    t(a.camera.x,b.camera.x);t(a.camera.y,b.camera.y);t(a.camera.w,b.camera.w);
    a.camera.z+=float(std::remainder(b.camera.z-a.camera.z,tau)*k);
    t(a.lens.x,b.lens.x);t(a.lens.y,b.lens.y);t(a.lens.w,b.lens.w);
    t(a.clock.z,b.clock.z);t(a.clock.w,b.clock.w);t(a.fx.y,b.fx.y);
    t(a.disk.w,b.disk.w);t(a.disk.y,b.disk.y);
    t(a.shift.x,b.shift.x);t(a.shift.y,b.shift.y);
    t(a.flags.y,b.flags.y);t(a.flags.z,b.flags.z);t(a.back.w,b.back.w);
    a.flags.x=b.flags.x;
}
} // namespace lc
#include "shot.hpp"
namespace lc {
struct EchoLab {
    gr::Lens lens;
    int spin=2,mass=1;
    std::vector<gr::Image> beams;
    V2 offset{.18,.084};
    int selected=-1;
    double position=0,tail=0;
    bool linear=false;
    int seen=0;
    gr::Camera camera()const{return {22,.18,0,echoSpins[spin]};}
    double first()const{return beams.empty()?0:beams[0].ray.time;}
    double last()const{return beams.empty()?1:beams.back().ray.time;}
    double unitTime()const{return masses[mass]*gr::sunSeconds*camera().staticRate();}
    double arrival(int id)const{return (beams[id].ray.time-first())*unitTime();}
    std::wstring formatDelay(int id)const{
        const double time=arrival(id);
        if(id==0)return L"0";
        if(time<.001)return fmt(L"+%.1f μs",time*1e6);
        if(time<.1)return fmt(L"+%.2f ms",time*1000);
        if(time<1)return fmt(L"+%.3f s",time);
        if(time<100)return fmt(L"+%.2f s",time);
        if(time<3600)return fmt(L"+%.2f min",time/60);
        if(time<86400)return fmt(L"+%.2f h",time/3600);
        return fmt(L"+%.3f d",time/86400);
    }
    void restart(){position=tail=0;seen=0;}
    bool solve(bool reset=true){
        auto cam=camera();
        if(lens.cols==0||lens.camera.a!=cam.a)lens.build(cam);
        auto source=gr::beacon(cam,offset);
        auto found=lens.images(source,4);
        if(found.size()<2)return false;
        beams=std::move(found);
        if(selected>=int(beams.size()))selected=-1;
        if(reset)restart();
        return true;
    }
    void setSource(V2 newValue){
        V2 before=offset;
        double size=norm(newValue);
        offset=newValue;
        if(size>.32)offset=unit(newValue)*.32;
        if(size<.022)offset=size>1.e-6?unit(newValue)*.022:V2{.022,0};
        if(!solve(false))offset=before;
    }
    void update(double dt){
        if(position>=last()){
            tail+=dt;
            if(tail>=2.45)restart();
            return;
        }
        // Only the animation rate changes. All paths use one BL time.
        double rate=linear?12.:(7.3+45*(1-smooth(44.,81.,position)));
        position=std::min(last(),position+dt*rate);
        for(size_t i=0;i<beams.size();i++)if(position>=beams[i].ray.time)seen|=1<<i;
    }
    void scrub(double f){
        position=sat(f)*last();tail=0;seen=0;
        for(size_t i=0;i<beams.size();i++)if(position>=beams[i].ray.time)seen|=1<<i;
    }
};
struct Tracer {
    gr::Trace current,twin;
    V2 selected{.0,.185},axis{0,1},framing{};
    bool pair=false;
    double critical=0,position=0,tail=0;
    int exponent=5;
    double factor()const{return std::pow(10.,-exponent);}
    double end()const{return pair?std::max(current.time,twin.time):current.time;}
    void restart(){position=0;tail=0;}
    void compute(gr::Camera cam,bool both,bool reset=true){
        pair=both;
        axis=norm(selected)>1e-9?unit(selected):V2{0,1};
        critical=gr::boundary(cam,axis);
        if(pair){
            current=gr::trace<14>(cam,axis*(critical*(1+factor())),true,.056);
            twin=gr::trace<14>(cam,axis*(critical*(1-factor())),true,.056);
        } else {
            current=gr::trace<14>(cam,selected,true,.063);
            twin={};
        }
        if(reset)restart();
    }
    void update(double dt){
        position=std::min(end(),position+dt*std::max(8.,end()*.1));
        if(position>=end()){
            tail+=dt;
            if(tail>1.65)restart();
        }
    }
    void scrub(double f){position=sat(f)*end();tail=0;}
};
struct ChartPose {
    double az=1.51,el=.94,zoom=1;
    bool compressed=true,rotate=false;
    V2 pan{};
    void reset(){*this=ChartPose{};}
};
struct Lab {
    Mode mode=Mode::Observe;
    int preset=0;
    Draw shot=lensShot(0),aim=shot;
    Draw sky=lensShot(5);
    EchoLab echo;
    TimeLab projector;
    Microscope micro;
    fall::Drop drop;
    fall::Letter letter;
    CameraCut cut;
    bool preview=false;
    double previewTime=0;
    Tracer ray;
    ChartPose orbit;
    bool paused=false,tour=false,immersive=false,chartGuide=false;
    int panel=0;
    double cinemaT=0,time=68,speed=1,elapsed=0;
    float split=.36f,photoAspect=1.5f,photoSize=1,photoRoll=0;
    int lensStyle=2;
    bool customPhoto=false;
    double timeRate=6.2;
    bool echoMode()const{return mode==Mode::Echo;}
    bool hasGraph()const{return mode==Mode::Echo||mode==Mode::Path;}
    void go(Mode m,std::optional<V2> chosen={}){
        panel=0;tour=false;immersive=false;chartGuide=false;preview=false;
        bool enter=mode!=m;
        letter.close();
        mode=m;
        if(enter){orbit.reset();paused=false;}
        if(m==Mode::Path){
            if(chosen)ray.selected=*chosen;
            else if(enter)ray.selected=circle(1.88)*.18;
            ray.compute(shot.cam(),!chosen.has_value());
            ray.framing=ray.current.screen;
        } else if(m==Mode::Echo){
            echo.solve();
        } else if(m==Mode::Time){
            if(projector.images.empty())projector.aim(projector.probe);
        } else if(m==Mode::Fall){
            if(drop.pos>=1)drop.pos=0;
        } else if(m==Mode::Ring){
            if(micro.outline.empty())micro.setup(0);
            paused=true;
        } else if(m==Mode::Lens){
            if(enter){sky=lensShot(5);sky.camera.w=shot.camera.w;sky.camera.y=shot.camera.y;sky.camera.z=shot.camera.z;}
        }
    }
    void view(int id,bool snap=false){
        preset=(id+presetCount)%preset;
        aim=lensShot(preset);
        if(snap)shot=aim;
    }
    void autoFlight(double t){
        // A continuous camera ride, with a static metric during each shot.
        // Repositioning between frames does not model a freely falling observer.
        const double f=t/18.;
        int segment=int(std::floor(f))%presetCount;
        double x=fract(f);
        const int route[]={0,3,1,4,2,5};
        Draw start=lensShot(route[segment]),next=lensShot(route[(segment+1)%presetCount]);
        preset=route[segment];
        const double blend=ease((x-.68)/.32);
        mixPose(start,next,blend);
        start.flags.x=start.clock.z<.05?1.f:0.f;
        start.camera.z+=float(.09*std::sin(t*.32)+.62*std::sin(t*.11));
        start.lens.y+=float(.115*std::sin(t*.27));
        start.lens.x*=float(1-.19*std::sin(.38*t));
        start.camera.y+=float((segment==2?.16:.093)*std::sin(.36*t+.37));
        start.shift.x=float(.069*std::sin(t*.43));
        aim=shot=start;
    }
    void tick(double dt){
        elapsed+=dt;
        if(panel==2)return;
        if(letter.active()){letter.update(dt,paused);return;}
        if(preview){
            previewTime+=dt;
            if(previewTime>=cut.duration()+.2){preview=false;panel=3;}
            return;
        }
        if(!paused){
            time+=dt*timeRate*speed;
            if(tour){cinemaT+=dt*speed;autoFlight(cinemaT);}
            if(mode==Mode::Time)projector.phase=projector.wrap(projector.phase+dt*speed);
            if(mode==Mode::Path)ray.update(dt*speed);
            if(mode==Mode::Ring)micro.scroll(dt*speed);
            if(mode==Mode::Fall){
                drop.advance(dt*speed);
                if(drop.pos>=1)paused=true;
            }
            if(mode==Mode::Echo)echo.update(dt*speed);
            if(hasGraph()&&orbit.rotate)orbit.az+=dt*.215;
        }
        if(mode==Mode::Fall)drop.relax(dt);
        if(mode==Mode::Observe&&!tour)mixPose(shot,aim,1-std::exp(-dt*12));
    }
    Draw renderDraw(float aspect) const{
        if(mode==Mode::Observe&&preview){
            auto sample=cut.sample(previewTime);
            if(aspect<16.f/9)sample.lens.x*=16.f/(9*aspect);
            return sample;
        }
        if(letter.active())return letter.draw(aspect);
        if(mode==Mode::Fall)return drop.draw(aspect);
        Draw d=shot;
        if(mode==Mode::Path){
            d.clock.z*=.68f;d.lens.w-=.37f;
            double range=d.lens.x*1.13;
            V2 p=ray.framing-V2{d.shift.x,d.shift.y};
            V2 rot={std::cos(d.lens.y),std::sin(d.lens.y)};
            double dx=std::abs(dot(rot,p)),dy=std::abs(cross(rot,p));
            d.lens.x=float(std::max({range,dx/(.85*aspect),dy/.58,.214*33/d.camera.x*(.85/aspect)}));
            d.lens.x=std::max(.035f,d.lens.x);
            d.shift.y-=d.lens.x*.047f;
        } else if(mode==Mode::Echo){
            auto cam=echo.camera();
            d=lensShot(5);
            d.camera={float(cam.r),float(cam.el),float(cam.az),float(cam.a)};
            d.lens.x=std::max(.69f,.612f/aspect);
            for(auto& b:echo.beams){
                auto v=b.ray.screen;
                d.lens.x=std::max(d.lens.x,float(std::max(std::abs(v.x)/(.854*aspect),std::abs(v.y)/.61)));
            }
            d.shift.y=-.036f*d.lens.x;
            d.fx.z=1;
            d.clock.z=.076f;
            d.clock.w=.28f;
            d.lens.w=-1.19f;d.back.w=.795f;
            auto source=gr::beacon(cam,echo.offset);
            d.source={float(source.x),float(source.y),float(source.z),float(echo.position+echo.tail*7.3)};
        } else if(mode==Mode::Ring){
            auto cam=micro.camera();
            d=lensShot(5);
            d.camera={float(cam.r),float(cam.el),float(cam.az),float(cam.a)};
            d.lens={.80f,0,aspect,-.4f};
            d.fx.z=1;d.flags.x=7;d.clock.w=.22f;d.back.w=.69f;
        } else if(mode==Mode::Time){
            const auto& t=projector;
            auto cam=t.camera();
            d=lensShot(5);
            d.camera={float(cam.r),float(cam.el),float(cam.az),float(cam.a)};
            // Fit the projected top and bottom edges within the free area
            // between the mode selector and time scrubber, including portrait.
            float fit=std::max({.817f,.98f/aspect,float(.688+.704*t.tangent()/t.aspect())});
            d.lens={fit,0,aspect,0};d.fx.z=1;
            d.shift.y=-.056f*fit;
            d.flags.x=6;d.fx.w=float(t.videoHeight);d.clock.z=0;d.clock.w=0;
            d.back={float(t.tangent()),float(t.aspect()),float(t.period()),.39f};
            d.display={float(t.phase),float(t.scale()),t.video?float(t.videoFrames):0.f,0};
        } else if(mode==Mode::Lens){
            d=sky;d.flags.x=float(lensStyle);
            d.shift.z=split;
            if(lensStyle==3){
                d.lens.w=0;d.clock.w=0;
                d.back.x=photoSize*d.lens.x*std::max(aspect,photoAspect);
                d.back.y=photoAspect;
                d.back.z=photoRoll;
            } else if(lensStyle==2){d.lens.w=-.69f;d.back.w=1;}
        }
        d.clock.x=float(time);d.lens.z=aspect;
        return d;
    }
};
} // namespace lc
