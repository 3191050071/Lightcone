#include "kerr.hlsli"
// An orthographic view of the Boyer-Lindquist coordinate diagram.
// All lines use the same projection and radial transform as the C++ paths.
float ash(float x){return log(x+sqrt(1+x*x));}
float phiRing(float x,float radius,float w) {
    return 1-smoothstep(.0,w*max(.0001,fwidth(x)),abs(x-radius));
}
float lineGrid(float n,float thinness=1.) {
    float f=max(fwidth(n),.0001);
    float y=abs(frac(n+.5)-.5);
    return (1-smoothstep(.01*f,1.04*thinness*f,y))*(1-smoothstep(.2,.63,f));
}
float3 horizon(float3 p,float3 er,float3 ey,float3 ez,float2 axes) {
    float3 n=normalize(p/axes.xxy);
    float2 uv=uvEq(n);
    float side=saturate(dot(er,n));
    float a=lineGrid(uv.x*20)*smoothstep(.04,.25,length(n.xy));
    float b=lineGrid(uv.y*10);
    float net=max(a,b);
    float3 cerul=float3(.29,.55,.64);
    float3 base=float3(.005,.011,.021)+.033*cerul*(1-side);
    float rim=pow(max(0,1-side),3.);
    float key=.4+.67*saturate(dot(n,normalize(.3*er+.63*ez-.8*ey)));
    base+=key*cerul*(.138*net+.41*rim);
    base+=float3(.72,.83,.84)*pow(1-side,8.)*.67;
    return base;
}
float4 lab(Pixel q):SV_Target {
    float yaw=Camera.x, pitch=Camera.y, spin=Camera.z, hr=Camera.w;
    float r0=Lens.w;
    float2 xy=(q.pos.xy-Lens.yz)*float2(1,-1)/Lens.x;
    float3 er=latDir(yaw,pitch),ey=latDir(yaw+PI*.5,0),ez=cross(er,ey);
    float3 base=xy.x*ey+xy.y*ez;
    float sy=sqrt(hr*hr+spin*spin);
    float2 axes=float2(sy,hr);
    if(r0>0)axes*=r0*ash(hr/r0)/hr;
    float3 E=er/axes.xxy,P=base/axes.xxy;
    float A=dot(E,E),B=dot(E,P),C=dot(P,P)-1;
    float discr=B*B-A*C;
    float edge=sqrt(max(0.,1-discr/A));
    float zBall=(sqrt(max(0.,discr))-B)/A;
    float rad=length(xy);
    float3 c=float3(.021,.032,.047);
    float3 tint=float3(.20,.49,.58);
    float fade=1-smoothstep(.72,1.4,length(q.uv*2-1));
    c+=tint*.030*exp(-rad*.1);
    float s=(dNoise(float3(xy,23.4)*5.).x+.43)*.012;
    c+=max(0,s)*tint*.7;
    float2 uv=uvEq(normalize(er*26.+base));
    float2 d=uv*float2(2000,1000);
    float bkg=hash12(floor(d));
    c+=float3(.46,.74,.83)*step(.989,bkg)*(.15+.21*hash12(floor(d)+.418))*(1-smoothstep(.01,.19,length(frac(d)-.5)))*fade;
    // A luminous polar construction grid on z=0. The decorative corona
    // under the disk is screen-space only and never affects trajectory data.
    float t=-base.z/(abs(er.z)<.003?.003:er.z);
    float3 anchor=base+t*er;
    float R=length(anchor);
    float asr=r0>0?r0*sinh(min(6.,R/r0)):R;
    float ctx=1.-smoothstep(75.,126.,asr);
    float gangle=atan2(anchor.y,anchor.x)/TAU;
    float thin=saturate(1.-smoothstep(1.,1.35,length(q.uv*2-1)));
    float plane=ctx*thin*smoothstep(.005,.22,abs(er.z));
    float3 netcol=float3(.38,.68,.74);
    float lines=lineGrid(R/1.25,.86)*.102;
    float spokes=lineGrid(gangle*32,.71)*.075+lineGrid(gangle*4)*.108;
    float ticks=lineGrid(gangle*160)*.33*phiRing(asr,22.,4);
    float bands=phiRing(asr,6.,1.15)*.21+phiRing(asr,22.,1.2)*.34+phiRing(asr,80.,1.2)*.23;
    float3 underlay=netcol*(lines+spokes+ticks+bands);
    float inner=Disk.x;
    float mask=smoothstep(inner-.08,inner+.06,asr)*(1-smoothstep(14.,28.,asr));
    float y=log2(max(asr,1.))*.154+.045;
    float4 gas=diskMap.SampleLevel(repeatTrilinear,float2(gangle-.0019*Clock.x,y),1.6);
    float brightness=gas.x*gas.y*mask*(.37+.63*max(0.,1-(asr-inner)/14.));
    float3 dust=float3(1,.59,.25)*(.078*mask+brightness*.38+.33*phiRing(asr,inner,1.1))*Clock.z;
    underlay+=dust;
    c+=plane*underlay;
    c+=tint*exp(-1.8*abs(edge-1))*.145*fade;
    float3 sphere=horizon(base+er*zBall,er,ey,ez,axes);
    float rim=1-smoothstep(1.-fwidth(edge),1.+fwidth(edge),edge);
    c=lerp(c,sphere,rim);
    c+=.38*netcol*phiRing(edge,1.,1.65);
    c+=.42*netcol*phiRing(edge,1.,.85);
    float2 rim2=uvEq(normalize(base+er*zBall));
    float s2=1-smoothstep(.55,1.25,length(q.uv*2-1));
    c=lerp(float3(.013,.022,.034),c,.14+.86*s2);
    c+=(hash12(q.pos.xy)-.5)*.006;
    return float4(c,1);
}
