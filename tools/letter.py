"""Return Signal. Original 24-second transmission, 80 bpm, eight bars.
Writes the compact PCM resource and an optional reference WAV. No samples."""
from pathlib import Path
import sys, wave, math
import numpy as np
root=Path(__file__).resolve().parents[1]
rate=48000
length=24
n=length*rate
rng=np.random.default_rng(39043)
turn=2*np.pi
mix=np.zeros((2,n));send=np.zeros_like(mix)
def wheel(t):return np.clip(t,0,1)**2*(3-2*np.clip(t,0,1))
def freq(p):return 440.*2**((p-69)/12)
def seconds(d):return np.arange(int(rate*d))/rate
def place(t,data,level=1.,pan=0.,room=.44):
    a=int(round(t*rate))
    m=min(n-a,len(data))
    if m<=0:return
    for j,s in enumerate([1-pan,1+pan]):
        sig=data[:m]*level*math.sqrt(.5*s)
        mix[j,a:a+m]+=sig
        send[j,a:a+m]+=sig*room
def bell(when,key,vol=1.,pan=0,lifetime=3.8,soft=.007,brush=1.):
    x=seconds(lifetime)
    f=freq(key)
    waveform=np.zeros_like(x)
    for i,(multiple,amp,decay) in enumerate([(1.,1.,5.1),(1.0016,.29,4.75),(2.0023,.42,7.1),(3.004,.27,9.9),(4.017,.095,13),
                                               (5.45,.047,19),(6.88,.082,13),(9.13,.021,20),(11.13,.005,16)]):
        phi=turn*f*multiple*x-.03*np.exp(-x*22)*multiple+(.066*i)**2
        waveform+=np.sin(phi)*amp*(1 if i<2 else brush)*np.exp(-decay*x/lifetime)
    place(when,waveform*wheel(x/soft),.177*vol,pan,.81)
def glass(t0,key,level,duration,attack=.95):
    t=seconds(duration)
    gain=wheel(t/attack)*wheel((duration-t)/(duration*.53))
    for k,off in enumerate([-.00176,.00083,.0029]):
        f=freq(key)*(1+off)
        phase=turn*t*f+rng.uniform(.1,6.)+.13*np.sin(turn*t*.56+k)
        breathe=.75+.25*np.sin(turn*.31*t+k*1.3+t0)
        y=np.sin(phase)+(.41+.15*breathe)*np.sin(2*phase+.21)+.16*np.sin(3*phase)+.045*np.sin(5*phase+.1)
        place(t0,y*gain*breathe,.037*level,(-.81,.41,.87)[k],.54)
def anchor(t0,key,dur):
    t=seconds(dur)
    f=freq(key)
    ph=turn*f*t+.32*np.sin(2*t)
    s=np.sin(ph)+.36*np.sin(ph*2.0003)+.17*np.sin(ph*3.001)+.049*np.sin(ph*4.0007)
    place(t0,s*wheel(t/.35)*wheel((dur-t)/(dur*.6)),.098,0,.37)
# A recurring open fifth. The last three notes arrive after horizon crossing.
progression=[(50,57,64,66,73),(47,57,62,66,71),(43,55,62,69,71),(45,57,61,64,71),
             (50,57,62,66,73),(47,54,62,66,69),(43,55,62,66,71),(50,57,64,66,69)]
for i,(bass,*voices) in enumerate(progression):
    start=i*3.
    anchor(start,bass,4.22)
    for k,pitch in enumerate(voices):
        glass(start+.083*k,pitch,(.75,.94,.76,.45)[k]*(.79 if i<2 else 1.),4.92)
    for k,col in enumerate([0,1,3,1,2,1,3,1]):
        t=start+.375*k
        if t<4 or t>20.94:continue
        bell(t+.014,voices[col]+12,.155 if k%2==0 else .092,math.cos(k*1.72)*.76,1.76,.019,.56)
# Solo line on a struck, slightly inharmonic resonator.
lead=[
 (.18,81,1.0),(.93,88,.71),(1.68,86,.76),(2.06,81,.48),(2.81,78,.56),
 (3.18,83,.92),(4.31,78,.68),(5.07,76,.58),(5.80,74,.42),
 (6.18,79,.93),(6.93,86,.65),(7.68,90,.82),(8.43,88,.46),
 (9.18,85,.88),(10.3,81,.65),(11.06,76,.47),(11.81,78,.42),
 (12.18,81,1.09),(12.93,88,.84),(13.68,86,.95),(14.06,81,.52),(14.81,78,.57),
 (15.18,83,.98),(16.3,90,.72),(17.05,93,.7),(17.81,90,.55),
 (18.18,88,.98),(18.93,86,.68),(19.67,83,.80),(20.43,79,.59),
 (21.18,81,.79),(21.56,88,.64),(22.31,86,1.05),(23.06,93,.47)]
for i,(when,key,amp) in enumerate(lead):
    bell(when,key,amp,.33*math.sin(i*1.64),4.27,.004)
    if i%3==0:bell(when+.014,key-12,amp*.43,-.4*math.sin(i*1.64),3.86,.022,.46)
for when in [3.9,9.8,16.4]:
    t=seconds(2.6)
    f=np.fft.rfftfreq(len(t),1/rate)
    shape=np.exp(-.68*(np.log2(np.maximum(f,1)/3500)/1.21)**2)
    a=np.fft.irfft(shape*(rng.normal(size=len(f))+1j*rng.normal(size=len(f))),len(t))
    place(when,(a/np.std(a))*wheel(t/2.12)*wheel((2.6-t)/.62),.008,0,.5)
for ch in range(2):
    m=int(3.6*rate)
    t=np.arange(m)/rate
    noise=rng.normal(size=m)
    impulse=np.cumsum(np.pad(noise,(1,0)))[7:]-np.cumsum(np.pad(noise,(1,0)))[:-7]
    ir=impulse*np.exp(-2.03*t[6:])*wheel(t[6:]/.088)
    ir/=np.linalg.norm(ir)
    size=1<<math.ceil(math.log2(n+m))
    dry=send[ch]+.17*send[1-ch]
    mix[ch]+=.38*np.fft.irfft(np.fft.rfft(dry,size)*np.fft.rfft(ir,size),size)[:n]
t=seconds(24)
mix*=wheel(t/.09)*wheel((24.-t)/.37)
mix=np.tanh(mix*1.49)
mix*=.87/np.max(np.abs(mix))
out=(mix.T*32767.).round().astype('<i2').tobytes()
if '--resource' in sys.argv:(root/'data/letter.pcm').write_bytes(out)
target=root/'qa/letter'
target.mkdir(parents=True,exist_ok=True)
with wave.open(str(target/'Sent.wav'),'wb') as w:
    w.setparams((2,2,rate,n,'NONE','not compressed'))
    w.writeframes(out)
print('SENT',len(out),np.max(np.abs(mix)),20*np.log10(np.std(mix)))
