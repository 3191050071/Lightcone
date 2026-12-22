// The dial and the waveform both read a single linked pair of clocks.
const $=key=>document.getElementById(key);
const clocks=makeClocks(),R=48000;
const clip=(v,lo=0,hi=1)=>Math.max(lo,Math.min(hi,v));
const A='#92d9ee',B='#ffd095',C='#ff9362',white='#fff7e6';
const label=t=>t.toFixed(3).padStart(6,'0');
let source,heard,q,original=true,mass=1,peaks,levels;
let s=0,t=0,side=1,drag=null,hover=null,dragDial=false;
let ctx,mixer,unit=null,worker=null,busy=true,intent=false,generation=0;
let job=0,notice=0,fileNumber=0,debounce=0,af=0,volume=.58;
function note(message){
  clearTimeout(notice);
  $('notice').textContent=message;
  $('notice').hidden=false;
  notice=setTimeout(()=>$('notice').hidden=true,3750);
}
function move(x,which){
  if(which===0){s=clip(x,0,q.duration);t=q.inverse(s);}
  else{t=clip(x,0,q.length);s=q.source(t);}
}
function samples(x){
  const bytes=atob(x),N=bytes.length/4;
  const output=[new Float32Array(N),new Float32Array(N)];
  for(let i=0;i<bytes.length;i+=2){
    const raw=bytes.charCodeAt(i)+256*bytes.charCodeAt(i+1);
    output[(i>>1)&1][i>>2]=(raw>=32768?raw-65536:raw)/32768;
  }
  return output;
}
function overview(pair){
  const size=2048,peak=new Float32Array(size);
  const step=pair[0].length/size;
  let max=.01;
  for(let i=0;i<size;i++){
    let amp=0;
    const end=Math.floor((i+1)*step);
    for(let j=Math.floor(i*step);j<end;j++){
      amp+=pair[0][j]**2+pair[1][j]**2;
    }
    amp=Math.sqrt(.5*amp/Math.max(1,end-Math.floor(i*step)));
    max=Math.max(amp,max);peak[i]=amp;
  }
  for(let i=0;i<size;i++)peak[i]=Math.pow(peak[i]/max,1.38);
  return peak;
}
function setup(canvas){
  const {width:w,height:h}=canvas.getBoundingClientRect();
  const scale=Math.min(3,window.devicePixelRatio||1);
  const W=Math.round(w*scale),H=Math.round(h*scale);
  if(canvas.width!==W||canvas.height!==H){canvas.width=W;canvas.height=H}
  const c=canvas.getContext('2d');
  c.setTransform(scale,0,0,scale,0,0);c.clearRect(0,0,w,h);
  return {w,h,c};
}
function arc(c,x,y,r,a,b,color,lw=1){
  if(b-a<=1e-8)return;
  c.beginPath();c.arc(x,y,r,a,b);c.lineWidth=lw;c.strokeStyle=color;c.stroke();
}
function line(c,x,y,u,v,color,lw=1){
  c.beginPath();c.moveTo(x,y);c.lineTo(u,v);c.strokeStyle=color;c.lineWidth=lw;c.stroke();
}
function dot(c,x,y,r,color){
  c.beginPath();c.arc(x,y,r,0,Math.PI*2);c.fillStyle=color;c.fill();
}
function ink(c,text,x,y,size,color,align="center"){
  c.font=size+"px Consolas, 'Microsoft YaHei UI', sans-serif";c.fillStyle=color;
  c.textAlign=align;c.textBaseline="middle";c.fillText(text,x,y);
}
const angle0=Math.PI*.655,sweep=Math.PI*1.69;
function dial(){
  const {w,h,c}=setup($('dial')),cx=w*.5,cy=h*.5;
  const r=w*.451,dr=w*.023,pen=angle0+sweep*t/q.length;
  const split=clip(q.horizon/q.length),edge=angle0+sweep*split;
  const hz=angle0+sweep,fs=clip(w*.025,10,19);
  c.lineCap="round";
  arc(c,cx,cy,r,angle0,edge,'#eddabc62',1.25);
  arc(c,cx,cy,r,edge,hz,'#ff8758ac',2);
  arc(c,cx,cy,r,angle0,Math.min(pen,edge),B,2.4);
  arc(c,cx,cy,r,edge,pen,C,2.5);
  arc(c,cx,cy,r-dr*1.5,angle0,hz,'#fbf3df22',.95);
  for(let j=0;j<=100;j++){
    const a=angle0+sweep*j/100,co=Math.cos(a),si=Math.sin(a);
    const d=(j%10===0?1:j%5===0?.64:.32)*dr;
    const k=r+dr*.35,e=k+d;
    line(c,cx+co*k,cy+si*k,cx+co*e,cy+si*e,j%10===0?'#fff3dda8':'#fff9e54a',j%10===0?1.4:1);
  }
  if(split>1e-6){
    const x=Math.cos(edge),y=Math.sin(edge);
    line(c,cx+x*(r-dr*1.3),cy+y*(r-dr*1.3),cx+x*(r+dr*1.25),cy+y*(r+dr*1.25),C,1.65);
  }
  const x=cx+r*Math.cos(pen),y=cy+r*Math.sin(pen);
  c.shadowBlur=14;c.shadowColor=pen>=edge?C:B;
  dot(c,x,y,clip(.0116*w,3.25,10),white);c.shadowBlur=0;
  const pitch=q.rate(t);
  $('ratio').textContent=pitch.toFixed(4);
  const zone=Math.abs(t-q.horizon)<.0005?'视界上':t<q.horizon?'视界外':'视界内';
  $('where').textContent=zone;
  $('where').style.color=t>=q.horizon-.00001?C:'#ffd798';
  ink(c,'r = '+q.radius(t).toFixed(3)+' M',cx,h*.941,fs,'#dad1c3');
  $('dial').setAttribute("aria-valuenow",t.toFixed(3));
  $('dial').setAttribute("aria-valuetext",t.toFixed(3)+" 秒，"+zone);
}

