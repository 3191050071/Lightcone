#pragma once
#include "lab.hpp"
#include "icons.hpp"
#include <functional>
#include <string>
namespace lc {
enum Control : int {
    None=0,Nav=10,Observe=10,PathView=11,EchoView=12,LensView=13,TimeView=14,RingView=15,FallView=16,
    Audio=21,Capture,Full,Guide,Cruise,Params,Back,HideUI,Reset,Play,Rate,StepBack,StepNext,Photo,Export,
    Spin=40,Distance,Fov,Exp,Bloom,Depth,Elev,Roll,Clouds,ColorShift,Flow,PanelBack,Quality,Palette,
    ModeMatter=60,ModeStar,ModeG,ModeDelay,FlipTime,
    RunPair=70,Accuracy,Restart,Scrub,TimeStyle,Projection,SpinPlot,CenterPlot,Mass,SetSpin,
    Echo0=90,Echo1,Echo2,Echo3,NewFlash,HomeLamp,
    Sky=102,Grid,Wallpaper,Split,Enlarge,Shrink,Light,HomePhoto,
    HelpSurface=120,Sheet,Credit,NextHelp,Close,Feature,Areas,
    Picture=130,Diagram,OpenFolder,Trajectory,GuideNext,GuidePrev,
    Movie=145,DemoClock,MovieMass,MovieSource,MovieCursor,TimeZoom,Freeze,ResumeClip,
    RingMap=160,RingOrbit,RingTrack,RingSpin,RingNear,RingFar,RingStars,RingNet,RingTime,RingStart,RingEnd,
    Studio=180,KeyA,KeyB,PoseA,PoseB,CutTest,CutLength,CutMusic,CutPath,CutSize,Encode,StopEncode,RollStart,Again,
    FallTrack=220,LookIn,LookOut,BothSkies,Uplink,Gas,RealClock,GoHorizon,RetryFall,
    Radio=240,RadioFile,RadioTrack,RadioSave,RadioAuto,RadioReturn,RadioCross,RadioGraph
};
struct HitArea {
    int control=None;Rect rect{};
    std::wstring hint;
    float fraction(float x)const{return clamp((x-rect.x)/std::max(rect.w,1.f),0.f,1.f);}
};
struct Desk {
    Lab a;
    Canvas cv;
    RenderSet scene;
    OrbitPlot plot;
    Rect left{},right{};
    float width=0,height=0,dpi=1,hz=0;
    int pw=0,ph=0;
    V2 cursor{-200,-200},downPt{},lastPt{};
    int hover=None,down=None;
    bool mouseMoved=false,hasFocus=true,wide=false,audio=true,cinematic=false,script=false,hires=false;
    int locked=0,helpPage=0,quality=1;
    bool showStats=false,tooltips=true,dialogActive=false;
    double idle=1e5,lastHover=0,lastClick=0;
    HitArea pressed;
    std::vector<HitArea> zones;
    std::wstring notice;
    double noticeEnd=0;
    std::wstring photoName,adapter,movieName;
    float videoLoad=-1,exportProgress=-1;
    std::array<std::vector<uint32_t>,2> thumbs;
    bool stopping=false,hasOutput=false,saveNotice=false,radioLoading=false;
    bool beforeRadio=false;
    void playLetter(fall::Tape tape){
        if(!a.letter.active())beforeRadio=a.paused;
        cancel();a.letter.begin(std::move(tape));
        a.immersive=true;a.paused=false;a.panel=0;
        noticeEnd=0;idle=10;changes++;
    }
    void closeLetter(){
        cancel();a.letter.close();a.immersive=false;a.paused=beforeRadio;idle=0;changes++;
    }
    void clearThumbs(){for(auto& b:thumbs)b.clear();for(auto& p:cv.thumbnails)p.Reset();}
    void prepareThumbs(Renderer& re);
    void studioHUD();
    Rect screens[3]{},strip{};
    std::function<void(int)> platform;
    std::function<void(int,float)> sound;
    float lastTime=0,renderMs=0,alphaIntro=0;
    double labTransition=0;
    int samples=0;
    unsigned changes=0,prevChanges=~0u;
    Draw visible{},previous{};
    bool showUI()const{return (a.letter.active()&&a.paused)||!a.immersive||idle<2.4||a.panel>0||down!=None;}
    bool blocked()const{return a.panel==2;}
    void message(const std::wstring& message,double duration=2.6){
        notice=message;noticeEnd=a.elapsed+duration;saveNotice=false;
    }
    void saved(const std::wstring& name){
        message(L"已保存  "+name+L"     /     点击打开文件夹  ·  F2",5.);
        hasOutput=true;saveNotice=true;
    }
    void tick(double dt);
    void layout(int w,int h);
    void render(Renderer& re,const Target& target,int samplesOverride=0,bool overlay=true);
    void drawHUD();
    void upper();
    void controlDeck();
    void observeHUD();
    void pathHUD();
    void echoHUD();
    void timeHUD();
    void ringHUD();
    void fallHUD();
    void letterHUD();
    void pickRing(V2 p);
    void lensHUD();
    void showPanel();
    void showGuide();
    void beamPaths();
    void startLens(V2 pos);
    void act(int id);
    void set(int id,float f);
    void press(V2 p,bool alt=false);
    void pickSource(V2 p);
    void move(V2 p);
    void release(V2 p);
    void scroll(V2 p,double amount);
    void key(unsigned v,bool shift=false);
    void cancel(){
        if(down==Scrub||down==MovieCursor||down==FallTrack||down==RadioTrack)a.paused=locked==2;
        down=None;mouseMoved=false;locked=0;
    }
    void change(Mode mode,std::optional<V2> pos={}){
        cancel();a.go(mode,pos);labTransition=a.elapsed;changes++;idle=0;
    }
    void removeAuto(){
        if(a.tour){a.tour=false;a.immersive=false;}
        if(a.preview){a.preview=false;a.panel=3;}
    }
    void emit(int n=0,float pan=0){if(sound&&audio)sound(n,pan);}
    void expose(Rect r,int id,const std::wstring& note=L""){
        zones.push_back({id,r,note});
    }
    HitArea hit(V2 p)const{
        for(auto it=zones.rbegin();it!=zones.rend();++it)if(it->rect.contains(p))return *it;
        return {};
    }
    bool hot(int id)const{return (hover==id&&down==None)||down==id;}
    void iconButton(V2 p,int id,Icon shape,const std::wstring& hint=L"",bool on=false,float size=21,float w=40){
        Rect area{float(p.x)-w*.5f,float(p.y)-w*.5f,w,w};
        expose(area,id,hint);
        bool active=hot(id);
        if(on||active){cv.fill(area,on?amber(.14f):frost(.11f),w*.5f);}
        glyph(cv,shape,p,size,on?amber():frost(active?1.f:.83f));
    }
    void button(Rect rect,int id,const std::wstring& text,Icon shape=Icon::None,bool on=false,
        const std::wstring& help=L"",bool solid=false,float textSize=14) {
        expose(rect,id,help);
        bool active=hot(id);
        Color ink=solid?hex(0x171513):on?amber():frost(active?1.f:.89f);
        cv.fill(rect,solid?(active?hex(0xFFDFB0):amber()):on?hex(0x392F24,.92f):active?hex(0x2C3540,.97f):hex(0x111922,.85f),7);
        if(!solid)cv.edge(rect,on?amber(.64f):frost(active?.46f:.19f),1.f,7);
        float tw=cv.measure(text,textSize,Face::UI);
        if(shape!=Icon::None)
            glyph(cv,shape,{rect.cx()-tw*.5-4,rect.cy()},17.5f,ink,1.4f);
        cv.text(text,rect.cx()+(shape!=Icon::None?12:0),rect.cy(),textSize,ink,Face::UI,Align::Center);
    }
    void separator(float x,float y,float h=23){cv.line({x,y-h*.5},{x,y+h*.5},frost(.17f),1);}
    void smallCap(const std::wstring& s,float x,float y,Color col=muted()){
        cv.text(s,x,y,12,col,Face::Mono);
    }
    void thinRule(double x,double y,double w,float alpha=.16f){
        cv.line({x,y},{x+w,y},frost(alpha),.86f);
    }
    void ruler(float x,float y,float w,float f,int id,Color col,const std::wstring& help,int divisions=0,bool zero=false){
        expose({x,y-13,w,26},id,help);
        float p=x+w*clamp(f,0.f,1.f);
        float start=zero?x+w*.5f:x;
        cv.line({x,y},{x+w,y},frost(.25f),2.f);
        cv.line({start,y},{p,y},alpha(col,.76f),2.6f);
        if(divisions>1)for(int i=0;i<=divisions;i++){
            float tx=x+w*float(i)/divisions;
            float th=divisions<=11?4.f:(i%5?2.2f:5.f);
            cv.line({tx,y-th},{tx,y+th},frost(i%5?.35f:.77f),1);
        }
        if(hot(id))cv.dot({p,y},12,alpha(col,.14f));
        cv.dot({p,y},7.2,night());
        cv.dot({p,y},hot(id)?6.6:5.5,col);
        cv.dot({p,y},2,night(.81f));
    }
    void pairText(float x,float y,std::wstring_view name,std::wstring_view value,Color color=frost(),float size=19){
        cv.text(name,x,y-13,13,muted(.9f));
        cv.text(value,x,y+12,size,color,Face::Digits);
    }
    void markPoint(V2 p,Color col,int index=-1,double size=8.5){
        cv.ring(p,size+1.3,night(.86f),2.8f);
        cv.ring(p,size,col,1.62f);
        cv.dot(p,3.15,night(.75f));
        cv.dot(p,1.7,col);
        if(index>=0){
            V2 tag=p+V2{17,-18};
            cv.dot(tag,10.5,night(.93f));cv.ring(tag,10,col,.95f);
            cv.text(std::to_wstring(index+1),tag.x,tag.y+.2,12,col,Face::Title,Align::Center);
        }
    }
    void textBand(std::wstring_view label,float y,float x,float w,Color c){
        cv.fill({x-w*.5f,y-15,w,30},night(.78f),15);
        cv.text(label,x,y,13,c,Face::UI,Align::Center);
    }
    void hintBox();
    float deckY()const{return height-111;}
    float minorY()const{return height-32;}
    Draw screenDraw()const{return a.renderDraw(left.w/left.h);}
    int starMode()const{return a.aim.flags.x==4?2:a.aim.flags.x==1?1:0;}
    int echoHovered()const{return hover>=Echo0&&hover<=Echo3?hover-Echo0:a.echo.selected;}
    static bool slider(int id){
        return (id>=Spin&&id<=Flow)||id==Accuracy||id==Scrub||id==Split||id==MovieMass||id==MovieCursor||id==RingTrack||id==FallTrack||id==RadioTrack;
    }
};
} // namespace lc
