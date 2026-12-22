#pragma once
#include "desk.hpp"
namespace lc {
inline void Desk::upper(){
    float x=43,y=43;
    cv.gradient({0,0,width,122},hex(0x04090F,.91f),hex(0x04090F,0));
    emblem(cv,{x+15,y},16);
    cv.text(L"光 锥",x+49,y-7,21,frost(),Face::Medium);
    cv.text(L"L I G H T C O N E",x+50,y+15,9.5f,muted(.94f),Face::Title);
    Rect home{x-5,13,152,62};
    expose(home,HomePhoto,L"回到初始观测位置  ·  Shift + R");
    const wchar_t* tabs[]={L"观测",L"光路",L"回声",L"透镜",L"时镜",L"光环",L"坠落"};
    const wchar_t* tips[]={L"自由环绕或选一个机位  ·  1",L"检查一个像素的光路，或比较临界线两侧  ·  2",
        L"发出一次闪光，接收多个像  ·  3",L"分屏比较引力透镜，也可拖入自己的照片  ·  4",L"让一帧画面显示同一段影像的不同时刻  ·  5",L"展开光子环，探入阴影边缘极细的结构  ·  6",
        L"越过无自旋黑洞的视界，回望外界  ·  7"};
    Icon icons[]={Icon::Home,Icon::Trace,Icon::Echo,Icon::Warp,Icon::Clock,Icon::Orbit,Icon::Dive};
    float tabW=94;
    float x0=width*.5f-3.5f*tabW;
    Rect bg{x0-4,y-25,7*tabW+8,50};
    cv.fill(bg,hex(0x0A1016,.76f),25);
    cv.edge(bg,frost(.13f),.95f,25);
    for(int i=0;i<7;i++){
        const bool on=int(a.mode)==i;
        Rect q{x0+i*tabW+1,y-20,tabW-2,40};
        expose(q,Nav+i,tips[i]);
        if(on||hot(Nav+i)){
            cv.fill(q,on?hex(0xF6DEB9):frost(.092f),20);
        }
        Color col=on?hex(0x1E1812):frost(hot(Nav+i)?1:.79f);
        glyph(cv,icons[i],{q.cx()-24,y},19,col,1.48f);
        cv.text(tabs[i],q.cx()+12,y-.3,15.5f,col,on?Face::Medium:Face::UI,Align::Center);
    }
    x=width-48;
    iconButton({x,y},Full,wide?Icon::Exit:Icon::Full,L"切换全屏  ·  F11");
    iconButton({x-47,y},Guide,Icon::Help,L"操作、原理与资料  ·  ?");
    iconButton({x-94,y},Capture,Icon::Capture,L"保存高清画面  ·  S");
    iconButton({x-141,y},Audio,audio?Icon::Sound:Icon::Mute,audio?L"关闭声音  ·  M":L"开启声音  ·  M",false);
    if(a.mode==Mode::Observe){
        button({203,24,80,38},Studio,L"拍片",Icon::Film,a.panel==3,L"记下两个机位并导出成一段 MP4  ·  V");
        button({292,24,80,38},Radio,L"回信",Icon::Echo,false,L"放映《回信》  ·  听见越过视界的信号  ·  L");
        if(hasOutput)iconButton({x-323,y},OpenFolder,Icon::File,L"打开导出文件夹  ·  F2",false,17,33);
        separator(x-177,y,20);
        button({x-293,y-18,98,36},Cruise,a.tour?L"结束巡航":L"巡航",Icon::Tour,a.tour,
            L"自动运镜  ·  P     移开鼠标后隐去面板");
    }else iconButton({x-188,y},Back,Icon::Back,L"返回自由观测  ·  Esc");
}
inline void Desk::observeHUD(){
    const float y=height-78;
    const float x=47;
    cv.gradient({0,height-198,width,198},night(0),hex(0x03070D,.97f));
    cv.gradient({0,height-109,width,109},night(0),hex(0x03070D,.75f));
    cv.text(fmt(L"VIEW    %02d   /   %02d",a.preset+1,presetCount),x,y-24,12,amber(.95f),Face::Mono);
    cv.text(views[a.preset].name,x,y+9,26,frost(),Face::Medium);
    iconButton({x+151,y+5},StepBack,Icon::Left,L"上一个机位  ·  ←",false,17,36);
    iconButton({x+189,y+5},StepNext,Icon::Right,L"下一个机位  ·  →",false,17,36);
    cv.text(a.tour?L"自动运镜中，拖动画面接管镜头":L"拖动环绕   /   滚轮推进   /   点画面追光",x,y+44,13,muted(.93f));
    const float sx=width*.295f;
    const float sw=width*.213f;
    const float sv=a.aim.camera.w;
    cv.text(L"黑洞自旋",sx,y-20,14.5f,frost(.92f));
    cv.text(fmt(L"a*  %+.3f",sv),sx+sw,y-20,16,amber(),Face::Mono,Align::Right);
    ruler(sx,y+10,sw,(sv/.98f+1)*.5f,Spin,amber(),L"拖动改变自旋。盘内气体始终沿同一方向公转",40,true);
    cv.text(L"逆行",sx,y+38,12,muted());
    cv.text(L"0",sx+sw*.5f,y+38,13,muted(),Face::Mono,Align::Center);
    cv.text(L"顺行",sx+sw,y+38,12,muted(),Face::UI,Align::Right);
    float bx=width*.559f;
    const wchar_t* labels[]={L"吸积盘",L"星空",L"频移"};
    const wchar_t* tips[]={L"气体发光与引力透镜  ·  D",L"只看被引力折叠的星空  ·  D",L"红色表示红移，蓝色表示蓝移  ·  D"};
    int active=starMode();
    float w=76;
    cv.text(L"观测图层",bx,y-20,14.5f,frost(.92f));
    for(int i=0;i<3;i++){
        Rect b{bx+w*i,y+1,w-5,33};
        button(b,ModeMatter+i,labels[i],Icon::None,i==active,tips[i],false,13.5f);
    }
    float m=width-45;
    iconButton({m-237,y+5},Play,a.paused?Icon::Run:Icon::Pause,L"暂停或继续时间  ·  空格");
    textBand(fmt(L"%.2g ×",a.speed),y+5,m-174,66,hot(Rate)?amber():frost());
    expose({m-208,y-13,68,36},Rate,L"切换演示速度  ·  T");
    separator(m-123,y+5,22);
    button({m-100,y-14,100,38},Params,L"参数",Icon::Sliders,a.panel==1,L"距离、曝光、时间和画面质量  ·  Tab");
    if(active==2){
        float x1=width-268,y1=114;
        cv.fill({x1-15,y1-20,246,67},night(.82f),9);
        cv.text(L"红移",x1,y1,13,hex(0xFF916E));cv.text(L"蓝移",x1+215,y1,13,ice(),Face::UI,Align::Right);
        cv.text(L"g = 1",x1+108,y1,12,frost(),Face::Mono,Align::Center);
        cv.gradient({x1,y1+17,110,3},hex(0xee4931),amber(),true);
        cv.gradient({x1+110,y1+17,105,3},amber(),hex(0x44b4ff),true);
        if(!a.panel&&down==None&&!script&&cursor.y>91&&cursor.y<height-157&&left.contains(cursor)){
            auto line=gr::trace<13>(visible.cam(),visible.film(cursor,left),true,.074);
            const gr::Hit* sample=nullptr;
            for(auto& hit:line.hits)if(hit.g>0&&hit.r<=visible.disk.y){sample=&hit;break;}
            cv.fill({x1-15,y1+50,246,sample?76.f:42.f},night(.90f),8);
            if(sample){
                bool blue=sample->g>1;
                auto col=blue?ice():hex(0xff8962);
                cv.text(L"首次盘面交点",x1,y1+72,13,muted());
                cv.text(fmt(L"%.3f M",sample->r),x1+215,y1+72,15,frost(),Face::Digits,Align::Right);
                cv.text(L"频率比",x1,y1+101,13,muted());
                cv.text(fmt(L"g = %.5f",sample->g),x1+215,y1+101,16,col,Face::Mono,Align::Right);
                markPoint(cursor,col,-1,9);
            }else cv.text(L"光线未穿过稳定轨道区的盘面",x1,y1+71,13,muted());
        }
    }
    if(a.panel==0&&a.elapsed>.18&&a.elapsed<6.82&&!script&&!a.tour&&down!=Picture&&a.preset==0&&active==0){
        float save=cv.opacity;
        cv.opacity*=float(smooth(0.,.75,a.elapsed)*(1-smooth(5.,7.,a.elapsed)));
        button({width*.5f-119,91,238,36},Feature,L"一次闪光，能看见几次？",Icon::Echo,true,L"进入回声实验  ·  3");
        cv.opacity=save;
    }
}
inline void Desk::lensHUD(){
    float x=left.w*a.split;
    const float bottom=height-105;
    cv.gradient({0,height-196,width,196},night(0),hex(0x02070B,.97f));
    cv.line({x,80},{x,bottom-15},frost(.67f),1.25f);
    float y=left.cy();
    cv.dot({x,y},20,night(.88f));cv.ring({x,y},20,frost(.84f),1.1f);
    glyph(cv,Icon::Left,{x-6,y},15,frost());glyph(cv,Icon::Right,{x+6,y},15,frost());
    expose({x-18,80,36,bottom-95},Split,L"拖动分界线，比较同一方向的天空");
    if(x>135)textBand(L"直线成像",107,x-75,110,frost());
    if(width-x>150)textBand(L"引力透镜",107,x+75,110,amber());
    cv.text(a.lensStyle==3?L"你的光幕":L"透镜对照",44,bottom+25,24,frost(),Face::Medium);
    cv.text(a.lensStyle==3?L"拖动分界线   /   滚轮调整照片大小":L"拖动天空改变方向   /   也可以拖入一张照片",44,bottom+61,13.5f,muted());
    float bx=width*.315f;
    button({bx,bottom+23,103,38},Sky,L"银河",Icon::Home,a.lensStyle==1,L"观测同一片星区的两种投影");
    button({bx+111,bottom+23,117,38},Grid,L"经纬网",Icon::Grid,a.lensStyle==2,L"红线为赤道，网格间隔 15°");
    button({bx+236,bottom+23,137,38},Photo,L"载入照片",Icon::File,a.lensStyle==3,L"只在本机读取 PNG、JPEG 或 BMP  ·  O");
    if(a.customPhoto&&a.lensStyle!=3)button({bx+381,bottom+23,94,38},Wallpaper,L"上次照片");
    if(a.lensStyle==3){
        iconButton({bx+407,bottom+42},Shrink,Icon::Minus,L"缩小照片");iconButton({bx+452,bottom+42},Enlarge,Icon::Plus,L"放大照片");
        std::wstring tag=photoName.size()>34?photoName.substr(0,30)+L"…":photoName;
        cv.text(tag,bx,bottom+79,12,muted());
    }
    float rx=width-324;
    cv.text(L"黑洞自旋",rx,bottom+23,14,frost());
    cv.text(fmt(L"%+.3f",a.sky.camera.w),width-48,bottom+23,15,amber(),Face::Mono,Align::Right);
    ruler(rx,bottom+54,276,(a.sky.camera.w/.98f+1)*.5f,Spin,amber(),L"调整透镜自旋",40,true);
}


inline void Desk::beamPaths(){
    cv.clip(right);
    plot.axis(cv);
    if(a.mode==Mode::Path){
        auto& b=a.ray;
        if(b.pair) plot.trace(cv,b.twin,pathColor(1),b.position,false);
        plot.trace(cv,b.current,pathColor(0),b.position,false);
        const auto& beam=b.current;
        if(beam.escape){
            V2 end=plot.screen(beam.pts.back().p);
            cv.ring(end,4.4,amber());cv.dot(end,1.8,amber());
        }
        if(!b.pair)for(auto& contact:beam.hits) {
            if(contact.r<gr::isco(a.shot.camera.w)||contact.r>visible.disk.y)continue;
            bool hidden=false;V2 pt=plot.screen(contact.p,&hidden);
            if(!hidden){cv.ring(pt,4,ice());cv.dot(pt,2.2,night());}
        }
        plot.marker(cv,plot.eye(),L"观测者",frost());
    }else if(!a.echo.beams.empty()){
        auto& b=a.echo;
        int selected=echoHovered();
        for(int i=int(b.beams.size())-1;i>=0;i--)
            plot.trace(cv,b.beams[i].ray,pathColor(i),b.position,true,selected>=0&&i!=selected?.125f:1.f);
        auto origin=b.beams[0].ray.pts.back().p;
        plot.marker(cv,plot.screen(origin),L"光源",amber(),true);
        plot.marker(cv,plot.eye(),L"观测者",frost());
        if(b.position<19)twinkle(cv,plot.screen(origin),frost(),4,float(1-b.position/19));
        for(size_t i=0;i<b.beams.size();i++){
            auto& hit=b.beams[i];
            double t=b.position-hit.ray.time+b.tail*7;
            if(t>=0&&t<4)twinkle(cv,plot.eye(),pathColor(int(i)),4,float(1-t/4));
        }
    }
    cv.pop();
}
inline void Desk::controlDeck(){
    bool trace=a.mode==Mode::Path;
    float sy=height-80;
    cv.gradient({0,height-229,width,143},night(0),hex(0x060D15,.90f));
    cv.fill({0,sy-6,width,86},hex(0x050B12,.98f));
    cv.line({left.r(),86},{left.r(),sy-6},frost(.14f),1);
    float x=right.x+36;
    cv.text(trace?L"光线走过的路":L"一次闪光，四条光路",x,113,20,frost(),Face::Medium);
    cv.text(trace?L"从观测者沿来光方向逆推":L"从同一个事件出发，在不同时间抵达",x,143,13.5f,muted(.84f));
    button({width-310,102,120,35},Projection,a.orbit.compressed?L"径向压缩":L"等比坐标",
           Icon::Orbit,false,L"切换径向显示比例。图中距离为坐标示意，计时不受影响",false,13.f);
    iconButton({width-155,119},SpinPlot,a.orbit.rotate?Icon::Pause:Icon::Run,L"旋转三维图",a.orbit.rotate,17,35);
    iconButton({width-108,119},CenterPlot,Icon::Reset,L"重置三维视角",false,18,35);
    iconButton({width-61,119},Export,Icon::Download,L"导出当前三维轨迹与时间数据  ·  E",false,18,35);
    if(trace)plot.insetCompass(cv,{right.x+49,sy-63});
    cv.text(L"拖动旋转  ·  滚轮缩放  ·  右键平移",width-41,sy-42,13,muted(.82f),Face::UI,Align::Right);
    thinRule(0,sy-6,width,.17f);
    iconButton({48,sy+36},Play,a.paused?Icon::Run:Icon::Pause,L"暂停或继续  ·  空格",true,17,40);
    iconButton({99,sy+36},Restart,Icon::PlayAgain,trace?L"从头追踪":L"重新发射",false,20);
    double t=trace?a.ray.position:a.echo.position;
    double total=trace?a.ray.end():a.echo.last();
    double f=sat(t/std::max(.001,total));
    float l=144,r=width-357;
    ruler(l,sy+36,r-l,float(f),Scrub,trace?amber():ice(),L"拖动时间轴，沿同一时刻查看各条光路");
    if(!trace)for(int i=0;i<int(a.echo.beams.size());i++){
        auto& p=a.echo.beams[i].ray;
        double px=l+(r-l)*p.time/total;
        cv.line({px,sy+27},{px,sy+45},pathColor(i),1.6f);
    }
    cv.text(fmt(L"%6.1f  /  %.1f M",t,total),width-334,sy+36,14.5f,frost(),Face::Mono);
    if(trace)button({width-125,sy+19,80,34},Rate,fmt(L"%.2g ×",a.speed),Icon::None,false,L"切换演示速度");
    else button({width-132,sy+19,91,34},TimeStyle,a.echo.linear?L"匀速演示":L"变速演示",Icon::None,false,L"切换播放节奏。各光路始终共用同一坐标时钟",false,13.f);
}
inline void Desk::pathHUD(){
    auto& trace=a.ray;auto& p=trace.current;
    const float w=left.w;
    cv.gradient({0,73,w,109},night(.38f),night(0));
    cv.text(trace.pair?L"临界对射":L"单像素追光",39,113,21,frost(),Face::Medium);
    cv.text(trace.pair?L"在阴影边缘两侧各取一束光":L"在左图点选另一个位置",40,145,13.5f,muted());
    button({w-184,100,148,37},RunPair,trace.pair?L"切到单光线":L"试试临界对射",
           Icon::Trace,trace.pair,L"沿当前方位逼近阴影边界  ·  B");
    if(trace.pair){
        V2 p0=visible.project(p.screen,left),p1=visible.project(trace.twin.screen,left);
        markPoint(p0,amber());
        if(norm(p1-p0)>16)markPoint(p1,ice());
        else cv.dot(p0+V2{0,7},2.5,ice());
        float y=height-175;
        auto stat=[&](int id,const gr::Trace& ray,float xx){
            Color color=pathColor(id);
            cv.dot({xx+4,y-4},3.7,color);
            cv.text(ray.escape?L"逃向远方":ray.captured?L"落向视界":L"尚未收敛",xx+17,y-4,14,color);
            cv.text(fmt(L"%.3f 圈",ray.turns()),xx,y+27,22,frost(),Face::Medium);
        };
        stat(0,p,40);stat(1,trace.twin,178);
        float sx=330,span=w-sx-40;
        cv.text(L"两侧相对偏移",sx,y-4,13,muted());
        cv.text(fmt(L"± 10^−%d",trace.exponent),sx+span,y-4,14,amber(),Face::Mono,Align::Right);
        ruler(sx,y+28,span,float(trace.exponent-1)/9.f,Accuracy,amber(),L"每向右一格，两侧偏移缩小十倍。位置可能重叠在同一个像素里",9);
        cv.text(L"圈数按单位方向向量走过的累计角度折算",right.x+98,height-148,12.5f,muted(.85f));
    }else{
        V2 q=visible.project(p.screen,left);
        markPoint(q,amber(),-1,11);
        for(int i=0;i<4;i++){
            V2 d=circle(i*pi*.5);
            cv.line(q+d*15,q+d*21,frost(.9f),1.f);
        }
        float y=height-153;
        pairText(39,y,L"去向",p.escape?L"远方天球":p.captured?L"黑洞视界":L"步数上限",p.escape?ice():amber(),18);
        pairText(w*.281f,y,L"累计转角",fmt(L"%.3f 圈",p.turns()));
        pairText(w*.525f,y,L"最小半径",fmt(L"%.3f M",p.minR));
        pairText(w*.792f,y,L"穿越赤道",fmt(L"%d 次",int(p.hits.size())));
        cv.text(fmt(L"λ  %+.5f     Q  %.5f",p.lambda,p.q),right.x+101,height-149,13,ice(.85f),Face::Mono);
        cv.text(L"空心圆标记光路与发光盘的交点",right.x+101,height-126,12.5f,muted(.80f));
    }
}


inline void Desk::echoHUD(){
    auto& e=a.echo;
    float w=left.w;
    int selected=echoHovered();
    cv.text(L"光回声",40,111,22,frost(),Face::Medium);
    cv.text(L"拖动左图移动光源，点击编号单独查看",40,143,13.5f,muted());
    button({w-182,98,146,38},NewFlash,L"再闪一次",Icon::Echo,false,L"让光源发出一个新脉冲",true);
    float y=height-183;
    const float entryWidth=(w-76)/4;
    std::vector<V2> labels;
    for(size_t i=0;i<e.beams.size();i++){
        auto& b=e.beams[i];
        auto& p=b.ray;
        V2 pos=visible.project(p.screen,left);
        Color color=pathColor(int(i));
        double elapsed=e.position-p.time+e.tail*7.3;
        float power=float(elapsed<0?0:std::exp(-elapsed*.78));
        bool focus=selected==int(i);
        bool got=elapsed>=0;
        float brightness=selected<0||focus?1.f:.27f;
        float old=cv.opacity;cv.opacity*=brightness;
        if(power>.001f)twinkle(cv,pos,color,6.4,power);
        V2 dir=unit(pos-V2{left.cx(),left.cy()});
        if(norm(dir)<.01)dir={0,-1};
        V2 tag=pos+dir*34.;
        for(int j=0;j<5;j++){
            bool close=false;
            for(auto prev:labels)if(norm(prev-tag)<30){close=true;break;}
            if(!close)break;
            tag=pos+dir*(33.+j*3)+V2{-dir.y,dir.x}*((j%2?-1:1)*((j/2)+1)*32.);
        }
        tag.x=clamp(tag.x,22.,double(w-22));tag.y=clamp(tag.y,173.,double(y-29));
        labels.push_back(tag);
        cv.line(pos,tag,alpha(color,.9f),1.f);
        markPoint(pos,color,-1,focus?9:6.2);
        cv.dot(tag,12.8,focus?color:night());
        cv.ring(tag,12.6,color,1.22f);
        cv.text(std::to_wstring(i+1),tag.x,tag.y+.5,14,focus?night():color,Face::Title,Align::Center);
        expose({float(tag.x)-16,float(tag.y)-16,32,32},Echo0+int(i),L"高亮这一条光路，再点一次显示全部");
        float x=39+entryWidth*i;
        Rect bnd{x,y+23,entryWidth-9,60};
        expose(bnd,Echo0+int(i),fmt(L"累计 %.3f 圈  ·  最近半径 %.3f M  ·  端点误差 %.1e rad",p.turns(),p.minR,b.error));
        cv.fill(bnd,alpha(color,focus?.155f:.032f+.125f*power),7);
        cv.line({x+2,y+22},{x+entryWidth-12,y+22},alpha(color,.54f),got?1.7f:1.f);
        cv.dot({x+12,y+40},3.35,got?color:alpha(color,.27f));
        cv.text(fmt(L"%02d   %s",int(i)+1,got?L"已抵达":L"途中"),x+23,y+40,12.5f,color);
        cv.text(e.formatDelay(int(i)),x+10,y+65,17.3f,frost(),Face::Digits);
        cv.opacity=old;
    }
    cv.text(L"相对第一个像的到达时间",39,y,14,muted(.95f));
    cv.text(L"观测者时钟",w-47,y,12.5f,muted(.76f),Face::UI,Align::Right);
    float bx=right.x+30;
    button({bx,y+15,165,36},Mass,std::wstring(L"质量  ")+massTitles[e.mass]+L" M☉",Icon::None,false,L"切换黑洞质量。角度保持不变，时间间隔随质量成比例变化");
    button({bx+174,y+15,128,36},SetSpin,fmt(L"自旋  %+.2f",echoSpins[e.spin]),Icon::None,false,L"更换自旋，并重新求解所有光路");
    if(selected>=0)button({bx+312,y+15,104,36},HomeLamp,L"全部光路",Icon::None,true);
    cv.text(L"同一坐标时刻  ·  亮点大小只作标记",bx+3,height-120,12.5f,muted(.83f));
}
inline void Desk::hintBox(){
    auto tip=hit(cursor);
    if(tooltips&&down==None&&!blocked()&&a.elapsed-lastHover>.55&&!tip.hint.empty()&&showUI()&&!script){
        float sx=cv.measure(tip.hint,13)+26;
        float xx=clamp(float(cursor.x)-sx*.5f,14.f,width-sx-14);
        float yy=float(cursor.y)>height*.65f?float(cursor.y)-51:float(cursor.y)+26;
        Rect box{xx,yy,sx,34};
        cv.fill(box,hex(0x0B141D,.97f),6);
        cv.edge(box,frost(.22f),.8f,6);
        cv.text(tip.hint,box.cx(),box.cy(),13,frost(),Face::UI,Align::Center);
    }
    if(a.elapsed<noticeEnd&&!notice.empty()){
        float w=cv.measure(notice,14.5f)+46,y=height*.725f;
        float old=cv.opacity;
        cv.opacity*=float(smooth(0,.38,noticeEnd-a.elapsed));
        if(saveNotice&&!blocked())expose({(width-w)*.5f,y-22,w,44},OpenFolder);
        cv.fill({(width-w)*.5f,y-22,w,44},hex(0x0A131C,.975f),9);
        cv.edge({(width-w)*.5f,y-22,w,44},amber(.58f),1,9);
        cv.text(notice,width*.5,y,14.5f,frost(),Face::UI,Align::Center);
        cv.opacity=old;
    }
}
inline void Desk::drawHUD(){
    zones.clear();
    if(a.preview){
        expose(left,CutTest);
        const float w=std::min(width,height*16/9),h=w*9/16;
        float x=(width-w)*.5f,y=(height-h)*.5f;
        cv.fill({0,0,x,height},hex(0));cv.fill({width-x,0,x,height},hex(0));
        cv.fill({0,0,width,y},hex(0));cv.fill({0,height-y,width,y},hex(0));
        cv.gradient({x,height-y-92,w,92},night(0),night(.82f));
        cv.text(L"预演     /     点击画面或按 Esc 返回",x+36,height-y-43,14,frost());
        cv.text(fmt(L"%04.1f   /   %d s",std::min(double(a.cut.duration()),a.previewTime),a.cut.duration()),
            width-x-36,height-y-43,14.5f,amber(),Face::Mono,Align::Right);
        cv.line({x,height-y-11},{width-x,height-y-11},frost(.18f),1.7f);
        cv.line({x,height-y-11},{x+w*sat(a.previewTime/a.cut.duration()),height-y-11},amber(),2.6f);
        return;
    }
    expose(left,Picture);
    if(a.letter.active()){letterHUD();return;}
    if(a.hasGraph()){
        expose(right,Diagram);
        beamPaths();
    }
    if(showUI()){
        upper();
        if(a.mode==Mode::Observe)observeHUD();
        else if(a.mode==Mode::Lens)lensHUD();
        else if(a.mode==Mode::Time)timeHUD();
        else if(a.mode==Mode::Ring)ringHUD();
        else if(a.mode==Mode::Fall)fallHUD();
        else{
            controlDeck();
            if(a.mode==Mode::Echo)echoHUD();
            else pathHUD();
        }
        if(showStats){
            float dy=height*.5f-28;
            cv.fill({18.f,dy,308,62},night(.9f),6);
            cv.text(adapter,30,dy+17,13.5f,ice(),Face::Mono);
            cv.text(fmt(L"%.1f fps  ·  %d × %d  ·  %.2f ms",hz,int(scene.a.width),int(scene.a.height),renderMs),30,dy+42,12.5f,frost(),Face::Mono);
        }
        if(a.panel==1)showPanel();
        if(a.panel==3)studioHUD();
        if(exportProgress>=0&&a.panel!=3&&!blocked()){
            float u=width-305;
            Rect b{u,88,269,60};
            cv.fill(b,night(.95f),9);cv.edge(b,frost(.2f),1,9);
            cv.text(stopping?L"正在取消":fmt(L"渲染短片    %.0f %%",exportProgress*100),u+17,109,14,amber());
            cv.line({u+17,130},{u+207,130},frost(.18f),2);
            cv.line({u+17,130},{u+17+190*exportProgress,130},amber(),2);
            expose(b,Sheet);
            iconButton({u+241,119},StopEncode,Icon::Close,L"取消正在渲染的短片",false,15,31);
        }
        if(blocked())showGuide();
    }
    if(!showUI()&&!a.hasGraph()&&a.mode!=Mode::Lens)zones.clear();
    hintBox();
    if(radioLoading){
        textBand(L"正在换算母船与下落者的时间…",height*.72f,width*.5f,315.f,ice());
    }
    if(videoLoad>=0){
        float x=width*.5f-163,y=height*.75f;
        cv.fill({x,y,326,74},night(.95f),9);
        cv.edge({x,y,326,74},frost(.2f),1,9);
        cv.text(L"正在本地解码影片",x+18,y+24,14,frost());
        cv.text(fmt(L"%.0f %%",videoLoad*100),x+307,y+24,14,ice(),Face::Mono,Align::Right);
        cv.line({x+18,y+51},{x+308,y+51},frost(.25f),2.5f);
        cv.line({x+18,y+51},{x+18+290*videoLoad,y+51},ice(),2.5f);
    }
}
} // namespace lc


