#pragma once
#include "kerr.hpp"
#include <stdexcept>

// The light-ring microscope. We do NOT tell binary64 to represent 1+10^-100.
// Instead the offset from the radial double root is an independent variable.
// This reference calculation and the fast display approximation share the
// geodesic constants, but not the observer-to-source propagation algorithm.
namespace lc::ring {
using gr::Beam;
using gr::Camera;
constexpr double first=6.,last=100.;
constexpr double ln10=2.302585092994045684;
// Eight-point Gauss-Legendre rule on (0,1).
template<class F> inline auto gauss(F&& fn,double l,double r) {
    static constexpr double p[]={.019855071751231884,.10166676129318663,.23723379504183550,.40828267875217510,
                                 .59171732124782490,.76276620495816450,.89833323870681336,.98014492824876812};
    static constexpr double w[]={.05061426814518813,.11119051722668724,.15685332293894364,.18134189168918099,
                                 .18134189168918099,.15685332293894364,.11119051722668724,.05061426814518813};
    const double d=r-l;
    auto result=fn(l+d*p[0])*w[0];
    for(int i=1;i<8;++i)result+=fn(l+d*p[i])*w[i];
    return result*d;
}
struct Critical {
    Camera cam;
    V2 axis;
    double slope;
    Critical(Camera c,double az):cam(c),axis(circle(az)),slope(gr::boundary(cam,axis)){}
    Beam at(double delta)const{return Beam(cam,axis*(slope*(1.+delta)));}
    // R(m(b),b) is zero at b=b_c. Its derivative does not need m'(b)
    // since dR/du at the minimum m is zero. Integrate the derivative; never
    // subtract two order-one floating-point numbers to recover the depth.
    double depth(double delta)const{
        auto integrand=[&](double x){
            auto b=at(x);
            double m=b.minimumU();
            const double r=cam.r,a=cam.a,ct=std::sin(cam.el),st=std::cos(cam.el);
            const double rho=slope*(1+x),inv=1./std::sqrt(1+rho*rho);
            double ds=slope*inv*inv*inv;
            double sigma=r*r+sq(ct*a);
            double dl=-std::sqrt(r*r-2*r+a*a)*axis.x*ds/sq(b.e);
            double dLambda=st*dl;
            double dq=2*(sigma*sq(axis.y/b.e)*rho*inv*ds+ct*ct*(b.lambda/st)*dl);
            double dd=-2*b.lambda*dLambda-dq,dk=dq+2*(b.lambda-a)*dLambda;
            return -m*m*(dd+m*(2*dk-a*a*m*dq));
        };
        return delta<=1.e-13?delta*integrand(0):gauss(integrand,0,delta);
    }
};
struct Radial {
    Beam ray;
    double m,A,B,C,depth,x0;
    // R(m-x)=-depth + A*x^2+B*x^3+C*x^4. A>0 for our range.
    explicit Radial(const Critical& c,double decades):ray(c.at(std::pow(10.,-decades))){
        m=ray.minimumU();
        C=-ray.a*ray.a*ray.q;
        B=-2*ray.k-4*m*C;
        A=ray.d+6*m*ray.k+6*m*m*C;
        depth=c.depth(std::pow(10.,-decades));
        if(!(depth>0&&A>0&&m>2*ray.u))throw std::runtime_error("Critical expansion outside its domain");
        x0=std::sqrt(depth/A);
        for(int i=0;i<5;++i)x0=std::sqrt(depth/(A+x0*(B+x0*C)));
        if(!(x0<.5*m))throw std::runtime_error("Impact angle too far from the critical curve");
    }
    double minRadius()const{return 1/(m-x0);}
    // Returns Mino time, azimuthal frame drag, radial part of BL time.
    V3 integrand(double u)const{return {1.,ray.drag(u),ray.clock(u,0.)};}
    V3 leg(double boundaryU)const{
        // x=x0*cosh(s) removes the exact square-root singularity. Divide
        // out x²-x0² algebraically to keep the integral regular at s=0.
        auto inner=[&](double s){
            const double x=x0*std::cosh(s);
            double f=A+B*(x+sq(x0)/(x+x0))+C*(x*x+x0*x0);
            return integrand(m-x)/std::sqrt(f);
        };
        double end=std::acosh(m*.5/x0),start=std::max(0.,end-35.);
        V3 result=integrand(m)*(start/std::sqrt(A));
        int n=1+int((end-start)*1.52);
        for(int j=0;j<n;++j)result+=gauss(inner,mix(start,end,double(j)/n),mix(start,end,double(j+1)/n));
        // For distant endpoints use log u so that the integrand of t
        // remains slowly varying also when r is large.
        auto outer=[&](double l){
            double u=.5*m*std::exp(-l),x=m-u;
            return integrand(u)*(u/std::sqrt((A+x*(B+x*C))*x*x-depth));
        };
        const double limit=std::log(.5*m/boundaryU);
        n=1+int(2.4*limit);
        for(int j=0;j<n;++j)result+=gauss(outer,limit*j/n,limit*(j+1)/n);
        return result;
    }
    V3 integrals()const{return leg(ray.u)+leg(1./gr::farRadius);}
};
inline double polarPeriod(const Beam& b) {
    double aa=b.a*b.a;
    double z2=2*b.q/(std::sqrt(sq(b.d)+4*aa*b.q)-b.d);
    auto f=[&](double u){return 1./std::sqrt(-b.d+aa*z2*(1.+sq(std::sin(u))));};
    return 4*(gauss(f,0,pi/4)+gauss(f,pi/4,pi/2));
}
// Evolve only the angular vector; the radial double-root instability cannot
// amplify rounding errors in this bounded system. Integrate a² z² separately.
template<int Order=12>
inline double advance(Beam& b,double h){
    b.u=b.du=0;
    gr::Step<Order> step;
    step.build(b,h);
    b.n=step.dir(1.);b.dn=step.speed(1.);
    return sq(b.a)*h*gauss([&](double t){return sq(step.val(step.z,t));},0.,1.);
}
struct Sample {
    V3 sky;
    double decades,periods,time,turnRadius,mino,drag;
};
inline Sample solve(const Critical& c,double decades){
    Radial r(c,decades);
    auto q=r.integrals();
    auto b=r.ray;
    double periods=q.x/polarPeriod(b);
    int n=int(std::ceil(periods*64));
    double t=0;
    for(int j=0;j<n;j++)t+=advance(b,q.x/n);
    return {rotZ(b.n,q.y),decades,periods,t+q.z,r.minRadius(),q.x,q.y};
}
// A compact display map. One polar period plus the secular rotation gives
// an arbitrary number of periods. Very close to the double root the affine
// relation in log(offset) converges with exponentially small corrections.
// The probe above does NOT use this large-deflection approximation.
struct Coeff {
    double cycles,cyclesPerDecade,rotation,rotationPerDecade;
    double time,timePerDecade;
};
template<int N=128> struct Column {
    Coeff c;
    std::array<V3,N+1> path;
    std::array<double,N+1> residual;
    void make(const Critical& ray){
        constexpr double anchor=24;
        Radial r(ray,anchor);
        V3 q=r.integrals();
        auto b=r.ray;
        double period=polarPeriod(b),dt=0;
        for(int i=0;i<=N;i++){
            path[i]=b.n;
            residual[i]=dt;
            if(i<N)dt+=advance<10>(b,period/N);
        }
        double twist=std::atan2(cross(path[0],path[N]).z,dot(path[0],path[N])-path[0].z*path[N].z);
        for(int i=0;i<=N;i++){
            double f=double(i)/N;
            path[i]=rotZ(path[i],-twist*f);
            residual[i]-=dt*f;
        }
        double g=ln10/std::sqrt(r.A);
        double dg=g/period,g0=q.x/period-anchor*dg;
        double dr=g*r.ray.drag(r.m)+twist*dg;
        double dtLog=g*r.ray.clock(r.m,0.)+dt*dg;
        c={g0,dg,q.y+twist*q.x/period-anchor*dr,dr,q.z+dt*q.x/period-anchor*dtLog,dtLog};
    }
    Sample map(double level)const{
        double alpha=c.cycles+c.cyclesPerDecade*level,x=fract(alpha)*N;
        int j=clamp(int(x),0,N-1);double f=x-j;
        V3 v=unit(mix(path[j],path[j+1],f));
        V3 sky=rotZ(v,c.rotation+c.rotationPerDecade*level);
        double t=c.time+c.timePerDecade*level+mix(residual[j],residual[j+1],f);
        return {sky,level,alpha,t,0,0,0};
    }
};
} // namespace lc::ring

