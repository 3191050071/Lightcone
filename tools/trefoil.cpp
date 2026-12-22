#include "encoder.hpp"
#include "drawKnot.h"
#include <cstdio>
using namespace lc;
int wmain(int argc,wchar_t** argv){
    try{
        MediaScope scope;
        Graphics gpu;gpu.init();Renderer re(gpu);re.init();
        ComPtr<ID3D11PixelShader> knot;
        LC_CHECK(gpu.dev->CreatePixelShader(g_drawKnot,sizeof g_drawKnot,nullptr,&knot));
        bool save=argc>1;
        int w=save?1280:864,h=save?720:486;
        Target target=gpu.target(w,h);
        Draw d;d.update(w,h);
        d.lens.z=float(w)/h;d.flags.y=1;
        double before=now();
        Mp4Writer output;
        if(save)output.setup(argv[1],w,h,false);
        for(int i=0;i<240;i+=save?1:45){
            d.clock.x=float(i*tau/240+.14);
            re.quad(target,knot.Get(),d);
            if(!save)gpu.png(target,fs::path("qa/film")/("knot"+std::to_string(i)+".png"));
            else {
                auto colors=gpu.read<uint32_t>(target);
                output.send(i,colors.data(),nullptr);
            }
        }
        if(save)output.finish();
        printf("TREFOIL_OK in %.2fs\n",now()-before);
        return 0;
    }catch(const std::exception& e){printf("Error %s\n",e.what());return 1;}
}