namespace lc {
inline void Desk::timeHUD(){
    auto& t=a.projector;
    float x=right.x;
    cv.line({x,88},{x,height},frost(.18f),1);
    expose({x,83,right.w,height-83},Sheet);
    cv.text(L"时间光幕",x+32,114,22,frost(),Face::Medium);
    cv.text(L"在原片上选一点，滚轮可调光幕大小。",x+32,148,14,muted());
    button({width-144,98,112,36},Movie,L"载入影片",Icon::File,false,L"打开本地 MP4，取开头最多 8 秒  ·  O");
    auto m=t.probe;
    for(int i=0;i<3;i++){
        auto b=screens[i];
        expose(b,MovieSource,L"点或拖动同一块光幕上的采样位置");
        cv.edge(b,alpha(i?pathColor(i-1):frost(),i?.66f:.24f),1.f,1.f);
        V2 p={b.x+m.x*b.w,b.y+m.y*b.h};
        cv.clip(b);
        markPoint(p,i?pathColor(i-1):frost(),-1,i?5.f:9.f);
        cv.pop();
    }
    cv.text(t.video?L"影片循环相位":L"校准钟循环相位",x+32,411,13.5f,muted());
    cv.text(fmt(L"%05.2f / %.2f s",t.label(t.phase),t.period()),width-32,411,13.5f,frost(),Face::Mono,Align::Right);
    cv.clip(left);
    for(int i=0;i<std::min(2,int(t.images.size()));i++){
        auto& b=t.images[i].ray;
        V2 p=visible.project(b.screen,left);
        Color col=pathColor(i);
        V2 n=unit(p-V2{left.cx(),left.cy()});
        V2 end=p+n*33.;
        double xx=clamp(end.x+(n.x<0?-60:60),73.,double(x-73));
        double yy=clamp(end.y,116.,double(height-157));
        auto txt=fmt(L"%c   %05.2f s",i==0?L'A':L'B',t.label(t.frameTime(i)));
        cv.line(p,{xx,yy},night(.94f),3.2f);
        cv.line(p,{xx,yy},col,1.32f);
        markPoint(p,col,-1,10);
        cv.fill({float(xx)-56,float(yy)-16,112,32},night(.94f),6);
        cv.edge({float(xx)-56,float(yy)-16,112,32},alpha(col,.9f),1,6);
        cv.text(txt,xx,yy,14,col,Face::Mono,Align::Center);
    }
    cv.pop();
    for(int i=0;i<2;i++){
        cv.text(fmt(L"%c   %05.2f s",i==0?L'A':L'B',t.label(t.frameTime(i))),x+32+203*i,568,15,pathColor(i),Face::Mono);
    }
    thinRule(x+32,600,right.w-64);
    cv.text(L"黑洞质量",x+32,629,14,frost());
    cv.text(!t.mass?L"关闭时间差":fmt(L"%.2f 万 M☉",t.mass/1.e4),width-32,629,15,amber(),Face::UI,Align::Right);
    ruler(x+33,660,right.w-66,float(t.mass/140000.),MovieMass,amber(),L"保持空间形状不变，只改变光程对应的时间。调到 0 可关闭时间差");
    button({x+32,698,117,37},DemoClock,L"校准时钟",Icon::Clock,!t.video,L"使用内置 10 秒循环测试图");
    if(t.videoFrames>0)button({x+159,698,114,37},ResumeClip,L"本地片段",Icon::File,t.video,L"切换到刚才载入的影片");
    if(height>785){
        auto title=t.video?movieName:L"可拖入 MP4    ·    本地解码前 8 秒，无声循环";
        if(videoLoad>=0)title=fmt(L"正在解码   %.0f %%",videoLoad*100);
        if(title.size()>30)title=title.substr(0,29)+L"…";
        cv.text(title,x+33,769,13,muted(.82f));
    }
    float y=height-99;
    cv.gradient({0,y-75,x,174},night(0),hex(0x03080D,.985f));
    cv.text(L"同一帧，两个时刻",37,112,21,frost(),Face::Medium);
    cv.text(L"每条光线按自己的飞行时间取样",38,144,13.5f,muted());
    cv.text(L"取样相差",41,y-9,14,muted());
    cv.text(fmt(L"%.3f s",t.delta()),40,y+25,27,ice(),Face::Digits);
    cv.text(L"按原片时间计算",41,y+55,12,muted(.8f));
    iconButton({220,y+20},Play,a.paused?Icon::Run:Icon::Pause,L"冻结此刻，观察不同位置的时间差  ·  空格",true,17,40);
    cv.text(L"A 取样时刻",267,y-4,13,muted());
    ruler(268,y+22,x-426,float(t.relative()),MovieCursor,amber(),L"拖动改变 A 的取样时刻，B 使用同一时刻下的迟到光线");
    cv.text(fmt(L"%.2g ×",a.speed),x-90,y+20,17,hot(Rate)?amber():frost(),Face::Mono,Align::Center);
    expose({x-133,y,86,40},Rate,L"演示速度  ·  T");
}
} // namespace lc

