#ifndef LIGHTCONE_MATTER
#define LIGHTCONE_MATTER
#include "kerr.hlsli"
struct Emission {
    float3 rgb;
    float through;
    float maxG;
    float order;
};
// Relative azimuth of the local field. Angular velocity agrees with a
// prograde-in-phi equatorial circular geodesic. Two shear intervals overlap
// and renew to keep the pattern bounded, rather than wrapping the entire disk.
float4 fireField(float r,float phi,float t,float omega,float lod) {
    float y=log2(r)*.154+.045;
    float x=phi/TAU;
    float dur=65.;
    float phase=frac(t/dur);
    float p1=phase-.5;
    float p2=frac(phase+.5)-.5;
    float pivot=.039*t;
    float bias=x-pivot/TAU;
    float shift=(omega-.039)*dur/TAU;
    float2 uv=float2(bias-p1*shift,y-.004*p1);
    float2 uv2=float2(bias-p2*shift+.437,y-.004*p2+.043);
    float4 n=diskMap.SampleLevel(repeatTrilinear,uv,lod);
    float4 m=diskMap.SampleLevel(repeatTrilinear,uv2,lod);
    float f=smoothstep(.07,.43,abs(p1));
    return .5+(lerp(n,m,f)-.5)*rsqrt(sq(1-f)+f*f);
}
float3 glowing(float x) {
    // False-colour HDR palette for an unresolved, optically thin gas sheet.
    float3 ember=float3(1.0,.085,.011);
    float3 copper=float3(1,.38,.103);
    float3 silk=float3(1,.739,.454);
    float3 blue=float3(.51,.715,1);
    float3 c=lerp(ember,copper,smoothstep(.06,.54,x));
    c=lerp(c,silk,smoothstep(.43,.93,x));
    c=lerp(c,blue,smoothstep(.91,1.47,x));
    return c;
}
float gasShift(Orbit o,float r) {
    float p=r*sqrt(r);
    return sqrt(max(.0001,1-3/r+2*o.a/p))/max(.01,(1+(o.a-o.ell)/p)*o.e);
}
float3 spectrum(float v) {
    float3 blue=float3(.17,.72,1.);
    float3 red=float3(1.,.072,.018);
    return lerp(lerp(red,float3(1,.68,.23),smoothstep(.32,.99,v)),blue,smoothstep(.99,1.25,v));
}
void deposit(inout Emission e,Orbit o,float4 p,float phi,float elapsed,float weight,float lod,float skin) {
    float r=rcp(max(.00001,p.w));
    float inner=Disk.x,outer=Disk.y;
    [branch]if(r<inner*.86 || r>outer || weight<.00003) return;
    float R=max(inner,r);
    float g=gasShift(o,R);
    float shift=lerp(1,g,Flags.y);
    float t=Clock.x-Flags.z*(elapsed-Camera.x);
    float omega=rcp(R*sqrt(R)+o.a);
    float theta=atan2(p.y,p.x)+phi;
    float4 matter=fireField(r,theta,t,omega,lod);
    float clump=exp2((matter.x-.53)*4.45+(matter.y-.50)*2.35);
    float wave=cos(theta*2.0+log2(r)*12.-t*.051+matter.w*1.95);
    float fine=exp2((matter.z-.5)*2.15+(matter.w-.5)*1.95);
    float heat=(.42+1.03*matter.y)*max(.1,1+.51*wave);
    float q=(R/inner);
    float radial=pow(abs(q),-2.22)*smoothstep(.894,1.145,r/inner)*(1-smoothstep(.637,1.0,r/outer));
    float temp=pow(abs(q),-.67)*(.95+.22*matter.r+.21*matter.g+.105*matter.z)*pow(abs(shift),.56)+Disk.w;
    float3 color=glowing(temp);
    float f=radial*clump*(.46+.54*fine)*heat;
    float intensity=3.8*f*pow(max(.04,shift),2.54);
    // This is a deliberately stylized transfer function. The optional
    // diagnostic mode uses the uncompressed g ratio for its colour.
    if(Flags.x==4) {
        color=spectrum(g);
        intensity=pow(max(radial,0),.38)*1.48*(.32+.68*sqrt(clump));
    }
    float opacity=weight*(.4+.6*min(2.2,clump))*smoothstep(.87,1,r/inner)*(1-smoothstep(.63,1,r/outer));
    float absorb=exp2(-opacity*.82*Clock.z);
    float3 emitted=color*intensity*weight*Clock.z;
    e.rgb+=e.through*emitted*(.46+.54*absorb);
    e.through*=absorb;
    e.maxG=max(g,e.maxG);
}
void integrateDisk(inout Emission e,Orbit o,Beam last,Beam b,float h,float lod) {
    float z0=last.p.z,z1=b.p.z;
    float low=min(z0,z1),hi=max(z0,z1);
    float u0=last.p.w,u1=b.p.w;
    if(low>.15 || hi<-.15 || min(u0,u1)>1.17/Disk.x || max(u0,u1)<1/Disk.y)return;
    // Locate the luminous sheet by a cubic Hermite crossing with a Newton
    // correction. This preserves details much smaller than a tracing step.
    [branch]if((z0<0)!=(z1<0)){
        float q=saturate(z0/(z0-z1));
        float4 p=hermite(last.p,last.v,b.p,b.v,h,q);
        float dz=lerp(last.v.z,b.v.z,q);
        q=saturate(q-p.z/(h*dz));
        p=hermite(last.p,last.v,b.p,b.v,h,q);
        float inc=abs(p.w*dz);
        float weight=min(1.,inc*126.)*lerp(1.65,.84,sqrt(saturate(inc)));
        float ang=lerp(last.phi,b.phi,q);
        float time=lerp(last.t,b.t,q);
        deposit(e,o,p,ang,time,weight,lod,1.);
        e.order+=1;
    }
    // Surrounding, optically thin material. Integrate an approximate
    // Gaussian transverse profile analytically along each short segment.
    [branch]if(Fx.y>0){
        float slope=abs(z0-z1);
        float loc=saturate(.5-(z0+z1)*.5*(z1-z0)/(.0014+sq(z0-z1)));
        float4 m=hermite(last.p,last.v,b.p,b.v,h,loc);
        float a=z0*27,b1=z1*27;
        float proj=abs(b1-a);
        float w=proj<.006?rsqrt(1+a*a)/(1+a*a):abs(a*rsqrt(1+a*a)-b1*rsqrt(1+b1*b1))/proj;
        float energy=min(2.,h*rcp(max(m.w,.02))*w*2.45)*Fx.y;
        float ang=lerp(last.phi,b.phi,loc)+m.z*1.84+.18;
        float time=lerp(last.t,b.t,loc);
        deposit(e,o,m,ang,time,energy,lod+1,0.);
    }
}
#endif
