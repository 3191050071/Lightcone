#ifndef LIGHTCONE_FILM
#define LIGHTCONE_FILM
#include "kerr.hlsli"
Texture2DArray<float4> movieFrames:register(t8);
float contour(float v,float px){return 1-smoothstep(-.5*px,.5*px,v);}
float stripe(float value,float w,float pix){return contour(abs(value)-w,pix);}
float bar(float2 p,float2 a,float2 b) {
    float2 q=p-a,h=b-a;
    return length(q-h*saturate(dot(q,h)/dot(h,h)));
}
float digit(float2 p,uint n,float scale) {
    if(abs(p.x)>.074||abs(p.y)>.115)return 0;
    // Conventional seven-segment order. Segments have rounded ends.
    const uint mask[10]={63,6,91,79,102,109,125,7,127,111};
    uint m=mask[n%10u];
    float a=abs(p.x);
    float h=1;
    if(m&1)h=min(h,bar(p,float2(-.035,-.088),float2(.035,-.088)));
    if(m&2)h=min(h,bar(p,float2(.043,-.078),float2(.043,-.012)));
    if(m&4)h=min(h,bar(p,float2(.043,.012),float2(.043,.078)));
    if(m&8)h=min(h,bar(p,float2(-.035,.088),float2(.035,.088)));
    if(m&16)h=min(h,bar(p,float2(-.043,.012),float2(-.043,.078)));
    if(m&32)h=min(h,bar(p,float2(-.043,-.078),float2(-.043,-.012)));
    if(m&64)h=min(h,bar(p,float2(-.035,0),float2(.035,0)));
    return contour(h-.0085,scale);
}
float3 chronoChart(float2 uv,float seconds,float pixel){
    float2 q=(uv-.5)*float2(1.77778,1);
    float phase=seconds*.1;
    float r=length(q);
    float a=frac(atan2(q.x,-q.y)/TAU);
    float glow=exp(-3.9*abs(r-.385));
    float3 ice=float3(.13,.79,1.);
    float3 gold=float3(1.,.49,.064);
    float3 neon=lerp(ice,gold,.5+.5*sin(phase*TAU-.9));
    float3 c=float3(.002,.006,.010)+.031*glow*neon;
    float tick=abs(frac(a*100+.5)-.5);
    float tick10=abs(frac(a*10+.5)-.5);
    float tape=step(abs(r-.408),.011+.018*(1-smoothstep(.016,.048,tick10)));
    c+=.17*neon*stripe(r-.337,.0018,pixel);
    c+=tape*neon*stripe(tick,.076,pixel*30);
    c+=.16*stripe(r-.37,.006,pixel);
    c+=neon*stripe(r-.37,.014,pixel)*saturate((phase-a)*160.);
    float head=length(turn(float2(0,-.37),phase*TAU)-q);
    c+=.98*exp(-130*head*head)*neon;
    c+=1.6*contour(head-.023,pixel);
    // A time-coded band makes parity reversals visible without reading text.
    float phi=frac(a-phase);
    c+=neon*exp(-7*phi)*stripe(r-.305,.012,pixel);
    uint n=(uint)floor(seconds*100+.5);
    float numbers=digit(q+float2(.151,0),n/100u,pixel)+digit(q-float2(.013,0),n/10u,pixel)
                 +digit(q-float2(.148,0),n,pixel)+contour(length(q+float2(.075,-.086))-.012,pixel);
    c+=numbers*float3(1.,.965,.86);
    float dx=abs(q.x);
    float left=step(0.,-q.x);
    float3 side=lerp(gold,ice,left);
    float2 uv2=float2(dx,q.y);
    float pulse=1-smoothstep(.008,.6,abs(frac(phase*5+left*.42)-.5));
    float y=.268*cos(phase*TAU*2+PI*left);
    float z=length(uv2-float2(.656,y));
    c+=side*(.12+.64*pulse)*stripe(dx-.656,.003,pixel)*step(abs(q.y),.35);
    c+=side*(.31*exp(-z*9)+stripe(z-.062,.015,pixel));
    c+=contour(z-.029,pixel);
    float checker=abs(frac((q.y+.5)*14.)-.5);
    c+=side*(.085+.84*step(abs(q.y-y),.076))*step(checker,.31)*step(abs(q.y),.426)
        *step(.73,dx)*step(dx,.792);
    float edge=max(dx/1.77778,abs(q.y));
    c+=.59*side*stripe(edge-.472,.0026,pixel);
    return min(1.,c);
}
float3 footage(float2 uv,float sec,float pix) {
    float turnCount=frac(sec/Back.z);
    float3 sampleColor=0;
    [branch]if(Display.z<.5)sampleColor=chronoChart(uv,turnCount*10,min(pix,.018));
    else{
    float frame=turnCount*Display.z;
    float i=floor(frame);
    float j=i>=Display.z-1?i:i+1;
    float lod=clamp(log2(max(.25,pix*Fx.w)),0,5);
    float3 first=movieFrames.SampleLevel(clampTrilinear,float3(uv,i),lod).rgb;
    float3 next=movieFrames.SampleLevel(clampTrilinear,float3(uv,j),lod).rgb;
    sampleColor=lerp(first,next,frac(frame));
    }
    return sampleColor;
}
float3 mediaPlane(float3 n,float travel,float3 sky) {
    float3 er=latDir(Camera.z,Camera.y);
    float3 ey=latDir(Camera.z+PI*.5,0),ez=cross(er,ey);
    float depth=-dot(n,er);
    float2 q=float2(dot(n,ey),-dot(n,ez)*Back.y)*.5/(Back.x*max(depth,.001))+.5;
    float pix=max(length(ddx(q)),length(ddy(q)));
    float border=max(abs(q.x-.5),abs(q.y-.5));
    float alpha=1-smoothstep(.50-min(.015,pix),.50,border);
    float3 color=sky;
    [branch]if(depth>=.01&&alpha>0){
        float seconds=Display.x+(110.-travel)*Display.y;
        color=lerp(sky,footage(q,seconds,pix),alpha);
    }
    return color;
}
float4 flatScreen(Pixel p):SV_Target {
    float3 rgb=footage(p.uv,Display.w,1./max(1,View.y));
    float3 outRgb=lerp(12.92*rgb,1.055*pow(abs(rgb),1/2.4)-.055,step(.0031308,rgb));
    return float4(outRgb,1);
}
#endif
