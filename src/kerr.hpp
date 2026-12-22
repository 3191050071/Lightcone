#pragma once
#include "math.hpp"

// Finite camera, finite source. G=c=M=1. Coordinates are Boyer-Lindquist.
// The camera at (r,lat,lon) is static outside the ergosphere. A positive
// image-plane x points along e_phi. All rays below go BACKWARDS from it.
// This file intentionally shares no numerical integration code with the GPU.
namespace lc::gr {
constexpr double sunSeconds = 1.3271244e20 / (299792458.0*299792458.0*299792458.0);
constexpr double farRadius=80;
inline double horizon(double a){return 1+std::sqrt(std::max(0.,1-a*a));}
inline double isco(double a){
    const double z1=1+std::cbrt(1-a*a)*(std::cbrt(1+a)+std::cbrt(1-a));
    const double z2=std::sqrt(3*a*a+z1*z1);
    return 3+z2-std::copysign(std::sqrt((3-z1)*(3+z1+2*z2)),a);
}
inline V3 embed(V3 n,double r,double a){
    double b=std::sqrt(r*r+a*a);
    return {b*n.x,b*n.y,r*n.z};
}
struct Camera {
    double r=25,el=.18,az=0,a=.7;
    Frame frame() const{return Frame(az,el);}
    double staticRate()const{return std::sqrt(1-2*r/(r*r+sq(a*std::sin(el))));}
};
struct Beam {
    double a,lambda,q,k,d,e;     // E normalized to local unit energy at the observer
    double u,du; V3 n,dn;        // derivatives in Mino time
    Beam(Camera c,V2 screen) {
        a=c.a;
        const double r=c.r,ct=std::sin(c.el),st=std::cos(c.el);
        const double delta=r*r-2*r+a*a, sigma=r*r+sq(a*ct);
        const double invLen=1/std::sqrt(1+dot(screen,screen));
        e=c.staticRate();
        // e_(phi) is the normalized part of d_phi orthogonal to d_t.
        const double lps=-(2*a*r*st/sigma+std::sqrt(delta)*screen.x*invLen)/e;
        lambda=st*lps/e;
        const double latSpeed=screen.y*invLen*std::sqrt(sigma)/e;
        q=sq(latSpeed)+ct*ct*(sq(lps/e)-a*a);
        k=q+sq(lambda-a);
        d=a*a-lambda*lambda-q;
        u=1/r;du=invLen*std::sqrt(sigma*delta)/(e*r*r);
        const Frame f=c.frame();
        n=f.er; dn=f.ez*latSpeed-f.ey*(lps/e);
    }
    double potential(double x)const{return 1+x*x*(d+x*(2*k-a*a*q*x));}
    double minimumU()const{
        double disc=9*k*k+8*d*a*a*q;
        if(d>=0||disc<=0) return -1;
        return -2*d/(3*k+std::sqrt(disc));
    }
    // A zero of R lying outside the horizon turns a camera ray back out.
    // This test uses no ODE steps. It is used as an independent check too.
    bool scattered() const{
        const double m=minimumU();
        return (m>u && m<1/horizon(a) && potential(m)<0);
    }
    double drag(double x)const{return -a*x*(2-a*lambda*x)/(1+x*(a*a*x-2));}
    double clock(double x,double z)const{
        return 1/(x*x)+a*a*z*z+(2/x)*(1+a*(a-lambda)*x*x)/(1+x*(a*a*x-2));
    }
};
// Find a point on the observer's critical curve without integrating any rays.
inline double boundary(Camera c,V2 axis) {
    axis=unit(axis);
    double l=0,h=12/c.r;
    while(!Beam(c,axis*h).scattered() && h<128) h*=1.65;
    for(int i=0;i<58;i++){
        const double m=(l+h)*.5;
        if(Beam(c,axis*m).scattered()) h=m; else l=m;
    }
    return (l+h)*.5;
}
struct Point {
    V3 p,dir;
    double r=0,time=0,arc=0;
};
struct Hit {
    V3 p;
    double r=0,time=0,g=0;
};
struct Trace {
    std::vector<Point> pts;
    std::vector<Hit> hits;
    double minR=1e20,time=0,arc=0,drift=0;
    double lambda=0,q=0;
    V2 screen;V3 exit;
    int steps=0;
    bool escape=false,captured=false;
    double turns() const {return arc/tau;}
    V3 at(double t) const{
        if(pts.empty())return {};
        auto it=std::lower_bound(pts.begin(),pts.end(),t,[](const Point& b,double v){return b.time<v;});
        if(it==pts.begin()) return it->p;
        if(it==pts.end()) return pts.back().p;
        const auto& p=*(it-1);
        return mix(p.p,it->p,sat((t-p.time)/(it->time-p.time)));
    }
};
// The polar coordinate singularity disappears by evolving a unit vector n
// in a frame with the pure r-dependent azimuthal drag taken out.
// n'' = -(lambda^2 + q + 2 a^2 n_z^2) n + a^2 n_z ez
// u'' = d u + 3k u^2 - 2a^2 q u^3. Turning points need no sign switches.
//
// Local Taylor coefficients in normalized step x=[0,1]. Products of power
// series let the CPU use high order, even very close to a spherical orbit.
template<int P> struct Step {
    double u[P+1],z[P+1],xx[P+1],yy[P+1],h;
    void build(const Beam& b,double dt){
        h=dt;
        u[0]=b.u;u[1]=h*b.du;z[0]=b.n.z;z[1]=h*b.dn.z;
        xx[0]=b.n.x;xx[1]=b.dn.x*h;yy[0]=b.n.y;yy[1]=b.dn.y*h;
        double uu[P-1],zz[P-1];
        const double aa=b.a*b.a;
        for(int i=0;i<P-1;i++){
            double us=0,zs=0;
            for(int j=0;j<=i;j++){us+=u[j]*u[i-j];zs+=z[j]*z[i-j];}
            uu[i]=us;zz[i]=zs;
            double u3=0,z3=0,xz=0,yz=0;
            for(int j=0;j<=i;j++){
                u3+=u[j]*uu[i-j];z3+=z[j]*zz[i-j];
                xz+=xx[j]*zz[i-j];yz+=yy[j]*zz[i-j];
            }
            const double fact=h*h/((i+1)*(i+2));
            u[i+2]=fact*(b.d*u[i]+3*b.k*us-2*aa*b.q*u3);
            z[i+2]=fact*(b.d*z[i]-2*aa*z3);
            xx[i+2]=fact*((b.d-aa)*xx[i]-2*aa*xz);
            yy[i+2]=fact*((b.d-aa)*yy[i]-2*aa*yz);
        }
    }
    double val(const double* coeff,double x) const{
        double y=coeff[P];
        for(int j=P-1;j>=0;j--)y=y*x+coeff[j];
        return y;
    }
    double diff(const double* coeff,double x) const{
        double y=P*coeff[P];
        for(int j=P-1;j>0;j--)y=y*x+j*coeff[j];
        return y/h;
    }
    V3 dir(double x) const{return {val(xx,x),val(yy,x),val(z,x)};}
    V3 speed(double x) const{return {diff(xx,x),diff(yy,x),diff(z,x)};}
    double root(const double* coeff,double start,double goal,double upper=1)const{
        double l=0,hx=upper;
        for(int j=0;j<45;j++){
            const double m=.5*(l+hx);
            if((val(coeff,m)<goal)==(start<goal))l=m;else hx=m;
        }
        return (l+hx)*.5;
    }
    // Integrate azimuthal drag, travel time and spherical angular distance.
    // The last expression uses n x n' . ez = -lambda.
    V3 integrals(const Beam& b,double end) const{
        constexpr double n[5]={.046910077030668,.230765344947158,.5,.769234655052842,.953089922969332};
        constexpr double w[5]={.118463442528095,.239314335249683,.284444444444444,.239314335249683,.118463442528095};
        V3 sum{};
        for(int i=0;i<5;i++){
            const double x=end*n[i],uv=val(u,x),zv=val(z,x),f=b.drag(uv);
            double arc2=b.lambda*b.lambda+b.q+sq(b.a*zv)-2*b.lambda*f+f*f*(1-zv*zv);
            sum+=V3{f,b.clock(uv,zv),std::sqrt(std::max(0.,arc2))}*w[i];
        }
        return sum*(h*end);
    }
};
inline double shift(const Beam& b,double r) {
    // Prograde-in-phi equatorial circular emitter, valid outside the ISCO.
    const double p=r*std::sqrt(r);
    return std::sqrt(std::max(0.,1-3/r+2*b.a/p))/((1+(b.a-b.lambda)/p)*b.e);
}
template<int P=12> inline Trace trace(Camera c,V2 screen,bool record=true,double maxAngle=.112,
                                    double farLimit=farRadius,double guard=.008) {
    Beam b(c,screen);Trace out;
    out.screen=screen;out.lambda=b.lambda;out.q=b.q;
    const double ub=1/(horizon(c.a)+guard),uf=1/farLimit;
    const double nominal=maxAngle/std::sqrt(b.q+b.lambda*b.lambda+4);
    if(record){
        out.pts.reserve(192);
        out.pts.push_back({embed(b.n,c.r,c.a),b.n,c.r,0,0});
    }
    V3 integral{};
    Step<P> s;
    for(int i=0;i<3200;i++){
        double h=nominal;
        const double v=std::abs(b.du)+1e-10;
        h=std::min(h,.24*b.u/v);
        if(b.du>0) h=std::min(h,.22*(1/horizon(c.a)-b.u)/v);
        s.build(b,h);
        double end=1;
        const double test=s.val(s.u,1);
        if(test<=uf) {end=s.root(s.u,b.u,uf);out.escape=true;}
        else if(test>=ub) {end=s.root(s.u,b.u,ub);out.captured=true;}
        const double u=s.val(s.u,end),du=s.diff(s.u,end);
        const V3 n=s.dir(end);
        if(b.du>0&&du<=0){
            double l=0,hx=end;
            for(int j=0;j<24;j++){
                double mid=(l+hx)*.5;
                if(s.diff(s.u,mid)>0)l=mid;else hx=mid;
            }
            out.minR=std::min(out.minR,1/s.val(s.u,hx));
        }
        if(record && (n.z>=0)!=(b.n.z>=0) && std::abs(b.n.z-n.z)>1e-15) {
            double f=s.root(s.z,b.n.z,0,end);
            double r=1/s.val(s.u,f);
            V3 t=integral+s.integrals(b,f);
            V3 hit=rotZ(s.dir(f),t.x);
            out.hits.push_back({embed(hit,r,c.a),r,t.y,r>=isco(c.a)?shift(b,r):0});
        }
        integral+=s.integrals(b,end);
        b.u=u;b.du=du;b.n=n;b.dn=s.speed(end);
        out.steps++;
        out.minR=std::min(out.minR,1/u);
        out.drift=std::max(out.drift,std::max(std::abs(dot(n,n)-1),std::abs(du*du-b.potential(u))));
        if(record) {
            V3 d=rotZ(n,integral.x);
            out.pts.push_back({embed(d,1/u,c.a),d,1/u,integral.y,integral.z});
        }
        if(out.escape||out.captured)break;
    }
    out.exit=rotZ(b.n,integral.x);
    out.time=integral.y;out.arc=integral.z;
    return out;
}
} // namespace lc::gr
