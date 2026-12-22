#include "base.hlsli"
float3 sm(float2 uv,float l) {
    float2 off=exp2(l)*.71/View.xy;
    float3 sum=history.SampleLevel(clampTrilinear,uv+off,l).rgb;
    sum+=history.SampleLevel(clampTrilinear,uv-off,l).rgb;
    off.x=-off.x;
    sum+=history.SampleLevel(clampTrilinear,uv+off,l).rgb;
    sum+=history.SampleLevel(clampTrilinear,uv-off,l).rgb;
    return .25*sum;
}
float3 aces(float3 c){
    return saturate(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14));
}
float3 sRGB(float3 c){return max(0,lerp(12.92*c,1.055*pow(max(0,c),1/2.4)-.055,step(.0031308,c)));}
float4 present(Pixel i):SV_Target {
    float2 uv=i.uv;
    float l=clamp(log2(View.y/900),-.65,2);
    float3 raw=history.SampleLevel(clampTrilinear,uv,0).rgb;
    float3 local=sm(uv,1.+l);
    float3 haze=.19*local+.22*sm(uv,2.1+l)+.21*sm(uv,3.4+l)+.20*sm(uv,4.75+l)
                  +.13*sm(uv,5.9+l)+.05*sm(uv,7.3+l);
    float3 c=raw+Clock.w*haze*float3(1,.88,.79);
    c*=exp2(Lens.w);
    float2 edge=uv*2-1;
    if(Flags.x!=6 && Flags.x!=3)c*=max(.10,1-.21*dot(edge,edge));
    if(Flags.x!=3 && Flags.x!=6){
        c=aces(c);
        c=sRGB(c);
    }else{c=sRGB(c);}
    c=c*float3(.986,.99,.999)+float3(.003,.006,.012);
    c+=(hash12(i.pos.xy)-.5)*.006;
    return float4(c,1);
}
