#pragma once
#include "files.hpp"
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <thread>
#include <atomic>
#include <cstddef>
#pragma comment(lib,"mfplat.lib")
#pragma comment(lib,"mfreadwrite.lib")
#pragma comment(lib,"mfuuid.lib")
#pragma comment(lib,"delayimp.lib")

namespace lc {
inline bool isMovie(const fs::path& path){
    auto ext=path.extension().wstring();
    for(auto suffix:{L".mp4",L".m4v",L".mov"})if(!_wcsicmp(ext.c_str(),suffix))return true;
    return false;
}
inline fs::path chooseMovie(HWND window){
    wchar_t file[32768]{};
    OPENFILENAMEW box{};
    box.lStructSize=sizeof(box);box.hwndOwner=window;
    box.lpstrFilter=L"影片  ·  推荐 H.264 MP4\0*.mp4;*.m4v;*.mov\0\0";
    box.lpstrFile=file;box.nMaxFile=_countof(file);
    box.lpstrTitle=L"时间光幕   /   载入本地影片的前 8 秒";
    box.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_EXPLORER;
    return GetOpenFileNameW(&box)?fs::path(file):fs::path{};
}

// Decode off the render thread. Only the file stream is exposed to Media
// Foundation. There is no URL reader and no audio or playback device.
struct MediaScope{
    MediaScope(){
        for(auto name:{L"mfplat.dll",L"mfreadwrite.dll"}){
            HMODULE api=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(!api)throw std::runtime_error("Media Foundation is unavailable");
            FreeLibrary(api);
        }
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        HRESULT hr=MFStartup(MF_VERSION,MFSTARTUP_NOSOCKET);
        if(FAILED(hr)){CoUninitialize();checkHR(hr,"MFStartup");}
    }
    ~MediaScope(){MFShutdown();CoUninitialize();}
};
struct RgbFrame {
    long stride=0;
    BYTE* row=nullptr;
    ComPtr<IMFMediaBuffer> buffer;
    ComPtr<IMF2DBuffer> plane;
    RgbFrame(IMFSample* sample,long fallback,UINT w,UINT h){
        LC_CHECK(sample->ConvertToContiguousBuffer(&buffer));
        if(SUCCEEDED(buffer.As(&plane))&&SUCCEEDED(plane->Lock2D(&row,&stride))){
            if(!row||std::abs(int64_t(stride))<int64_t(w)*4){
                plane->Unlock2D();throw std::runtime_error("Invalid pitch");
            }
            return;
        }
        plane.Reset();
        DWORD valid=0;
        stride=fallback;
        LC_CHECK(buffer->Lock(&row,nullptr,&valid));
        int64_t step=std::abs(int64_t(stride));
        if(!row||step<int64_t(w)*4||step*(h-1)+4*w>valid){
            buffer->Unlock();throw std::runtime_error("Invalid video frame");
        }
        if(stride<0)row+=step*(h-1);
    }
    ~RgbFrame(){if(plane)plane->Unlock2D();else if(buffer)buffer->Unlock();}
    RgbFrame(const RgbFrame&)=delete;
};
struct Clip {
    using Pixels=std::vector<uint32_t>;
    std::vector<Pixels> frames;
    UINT w=0,h=0;
    int rotation=0;
    double aspect=0;
    static constexpr int hz=24,cap=8*hz;
    double duration()const{return double(frames.size())/hz;}
    // Keep an upper bound of 768 x 432 x 192 texels, also in portrait.
    static void dimensions(UINT w0,UINT h0,UINT& tw,UINT& th){
        if(w0<2||h0<2||w0>8192||h0>8192||uint64_t(w0)*h0>9000000)
            throw std::runtime_error("Unsupported video dimensions");
        double f=std::min({1.,768./std::max(w0,h0),432./std::min(w0,h0)});
        tw=std::max(2u,UINT(w0*f)&~1u);th=std::max(2u,UINT(h0*f)&~1u);
    }
    Pixels resize(RgbFrame& img,UINT sw,UINT sh)const{
        Pixels result(size_t(w)*h);
        UINT cw=rotation%180?h:w,ch=rotation%180?w:h;
        for(UINT y=0;y<ch;++y){
            auto src=img.row+ptrdiff_t((2*y+1)*sh/(2*ch))*img.stride;
            if(rotation==0&&cw==sw){
                std::memcpy(result.data()+cw*y,src,4*cw);continue;
            }
            for(UINT x=0;x<cw;++x){
                UINT sx=(2*x+1)*sw/(2*cw);
                UINT idx=rotation==90?x*w+(w-y-1):rotation==270?(h-x-1)*w+y:
                    rotation==180?(h-y-1)*w+(w-x-1):y*w+x;
                std::memcpy(&result[idx],src+4*sx,4);
            }
        }
        return result;
    }
    void decode(const fs::path& path,std::atomic_bool& cancel,std::atomic<float>& progress){
        if(!isMovie(path)||!fs::is_regular_file(path))throw std::runtime_error("Unsupported video file");
        MediaScope scope;
        ComPtr<IMFByteStream> stream;
        LC_CHECK(MFCreateFile(MF_ACCESSMODE_READ,MF_OPENMODE_FAIL_IF_NOT_EXIST,MF_FILEFLAGS_NONE,path.c_str(),&stream));
        ComPtr<IMFAttributes> attr;
        LC_CHECK(MFCreateAttributes(&attr,4));
        LC_CHECK(attr->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING,TRUE));
        ComPtr<IMFSourceReader> reader;
        LC_CHECK(MFCreateSourceReaderFromByteStream(stream.Get(),attr.Get(),&reader));
        constexpr DWORD streamId=DWORD(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
        LC_CHECK(reader->SetStreamSelection(DWORD(MF_SOURCE_READER_ALL_STREAMS),FALSE));
        LC_CHECK(reader->SetStreamSelection(streamId,TRUE));
        ComPtr<IMFMediaType> native;
        LC_CHECK(reader->GetNativeMediaType(streamId,0,&native));
        UINT ow=0,oh=0,tw=0,th=0,px=1,py=1;
        LC_CHECK(MFGetAttributeSize(native.Get(),MF_MT_FRAME_SIZE,&ow,&oh));
        dimensions(ow,oh,tw,th);
        if(FAILED(MFGetAttributeRatio(native.Get(),MF_MT_PIXEL_ASPECT_RATIO,&px,&py))||!px||!py)px=py=1;
        rotation=int(MFGetAttributeUINT32(native.Get(),MF_MT_VIDEO_ROTATION,0));
        if(rotation!=90&&rotation!=180&&rotation!=270)rotation=0;
        aspect=double(ow)/oh*px/py;
        if(rotation%180)aspect=1./aspect;
        if(aspect<.1||aspect>10.)throw std::runtime_error("Unsupported aspect ratio");
        w=rotation%180?th:tw;h=rotation%180?tw:th;
        ComPtr<IMFMediaType> type;
        LC_CHECK(MFCreateMediaType(&type));
        LC_CHECK(type->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video));
        LC_CHECK(type->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32));
        LC_CHECK(MFSetAttributeSize(type.Get(),MF_MT_FRAME_SIZE,w,h));
        LC_CHECK(type->SetUINT32(MF_MT_VIDEO_ROTATION,0));
        if(FAILED(reader->SetCurrentMediaType(streamId,nullptr,type.Get()))){
            LC_CHECK(type->DeleteItem(MF_MT_FRAME_SIZE));
            LC_CHECK(reader->SetCurrentMediaType(streamId,nullptr,type.Get()));
        }
        auto actual=[&](UINT& sw,UINT& sh,LONG& stride){
            ComPtr<IMFMediaType> fmt;
            LC_CHECK(reader->GetCurrentMediaType(streamId,&fmt));
            GUID subtype{};
            LC_CHECK(fmt->GetGUID(MF_MT_SUBTYPE,&subtype));
            if(subtype!=MFVideoFormat_RGB32)throw std::runtime_error("RGB conversion failed");
            LC_CHECK(MFGetAttributeSize(fmt.Get(),MF_MT_FRAME_SIZE,&sw,&sh));
            UINT limitW=0,limitH=0;
            dimensions(sw,sh,limitW,limitH);
            // XVP normally consumes the rotation tag during RGB conversion.
            // Only apply residual orientation if the output still carries it.
            rotation=int(MFGetAttributeUINT32(fmt.Get(),MF_MT_VIDEO_ROTATION,0));
            if(rotation!=90&&rotation!=180&&rotation!=270)rotation=0;
            stride=LONG(MFGetAttributeUINT32(fmt.Get(),MF_MT_DEFAULT_STRIDE,UINT(-LONG(sw*4))));
        };
        UINT sw=0,sh=0;
        LONG stride=0;
        actual(sw,sh,stride);
        LONGLONG first=0;
        double lastT=0,lastEnd=0;
        Pixels previous;
        auto push=[&](const Pixels& v){
            frames.push_back(v);
            progress.store(float(frames.size())/cap,std::memory_order_relaxed);
        };
        // Select the nearest decoded frame at each fixed timeline sample.
        // This also copes with clips that have a nonzero start or variable FPS.
        frames.reserve(cap);
        for(int samples=0;samples<2401&&frames.size()<cap&&!cancel;samples++){
            DWORD flags=0;
            LONGLONG ts=0;
            ComPtr<IMFSample> sample;
            LC_CHECK(reader->ReadSample(streamId,0,nullptr,&flags,&ts,&sample));
            if(flags&MF_SOURCE_READERF_ERROR)throw std::runtime_error("Reader failure");
            if(flags&MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED)actual(sw,sh,stride);
            if(sample){
                if(previous.empty())first=ts;
                double t=(double(ts)-double(first))*1.e-7;
                if(t<lastT-.5)throw std::runtime_error("Invalid presentation order");
                if(!previous.empty()){
                    while(frames.size()<cap&&duration()<(lastT+t)*.5)push(previous);
                }
                if(frames.size()>=cap)break;
                RgbFrame frame(sample.Get(),stride,sw,sh);
                previous=resize(frame,sw,sh);
                LONGLONG dt=0;
                if(FAILED(sample->GetSampleDuration(&dt))||dt<=0)dt=416667;
                lastEnd=t+double(dt)*1.e-7;lastT=t;
            }
            if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
        }
        if(cancel)return;
        if(!previous.empty())while(frames.size()<cap&&duration()+.5/hz<lastEnd)push(previous);
        if(frames.size()<2)throw std::runtime_error("Video is empty or too short");
        progress=1;
    }
    void upload(Renderer& re,Desk& ui,const fs::path& path){
        if(!w||!h||frames.size()<2||frames.size()>cap)throw std::runtime_error("Invalid clip");
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=w;desc.Height=h;desc.ArraySize=UINT(frames.size());
        desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        desc.MipLevels=1;desc.SampleDesc.Count=1;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        UINT support=0;
        if(SUCCEEDED(re.g.dev->CheckFormatSupport(desc.Format,&support))&&(support&D3D11_FORMAT_SUPPORT_MIP_AUTOGEN)){
            desc.BindFlags|=D3D11_BIND_RENDER_TARGET;
            desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
            desc.MipLevels=std::min(6u,UINT(std::log2(std::max(w,h)))+1);
        }
        ComPtr<ID3D11Texture2D> tex;
        ComPtr<ID3D11ShaderResourceView> view;
        LC_CHECK(re.g.dev->CreateTexture2D(&desc,nullptr,&tex));
        LC_CHECK(re.g.dev->CreateShaderResourceView(tex.Get(),nullptr,&view));
        for(UINT i=0;i<frames.size();i++){
            re.g.ctx->UpdateSubresource(tex.Get(),D3D11CalcSubresource(0,i,desc.MipLevels),nullptr,frames[i].data(),w*4,0);
        }
        if(desc.MipLevels>1)re.g.ctx->GenerateMips(view.Get());
        re.movie=view;
        auto& t=ui.a.projector;
        t.video=true;t.videoDuration=duration();t.videoFrames=int(frames.size());
        t.videoAspect=aspect;t.videoHeight=int(h);t.reset();
        ui.movieName=path.filename().wstring();
        ui.change(Mode::Time);ui.a.paused=false;
        ui.message(fmt(L"已装入 %.2f 秒影片   ·   在右侧选一点",t.period()),2.4);
    }
};
struct VideoJob {
    std::atomic_bool cancel=false,done=false;
    std::atomic<float> progress=0;
    std::thread task;
    std::string error;
    fs::path name;
    Clip clip;
    bool active()const{return task.joinable();}
    ~VideoJob(){cancel=true;if(active())task.join();}
    void begin(const fs::path& path){
        if(active())throw std::runtime_error("Reader already busy");
        done=false;cancel=false;progress=0;name=path;error.clear();clip={};
        task=std::thread([this]{
            try{clip.decode(name,cancel,progress);}
            catch(const std::exception& e){error=e.what();}
            catch(...){error="Video reader error";}
            done=true;
        });
    }
    void poll(Renderer& re,Desk& ui){
        if(!active())return;
        if(!done){ui.videoLoad=progress.load();return;}
        task.join();
        ui.videoLoad=-1;
        if(!cancel){
            try{
                if(error.empty()){clip.upload(re,ui,name);ui.emit(1);}
            }catch(const std::exception& e){error=e.what();}
            if(!error.empty())ui.message(L"影片无法解码，请尝试本地 H.264 MP4（最高 4K）",4.);
        }
        clip={};name.clear();
    }
};
} // namespace lc

