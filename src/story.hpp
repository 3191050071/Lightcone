#pragma once
#include "letter.hpp"
#include "canvas.hpp"
namespace lc::fall {
inline void titles(Canvas& c,const Transmission& tape,double position,bool directed=true){
    const float w=c.width,h=c.height,mid=w*.5f;
    const float top=45,base=h-65,gutter=61;
    const double age=tape.clock(position),sent=tape.source(age),r=tape.radiusAt(age);
    const double crossing=tape.intro+tape.horizon;
    double tail=tape.intro+tape.heard;
    const Color pale=hex(0xF3F4EF),blue=hex(0x8CDEFA),gold=hex(0xF7C380),ash=hex(0xA9BCC5);
    const Color ink=hex(0x02060A);
    auto fade=[](double s,double a,double b,double rise=.56){return float(smooth(a,a+rise,s)*smooth(b,b-rise,s));};
    float cover=float(1-smooth(.025,1.85,position)*smooth(tail+.75,tail-.14,position));
    c.fill({0,0,w,h},alpha(ink,cover));
    const float ux=float(smooth(.42,2.,position)*smooth(tape.total-.02,tape.total-1.17,position));
    c.opacity=ux;
    c.gradient({0,0,w,141},alpha(ink,.79f),alpha(ink,0));
    c.gradient({0,h-272,w,272},alpha(ink,0),alpha(ink,.97f));
    c.gradient({0,h-224,w,224},alpha(ink,0),alpha(ink,.83f));
    float tiny=13.7f;
    const bool passed=age>=tape.horizon;
    auto range=fmt(L"R    %06.3f M",r);
    c.text(range,gutter,top,16.5f,pale,Face::Mono);
    c.text(L"自由落体    /    100 万太阳质量",gutter,top+25,tiny,ash);
    auto accent=passed?hex(0xFFA384):blue;
    c.dot({w-gutter-92,top},3.2f,accent);
    c.text(passed?L"视界之内":L"视界之外",w-gutter,top,17.f,accent,Face::Medium,Align::Right);
    c.text(passed?L"回信无法抵达母船":fmt(L"母船等候回信     %.2f s",seconds()*delay(r)),
        w-gutter,top+26,14.f,ash,Face::UI,Align::Right);
    auto readout=[&](float x,const wchar_t* label,Color col,double value,bool right){
        auto align=right?Align::Right:Align::Left;
        c.text(label,x,base-20,14.5f,col,Face::UI,align);
        c.text(fmt(L"%06.3f s",value),x,base+12,26.5f,pale,Face::Digits,align);
    };
    readout(gutter,L"母船发出的时长",gold,sent,false);
    readout(w-gutter,L"我听到的时长",blue,age,true);
    float l=gutter+164,span=w-2*l;
    float head=float(sent/tape.sent),xhead=l+head*span;
    double split=tape.source(tape.horizon)/tape.sent;
    for(size_t i=0;i<tape.wave.size();++i){
        double p=(i+.5)/tape.wave.size();
        float hh=1.f+23.f*tape.wave[i];
        Color col=p<head?alpha(gold,.91f):alpha(ash,.41f);
        double x=l+span*p;
        c.line({x,base-hh},{x,base+hh},col,1.24f);
    }
    if(split>.03&&split<.978){
        double x=l+split*span;
        c.line({x,base-25},{x,base+25},hex(0xFFBA9C,.97f),1.2f);
        c.text(L"视界",x,base+37,12.5f,hex(0xFFB496),Face::UI,Align::Center);
    }
    c.line({xhead,base-24},{xhead,base+24},blue,1.65f);c.dot({xhead,base-24},3.3f,blue);
    c.opacity=1;
    auto line=[&](double begin,double end,std::wstring_view message){
        float k=fade(position,begin,end,.46);
        if(k<=0||message.empty())return;
        c.opacity=k;
        float y=base-93+5*(1-k);
        // Keep the text legible against the moving accretion disk.
        c.text(message,mid+1.1f,y+1.8f,24,alpha(ink,.82f),Face::Medium,Align::Center);
        c.text(message,mid,y,24,pale,Face::Medium,Align::Center);
        c.opacity=1;
    };
    if(!tape.own){
        c.opacity=fade(position,.22,4.75,1.04);
        c.text(L"回   信",mid,h*.48,56,pale,Face::Light,Align::Center);
        c.text(L"R E T U R N     S I G N A L",mid,h*.48+59,13.6f,gold,Face::Title,Align::Center);
        c.opacity=1;
        line(4.92,9.12,L"母船朝我发来一段二十四秒的旋律。");
        line(9.68,14.1,L"每收到一个音，我就原路发回一个。");
        line(14.86,19.75,L"母船没改节拍，我却听得越来越慢。");
        if(directed)line(24.75,29.83,L"回过头，蓝点是母船的方向。");
        line(30.1,34.74,L"我离视界越近，母船等回信就越久。");
        line(crossing-.05,40.12,L"从这一刻起，我的回信再也到不了母船。");
        line(40.23,tail+.87,L"我却听完了最后三个音。");
    }else{
        line(.19,std::min(tail-.2,4.72),fmt(L"原声  %.2f 秒       /       下落者听到  %.2f 秒",tape.sent,tape.heard));
        if(crossing>5.6)line(crossing,crossing+4,L"越过视界，母船的信号仍在抵达。");
    }
    if(!tape.own){
        c.opacity=float(smooth(tail-.05,tail+.48,position)*smooth(tape.total,tape.total-.45,position));
        c.text(L"Star maps     /     NASA Goddard Space Flight Center Scientific Visualization Studio",mid,h*.45,14,ash,Face::UI,Align::Center);
        c.opacity=1;
    }
}
inline void renderMoment(Renderer& re,Canvas& cv,RenderSet& scene,const Target& output,
                         const Transmission& t,double at,int samples,int fps){
    auto base=t.shot(at,float(output.width)/output.height);
    for(int i=0;i<samples;i++){
        double bias=((i+.5)/samples-.5)*.64/fps;
        // Use a stratified grid for the offline eight-sample master.
        auto d=t.shot(at+bias,base.lens.z);
        d.clock.y=.087f;
        d.view.z=Renderer::jitter(i+1,2);
        d.view.w=Renderer::jitter(i+1,3);
        if(samples==8){
            constexpr double sx[]={1,-3,5,-7,-5,3,-1,7},sy[]={-3,7,5,-1,-5,1,3,-7};
            d.view.z=float(sx[i]/16);d.view.w=float(sy[i]/16);
        }
        re.sample(scene,d,output.width,output.height,float(i)/(i+1));
    }
    re.finish(scene,base,output);
    cv.start(output,std::min(output.width/1440.f,output.height/810.f));
    titles(cv,t,at);cv.end();
}
} // namespace lc::fall

