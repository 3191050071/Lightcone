#define LC_NO_ENTRY
#include "../src/main.cpp"
using namespace lc;
int main(){
    try{
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        LC_CHECK(OleInitialize(nullptr));
        Window app;app.quiet=true;app.init(GetModuleHandleW(nullptr),true);
        auto& ui=app.desk;ui.script=true;
        auto require=[](bool result,const char* name){
            printf("%s %s\n",result?"OK":"ERROR",name);fflush(stdout);
            if(!result)throw std::runtime_error("check failed");
        };
        auto key=[&](int n){SendMessageW(app.window,WM_KEYDOWN,n,1);app.frame(false);};
        auto zone=[&](int n){
            auto it=std::find_if(ui.zones.begin(),ui.zones.end(),[&](auto& b){return b.control==n;});
            if(it==ui.zones.end())throw std::runtime_error(("missing "+std::to_string(n)).c_str());
            return it->rect;
        };
        auto mouse=[&](UINT msg,V2 p){
            auto l=MAKELPARAM(int(std::round(p.x*ui.dpi)),int(std::round(p.y*ui.dpi)));
            SendMessageW(app.window,msg,0,l);
        };
        auto drag=[&](V2 a,V2 b,bool right=false){
            mouse(WM_MOUSEMOVE,a);mouse(right?WM_RBUTTONDOWN:WM_LBUTTONDOWN,a);
            mouse(WM_MOUSEMOVE,b);mouse(right?WM_RBUTTONUP:WM_LBUTTONUP,b);app.frame(false);
        };
        auto press=[&](int id){
            auto z=zone(id);V2 v={z.cx(),z.cy()};
            drag(v,v);
        };
        auto drop=[&](const fs::path& file){
            auto v=fs::absolute(file).wstring();
            auto handle=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DROPFILES)+2*(v.size()+2));
            if(!handle)throw std::runtime_error("drop allocation failed");
            auto data=static_cast<DROPFILES*>(GlobalLock(handle));
            data->pFiles=sizeof(DROPFILES);data->fWide=TRUE;
            std::memcpy(data+1,v.data(),2*v.size());
            GlobalUnlock(handle);
            SendMessageW(app.window,WM_DROPFILES,WPARAM(handle),0);app.frame(false);
        };
        auto spin=[&](auto waiting){
            auto start=now();
            while(waiting()){
                app.frame(false);app.gpu.flush();
                if(now()-start>90)throw std::runtime_error("deadline");
            }
        };
        app.frame(false);
        // A resizable, hidden, real swap chain. No synthetic input is sent
        // to any other window.
        key(VK_F11);require(ui.wide&&ui.pw>=1280,"Borderless swap-chain resize");
        key(VK_F11);require(!ui.wide,"Restore original window size");
        SetWindowPos(app.window,nullptr,0,0,1200,741,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        app.frame(false);
        require(ui.pw<1200&&ui.pw>1000,"Arbitrary client dimensions");
        key('1');key('V');press(KeyA);
        auto a=ui.a.cut.key[0];
        drag({690,405},{1010,574});press(KeyB);
        auto b=ui.a.cut.key[1];
        require(std::abs(b.camera.z-a.camera.z)>.5&&std::abs(b.camera.y-a.camera.y)>.1,"Capture camera motion");
        press(CutTest);
        require(ui.a.preview,"Preview start");
        ui.tick(3.5);app.frame(false);key(VK_ESCAPE);
        require(!ui.a.preview&&ui.a.panel==3,"Preview stop");
        ui.a.cut.length=0;ui.a.cut.quality=0;ui.a.cut.sound=true;
        press(Encode);
        require(app.film.active(),"Start MP4 export on worker");
        auto output=app.film.path;
        key('3');require(ui.a.mode==Mode::Echo,"Interact while exporting");
        spin([&](){return app.film.active();});
        if(!app.film.error.empty())printf("Writer: %s\n",app.film.error.c_str());
        require(app.film.completed&&fs::file_size(output)>40000,"MP4 file finalized");
        printf("MOVIE %s\n",utf8(output.wstring()).c_str());
        auto graph=fs::path("qa")/"lab-echo.csv";
        writeCSV(ui,graph);require(fs::file_size(graph)>4000,"CSV path data");
        key('E');require(ui.notice.find(L"已保存")!=std::wstring::npos,"Native CSV shortcut");
        key('2');
        auto s=zone(Accuracy);
        drag({s.x+3,s.cy()},{s.r(),s.cy()});
        require(ui.a.ray.exponent==10&&ui.a.ray.current.escape&&ui.a.ray.twin.captured,"Critical slider to one part in 10^10");
        press(RunPair);
        drag({250,264},{381,327});
        auto pt=ui.visible.project(ui.a.ray.current.screen,ui.left);
        require(norm(pt-V2{381,327})<1.5,"Single-ray probe stays under dragged cursor");
        drag({910,377},{1080,465},true);
        require(norm(ui.a.orbit.pan)>80,"Diagram pan");
        key('1');
        auto pic=fs::path("qa")/L"本地 测试.png";
        screenshot(app.renderer,ui,pic,1504,3);
        require(fs::file_size(pic)>50000,"WIC still export to Unicode name");
        drop(pic);
        require(ui.a.mode==Mode::Lens&&ui.a.customPhoto&&ui.a.lensStyle==3,"Drop local PNG using WM_DROPFILES");
        auto divider=zone(Split);
        drag({divider.cx(),divider.cy()},{ui.width*.23,divider.cy()});
        require(std::abs(ui.a.split-.23f)<.003,"Lens slider at nonintegral scale");
        drop(output);
        spin([&](){return app.loader.active();});
        if(!app.loader.error.empty())printf("Reader: %s\n",app.loader.error.c_str());
        require(ui.a.mode==Mode::Time&&ui.a.projector.video&&ui.a.projector.videoFrames>=94,"Import exported MP4 via shell drop");
        auto preview=ui.screens[0];
        drag({preview.cx(),preview.cy()},{preview.x+preview.w*.23,preview.y+preview.h*.6});
        auto& t=ui.a.projector;
        require(norm(t.probe-V2{.23,.60})<.008,"Time probe on imported film");
        auto p=ui.visible.project(t.images[0].ray.screen,ui.left);
        auto prior=t.probe;
        drag(p,p);
        require(norm(t.probe-prior)<.012,"GPU view position inverse selection");
        key(VK_SPACE);
        auto old=t.phase;ui.tick(.5);
        require(std::abs(old-t.phase)<1.e-8,"Freeze time");
        press(DemoClock);require(!t.video,"Switch back to reference clock");
        press(ResumeClip);require(t.video,"Restore cached clip");
        auto before=ui.screens[0];screenshot(app.renderer,ui,"qa/roundtrip.png",1600,3);
        require(std::abs(before.w-ui.screens[0].w)<.005,"Restore layout after high resolution capture");
        key('6');
        auto map=zone(RingTrack);
        drag({map.cx(),map.cy()},{map.r()+3.,map.cy()});
        require(ui.a.micro.level==100.&&ui.a.micro.A.time>1250,"Microscope reaches 10^-100 offset");
        press(RingSpin);press(RingSpin);press(RingSpin);
        require(ui.a.micro.camera().a==.96,"High spin remapping");
        key('7');press(GoHorizon);
        require(ui.a.paused&&ui.a.drop.radius()==2,"Jump to the horizon r=2");
        press(Uplink);auto& faller=ui.a.drop;
        require(std::abs(faller.frequency()-217.233)<.001,"Doppler shift of reference signal");
        press(Uplink);require(faller.frequency()==440,"Reference tone");
        press(Uplink);require(faller.frequency()==0,"Release reference tone");
        press(BothSkies);require(faller.view==2,"Two hemispheres");
        press(LookOut);ui.tick(1.5);require(std::abs(std::cos(faller.yaw)+1)<.00001,"Look back");
        key(VK_RIGHT);require(faller.radius()==1,"Skip to r=1");
        press(RealClock);key(VK_SPACE);double start=fall::untilZero(faller.radius());
        ui.tick(.35);require(std::abs((start-fall::untilZero(faller.radius()))*fall::seconds()-.35)<1.e-7,"Free-faller proper time");
        ui.tick(3.);require(faller.pos==1&&ui.a.paused,"Stop before singularity");
        key(VK_SPACE);require(!ui.a.paused&&faller.radius()>15,"Restart descent");
        key('L');spin([&](){return app.letterJob.active();});
        auto& letter=ui.a.letter;
        require(letter.active()&&!letter.tape->own&&letter.tape->total==45,"Play the original transmission");
        key(VK_SPACE);
        auto wave=zone(RadioTrack);
        drag({wave.x+16,wave.cy()},{wave.x+wave.w*.602,wave.cy()});
        require(std::abs(letter.tape->source(letter.tape->clock(letter.time))/24.-.602)<.004,"Seek by emitter waveform");
        drag({660,392},{1020,523});require(letter.free,"Turn mid-shot");
        key('B');require(!letter.free,"Rejoin original camera path");
        key(VK_RIGHT);require(ui.a.paused,"Step while paused");
        screenshot(app.renderer,ui,"qa/story.png",1600,2);
        letter.seek(1);app.frame(false);
        press(RadioCross);
        require(!ui.a.paused&&std::abs(letter.tape->clock(letter.time)+2-letter.tape->horizon)<.18,"Replay just before crossing");
        ui.tick(13.);app.frame(false);
        press(RadioGraph);
        require(!ui.a.paused&&std::abs(letter.tape->clock(letter.time)-letter.tape->heard*.5)<.18,"Seek by receiver time on end card");
        key(VK_ESCAPE);require(!letter.active()&&ui.a.mode==Mode::Fall,"Close the screening");
        // Generate a short mono file for a real reader and encoder round trip.
        fs::path testSound=L"qa/校准 音频.wav";
        {
            std::ofstream wav(testSound,std::ios::binary);
            unsigned hz=44100,ns=hz*3/2,bytes=ns*2;
            unsigned header[]={0x46464952,36u+bytes,0x45564157,0x20746D66,16,0x10001,hz,2*hz,0x100002,0x61746164,bytes};
            wav.write((const char*)header,sizeof header);
            for(unsigned i=0;i<ns;i++){
                double at=double(i)/hz;
                short y=short((std::sin(440*tau*at)+.53*std::sin(697*tau*at))*std::exp(-3*fract(at*3))*16000);
                wav.write((const char*)&y,2);
            }
        }
        drop(testSound);spin([&](){return app.letterJob.active();});
        require(letter.active()&&letter.tape->own&&std::abs(letter.tape->sent-1.5)<.0001,"Drop and decode a mono 44.1 kHz WAV");
        key(VK_SPACE);press(RadioSave);
        require(app.film.active(),"Export the received soundtrack and 1080p picture");
        printf("LETTER %s\n",utf8(app.film.path.wstring()).c_str());
        key(VK_ESCAPE);key('6');
        spin([&](){return app.film.active();});
        require(app.film.completed&&fs::exists(app.film.path),"Letter output survives leaving the mode");
        key('1');press(Studio);
        ui.a.cut.length=3;
        press(Encode);
        auto cancelled=app.film.path;
        press(StopEncode);
        spin([&](){return app.film.active();});
        require(!fs::exists(cancelled)&&!fs::exists(cancelled.wstring()+L".part"),"Cancel leaves no partial file");
        app.gpu.flush();
        require(SUCCEEDED(app.gpu.dev->GetDeviceRemovedReason()),"GPU still active");
        printf("NATIVE_OK\n");return 0;
    }catch(const std::exception& e){printf("EXCEPTION %s\n",e.what());return 2;}
}

