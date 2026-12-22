#pragma once
#include "gpu.hpp"
// The observer is a radial geodesic, at rest at infinity, in Schwarzschild.
// T is its own proper time up to a constant. v is advanced EF time.
// All radii and geometric times are in units of M.
namespace lc::fall {
inline constexpr double startR=16.,endR=.12,shipR=80.,solarMass=1.e6;
inline constexpr double duration=32.;
inline double seconds(){return gr::sunSeconds*solarMass;}
inline double untilZero(double r){return (2./3.)*r*std::sqrt(.5*r);}
inline double ingoing(double r){
    double x=std::sqrt(.5*r);
    return -untilZero(r)+r-4*x+4*std::log1p(x);
}
inline double tortoise(double r){return r+2*std::log(.5*r-1);}
inline double delay(double r){
    if(r<=2)return std::numeric_limits<double>::infinity();
    return 2*(tortoise(shipR)-tortoise(r))*std::sqrt(1-2/shipR);
}
inline double pitch(double r){return std::sqrt(1-2/shipR)/(1+std::sqrt(2/r));}
// The branch of the shadow's edge which asymptotes to the photon sphere.
// Use the factored discriminant to avoid loss of accuracy at r = 3.
inline double shadow(double r){
    return 2*std::atan((r+(3-r)*std::sqrt(1+6/r))/(std::sqrt(27.)*(1+std::sqrt(2/r))));
}
inline double depth(double r){return sat(std::log(startR/r)/std::log(startR/endR));}
inline double radial(double fraction){return startR*std::exp(std::log(endR/startR)*sat(fraction));}
struct Drop {
    double pos=0, yaw=0, pitchAngle=0, goalYaw=0,goalPitch=0;
    double zoom=1,bank=-.077;
    int view=0; // inward, outward, hemispheres, free
    int signal=0; // off, received, original at ship
    bool matter=true,linear=false;
    double radius()const{
        for(double r:{6.,3.,2.,1.})if(std::abs(pos-depth(r))<1.e-13)return r;
        return radial(pos);
    }
    double frequency()const{return signal==0?0.:signal==1?440.*pitch(radius()):440.;}
    void reset(){*this=Drop{};}
    void point(int i){
        view=i;
        goalPitch=0;
        goalYaw=i==1?pi:0.;
        if(i==2){yaw=goalYaw;pitchAngle=0;}
    }
    void swivel(double x,double y){
        view=view==2?2:3;
        goalYaw=std::remainder(goalYaw-x*.0034*zoom,tau);
        goalPitch=clamp(goalPitch+y*.0034*zoom,-pi*.5,pi*.5);
    }
    void relax(double dt){
        auto blend=[&](double& t,double dest){
            double d=std::remainder(dest-t,tau);
            t=std::abs(d)<1.e-6?dest:std::remainder(t+d*(1-std::exp(-dt*8.)),tau);
        };
        blend(yaw,goalYaw);
        blend(pitchAngle,goalPitch);
    }
    void seek(double f){
        pos=sat(f);
        for(double r:{6.,3.,2.,1.})if(std::abs(pos-depth(r))<.003)pos=depth(r);
    }
    void advance(double dt){
        if(linear){
            double timeLeft=untilZero(radius())-dt/seconds();
            pos=timeLeft<=untilZero(endR)?1:depth(std::cbrt(4.5*timeLeft*timeLeft));
        }else pos=sat(pos+dt/duration);
    }
    Draw draw(float aspect)const{
        Draw d;
        double r=radius();
        d.camera={float(r),.283f,.745f,0};
        d.lens={float(.692*zoom),float(bank),aspect,-1.43f};
        d.clock={float(123+ingoing(r)),.105f,matter?1.f:0.f,.41f};
        d.flags={8,.81f,1,0};
        d.disk.y=32;
        d.disk.w=.016f;
        d.shift={float(yaw),float(pitchAngle),-1,0};
        d.fx.y=.24f;
        d.back={float(-std::cos(shadow(r))),float(view==2),float(signal>0),1.5f};
        d.display.x=float((ingoing(r)-ingoing(startR))*seconds()*std::sqrt(1-2/shipR));
        return d;
    }
};
} // namespace lc::fall
