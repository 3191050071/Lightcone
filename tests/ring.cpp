#include "ring.hpp"
#include <cstdio>
#include <chrono>
using namespace lc;
int main(){
    int n=0,fail=0;
    double mSky=0,mTime=0,mTurn=0,mPeriod=0,eq=0,mMap=0,mMapT=0;
    auto t0=std::chrono::steady_clock::now();
    for(double a:{0.,.46,-.72,.72,.96,-.96}){
        gr::Camera cam{22,.18,0,a};
        for(int i=0;i<90;++i){
            ring::Critical c(cam,tau*i/90);
            ring::Column<> col;
            col.make(c);
            for(double p:{6.,7.25,8.5,14.,21.3,48.7,100.}){
                auto r=ring::solve(c,p);
                auto approx=col.map(p);
                mMap=std::max(mMap,angle(r.sky,approx.sky));
                mMapT=std::max(mMapT,std::abs(r.time-approx.time));
                if(p==6.){
                    auto check=gr::trace<14>(cam,c.axis*(c.slope*(1.+1.e-6)),false,.053);
                    mSky=std::max(mSky,angle(r.sky,check.exit));
                    mTime=std::max(mTime,std::abs(r.time-check.time));
                    mTurn=std::max(mTurn,std::abs(r.turnRadius-check.minR));
                }
                if(i==0&&a==0){
                    // Each additional period around a nonrotating photon
                    // sphere adds exactly 2*pi*sqrt(27) M in the limit.
                    auto s=ring::solve(c,p+tau/ring::ln10);
                    if(p>=14){
                        mPeriod=std::max(mPeriod,std::abs(s.time-r.time-tau*std::sqrt(27.)));
                        eq=std::max(eq,angle(s.sky,r.sky));
                    }
                }
                if(i==0||i==45)printf("a=%5.2f dir=%2d d=%6.2f phases=%12.8f t_BL=%15.9f min_r=%.9f display_err=%.3g rad\n",
                    a,i,p,r.periods,r.time,r.turnRadius,angle(r.sky,approx.sky));
                if(!std::isfinite(r.time+r.turnRadius+dot(r.sky,r.sky)+approx.time)||std::abs(norm(r.sky)-1.)>1.e-9||r.periods<=0)fail++;
                n++;
            }
        }
    }
    printf("%d samples. At delta=1e-6 max vs Taylor ODE: direction=%.6g rad T=%.5g M turning radius=%.5g M\n",n,mSky,mTime,mTurn);
    printf("Schwarzschild recurrence at delta<=1e-14: direction=%.6g rad T=%.6g M\n",eq,mPeriod);
    printf("Display model vs regularized integral (at tabulated azimuths): max %.6g rad time %.6g M\n",mMap,mMapT);
    if(mSky>2.e-6||mTime>8.e-6||mTurn>1.e-7||eq>5.e-10||mPeriod>1.e-8||mMap>.001||mMapT>.003)fail++;
    printf("Ring checks: %s, %.2f ms\n",fail?"FAIL":"PASS",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
    return fail?1:0;
}
