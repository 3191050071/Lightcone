// An original moving test object for Lightcone's time projection.
// A tubular neighbourhood of a (2,3) torus knot. Solve for the nearest
// points on both branches, then march and shade in 3-D.
#include "post.hlsl"
struct Curve {float3 c,vel,acc;};
Curve curve(float u) {
    float s,c,s3,c3;
    sincos(u,s,c);sincos(u*1.5,s3,c3);
    float3 a=float3(c,s,0),b=float3(-s,c,0),k=float3(0,0,1);
    float r=1.43+.712*c3,dr=-1.068*s3,ddr=-1.602*c3;
    Curve o;
    o.c=r*a+.712*s3*k;
    o.vel=dr*a+r*b+1.068*c3*k;
    o.acc=(ddr-r)*a+2*dr*b-1.602*s3*k;
    return o;
}
float2 branchDist(float3 p,float u){
    [unroll]for(int i=0;i<3;i++){
        Curve f=curve(u);
        float3 d=f.c-p;
        float v=dot(d,f.vel)/max(1.65,dot(f.vel,f.vel)+dot(d,f.acc));
        u-=clamp(v,-.47,.47);
    }
    float3 r=curve(u).c-p;
    return float2(dot(r,r),u);
}
float2 field(float3 p){
    float a=atan2(p.y,p.x);
    float2 d=branchDist(p,a),e=branchDist(p,a+TAU);
    float2 k=d.x<e.x?d:e;
    return float2(sqrt(k.x)-.304,k.y);
}
float3 pose(float3 p,float t){
    p.xz=turn(p.xz,.35*sin(t*2)+.28);
    p.xy=turn(p.xy,-t);
    p.yz=turn(p.yz,-.44+.45*sin(t));
    return p;
}
float3 unpose(float3 p,float t){
    p.yz=turn(p.yz,.44-.45*sin(t));
    p.xy=turn(p.xy,t);
    p.xz=turn(p.xz,-.35*sin(t*2)-.28);
    return p;
}
float3 warmLight(float3 d){
    float3 amber=float3(1.,.43,.105),mint=float3(.081,.57,1.);
    float3 c=.012+float3(.018,.036,.064)*(.5+.5*d.y);
    c+=lerp(amber,mint,smoothstep(-.35,.44,d.x))*(1-smoothstep(.012,.08,abs(d.y-.28+.15*d.x)))*3.5;
    c+=float3(1.,.92,.8)*pow(saturate(dot(d,normalize(float3(-.54,.75,.34)))),26.)*6.;
    c+=mint*pow(saturate(dot(d,normalize(float3(.72,.35,-.54)))),11.)*4.4;
    c+=amber*pow(saturate(dot(d,normalize(float3(-.76,-.59,.11)))),27.)*3.1;
    c+=float3(1.,.84,.63)*exp(-sq((d.y+.72)*27))*1.7;
    c+=mint*(1.-smoothstep(.03,.095,abs(d.x-.74)))*.79;
    return c;
}
float3 backgroundK(float2 uv,float t){
    float r=length(uv);
    float a=atan2(uv.y,uv.x);
    float3 honey=float3(1,.28,.055),cyan=float3(.022,.48,1.);
    float h=.5+.5*cos(2*a-t);
    float3 ink=lerp(honey,cyan,h);
    float w=saturate(1.-abs(r-.809)*1.71);
    float3 c=float3(.003,.006,.014)+ink*(.004+.024*w*w);
    c+=float3(.038,.035,.051)*exp(-sq((r-.80)*4.4));
    float q=abs(frac((a-.1*sin(t))*196./TAU+.5)-.5);
    float seg=step(abs(r-.827),.004+.009*step(q,.21));
    c+=.18*ink*seg*step(q,.35);
    c+=.1*ink*(1.-smoothstep(.0002,.0022,abs(r-.864)));
    float2 p=float2(abs(uv.x)-1.352,uv.y);
    float g=length(p);
    float side=step(0,uv.x);
    float3 col=lerp(honey,cyan,side);
    float local=frac(atan2(p.y,p.x)/TAU-t/TAU+side*.5);
    c+=.6*col*exp(-sq(160*(g-.216)))*exp(-local*4.);
    c+=.24*col*exp(-sq(260*(g-.245)));
    c+=.39*col*step(abs(g-.26),.008)*step(abs(frac(local*56)-.5),.12);
    float d=length(p-turn(float2(.216,0),t+side*PI));
    c+=col*(exp(-d*20)+exp(-sq(d*42))*3);
    float z=abs(frac((p.y+t/TAU)*28)-.5);
    c+=.27*col*step(.067,z)*step(abs(p.x),.025)*step(abs(p.y),.61)*step(.32,abs(p.y));
    c+=.85*col*exp(-sq(g*60))+.12*col*exp(-sq(g*23));
    return c;
}
float3 knotColor(float2 uv,float t){
    float3 ro=pose(float3(0,0,6.56),t);
    float3 rd=pose(normalize(float3(uv,-2.31)),t);
    float3 c=backgroundK(uv,t);
    float s=3.88;
    float haze=1.;
    float2 res=0;
    float3 p=0;
    [loop]for(int i=0;i<82;i++){
        p=ro+s*rd;
        res=field(p);
        haze=min(haze,res.x);
        if(res.x<.0009||s>9.1)break;
        s+=.84*res.x;
    }
    if(res.x>.0012||s>9.1)return c+float3(.044,.065,.098)*exp(-abs(haze)*33.);
    float u=res.y;
    Curve bridge=curve(u);
    float3 n=normalize(p-bridge.c),v=normalize(bridge.vel);
    float3 ax=normalize(cross(v,float3(0,0,1)));
    float3 ay=cross(v,ax);
    float a=atan2(dot(n,ay),dot(n,ax));
    float turnPhase=u*.5-t;
    float k=smoothstep(-.36,.42,sin(2.*turnPhase+.37));
    float3 alloy=lerp(float3(.97,.42,.092),float3(.041,.32,.66),k);
    float3 neon=lerp(float3(1.,.30,.035),float3(.058,.83,1.),k);
    float along=a*4+u*7;
    float thread=abs(frac(along/TAU)-.5);
    float seal=abs(frac(30*u/TAU)-.5);
    float edge=pow(1.-saturate(dot(n,-rd)),4);
    float3 ref=unpose(reflect(rd,n),t);
    float3 diffuseColor=alloy*(.085+.19*saturate(dot(unpose(n,t),normalize(float3(-.6,.7,.56)))));
    float3 spec=warmLight(ref)*lerp(alloy,float3(1.,.9,.82),.17+edge*.73);
    float ao=saturate(.32+field(p+n*.48).x*1.55)*saturate(.7+.4*field(p+n*.84).x);
    float3 motor=ao*(diffuseColor+spec)*(.84+.16*cos(4*a-3*t))+.23*neon*edge;
    float track=1-smoothstep(.022,.035,thread);
    motor*=1-.82*(1-smoothstep(.044,.056,thread));
    motor*=.66+.34*smoothstep(.006,.025,seal);
    float head=abs(frac(3*turnPhase/TAU)-.5);
    float energy=exp(-head*12.);
    motor+=neon*(.43+energy*4.3)*track;
    motor+=neon*exp(-sq(17*thread))*energy*.79;
    motor+=float3(1.,.82,.47)*(1.-smoothstep(.009,.025,head))*.98;
    motor+=neon*.18*exp(-sq(9*head));
    return motor;
}
float4 drawKnot(Pixel p):SV_Target{
    float3 light=0;
    int steps=Flags.y>0?4:1;
    [loop]for(int j=0;j<steps;j++){
        float2 dx=float2((j&1)-.5,(j>>1)-.5)*.48;
        float2 uv=(p.uv+dx/View.xy-.5)*float2(2.*Lens.z,-2.);
        light+=knotColor(uv,Clock.x+(.0008*(j-1.5)));
    }
    return float4(sRGB(aces(light/steps))+.003*(hash12(p.pos.xy)-.5),1);
}

