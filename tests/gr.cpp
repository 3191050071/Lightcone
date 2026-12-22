#include "kerr.hpp"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <random>
using namespace lc;
using namespace lc::gr;
int failed=0;
void check(bool p,const char* test){ if(!p){printf("FAIL %s\n",test);failed++;} }
int main(){
    auto t0=std::chrono::steady_clock::now();
    double mAngle=0,mRadial=0,mLambda=0,mKerr=0;
    for(double r:{6.,12.,25.,45.,70.}){
        Camera c{r,.25,1.23,0};
        for(int i=0;i<36;i++){
            double b=boundary(c,circle(i*tau/36));
            double alpha=std::asin(std::sqrt(27.*(1.-2./r))/r);
            mAngle=std::max(mAngle,std::abs(std::atan(b)-alpha));
        }
        auto w=trace(c,{0,0});
        double analytic=r-2.008+2*std::log((r-2)/.008);
        mRadial=std::max(mRadial,std::abs(w.time-analytic));
        check(w.captured&&w.arc<1e-6,"radial capture");
    }
    printf("Schwarzschild: max |angle - Synge| %.5g rad, radial |T-T0| %.5g M\n",mAngle,mRadial);
    check(mAngle<5e-14&&mRadial<1e-8,"Schwarzschild");
    for(double a:{-.998,-.97,-.60,-.25,.0,.05,.55,.90,.998}) {
        Camera c{28,0.,.25,a};
        for(double side:{1.,-1.}){
            double r=2*(1+std::cos((2./3)*std::acos(side*a)));
            double ell=a-side*std::pow(r,1.5);
            Beam crit(c,{side*boundary(c,{side,0}),0});
            mLambda=std::max(mLambda,std::abs(crit.lambda-ell));
            mKerr=std::max(mKerr,std::abs(1/crit.minimumU()-r));
        }
    }
    printf("Kerr equator: max |lambda-lambda0| %.5g M, |r_ph-r0| %.5g M\n",mLambda,mKerr);
    check(mLambda<1e-11&&mKerr<1e-11,"equatorial roots");
    int mistakes=0,sign=0,count=0;
    double mDrift=0,mTime=0,mExit=0,mInit=0;
    std::mt19937_64 rng(24142);
    auto u=[&](){return std::generate_canonical<double,52>(rng);};
    for(int i=0;i<1200;i++){
        Camera c{6.+56*u(),(2*u()-1)*pi*.5,tau*u(),(2*u()-1)*.998};
        V2 dir=circle(u()*tau);
        double b=boundary(c,dir);
        double f=(u()<.5?1:-1)*std::pow(10.,-6*u());
        V2 p=dir*(b*(1+f));
        Beam bm(c,p);
        auto w=trace(c,p,false);
        auto reference=trace<15>(c,p,false,.057);
        mInit=std::max(mInit,std::abs(sq(bm.du)-bm.potential(bm.u)));
        mDrift=std::max(mDrift,w.drift);
        mTime=std::max(mTime,std::abs(w.time-reference.time));
        mExit=std::max(mExit,angle(w.exit,reference.exit));
        mistakes+=w.captured==w.escape || w.escape!=(f>0);
        sign+=bm.scattered()!=(f>0);
        count++;
    }
    printf("%d randomized rays, impact offsets 1e-6 to 1. ODE misclass %d, polynomial misclass %d\n",count,mistakes,sign);
    printf("max |dU^2-R| initial %.4g, invariants %.4g, delta T %.4g, delta sky %.4g\n",mInit,mDrift,mTime,mExit);
    check(!mistakes&&!sign,"critical capture classification");
    check(mInit<1e-12&&mDrift<1e-9&&mTime<1.e-4&&mExit<1.e-5,"randomized convergence");
    Camera c{25,0,0,0};
    double b0=boundary(c,{1,0});
    double lastT=0,lastArc=0;
    for(int i=0;i<=11;i++){
        auto ray=trace<14>(c,{b0*(1+std::pow(10.,-i)),0});
        printf("critical +1e-%d   r_min=%.9f turns=%.6f t=%.5f dT/dphi=%.8f drift=%.2g\n",
            i,ray.minR,ray.turns(),ray.time,(ray.time-lastT)/(ray.arc-lastArc),ray.drift);
        if(i>=6)check(std::abs((ray.time-lastT)/(ray.arc-lastArc)-std::sqrt(27.))<.00004,"delay at photon sphere");
        check(ray.escape&&ray.arc>lastArc&&ray.time>lastT,"monotone approach");
        lastT=ray.time;lastArc=ray.arc;
    }
    printf("Physics checks: %s, %.2f ms\n",failed?"FAIL":"PASS",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
    return failed?1:0;
}