function buildWaves(){
  const cw=$('wave');
  const {w,h}=setup(cw);
  if(w<3||h<3||!q)return;
  const sheet=document.createElement("canvas");
  sheet.width=cw.width;sheet.height=cw.height;
  const c=sheet.getContext("2d");
  c.scale(sheet.width/w,sheet.height/h);
  const u=h*.235,v=h*.765,r=h*.184,X=clip(q.horizon/q.length),Y=q.source(Math.max(0,q.horizon))/q.duration;
  const hot=c.createLinearGradient(0,0,0,h);
  hot.addColorStop(0,"#fd8b5910");hot.addColorStop(.57,"#fd8b5914");hot.addColorStop(1,"#fd8b5924");
  c.beginPath();c.moveTo(Y*w,0);c.lineTo(Y*w,u);c.lineTo(X*w,v);c.lineTo(X*w,h);
  c.lineTo(w,h);c.lineTo(w,0);c.closePath();c.fillStyle=hot;c.fill();
  const count=Math.max(8,Math.min(40,Math.round(w/38)));
  for(let i=0;i<=count;i++){
    const f=i/count,dx=q.inverse(q.duration*f)/q.length;
    line(c,w*f,u,w*dx,v,i%4===0?'#d2d9e74a':'#dae7ff24',1);
  }
  const gap=clip(w/325,1.85,5),bw=gap*.64;
  const m=Math.floor(w/gap);
  c.lineCap="round";
  for(let k=0;k<2;k++){
    const pos=k?v:u;
    const strength=side===k?.97:.68;
    line(c,0,pos,w,pos,k?'#fed79940':'#90e2ff40');
    c.globalAlpha=strength;
    for(let i=0;i<m;i++){
      const f=(i+.5)/m;
      const offset=k?q.source(f*q.length)/q.duration:f;
      const values=k&&levels?levels:peaks;
      const idx=Math.min(values.length-1,Math.floor((k&&levels?f:offset)*values.length));
      const width=Math.max(1,Math.floor(values.length/m*.5));
      let pole=0;
      for(let j=Math.max(idx-width,0);j<Math.min(idx+width,values.length);j++)pole=Math.max(pole,values[j]);
      const dh=Math.max(0,r*pole-bw*.45);
      line(c,w*f,pos-dh,w*f,pos+dh,k?(f>=X?C:B):A,bw);
    }
    c.globalAlpha=1;
  }
  c.lineCap='butt';
  const px=Math.max(X*w,1),py=Math.max(Y*w,1);
  line(c,py,0,py,u,C,1.1);line(c,py,u,px,v,C,1.2);line(c,px,v,px,h,C,1.2);
  dot(c,py,u,2.2,C);dot(c,px,v,2.3,C);
  const mid=(px+py)/2,fs=clip(h*.073,10,16),right=mid>w*.66;
  const txt=X<1e-7?'视界内':'视界',lw=fs*txt.length+10;
  const xx=right?mid-8-lw:mid+8;
  c.fillStyle='#191412';c.fillRect(xx,h*.5-fs*.82,lw,fs*1.6);
  ink(c,txt,xx+lw*.5,h*.5,fs,'#ffb087');
  plotBase=sheet;
}
let plotBase=null;
function wave(){
  const {c,w,h}=setup($('wave'));
  if(!plotBase||plotBase.width!==$('wave').width||plotBase.height!==$('wave').height)buildWaves();
  if(!plotBase)return;
  c.drawImage(plotBase,0,0,w,h);
  const x=clip(s/q.duration*w,1,w-1),y=clip(t/q.length*w,1,w-1);
  const u=.235*h,v=.765*h;
  const shown=side===1?y:x;
  const shade=c.createLinearGradient(Math.max(0,shown-65),0,shown+1,0);
  shade.addColorStop(0,'#fff8df00');shade.addColorStop(1,'#fff8df0b');
  c.beginPath();c.moveTo(0,0);c.lineTo(x,0);c.lineTo(x,u);c.lineTo(y,v);c.lineTo(y,h);c.lineTo(0,h);c.closePath();c.fillStyle=shade;c.fill();
  c.lineCap="round";
  line(c,x,1,x,u,white,1.8);line(c,x,u,y,v,white,1.55);line(c,y,v,y,h-1,white,1.8);
  for(const [i,j,col] of [[x,u,A],[y,v,B]]){
    dot(c,i,j,4.9,'#111218');dot(c,i,j,3.4,col);dot(c,i,j,1.85,white);
  }
  if(hover&&!drag&&w>330){
    const px=hover.f*w,up=hover.which===0,sy=up?hover.f*q.duration:q.source(hover.f*q.length);
    const cx=q.inverse(sy)/q.length*w,ax=sy/q.duration*w;
    line(c,ax,0,ax,u,'#fff9',1);line(c,ax,u,cx,v,'#fff9',1);line(c,cx,v,cx,h,'#fff9',1);
    const text=(hover.f*(up?q.duration:q.length)).toFixed(2)+' s',fs=clip(h*.082,11,18);
    const mx=clip(px,fs*2.8,w-fs*2.8);
    c.fillStyle='#232329';c.fillRect(mx-fs*2.7,h*.5-fs,fs*5.4,2*fs);
    ink(c,text,mx,h*.5,fs,white);
  }
  $('wave').setAttribute('aria-valuenow',(side?t:s).toFixed(3));
}
function redraw(){
  $('timeA').textContent=label(s);
  $('timeB').textContent=label(t);
  dial();wave();
}
const originalSong=samples($('source').textContent.trim());


