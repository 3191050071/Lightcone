#include "encoder.hpp"
#include <fcntl.h>
#include <io.h>
#include <iostream>
#include <iomanip>
using namespace lc;
namespace {
constexpr int seconds=104;
struct Reel {
    Graphics gpu;
    Renderer re{gpu};
    Canvas cv;
    Target out;
    float dpi=1;
    int spp=4,fps=60;
    double t=0;
    RenderSet surface;
    OrbitPlot plot;
    Tracer beam;
    EchoLab echo;
    TimeLab projector,reference;
    Microscope m;
    const Rect frame{0,0,1440,810};
    const Rect projection{0,0,918,810};
    void initialize(UINT width,int rate,int quality){
        gpu.init();re.init();cv.init();
        UINT height=width*9/16;
        out=gpu.target(width,height);
        dpi=width/1440.f;fps=rate;spp=quality;
        echo.solve();
        beam.exponent=7;beam.selected=circle(2.05)*.18;
        beam.compute(camera(24.-1e-6).cam(),true);
        reference.reset();
        if(fs::exists("qa/film/Trefoil.mp4")){
            Clip clip;std::atomic_bool cancel=false;std::atomic<float> progress=0;
            clip.decode("qa/film/Trefoil.mp4",cancel,progress);
            Desk scratch;
            clip.upload(re,scratch,"Trefoil.mp4");
            projector=std::move(scratch.a.projector);
            projector.aim({.682,.328});
        }else throw std::runtime_error("Please generate qa/film/Trefoil.mp4 first");
        std::cerr<<"Beam length "<<beam.current.time<<" / "<<beam.twin.time<<" BL, periods "<<beam.current.turns()<<", "<<beam.twin.turns()<<"\n";
        for(int i=0;i<int(echo.beams.size());i++)std::cerr<<"arrival "<<i<<"  "<<std::setprecision(11)<<46.+.19*(echo.beams[i].ray.time-echo.first())<<" s, observer "<<echo.arrival(i)<<"\n";
    }
    static double ramp(double a,double b,double v){return ease((v-a)/(b-a));}
    static double band(double start,double stop,double v,double length=.57){
        return smooth(start,start+length,v)*(1.-smooth(stop-length,stop,v));
    }
    void fade(double f){if(f>.00001)cv.fill(frame,hex(0x010305,float(sat(f))));}
    static Draw camera(double sec){
        Draw d=lensShot(0);
        if(sec<12.){
            // Begin in the equatorial plane, let the thin image of the far side rise.
            double k=sec/12.,u=ramp(0.,10.8,sec),snap=ramp(9.8,12.,sec);
            d.camera={float(31.8-6.7*k),float(.077+.122*u),float(-.22+.84*k),.46f};
            d.lens={float(.334-.075*u-.10*snap),float(-.165+.145*u+.19*snap),16.f/9,-1.66f};
            d.shift.x=float(.01+.033*k-.17*snap);d.shift.y=float(.018-.014*u+.055*snap);
            d.clock.x=float(76.+sec*8.1);
            d.clock.w=.52f;d.fx.y=.38f;
        }else if(sec<24.){
            double k=sat((sec-12.)/12.),g=ramp(.015,.90,k);
            d.camera={float(29.-2*g),float(1.30-1.445*g),float(.66+.97*k),.72f};
            d.lens={float(.565-.213*g),float(.33-.505*g),16.f/9,float(-1.33-.37*g)};
            d.clock.x=float(130.+(sec-12.)*10.3);
            d.clock.w=.56f;d.fx.y=.33f;
        }else if(sec<92.){
            d=lensShot(5);d.camera={22,.18f,0,0};d.lens={float(.53-.27*ramp(75.,78.,sec)),0,16.f/9,-.15f};
            d.flags.x=7;d.fx.z=1;
        }else{
            double k=sat((sec-92.)/12.),g=ramp(0.,.69,k);
            d.camera={float(26.+5*g),float(-.117-1.30*g),float(2.35+1.37*k),.39f};
            d.lens={float(.279+.047*std::sin(g*pi)-.045*g),float(-.19+.49*g),16.f/9,float(-1.62-.82*g)};
            d.fx.y=float(.42-.23*g);
            d.clock.x=float(146.+(sec-92)*9.7);d.clock.w=.46f;
            d.shift.x=float(.08-.068*g);
        }
        d.clock.y=.081f;
        return d;
    }
    void atmosphere(){
        auto middle=camera(t);
        int n=std::max(1,spp);
        double begin=t<12?0.:t<24?12.:t<92?75.:92.;
        double end=t<12?12.:t<24?24.:t<92?78.:104.;
        for(int j=0;j<n;++j){
            double offset=((j+.5)/n-.5)*.70/fps;
            auto d=camera(clamp(t+offset,begin,end-1.e-6));
            d.view.z=Renderer::jitter(j+1,2);d.view.w=Renderer::jitter(j+1,3);
            re.sample(surface,d,int(out.width),int(out.height),float(j)/(j+1));
        }
        re.finish(surface,middle,out);
    }
    void caption(std::wstring_view primary,std::wstring_view secondary,double amount,bool centered=false){
        if(amount<=0)return;
        float a=float(sat(amount));
        cv.gradient({0,504,1440,306},hex(0x010408,0),hex(0x010408,.89f*a));
        double y=687.+(1-a)*9.;
        if(centered){
            cv.text(primary,720,y,31.5f,frost(a),Face::Medium,Align::Center);
            cv.text(secondary,720,y+50,16.8f,muted(a),Face::UI,Align::Center);
        }else{
            cv.line({68.,y-51},{104.,y-51},amber(a),2.5f);
            cv.text(primary,66,y,32,frost(a),Face::Medium);
            cv.text(secondary,68,y+52,17.,muted(a),Face::UI);
        }
    }
    void chapter(std::wstring_view english,std::wstring_view title,double alpha=1){
        float a=float(alpha);
        cv.gradient({0,0,1440,214},hex(0x010408,.89f*a),hex(0x010408,0));
        cv.text(english,67,62,13.3f,amber(a),Face::Mono);
        cv.text(title,65,106,29,frost(a),Face::Medium);
    }
    void arrivalMarker(V2 center,double amount){
        float pow=float(amount);
        cv.ring(center,8,night(pow),3.8f);cv.ring(center,8,amber(pow),1.8f);
        cv.dot(center,2.6,frost(pow));
        for(int i=0;i<4;++i){
            V2 dir=circle(.5*pi*i);
            cv.line(center+13*dir,center+(24.+(1.-amount)*21.)*dir,amber(pow),1.38f);
        }
    }
    void opening(){
        atmosphere();cv.start(out,dpi);
        if(t<12.){
            double k=band(.55,9.3,t,.96);
            if(k>0){
                cv.gradient({0,418,1440,392},hex(0x000308,0),hex(0x010409,float(.91*k)));
                cv.text(L"L I G H T C O N E",69,566,14.3f,amber(float(k)),Face::Title);
                cv.line({69,592},{167,592},amber(float(k*.82)),1.6f);
                cv.text(L"在黑洞背后，只闪一次光。",65,647,37.5f,frost(float(k)),Face::Medium);
                cv.text(L"你能看见几次？",67,712,25.5f,amber(float(k*smooth(3.3,4.55,t))),Face::UI);
            }
            fade(.46*smooth(11.48,12.,t));
        }else{
            fade(.52*(1-smooth(12.,12.39,t)));
            caption(L"这是同一张吸积盘。",L"背面的光也能绕到眼前。" ,band(12.71,20.4,t));
            auto d=camera(t);
            V2 axis=unit(beam.selected);
            auto p=d.project(axis*gr::boundary(d.cam(),axis),frame);
            double a=band(20.45,24.1,t,.39);
            if(a>0){
                arrivalMarker(p,a);
                V2 tag=p+V2{129,-75};
                cv.line(p+V2{24,0},p+V2{48,0},amber(float(a)),1.3f);
                cv.line(p+V2{48,0},tag,amber(float(a)),1.3f);
                cv.line(tag,tag+V2{140,0},amber(float(a)),1.3f);
                cv.fill({float(tag.x)-4,float(tag.y)-43,150,40},night(float(a*.86)),5);
                cv.text(L"阴影的临界线",tag.x+9,tag.y-24,18,frost(float(a)),Face::Medium);
            }
            fade(.55*smooth(23.71,24.,t));
        }
        cv.end();
    }
    void divergent(){
        double x=t-24.;
        double p=std::min(beam.end(),(x<11?x*13.2:145.2+(x-11)*(beam.end()-145.2)/2.4));
        auto cam=camera(23.99999).cam();
        double arm=ramp(.65,5.42,x)*(1-ramp(9.7,13.,x));
        double zoom=1.14+2.45*arm-.20*ramp(10.1,12.75,x);
        plot.setup(cam,frame,1.32+.46*x/14.,.65+.26*std::sin(x*.32),zoom,-16+26*ramp(10.1,12.75,x),true);
        plot.render(re,out,dpi,float(152+x*5.1),.83f);
        cv.start(out,dpi);
        plot.axis(cv);
        plot.trace(cv,beam.twin,pathColor(1),p,false);
        plot.trace(cv,beam.current,pathColor(0),p,false);
        plot.marker(cv,plot.eye(),L"观测者",frost());
        chapter(L"01    /    CRITICAL CURVE",L"沿两条几乎重合的光路回溯",smooth(.0,.5,x));
        const float a=float(band(.62,8.61,x));
        cv.gradient({0,581,1440,229},night(0),night(.81f));
        if(a>0){
            cv.text(L"从临界线两侧，各偏移千万分之一。",68,687,27,frost(a),Face::Medium);
            cv.text(L"在这里，两个方向的间隔远小于一个像素。",69,738,16,muted(a));
        }
        float f=float(smooth(8.42,9.21,x));
        if(f>0){
            cv.dot({77,683},5,ice(f));cv.text(L"一条落向视界",98,681,24,ice(f),Face::Medium);
            cv.dot({77,732},5,amber(f));cv.text(L"另一条逃向远方",98,731,24,amber(f),Face::Medium);
        }
        cv.text(fmt(L"%6.1f  M",p),1370,708,24,frost(.86f),Face::Digits,Align::Right);
        cv.text(L"回溯的坐标时间",1369,742,14,muted(.81f),Face::UI,Align::Right);
        fade(.68*(1-smooth(.0,.52,x))+.87*smooth(13.4,14.,x));
        cv.end();
    }
    void flash(){
        double x=t-38.;
        double ageFlash=std::max(0.,x-.63);
        const double p0=echo.first()-4.5/.19;
        double pos=x<3.5?ageFlash/.19+(p0-2.87/.19)*(1.-sq(1.-ageFlash/2.87)):echo.first()+(t-46.)/.19;
        auto c=echo.camera();
        double orbit=1.41+.37*std::sin(x*.21);
        double elev=.67+.25*std::cos(.34*x);
        double pull=1.45+.7*ramp(1.32,3.84,x)*(1-ramp(5.,7.82,x));
        plot.setup(c,frame,orbit,elev,pull,-16,true);
        plot.render(re,out,dpi,float(212.+x*6),.56f);
        cv.start(out,dpi);
        plot.axis(cv);
        auto lamp=plot.screen(echo.beams[0].ray.pts.back().p);
        auto eye=plot.eye();
        for(int i=3;i>=0;--i)plot.trace(cv,echo.beams[i].ray,pathColor(i),pos,true);
        plot.marker(cv,lamp,L"光源",amber(),true);
        plot.marker(cv,eye,L"观测者",frost());
        if(x>.61){
            twinkle(cv,lamp,amber(),9,float(std::exp(-ageFlash*2.4)));
            if(ageFlash<.94)cv.ring(lamp,7.+ageFlash*89.,amber(float(.95*(1-ageFlash))),1.54f);
        }
        for(int i=0;i<4;i++){
            double age=(pos-echo.beams[i].ray.time)*.19;
            if(age>=0){
                twinkle(cv,eye,pathColor(i),6,float(std::exp(-age*3.8)));
                if(age<1.0)cv.ring(eye,8.+age*67.,alpha(pathColor(i),float(.91*(1-age))),1.74f);
            }
        }
        chapter(L"02    /    LIGHT ECHOES",x<15.9?L"这一次，只让光源闪一下。":L"一次闪光，四次抵达。");
        cv.text(L"质量   10 万 M☉     /     自旋   +0.72",1371,82,16.5f,muted(),Face::UI,Align::Right);
        cv.gradient({0,539,1440,271},hex(0x020509,0),hex(0x020509,.96f));
        cv.text(L"观测者测得的抵达时差",68,636,16,muted(.92f));
        cv.text(L"图示四条光路    /    变速演示",1371,636,14,muted(.78f),Face::UI,Align::Right);
        for(int i=0;i<4;++i){
            const double age=(pos-echo.beams[i].ray.time)*.19;
            const float u=69.f+i*332;
            const float a=age<0?.27f:1.f;
            const Color col=alpha(pathColor(i),a);
            cv.line({u,666},{u+303,666},col,age<0?1.1f:2.35f);
            cv.text(fmt(L"0%d",i+1),u,709,19,col,Face::Digits);
            if(age<0)cv.text(L"途中",u+74,710,22,col);
            else{
                cv.text(i?fmt(L"+ %.3f s",echo.arrival(i)):L"0.000 s",u+74,710,31,col,Face::Digits);
                cv.glow({u+42,666},68,alpha(col,float(.48*std::exp(-age*3.78))));
            }
        }
        fade(.68*(1-smooth(0.,.38,x))+.96*smooth(18.4,19.,x));cv.end();
    }


