#pragma once
#include "canvas.hpp"
#include "shoot.hpp"
namespace lc {
inline Color frost(float a=1){return hex(0xEFF4F4,a);}
inline Color amber(float a=1){return hex(0xFFCD8A,a);}
inline Color ice(float a=1){return hex(0x89E5F4,a);}
inline Color muted(float a=1){return hex(0xABC0CC,a);}
inline Color night(float a=1){return hex(0x060D15,a);}
inline Color pathColor(int id){
    static const unsigned colors[]={0xFFD18C,0x5AE5FD,0xFFA1AE,0xBEACFF,0x86FFC8};
    return hex(colors[id%5]);
}
inline void twinkle(Canvas& cv,V2 p,Color color,double s,float power=1){
    cv.glow(p,s*18,alpha(color,power*.37f));
    cv.glow(p,s*5,alpha(color,power*.75f));
    cv.glow(p,s*16,alpha(color,power*.64f),.045f);
    cv.dot(p,s*1.2,alpha(color,power));
    cv.dot(p,s*.67,alpha(frost(),power));
}
struct OrbitPlot {
    gr::Camera camera;
    Rect bounds{};
    Frame frame;
    V2 center;
    double unitPx=1,shrink=3.4;
    double yaw=0,pitch=0;
    void setup(gr::Camera c,Rect box,double az,double elevation,double zoom,double focus,bool compressed=true) {
        camera=c;bounds=box;
        yaw=c.az+az;pitch=elevation;
        frame=Frame(yaw,pitch);
        center={box.cx(),box.cy()+focus};
        shrink=compressed?3.4:0;
        unitPx=zoom*std::min(box.w*.86,box.h*.68)/(compressed?26.:162.);
    }
    void render(Renderer& engine,const Target& t,float dpi,float time,float dust=1.f)const{
        Draw u;
        u.camera={float(yaw),float(pitch),float(camera.a),float(gr::horizon(camera.a))};
        u.lens={float(unitPx)*dpi,float(center.x)*dpi,float(center.y)*dpi,float(shrink)};
        u.disk.x=float(gr::isco(camera.a));u.clock.x=time;u.clock.z=dust;
        engine.quad(t,engine.labShader.Get(),u,nullptr,
            {bounds.x*dpi,bounds.y*dpi,bounds.w*dpi,bounds.h*dpi});
    }
    double radius(double r)const{return shrink>0?shrink*std::asinh(r/shrink):r;}
    V3 local(V3 p)const {
        if(shrink<=0)return p;
        double r2=dot(p,p)-sq(camera.a);
        double r=std::sqrt(.5*(r2+std::sqrt(r2*r2+4*sq(camera.a*p.z))));
        return p*(radius(r)/std::max(.0001,r));
    }
    V2 screen(V3 p,bool* hidden=nullptr)const{
        V3 m=local(p);
        V2 q={dot(m,frame.ey),-dot(m,frame.ez)};
        if(hidden){
            double hr=gr::horizon(camera.a);
            double b=radius(hr),a=b*std::sqrt(1+sq(camera.a/hr));
            double hy=std::sqrt(sq(a*frame.er.z)+sq(b*frame.ez.z));
            *hidden=(sq(q.x/a)+sq(q.y/hy)<.997&&dot(m,frame.er)<0);
        }
        return center+q*unitPx;
    }
    V2 eye()const{return screen(gr::embed(camera.frame().er,camera.r,camera.a));}
    void axis(Canvas& cv)const{
        V2 a=screen({0,0,gr::horizon(camera.a)}),b=screen({0,0,12.});
        double n=norm(b-a);
        if(n<9)return;
        V2 v=unit(b-a);
        for(double t=0;t<n;t+=6)cv.line(a+v*t,a+v*(t+2.9),muted(.42f),.85f);
        cv.dot(b,1.8,ice(.78f));
        if(b.y>bounds.y+95&&b.y<bounds.b()-135)
            cv.text(L"a",b.x+8,b.y-2,14,muted(.8f),Face::Serif);
    }
    static void filament(Canvas& cv,std::vector<V2>& pts,Color col,double intensity,bool front,bool live){
        if(pts.size()<2){pts.clear();return;}
        float gain=float(intensity)*(front?1.f:.16f);
        if(front&&intensity>.54){
            cv.path(pts,alpha(col,gain*.051f),10.f);
            cv.path(pts,alpha(col,gain*.13f),4.2f);
        }
        cv.path(pts,alpha(col,gain*(front?1.f:.85f)),front?(live?1.65f:1.2f):1.0f);
        if(live&&front)cv.path(pts,alpha(frost(),gain*.62f),.53f);
        pts.clear();
    }
    void trace(Canvas& cv,const gr::Trace& path,Color col,double progress,bool reverse,float opacity=1.f)const{
        if(path.pts.size()<2)return;
        const double endTime=path.time;
        double t=clamp(progress,0.,endTime);
        if(reverse)t=endTime-t;
        std::vector<V2> pts;
        pts.reserve(path.pts.size());
        bool behind=false,lit=false;
        for(size_t i=0;i<path.pts.size();i++){
            const gr::Point& knot=path.pts[i];
            bool occluded=false;
            V2 p=screen(knot.p,&occluded);
            bool active=reverse?knot.time>=t:knot.time<=t;
            if(i>0&&(occluded!=behind||lit!=active)){
                V2 join=lit!=active?screen(path.at(t)):p;
                pts.push_back(join);
                filament(cv,pts,col,opacity*(lit?.98:.39),!behind,lit);
                pts.push_back(join);
            }
            behind=occluded;lit=active;pts.push_back(p);
        }
        filament(cv,pts,col,opacity*(lit?.98:.39),!behind,lit);
        if(progress>=0&&progress<=path.time){
            bool hide;
            V2 pulse=screen(path.at(t),&hide);
            if(!hide){
                for(int k=12;k>=1;k--){
                    double t2=t+(reverse?1:-1)*k*.115;
                    if(t2<0||t2>path.time)continue;
                    V2 q=screen(path.at(t2));
                    cv.dot(q,1.0+(12-k)*.17,alpha(col,float(.72-.054*k)*opacity));
                }
                twinkle(cv,pulse,col,2.7,opacity);
            }
        }
    }
    void marker(Canvas& cv,V2 p,const wchar_t* title,Color c,bool down=false)const{
        if(!bounds.contains(p))return;
        cv.ring(p,6.5,alpha(c,.79f),1.15f);cv.dot(p,2.7,c);
        double d=down?1:-1;
        cv.line(p+V2{0,d*8},p+V2{0,d*21},alpha(c,.45f));
        double x=clamp(p.x,double(bounds.x+48.f),double(bounds.r()-48.f));
        double y=p.y+d*34;
        float w=cv.measure(title,13.f)+15;
        cv.fill({float(x)-w*.5f,float(y)-11,w,22},night(.83f),5);
        cv.text(title,x,y,13,c,Face::UI,Align::Center);
    }
    void insetCompass(Canvas& cv,V2 origin)const{
        V3 vectors[]={{1,0,0},{0,1,0},{0,0,1}};
        const wchar_t* labels[]={L"x",L"y",L"z"};
        for(int i=0;i<3;i++){
            V3 a=vectors[i];
            V2 u={dot(a,frame.ey),-dot(a,frame.ez)};
            Color c=i==2?ice(.86f):muted(.75f);
            if(norm(u)<.23)continue;
            cv.line(origin,origin+u*18,c,1);
            cv.text(labels[i],(origin+unit(u)*26).x,(origin+unit(u)*26).y,11,c,Face::Mono,Align::Center);
        }
        cv.dot(origin,1.8,frost());
    }
};
} // namespace lc
