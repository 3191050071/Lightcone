#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <cstdint>
#include <limits>

namespace lc {
constexpr double pi = 3.1415926535897932384626433832795, tau = 2*pi;
constexpr double rad = pi/180.0;
template<class T> inline T sq(T x) { return x*x; }
template<class T> inline T clamp(T x,T lo,T hi) { return std::max(lo,std::min(hi,x)); }
template<class T> inline T mix(T a,T b,double t) {return a+(b-a)*t;}
inline double sat(double x){return clamp(x,0.,1.);}
inline double smooth(double a,double b,double x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline double ease(double x){x=sat(x);return x*x*x*(x*(6*x-15)+10);}
inline double fract(double x){return x-std::floor(x);}
struct V2 {
    double x=0,y=0;
    V2 operator+(V2 b)const{return {x+b.x,y+b.y};}
    V2 operator-(V2 b)const{return {x-b.x,y-b.y};}
    V2 operator-()const{return {-x,-y};}
    V2 operator*(double k)const{return {x*k,y*k};}
    V2 operator/(double k)const{return {x/k,y/k};}
    V2& operator+=(V2 b){return *this=*this+b;}
};
struct V3 {
    double x=0,y=0,z=0;
    V3 operator+(V3 b)const{return {x+b.x,y+b.y,z+b.z};}
    V3 operator-(V3 b)const{return {x-b.x,y-b.y,z-b.z};}
    V3 operator-()const{return {-x,-y,-z};}
    V3 operator*(double k)const{return {x*k,y*k,z*k};}
    V3 operator/(double k)const{return {x/k,y/k,z/k};}
    V3& operator+=(V3 b){return *this=*this+b;}
};
inline V2 operator*(double k,V2 v){return v*k;}
inline V3 operator*(double k,V3 v){return v*k;}
inline double dot(V3 a, V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline double dot(V2 a, V2 b){return a.x*b.x+a.y*b.y;}
inline double cross(V2 a,V2 b){return a.x*b.y-a.y*b.x;}
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
template<class V> inline double norm(V a){return std::sqrt(dot(a,a));}
template<class V> inline V unit(V v){return v/std::max(1e-50,norm(v));}
inline V3 rotZ(V3 v,double ang){double c=std::cos(ang),s=std::sin(ang);return {c*v.x-s*v.y,s*v.x+c*v.y,v.z};}
inline V2 circle(double a){return {std::cos(a),std::sin(a)};}
inline double angle(V3 a,V3 b){return std::atan2(norm(cross(a,b)),dot(a,b));}
inline double deg(double a){return a/rad;}
// Camera basis: er points toward the observer, ey at increasing longitude,
// ez at increasing latitude. Screen coordinates are tangents, y positive up.
struct Frame {
    V3 er,ey,ez;
    Frame(double az=0,double el=0){
        const double c=std::cos(az),s=std::sin(az),u=std::cos(el),v=std::sin(el);
        er={c*u,s*u,v};ey={-s,c,0};ez={-c*v,-s*v,u};
    }
    V3 xyz(double r,double y,double z)const{return er*r+ey*y+ez*z;}
};
}