namespace lc::fall {
// Screen-only result. The graph is linked to receiver proper time, while
// the waveform during playback is linked to transmitter proper time.
inline Rect reportFrame(Canvas& cv,const Transmission& tape,V2 cursor={-1,-1}){
    const float w=cv.width,h=cv.height,x=w*.5f-412,y=h*.5f-254;
    const auto gold=hex(0xFBD29C),blue=hex(0x8CDCF7),white=hex(0xF2F4F4),soft=hex(0xADC0CB),coral=hex(0xFFA884);
    cv.fill({0,0,w,h},hex(0x02060C,.35f));
    cv.fill({x,y,824,485},hex(0x09131D,.955f),16);
    cv.edge({x,y,824,485},hex(0xC1CED1,.23f),1,16);
    cv.text(L"回 信     /     接收记录",x+39,y+38,19,white,Face::Medium);
    cv.text(L"R E T U R N    S I G N A L",x+784,y+39,12.5f,soft,Face::Title,Align::Right);
    cv.line({x+39,y+70},{x+785,y+70},alpha(soft,.24f),1);
    auto item=[&](float at,const wchar_t* tag,double s,Color col){
        cv.text(tag,x+at,y+103,14,col);
        cv.text(fmt(L"%.3f s",s),x+at,y+139,30,white,Face::Digits);
    };
    item(39,L"母船发出",tape.sent,gold);
    item(299,L"下落者听到",tape.heard,blue);
    item(559,L"在视界内听到",tape.heard-std::max(0.,tape.horizon),coral);
    cv.text(L"接收频率与原频率之比",x+39,y+201,14,white);
    Rect g{x+91,y+233,692,128};
    auto ordinate=[&](double p){return g.b()-g.h*(p-.15)/.55;};
    double cut=sat(tape.horizon/tape.heard);
    double mark=g.x+cut*g.w;
    cv.fill({float(mark),g.y,float(g.r()-mark),g.h},alpha(coral,.07f));
    for(double p:{.20,.4,.6}){
        double level=ordinate(p);
        cv.text(fmt(L"%.1f",p),g.x-16,level,13,soft,Face::Mono,Align::Right);
        cv.line({g.x,level},{g.r(),level},alpha(soft,.19f),.9f);
    }
    cv.line({g.x,g.b()},{g.r(),g.b()},alpha(soft,.27f),.95f);
    auto point=[&](double t){return V2{g.x+t*g.w,ordinate(pitch(tape.radiusAt(t*tape.heard)))};};
    V2 prev=point(0);
    for(int i=1;i<=420;i++){
        auto q=point(i/420.);
        cv.line(prev,q,i>420*cut?coral:blue,2.);
        prev=q;
    }
    cv.text(L"0 s",g.x,g.b()+19,13,soft,Face::Mono);
    cv.text(L"下落者时间",g.cx(),g.b()+19,13,soft,Face::UI,Align::Center);
    cv.text(fmt(L"%.3f s",tape.heard),g.r(),g.b()+19,13,soft,Face::Mono,Align::Right);
    if(cut>0){
        cv.line({mark,g.y},{mark,g.b()},alpha(coral,.69f),1.);
        cv.dot(point(cut),4,coral);
        cv.text(L"视界",mark+5,g.y+11,12.4f,coral);
    }
    if(g.contains(cursor)){
        auto z=sat((cursor.x-g.x)/g.w);
        auto p=point(z);
        cv.line({p.x,g.y},{p.x,g.b()},alpha(white,.68f),1);
        cv.dot(p,5.1f,white);
        cv.text(fmt(L"%.3f s       %.4f ×       440 Hz → %.1f Hz",z*tape.heard,
            pitch(tape.radiusAt(z*tape.heard)),440*pitch(tape.radiusAt(z*tape.heard))),g.r(),y+201,15,white,Face::Digits,Align::Right);
    }else{
        cv.text(fmt(L"%.4f ×     →     %.4f ×",pitch(tape.dist),pitch(endR)),g.r(),y+201,15,soft,Face::Digits,Align::Right);
    }
    return g;
}
} // namespace lc::fall
