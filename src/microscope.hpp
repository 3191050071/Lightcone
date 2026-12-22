#pragma once
#include "gpu.hpp"
#include "ring.hpp"
#include <thread>
#include <atomic>

namespace lc {
// The display samples the secular terms plus one periodic angular orbit,
// tabulated in camera azimuth. Probe readings never come from this texture.
struct Microscope {
    static constexpr int azimuths=4096,phases=128;
    static constexpr std::array<double,5> spins{0,.46,.72,.96,-.72};
    int spin=0,layer=0;
    double az=.276,level=7.76,top=6,span=6.4;
    double gap=0,angleShift=0,extraTime=0,factor=0;
    double xScale=1;
    ring::Sample A{},B{};
    std::vector<V2> outline;
    gr::Camera camera()const{return {22,.18,0,spins[spin]};}
    void updateProbe(){
        ring::Critical c(camera(),tau*az);
        A=ring::solve(c,level);
        auto cr=c.at(0);
        double m=cr.minimumU(),aa=cr.a*cr.a;
        double k=std::sqrt(cr.d+6*m*cr.k-6*m*m*aa*cr.q);
        gap=ring::polarPeriod(cr)*k/ring::ln10;
        int dir=level+gap<=ring::last?1:-1;
        double b=level+dir*gap;
        B=ring::solve(c,b);
        if(std::abs(B.periods-A.periods-dir)>1.e-10){
            b-=(B.periods-A.periods-dir)*gap;
            B=ring::solve(c,b);
        }
        gap=std::abs(B.decades-A.decades);
        extraTime=std::abs(B.time-A.time);
        angleShift=deg(angle(A.sky,B.sky));
        factor=std::pow(10.,gap);
    }
    void setup(int id){
        spin=(id+int(spins.size()))%int(spins.size());
        outline.clear();
        for(int i=0;i<=360;i++){
            auto v=circle(i*rad);
            outline.push_back(v*gr::boundary(camera(),v));
        }
        updateProbe();
    }
    void reset(){
        az=.276;level=7.76;top=6;span=6.4;layer=0;xScale=1;
        setup(0);
    }
    void track(double s){
        double old=level;
        level=clamp(s,ring::first,ring::last);
        top=clamp(top+(level-old),ring::first,ring::last-span);
        updateProbe();
    }
    void magnify(double f){
        auto y=(level-top)/span;
        span=clamp(span*f,2.25,20.);
        top=clamp(level-span*y,ring::first,ring::last-span);
    }
    void scroll(double dt){
        if(level==ring::last)track(ring::first);
        else track(level+dt*.34);
    }
    void select(double angleFrac,double decades){
        az=clamp(angleFrac,0.,.999999);
        level=clamp(decades,ring::first,ring::last);
        updateProbe();
    }
    Draw settings(bool smooth=true)const{
        Draw s;
        s.display={.5f,float(top+.5*span),float(span),1};
        s.fx={float(layer),0,float(azimuths),float(phases)};
        s.flags.y=smooth?1.f:0.f;
        s.lens.w=layer==0?.42f:layer==1?.01f:-.09f;
        s.lens.x=.49f;
        return s;
    }
    void prepare(Renderer& re)const{prepare(re,camera());}
    static void prepare(Renderer& re,gr::Camera cam){
        if(re.polar&&re.polarSpin==cam.a)return;
        constexpr UINT stride=azimuths+1;
        std::vector<F4> data(stride*(phases+3));
        std::atomic<int> job{0};
        auto compute=[&]{
            ring::Column<phases> col;
            for(;;){
                int lo=job.fetch_add(32);
                if(lo>azimuths)break;
                for(int i=lo;i<=azimuths&&i<lo+32;i++){
                    col.make(ring::Critical(cam,tau*i/azimuths));
                    const auto& r=col.c;
                    data[i]={float(r.cycles),float(r.cyclesPerDecade),float(r.rotation),float(r.rotationPerDecade)};
                    data[i+stride]={float(r.time),float(r.timePerDecade),0,0};
                    for(int j=0;j<=phases;++j){
                        const auto& v=col.path[j];
                        data[i+stride*(j+2)]={float(v.x),float(v.y),float(v.z),float(col.residual[j])};
                    }
                }
            }
        };
        unsigned n=std::min(6u,std::thread::hardware_concurrency());
        {
            std::vector<std::jthread> workers;
            for(unsigned k=1;k<n;k++)workers.emplace_back(compute);
            compute();
        }
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=stride;desc.Height=phases+3;desc.SampleDesc.Count=1;
        desc.MipLevels=1;desc.ArraySize=1;desc.Format=rgba32;
        desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA b{data.data(),stride*sizeof(F4),0};
        ComPtr<ID3D11Texture2D> lookup;
        ComPtr<ID3D11ShaderResourceView> next;
        LC_CHECK(re.g.dev->CreateTexture2D(&desc,&b,&lookup));
        LC_CHECK(re.g.dev->CreateShaderResourceView(lookup.Get(),nullptr,&next));
        re.polar=next;re.polarSpin=cam.a;
    }
    void render(Renderer& re,const Target& target,Rect b,float dpi,bool smooth)const{
        prepare(re);
        auto shot=settings(smooth);
        shot.view={b.w*dpi,b.h*dpi,0,0};
        re.quad(target,re.ringShader.Get(),shot,nullptr,{b.x*dpi,b.y*dpi,b.w*dpi,b.h*dpi});
    }
};
} // namespace lc

