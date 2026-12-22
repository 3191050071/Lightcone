#include "encoder.hpp"
#include "radio.hpp"
#include "sound.hpp"
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <iostream>
#pragma comment(lib,"dwmapi.lib")
#pragma comment(lib,"gdi32.lib")

namespace lc {
class Window {
public:
    Graphics gpu;
    Renderer renderer{gpu};
    Desk desk;
    LiveSound sound;
    VideoJob loader;
    LetterJob letterJob;
    RenderJob film;
    HWND window=nullptr;
    ComPtr<IDXGISwapChain1> swap;
    Target screen;
    WINDOWPLACEMENT restore{sizeof(WINDOWPLACEMENT)};
    LONG style=0;
    bool resize=true,running=true,quiet=false,hidden=false,fault=false,ready=false;
    bool sideButton=false;
    int want=0;
    double last=0,baseTime=0,fullWait=0;
    int frameCount=0;
    fs::path dropped,savedFolder;
    std::string error;
    HICON big=nullptr;
    void init(HINSTANCE h,bool hide=false){
        hidden=hide;
        HICON icon=LoadIconW(h,MAKEINTRESOURCE(101));
        WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=procedure;
        wc.hInstance=h;wc.lpszClassName=L"LightconeNativeObservatory";wc.hIcon=icon;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        wc.hIconSm=icon;wc.style=CS_HREDRAW|CS_VREDRAW;
        if(!RegisterClassExW(&wc))throw std::runtime_error("Window class unavailable");
        RECT bounds{};SystemParametersInfoW(SPI_GETWORKAREA,0,&bounds,0);
        int mw=bounds.right-bounds.left,mh=bounds.bottom-bounds.top;
        int w=int(std::min(mw*.86,mh*.859*16./9.));
        int ht=w*9/16;
        if(!hide){w=std::min(mw-32,std::max(w,1000));ht=std::min(mh-66,std::max(ht,600));}
        RECT wr{0,0,hide?1440:w,hide?810:ht};
        style=WS_OVERLAPPEDWINDOW;
        AdjustWindowRectExForDpi(&wr,style,FALSE,0,GetDpiForSystem());
        int fw=wr.right-wr.left,fh=wr.bottom-wr.top;
        window=CreateWindowExW(WS_EX_ACCEPTFILES,wc.lpszClassName,L"光锥   /   LIGHTCONE",style,
            bounds.left+(mw-fw)/2,bounds.top+(mh-fh)/2,fw,fh,nullptr,nullptr,h,this);
        if(!window)throw std::runtime_error("Window creation failed");
        BOOL dark=TRUE;DwmSetWindowAttribute(window,20,&dark,sizeof(dark));
        COLORREF caption=RGB(6,11,18);
        DwmSetWindowAttribute(window,35,&caption,sizeof caption);
        gpu.init();renderer.init();
        desk.cv.init();desk.adapter=gpu.adapter;
        if(!gpu.discrete)desk.quality=0;
        desk.platform=[this](int action){want=action;};
        desk.sound=[this](int id,float p){if(!quiet&&!hidden)sound.event(id,p);};
        RECT rc{};GetClientRect(window,&rc);
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=rc.right;desc.Height=rc.bottom;
        desc.Format=bgra8;desc.SampleDesc.Count=1;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.BufferCount=2;desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        desc.Scaling=DXGI_SCALING_STRETCH;desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
        LC_CHECK(gpu.factory->CreateSwapChainForHwnd(gpu.dev.Get(),window,&desc,nullptr,nullptr,&swap));
        gpu.factory->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        ComPtr<IDXGIDevice1> dx;
        if(SUCCEEDED(gpu.dev.As(&dx)))dx->SetMaximumFrameLatency(1);
        size();
        desk.render(renderer,screen);
        LC_CHECK(swap->Present(0,0));
        ready=true;
        if(!hidden){
            ShowWindow(window,SW_SHOW);UpdateWindow(window);
            if(!quiet){
                sound.targetMix(desk.visible.camera.w,desk.visible.camera.y,desk.audio&&desk.hasFocus?.79:0,false);
                sound.launch();
            }
        }
        baseTime=last=now();
    }
    void size(){
        RECT rc{};GetClientRect(window,&rc);
        if(rc.right<=0||rc.bottom<=0)return;
        if(screen.tex){
            if(int(screen.width)==rc.right&&int(screen.height)==rc.bottom){resize=false;return;}
            desk.cv.detach();screen.reset();gpu.ctx->ClearState();gpu.ctx->Flush();
            LC_CHECK(swap->ResizeBuffers(0,rc.right,rc.bottom,DXGI_FORMAT_UNKNOWN,0));
        }
        ComPtr<ID3D11Texture2D> dest;LC_CHECK(swap->GetBuffer(0,IID_PPV_ARGS(&dest)));
        gpu.wrap(screen,dest.Get());resize=false;
        desk.layout(rc.right,rc.bottom);
        desk.changes++;desk.cancel();
    }
    void toggleFull(){
        if(!desk.wide){
            style=GetWindowLongW(window,GWL_STYLE);
            GetWindowPlacement(window,&restore);
            MONITORINFO monitor{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor);
            auto b=monitor.rcMonitor;
            SetWindowLongW(window,GWL_STYLE,LONG(WS_POPUP|(hidden?0:WS_VISIBLE)));
            SetWindowPos(window,HWND_TOP,b.left,b.top,b.right-b.left,b.bottom-b.top,SWP_FRAMECHANGED|SWP_NOACTIVATE);
        }else{
            SetWindowLongW(window,GWL_STYLE,style);
            if(hidden)restore.showCmd=SW_HIDE;
            SetWindowPlacement(window,&restore);
            SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        }
        resize=true;desk.wide=!desk.wide;
    }
    void platform(){
        int action=want;want=0;
        switch(action){
        case Full:toggleFull();return;
        case OpenFolder:
            if(!savedFolder.empty()){
                auto code=ShellExecuteW(window,L"open",savedFolder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
                if(reinterpret_cast<INT_PTR>(code)<=32)desk.message(L"保存位置  "+savedFolder.wstring(),5.);
            }else desk.message(L"用 S 保存画面，或按 V 制作短片");
            break;
        case Capture:case Export:{
            try{
                bool photo=action==Capture;
                auto file=savePath(photo?L".png":L"-rays.csv");
                if(photo)screenshot(renderer,desk,file,gpu.discrete?3840:2560,gpu.discrete?8:4);
                else if(desk.a.hasGraph())writeCSV(desk,file);
                else return;
                savedFolder=file.parent_path();desk.saved(file.filename().wstring());
                desk.emit(2);
            }catch(...){
                desk.message(L"保存失败，请检查程序目录权限和磁盘空间",4);
            }
            last=now();
            return;
        }
        case Radio:case RadioFile:{
            try{
                if(letterJob.active()){dropped.clear();desk.message(L"仍在处理上一段录音",1.6);break;}
                fs::path input;
                if(action==RadioFile){
                    input=dropped.empty()?chooseSoundtrack(window):dropped;
                    dropped.clear();
                    if(input.empty()){last=now();return;}
                }
                if(desk.a.mode!=Mode::Fall)desk.change(Mode::Fall);
                if(action==Radio&&letterJob.original){desk.playLetter(letterJob.original);return;}
                letterJob.begin(input);desk.radioLoading=true;
            }catch(...){dropped.clear();desk.message(L"无法读取这段录音",3.);}
            last=now();return;
        }
        case RadioSave:{
            if(film.active()||!desk.a.letter.active())return;
            try{
                film.startStory(desk.a.letter.tape,savePath(L"-Return.mp4"));
                desk.exportProgress=0;desk.stopping=false;
                desk.message(L"正在使用自动运镜和收到的声音，导出整段 1080p 影片",3.);
            }catch(...){desk.message(L"无法创建影片，请检查保存位置",3.);}
            return;
        }
        case Encode:{
            if(film.active())return;
            try{
                auto file=savePath(L".mp4");
                film.start(desk.a.cut,file);
                desk.exportProgress=0;desk.stopping=false;
            }catch(...){desk.message(L"无法创建影片，请检查保存位置",4.);}
            return;
        }
        case StopEncode:if(film.active()){desk.stopping=true;film.cancel=true;}return;
        case Movie:{
            try{
                if(loader.active()){dropped.clear();desk.message(L"上一段影片仍在解码中",1.5);break;}
                auto file=dropped.empty()?chooseMovie(window):dropped;
                dropped.clear();
                if(!file.empty()){
                    if(desk.a.mode!=Mode::Time)desk.change(Mode::Time);
                    loader.begin(file);
                    desk.videoLoad=0;
                    desk.message(L"正在载入影片   ·   保留开头 8 秒",1.6);
                }
            }catch(...){
                dropped.clear();desk.message(L"无法打开这段影片",3.);
            }
            last=now();return;
        }
        case Photo:{
            try{
                auto file=dropped.empty()?choosePhoto(window):dropped;
                dropped.clear();
                if(!file.empty()){loadPhoto(renderer,desk,file);loader.cancel=true;desk.emit(1);}
            }catch(...){
                dropped.clear();desk.message(L"无法打开这张图，请试用较小的 PNG、JPEG 或 BMP",4.);
            }
            last=now();return;
        }
        }
    }
    void frame(bool sync=true){
        if(want)platform();
        if(loader.active()&&desk.a.mode!=Mode::Time)loader.cancel=true;
        loader.poll(renderer,desk);letterJob.poll(desk);
        if(film.active()){
            desk.exportProgress=float(film.frames.load())/float(film.total);
            if(film.done){
                film.task.join();desk.exportProgress=-1;desk.stopping=false;
                if(film.completed){
                    savedFolder=film.path.parent_path();desk.saved(film.path.filename().wstring());
                    desk.emit(2);
                }else if(film.cancel)desk.message(L"已取消导出");
                else desk.message(L"未能导出。请检查磁盘和系统编码器，或尝试 720p 无声导出",5.);
            }
        }
        if(resize)size();
        if(!screen.tex)return;
        double at=now();
        double dt=clamp(at-last,0.,.1);last=at;
        desk.tick(dt);
        if(!quiet&&!hidden)sound.targetMix(desk.visible.camera.w,desk.visible.camera.y,
            desk.audio&&desk.hasFocus?.79:0,desk.a.hasGraph(),desk.a.mode==Mode::Fall&&!desk.a.letter.active()?desk.a.drop.frequency():0,
            desk.a.letter.tape,desk.a.letter.time,desk.a.paused);
        desk.render(renderer,screen);
        if(sync)LC_CHECK(swap->Present(1,0));
        double took=now()-at;
        desk.renderMs+=float((took*1000-desk.renderMs)*.084);
        frameCount++;
        if(at-baseTime>=.5){
            desk.hz=float(frameCount/(at-baseTime));baseTime=at;frameCount=0;
        }
    }
    int run(){
        MSG msg{};
        while(running){
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)running=false;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(!running)break;
            if(IsIconic(window)){
                sound.targetMix(0,0,0,false);
                WaitMessage();last=now();continue;
            }
            double start=now();
            frame();
            double cap=desk.hasFocus?1./90:1./15;
            double remain=cap-(now()-start);
            if(remain>.002)
                MsgWaitForMultipleObjects(0,nullptr,FALSE,DWORD((remain-.0008)*1000),QS_ALLINPUT);
        }
        if(fault)throw std::runtime_error(error);
        return 0;
    }
    ~Window(){
        ready=false;film.cancel=true;loader.cancel=true;sound.finish();
        if(gpu.ctx)gpu.ctx->ClearState();
        if(window&&IsWindow(window))DestroyWindow(window);
    }
    static LRESULT CALLBACK procedure(HWND h,UINT msg,WPARAM w,LPARAM l) noexcept {
        Window* app=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(msg==WM_NCCREATE) {
            app=static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));app->window=h;
        }
        if(app){
            try{return app->input(h,msg,w,l);}
            catch(const std::exception& e){app->fault=true;app->error=e.what();app->running=false;return 0;}
            catch(...){app->fault=true;app->error="Unexpected window error";app->running=false;return 0;}
        }
        return DefWindowProcW(h,msg,w,l);
    }
    LRESULT input(HWND h,UINT msg,WPARAM w,LPARAM l){
        auto pos=[&]()->V2{return {GET_X_LPARAM(l)/desk.dpi,GET_Y_LPARAM(l)/desk.dpi};};
        switch(msg){
        case WM_CLOSE:running=false;return 0;
        case WM_DESTROY:running=false;PostQuitMessage(0);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_GETMINMAXINFO:{
            auto m=reinterpret_cast<MINMAXINFO*>(l);
            m->ptMinTrackSize={968,602};
            return 0;}
        case WM_SIZE:resize=true;return 0;
        case WM_DPICHANGED:{
            const RECT& b=*reinterpret_cast<RECT*>(l);
            SetWindowPos(h,nullptr,b.left,b.top,b.right-b.left,b.bottom-b.top,SWP_NOACTIVATE|SWP_NOZORDER);
            resize=true;return 0;
        }
        case WM_ACTIVATE:desk.hasFocus=LOWORD(w)!=WA_INACTIVE;
            if(!desk.hasFocus){
                desk.cancel();
                if(desk.a.letter.active())desk.a.paused=true;
                sound.targetMix(0,0,0,false);
            }return 0;
        case WM_PAINT:{PAINTSTRUCT ps{};BeginPaint(h,&ps);EndPaint(h,&ps);return 0;}
        }
        if(!ready)return DefWindowProcW(h,msg,w,l);
        switch(msg){
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
            if(!hidden)SetCapture(h);
            desk.press(pos(),msg==WM_RBUTTONDOWN);return 0;
        case WM_LBUTTONUP:case WM_RBUTTONUP:
            desk.release(pos());if(GetCapture()==h)ReleaseCapture();
            return 0;
        case WM_CAPTURECHANGED:desk.cancel();return 0;
        case WM_MOUSEMOVE:{
            TRACKMOUSEEVENT tr{sizeof tr,TME_LEAVE,h,0};if(!hidden)TrackMouseEvent(&tr);
            desk.move(pos());return 0;
        }
        case WM_MOUSELEAVE:desk.cursor={-200,-200};desk.hover=None;return 0;
        case WM_MOUSEWHEEL:{
            POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&p);
            desk.scroll({p.x/desk.dpi,p.y/desk.dpi},double(GET_WHEEL_DELTA_WPARAM(w))/WHEEL_DELTA);
            return 0;
        }
        case WM_SETCURSOR:
            if(LOWORD(l)==HTCLIENT){
                auto id=desk.hover;
                LPCWSTR shape=desk.a.immersive&&!desk.showUI()?nullptr:
                    Desk::slider(id)?IDC_SIZEWE:id==Diagram?IDC_SIZEALL:
                    id==MovieSource||id==RingOrbit||id==RingMap?IDC_CROSS:
                    id==Picture?(desk.a.mode==Mode::Path||desk.a.mode==Mode::Time?IDC_CROSS:IDC_ARROW):
                    id==None||id==Sheet||id==HelpSurface?IDC_ARROW:IDC_HAND;
                SetCursor(shape?LoadCursorW(nullptr,shape):nullptr);
                return TRUE;
            }
            break;
        case WM_DROPFILES:{
            auto files=reinterpret_cast<HDROP>(w);
            UINT n=DragQueryFileW(files,0,nullptr,0);
            std::wstring path(n+1,0);
            if(n&&DragQueryFileW(files,0,path.data(),n+1)){path.resize(n);dropped=path;want=dropAction(dropped);}
            DragFinish(files);return 0;
        }
        case WM_SYSKEYDOWN:if(w==VK_RETURN){if(!(l&(1<<30)))desk.act(Full);return 0;}break;
        case WM_KEYDOWN:
            if(!(l&(1<<30))||w==VK_LEFT||w==VK_RIGHT)desk.key(unsigned(w),GetKeyState(VK_SHIFT)<0);
            return 0;
        }
        return DefWindowProcW(h,msg,w,l);
    }
};
} // namespace lc