namespace lc {
inline void Desk::ringHUD(){
    auto& m=a.micro;
    float x=right.x;
    auto cy=281.f;
    V2 center={left.cx(),cy};
    cv.clip(left);
    cv.gradient({0,78,x,99},hex(0x050910,.89f),hex(0x050910,0));
    cv.gradient({0,358,x,110},hex(0x050910,0),hex(0x050910,.99f));
    cv.fill({0,467,x,height-467},hex(0x050910));
    cv.text(L"光子环显微镜",36,111,22,frost(),Face::Medium);
    std::vector<V2> rim;
    for(auto pt:m.outline)rim.push_back(visible.project(pt,left));
    V2 ray=circle(tau*m.az);
    V2 pos=visible.project(ray*gr::boundary(m.camera(),ray),left);
    cv.path(rim,night(.94f),2.88f);
    cv.path(rim,amber(.82f),1.21f);
    for(int i=0;i<360;i+=5){
        auto dir=unit(rim[i]-center);
        float d=i%45==0?9.f:3.f;
        cv.line(rim[i]-dir*5,rim[i]-dir*(5.+d),amber(i%45==0?.91f:.43f),i%45==0?1.45f:.91f);
    }
    cv.line(center,pos,amber(.88f),1.25f);
    cv.dot(center,3,amber());
    markPoint(pos,amber(),-1,8);
    V2 caption=center+V2{0,39};
    cv.fill({float(caption.x)-51,float(caption.y)-14,102,28},night(.82f),5);
    cv.text(fmt(L"%.1f°",m.az*360),caption.x,caption.y,17,amber(),Face::Mono,Align::Center);
    cv.pop();
    expose({13,142,x-26,279},RingOrbit,L"沿圆周拖动，选择右侧展开图的方位");
    cv.line({x,86},{x,height},frost(.15f),1);
    float y=458;
    cv.text(L"黑洞自旋",36,y,14.5f,frost(.9f));
    button({x-203,y-18,166,36},RingSpin,fmt(L"a*  %+.2f",m.camera().a),Icon::Orbit,true,L"从静止开始，依次切换自旋，再看银河如何错开");
    thinRule(36,y+40,x-74);
    cv.text(L"A 离临界线的相对偏移",36,y+72,14,muted());
    cv.text(L"10",36,y+115,35,frost(),Face::Digits);
    cv.text(fmt(L"−%.3f",m.level),84,y+103,21,amber(),Face::Digits);
    cv.text(fmt(L"%.3f M",m.A.time),x-38,y+119,21,ice(),Face::Digits,Align::Right);
    cv.text(L"飞行时间",x-38,y+72,14,muted(),Face::UI,Align::Right);
    thinRule(36,y+157,x-74);
    auto row=[&](float at,std::wstring_view label,std::wstring value,Color c){
        cv.text(label,36,at,14.3f,muted());
        cv.text(value,x-38,at,17,c,Face::Mono,Align::Right);
    };
    cv.text(L"A 与 B 相隔一个极向周期",36,y+187,15,frost(),Face::Medium);
    row(y+222,L"偏移量之比",fmt(L"%.2f ×",m.factor),amber());
    row(y+255,L"光程差",fmt(L"%.3f M",m.extraTime),frost());
    row(y+288,L"天球方向夹角",fmt(L"%.4f°",m.angleShift),ice());
    expose({32,y+165,x-68,145},Sheet,L"同一方位上，两束光的南北振荡次数相差一次。静止黑洞会几乎看到同一片天空");

    auto b=strip;
    cv.text(L"沿着阴影的边缘，展开一整圈",b.x,110,21,frost(),Face::Medium);
    cv.text(L"横轴是方位角。每往下一格，与临界线的距离缩小到十分之一。",b.x,143,14,muted());
    float tx=b.r()-291;
    button({tx,101,90,35},RingStars,L"银河",Icon::None,m.layer==0,L"来自 80 M 光源球的银河背景");
    button({tx+99,101,92,35},RingNet,L"经纬网",Icon::None,m.layer==1,L"经纬线每隔 15° 一条，橙色表示赤道和零经线");
    button({tx+200,101,91,35},RingTime,L"等时线",Icon::None,m.layer==2,L"细线为 10 M 坐标时间间隔，粗线为 50 M");
    cv.edge(b,frost(.33f),1.f);
    expose(b,RingMap);
    for(int i=0;i<=8;i++){
        float xx=b.x+b.w*i/8.f;
        cv.text(fmt(L"%d°",i*45),xx,b.y-24,12.6f,muted(),Face::Mono,Align::Center);
        cv.line({xx,b.y-8},{xx,b.y},frost(.65f),1.f);
        if(i>0&&i<8)cv.line({xx,b.y},{xx,b.b()},frost(.088f),1.f);
    }
    auto yy=[&](double p){return b.y+float((p-m.top)*b.h/m.span);};
    for(int p=int(std::ceil(m.top-1.e-9));p<=m.top+m.span+1.e-9;p++){
        float ly=yy(p);
        cv.text(std::to_wstring(p),b.x-15,ly,13,muted(),Face::Mono,Align::Right);
        cv.line({b.x-9,ly},{b.x,ly},frost(.6f),1.f);
        cv.line({b.x,ly},{b.r(),ly},frost(.1f),1.f);
    }
    float xx=b.x+b.w*float(m.az);
    for(float n=b.y;n<b.b();n+=10){
        cv.line({xx,n},{xx,std::min(n+6,b.b())},night(.7f),2.1f);
        cv.line({xx,n},{xx,std::min(n+6,b.b())},frost(.59f),1.f);
    }
    auto probe=[&](double p,Color col,const wchar_t* label){
        float fy=yy(p);
        bool clipped=fy<b.y-.1f||fy>b.b()+.1f;
        fy=clamp(fy,b.y,b.b());
        V2 z={xx,fy};
        float side=xx>b.r()-83?-1.f:1.f;
        V2 tag={xx+34*side,clamp(fy,b.y+18,b.b()-18)};
        cv.line(z,tag,night(.8f),3.8f);
        cv.line(z,tag,col,1.5f);
        if(clipped){
            double dir=p>m.level?1.:-1.;
            cv.line(z+V2{-6,-6*dir},z,col,2);
            cv.line(z+V2{6,-6*dir},z,col,2);
        }
        else markPoint(z,col,-1,8.7f);
        cv.dot(tag,12.5,night(.96f));
        cv.ring(tag,11.8,col,1.35f);
        cv.text(label,tag.x,tag.y+.1,14,col,Face::Title,Align::Center);
    };
    probe(m.B.decades,ice(),L"B");
    probe(m.A.decades,amber(),L"A");
    float by=b.b()+53;
    iconButton({b.x+19,by},Play,a.paused?Icon::Run:Icon::Pause,L"连续靠近阴影边缘  ·  空格",true,17,39);
    cv.text(L"放大指数",b.x+64,by,14.5f,frost());
    ruler(b.x+153,by,b.w-328,float((m.level-ring::first)/(ring::last-ring::first)),RingTrack,amber(),L"改变选点的深度。指数 100 表示相对偏移为 10 的负 100 次方");
    cv.text(fmt(L"%.2f",m.level),b.r()-111,by,16,amber(),Face::Mono,Align::Right);
    iconButton({b.r()-62,by},RingFar,Icon::Minus,L"扩大纵向范围",false,18,34);
    iconButton({b.r()-17,by},RingNear,Icon::Plus,L"缩小纵向范围",false,18,34);
    cv.text(L"拖动图中标记选点     /     滚轮调深度     /     ←  →  跳一个极向周期",b.x,by+43,13,muted());
    cv.text(L"坐标时间   ·   近临界展开",b.r(),by+43,13,muted(.8f),Face::UI,Align::Right);
}
} // namespace lc

