#ifndef LIGHTCONE_STARS
#define LIGHTCONE_STARS
// Differential star imaging. Reconstruct a point spread function in local
// *screen* space, so a grid of large painted stars doesn't stretch into arcs.
// The diffuse sky radiance is filtered independently.
Texture2D<uint4> peaks:register(t7);
float2 galactic(float3 n){
    n.xy=turn(n.xy,PI-.66);
    n.xz=turn(n.xz,-.085);
    n.yz=turn(n.yz,-.59);
    float2 uv=uvEq(n);
    return float2(1-uv.x,uv.y);
}
float3 stars(float2 uv,float2 dx,float2 dy){
    float2 grid=float2(1024,512);
    float2 g=uv*grid;
    dx*=grid;dy*=grid;
    float det=dx.x*dy.y-dx.y*dy.x;
    float footprint=max(length(dx),length(dy));
    float3 color=0;
    [branch]if(abs(det)>.0000001&&footprint<1.25){
    float2 uvx=float2(dy.y,-dy.x)/det;
    float2 uvy=float2(-dx.y,dx.x)/det;
    float2 f=frac(g);
    int2 cell=int2(g);
    int2 sg=int2(f.x<.5?-1:1,f.y<.5?-1:1);
    float area=sq(Lens.x*2/View.y*512/PI)/max(.065,cos((uv.y-.5)*PI));
    float amp=clamp(area/abs(det),.01,22);
    float radius=clamp(View.y/1300.,.72,1.75);
    float bright=pow(amp,.64);
    float2 ext=2.5*radius*float2(length(float2(dx.x,dy.x)),length(float2(dx.y,dy.y)));
    [loop]for(int j=0;j<4;j++){
        int2 offset=sg*int2(j&1,(j>>1)&1);
        if(any(abs(.5+float2(offset)-f)>.5+ext))continue;
        int2 address=(cell+offset)&int2(1023,511);
        uint4 p=peaks.Load(int3(address,0));
        [unroll] for(int k=0;k<4;k++){
            uint v=p[k];if(v==0)break;
            float2 delta=offset+float2(v&255,(v>>8)&255)/255.-f;
            float2 local=float2(dot(uvx,delta),dot(uvy,delta));
            float r2=dot(local,local)/sq(radius);
            if(r2>13.)continue;
            float lum=(exp2(((v>>16)&255)/21.8)-1.)/300.;
            float tint=(v>>24)/255.*2-1;
            float3 cool=float3(.87,.91,1)+min(0.,tint)*float3(1.04,.46,0);
            float3 li=lerp(max(.12,cool),float3(1.22,.5,.16),saturate(tint*1.38));
            float sp=exp2(-r2*lerp(2.55,.94,saturate(sqrt(lum)*.93)));
            sp+=.041*exp2(-r2*.32)*saturate(lum*2);
            color+=li*sp*lum;
        }
    }
    color*=bright*1.68*(1-smoothstep(.65,1.25,footprint));
    }
    return color;
}
float3 galaxy(float3 n){
    float2 uv=galactic(n);
    float2 dx=ddx(uv),dy=ddy(uv);
    dx.x-=round(dx.x);dy.x-=round(dy.x);
    float2 dim=float2(4096,2048);
    float lod=.5*log2(max(.000001,max(dot(dx*dim,dx*dim),dot(dy*dim,dy*dim))));
    lod=clamp(lod-.37,0,6);
    float3 diff=galaxies.SampleLevel(repeatTrilinear,uv,lod).rgb;
    float lum=dot(diff,1./3.);
    diff=max(0.,lerp(lum.xxx,diff,1.55));
    diff*=float3(.56,.735,.98);
    diff*=.30+.90*smoothstep(.014,.39,lum);
    return diff+stars(uv,dx,dy);
}
#endif
