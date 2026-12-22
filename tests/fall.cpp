#include "descent.hpp"
#include <cstdio>
// Independent check by evolving the canonical momentum p_r and time T of
// the Painleve-Gullstrand Hamiltonian in affine parameter. The shader uses
// a second-order inverse radius equation, orbital angle and advanced time.
using namespace lc;
struct X {
    double r,p,T,phi;
    X operator+(X b)const{return {r+b.r,p+b.p,T+b.T,phi+b.phi};}
    X operator*(double d)const{return {d*r,d*p,d*T,d*phi};}
};
struct Result {bool clear;double sweep=0,dv=0;};
Result checkRay(double r,double mu,double hscale){
    double E=1+std::sqrt(2/r)*mu,L=r*std::sqrt(std::max(0.,1-mu*mu));
    X s{r,mu,0,0};
    auto rhs=[&](X a){
        double u=1/a.r,v=std::sqrt(2*u),f=1-2*u;
        return X{v*E+f*a.p,.5*u*v*E*a.p-u*u*a.p*a.p+u*u*u*L*L,-E+v*a.p,L*u*u};
    };
    auto step=[&](X s0,double h){
        auto a=rhs(s0),b=rhs(s0+a*(.5*h)),c=rhs(s0+b*(.5*h)),d=rhs(s0+c*h);
        return s0+(a+b*2+c*2+d)*(h/6);
    };
    if(E<=0)return {false};
    for(int i=0;i<50000;i++){
        X k=rhs(s);
        if((s.r<3&&k.r<=0)||s.p< -1.e4)return {false};
        double h=hscale*std::min({s.r/(std::abs(k.r)+.001),1./(k.phi+.0001),
                                (std::abs(s.p)+1)/(std::abs(k.p)+.001),s.r*std::sqrt(.5*s.r)/E});
        X end=step(s,h);
        if(end.r>=80){
            double lo=0,hi=h;
            for(int j=0;j<40;j++){
                double m=(lo+hi)*.5;
                if(step(s,m).r>=80)hi=m;else lo=m;
            }
            X at=step(s,hi);
            auto F=[](double x){double q=std::sqrt(.5*x);return x-4*q+4*std::log(1+q);};
            return {true,at.phi,F(r)-F(80)-at.T};
        }
        s=end;
    }
    throw std::runtime_error("Unfinished affine check");
}
int main(){
    try{
        LC_CHECK(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
        Graphics g;g.init();Renderer re(g);re.init();
        constexpr int w=320,h=1;
        auto target=g.target(w,h,rgba32);
        std::vector<double> angles,times;
        int tested=0,bad=0,miss=0,wrong=0,timeout=0,radial=0;
        double peakAngle=0,peakTime=0,peakConstraint=0,peakSlope=0,peakPitch=0;
        fall::Drop drop;
        for(double radius:{16.,10.,7.,6.,4.,3.01,3.,2.99,2.5,2.001,2.,1.999,1.8,1.2,.7,.32,.19,.12}){
            drop.pos=fall::depth(radius);
            double a=fall::shadow(radius),v=std::sqrt(2/radius);
            peakConstraint=std::max(peakConstraint,std::abs(radius*std::sin(a)-std::sqrt(27.)*(1-v*std::cos(a))));
            auto q=checkRay(radius,1.,.007);
            if(!q.clear||std::abs(q.dv)>3.e-8||std::abs(q.sweep)>1.e-10)radial++;
            double step=.000003*radius;
            auto derivative=[&](double r){return fall::ingoing(r)*std::sqrt(1.-2/80.);};
            double freq=(derivative(radius+step)-derivative(radius-step))/(fall::untilZero(radius-step)-fall::untilZero(radius+step));
            peakPitch=std::max(peakPitch,std::abs(freq-fall::pitch(radius)));
            auto d=drop.draw(2);d.back.y=2;d.clock.y=.14f;d.clock.z=0;d.update(w,h);
            auto field=[&](float flag){
                d.shift.w=flag;re.quad(target,re.fallShader.Get(),d);return g.read<F4>(target);
            };
            auto from=field(3),dest=field(4),integral=field(5);
            Frame frame(d.camera.z,d.camera.y);
            int captured=0;
            double worst=0;
            for(int i=0;i<w;i++){
                V3 look=unit(V3{from[i].x,from[i].y,from[i].z});
                double mu=look.x;
                auto ref=checkRay(d.camera.x,mu,.011);
                ++tested;
                if(ref.clear!=(mu>d.back.x)){bad++;continue;}
                if(ref.clear!=(dest[i].w>0)){miss++;continue;}
                if(!ref.clear){captured++;continue;}
                if(integral[i].w>=512)timeout++;
                V3 tangent=unit(look.y*frame.ey+look.z*frame.ez);
                V3 endpoint=std::cos(ref.sweep)*frame.er+std::sin(ref.sweep)*tangent;
                double alpha=angle(endpoint,{dest[i].x,dest[i].y,dest[i].z});
                double dt=std::abs(ref.dv-integral[i].y);
                if(!std::isfinite(alpha+dt))wrong++;
                worst=std::max(worst,alpha);
                angles.push_back(alpha);times.push_back(dt);
                if(i%40==23){
                    auto half=checkRay(d.camera.x,mu,.0055);
                    peakSlope=std::max(peakSlope,std::abs(half.dv-ref.dv));
                    peakAngle=std::max(peakAngle,std::abs(half.sweep-ref.sweep));
                }
                peakTime=std::max(peakTime,dt);
            }
            printf("r=%6.3f  shadow %11.7f deg  radial tone %9.4f Hz  dark %3d  max angle %.4g rad\n",radius,deg(a),440*fall::pitch(radius),captured,worst);fflush(stdout);
        }
        printf("%d affine traces. Analytic shadow disagreement %d  GPU disagreement %d  radial failures %d  nonfinite %d  timeouts %d\n",tested,bad,miss,radial,wrong,timeout);
        printf("Analytic shadow residual %.5g  reference half-step (subset) sweep %.5g rad  time %.5g M  signal ratio vs numerical derivative %.5g\n",peakConstraint,peakAngle,peakSlope,peakPitch);
        auto report=[&](const char* what,std::vector<double>& v){
            std::sort(v.begin(),v.end());printf("%zu escapes  %s  median %.5g  p99 %.5g  max %.5g\n",v.size(),what,v[v.size()/2],v[v.size()*99/100],v.back());
        };
        if(angles.empty())return 1;
        report("direction (rad)",angles);report("advanced time (M)",times);
        if(bad||miss||radial||wrong||timeout||peakConstraint>1.e-12||peakAngle>1.e-6||peakSlope>1.e-5||peakPitch>1.e-7
            ||angles[angles.size()*99/100]>.0004||peakTime>.05)return 1;
        printf("FALL_OK\n");return 0;
    }catch(const std::exception& e){printf("ERROR %s\n",e.what());return 1;}
}
