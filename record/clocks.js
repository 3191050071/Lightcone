// Geometrized units r/(GM/c^2), proper time in seconds. Mass in 10^6 solar masses.
// The last sample always arrives at 0.12 M. All "inside" figures refer to
// receiving a signal. The stationary emitter never crosses the horizon.
function makeClocks(){
  const scale = 1.3271244e20 * 1e6 / 299792458 ** 3, stop=.12, lapse=Math.sqrt(1-2/80);
  const left=r=>(2/3)*r*Math.sqrt(.5*r);
  const v=r=>{
    const x=Math.sqrt(.5*r);
    return -left(r)+r-4*x+4*Math.log1p(x);
  };
  const vEnd=v(stop), tail=left(stop);
  const horizonSignal=(vEnd-v(2))*scale*lapse;
  const at=duration=>duration/horizonSignal;
  const tune=(duration,mass)=>{
    const M=scale*mass;
    let lo=stop,hi=80;
    if(duration>(vEnd-v(hi))*M*lapse)throw Error("Station lies inside starting radius");
    for(let j=0;j<60;++j){
      const mid=(lo+hi)*.5;
      if(duration-(vEnd-v(mid))*M*lapse>0)lo=mid;else hi=mid;
    }
    const start=(lo+hi)*.5;
    const length=(left(start)-tail)*M;
    const horizon=(left(start)-left(2))*M;
    const radius=t=>Math.cbrt(4.5*(tail+(length-Math.max(0,Math.min(t,length)))/M)**2);
    const raw=t=>duration-(vEnd-v(radius(t)))*(M*lapse);
    const source=t=>t<=0 ? 0 : t>=length ? duration : Math.min(duration,Math.max(0,raw(t)));
    const inverse=s=>{
      if(s>=duration)return length;
      if(s<=0)return 0;
      let a=0,b=length;
      for(let i=0;i<40;i++){
        const m=(a+b)*.5;
        if(raw(m)>=s)b=m;else a=m;
      }
      return (a+b)/2;
    };
    return {start,length,horizon,inside:length-Math.max(0,horizon),duration,mass,source,inverse,radius,
      rate:t=>lapse/(1+Math.sqrt(2/radius(t)))};
  };
  return {at,tune};
}
// 48 kHz stereo. Reconstruct the source at its exact retarded emission time.
// Blackman-windowed sinc with the same 24 samples and 1024 phases as the native engine.
function synthesize(input,mass,clock){
  const R=48000, inL=input[0],inR=input[1],N=inL.length,J=24,P=1024;
  const q=clock.tune(N/R,mass);
  const L=Math.ceil(q.length*R),a=new Float32Array(L),b=new Float32Array(L);
  const kernel=new Float64Array((P+1)*J);
  for(let p=0;p<=P;p++){
    let norm=0;
    for(let j=0;j<J;j++){
      const z=Math.PI*(j-11-p/P);
      const win=.42+.5*Math.cos(z/12)+.08*Math.cos(z/6);
      const w=(z===0?1:Math.sin(z)/z)*win;
      kernel[p*J+j]=w;norm+=w;
    }
    for(let j=0;j<J;j++)kernel[p*J+j]/=norm;
  }
  for(let i=0;i<L;i++){
    const w=q.source(i/R)*R;
    const k=Math.floor(w),start=k-11,phase=J*Math.floor(.5+(w-k)*P);
    let l=0,r=0;
    const end=Math.min(J,N-start);
    for(let j=Math.max(0,-start);j<end;j++){
      const g=kernel[phase+j];
      l+=inL[start+j]*g;
      r+=inR[start+j]*g;
    }
    a[i]=Math.max(-1,Math.min(1,l));
    b[i]=Math.max(-1,Math.min(1,r));
  }
  return [a,b];
}
function writeWave(channels){
  const count=channels[0].length,bytes=count*4;
  const wave=new ArrayBuffer(44+bytes),buf=new DataView(wave);
  const str=(pos,text)=>{for(let i=0;i<text.length;i++)buf.setUint8(pos+i,text.charCodeAt(i));};
  str(0,"RIFF");buf.setUint32(4,36+bytes,true);str(8,"WAVEfmt ");
  buf.setUint32(16,16,true);buf.setUint16(20,1,true);buf.setUint16(22,2,true);
  buf.setUint32(24,48000,true);buf.setUint32(28,192000,true);buf.setUint16(32,4,true);
  buf.setUint16(34,16,true);str(36,"data");buf.setUint32(40,bytes,true);
  for(let j=0;j<2;j++){
    const y=channels[j];
    for(let i=0;i<count;i++){
      const t=y[i]*32768,v=Math.sign(t)*Math.round(Math.abs(t));
      buf.setInt16(44+i*4+j*2,Math.max(-32767,Math.min(32767,v)),true);
    }
  }
  return wave;
}