namespace lc {
inline void Desk::studioHUD(){
    const float x=37,w=391,y=87;
    auto& c=a.cut;
    Rect panel{x,y,w,581};
    expose(panel,Sheet);
    cv.fill(panel,hex(0x070E16,.963f),15);
    cv.edge(panel,frost(.22f),.95f,15);
    cv.text(L"制作短片",x+24,y+35,20,frost(),Face::Medium);
    iconButton({x+w-32,y+35},PanelBack,Icon::Close,L"收起拍片面板  ·  V",false,16,32);
    cv.text(L"拖动画面取景，再按下方按钮记住机位",x+25,y+67,13.5f,muted());
    for(int i=0;i<2;i++){
        float leftX=x+25+i*177;
        Rect r{leftX,y+92,164,92.25f};
        cv.thumbnail(i,thumbs[i],r);
        cv.edge(r,hot(PoseA+i)?amber():frost(.27f),1.f);
        cv.fill({leftX+6,y+98,23,22},night(.87f),4);
        cv.text(i?L"B":L"A",leftX+17.5,y+109,13.5f,i?ice():amber(),Face::Title,Align::Center);
        expose(r,PoseA+i,i?L"跳到终点机位":L"跳到起点机位");
        button({leftX,y+199,164,33},KeyA+i,i?L"设为终点":L"设为起点",Icon::Target,false,i?L"记录现在的画面作为 B 机位":L"记录现在的画面作为 A 机位");
    }
    auto choice=[&](float top,int id,const wchar_t* key,std::wstring value,const wchar_t* help){
        cv.text(key,x+25,y+top,14.4f,muted());
        button({x+174,y+top-16,192,32},id,value,Icon::None,false,help);
    };
    thinRule(x+25,y+253,w-50);
    const wchar_t* modes[]={L"缓入缓出",L"往返运镜",L"匀速过渡"};
    choice(282,CutPath,L"运镜方式",modes[c.style],L"在两个机位间平滑过渡、往返或匀速插值");
    choice(326,CutLength,L"时长",fmt(L"%d 秒",c.duration()),L"循环切换 4、8、12 和 20 秒");
    choice(370,CutSize,L"分辨率",fmt(L"%d × %d",c.width(),c.height()),L"切换输出分辨率。高分辨率需要更长时间和更多显存");
    choice(414,CutMusic,L"合成配乐",c.sound?L"立体声":L"关闭",L"保存程序合成的立体声，不录制系统声音或麦克风");
    thinRule(x+25,y+446,w-50);
    if(exportProgress<0){
        button({x+25,y+469,130,41},CutTest,L"预演",Icon::Run,false,L"按 16∶9 查看运动轨迹");
        button({x+166,y+469,200,41},Encode,L"导出 MP4",Icon::Download,true,L"在程序目录的 captures 里保存 H.264 短片",true);
        cv.text(L"30 帧 / 秒    ·    仅渲染画面，界面不入镜",x+25,y+542,13.2f,muted());
    }else{
        cv.text(stopping?L"正在取消渲染":fmt(L"正在渲染    %.0f %%",exportProgress*100),x+25,y+480,15,amber());
        cv.line({x+25,y+507},{x+242,y+507},frost(.18f),2.4f);
        cv.line({x+25,y+507},{x+25+217*exportProgress,y+507},amber(),2.4f);
        button({x+263,y+471,103,37},StopEncode,L"取消",Icon::Close,false,L"放弃正在导出的影片");
        cv.text(L"可以继续观测，导出中的机位保持不变",x+25,y+542,13.2f,muted());
    }
}
} // namespace lc


