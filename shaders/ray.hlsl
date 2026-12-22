#include "matter.hlsli"
#include "stars.hlsli"
#include "film.hlsli"
float3 background(float3 n,float3 straight,float2 pixel,float totalTime){
    float2 uv=uvEq(n);
    float3 env=galaxy(n);
    if(Flags.x==2){
        float2 g=(uv-.5)*float2(24,12);
        float2 dist=abs(frac(g+.5)-.5);
        float2 fw=clamp(fwidth(g),.002,.21);
        float grid=max(1-smoothstep(0.,1.17,dist.x/fw.x),1-smoothstep(0.,1.17,dist.y/fw.y));
        float3 lines=lerp(float3(.08,.355,.56),float3(.65,.78,.92),.5+.5*n.z);
        float dotgrid=1-smoothstep(.0,2.4,length(dist/fw));
        float cells=frac((floor(g.x)+floor(g.y))*.5);
        env=env*.55+grid*lines*.68+dotgrid*lines*.75+.037*lines*cells;
        env+=float3(.86,.33,.055)*(1-smoothstep(.0001,min(.004,fwidth(n.z)*1.9),abs(n.z)));
    }
    if(Flags.x==3){
        float3 er=latDir(Camera.z,Camera.y);
        float3 ey=latDir(Camera.z+PI*.5,0);
        float3 ez=cross(er,ey);
        float u=dot(n,ey),v=dot(n,ez),w=-dot(n,er);
        float2 q=turn(float2(u,-v),Back.z)*.5/(Back.x*max(w,1e-5))*float2(1,Back.y)+.5;
        float2 p=q*2-1;
        float matt=1-smoothstep(.99,1.,max(abs(p.x),abs(p.y)));
        float3 pic=image.SampleGrad(clampTrilinear,q,ddx(q),ddy(q)).rgb;
        env=lerp(env,pic,matt*step(0.,w));
    }
    return env;
}
float4 cast(Pixel input):SV_Target {
    float2 screen=(input.uv+View.zw/View.xy)*2-1;
    float2 film=turn(screen*float2(Lens.z,-1)*Lens.x,Lens.y)+Shift.xy;
    Orbit o;Beam b;float3 straight;
    launch(film,o,b,straight);
    float shell=Fx.z>0?1./80.:0.;
    Emission e;
    e.rgb=0;e.through=1;e.maxG=0;e.order=0;
    float lod=clamp(log2(1000./View.y)+log2(max(Lens.x,.01)/.28)+.04,0,2.);
    float end=0;
    int steps=0;
    bool layers=(Clock.z>0);
    bool noBend=Fx.x>.5 || (Shift.z>=0&&input.uv.x<Shift.z);
    [branch]if(!noBend){
        [loop]for(int i=0;i<512;i++){
            Beam prev=b;
            float h;
            end=march(b,o,shell,h);
            if(layers) integrateDisk(e,o,prev,b,h,lod);
            steps=i+1;
            if(end!=0)break;
        }
    }else{end=1;}
    float3 ray=noBend?straight:normalize(float3(turn(b.p.xy,b.phi),b.p.z));
    if(Shift.w==1) return float4(ray,end);
    if(Shift.w==2) return float4(b.t,o.ell,o.q,steps);
    if(Shift.w==3) return float4(e.rgb,e.through);
    float3 sky=background(ray,straight,screen,b.t);
    float3 color=e.rgb;
    if(end>0) color+=sky*e.through*Back.w;
    if(Fx.z>0&&Flags.x==1&&end>0){
        float dt=(b.t-Source.w)*1.55;
        float3 err=(ray-Source.xyz)*103.;
        // A finite pulse on the emitting shell. The surface of constant
        // arrival time is computed independently for every image pixel.
        color+=float3(1.,.72,.35)*87.*exp2(-dt*dt-dot(err,err))*
            e.through;
    }
    if(Flags.x==6){
        float3 projected=mediaPlane(ray,b.t,color);
        color=end>0?projected:0;
    }
    if(Flags.x==5){
        float t=max(b.t-Camera.x-80,0)*.04;
        color=(.59+.43*cos(5*t+float3(0,-1.9,-3.8)))*min(1.,.24*t+.045);
        color+=pow(abs(cos(t*TAU)),44.)*.09;
        if(end<=0)color=0;
    }
    if(Flags.w>0)color=lerp(color,history.Load(int3(int2(input.pos.xy),0)).rgb,Flags.w);
    return float4(min(max(color,0),1.e3),1);
}
