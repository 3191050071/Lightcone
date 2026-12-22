#ifndef LIGHTCONE_BASE
#define LIGHTCONE_BASE
static const float PI=3.141592654;
static const float TAU=6.283185307;
cbuffer Scene : register(b0) {
    float4 Camera;    // r, elevation, azimuth, spin
    float4 Lens;      // tan(fovY/2), roll, aspect, exposure stops
    float4 Clock;     // t, step angle, emission weight, bloom
    float4 View;      // width, height, subpixel jitter in pixels
    float4 Disk;      // ISCO, outer edge, horizon, temperature offset
    float4 Flags;     // style, shift contrast, clock weight, temporal history weight
    float4 Shift;     // center offset XY (tan), split ratio, debug
    float4 Back;      // photo angular half width, photo aspect, lambda rotation, dim
    float4 Screen;    // output resolution, viewport origin
    float4 Source;    // fixed lamp position on celestial sphere, w intensity
    float4 Fx;        // view flattening, corona, direction field, misc
    float4 Display;   // selective dimming etc
};
struct Pixel{float4 pos:SV_Position;float2 uv:TEXCOORD0;};
Pixel VS(uint vid:SV_VertexID) {
    Pixel o;
    float2 q = float2((vid<<1)&2,vid&2);
    o.uv=q;
    o.pos=float4(2*q.x-1,1-2*q.y,0,1);
    return o;
}
float sq(float a){return a*a;}
float2 turn(float2 x,float a) {
    float s,c;sincos(a,s,c);
    return float2(c*x.x-s*x.y,s*x.x+c*x.y);
}
float hash12(float2 p) {
    float3 p3=frac(float3(p.xyx)*float3(.1031,.1030,.0973));
    p3+=dot(p3,p3.yzx+33.33);
    return frac((p3.x+p3.y)*p3.z);
}
Texture3D<float4> randomVol:register(t0);
Texture2D<float4> diskMap:register(t1);
Texture2D<float4> galaxies:register(t2);
Texture2D<float4> image:register(t3);
Texture2D<float4> history:register(t4);
Texture2D<float4> shine:register(t5);
SamplerState repeatTrilinear:register(s0);
SamplerState clampTrilinear:register(s1);
float4 n3(float3 p) {
    float3 f=frac(p);f=f*f*(3-2*f);
    return randomVol.SampleLevel(repeatTrilinear,(floor(p)+f+.5)/128.,0)*2-1;
}
float4 dNoise(float3 p){return randomVol.SampleLevel(repeatTrilinear,p/128.,0)*2-1;}
float3 spin3(float3 v) {return float3(dot(v,float3(0,.8,.6)),dot(v,float3(-.8,.36,-.48)),dot(v,float3(-.6,-.48,.64)));}
float3 eq(float2 uv){
    float a=(uv.x-.5)*TAU,b=(.5-uv.y)*PI;
    return float3(cos(a)*cos(b),sin(a)*cos(b),sin(b));
}
float2 uvEq(float3 n){
    return float2(atan2(n.y,n.x)/TAU+.5,.5-asin(clamp(n.z,-1,1))/PI);
}
#endif