function playFace(){
  $('play').querySelector('use').setAttribute('href',intent?'#pauseI':'#playI');
  $('play').querySelector('span').textContent=intent?'暂停':t>=q.length-.00005?'重新播放':s>.000001?'继续播放':side?'播放回信':'播放原声';
  $('ship').setAttribute('aria-pressed',String(side===0));
  $('fall').setAttribute('aria-pressed',String(side===1));
  $('wave').setAttribute('aria-valuemax',(side?q.length:q.duration).toFixed(3));
  $('building').hidden=!busy;
  $('save').disabled=busy;
}
// Web Audio sources are single-use. Restart using the other clock's corresponding
// time rather than stretching the playing sound or changing a playback rate.
function sync(){
  if(!unit)return;
  move(unit.start+Math.max(0,ctx.currentTime-unit.began),unit.channel);
}
function run(){
  af=0;
  if(!unit)return;
  sync();redraw();af=requestAnimationFrame(run);
}
function stop(){
  generation++;
  if(!unit)return;
  sync();
  const u=unit;
  unit=null;
  u.node.onended=null;
  const now=ctx.currentTime;
  u.gain.gain.cancelScheduledValues(now);
  u.gain.gain.setValueAtTime(u.gain.gain.value,now);
  u.gain.gain.linearRampToValueAtTime(0,now+.011);
  try{u.node.stop(now+.012);}catch{}
  cancelAnimationFrame(af);af=0;
}
function resumeAudio(){
  if(!ctx){
    const AC=window.AudioContext||window.webkitAudioContext;
    if(!AC)throw Error('Web Audio');
    ctx=new AC({latencyHint:'interactive'});
    mixer=ctx.createGain();mixer.gain.value=volume;mixer.connect(ctx.destination);
  }
  if(ctx.state!=='running')return ctx.resume();
}
function resume(){
  if(!intent||unit||drag||dragDial||(side===1&&busy))return;
  if(t>=q.length-.00001)move(0,0);
  const channels=side?heard:source,gen=++generation;
  const chunk=ctx.createBuffer(2,channels[0].length,R);
  for(let j=0;j<2;++j)chunk.copyToChannel(channels[j],j);
  const node=ctx.createBufferSource(),gain=ctx.createGain(),now=ctx.currentTime;
  node.buffer=chunk;node.connect(gain);gain.connect(mixer);
  gain.gain.setValueAtTime(0,now);gain.gain.linearRampToValueAtTime(1,now+.009);
  unit={node,gain,channel:side,start:side?t:s,began:now};
  node.onended=()=>{
    if(generation!==gen)return;
    unit=null;intent=false;cancelAnimationFrame(af);af=0;
    move(q.length,1);playFace();redraw();
  };
  node.start(now,unit.start);
  playFace();
  if(!af)af=requestAnimationFrame(run);
}
function listen(){
  intent=true;
  playFace();
  const fail=()=>{intent=false;stop();playFace();note("无法启动音频。请用新版浏览器打开，允许此页播放声音。");};
  try{Promise.resolve(resumeAudio()).then(()=>resume()).catch(fail);}catch{fail();}
}
function hold(){
  stop();intent=false;playFace();redraw();
}
function change(next){
  if(side===next)return;
  stop();side=next;playFace();buildWaves();redraw();
  if(intent)listen();
}
function toggle(){if(intent)hold();else listen();}
function jump(){
  stop();side=1;
  const pos=Math.max(0,q.horizon-2);
  move(pos,1);playFace();buildWaves();redraw();listen();
}
// All synthesis runs locally. Replace a pending job when the mass changes.
const program=makeClocks.toString()+'\n'+synthesize.toString()+
  '\nself.onmessage=e=>{const y=synthesize(e.data.x,e.data.m,makeClocks());self.postMessage(y,[y[0].buffer,y[1].buffer])};';