namespace lc {
inline void Desk::fallHUD(){
    button({214,24,119,38},Radio,L"放映回信",Icon::Film,false,L"用一段原创旋律体验最后的下落  ·  L");
    iconButton({356,43},RadioFile,Icon::File,L"用自己的录音制作回信  ·  O",false,18,36);
    auto& f=a.drop;
    double r=f.radius(),receivedHz=440*fall::pitch(r),remain=fall::untilZero(r)*fall::seconds();
    bool dark=r<2.,crossing=r==2.;
    const Color coral=hex(0xFFA88A),state=dark?coral:crossing?amber():ice();
    const float x=46, y=height-54, mid=width*.5f;
    cv.gradient({0,58,width,169},hex(0x040a11,.68f),hex(0x040a11,0));
    cv.gradient({0,height-259,width,259},night(0),hex(0x03070D,.98f));
    cv.gradient({0,height-235,width,86},night(0),hex(0x03070D,.74f));
    cv.gradient({0,height-149,width,149},hex(0x03070D,.74f),hex(0x03070D,.94f));
    cv.text(L"自由落体",x,110,23.5f,frost(),Face::Medium);
    cv.dot({x+121,110},3.,state);
    cv.text(dark?L"视界之内":crossing?L"事件视界":r>3?L"视界之外":r==3?L"光子球":L"光子球以内",x+134,110,14,state,Face::Medium);
    cv.text(L"无自旋黑洞    /    100 万太阳质量",x,143,13.6f,frost(.8f));
    const wchar_t* modes[]={L"向前",L"回望",L"双半球"};
    const wchar_t* tips[]={L"看向中心  ·  B 转身",L"回头看母船方向  ·  B 转身",L"同时看相反的两面，拖动可转向"};
    for(int i=0;i<3;i++)button({mid-135+92*i,96,86,34},LookIn+i,modes[i],Icon::None,f.view==i,tips[i]);
    button({width-330,96,107,34},Gas,f.matter?L"吸积盘  开":L"吸积盘  关",Icon::None,f.matter,L"切换气体与纯星空  ·  D");
    button({width-213,96,169,34},Uplink,f.signal==0?L"听母船信号":f.signal==1?L"接收音  ·  切原音":L"原音  ·  440 Hz",f.signal?Icon::Sound:Icon::Echo,f.signal>0,
        L"循环切换接收音、母船原音和关闭。青点标出母船方向");
    if(f.signal){
        cv.text(!audio?L"按 M 解除静音":f.signal==1?fmt(L"正在接收    %.1f Hz",receivedHz):L"正在对比母船原音",width-46,154,13.5,ice(),Face::UI,Align::Right);
    }else cv.text(f.view==2?L"拖动环视    /    B 转身":L"拖动环视    /    滚轮变焦    /    B 转身",width-46,154,13.f,frost(.82f),Face::UI,Align::Right);
    float dy=y-85;
    auto field=[&](float xx,const wchar_t* label,std::wstring value,Color col){
        cv.text(label,xx,dy-15,13.5,frost(.84f));
        cv.text(value,xx,dy+14,21,col,Face::Digits);
    };
    field(x,L"当前半径",fmt(L"%.3f M",r),state);
    field(width*.178f,L"阴影角半径",fmt(L"%.2f°",deg(fall::shadow(r))),frost());
    field(width*.324f,L"至中心的剩余固有时",fmt(L"%.3f s",remain),amber());
    field(width*.513f,L"母船 440 Hz 的接收频率",fmt(L"%.2f Hz",receivedHz),ice());
    field(width*.702f,L"母船收回反射信号所需时间",r<=2.?L"无法返回":fmt(L"%.2f s",fall::seconds()*fall::delay(r)),r<=2.?coral:frost());
    button({width-181,dy-12,137,37},GoHorizon,L"停在视界",Icon::Target,crossing,L"跳到 r = 2 M，暂停但可转头");
    float ax=x+110,bx=width-326,sw=bx-ax;
    iconButton({x+18,y},Play,a.paused?Icon::Run:Icon::Pause,a.paused?L"继续下落  ·  空格":L"暂停下落  ·  空格",true,17.5f,40);
    iconButton({x+67,y},RetryFall,Icon::Reset,L"从 16 M 重新开始",false,18,37);
    ruler(ax,y,sw,float(f.pos),FallTrack,state,L"沿对数半径前后拖动。← / → 跳到上一个或下一个标记");
    const double marks[]={16.,10.,6.,3.,2.,1.,.5,.12};
    const wchar_t* marksText[]={L"16 M",L"10",L"盘内缘  6",L"光子球  3",L"视界  2",L"1",L"0.5",L"0.12 M"};
    for(int i=0;i<8;i++){
        float xp=ax+sw*float(fall::depth(marks[i]));
        auto col=i==4?amber():i==3?ice():muted(.93f);
        if(std::abs(xp-ax-sw*f.pos)>8.)cv.line({xp,y-5},{xp,y+5},col,1.3f);
        cv.text(marksText[i],xp,y+24,12.5f,col,Face::UI,Align::Center);
    }
    textBand(fmt(L"%.2g ×",a.speed),y,width-255,66,hot(Rate)?amber():frost());
    expose({width-288,y-13,66,29},Rate,L"改变播放速度  ·  T");
    button({width-199,y-18,154,36},RealClock,f.linear?L"按固有时":L"按对数半径",Icon::Clock,f.linear,
        L"切换等比例固有时与逐渐放慢的演示。按固有时 1 × 对应手表时间");
    if(f.pos>=1.){
        textBand(L"在 0.12 M 停止计算    /    空格重放",height*.53f,mid,314,amber());
    }
}
} // namespace lc

