#include "base.hlsli"
// Cylindrical turbulent field. x and y are periodic in longitude and log r
// (with a gutter at the radial edges). The four channels carry independent
// opacities, granulation, long shear streaks and small vortices.
float3 cyl(float u,float v,float sc1,float sc2){
    return float3(sc1*cos(u),sc1*sin(u),v*sc2);
}
float4 diskAtlas(Pixel p):SV_Target {
    float a=p.uv.x*TAU;
    float y=p.uv.y;
    float swirl=a+y*3.5;
    float4 f0=n3(cyl(swirl,y,2.8,20));
    float4 f1=n3(cyl(swirl+y*1.5,y,6.2,46)+f0.zwx*.96);
    float d=y+.0060*f0.z+.0049*f1.w;
    float ph=a+d*8.3+.105*f1.y+.15*f0.y;
    float4 f2=n3(cyl(ph,d,12.0,92));
    float4 f3=n3(cyl(ph+.04*f2.w,d,22,230)+f2.xyw*.8);
    d+=.0019*f2.x+.0009*f3.y;
    float4 f4=n3(cyl(ph,d,37,480)+f3.ywx*.9);
    float4 f5=n3(cyl(ph+.007*f3.y,d+.00066*f4.z,79,940));
    float4 f6=n3(cyl(ph,d,144,1590)+.4*f5.xyy);
    float4 f7=n3(cyl(ph,d,342,2588)+f5.yzw*.5);
    float4 eddy=(.59*f0+.58*f1+.53*f2+.51*f3+.44*f4+.39*f5+.27*f6+.23*f7);
    float4 streak=n3(cyl(.0+a+d*3.2,d,4.8,382))*.74
                  +n3(cyl(a+.06*f2.y,d,8,778))*.52
                  +n3(cyl(a,d+.00036*f4.x,22,1440))*.42
                  +n3(cyl(a,d,44,2040))*.32;
    float dense=.5+.285*(.98*eddy.r+.41*streak.r+.12*eddy.g);
    float clump=.5+.266*(eddy.g+.38*f0.b+.44*f1.r);
    float vein=.5+.27*streak.b+.15*eddy.b;
    float vor=.5+.3*(.69*eddy.w+.37*(f4.y+f5.y+f6.y+f7.y));
    return saturate(float4(dense,clump,vein,vor));
}
Texture2D<uint> milkyWay:register(t6);
float4 skyAtlas(Pixel p):SV_Target {
    uint v=milkyWay.Load(int3(int2(p.pos.xy),0));
    float a=(exp2(float(v&255)/17.)-1.)/32768.;
    float r=.4+.08*((v>>8)&15);
    float b=.4+.08*((v>>12)&15);
    return float4(max(0.,a*float3(r,3-r-b,b)),1);
}

// A second representation for when a pixel contains many star cells.
// A compact flux texture can be anisotropically filtered across that
// elongated angular footprint. Fine normal views keep discrete PSFs.
Texture2D<uint4> tiles:register(t7);
float4 pointAtlas(Pixel p):SV_Target {
    float2 g=p.uv*float2(1024,512);
    float2 f=frac(g);
    int2 cell=int2(g);
    int2 sg=int2(f.x<.5?-1:1,f.y<.5?-1:1);
    float3 c=0;
    [unroll]for(int j=0;j<4;j++){
        int2 offset=sg*int2(j&1,(j>>1)&1);
        uint4 peaks=tiles.Load(int3((cell+offset)&int2(1023,511),0));
        [unroll]for(int k=0;k<4;k++){
            uint v=peaks[k];
            float2 q=2*(offset+float2(v&255,(v>>8)&255)/255.-f);
            float power=(exp2(((v>>16)&255)/21.8)-1.)/300.;
            float tint=(v>>24)/255.*2-1;
            float3 li=lerp(float3(.43,.63,1.),float3(1.38,.69,.31),saturate(.23+.91*tint));
            c+=li*pow(abs(power),1.57)*exp2(-4.3*dot(q,q));
        }
    }
    return float4(c,1.);
}