#ifndef LC_NO_ENTRY
namespace lc {
inline int selfCheck(Window& win,const fs::path& output){
    std::ofstream log(output,std::ios::binary);
    if(!log)return 3;
    auto& ui=win.desk;
    ui.script=true;
    auto expect=[&](bool ok,const char* item){
        log<<(ok?"OK ":"ERROR ")<<item<<"\n"<<std::flush;
        if(!ok)throw std::runtime_error(item);
    };
    win.frame(false);
    log<<"GPU "<<utf8(win.gpu.adapter)<<" "<<win.screen.width<<"x"<<win.screen.height<<"\n";
    auto pix=win.gpu.read<uint32_t>(win.screen);
    int bright=0,dark=0;
    for(auto p:pix){
        if((p&0xff00)>0xb000)++bright;
        if((p&0xff00)<0x1300)++dark;
    }
    expect(bright>200&&dark>1000,"Rendered nonuniform HDR scene through the actual swap chain");
    auto click=[&](V2 p){
        auto l=MAKELPARAM(int(p.x*ui.dpi),int(p.y*ui.dpi));
        SendMessageW(win.window,WM_MOUSEMOVE,0,l);
        SendMessageW(win.window,WM_LBUTTONDOWN,MK_LBUTTON,l);
        SendMessageW(win.window,WM_LBUTTONUP,0,l);
        win.frame(false);
    };
    auto press=[&](int id){
        auto i=std::find_if(ui.zones.begin(),ui.zones.end(),[&](auto& b){return b.control==id;});
        if(i==ui.zones.end())throw std::runtime_error("missing control "+std::to_string(id));
        click({i->rect.cx(),i->rect.cy()});
    };
    press(Params);expect(ui.a.panel==1,"Open instrument controls");
    press(PanelBack);expect(!ui.a.panel,"Close instrument controls");
    click({ui.width*.46,ui.height*.26});
    expect(ui.a.mode==Mode::Path&&ui.a.ray.current.steps>3&&!ui.a.ray.pair,"Pixel selection");
    press(RunPair);
    expect(ui.a.ray.pair&&ui.a.ray.current.escape&&ui.a.ray.twin.captured,"Critical pair diverges");
    press(EchoView);expect(ui.a.echo.beams.size()==4,"Four retarded image paths");
    for(auto& b:ui.a.echo.beams)expect(b.error<3.e-7,"Source hit within angular tolerance");
    press(Echo2);expect(ui.a.echo.selected==2,"Isolate one image");
    press(SetSpin);expect(ui.a.echo.spin==3&&ui.a.echo.beams.size()==4,"Change spin and solve");
    press(Mass);expect(ui.a.echo.mass==2,"Change mass");
    press(LensView);press(Sky);expect(ui.a.lensStyle==1,"Sky comparison");
    press(TimeView);
    auto& t=ui.a.projector;
    expect(ui.a.mode==Mode::Time&&t.images.size()>=2&&std::abs(t.delta()-1.666)<.001,"Time projection and two retarded samples");
    SendMessageW(win.window,WM_KEYDOWN,VK_SPACE,0);win.frame(false);
    double r=t.relative();
    press(MovieMass);
    expect(t.mass==70000&&std::abs(t.relative()-r)<.00001,"Change time scale at constant sample A");
    press(MovieCursor);
    expect(ui.a.paused&&std::abs(t.relative()-.5)<.004,"Scrub paused clip");
    press(MovieSource);
    expect(norm(t.probe-V2{.5,.5})<.01,"Inverse source picking");
    press(RingView);
    auto& mic=ui.a.micro;
    expect(ui.a.mode==Mode::Ring&&std::abs(mic.factor-535.492)<.01,"Unwrap the near-critical sky and recover Schwarzschild scaling");
    press(RingMap);press(RingTrack);press(RingSpin);
    expect(mic.spin==1&&mic.level>52&&mic.level<54&&mic.angleShift>.1,"Spin changes the recurrent sky");
    press(RingTime);expect(mic.layer==2,"Near-critical arrival-time contours");
    press(Guide);press(202);expect(ui.helpPage==2&&ui.blocked(),"Model guide");
    SendMessageW(win.window,WM_KEYDOWN,VK_ESCAPE,0);win.frame(false);
    press(FallView);press(GoHorizon);
    expect(ui.a.drop.radius()==2.&&ui.a.paused&&std::abs(deg(fall::shadow(2.))-42.10345)<.0001,"Free-fall horizon");
    press(LookOut);press(Uplink);
    expect(ui.a.drop.view==1&&std::abs(ui.a.drop.frequency()-217.233)<.001,"Redshift of uplink");
    auto tape=std::make_shared<fall::Transmission>(fall::Recording::score());
    ui.playLetter(tape);ui.a.letter.seek(.66);win.frame(false);
    expect(std::abs(tape->heard-42.468917)<1.e-5&&ui.a.letter.active(),"Render the 24 second transmission at a retarded time");
    ui.closeLetter();win.frame(false);
    press(Observe);expect(ui.a.mode==Mode::Observe,"Restore camera");
    press(Studio);press(KeyA);press(KeyB);
    expect(ui.a.panel==3&&!ui.thumbs[1].empty(),"Save two shot poses with thumbnails");
    press(CutLength);press(CutSize);press(CutMusic);
    press(CutTest);expect(ui.a.preview,"Preview a shot");
    SendMessageW(win.window,WM_KEYDOWN,VK_ESCAPE,0);win.frame(false);
    expect(!ui.a.preview&&ui.a.panel==3,"Stop preview and restore the editor");
    press(PanelBack);
    LC_CHECK(win.swap->Present(0,0));
    win.gpu.flush();
    expect(SUCCEEDED(win.gpu.dev->GetDeviceRemovedReason()),"GPU active");
    log<<"LIGHTCONE_OK\n";return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(OleInitialize(nullptr)))return 1;
    int argc=0;
    wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    bool hidden=argc>=2&&std::wstring_view(argv[1])==L"--selftest";
    int code=1;
    try{
        lc::Window app;app.quiet=hidden;
        if(!hidden){
            for(int i=1;i<argc;i++){
                if(std::wstring_view(argv[i])==L"--mute")app.desk.audio=false;
                else if(std::wstring_view(argv[i])==L"--letter")app.want=lc::Radio;
                else{app.dropped=argv[i];app.want=lc::dropAction(app.dropped);}
            }
        }
        app.init(instance,hidden);
        if(hidden)code=lc::selfCheck(app,argc>=3?std::filesystem::path(argv[2]):std::filesystem::path(L"lightcone-selftest.txt"));
        else code=app.run();
    }catch(const std::exception& e){
        if(hidden){
            std::ofstream proof(argc>=3?std::filesystem::path(argv[2]):std::filesystem::path(L"lightcone-selftest.txt"),std::ios::app);
            proof<<"LIGHTCONE_FAIL "<<e.what()<<"\n";
        }else{
            std::string text=e.what();
            std::wstring msg=L"程序无法继续运行，请检查 Direct3D 11 显卡与显示驱动。\n\n";
            msg+=std::wstring(text.begin(),text.end());
            MessageBoxW(nullptr,msg.c_str(),L"光锥",MB_ICONERROR|MB_OK);
        }
    }
    LocalFree(argv);OleUninitialize();
    return code;
}
#endif
