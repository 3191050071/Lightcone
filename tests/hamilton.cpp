// Blind cross-check in different variables, with a different clock and
// integrator. No radial potential, Carter constant, or Mino time is used in
// the reference. Differentiate the inverse metric with dual numbers and
// evolve the 8 canonical variables in affine parameter.
#include "shoot.hpp"
#include <cstdio>
#include <random>
#include <stdexcept>
using namespace lc;
namespace independent {
struct Dual {
    double v,r,s;
    Dual(double x=0,double y=0,double z=0):v(x),r(y),s(z){}
};
Dual operator+(Dual a,Dual b){return {a.v+b.v,a.r+b.r,a.s+b.s};}
Dual operator-(Dual a,Dual b){return {a.v-b.v,a.r-b.r,a.s-b.s};}
Dual operator-(Dual a){return {-a.v,-a.r,-a.s};}
Dual operator*(Dual a,Dual b){return {a.v*b.v,a.r*b.v+a.v*b.r,a.s*b.v+a.v*b.s};}
Dual operator/(Dual a,Dual b){
    double d=a.v/b.v;
    return {d,(a.r-d*b.r)/b.v,(a.s-d*b.s)/b.v};
}
struct Metric {
    Dual tt,tp,pp,rr,ss;
    Metric(double r,double theta,double spin){
        Dual radial{r,1},ct{std::cos(theta),0,-std::sin(theta)},st{std::sin(theta),0,std::cos(theta)};
        Dual a{spin},rho2=radial*radial+a*a*ct*ct;
        Dual delta=radial*radial-2*radial+a*a;
        Dual f=2*radial/rho2;
        tt=f-1;
        tp=-a*f*st*st;
        pp=st*st*(radial*radial+a*a+a*a*f*st*st);
        rr=rho2/delta;
        ss=rho2;
    }
};
using Y=std::array<double,8>;
Y operator+(Y a,const Y& b){for(int i=0;i<8;i++)a[i]+=b[i];return a;}
Y operator-(Y a,const Y& b){for(int i=0;i<8;i++)a[i]-=b[i];return a;}
Y operator*(double d,Y a){for(auto& x:a)x*=d;return a;}
struct Flow {
    double spin;
    Y operator()(const Y& x,double* hamiltonian=nullptr) const {
        Metric g(x[1],x[2],spin);
        Dual det=g.tt*g.pp-g.tp*g.tp;
        auto kt=(g.pp*x[4]-g.tp*x[7])/det;
        auto kp=(g.tt*x[7]-g.tp*x[4])/det;
        auto kr=x[5]/g.rr,ks=x[6]/g.ss;
        auto H=.5*(x[4]*kt+x[5]*kr+x[6]*ks+x[7]*kp);
        if(hamiltonian)*hamiltonian=H.v;
        return {kt.v,kr.v,ks.v,kp.v,0.,-H.r,-H.s,0.};
    }
};
Y step(const Flow& f,const Y& y,double h,double* err=nullptr){
    // Dormand-Prince embedded 5(4).
    Y a=h*f(y);
    Y b=h*f(y+.2*a);
    Y c=h*f(y+(3./40)*a+(9./40)*b);
    Y d=h*f(y+(44./45)*a-(56./15)*b+(32./9)*c);
    Y e=h*f(y+(19372./6561)*a-(25360./2187)*b+(64448./6561)*c-(212./729)*d);
    Y g=h*f(y+(9017./3168)*a-(355./33)*b+(46732./5247)*c+(49./176)*d-(5103./18656)*e);
    auto z=y+(35./384)*a+(500./1113)*c+(125./192)*d-(2187./6784)*e+(11./84)*g;
    if(err){
        Y v=h*f(z);
        Y residual=(71./57600)*a-(71./16695)*c+(71./1920)*d-(17253./339200)*e+(22./525)*g-(1./40)*v;
        *err=0;
        for(int k=0;k<8;k++){
            double scale=1.+(k==0||k==3?0:std::abs(z[k]));
            *err=std::max(*err,std::abs(residual[k])/scale);
        }
    }
    return z;
}
struct Result{V3 n;double travel,drift;bool escape;};
Result integrate(gr::Camera c,V2 screen,double tolerance=4.e-14){
    double theta=pi*.5-c.el;
    Metric g(c.r,theta,c.a);
    double normal=std::hypot(1.,std::hypot(screen.x,screen.y));
    double vp=screen.x/normal/std::sqrt(g.pp.v-g.tp.v*g.tp.v/g.tt.v);
    double vt=-1/std::sqrt(-g.tt.v)-g.tp.v*vp/g.tt.v;
    double pr=-std::sqrt(g.rr.v)/normal;
    double ps=-screen.y*std::sqrt(g.ss.v)/normal;
    Y y{0.,c.r,theta,c.az,g.tt.v*vt+g.tp.v*vp,pr,ps,g.tp.v*vt+g.pp.v*vp};
    auto f=Flow{c.a};
    const double lower=1+std::sqrt(1-c.a*c.a)+.008;
    double h=.021,maxH=0;
    for(int i=0;i<150000;i++){
        double error=0;
        auto z=step(f,y,h,&error);
        if(!std::isfinite(z[0]))throw std::runtime_error("nonfinite reference solution");
        if(error<tolerance){
            bool done=z[1]>=80.||z[1]<=lower;
            if(done){
                bool escaped=z[1]>=80.;
                double lo=0,hi=h;
                for(int j=0;j<42;j++){
                    double u=.5*(lo+hi);auto p=step(f,y,u);
                    if(escaped?p[1]>=80.:p[1]<=lower)hi=u;else lo=u;
                }
                z=step(f,y,.5*(lo+hi));
                V3 n={std::sin(z[2])*std::cos(z[3]),std::sin(z[2])*std::sin(z[3]),std::cos(z[2])};
                return {n,-z[0],maxH,escaped};
            }
            y=z;
            double H=0;f(y,&H);maxH=std::max(maxH,std::abs(H));
        }
        h*=clamp(.90*std::pow(tolerance/std::max(error,1.e-30),.2),.1,2.);
        h=std::min(2.6,h);
    }
    throw std::runtime_error("step limit on reference solution");
}
}
int main(){
    int tests=0,differ=0;
    double md=0,mt=0,dc=0,tc=0,drift=0;
    auto verify=[&](gr::Camera c,V2 v,bool detail=false){
        auto ray=gr::trace<14>(c,v,true,.066);
        auto alt=independent::integrate(c,v);
        if(alt.escape!=ray.escape||ray.captured==ray.escape)differ++;
        tests++;
        double err=angle(ray.exit,alt.n),dt=std::abs(ray.time-alt.travel);
        auto& w=detail?dc:md;
        auto& q=detail?tc:mt;
        if(detail)printf("  T=%14.9f M  angular delta=%.4g rad  time delta=%.4g M\n",ray.time,err,dt);
        w=std::max(w,err);q=std::max(q,dt);
        drift=std::max(drift,alt.drift);
    };
    std::mt19937_64 rng(475021);
    auto u=[&](){return std::generate_canonical<double,53>(rng);};
    for(int i=0;i<240;i++){
        gr::Camera c{7+53*u(),1.52*(2*u()-1.),6.28*u(),.98*(2*u()-1.)};
        V2 v=circle(tau*u())*((.5+10*u())/c.r);
        verify(c,v);
    }
    printf("Random observer rays against affine Hamiltonian flow: %d\n",tests);
    printf("max direction %.5g rad, max time %.5g M, reference max |H| %.5g\n",md,mt,drift);
    for(double a:{0.,.32,.72,.92,-.72}){
        gr::Camera cam{22,.18,0,a};
        gr::Lens system;
        system.build(cam);
        auto paths=system.images(gr::beacon(cam,{.18,.084}),4);
        printf("Four arrivals at a=%+.2f\n",a);
        for(auto& p:paths)verify(cam,p.ray.screen,true);
        if(paths.size()!=4)return 1;
    }
    printf("20 multiple images: max direction %.5g rad, max time %.5g M. Total disagreements: %d / %d\n",dc,tc,differ,tests);
    if(differ||md>1.e-6||mt>3.e-6||dc>1.e-5||tc>.0001)return 1;
    printf("HAMILTON_OK\n");
    return 0;
}

