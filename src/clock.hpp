#pragma once
#include "shoot.hpp"
namespace lc {
// Synchronized projection on a stationary patch of the r=80 M sphere.
// The program emits a periodic clip in Boyer-Lindquist coordinate time.
// phase and sample() are in seconds on that source soundtrack/timeline.
struct TimeLab {
    gr::Lens lens;
    std::vector<gr::Image> images;
    V2 probe{.78,.369};
    double phase=3.35,mass=72500;
    double videoAspect=16./9,videoDuration=0;
    int videoFrames=0,videoHeight=0;
    bool video=false;
    double size=1;
    gr::Camera camera()const{return {22,.152,0,.46};}
    double aspect()const{return video?videoAspect:1.77777777777778;}
    double period()const{return video?videoDuration:10.;}
    double tangent()const{return size*std::min(.462,.31*aspect());}
    double scale()const{return mass*gr::sunSeconds;}
    double wrap(double t)const{return period()*fract(t/period());}
    // The epoch is offset by the same 110 M across the field, a display
    // convention to make the first image begin near the bar's first frame.
    double sample(double travel)const{return wrap(phase+(110.-travel)*scale());}
    double frameTime(size_t i)const{return i<images.size()?sample(images[i].ray.time):0;}
    double delta()const{return images.size()>1?(images[1].ray.time-images[0].ray.time)*scale():0;}
    double elapsedA()const{return images.empty()?0:images[0].ray.time;}
    double label(double s)const{
        if(video)return s;
        return std::floor(s*100.+.5)>=1000?0:std::floor(s*100.+.5)/100.;
    }
    double relative()const{return frameTime(0)/period();}
    void scrub(double f){phase=wrap(std::min(.999999,sat(f))*period()-(110-elapsedA())*scale());}
    V2 slopes(V2 uv)const{
        return {(uv.x*2-1)*tangent(),(1-uv.y*2)*tangent()/aspect()};
    }
    V2 uv(V3 n)const{
        auto b=camera().frame();
        double depth=-dot(n,b.er);
        if(depth<=0)return {-1,-1};
        return {.5+.5*dot(n,b.ey)/(depth*tangent()),.5-.5*dot(n,b.ez)*aspect()/(depth*tangent())};
    }
    bool aim(V2 point){
        if(!lens.cols)lens.build(camera(),85,83);
        point.x=clamp(point.x,.006,.994);point.y=clamp(point.y,.006,.994);
        auto found=lens.images(gr::beacon(camera(),slopes(point)),4);
        if(found.size()<2)return false;
        probe=point;images=std::move(found);return true;
    }
    bool spot(V2 pixel) {
        auto t=gr::trace(camera(),pixel,false);
        if(!t.escape)return false;
        auto pos=uv(t.exit);
        if(pos.x<0||pos.y<0||pos.x>1||pos.y>1)return false;
        return aim(pos);
    }
    void reset(){
        phase=wrap(3.35);
        size=1;mass=72500;
        aim(video?V2{.652,.342}:V2{.78,.369});
    }
};
} // namespace lc
