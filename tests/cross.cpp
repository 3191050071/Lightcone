#include <cstdio>
#include <atomic>
#include <thread>
#include "gpu.hpp"
using namespace lc;
using namespace lc::gr;
int main(){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics g;g.init();Renderer r(g);r.init();g.flush();
        int w=224,h=136,fail=0;
        Target field=g.target(w,h,rgba32);
        int count=0;
        for(float ds:{.205f,.14f,.087f,.055f}){
            std::vector<double> errors,delays;
            double miss=0,delay=0,theta=0;
            int bad=0,good=0,timeout=0,farBad=0;
            for(auto camera:{F4{30,.22f,.10f,.0f},F4{17,1.24f,.62f,-.4f},F4{26,.04f,.34f,.83f},F4{33,-.17f,1.44f,-.969f}}){
                Draw d;d.camera=camera;d.fx.z=1;d.clock.z=0;d.shift.w=1;
                d.lens.x=10/camera.x;d.lens.z=float(w)/h;d.clock.y=ds;
                d.update(w,h);
                r.quad(field,r.traceShader.Get(),d);
                auto endpoint=g.read<F4>(field);
                d.shift.w=2;r.quad(field,r.traceShader.Get(),d);
                auto invariants=g.read<F4>(field);
                struct Value {int sign=0;double a=0,t=0,b=0,init=0;};
                std::vector<Value> test(w*h);
                std::atomic<int> row{0};
                auto job=[&](){
                    int y;
                    while((y=row.fetch_add(1))<h){
                        for(int x=0;x<w;x++){
                            int i=y*w+x;
                            V2 p=d.film({x+.5,y+.5},field.rect());
                            auto vec=endpoint[i],inv=invariants[i];
                            auto cpu=trace<12>(d.cam(),p,false);
                            auto& v=test[i];
                            v.init=std::abs(cpu.lambda-inv.y);
                            if(vec.w==0){v.sign=-1;continue;}
                            if((vec.w>0)!=cpu.escape){
                                v.sign=-2;
                                v.b=std::abs(norm(p)-boundary(d.cam(),p))*h*.5/d.lens.x;
                            }else if(cpu.escape){
                                v.sign=1;
                                v.a=angle({vec.x,vec.y,vec.z},cpu.exit);
                                v.t=std::abs(inv.x-cpu.time);
                            }
                        }
                    }
                };
                std::vector<std::thread> pool;
                for(int k=0;k<7;k++)pool.emplace_back(job);
                for(auto& t:pool)t.join();
                for(auto x:test){
                    if(x.init>1.e-4)++fail;
                    if(x.sign==-1)++timeout;
                    if(x.sign==-2){++bad;miss=std::max(miss,x.b);if(x.b>.03)++farBad;}
                    if(x.sign==1){
                        ++good;errors.push_back(x.a);delays.push_back(x.t);
                        theta=std::max(theta,x.a);delay=std::max(delay,x.t);
                    }
                }
                count+=w*h;
            }
            std::sort(errors.begin(),errors.end());
            std::sort(delays.begin(),delays.end());
            auto percentile=[](auto& values,double t){return values[size_t(t*double(values.size()))];};
            printf("step %.3f. captures + escapes %d. disagreement=%d / timeout=%d. Worst mismatch offset %.6f px @ %dp.\n",ds,4*w*h,bad,timeout,miss,h);
            printf("  %d escapes, direction error (rad) p50 %.3g p95 %.3g p99 %.3g max %.4g\n",good,
                percentile(errors,.50),percentile(errors,.95),percentile(errors,.99),theta);
            printf("  |delay error| (M) p50 %.3g p95 %.3g p99 %.3g max %.4g\n",percentile(delays,.5),percentile(delays,.95),percentile(delays,.99),delay);
            fflush(stdout);
            if(ds<.15 && (farBad>0||timeout>0||percentile(errors,.99)>.001||percentile(delays,.99)>.024))fail++;
        }
        printf("GPU cross-check: %s, %d comparisons\n",fail?"FAIL":"PASS",count);
        return fail?1:0;
    }catch(std::exception& e){printf("%s\n",e.what());return 2;}
}