const uri=URL.createObjectURL(new Blob([program],{type:'text/javascript'}));
function finish(y,number){
  if(number!==job)return;
  if(worker)worker.terminate();
  worker=null;heard=y;levels=overview(heard);
  busy=false;playFace();buildWaves();redraw();
  if(intent)listen();
}
function schedule(delay){
  busy=true;levels=null;heard=null;
  if(worker)worker.terminate();
  worker=null;clearTimeout(debounce);
  const number=++job;
  const slow=()=>{
    if(number!==job)return;
    try{finish(synthesize(source,mass,clocks),number);}
    catch{intent=false;playFace();$('building').hidden=true;note("内存不足，请换较短的录音或重新打开。");}
  };
  debounce=setTimeout(()=>{
    if(job!==number)return;
    try{
      worker=new Worker(uri);
      worker.onmessage=e=>finish(e.data,number);
      worker.onerror=e=>{e.preventDefault();slow();};
      worker.postMessage({x:source,m:mass});
    }catch{slow();}
  },delay);
}
function scale(){
  const min=.25*Math.min(q.duration/24,1),match=clocks.at(q.duration);
  const max=Math.max(12,match*1.45);
  return {min,max,match,toMass:x=>min*(max/min)**x,toPos:m=>Math.log(m/min)/Math.log(max/min)};
}
function trim(x,digits=3){return String(Number(x.toFixed(digits)));}
function fill(input,fraction){
  const span=Math.max(0,input.clientWidth),d=parseFloat(getComputedStyle(input).getPropertyValue('--dot'))||13;
  const value=span>0?clip(fraction)*(span-d)+d*.5:0;
  input.style.setProperty("--pct",value+"px");
}
function metrics(){
  const map=scale(),f=map.toPos(mass),control=$('mass');
  control.value=String(Math.round(10000*f));fill(control,f);
  const cutoff=map.toPos(map.match),dia=parseFloat(getComputedStyle(control).getPropertyValue('--dot'))||13;
  $('targetMark').style.left=((control.clientWidth-dia)*cutoff+dia/2)+'px';
  const hit=Math.abs(q.horizon)<1e-7;
  $('match').setAttribute('aria-pressed',String(hit));
  $('reset').setAttribute('aria-pressed',String(mass===1));
  $('massText').textContent=trim(mass*100,mass<.1?3:2);
  control.setAttribute('aria-valuetext',$('massText').textContent+' 万太阳质量');
  $('lenA').textContent=label(q.duration);$('lenB').textContent=label(q.length);
  let phrase='母船发来一段 '+trim(q.duration)+' 秒的'+(original?'音乐。':'录音。');
  let second='最后 <b>'+q.inside.toFixed(3)+' 秒</b>，你已经在视界内。';
  if(hit){
    phrase='第一声抵达，恰好越过视界。';
    second=trim(q.duration)+' 秒原声，你在里面听了 <b>'+q.length.toFixed(3)+' 秒</b>。';
  }else if(q.horizon<0){
    phrase='你越过视界 '+trim(-q.horizon)+' 秒后，第一声才到。';
    second='全部 <b>'+q.length.toFixed(3)+' 秒</b>，都在视界内听完。';
  }
  $('narrative').innerHTML=phrase+'<br>'+second;
  $('jump').querySelector('span').textContent=q.horizon>1e-7?'从视界前听':'从头听接收声';
  $('dial').setAttribute('aria-valuemax',q.length.toFixed(3));
  fill($('volume'),volume);
  playFace();buildWaves();redraw();
}
function tune(next,delay=70,replace=false){
  if(!replace&&mass===next)return;
  const running=intent,keepShip=!!unit && side===0 && !replace;
  if(keepShip)sync();else stop();
  const keep=replace?0:s;
  mass=next;q=clocks.tune(source[0].length/R,mass);
  move(keep,0);intent=running;
  schedule(delay);metrics();
  if(intent&&side===0&&!keepShip)listen();
}
function loadSignal(pair,title,isOriginal=false){
  stop();intent=false;
  original=isOriginal;source=pair;peaks=overview(source);side=1;
  $('name').textContent=title;$('name').title=title;$('restore').hidden=original;
  tune(1,0,true);
}

