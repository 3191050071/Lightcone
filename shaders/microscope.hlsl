#include "kerr.hlsli"
#include "stars.hlsli"
#include "post.hlsl"
// Rows 0 and 1 store secular phase coefficients and BL time. Remaining
// rows tabulate a single polar period in its co-rotating frame.
Texture2D<float4> polar:register(t9);
Texture2D<float4> sparks:register(t10);
SamplerState axial:register(s2);
float4 coefficients(int x,int y,float f) {
    return lerp(polar.Load(int3(x,y,0)),polar.Load(int3(x+1,y,0)),f);
}
float4 secular(int x,int y,float f){
    int n=int(Fx.z);
    float4 a=polar.Load(int3(x==0?n-1:x-1,y,0));
    float4 b=polar.Load(int3(x,y,0));
    float4 c=polar.Load(int3(x+1,y,0));
    float4 d=polar.Load(int3(x+2>n?1:x+2,y,0));
    return b+.5*f*((c-a)+f*((2*a-5*b+4*c-d)+f*((d-a)+3*(b-c))));
}
float4 lensed(float2 uv){
    float az=frac((uv.x-.5)*Display.w+Display.x);
    float level=(uv.y-.5)*Display.z+Display.y;
    float index=az*Fx.z;
    int i=min(int(index),int(Fx.z)-1);
    float f=index-i;
    float4 coeff=secular(i,0,f);
    float4 ref=secular(i,1,f);
    float cycle=frac(coeff.x+coeff.y*level);
    float ang=coeff.z+coeff.w*level;
    // Hardware bilinear weights have only a few fractional bits. Evaluate
    // this phase interpolation explicitly to avoid quantized star motion.
    float y=Fx.w*cycle;
    int row=2+int(y);
    float4 p=lerp(coefficients(i,row,f),coefficients(i,row+1,f),frac(y));
    float3 n=normalize(float3(turn(p.xy,ang),p.z));
    return float4(n,ref.x+ref.y*level+p.w);
}
float traceLine(float x,float width){
    return (1-smoothstep(.0,1.2*max(.0001,width),abs(frac(x+.5)-.5)))*(1-smoothstep(.18,.53,width));
}
float3 palette(float t){
    return .054+.72*pow(abs(.5+.5*cos(TAU*(float3(.06,.41,.63)+t))),float3(.94,.73,1.15));
}
float3 plate(float4 lens){
    float3 n=lens.xyz;
    float2 st=galactic(n);
    float2 dx=ddx(st),dy=ddy(st);
    dx.x-=round(dx.x);dy.x-=round(dy.x);
    float sc=Flags.y>0?.52:.94;
    float3 fog=galaxies.SampleGrad(axial,st,sc*dx,sc*dy).rgb;
    float3 pts=sparks.SampleGrad(axial,st,sc*dx,sc*dy).rgb;
    float y=dot(fog,1./3.);
    float3 sky=max(.0,lerp(y.xxx,fog,1.77))*float3(.66,.82,1.)*(1.+1.49*smoothstep(.053,.4,y));
    sky+=pts*1.06;
    float3 rgb;
    if(Fx.x==1){
        float2 uv=(uvEq(n)-.5)*float2(24.,12.);
        float2 fw=max(fwidth(uv),.00001);
        float hor=traceLine(uv.x,fw.x),vert=traceLine(uv.y,fw.y);
        float equator=1-smoothstep(0.,max(fwidth(n.z)*1.2,.0008),abs(n.z));
        float meridian=1-smoothstep(0.,max(fw.x,.001),abs(uv.x));
        float3 net=lerp(float3(.089,.26,.5),float3(.23,.66,.95),.5+.5*n.z);
        float3 dots=saturate(hor*vert)*.97;
        rgb=sky*.36+net*(.04+.54*max(hor,vert))+.7*dots+float3(1.6,.36,.042)*(equator+meridian);
    }else if(Fx.x==2){
        // One fine line every 10 M in travel time. The contour values
        // are computed from the same quadrature as the selected point.
        float v=lens.w*.1;
        float fw=max(.0001,fwidth(v));
        float contour=traceLine(v,fw*.76);
        float bold=traceLine(v*.2,fw*.29);
        rgb=palette(.14+v/16)*(.54+.12*sin(v*TAU));
        rgb+=float3(.15,.22,.26)*contour+bold*float3(.68,.71,.78);
        rgb=lerp(rgb,rgb*.87+.13*sky,.54);
    }else{
        rgb=sky*lerp(float3(.73,.99,1.36),float3(1.45,1.15,.85),smoothstep(.02,.97,sky.r));
    }
    return aces(rgb*exp2(Lens.w));
}
float4 unravel(Pixel input):SV_Target {
    float2 u=input.uv;
    float4 lens=lensed(u);
    if(Shift.w==1)return lens;
    float3 shade=plate(lens);
    if(Flags.y>0){
        float2 d=.24/View.xy;
        shade=plate(lensed(u+d.xy))+plate(lensed(u-d.xy));
        shade+=plate(lensed(u+float2(-d.x,d.y)))+plate(lensed(u+float2(d.x,-d.y)));
        shade*=.25;
    }
    float3 outColor=sRGB(shade)+.004*(hash12(input.pos.xy)-.5);
    return float4(outColor,1);
}

