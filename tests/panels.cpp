#include "engine.hpp"
using namespace lc;
#ifdef DESK_COMPLETE
#include "settings.hpp"
#else
void lc::Desk::showPanel(){}
void lc::Desk::showGuide(){}
#endif
int main(int argc,char** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();Renderer re(gpu);re.init();
        Desk d;d.cv.init();
        int w=argc>1?std::atoi(argv[1]):1440,h=argc>2?std::atoi(argv[2]):810;
        auto out=gpu.target(w,h);
        d.script=true;
        auto snap=[&](const char* path){
            d.render(re,out,5); gpu.png(out,fs::path("qa")/(std::string(path)+".png"));
        };
        snap("obs");
        d.change(Mode::Path);
        d.a.ray.position=72;
        snap("pair");
        d.change(Mode::Path,V2{-.108,.14});
        d.a.ray.position=45;
        snap("one");
        d.change(Mode::Echo);
        d.a.echo.position=82;
        snap("echo");
        d.a.echo.position=123;
        d.a.echo.selected=2;
        snap("echo-high");
        d.change(Mode::Lens);
        snap("lens");
        d.change(Mode::Time);
        snap("time");
        d.a.projector.aim({.5,.5});
        snap("center");
        d.change(Mode::Ring);
        snap("ring");
        d.a.micro.setup(3);
        d.a.micro.track(15.44);snap("ring3");
        d.a.micro.layer=2;
        d.a.micro.track(100.);snap("ring100");
        d.change(Mode::Fall);
        d.a.drop.pos=fall::depth(2.);d.a.paused=true;
        snap("horizon");
        d.a.drop.view=2;d.a.drop.signal=1;
        d.a.drop.pos=fall::depth(.8);
        snap("double");
        d.a.drop.view=1;d.a.drop.yaw=pi;
        snap("return");
        d.a.drop.pos=1.;d.a.drop.view=0;d.a.drop.yaw=0;snap("terminal");
        d.change(Mode::Observe);
        d.a.panel=3;snap("studio");
        d.a.panel=1;snap("controls");
        d.a.panel=2;snap("manual");
        d.helpPage=6;snap("manual-seven");
        d.change(Mode::Fall);
        d.playLetter(std::make_shared<fall::Transmission>(fall::Recording::score()));
        d.a.letter.seek(.56);d.a.paused=true;snap("letter");
        d.a.letter.seek(1.);snap("replay");
        return 0;
    }catch(const std::exception& e){printf("EXCEPTION: %s\n",e.what());return 1;}
}
