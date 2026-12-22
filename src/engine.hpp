#pragma once
#include "hud.hpp"
namespace lc {
inline void Desk::tick(double dt){
    idle+=dt;
    auto was=a.echo.seen;
    a.tick(dt);
    if(a.mode==Mode::Echo&&audio&&sound){
        auto arrived=a.echo.seen&~was;
        for(int idx=0;idx<int(a.echo.beams.size());idx++)if(arrived&(1<<idx))
            emit(10+idx,float(clamp(a.echo.beams[idx].ray.screen.x*1.55,-1.,1.)));
        if(was&&a.echo.seen==0)emit(4);
    }
}
inline void Desk::prepareThumbs(Renderer& re){
    if(!a.cut.initialized)a.cut.begin(a.shot,a.time,a.speed);
    if(!thumbs[0].empty()&&!thumbs[1].empty())return;
    RenderSet seq;
    auto t=re.g.target(320,180);
    for(int i=0;i<2;i++)if(thumbs[i].empty()){
        auto z=a.cut.key[i];
        z.clock.x=float(a.cut.timeline+i*a.cut.duration()*a.cut.speed*a.timeRate);
        z.clock.y=.105f;
        re.still(seq,z,t,5);
        thumbs[i]=re.g.read<uint32_t>(t);
        cv.thumbnails[i].Reset();
    }
}
inline void Desk::layout(int w,int h){
    pw=w;ph=h;
    dpi=std::max(.1f,std::min(w/1440.f,h/810.f));
    width=w/dpi;height=h/dpi;
    int cut=w;
    if(a.hasGraph())cut=int(std::round(w*.466));
    if(a.mode==Mode::Ring)cut=int(std::round(396*dpi));
    if(a.mode==Mode::Time)cut=w-int(std::round(454*dpi));
    left={0,0,cut/dpi,h/dpi};
    right={left.r(),0,(w-cut)/dpi,h/dpi};
    visible=screenDraw();
    if(a.mode==Mode::Ring){
        strip={right.x+60,202,right.w-101,height-336};
        visible.lens.x=height/980.f;
        visible.shift.y=(281.f-height*.5f)/490.f;
    }
    if(a.mode==Mode::Time){
        auto inset=[&](int i,float x,float y,float ww,float hh){
            float ar=float(a.projector.aspect());
            float tw=std::min(ww,ar*hh),th=tw/ar;
            screens[i]={x+(ww-tw)*.5f,y+(hh-th)*.5f,tw,th};
        };
        inset(0,right.x+32,178,390,213);
        inset(1,right.x+32,439,187,104);
        inset(2,right.x+235,439,187,104);
    }
    if(a.hasGraph()){
        const auto& orbit=a.orbit;
        plot.setup(visible.cam(),right,orbit.az,orbit.el,orbit.zoom,-12,orbit.compressed);
        plot.center+=orbit.pan;
    }
}
inline void Desk::render(Renderer& re,const Target& target,int samplesOverride,bool overlay){
    layout(int(target.width),int(target.height));
    if(a.mode==Mode::Time||a.mode==Mode::Ring){
        float color[4]={.021f,.035f,.055f,1.f};
        re.g.ctx->ClearRenderTargetView(target.rtv.Get(),color);
    }
    auto d=visible;
    Rect physical{left.x*dpi,0,std::round(left.w*dpi),float(ph)};
    d.lens.z=physical.w/physical.h;
    bool full=samplesOverride>0;
    if(full){
        d.clock.y=.087f;
        re.still(scene,d,target,samplesOverride,physical);samples=0;
    }else{
        float scale=1.f;
        bool discrete=re.g.discrete;
        float limit=quality==0?930000.f:quality==1?(discrete?2520000.f:1060000.f):5360000.f;
        scale=std::min(1.f,std::sqrt(limit/(physical.w*physical.h)));
        int x=std::max(2,int(std::lround(physical.w*scale))),y=std::max(2,int(std::lround(physical.h*scale)));
        d.clock.y=quality==0?.205f:quality==1?.14f:.098f;
        bool reset=std::memcmp(&previous.camera,&d.camera,sizeof(F4)*2)!=0||
            std::memcmp(&previous.shift,&d.shift,sizeof(F4))!=0||std::memcmp(&previous.back,&d.back,sizeof(F4))!=0||
            d.flags.x!=previous.flags.x||prevChanges!=changes;
        bool staticScene=a.paused||a.mode==Mode::Lens||(d.clock.z<.001f&&a.mode!=Mode::Time&&a.mode!=Mode::Fall);
        bool animatedClip=(a.mode==Mode::Time||a.letter.active())&&!staticScene;
        if(animatedClip)samples=0;
        if(reset){samples=0;scene.streak=0;}
        if(!staticScene||samples<64||scene.a.width!=UINT(x)||scene.a.height!=UINT(y)){
            int n=quality==2&&(a.mode==Mode::Observe||a.mode==Mode::Fall)&&!staticScene?2:1;
            if(animatedClip)n=quality==0?1:quality==1?2:4;
            for(int i=0;i<n;i++){
                float weight=float(samples)/(samples+1.f);
                weight=staticScene?weight:std::min(.56f,weight);
                d.view.z=reset&&n==1?0:Renderer::jitter(1+scene.streak%128,2);
                d.view.w=reset&&n==1?0:Renderer::jitter(1+scene.streak%128,3);
                if(animatedClip){
                    weight=float(i)/float(i+1);
                    float tilt=i==0?-.25f:.25f;
                    if(n==1)d.view.z=d.view.w=0;
                    else if(n==2){d.view.z=tilt;d.view.w=-tilt;}
                    else{
                        constexpr float sx[]={-.125f,.375f,-.375f,.125f},sy[]={-.375f,-.125f,.125f,.375f};
                        d.view.z=sx[i];d.view.w=sy[i];
                    }
                }
                re.sample(scene,d,x,y,weight);
                samples=std::min(64,samples+1);
            }
        }
        re.finish(scene,d,target,physical);
    }
    prevChanges=changes;previous=d;
    if(a.hasGraph()){
        plot.render(re,target,dpi,float(a.time),a.mode==Mode::Path?.71f:.54f);
    }
    if(a.mode==Mode::Ring)a.micro.render(re,target,strip,dpi,quality>0||full);
    if(a.mode==Mode::Time){
        for(int i=0;i<3;i++){
            Rect b=screens[i];
            Draw shot=d;
            shot.view={b.w*dpi,b.h*dpi,0,0};
            shot.display.w=float(i==0?a.projector.phase:a.projector.frameTime(i-1));
            re.quad(target,re.filmShader.Get(),shot,nullptr,{b.x*dpi,b.y*dpi,b.w*dpi,b.h*dpi});
        }
    }
    if(overlay){
        if(a.panel==3)prepareThumbs(re);
        cv.start(target,dpi);
        drawHUD();cv.end();
    }
}
} // namespace lc
