#pragma once
#include "input.hpp"
#include <fstream>
#include <iomanip>
#include <shlobj.h>
#include <commdlg.h>
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"comdlg32.lib")
namespace lc {
inline fs::path exeFolder(){
    std::wstring name(32768,0);
    auto n=GetModuleFileNameW(nullptr,name.data(),DWORD(name.size()));
    name.resize(n);
    return fs::path(name).parent_path();
}
inline fs::path choosePhoto(HWND window){
    wchar_t file[32768]{};
    OPENFILENAMEW box{};
    box.lStructSize=sizeof(box);
    box.lpstrFilter=L"图像文件\0*.jpg;*.jpeg;*.png;*.bmp;*.jfif\0\0";
    box.lpstrFile=file;box.nMaxFile=_countof(file);
    box.hwndOwner=window;box.lpstrTitle=L"放到黑洞背后的光幕上";
    box.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_EXPLORER;
    return GetOpenFileNameW(&box)?fs::path(file):fs::path{};
}
inline void loadPhoto(Renderer& re,Desk& ui,const fs::path& name){
    if(name.empty())return;
    ComPtr<IWICBitmapDecoder> dec;
    LC_CHECK(re.g.codec->CreateDecoderFromFilename(name.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&dec));
    GUID fmt{};LC_CHECK(dec->GetContainerFormat(&fmt));
    if(fmt!=GUID_ContainerFormatJpeg&&fmt!=GUID_ContainerFormatPng&&fmt!=GUID_ContainerFormatBmp)
        throw std::runtime_error("Only JPEG, PNG and BMP images supported.");
    ComPtr<IWICBitmapFrameDecode> f;
    LC_CHECK(dec->GetFrame(0,&f));
    UINT w=0,h=0;LC_CHECK(f->GetSize(&w,&h));
    if(!w||!h||w>45000||h>45000||UINT64(w)*h>160000000ull)throw std::runtime_error("Dimensions out of bounds");
    ComPtr<IWICBitmapSource> image;
    LC_CHECK(f.As(&image));
    ComPtr<IWICMetadataQueryReader> meta;
    int orient=1;
    if(SUCCEEDED(f->GetMetadataQueryReader(&meta))){
        PROPVARIANT prop{};
        if(SUCCEEDED(meta->GetMetadataByName(L"/app1/ifd/{ushort=274}",&prop))&&prop.vt==VT_UI2)
            orient=prop.uiVal;
        PropVariantClear(&prop);
    }
    if(std::max(w,h)>4096){
        const double scale=4096./std::max(w,h);
        w=std::max(1u,UINT(std::round(w*scale)));h=std::max(1u,UINT(std::round(h*scale)));
        ComPtr<IWICBitmapScaler> scaled;
        LC_CHECK(re.g.codec->CreateBitmapScaler(&scaled));
        LC_CHECK(scaled->Initialize(image.Get(),w,h,WICBitmapInterpolationModeFant));
        LC_CHECK(scaled.As(&image));
    }
    if(orient>=2&&orient<=8){
        static const int lut[]={0,0,8,2,16,9,1,17,3};
        ComPtr<IWICBitmapFlipRotator> turn;
        LC_CHECK(re.g.codec->CreateBitmapFlipRotator(&turn));
        LC_CHECK(turn->Initialize(image.Get(),WICBitmapTransformOptions(lut[orient])));
        LC_CHECK(turn.As(&image));
        LC_CHECK(image->GetSize(&w,&h));
    }
    ComPtr<IWICFormatConverter> conv;
    LC_CHECK(re.g.codec->CreateFormatConverter(&conv));
    LC_CHECK(conv->Initialize(image.Get(),GUID_WICPixelFormat32bppPRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    std::vector<uint32_t> px(size_t(w)*h);
    LC_CHECK(conv->CopyPixels(nullptr,w*4,w*h*4,reinterpret_cast<BYTE*>(px.data())));
    auto photo=re.g.target(w,h,DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,true);
    re.g.ctx->UpdateSubresource(photo.tex.Get(),0,nullptr,px.data(),w*4,0);
    re.g.ctx->GenerateMips(photo.view.Get());
    re.photo=photo.view;
    ui.change(Mode::Lens);
    ui.a.lensStyle=3;
    ui.a.photoAspect=float(w)/h;ui.a.photoSize=1;ui.a.photoRoll=0;
    ui.a.split=.42f;ui.a.customPhoto=true;
    ui.photoName=name.filename().wstring();
    ui.message(L"已装入本地图片    ·    拖动旋转，滚轮缩放",3);
}
inline fs::path savePath(const wchar_t* suffix){
    fs::path folder=exeFolder()/L"captures";
    std::error_code ec;fs::create_directories(folder,ec);
    if(ec){
        PWSTR path=nullptr;LC_CHECK(SHGetKnownFolderPath(FOLDERID_Pictures,KF_FLAG_CREATE,nullptr,&path));
        folder=fs::path(path)/L"Lightcone";
        CoTaskMemFree(path);fs::create_directories(folder);
    }
    SYSTEMTIME t{};GetLocalTime(&t);
    std::wstring stamp=fmt(L"Lightcone-%04d%02d%02d-%02d%02d%02d-%03d",int(t.wYear),int(t.wMonth),int(t.wDay),
                           int(t.wHour),int(t.wMinute),int(t.wSecond),int(t.wMilliseconds));
    fs::path result=folder/(stamp+suffix);
    for(int i=1;fs::exists(result);i++)result=folder/(stamp+L"-"+std::to_wstring(i)+suffix);
    return result;
}
inline void writeCSV(const Desk& ui,const fs::path& file){
    std::ofstream out(file,std::ios::binary);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out<<"ray,sense,a_over_M,observer_r_M,observer_lat_rad,observer_az_rad,slope_x,slope_y,"
          "lambda_M,Q_M2,stop,frame_index,t_BL_M,t_since_first_arrival_obs_s,mass_solar,"
          "r_M,theta_rad,phi_rad,x_BL_M,y_BL_M,z_BL_M,sky_arc_rad,source_error_rad\r\n";
    const bool echo=ui.a.mode==Mode::Echo;
    const auto c=echo?ui.a.echo.camera():ui.a.shot.cam();
    auto add=[&](int id,const gr::Trace& p,double error=0.){
        for(size_t j=0;j<p.pts.size();j++){
            const auto& s=p.pts[echo?p.pts.size()-1-j:j];
            double t=echo?p.time-s.time:s.time;
            out<<std::setprecision(16);
            out<<id<<","<<(echo?"forward":"past")<<","<<c.a<<","<<c.r<<","<<c.el<<","<<c.az<<","
                <<p.screen.x<<","<<p.screen.y<<","<<p.lambda<<","<<p.q<<","
                <<(echo?"observer":p.escape?"source_shell":p.captured?"horizon_guard":"step_limit")<<","
                <<j<<","<<t<<",";
            if(echo)out<<(t-ui.a.echo.first())*ui.a.echo.unitTime()<<","<<masses[ui.a.echo.mass];else out<<",";
            out<<","<<s.r<<","<<std::acos(clamp(s.dir.z,-1.,1.))<<","<<std::atan2(s.dir.y,s.dir.x)<<","
                <<s.p.x<<","<<s.p.y<<","<<s.p.z<<","<<(echo?p.arc-s.arc:s.arc)<<",";
            if(echo)out<<error;
            out<<"\r\n";
        }
    };
    if(echo){
        int i=1;for(const auto& b:ui.a.echo.beams)add(i++,b.ray,b.error);
    }else{
        add(1,ui.a.ray.current);
        if(ui.a.ray.pair)add(2,ui.a.ray.twin);
    }
    out.close();
}
inline void screenshot(Renderer& r,Desk& ui,const fs::path& file,int limit=3840,int samples=8){
    int oldW=ui.pw,oldH=ui.ph;
    const double f=double(limit)/std::max(oldW,oldH);
    int w=std::max(1,int(std::round(oldW*f))),h=std::max(1,int(std::round(oldH*f)));
    auto surface=r.g.target(w,h);
    // Use isolated accumulation and restore the window-space control geometry.
    auto controls=std::move(ui.zones);
    auto saved=std::move(ui.scene);
    bool tooltip=ui.tooltips,stats=ui.showStats;
    double until=ui.noticeEnd;
    auto restore=[&](){
        ui.cv.detach();ui.scene=std::move(saved);ui.zones=std::move(controls);
        ui.layout(oldW,oldH);ui.noticeEnd=until;ui.tooltips=tooltip;ui.showStats=stats;
        ui.changes++;
    };
    ui.scene={};ui.tooltips=ui.showStats=false;ui.noticeEnd=-1;
    try{
        ui.render(r,surface,samples,ui.a.mode!=Mode::Observe&&!(ui.a.mode==Mode::Fall&&ui.a.immersive));
        if(ui.a.letter.active()){
            ui.cv.start(surface,ui.dpi);
            if(ui.a.letter.finished()){
                auto graph=fall::reportFrame(ui.cv,*ui.a.letter.tape);
                ui.cv.text(L"无自旋黑洞    /    100 万太阳质量    /    径向信号    /    母船半径 80 M",graph.x-52,graph.b()+75,14,muted());
            }else fall::titles(ui.cv,*ui.a.letter.tape,ui.a.letter.time,!ui.a.letter.free);ui.cv.end();
        }
    }
    catch(...){restore();throw;}
    restore();r.g.png(surface,file);
}
} // namespace lc
