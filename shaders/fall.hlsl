#include "matter.hlsli"
#include "stars.hlsli"
// Null rays in the freely falling (rain) tetrad. No static frame is used
// anywhere in this program, even outside r=2. The advanced EF time v of
// the disk emission is regular through the horizon. M=1.
float pastRate(float E,float J2,float u,float w){
    // w=u', k=-w is dr/d(affine) along the past-directed ray.
    // (E-k)/f has a removable singularity for rays passing the horizon.
    if(w<=0)return J2/max(E-w,1.e-8);
    return (E+w)/max(.0000001,u*u*(1.-2*u));
}
float tortoise(float u) {
    float r=rcp(clamp(u,1./200.,.3333333));
    return r+2.*log(.5*r-1.);
}
Beam location(float3 er,float3 et,float ang,float u,float w,float J,float dv) {
    float s,c;sincos(ang,s,c);
    Beam b;b.p=float4(c*er+s*et,u);
    b.v=float4((c*et-s*er)*J,w);
    b.t=Camera.x+dv+tortoise(u);
    b.phi=0;
    return b;
}
float3 rainSight(float2 screen,out float mask) {
    float3 seen;
    mask=1.;
    if(Back.y>1.5){
        // The full latitude/longitude image is also used for validation.
        seen=latDir(screen.x*PI,screen.y*PI*.5);
        seen.x=-seen.x;
    }else{
        bool pair=Back.y>.5;
        bool reverse=pair&&screen.x>0;
        float2 q=screen*float2(Lens.z,1)*Lens.x;
        if(pair){
            float span=min(.718,Lens.z*.46);
            q=(screen*float2(Lens.z,1)+float2((reverse?-1.:1.)*Lens.z*.488,0))/span;
            mask=1-smoothstep(1.-3./View.y,1.,length(q));
        }
        q=turn(q,Lens.y);
        float k=dot(q,q);
        seen=float3(k-1,2*q)/(1+k);
        if(reverse)seen.xy=-seen.xy;
    }
    seen.xz=turn(seen.xz,-Shift.y);
    seen.xy=turn(seen.xy,-Shift.x);
    return normalize(seen);
}
float4 plunge(Pixel input):SV_Target {
    float2 screen=(input.uv+View.zw/View.xy)*2-1;
    screen.y=-screen.y;
    float mask;
    float3 seen=rainSight(screen,mask);
    float3 er=latDir(Camera.z,Camera.y),ey=latDir(Camera.z+PI*.5,0),ez=cross(er,ey);
    float transverse=length(seen.yz);
    float3 et=transverse>1.e-8?(seen.y*ey+seen.z*ez)/transverse:ey;
    float r=Camera.x, drift=sqrt(2./r),mu=seen.x;
    float E=1+drift*mu,J=r*transverse,J2=J*J;
    float u=rcp(r),w=-(drift+mu),ang=0,dv=0;
    float shell=Shift.w>=4.?1./80.:0.;
    bool reachesSky=mu>Back.x;
    // Non-escaping rays below r=3 never reach the exterior disk.
    bool need=mask>0 && (reachesSky||(r>=5. && Clock.z>0.));
    bool escape=false;
    Orbit o=(Orbit)0;
    o.e=E;
    o.ell=-Camera.x*seen.y*cos(Camera.y)/max(.000001,E);
    Emission e=(Emission)0;
    e.through=1;
    float lod=clamp(log2(1100./View.y)+log2(max(.05,Lens.x)*5.5),.2,2.2);
    float sampleAngle=Clock.y*.78;
    float angleLimit=sampleAngle*rsqrt(.035+J2);
    int count=0;
    [branch]if(need){
        [loop]for(int i=0;i<512;i++){
            // The strong-field step must shrink also as u grows. Near u=0
            // the coordinate v has a regular derivative for outgoing rays.
            float h=min(angleLimit, min(.24,sampleAngle*1.65)*max(u,.020)/max(.000001,abs(w)));
            h=min(h,angleLimit*rsqrt(max(1.,6*u-1)));
            float h2=h*h;
            float k0=J2*u*(3*u-1);
            float mid=u+h*.5*w+.125*h2*k0;
            float k1=J2*mid*(3*mid-1);
            float test=u+h*w+.5*h2*k1;
            float k2=J2*test*(3*test-1);
            float y=u+h*w+h2*(k0+2*k1)/6.;
            float z=w+h*(k0+4*k1+k2)/6.;
            // Returning to the exterior from very small r, projecting the
            // velocity onto the null cone before the photon sphere avoids
            // cancellation between initially large kinetic/potential terms.
            if(y>.368 && z<0 && reachesSky) z=-sqrt(max(0.,E*E+J2*y*y*(2*y-1)));
            bool done=y<=shell;
            if(done){
                float q=saturate((u-shell)/(u-y));
                float x=lerp(u,y,q*q*(3-2*q))+h*q*(1-q)*((1-q)*w-q*z);
                q=saturate(q-(x-shell)/(h*lerp(w,z,q)));
                z=lerp(w,z,q);y=shell;h*=q;
            }
            float ym=.5*(u+y)+.125*h*(w-z);
            float zm=1.5*(y-u)/h-.25*(w+z);
            float next=dv+(h/6.)*(pastRate(E,J2,u,w)+4*pastRate(E,J2,ym,zm)+pastRate(E,J2,y,z));
            [branch]if(Clock.z>0 && min(u,y)<.201 && max(u,y)>.030){
                Beam a=location(er,et,ang,u,w,J,dv);
                Beam b=location(er,et,ang+h*J,y,z,J,next);
                integrateDisk(e,o,a,b,h,lod);
            }
            ang+=h*J;u=y;w=z;dv=next;count++;
            if(done){escape=true;break;}
            if((!reachesSky && u>.201) || (u>.33334 && w>0.))break;
        }
    }
    float3 skyDir=normalize(cos(ang)*er+sin(ang)*et);
    if(Shift.w==1||Shift.w==4)return float4(skyDir,escape?1:-1);
    if(Shift.w==2||Shift.w==5)return float4(ang,dv,E,count);
    if(Shift.w==3)return float4(seen,mask);
    // A compressed, artistic rendering of the g factor of distant light.
    float g=1./max(.04,E);
    float3 cold=lerp(float3(1.,.48,.21),1.,smoothstep(.28,1.,g));
    float3 tint=lerp(cold,float3(.43,.72,1.),smoothstep(1.,2.,g));
    float3 sky=galaxy(skyDir)*tint*pow(g,1.48)*Back.w;
    float3 color=e.rgb;
    if(escape&&reachesSky)color+=e.through*sky;
    // A sighting mark in the direct uplink direction. This is a visual aid
    // attached to the observer's tetrad, not a resolved spacecraft model.
    if(Back.z>0 && mu>0){
        float radius=transverse;
        float pulse=.69+.31*cos(Display.x*PI);
        color+=float3(.28,.86,1.)*pulse*(32*exp2(-sq(radius*230))+.72*exp2(-radius*34));
    }
    // Smooth luminance shoulder keeps geometric blueshift from saturating
    // the broadest mip levels of the lens halo deep inside the horizon.
    color*=rsqrt(1+sq(max(max(color.r,color.g),color.b)/14.));
    color=lerp(float3(.0018,.0038,.0069),color,mask);
    if(Flags.w>0)color=lerp(color,history.Load(int3(int2(input.pos.xy),0)).rgb,Flags.w);
    return float4(min(max(color,0),1.e3),1);
}