    void shutter(){
        bool actual=t>=68.;
        auto& s=actual?projector:reference;
        double x=t-(actual?68.:57.);
        double when=actual?(2.08+.72*x):(2.69+std::min(x,3.65));
        s.mass=actual?95000.:72500.+67500.*ramp(4.3,9.3,x);
        s.scrub(fract(when/s.period()));
        Lab lab;lab.mode=Mode::Time;
        lab.projector.phase=s.phase;lab.projector.video=s.video;lab.projector.mass=s.mass;
        lab.projector.videoDuration=s.videoDuration;lab.projector.videoFrames=s.videoFrames;
        lab.projector.videoAspect=s.videoAspect;lab.projector.videoHeight=s.videoHeight;
        auto d=lab.renderDraw(projection.w/projection.h);
        d.clock.y=.073f;d.lens.x=.803f;d.shift.y=0;d.back.w=.24f;
        float base[4]={.019f,.032f,.05f,1.f};
        gpu.ctx->ClearRenderTargetView(out.rtv.Get(),base);
        re.still(surface,d,out,std::max(2,spp),{0,0,projection.w*dpi,projection.h*dpi});
        Rect samples[2]={{974,156,406,228.375f},{974,450,406,228.375f}};
        for(int i=0;i<2;i++){
            auto b=samples[i];
            auto q=d;
            q.display.w=float(s.frameTime(i));q.view={b.w*dpi,b.h*dpi,0,0};
            re.quad(out,re.filmShader.Get(),q,nullptr,{b.x*dpi,b.y*dpi,b.w*dpi,b.h*dpi});
        }
        cv.start(out,dpi);
        cv.gradient({0,0,projection.w,174},hex(0x020407,.92f),hex(0x020407,0));
        cv.gradient({0,620,projection.w,190},hex(0x020407,0),hex(0x020407,.94f));
        cv.text(L"03    /    RETARDED TIME",58,61,13.6f,amber(),Face::Mono);
        cv.text(actual?L"换成一段影片。":L"同一帧，两个时刻。",56,105,29,frost(),Face::Medium);
        cv.text(actual?L"两条光路带回了不同的画面。":x<4.1?L"每个像素，都要扣掉自己的光程。":L"固定 A 的时刻，增加黑洞质量。",57,728,23,frost(),Face::Medium);
        cv.text(fmt(L"%.2f 万 M☉",s.mass/10000.),865,727,20,amber(),Face::UI,Align::Right);
        cv.line({projection.w,0},{projection.w,810},frost(.16f),1.);
        cv.text(actual?L"原片    /    三叶结":L"原片    /    校准时钟",974,78,19,frost(),Face::Medium);
        for(int i=0;i<2;i++){
            auto b=samples[i];
            auto color=pathColor(i);
            V2 p=d.project(s.images[i].ray.screen,projection);
            V2 n=unit(p-V2{projection.cx(),projection.cy()});
            auto tag=p+n*45.;
            cv.line(p,tag,night(),4);cv.line(p,tag,color,1.5f);
            cv.ring(p,10,night(),4.);cv.ring(p,10,color,2.);
            cv.dot(p,2.3,color);cv.dot(tag,16,night());cv.ring(tag,16,color,1.5f);
            cv.text(i?L"B":L"A",tag.x,tag.y,18,color,Face::Title,Align::Center);
            cv.text(i?L"B":L"A",b.x,b.y-25,19,color,Face::Title);
            cv.text(fmt(L"%.2f  s",s.label(s.frameTime(i))),b.r(),b.y-26,20,color,Face::Digits,Align::Right);
            cv.edge(b,alpha(color,.7f),1.25f);
            V2 probe={b.x+s.probe.x*b.w,b.y+s.probe.y*b.h};
            cv.ring(probe,10,night(.8f),4.);
            cv.ring(probe,10,color,1.9f);
            cv.dot(probe,2,color);
        }
        cv.text(L"相差",974,734,18,muted());
        cv.text(fmt(L"%.3f  s",s.delta()),1380,730,35,ice(),Face::Digits,Align::Right);
        fade((actual?.24:.86)*(1-smooth(0.,.45,x))+.8*smooth(74.46,75.,t));
        cv.end();
    }
    void macro(){
        double x=t-75.;
        if(t<78.){
            atmosphere();
            cv.start(out,dpi);
            auto d=camera(t);std::vector<V2> circlePts;
            for(int i=0;i<=360;++i){
                auto q=circle(i*rad);
                circlePts.push_back(d.project(q*gr::boundary(d.cam(),q),frame));
            }
            auto bloom=float(smooth(0.,.9,x));
            cv.path(circlePts,amber(bloom*.15f),10.f);
            cv.path(circlePts,amber(bloom*.94f),1.7f);
            double p=1.+.93*x;
            V2 q=circle(p);
            auto pt=d.project(q*gr::boundary(d.cam(),q),frame);
            twinkle(cv,pt,amber(),3,bloom);
            cv.text(L"再靠近一点。",720,403,32,frost(bloom),Face::Medium,Align::Center);
            fade(.8*(1-smooth(.0,.4,x))+.48*smooth(2.64,3.,x));cv.end();return;
        }
        double spin=.96*ramp(83.48,89.6,t);
        auto cam=m.camera();cam.a=spin;
        m.span=7.4;
        m.top=6.12+(t-78.)*.36;
        m.prepare(re,cam);
        auto d=m.settings(true);
        d.view={float(out.width),float(out.height),0,0};
        d.lens.w=.52f;
        re.quad(out,re.ringShader.Get(),d);
        cv.start(out,dpi);
        chapter(L"04    /    PHOTON RINGS",L"把阴影的边缘展开。");
        cv.text(fmt(L"a*   %+.3f",spin),1371,87,24,amber(),Face::Digits,Align::Right);
        if(t<83.76){
            const double az=.784;
            const double h1=2.12,h2=h1+tau/ring::ln10;
            float amp=float(band(78.32,83.49,t));
            V2 v={az*1440,h1*810/m.span},u={az*1440,h2*810/m.span};
            cv.line(v,u,night(.94f*amp),3.4f);
            cv.line(v,u,amber(.95f*amp),1.55f);
            for(V2 a:{v,u}){
                cv.ring(a,13,night(amp),4.f);cv.ring(a,13,amber(amp),1.82f);
                cv.dot(a,2.1,frost(amp));
            }
            cv.fill({float(v.x)+20,float(v.y+u.y)*.5f-21,157,42},night(amp*.92f),6);
            cv.text(L"535.49 ×",v.x+98,(v.y+u.y)*.5,22,amber(amp),Face::Digits,Align::Center);
        }
        caption(L"同一条银河，一次又一次。",L"黑洞不转时，与临界线的距离每缩小约 535 倍，天空就近乎重现。",band(78.09,84.22,t));
        caption(L"现在，让黑洞转起来。",L"不同方位的光每多绕一次，错开的角度也不同。",band(84.05,91.76,t));
        fade(.49*(1-smooth(0.,.32,x-3.))+.9*smooth(91.52,92.,t));
        cv.end();
    }
    void finale(){
        atmosphere();cv.start(out,dpi);
        double x=t-92.;
        float k=float(smooth(3.9,6.24,x));
        fade(.72*(1.-smooth(.0,.57,x))+.17*k);
        if(k>0){
            cv.text(L"光    锥",720,375,68,frost(k),Face::Medium,Align::Center);
            cv.text(L"L  I  G  H  T  C  O  N  E",720,451,16.2f,amber(k),Face::Title,Align::Center);
            cv.gradient({0,554,1440,256},hex(0x000407,0),hex(0x000407,.95f*k));
            float note=float(smooth(5.17,6.68,x));
            cv.text(L"旋转黑洞的光线追踪实验",720,672,19.5f,frost(note),Face::UI,Align::Center);
            cv.text(L"Star maps    /    NASA Goddard Space Flight Center Scientific Visualization Studio",720,732,13.6f,muted(note),Face::UI,Align::Center);
        }
        fade(smooth(10.55,11.95,x));cv.end();
    }
    void draw(double at){
        t=at;
        if(t<24.)opening();else if(t<38.)divergent();else if(t<57.)flash();
        else if(t<75.)shutter();else if(t<92.)macro();else finale();
    }
    void proof(int tenth){
        draw(.1*tenth);
        auto name=fs::path("qa/film")/fmt(L"scene%04d.png",tenth);
        gpu.png(out,name);
    }
};
}
int main(int argc,char** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        _setmode(_fileno(stdout),_O_BINARY);
        if(argc<2)return 2;
        int w=argc>2?std::atoi(argv[2]):864;
        int fps=argc>3?std::atoi(argv[3]):60;
        int spp=argc>4?std::atoi(argv[4]):3;
        if(w%16||w<320||w>7680||fps<1||fps>120||spp<1||spp>64)return 2;
        fs::create_directories("qa/film");
        Reel reel;reel.initialize(w,fps,spp);
        if(std::string_view(argv[1])=="proof"){
            for(int i=5;i<argc;++i)reel.proof(std::atoi(argv[i]));
            if(argc<=5)for(int t:{0,26,58,106,133,161,198,224,249,282,318,355,372,391,419,464,496,524,555,584,625,665,706,731,764,792,830,870,909,946,989,1011})reel.proof(t);
            return 0;
        }
        if(std::string_view(argv[1])!="video")return 2;
        double start=now();
        int begin=argc>5?std::atoi(argv[5]):0,end=argc>6?std::atoi(argv[6]):fps*seconds;
        for(int frame=begin;frame<end;frame++){
            reel.draw(double(frame)/fps);
            auto data=reel.gpu.read<uint32_t>(reel.out);
            if(std::fwrite(data.data(),4,data.size(),stdout)!=data.size())throw std::runtime_error("Video pipe closed");
            if((frame+1)%fps==0){
                std::cerr<<"Rendered "<<frame+1<<" / "<<end<<"    "<<std::setprecision(4)
                         <<(frame+1-begin)/(now()-start)<<" fps    "<<now()-start<<" s\n";
            }
        }
        std::fflush(stdout);std::cerr<<"REEL_OK\n";
        return 0;
    }catch(const std::exception& exc){std::cerr<<"ERROR "<<exc.what()<<"\n";return 1;}
}

