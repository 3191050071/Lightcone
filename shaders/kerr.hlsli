#ifndef LIGHTCONE_KERR
#define LIGHTCONE_KERR
#include "base.hlsli"
// The GPU evolves four second-order variables: the direction vector with
// the frame-dragging term factored out, plus u=1/r. Mino parameter, M=1.
// The vector form stays regular even for a ray passing through a pole.
struct Orbit {
    float a,ell,q,e;            // spin, L/E, Carter/E^2, energy in camera units
    float4 coeff;              // u'', z'' coefficients
    float stepSize,edge;
};
struct Beam {
    float4 p,v;                // n.xyz, u and derivatives
    float phi,t;               // past azimuthal drag and positive delay
};
float3 latDir(float az,float el) {
    float u,v,c,s;
    sincos(el,v,u);sincos(az,s,c);
    return float3(c*u,s*u,v);
}
void launch(float2 film,out Orbit o,out Beam b,out float3 straight){
    float r=Camera.x,el=Camera.y,a=Camera.w;
    float st,ct,ca,sa;
    sincos(el,ct,st);sincos(Camera.z,sa,ca);
    float3 er=float3(ca*st,sa*st,ct);
    float3 ey=float3(-sa,ca,0);
    float3 ez=float3(-ca*ct,-sa*ct,st);
    float s=r*r+sq(a*ct);
    float delta=r*r-2*r+a*a;
    float inv=rsqrt(1+dot(film,film));
    float beta2=1-2*r/s;
    float lps=-(2*a*r*st/s+sqrt(delta)*film.x*inv)/beta2;
    float w=film.y*inv*sqrt(s/beta2);
    float l=st*lps;
    float q=w*w+ct*ct*(lps*lps-a*a);
    o.a=a;o.ell=l;o.q=q;o.e=sqrt(beta2);
    float d=a*a-l*l-q;
    o.coeff=float4(d,3*(q+sq(l-a)),-2*a*a*q,a*a);
    o.stepSize=Clock.y*rsqrt(4+q+l*l);
    o.edge=rcp(Disk.z+.008);
    b.p=float4(er,1/r);
    b.v=float4(ez*w-ey*lps,inv*sqrt(s*delta/beta2)/(r*r));
    b.phi=0;b.t=0;
    straight=(-er+ey*film.x+ez*film.y)*inv;
}
float4 accel(float4 p,float4 c){
    float t=c.x-2*c.w*p.z*p.z;
    return p*float4(t-c.w,t-c.w,t,c.x+p.w*(c.y+c.z*p.w));
}
// Separate radial azimuthal drift and coordinate time. All units M.
float2 rates(Orbit o,float4 p) {
    float u=max(.0005,p.w);
    float aa=sq(o.a), D=rcp(max(1e-6,1+u*(aa*u-2)));
    float f=-o.a*u*(2-o.a*o.ell*u)*D;
    float r=rcp(u);
    float t=r*r+aa*p.z*p.z + (2*r)*(1+o.a*(o.a-o.ell)*u*u)*D;
    return float2(f,t);
}
float4 hermite(float4 p,float4 v,float4 p1,float4 v1,float h,float f) {
    float g=1-f;
    return lerp(p,p1,f*f*(3-2*f))+h*f*g*(g*v-f*v1);
}
// Fourth order Runge-Kutta-Nystrom, three evaluations of the curvature.
// Four-point Gauss-Legendre integration for the time and drag along a
// cubic Hermite reconstruction. dt/dtau grows as u^(-2) at the sky sphere.
float march(inout Beam b,Orbit o,float shell,out float stepLen){
    float4 p=b.p,v=b.v;
    float h=min(o.stepSize,.375*max(p.w,shell==0?.017:shell)/max(abs(v.w),1e-5));
    if(v.w>0) h=min(h,.35*(rcp(Disk.z)-p.w)/max(v.w,.00001));
    float h2=h*h;
    float4 f0=accel(p,o.coeff);
    float4 mid=p+(.5*h)*v+(.125*h2)*f0;
    float4 f1=accel(mid,o.coeff);
    float4 f2=accel(p+h*v+.5*h2*f1,o.coeff);
    float4 finish=p+h*v+(h2/6.)*(f0+2*f1);
    float4 vel=v+(h/6.)*(f0+4*f1+f2);
    float end=finish.w>o.edge?-1:(finish.w<shell?1:0);
    [branch]if(end!=0) {
        float q=end<0?o.edge:shell;
        float f=saturate((q-p.w)/(finish.w-p.w));
        float4 test=hermite(p,v,finish,vel,h,f);
        f=saturate(f-(test.w-q)/(h*lerp(v.w,vel.w,f)));
        finish=hermite(p,v,finish,vel,h,f);
        vel=lerp(v,vel,f);
        finish.w=q;
        h*=f;
    }
    float2 g1=rates(o,hermite(p,v,finish,vel,h,.0694318442))+rates(o,hermite(p,v,finish,vel,h,.9305681558));
    float2 g2=rates(o,hermite(p,v,finish,vel,h,.3300094782))+rates(o,hermite(p,v,finish,vel,h,.6699905218));
    float2 inc=(.1739274226*g1+.3260725774*g2)*h;
    b.phi+=inc.x;
    b.t+=inc.y;
    b.p=finish;b.v=vel;stepLen=h;
    return end;
}
#endif
