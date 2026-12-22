#include "microscope.hpp"
#include <cstdio>
using namespace lc;
int main(){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics g;g.init();Renderer re(g);re.init();
        Microscope m;
        Target art=g.target(1120,596),field=g.target(81,13,rgba32);
        int count=0;
        double worst=0,dt=0;
        std::vector<double> e;
        for(int spin=0;spin<5;spin++){
            m.setup(spin);
            double start=now();
            m.prepare(re);
            printf("spin=%f field update %.1f ms\n",m.camera().a,(now()-start)*1000);
            for(int i=0;i<3;i++){
                m.top=i==0?6.:i==1?37.01:93.599;
                m.layer=i;
                m.render(re,art,art.rect(),1,true);
                g.png(art,fs::path("qa")/("strip"+std::to_string(spin)+std::to_string(i)+".png"));
                auto d=m.settings(false);
                d.update(field.width,field.height);d.shift.w=1;
                re.quad(field,re.ringShader.Get(),d);
                auto values=g.read<F4>(field);
                double maxE=0;
                for(UINT j=0;j<field.height;++j)for(UINT x=0;x<field.width;x++){
                    auto p=values[x+field.width*j];
                    auto c=ring::Critical(m.camera(),tau*(x+.5)/field.width);
                    auto a=ring::solve(c,m.top+m.span*(j+.5)/field.height);
                    double err=angle(a.sky,V3{p.x,p.y,p.z});
                    if(!std::isfinite(p.x+p.y+p.z+p.w)||std::abs(norm(V3{p.x,p.y,p.z})-1.)>1.e-5)return 1;
                    maxE=std::max(maxE,err);worst=std::max(worst,err);
                    dt=std::max(dt,std::abs(a.time-p.w));
                    count++;e.push_back(err);
                }
                printf("  p=%.2f worst=%.7g rad\n",m.top,maxE);fflush(stdout);
            }
        }
        std::sort(e.begin(),e.end());
        printf("%d rays, GPU vs quadrature p50 %.6g rad, p99 %.6g rad, max %.6g rad, max time %.6g M\n",
            count,e[e.size()/2],e[99*e.size()/100],worst,dt);
        if(worst<.006&&dt<.008){printf("PLATE_OK\n");return 0;}
        return 1;
    }catch(std::exception& exc){printf("EXCEPTION %s\n",exc.what());return 2;}
}
