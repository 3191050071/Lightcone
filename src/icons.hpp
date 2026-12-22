#pragma once
#include "canvas.hpp"
namespace lc {
enum class Icon { None, Home, Trace, Echo, Warp, Tour, Sound, Mute, Capture, HomeView, Help, Full, Exit, Left, Right, Plus, Minus, Run, Pause, Reset, Sliders, Eye, Close, PlayAgain, Chain, File, Orbit, Grid, Clock, Info, Cubes, Target, Download, Back, Film, Dive };
inline void glyph(Canvas& cv,Icon id,V2 center,float size,Color col,float width=1.55f){
    const double unit=size/24.;
    auto q=[&](double x,double y){return center+V2{x-12,y-12}*unit;};
    auto ln=[&](double a,double b,double x,double y){cv.line(q(a,b),q(x,y),col,width);};
    auto disc=[&](double x,double y,double r){cv.dot(q(x,y),unit*r,col);};
    auto circ=[&](double x,double y,double r){cv.ring(q(x,y),unit*r,col,width);};
    auto lines=[&](std::initializer_list<V2> poly,bool fill=false){
        std::vector<V2> v;
        for(V2 a:poly)v.push_back(q(a.x,a.y));
        cv.path(v,col,width,fill);
    };
    auto arc=[&](double x,double y,double r,double a,double b){
        std::vector<V2> v;
        for(int i=0;i<=26;i++)v.push_back(q(x,y)+circle(mix(a,b,i/26.))*r*unit);
        cv.path(v,col,width);
    };
    switch(id){
    case Icon::Dive:
        ln(2,17,22,17);ln(6,21,18,21);
        ln(12,2,12,13);ln(6.75,8,12,13);ln(17.25,8,12,13);break;
    case Icon::Film:
        lines({{3,4},{21,4},{21,20},{3,20},{3,4}});
        ln(3,8,21,8);ln(8,4,6,8);ln(14,4,12,8);ln(20,4,18,8);
        lines({{10,11},{15,14},{10,17}},true);break;
    case Icon::Home:
        circ(12,12,7);lines({{1,15},{5,15},{9,14},{15,12},{19,10},{23,7}});
        break;
    case Icon::Trace:
        disc(5,18,2);disc(19,6,2);lines({{5,18},{5.6,12.2},{8,8.3},{12,6},{16,5.6},{19,6}});
        circ(14.4,15,3.8);break;
    case Icon::Echo:
        disc(4,12,2.2);arc(4,12,6,-.95,.95);arc(4,12,11,-.8,.8);arc(4,12,16,-.65,.65);break;
    case Icon::Warp:
        circ(12,12,9);ln(12,3,12,21);arc(12,12,5,-pi*.5,pi*.5);ln(3,12,21,12);break;
    case Icon::Tour:lines({{3,19},{12,4},{21,19},{12,16},{3,19}});ln(12,4,12,16);break;
    case Icon::Sound:case Icon::Mute:
        lines({{3,9},{7,9},{12,5},{12,19},{7,15},{3,15},{3,9}});
        if(id==Icon::Sound){arc(11,12,6,-.75,.75);arc(11,12,10,-.71,.71);}
        else {ln(16,9,21,15);ln(21,9,16,15);}
        break;
    case Icon::Capture:
        lines({{3,7},{7,7},{9,4},{15,4},{17,7},{21,7},{21,19},{3,19},{3,7}});circ(12,13,3.6);break;
    case Icon::Help:
        circ(12,12,9);arc(12,9.5,2.62,-3.0,.9);ln(13.62,11.55,12,13);ln(12,13,12,14);disc(12,17,1.05);break;
    case Icon::Info:circ(12,12,9);disc(12,7.8,1.15);ln(12,11,12,16);break;
    case Icon::Full:case Icon::Exit:
        for(int i=0;i<4;i++){
            double sx=(i%2)?1:-1,sy=(i&2)?1:-1;
            double s=id==Icon::Full?8:3,p=11-s;
            ln(12+sx*s,12+sy*s,12+sx*p,12+sy*s);ln(12+sx*s,12+sy*s,12+sx*s,12+sy*p);
        }break;
    case Icon::Back:ln(4,12,21,12);lines({{11,5},{4,12},{11,19}});break;
    case Icon::Left:lines({{15,5},{8,12},{15,19}});break;
    case Icon::Right:lines({{9,5},{16,12},{9,19}});break;
    case Icon::Minus:ln(5,12,19,12);break;
    case Icon::Plus:ln(5,12,19,12);ln(12,5,12,19);break;
    case Icon::Close:ln(5,5,19,19);ln(5,19,19,5);break;
    case Icon::Run:lines({{6,3.5},{20,12},{6,20.5}},true);break;
    case Icon::Pause:lines({{6,4.5},{10,4.5},{10,19.5},{6,19.5}},true);lines({{14,4.5},{18,4.5},{18,19.5},{14,19.5}},true);break;
    case Icon::PlayAgain:case Icon::Reset:
        arc(12,12,8,-2.75,2.52);lines({{4,3},{4.4,9},{10,8.2}});if(id==Icon::PlayAgain)lines({{10,8},{16,12},{10,16}},true);break;
    case Icon::Sliders:
        for(int i=0;i<3;i++){double x=i*6+6,y=i==1?8:15;ln(x,4,x,y-2);ln(x,y+2,x,20);circ(x,y,1.93);}break;
    case Icon::Eye:lines({{2,12},{5,8.5},{8,6.7},{12,6},{16,6.7},{19,8.5},{22,12},{19,15.5},{16,17.3},{12,18},{8,17.3},{5,15.5},{2,12}});disc(12,12,3.3);break;
    case Icon::File:lines({{3,6},{9,6},{11,8},{21,8},{21,19},{3,19},{3,6}});ln(3,11,21,11);break;
    case Icon::Orbit: {
        circ(12,12,6);
        std::vector<V2> v;
        for(int i=0;i<=36;i++){
            auto a=circle(tau*i/36.);v.push_back(q(12,12)+V2{10*a.x+1.8*a.y,-5*a.x+3.6*a.y}*unit);
        }
        cv.path(v,col,width*.8f);break;
    }
    case Icon::Grid:lines({{4,4},{20,4},{20,20},{4,20},{4,4}});ln(4,12,20,12);ln(12,4,12,20);break;
    case Icon::Clock:circ(12,12,9);ln(12,6,12,12);ln(12,12,16,14);break;
    case Icon::Target:
        circ(12,12,7);disc(12,12,1.5);ln(1,12,6,12);ln(18,12,23,12);ln(12,1,12,6);ln(12,18,12,23);break;
    case Icon::Download:ln(12,3,12,16);lines({{7,11},{12,16},{17,11}});lines({{3,15},{3,20},{21,20},{21,15}});break;
    default:break;
    }
}
// The brand mark has two open ellipses and a single outgoing ray.
inline void emblem(Canvas& c,V2 p,float r){
    std::vector<V2> v;
    for(int i=0;i<=55;i++){
        double a=mix(.14,pi*1.79,i/55.);
        v.push_back(p+circle(a)*r*.79);
    }
    c.path(v,frost(),1.62f);
    v.clear();
    for(int i=0;i<=70;i++){
        double a=mix(-.56,3.89,i/70.);
        V2 t=circle(a);
        v.push_back(p+V2{1.27*t.x+.21*t.y,-.58*t.x+.32*t.y}*r);
    }
    c.path(v,amber(),2.02f);
    c.dot(v.back(),1.85,amber());
    c.dot(p,2.4,amber());
}
} // namespace lc
