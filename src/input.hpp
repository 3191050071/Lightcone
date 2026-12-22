#pragma once
#include "settings.hpp"
namespace lc {
inline void Desk::act(int id){
    if(id==None||id==Sheet||id==HelpSurface)return;
    changes++;
    idle=0;
    if(id>=200&&id<207){helpPage=id-200;emit();return;}
    if(id>=Nav&&id<Nav+7){
        if(a.panel) a.panel=0;
        change(Mode(id-Nav));
        emit(id==EchoView?4:1);return;
    }
    if(id>=Echo0&&id<Echo0+4){
        int n=id-Echo0;
        a.echo.selected=a.echo.selected==n?-1:n;
        emit(n+10);return;
    }
    auto& d=a.aim;
    switch(id){
    case Back:
        if(a.letter.active()){closeLetter();return;}
        if(a.preview){a.preview=false;a.panel=3;}
        else if(a.panel)a.panel=0;
        else if(a.immersive||a.tour){a.immersive=a.tour=false;}
        else if(a.mode!=Mode::Observe)change(Mode::Observe);
        else if(wide&&platform)platform(Full);
        break;
    case Studio:
        removeAuto();
        if(a.mode!=Mode::Observe)change(Mode::Observe);
        a.panel=a.panel==3?0:3;
        if(a.panel==3&&!a.cut.initialized){
            a.cut.begin(a.shot,a.time,a.speed);
            a.cut.sound=audio;
            if(quality==0)a.cut.quality=0;
        }
        break;
    case KeyA:case KeyB:{
        a.cut.capture(id-KeyA,a.aim,a.time,a.speed);
        clearThumbs();emit(2);return;
    }
    case PoseA:case PoseB:
        a.aim=a.shot=a.cut.key[id-PoseA];break;
    case CutPath:a.cut.style=(a.cut.style+1)%3;break;
    case CutSize:a.cut.quality=(a.cut.quality+1)%3;break;
    case CutMusic:a.cut.sound=!a.cut.sound;break;
    case CutLength:a.cut.length=(a.cut.length+1)%4;clearThumbs();break;
    case CutTest:
        if(!a.preview){a.preview=true;a.previewTime=0;a.panel=0;}
        else{a.preview=false;a.panel=3;}
        break;
    case Guide:if(blocked())a.panel=0;else{a.panel=2;helpPage=0;}break;
    case PanelBack:case Close:a.panel=0;break;
    case Params:
        if(a.mode==Mode::Observe){removeAuto();a.panel=a.panel==1?0:1;}
        break;
    case Cruise:
        if(a.mode!=Mode::Observe)change(Mode::Observe);
        a.panel=0;a.tour=!a.tour;a.immersive=a.tour;a.paused=false;a.cinemaT=0;
        if(a.tour){a.autoFlight(.0);message(L"巡航已开始    ·    P 退出    ·    空格暂停");}
        break;
    case HideUI:
        a.panel=0;
        if(a.mode==Mode::Observe||a.mode==Mode::Fall){
            if(a.tour){a.tour=false;a.immersive=false;}
            else a.immersive=!a.immersive;
            if(a.immersive){idle=3;message(L"H 恢复界面",1.3);}
        }
        break;
    case Audio:audio=!audio;message(audio?L"声音已开启":L"声音已关闭",1.4);break;
    case Radio:case RadioFile:case RadioSave:
        if(platform)platform(id);
        return;
    case RadioReturn:closeLetter();return;
    case RadioCross:case RadioGraph:{
        auto& l=a.letter;auto& t=*l.tape;l.free=false;
        double age=id==RadioCross?std::max(0.,t.horizon-2.):t.heard*pressed.fraction(float(cursor.x));
        l.seek((t.intro+age)/t.total);a.paused=false;idle=3;
        return;
    }
    case RadioAuto:a.letter.free=false;a.letter.seek(a.letter.time/a.letter.tape->total);return;
    case Encode:case StopEncode:case Movie:case Photo:case Export:case Capture:case Full:case OpenFolder:
        if(platform)platform(id);break;
    case StepBack:case StepNext: {
        int n=id==StepBack?-1:1;
        if(blocked()){helpPage=(helpPage+7+n)%7;break;}
        if(a.mode==Mode::Observe){removeAuto();a.view(a.preset+n);}
        if(a.mode==Mode::Echo){a.echo.spin=(a.echo.spin+5+n)%5;a.echo.solve();}
        if(a.mode==Mode::Path){
            a.ray.exponent=clamp(a.ray.exponent+n,1,10);a.ray.compute(a.shot.cam(),true);
        }
        if(a.mode==Mode::Lens){a.lensStyle=a.lensStyle==2?1:2;}
        if(a.mode==Mode::Ring){a.paused=true;a.micro.track(a.micro.level+n*a.micro.gap);}
        if(a.mode==Mode::Fall){
            a.paused=true;
            auto& f=a.drop;
            double next=n==1?1.:0.;
            for(double r:{16.,10.,6.,3.,2.,1.,.5,.12}){
                double p=fall::depth(r);
                if(n==1&&p>f.pos+1.e-7)next=std::min(next,p);
                if(n==-1&&p<f.pos-1.e-7)next=std::max(next,p);
            }
            f.pos=next;
        }
        if(a.mode==Mode::Time){
            a.paused=true;
            double one=a.projector.video?1./24.:.05;
            a.projector.phase=a.projector.wrap(a.projector.phase+one*n);
        }
        break;
    }
    case RingSpin:a.micro.setup(a.micro.spin+1);break;
    case LookIn:case LookOut:case BothSkies:a.drop.point(id-LookIn);break;
    case Uplink:a.drop.signal=(a.drop.signal+1)%3;break;
    case Gas:a.drop.matter=!a.drop.matter;break;
    case GoHorizon:a.drop.pos=fall::depth(2);a.paused=true;break;
    case RealClock:a.drop.linear=!a.drop.linear;a.speed=1;break;
    case RetryFall:a.drop.pos=0;a.paused=false;break;
    case RingNear:case RingFar:a.micro.magnify(id==RingNear?.76:1./.76);break;
    case RingStars:case RingNet:case RingTime:a.micro.layer=id-RingStars;break;
    case DemoClock:case ResumeClip:
        a.projector.video=id==ResumeClip&&a.projector.videoFrames>0;
        a.projector.reset();
        break;
    case HomePhoto:
        change(Mode::Observe);
        a.view(0);a.speed=1;a.paused=false;
        break;
    case Reset:
        if(a.mode==Mode::Observe){removeAuto();a.view(a.preset);a.speed=1;}
        if(a.hasGraph())a.orbit.reset();
        if(a.mode==Mode::Time)a.projector.reset();
        if(a.mode==Mode::Fall){a.drop.reset();a.paused=false;a.speed=1;}
        if(a.mode==Mode::Ring){a.micro.reset();a.paused=true;}
        if(a.mode==Mode::Lens){a.split=.36f;a.photoSize=1;a.photoRoll=0;a.sky=lensShot(5);}
        break;
    case ModeMatter:case ModeStar:case ModeG:
        removeAuto();
        d.flags.x=id==ModeG?4.f:id==ModeStar?1.f:0.f;
        d.clock.z=id==ModeStar?0.f:1.f;
        d.lens.w=id==ModeStar?-.25f:id==ModeG?-.84f:views[a.preset].ev;
        break;
    case FlipTime:d.flags.z=d.flags.z>.5f?0.f:1.f;a.shot.flags.z=d.flags.z;break;
    case Quality:quality=(quality+1)%3;break;
    case Play:
        if(a.letter.active()){
            if(a.letter.finished()){a.letter.free=false;a.letter.seek(0);a.paused=false;}
            else a.paused=!a.paused;
            return;
        }
        if(a.mode==Mode::Fall&&a.drop.pos>=1.){a.drop.pos=0;a.paused=false;}
        else a.paused=!a.paused;
        break;
    case Rate:a.speed=a.speed<.9?1:a.speed<1.9?2:a.speed<3.8?4:.25;break;
    case RunPair:
        a.ray.compute(a.shot.cam(),!a.ray.pair);a.paused=false;
        break;
    case Restart:case NewFlash:
        a.paused=false;
        if(a.mode==Mode::Echo){a.echo.restart();emit(4);return;}
        a.ray.restart();
        break;
    case Projection:a.orbit.compressed=!a.orbit.compressed;a.orbit.zoom=1;a.orbit.pan={};break;
    case CenterPlot:a.orbit.reset();break;
    case SpinPlot:a.orbit.rotate=!a.orbit.rotate;break;
    case TimeStyle:a.echo.linear=!a.echo.linear;break;
    case Mass:a.echo.mass=(a.echo.mass+1)%4;break;
    case SetSpin:a.echo.spin=(a.echo.spin+1)%5;a.echo.solve();a.paused=false;break;
    case HomeLamp:a.echo.selected=-1;break;
    case Feature:change(Mode::Echo);emit(4);return;
    case Grid:case Sky:a.lensStyle=id==Grid?2:1;break;
    case Wallpaper:if(a.customPhoto)a.lensStyle=3;break;
    case Enlarge:case Shrink:a.photoSize=clamp(a.photoSize*(id==Enlarge?1.15f:.87f),.15f,8.f);break;
    default:break;
    }
    if(id!=Capture&&id!=Export)emit(id==StepNext||id==StepBack||id==Cruise?1:0);
}
inline void Desk::set(int id,float f){
    changes++;f=clamp(f,0.f,1.f);
    if(id!=Scrub&&id!=Accuracy)removeAuto();
    auto& d=a.mode==Mode::Lens?a.sky:a.aim;
    switch(id){
    case Spin:
        d.camera.w=(2*f-1)*.98f;
        if(std::abs(d.camera.w)<.017f)d.camera.w=0;
        break;
    case Distance:d.camera.x=7+53*f;break;
    case Fov:d.lens.x=.044f*std::pow(1.35f/.044f,f);break;
    case Exp:d.lens.w=6*f-4.5f;break;
    case Bloom:d.clock.w=f;break;
    case Clouds:d.fx.y=f;break;
    case ColorShift:d.flags.y=f;break;
    case Elev:d.camera.y=float((2*f-1)*89*rad);break;
    case Split:a.split=clamp(f,.018f,.982f);break;
    case Scrub:
        if(a.mode==Mode::Echo)a.echo.scrub(f);
        else a.ray.scrub(f);
        break;
    case MovieMass:{
        double r=a.projector.relative();
        a.projector.mass=f<.005f?0.:std::round(f*1400.)*100;
        a.projector.scrub(r);
        break;
    }
    case MovieCursor:a.projector.scrub(f);break;
    case FallTrack:a.drop.seek(f);break;
    case RadioTrack:a.letter.seek(a.letter.tape->inverse(f));break;
    case RingTrack:a.paused=true;a.micro.track(mix(ring::first,ring::last,f));break;
    case Accuracy:{
        int n=clamp(1+int(std::round(f*9)),1,10);
        if(a.ray.exponent!=n){
            a.ray.exponent=n;
            a.ray.compute(a.shot.cam(),true);
        }
        break;
    }
    }
}
inline void Desk::press(V2 p,bool alt){
    if(down!=None)cancel();
    cursor=downPt=lastPt=p;
    bool hidden=!showUI();
    idle=0;mouseMoved=false;
    pressed=hidden?HitArea{Picture,left,{}}:hit(p);
    if(alt&&pressed.control!=Picture&&pressed.control!=Diagram) return;
    down=pressed.control;
    locked=alt?1:0;
    if(!down&&a.mode==Mode::Observe)down=Picture;
    if(a.panel==1&&down==Picture){a.panel=0;down=Sheet;return;}
    if(slider(down)){
        if(down==Scrub||down==MovieCursor||down==FallTrack||down==RadioTrack){locked=a.paused?2:3;a.paused=true;}
        set(down,down==Split?float(p.x/left.w):pressed.fraction(float(p.x)));
    }
    if(down==MovieSource)pickSource(p);
    if(down==RingOrbit||down==RingMap)pickRing(p);
    if(down==Diagram)a.orbit.rotate=false;
}
inline void Desk::pickRing(V2 p){
    auto& m=a.micro;
    if(down==RingOrbit){
        V2 v=visible.film(p,left);
        if(norm(v)>.015)m.select(fract(std::atan2(v.y,v.x)/tau),m.level);
    }else{
        a.paused=true;
        m.select((p.x-strip.x)/strip.w,m.top+sat((p.y-strip.y)/strip.h)*m.span);
    }
}
inline void Desk::pickSource(V2 p){
    auto r=pressed.rect;
    if(a.projector.aim({(p.x-r.x)/r.w,(p.y-r.y)/r.h}))changes++;
}
inline void Desk::move(V2 p){
    V2 diff=p-lastPt;
    V2 drift=p-downPt;
    cursor=p;lastPt=p;
    idle=0;
    int nowId=hit(p).control;
    if(nowId!=hover||down!=None)lastHover=a.elapsed;
    hover=nowId;
    if(down==None)return;
    mouseMoved|=norm(drift)>3.;
    if(slider(down)){
        set(down,down==Split?float(p.x/left.w):pressed.fraction(float(p.x)));
    }else if((down==RingMap||down==RingOrbit)&&mouseMoved){
        pickRing(p);
    }else if(down==MovieSource&&mouseMoved){
        pickSource(p);
    }else if(down==Picture&&mouseMoved){
        if(a.mode==Mode::Observe||a.mode==Mode::Lens){
            removeAuto();
            Draw& d=a.mode==Mode::Lens?a.sky:a.aim;
            if(a.mode==Mode::Lens&&a.lensStyle==3){
                if(locked)d.camera.y=clamp(d.camera.y+float(diff.y*.003),-1.55f,1.55f);
                else d.back.z=a.photoRoll+=float(diff.x*.004);
            }else if(locked&&a.mode==Mode::Observe){
                d.shift.x=clamp(d.shift.x-float(diff.x)*2*d.lens.x/height,-.5f,.5f);
                d.shift.y=clamp(d.shift.y+float(diff.y)*2*d.lens.x/height,-.5f,.5f);
            }else{
                d.camera.z+=float(diff.x*.0034);
                d.camera.y=clamp(d.camera.y+float(diff.y*.0034),float(-89*rad),float(89*rad));
            }
        }else if(a.mode==Mode::Fall){
            auto& d=a.letter.active()?a.letter.pose:a.drop;
            if(a.letter.active())a.letter.free=true;
            if(locked)d.bank=std::remainder(d.bank+diff.x*.004,tau);
            else d.swivel(diff.x,diff.y);
        }else if(a.mode==Mode::Echo){
            a.echo.setSource(a.echo.offset+V2{diff.x,-diff.y}*(.65/left.w));
            a.echo.selected=-1;
            a.echo.scrub(.52);
        }else if(a.mode==Mode::Time){
            if(a.projector.spot(visible.film(p,left)))changes++;
        }else if(a.mode==Mode::Path){
            if(a.ray.pair){
                V2 aim=visible.film(p,left);
                if(norm(aim)>.001){
                    a.ray.selected=unit(aim)*gr::boundary(visible.cam(),aim)*1.02;
                    a.ray.compute(a.shot.cam(),true);
                    a.ray.scrub(.59);
                }
            }else{
                a.ray.selected=visible.film(p,left);
                a.ray.compute(a.shot.cam(),false);
                a.ray.scrub(.8);
            }
        }
    }else if(down==Diagram&&mouseMoved){
        auto& c=a.orbit;
        if(locked){
            c.pan+=diff;
            c.pan.x=clamp(c.pan.x,-right.w*.42,right.w*.42);c.pan.y=clamp(c.pan.y,-right.h*.33,right.h*.33);
        }else{
            c.az-=diff.x*.005;
            c.el=clamp(c.el+diff.y*.005,-1.56,1.56);
        }
    }
}
inline void Desk::release(V2 p){
    int was=down;
    int keep=locked;
    down=0;locked=0;idle=0;
    auto over=hit(p);
    hover=over.control;
    if(slider(was)){
        if(was==Scrub||was==MovieCursor||was==FallTrack||was==RadioTrack)a.paused=keep==2;
        if(was==Accuracy&&!a.paused)a.ray.restart();
        return;
    }
    if(was==MovieSource||was==RingOrbit||was==RingMap)return;
    if(was==Picture){
        if(mouseMoved){
            if(a.mode==Mode::Echo){a.echo.restart();a.paused=false;emit(4);}
            else if(a.mode==Mode::Path){a.ray.restart();a.paused=false;}
            return;
        }
        if(keep)return;
        if(a.letter.active()){act(Play);return;}
        if(a.mode==Mode::Observe){
            if(a.panel==3)return;
            V2 selected=visible.film(p,left);
            change(Mode::Path,selected);emit(2);
        }else if(a.mode==Mode::Path){
            a.ray.selected=visible.film(p,left);
            a.ray.compute(a.shot.cam(),false);a.paused=false;emit(2);
        }else if(a.mode==Mode::Time){
            if(!a.projector.spot(visible.film(p,left)))message(L"请点亮着的光幕，或在右侧原片上选点",1.75);
            else{changes++;emit(2);}
        }else if(a.mode==Mode::Echo){
            V2 v={p.x-left.cx(),left.cy()-p.y};
            a.echo.setSource(v*(.62/left.w));
            a.echo.selected=-1;a.echo.restart();a.paused=false;emit(4);
        }
    }else if(was==Diagram){
        if(!mouseMoved&&a.mode==Mode::Echo)a.echo.selected=-1;
    }else if(was==over.control)act(was);
}
inline void Desk::scroll(V2 p,double amount){
    if(blocked()||a.preview)return;
    float k=float(std::exp(-amount*.104));
    if(a.hasGraph()&&right.contains(p)){
        a.orbit.zoom=clamp(a.orbit.zoom/k,.54,8.);return;
    }
    if(a.mode==Mode::Observe){
        removeAuto();
        if(GetKeyState(VK_CONTROL)<0)a.aim.lens.y=clamp(a.aim.lens.y+float(.053*amount),-3.14f,3.14f);
        else if(GetKeyState(VK_SHIFT)<0)a.aim.lens.x=clamp(a.aim.lens.x*k,.044f,1.35f);
        else a.aim.camera.x=clamp(a.aim.camera.x*k,7.f,60.f);
    }
    if(a.mode==Mode::Lens){
        if(a.lensStyle==3)a.photoSize=clamp(a.photoSize/k,.15f,8.f);
        else a.sky.lens.x=clamp(a.sky.lens.x*k,.13f,1.22f);
    }
    if(a.mode==Mode::Time){
        auto& t=a.projector;
        double old=t.size;
        t.size=clamp(t.size/k,.52,1.24);
        if(!t.aim(t.probe))t.size=old;
        changes++;
    }
    if(a.mode==Mode::Ring){
        if(GetKeyState(VK_SHIFT)<0)a.micro.magnify(k);
        else{a.paused=true;a.micro.track(a.micro.level+amount*a.micro.span*.075);}
    }
    if(a.letter.active()){
        a.letter.free=true;
        a.letter.pose.zoom=clamp(a.letter.pose.zoom*k,.2,1.86);
        return;
    }
    if(a.mode==Mode::Fall&&a.drop.view!=2){
        a.drop.zoom=clamp(a.drop.zoom*k,.2,1.86);
    }
    if(a.mode==Mode::Path&&a.ray.pair)act(amount>0?StepNext:StepBack);
}
inline void Desk::key(unsigned v,bool shift){
    if(v==VK_F11||v=='F'){act(Full);return;}
    if(v==VK_ESCAPE){act(Back);return;}
    if(a.preview){if(v==VK_SPACE||v=='V')act(CutTest);return;}
    if(a.letter.active()){
        if(v==VK_SPACE)act(Play);
        if(v==VK_LEFT||v==VK_RIGHT){
            auto& l=a.letter;
            l.seek((l.time+(v==VK_LEFT?-1:1)*(shift?.1:2))/l.tape->total);changes++;idle=0;
        }
        if(v=='R'){a.letter.free=false;a.letter.seek(0);a.paused=false;changes++;}
        if(v=='B')act(RadioAuto);
        if(v=='M')act(Audio);
        if(v=='O')act(RadioFile);
        if(v=='S')act(Capture);
        if(v=='V')act(RadioSave);
        if(v=='L')act(Back);
        if(v==VK_F2)act(OpenFolder);
        if(v>='1'&&v<='7'){closeLetter();act(Nav+int(v-'1'));}
        return;
    }
    if(v==VK_F1||v==VK_OEM_2){act(Guide);return;}
    if(v==VK_LEFT||v==VK_RIGHT){act(v==VK_LEFT?StepBack:StepNext);return;}
    if(blocked())return;
    if(v>='1'&&v<='7'){act(Nav+int(v-'1'));return;}
    if(v==VK_F2){act(OpenFolder);return;}
    if(v==VK_F3){showStats=!showStats;return;}
    if(v=='V')act(Studio);
    if(v=='D'&&a.mode==Mode::Fall){act(Gas);return;}
    if(v=='B'&&a.mode==Mode::Fall){act(a.drop.view==0?LookOut:LookIn);return;}
    if(v=='D'&&a.mode==Mode::Observe){act(ModeMatter+(starMode()+1)%3);return;}
    if(v=='B'&&a.mode==Mode::Path){act(RunPair);return;}
    if(v=='E'&&a.hasGraph()){act(Export);return;}
    if(v==VK_SPACE)act(Play);
    if(v==VK_TAB)act(Params);
    if(v=='M')act(Audio);
    if(v=='H')act(HideUI);
    if(v=='P')act(Cruise);
    if(v=='R')act(shift?HomePhoto:Reset);
    if(v=='T')act(Rate);
    if(v=='S')act(Capture);
    if(v=='L')act(Radio);
    if(v=='O')act(a.mode==Mode::Time?Movie:a.mode==Mode::Fall?RadioFile:Photo);
    if(v==VK_RETURN&&a.hasGraph())act(Restart);
}
} // namespace lc
