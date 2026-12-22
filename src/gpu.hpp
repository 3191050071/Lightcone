#pragma once
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <stdexcept>
#include <string>
#include <cstdio>
#include <filesystem>
#include <chrono>
#include "kerr.hpp"

#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"user32.lib")

extern "C" {
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
namespace lc {
#include "VS.h"
#include "skyAtlas.h"
#include "diskAtlas.h"
#include "cast.h"
#include "plunge.h"
#include "present.h"
#include "lab.h"
#include "flatScreen.h"
#include "unravel.h"
#include "pointAtlas.h"

using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
inline void checkHR(HRESULT hr,const char* site) {
    if(FAILED(hr)){
        char msg[320];
        std::snprintf(msg,sizeof msg,"%s [HRESULT %08lx]",site,hr);
        throw std::runtime_error(msg);
    }
}
#define LC_CHECK(x) checkHR((x),#x)
inline double now(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Rect {
    float x=0,y=0,w=0,h=0;
    float r()const{return x+w;}
    float b()const{return y+h;}
    float cx()const{return x+w*.5f;}
    float cy()const{return y+h*.5f;}
    bool contains(V2 v)const{return v.x>=x&&v.x<r()&&v.y>=y&&v.y<b();}
};
struct alignas(16) F4{float x=0,y=0,z=0,w=0;};
struct Draw {
    F4 camera{33.f,.125f,0,.42f};
    F4 lens{.259f,-.09f,16.f/9,-.25f};
    F4 clock{0,.163f,1,.26f};
    F4 view{1280,720,0,0};
    F4 disk{0,31,0,0};
    F4 flags{0,.76f,1,0};
    F4 shift{0,0,-1,0};
    F4 back{.80f,1.5f,0,1};
    F4 screen{};
    F4 source{};
    F4 fx{0,.78f,0,0};
    F4 display{};
    gr::Camera cam()const{return {camera.x,camera.y,camera.z,camera.w};}
    void update(int width,int height){
        disk.x=float(gr::isco(camera.w));
        disk.z=float(gr::horizon(camera.w));
        view.x=float(width);view.y=float(height);
    }
    V2 film(V2 pt,Rect rect)const{
        V2 q={(pt.x-rect.cx())*2/rect.h,(rect.cy()-pt.y)*2/rect.h};
        double co=std::cos(lens.y),si=std::sin(lens.y);
        return {shift.x+lens.x*(co*q.x-si*q.y),shift.y+lens.x*(si*q.x+co*q.y)};
    }
    V2 project(V2 p,Rect rect)const{
        double co=std::cos(lens.y),si=std::sin(lens.y);
        p=p-V2{shift.x,shift.y};
        return {rect.cx()+(.5*rect.h/lens.x)*(co*p.x+si*p.y),rect.cy()+(.5*rect.h/lens.x)*(si*p.x-co*p.y)};
    }
};
struct Target {
    ComPtr<ID3D11Texture2D> tex;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11ShaderResourceView> view;
    UINT width=0,height=0;
    void reset(){*this=Target{};}
    Rect rect()const{return {0,0,float(width),float(height)};}
};
constexpr DXGI_FORMAT rgba16=DXGI_FORMAT_R16G16B16A16_FLOAT;
constexpr DXGI_FORMAT bgra8=DXGI_FORMAT_B8G8R8A8_UNORM;
constexpr DXGI_FORMAT rgba32=DXGI_FORMAT_R32G32B32A32_FLOAT;

struct Graphics {
    ComPtr<IDXGIFactory2> factory;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IWICImagingFactory> codec;
    std::wstring adapter;
    bool discrete=false;
    void init() {
        LC_CHECK(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
        std::vector<std::pair<size_t,ComPtr<IDXGIAdapter1>>> all;
        for(UINT i=0;;i++){
            ComPtr<IDXGIAdapter1> ad;
            if(FAILED(factory->EnumAdapters1(i,&ad)))break;
            DXGI_ADAPTER_DESC1 info{};ad->GetDesc1(&info);
            if(!(info.Flags&DXGI_ADAPTER_FLAG_SOFTWARE))all.emplace_back(info.DedicatedVideoMemory,ad);
        }
        std::stable_sort(all.begin(),all.end(),[](const auto& a,const auto& b){return a.first>b.first;});
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        for(const auto& item:all){
            if(SUCCEEDED(D3D11CreateDevice(item.second.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                &level,1,D3D11_SDK_VERSION,&dev,nullptr,&ctx))) {
                DXGI_ADAPTER_DESC1 info{};item.second->GetDesc1(&info);
                adapter=info.Description;
                discrete=info.DedicatedVideoMemory>=2ull*1024*1024*1024;
                break;
            }
        }
        if(!dev)throw std::runtime_error("A hardware Direct3D 11 device is required.");
        LC_CHECK(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&codec)));
    }
    void wrap(Target& tgt,ID3D11Texture2D* tex, bool sample=false){
        tgt.reset(); tgt.tex=tex;
        D3D11_TEXTURE2D_DESC desc{};tex->GetDesc(&desc);
        tgt.width=desc.Width;tgt.height=desc.Height;
        LC_CHECK(dev->CreateRenderTargetView(tex,nullptr,&tgt.rtv));
        if(sample)LC_CHECK(dev->CreateShaderResourceView(tex,nullptr,&tgt.view));
    }
    Target target(UINT width,UINT height,DXGI_FORMAT fmt=bgra8,bool mip=false){
        D3D11_TEXTURE2D_DESC d{};
        d.Width=width;d.Height=height;d.Format=fmt;d.MipLevels=mip?0:1;
        d.ArraySize=1;d.SampleDesc.Count=1;
        d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        if(mip)d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tex;
        LC_CHECK(dev->CreateTexture2D(&d,nullptr,&tex));
        Target t;wrap(t,tex.Get(),true);
        return t;
    }
    void flush(){
        D3D11_QUERY_DESC d{D3D11_QUERY_EVENT,0};
        ComPtr<ID3D11Query> q;
        LC_CHECK(dev->CreateQuery(&d,&q));
        ctx->End(q.Get());ctx->Flush();
        while(true){
            HRESULT hr=ctx->GetData(q.Get(),nullptr,0,0);
            if(hr==S_OK)break;
            LC_CHECK(hr);SwitchToThread();
        }
    }
    void clear(const Target& target,F4 c={0,0,0,1}) {
        ctx->ClearRenderTargetView(target.rtv.Get(),&c.x);
    }
    template<class T> std::vector<T> read(const Target& target) {
        D3D11_TEXTURE2D_DESC desc{};target.tex->GetDesc(&desc);
        desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        desc.BindFlags=desc.MiscFlags=0;desc.MipLevels=1;
        ComPtr<ID3D11Texture2D> staging;
        LC_CHECK(dev->CreateTexture2D(&desc,nullptr,&staging));
        ctx->CopySubresourceRegion(staging.Get(),0,0,0,0,target.tex.Get(),0,nullptr);
        std::vector<T> data(size_t(target.width)*target.height);
        D3D11_MAPPED_SUBRESOURCE map{};
        LC_CHECK(ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&map));
        for(UINT y=0;y<target.height;y++)
            std::memcpy(data.data()+size_t(y)*target.width,(char*)map.pData+size_t(map.RowPitch)*y,sizeof(T)*target.width);
        ctx->Unmap(staging.Get(),0);return data;
    }
    void png(const Target& t,const fs::path& path){
        auto data=read<uint32_t>(t);
        ComPtr<IWICStream> stream;ComPtr<IWICBitmapEncoder> encoder;ComPtr<IWICBitmapFrameEncode> f;
        LC_CHECK(codec->CreateStream(&stream));
        LC_CHECK(stream->InitializeFromFilename(path.c_str(),GENERIC_WRITE));
        LC_CHECK(codec->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
        LC_CHECK(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));
        LC_CHECK(encoder->CreateNewFrame(&f,nullptr));
        LC_CHECK(f->Initialize(nullptr));
        LC_CHECK(f->SetSize(t.width,t.height));
        WICPixelFormatGUID fmt=GUID_WICPixelFormat32bppBGRA;
        LC_CHECK(f->SetPixelFormat(&fmt));
        LC_CHECK(f->WritePixels(t.height,t.width*4,t.width*t.height*4,(BYTE*)data.data()));
        LC_CHECK(f->Commit());LC_CHECK(encoder->Commit());
    }
};

} // namespace lc
#include "sky.hpp"
namespace lc {
struct RenderSet {
    Target a,b;
    int streak=0;
    void clear(){a.reset();b.reset();streak=0;}
};
struct Renderer {
    Graphics& g;
    ComPtr<ID3D11VertexShader> full;
    ComPtr<ID3D11PixelShader> traceShader,postShader,diskShader,skyShader,labShader,filmShader,ringShader,starShader,fallShader;
    ComPtr<ID3D11SamplerState> repeat,clampSS,aniso;
    ComPtr<ID3D11ShaderResourceView> noise,photo,diffuse,points,movie,polar;
    double polarSpin=-2;
    ComPtr<ID3D11Buffer> cb;
    Target disk,sky,spark;
    explicit Renderer(Graphics& gfx):g(gfx){}
    void quad(const Target& out,ID3D11PixelShader* pixel,Draw draw,
        ID3D11ShaderResourceView* prev=nullptr,Rect screen={}) {
        ID3D11DeviceContext* c=g.ctx.Get();
        if(screen.w<=0)screen=out.rect();
        draw.screen={float(out.width),float(out.height),screen.x,screen.y};
        c->UpdateSubresource(cb.Get(),0,nullptr,&draw,0,0);
        c->VSSetShader(full.Get(),nullptr,0);
        c->PSSetShader(pixel,nullptr,0);
        c->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        c->OMSetRenderTargets(1,out.rtv.GetAddressOf(),nullptr);
        c->OMSetBlendState(nullptr,nullptr,~0u);
        c->OMSetDepthStencilState(nullptr,0);
        c->RSSetState(nullptr);
        D3D11_VIEWPORT vp{screen.x,screen.y,screen.w,screen.h,0,1};
        c->RSSetViewports(1,&vp);
        ID3D11ShaderResourceView* views[]={noise.Get(),pixel==diskShader.Get()?nullptr:disk.view.Get(),
            pixel==skyShader.Get()?nullptr:sky.view.Get(),photo.Get(),prev,nullptr,diffuse.Get(),points.Get(),movie.Get(),polar.Get(),pixel==starShader.Get()?nullptr:spark.view.Get()};
        ID3D11SamplerState* samplers[]={repeat.Get(),clampSS.Get(),aniso.Get()};
        c->PSSetShaderResources(0,11,views);c->PSSetSamplers(0,3,samplers);
        c->IASetInputLayout(nullptr);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->Draw(3,0);
        ID3D11ShaderResourceView* nulls[11]{};
        c->PSSetShaderResources(0,11,nulls);
        c->OMSetRenderTargets(0,nullptr,nullptr);
    }
    void init() {
        auto& dev=g.dev;
        LC_CHECK(dev->CreateVertexShader(g_VS,sizeof g_VS,nullptr,&full));
        LC_CHECK(dev->CreatePixelShader(g_cast,sizeof g_cast,nullptr,&traceShader));
        LC_CHECK(dev->CreatePixelShader(g_plunge,sizeof g_plunge,nullptr,&fallShader));
        LC_CHECK(dev->CreatePixelShader(g_present,sizeof g_present,nullptr,&postShader));
        LC_CHECK(dev->CreatePixelShader(g_pointAtlas,sizeof g_pointAtlas,nullptr,&starShader));
        LC_CHECK(dev->CreatePixelShader(g_unravel,sizeof g_unravel,nullptr,&ringShader));
        LC_CHECK(dev->CreatePixelShader(g_flatScreen,sizeof g_flatScreen,nullptr,&filmShader));
        LC_CHECK(dev->CreatePixelShader(g_lab,sizeof g_lab,nullptr,&labShader));
        LC_CHECK(dev->CreatePixelShader(g_diskAtlas,sizeof g_diskAtlas,nullptr,&diskShader));
        LC_CHECK(dev->CreatePixelShader(g_skyAtlas,sizeof g_skyAtlas,nullptr,&skyShader));
        D3D11_BUFFER_DESC bd{};
        bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;bd.ByteWidth=sizeof(Draw);
        LC_CHECK(dev->CreateBuffer(&bd,nullptr,&cb));
        D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.MaxLOD=15;
        sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        LC_CHECK(dev->CreateSamplerState(&sd,&repeat));
        sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        LC_CHECK(dev->CreateSamplerState(&sd,&clampSS));
        sd.AddressU=D3D11_TEXTURE_ADDRESS_WRAP;sd.Filter=D3D11_FILTER_ANISOTROPIC;sd.MaxAnisotropy=8;
        LC_CHECK(dev->CreateSamplerState(&sd,&aniso));
        uint32_t seed=0x288a4b31;
        std::vector<uint32_t> values(128*128*128);
        for(auto& v:values){
            seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;v=seed;
        }
        D3D11_TEXTURE3D_DESC td{};td.Width=td.Height=td.Depth=128;td.MipLevels=1;
        td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        td.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA input{values.data(),128*4,128*128*4};
        ComPtr<ID3D11Texture3D> vol;
        LC_CHECK(dev->CreateTexture3D(&td,&input,&vol));
        LC_CHECK(dev->CreateShaderResourceView(vol.Get(),nullptr,&noise));
        stellarCatalog(dev.Get(),&diffuse,&points);
        disk=g.target(4096,2048,DXGI_FORMAT_R8G8B8A8_UNORM,true);
        sky=g.target(4096,2048,DXGI_FORMAT_R11G11B10_FLOAT,true);
        quad(disk,diskShader.Get(),Draw{});
        g.ctx->GenerateMips(disk.view.Get());
        quad(sky,skyShader.Get(),Draw{});
        g.ctx->GenerateMips(sky.view.Get());
        diffuse.Reset();
        spark=g.target(2048,1024,DXGI_FORMAT_R11G11B10_FLOAT,true);
        quad(spark,starShader.Get(),Draw{});
        g.ctx->GenerateMips(spark.view.Get());
    }
    void sample(RenderSet& s,Draw d,int w,int h,float historyWeight=0){
        if(int(s.a.width)!=w||int(s.a.height)!=h){
            s.clear();
            s.a=g.target(w,h,rgba16,true);
            s.b=g.target(w,h,rgba16,true);
        }
        d.update(w,h);
        d.flags.w=s.streak?historyWeight:0;
        quad(s.b,d.flags.x==8?fallShader.Get():traceShader.Get(),d,s.streak?s.a.view.Get():nullptr);
        std::swap(s.a,s.b);++s.streak;
    }
    void finish(RenderSet& s,Draw d,const Target& out,Rect region={}){
        d.update(s.a.width,s.a.height);
        g.ctx->GenerateMips(s.a.view.Get());
        quad(out,postShader.Get(),d,s.a.view.Get(),region);
    }
    static float jitter(int i,int base){
        float r=0,f=1;
        for(;i>0;i/=base){f/=float(base);r+=f*float(i%base);}
        return r-.5f;
    }
    void still(RenderSet& s,Draw d,const Target& out,int spp=1,Rect region={}){
        if(region.w<=0) region=out.rect();
        d.lens.z=region.w/region.h;
        for(int i=0;i<spp;i++){
            if(spp>1){d.view.z=jitter(i+1,2);d.view.w=jitter(i+1,3);}
            sample(s,d,int(region.w),int(region.h),float(i)/float(i+1));
        }
        finish(s,d,out,region);
    }
};
} // namespace lc