async function openClip(file){
  if(!file)return;
  const token=++fileNumber;
  if(file.size>48*1024*1024){note('录音过大。请先截取开头 30 秒，文件不超过 48 MB。');return;}
  if(!file.size){note('这份录音是空的。');return;}
  hold();note('正在本机读取录音…');
  try{
    const Decoder=window.OfflineAudioContext||window.webkitOfflineAudioContext;
    const reader=new Decoder(2,1,R);
    const x=await reader.decodeAudioData(await file.arrayBuffer());
    if(fileNumber!==token)return;
    if(x.duration<.25){note('录音短于 0.25 秒，请换一段。');return;}
    const n=Math.min(R*30,x.length),pair=[new Float32Array(n),new Float32Array(n)];
    for(let k=0;k<2;++k){
      const block=x.getChannelData(Math.min(k,x.numberOfChannels-1));
      for(let i=0;i<n;i++){
        const gain=clip(i/480)*clip((n-1-i)/960);
        pair[k][i]=Number.isFinite(block[i])?gain*clip(block[i],-1,1):0;
      }
    }
    loadSignal(pair,file.name);
    note(x.duration>30?'已取开头 30 秒。按播放收听。':'已换成你的录音。按播放收听。');
  }catch{
    if(token===fileNumber)note('浏览器读不了这份文件，请试试 WAV 或 MP3。');
  }
}
function download(){
  if(!heard||busy)return;
  const url=URL.createObjectURL(new Blob([writeWave(heard)],{type:"audio/wav"}));
  const a=document.createElement('a');
  a.href=url;a.download='Lightcone-'+Math.round(mass*1e6)+'-Return.wav';
  document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),45000);
}
function volumeTo(v){
  volume=clip(v);
  if(mixer)mixer.gain.setTargetAtTime(volume,ctx.currentTime,.012);
  $('volume').value=String(Math.round(volume*100));
  fill($('volume'),volume);
  $('mute').querySelector('use').setAttribute("href",volume?'#volI':'#muteI');
  $('mute').setAttribute('aria-label',volume?'静音':'取消静音');
}
let beforeMute=.58;
$('mute').onclick=()=>{if(volume>0){beforeMute=volume;volumeTo(0);}else volumeTo(beforeMute);};
$('volume').oninput=()=>volumeTo($('volume').valueAsNumber/100);
$('import').onclick=()=>$('upload').click();
$('upload').onchange=e=>{openClip(e.target.files[0]);e.target.value='';};
$('restore').onclick=()=>{fileNumber++;loadSignal(originalSong,'回信 · 原创旋律',true);};
$('save').onclick=download;
$('play').onclick=toggle;
$('ship').onclick=()=>change(0);
$('fall').onclick=()=>change(1);
$('jump').onclick=jump;
$('about').onclick=()=>$('guide').showModal();
$('close').onclick=()=>$('guide').close();
$('guide').onclick=e=>{
  const r=$('guide').getBoundingClientRect();
  if(e.target===$('guide')&&(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))$('guide').close();
};
$('match').onclick=()=>tune(clocks.at(q.duration),0);
$('reset').onclick=()=>tune(1,0);
$('mass').oninput=()=>{
  const map=scale();
  const value=map.toMass($('mass').valueAsNumber/10000);
  tune(Number(value.toPrecision(6)));
};
function relative(ev,canvas){
  const r=canvas.getBoundingClientRect();
  return {x:clip((ev.clientX-r.left)/r.width),y:clip((ev.clientY-r.top)/r.height)};
}
function readWave(e){
  const p=relative(e,$('wave'));
  const which=drag?drag.which:(p.y<.5?0:1);
  hover={f:p.x,which};
  if(drag){
    const max=which?q.length:q.duration;
    const crossing=which?q.horizon:q.source(q.horizon);
    const value=max*p.x;
    const snap=q.horizon>0&&value>0&&value<max&&Math.abs((value-crossing)/max*$('wave').clientWidth)<3.5;
    move(snap?crossing:value,which);redraw();playFace();
  }else if(!unit)wave();
}
function endSeek(){
  if(!drag&&!dragDial)return;
  drag=null;dragDial=false;hover=null;
  redraw();playFace();if(intent)listen();
}
function readDial(e){
  const p=relative(e,$('dial')),x=p.x-.5,y=p.y-.5;
  if(Math.hypot(x,y)<.105)return;
  let a=Math.atan2(y,x)-angle0;
  if(a<0)a+=2*Math.PI;
  if(a>(sweep/2+Math.PI))a=0;
  const value=clip(a/sweep)*q.length;
  const snap=q.horizon>=0&&Math.abs((value-q.horizon)/q.length)<.005&&value<q.length&&value>0;
  move(snap?q.horizon:value,1);
  redraw();playFace();
}
$('wave').onpointerdown=e=>{
  if(!e.isPrimary||e.button!==0||dragDial)return;
  e.preventDefault();e.currentTarget.setPointerCapture(e.pointerId);
  stop();drag={which:relative(e,$('wave')).y<.5?0:1};readWave(e);
};
$('wave').onpointermove=ev=>{if(ev.isPrimary&&!dragDial)readWave(ev);};
$('wave').onpointerleave=()=>{hover=null;if(!unit)wave();};
$('dial').onpointerdown=e=>{
  if(!e.isPrimary||e.button!==0||drag)return;
  e.preventDefault();e.currentTarget.setPointerCapture(e.pointerId);
  stop();dragDial=true;readDial(e);
};
$('dial').onpointermove=e=>{if(dragDial&&e.isPrimary)readDial(e);};
for(const id of ['dial','wave']){
  for(const type of ['pointerup','pointercancel','lostpointercapture'])$(id).addEventListener(type,endSeek);
}
let depth=0;
window.addEventListener('dragenter',e=>{
  e.preventDefault();if(e.dataTransfer.types.includes('Files')){depth++;$('drop').hidden=false;}
});
window.addEventListener('dragleave',e=>{e.preventDefault();if(--depth<=0){depth=0;$('drop').hidden=true;}});
window.addEventListener('dragover',e=>e.preventDefault());
window.addEventListener('drop',e=>{
  e.preventDefault();$('drop').hidden=true;depth=0;
  if(!$('guide').open)openClip(e.dataTransfer.files[0]);
});
window.addEventListener('keydown',e=>{
  if($('guide').open||e.ctrlKey||e.altKey||e.metaKey||drag||dragDial)return;
  const key=e.key.toLowerCase(),range=e.target.type==="range";
  if(key===' '){
    e.preventDefault();if(!e.repeat)toggle();
  }else if(key==='a'||key==='b'){
    e.preventDefault();change(key==='b'?1:0);
  }else if(!range&&['arrowleft','arrowright','home','end'].includes(key)){
    e.preventDefault();stop();
    const track=e.target===$('dial')?1:side;
    const step=(key==='arrowleft'?-1:1)*(e.shiftKey?.1:1);
    const next=key==='home'?0:key==='end'?1e6:(track?t:s)+step;
    move(next,track);
    if(t>=q.length)intent=false;
    playFace();redraw();if(intent)listen();
  }
});
window.addEventListener('resize',()=>{if(q)metrics();});
window.addEventListener('pagehide',()=>{if(intent)hold();});
new ResizeObserver(()=>{if(q)metrics();}).observe($('wave'));
loadSignal(originalSong,'回信 · 原创旋律',true);

