#include "settings.hpp"
#include <cstdio>
using namespace lc;
int wmain(int argc,wchar_t** argv){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics gpu;gpu.init();Renderer re(gpu);re.init();
        bool full=argc>=2;
        fs::path dir=full?fs::path(argv[1]):fs::path("qa/stills");
        fs::create_directories(dir);
        const int w=full?3840:864,h=w*9/16;
        auto target=gpu.target(w,h);
        RenderSet scene;
        Canvas cv;cv.init();
        auto save=[&](std::wstring name){
            gpu.png(target,dir/(name+L".png"));
            printf("%s\n",utf8(name).c_str());fflush(stdout);
        };
        auto render=[&](std::wstring name,Draw d){
            d.clock.y=full?.063f:.088f;
            re.still(scene,d,target,full?24:6);
            save(name);
        };
        Draw hero=lensShot(0);
        hero.camera={32,.095f,-.08f,.39f};
        hero.lens={.318f,-.127f,16.f/9,-1.655f};
        hero.clock.x=76;hero.clock.w=.51f;
        hero.fx.y=.29f;
        render(L"01_Periastron",hero);
        auto zenith=lensShot(1);
        zenith.camera={27,1.39f,1.22f,.76f};
        zenith.lens={.45f,-.28f,16.f/9,-1.82f};
        zenith.clock.w=.54f;zenith.disk.w=-.08f;
        zenith.shift.x=.18f;
        zenith.clock.x=144;
        render(L"02_Vortex",zenith);
        auto negative=lensShot(4);
        negative.camera={32,-.068f,1.35f,-.92f};
        negative.lens={.292f,.165f,16.f/9,-1.59f};
        negative.shift.x=-.116f;negative.clock.x=178.f;
        negative.clock.w=.71f;negative.disk.w=.18f;
        render(L"03_Retrograde",negative);
        Microscope m;m.setup(3);m.top=10.56;m.span=5.42;
        m.render(re,target,target.rect(),1,true);
        save(L"04_Recurrence");
        EchoLab echo;echo.solve();
        OrbitPlot plot;plot.setup(echo.camera(),{0,0,1440,810},1.66,.983,1.64,-11,true);
        float dpi=w/1440.f;
        plot.render(re,target,dpi,186,.88f);
        cv.start(target,dpi);
        for(int i=3;i>=0;i--)plot.trace(cv,echo.beams[i].ray,pathColor(i),103.52,true);
        twinkle(cv,plot.eye(),frost(),3.75f);
        twinkle(cv,plot.screen(echo.beams[0].ray.pts.back().p),amber(),4.5f);
        cv.end();
        save(L"05_Echo");
        auto shift=lensShot(3);
        shift.flags.x=4;
        shift.camera={31,.135f,.3f,.82f};
        shift.lens={.284f,-.282f,16.f/9,-1.23f};
        shift.clock.w=.62f;shift.clock.x=250.f;
        render(L"06_Spectrum",shift);
        auto sky=lensShot(5);
        sky.camera={22,-.18f,.04f,.8f};
        sky.lens={.482f,.28f,16.f/9,-.12f};sky.shift.x=.08f;
        render(L"07_Sky",sky);
        auto blade=lensShot(0);
        blade.camera={26,.107f,3.28f,-.48f};
        blade.lens={.142f,-.61f,16.f/9,-2.12f};blade.shift.x=-.16f;blade.shift.y=.14f;
        blade.clock.w=.76f;blade.clock.x=257.f;blade.disk.w=-.03f;
        render(L"08_Crescent",blade);
        return 0;
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 2;}
}

