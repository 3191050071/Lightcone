"use strict";
const fs=require("node:fs"),path=require("node:path"),assert=require("node:assert/strict");
const root=path.resolve(__dirname,"..");
const {makeClocks,synthesize,writeWave}=new Function(fs.readFileSync(path.join(__dirname,'clocks.js'),"utf8")+"\nreturn {makeClocks,synthesize,writeWave}")();
const clock=makeClocks();
const data=fs.readFileSync(path.join(root,"data","letter.pcm"));
const frames=data.length/4,source=[new Float32Array(frames),new Float32Array(frames)];
for(let i=0;i<frames*2;i++)source[i%2][i>>1]=data.readInt16LE(i*2)/32768;
assert.equal(frames,24*48000);
let maxDelta=0,largestRate=0,n=0,maxCross=0;
for(const sec of [.25,.5,1,3,6,12,24,27,30]){
  const crit=clock.at(sec);
  for(const mass of [.25*Math.min(1,sec/24),.5,1,3,crit,crit*.99,crit*1.01,12,Math.max(12,crit*1.45)]){
    const q=clock.tune(sec,mass);
    if(mass===crit){
      maxCross=Math.max(Math.abs(q.horizon),maxCross);
      assert(Math.abs(q.horizon)<1e-10);
    }
    assert((q.horizon<1e-10)===(mass>=crit));
    for(let j=0;j<=500;++j){
      const t=q.length*j/500;
      const s=q.source(t);
      assert(s>=0&&s<=sec);
      maxDelta=Math.max(maxDelta,Math.abs(q.inverse(s)-t));
      if(j>0&&j<500){
        const d=Math.min(.00001,q.length*.000001);
        const rate=(q.source(t+d)-q.source(t-d))/(2*d);
        largestRate=Math.max(largestRate,Math.abs(rate-q.rate(t)));
      }
      ++n;
    }
  }
}
console.log({n,maxDelta,largestRate,maxCross});
assert(maxDelta<1e-9&&largestRate<3e-7);
for (const mass of [1,clock.at(24),12,.25]){
  const q=clock.tune(24,mass);
  console.time("sinc");
  const samples=synthesize(source,mass,clock);
  console.timeEnd("sinc");
  const wave=Buffer.from(writeWave(samples));
  console.log({mass,len:q.length,horizon:q.horizon,inside:q.inside,first:q.start,samples:samples[0].length});
  if(mass!==1)continue;
  const reference=path.join(root,'qa','letter','Received.wav');
  if(!fs.existsSync(reference)){console.log("Run tests/signal.cpp to enable native cross-check.");continue;}
  const native=fs.readFileSync(reference);
  let worst=0,diff=0;
  for(let j=44;j<wave.length;j+=2){
    const e=Math.abs(native.readInt16LE(j+31200*4)-wave.readInt16LE(j));
    if(e>0)diff++;
    worst=Math.max(e,worst);
  }
  console.log("Stereo comparisons:",(wave.length-44)/2,"differences:",diff,"maximum absolute 16-bit delta:",worst);
  assert(worst<=1);
}
console.log("RECORD_CLOCKS_OK");