namespace lc {
inline void Desk::letterHUD(){
    auto& t=a.letter;
    const auto& tape=*t.tape;
    if(t.finished()){
        Rect graph=fall::reportFrame(cv,tape,cursor);
        expose(graph,RadioGraph);
        float x=graph.x-52,y=graph.b()+75;
        cv.text(L"在曲线上选一点，从那里重新听",x,y,14,muted());
        if(tape.horizon>=2.)button({x+436,y-19,178,38},RadioCross,L"从视界前 2 秒开始",Icon::Echo,false,L"回听最后几秒钟");
        button({x+626,y-19,119,38},Play,L"重播",Icon::Run,true,L"从头播放  ·  空格",true);
    }else fall::titles(cv,tape,t.time,!t.free);
    bool visibleTools=showUI()||radioLoading;
    const float mid=width*.5f;
    if(visibleTools){
        const float x=mid-409,y=54;
        cv.fill({x,y-25,818,50},hex(0x07111B,.955f),24);
        cv.edge({x,y-25,818,50},frost(.22f),.88f,24);
        iconButton({x+28,y},Play,a.paused?Icon::Run:Icon::Pause,L"单击画面或按空格暂停、继续",true,16,34);
        cv.text(fmt(L"%04.1f / %.0f s",t.time,tape.total),x+57,y+.3,13.7f,frost(),Face::Mono);
        separator(x+172,y,20);
        button({x+185,y-16,103,32},RadioAuto,t.free?L"恢复运镜":L"自动运镜",Icon::None,!t.free,L"拖动或滚轮可以接管镜头，按 B 回到预设的运镜");
        button({x+296,y-16,106,32},RadioFile,L"换录音",Icon::File,false,L"载入本地音频，使用前 30 秒  ·  O");
        if(exportProgress<0)
            button({x+410,y-16,127,32},RadioSave,L"导出影片",Icon::Download,false,L"按自动运镜导出整段 1080p MP4，含收到的声音  ·  V");
        else button({x+410,y-16,127,32},StopEncode,stopping?L"正在取消":fmt(L"取消    %.0f %%",100*exportProgress),Icon::Close,true,L"停止正在导出的影片");
        iconButton({x+570,y},Audio,audio?Icon::Sound:Icon::Mute,L"静音或恢复声音  ·  M",false,18,33);
        iconButton({x+614,y},Full,wide?Icon::Exit:Icon::Full,L"全屏  ·  F",false,18,33);
        iconButton({x+658,y},Capture,Icon::Capture,L"保存剧照  ·  S",false,18,33);
        button({x+688,y-16,114,32},RadioReturn,L"退出放映",Icon::Back,false,L"回到自由落体实验  ·  Esc");
        if(!t.finished())expose({225,height-94,width-450,58},RadioTrack,L"拖动波形，按母船发出的时刻定位");
        std::wstring label=radioLoading?L"正在换算录音的光程…":tape.own?tape.title:L"回信    /    原创旋律";
        if(label.size()>36)label=label.substr(0,32)+L"…";
        std::wstring how=a.paused&&t.time>=tape.total-1.e-6?L"空格重播    /    拖入音频换上自己的声音":
                             L"拖动画面环视    /    拖动波形定位";
        textBand(label+L"      ·      "+how,y+51,mid,650,muted());
    }else zones.clear();
    hintBox();
}
} // namespace lc
