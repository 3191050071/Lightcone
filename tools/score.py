"""Original electronic score for the Lightcone short. No samples or model assets.
The waveguide-like bell partials, stereo impulse responses, choral pads,
crescendo noise and pulse train are synthesized here at 48 kHz.
"""
from pathlib import Path
import wave,math
import numpy as np

rng=np.random.default_rng(205611)
R=48000
F=104*R
out=np.zeros((2,F),np.float32)
rev=np.zeros_like(out)
TAU=np.pi*2.
def linear(t):return np.clip(t,0,1)
def smooth(t):
    u=linear(t)
    return u*u*(3.-2.*u)
def hz(note):return 440*2**((note-69.)/12)
def timebase(dur):return np.arange(int(R*dur),dtype=np.float64)/R
def note(t,s,p=0,send=.37):
    a=round(t*R);fr=max(0,-a);base=max(a,0)
    if base>=F:return
    n=min(len(s)-fr,F-base)
    if n<=0:return
    span=s[fr:fr+n]
    for side,x in enumerate([1.-p,1.+p]):
        v=math.sqrt(.5*x)*span
        out[side,base:base+n]+=v
        rev[side,base:base+n]+=send*v

def airy(dur,middle,width=1.,cut=12000):
    # ERB-like mist, generated solely from random Fourier phases.
    n=int(R*dur)
    f=np.fft.rfftfreq(n,1./R)
    shape=np.exp(-.53*(np.log2(np.maximum(1,f)/middle)/width)**2)
    shape*=np.exp(-(f/cut)**4)/np.sqrt(f+100.)
    x=np.fft.irfft((rng.normal(size=len(f))+1j*rng.normal(size=len(f)))*shape,n)
    return x/max(np.std(x),1.e-12)

def pad(start,dur,chord,gain=.055,attack=2.3,release=2.75,open_top=.30):
    t=timebase(dur)
    edge=smooth(t/attack)*smooth((dur-t)/release)
    for i,key in enumerate(chord):
        base=hz(key)
        pos=.77*math.sin(1.09+i*2.4)
        for j,(bend,pan) in enumerate([(-.00185,pos),(.0011,-pos*.84)]):
            ph=TAU*base*t*(1.+bend)+rng.random()*TAU
            ph+=.34*np.sin(TAU*(.086+.01*i)*t+1.39*i+j)
            breathe=.73+.26*np.sin(TAU*(.071+.019*j)*t+.65*i)
            wide=np.sin(ph)+open_top*(.69+.31*np.cos(.73*t+i))*np.sin(2.*ph+.33)
            wide+=.095*np.sin(3.0007*ph+.36)+.043*np.sin(4.002*ph+.21)
            note(start,gain*.61*wide*edge*breathe*(1.-.077*i),pan,.61)

def low(t0,dur,m,gain=.12):
    a=timebase(dur)
    freq=hz(m)
    env=smooth(a/.33)*smooth((dur-a)/1.69)
    phi=TAU*freq*a+.18*np.sin(a*.82)
    w=np.sin(phi)+.47*np.sin(phi*2.001-.3)+.16*np.sin(phi*3.001)+.067*np.sin(phi*5.0)
    note(t0,gain*w*env*(.8+.13*np.cos(a*2.23)),0,.14)
def bell(start,key,vol,life=5.,pan=0,soft=.006,glitter=1.,send=.62):
    f=hz(key)
    a=timebase(life)
    edge=smooth(a/soft)
    for j,(ratio,amp,decay) in enumerate([(1.,1.,5.35),(1.0021,.36,5.),(2.005,.245,7.55),(3.011,.074,11.),
                                         (4.126,.047,16.),(5.88,.043,14.2),(8.304,.02,25.)]):
        if ratio*f>14400:continue
        u=np.sin(f*TAU*ratio*a+.0019*np.sin(18*a)+.76*j)
        harmonic=vol*amp*(1. if j<2 else glitter)
        note(start,u*edge*harmonic*np.exp(-decay*a/life),pan if j%2==0 else -pan*.70,send)

def mallet(t0,key,vol=.052,pan=0,life=3.7):
    bell(t0,key,vol,life,pan,.019,.62,.49)
    a=timebase(.104)
    note(t0,.18*vol*airy(.104,680,.82)*np.exp(-a*59)*smooth(a/.003),pan,.25)
def strike(t0,key,vol=.155):
    a=timebase(3.8);f=hz(key)
    ph=TAU*(a*f+9*(1.-np.exp(-a*7.3))+.72*(1.-np.exp(-a*46)))
    tail=np.exp(-a*1.72)
    b=(np.sin(ph)+.41*np.sin(2.003*ph)+.17*np.sin(3.012*ph))*tail
    note(t0,b*smooth(a/.011)*vol,0,.14)
    a=timebase(.87)
    note(t0,.31*vol*airy(.87,114,.77)*np.exp(-7.*a)*smooth(a/.006),0,.31)
def breeze(end,dur,gain=.04,after=1.7,bright=1):
    for ch in range(2):
        length=dur+after
        t=timebase(length)
        edge=smooth(t/dur)**3*np.exp(-np.maximum(0,t-dur)*5.2/after)
        s=airy(length,225,1.1)*.74+airy(length,1800,1.18)*.52*bright*edge
        note(end-dur,gain*edge*s,(-1)**ch*.79,.43)
def tick(t0,val=1.,pan=0):
    a=timebase(.12)
    u=(.7*np.sin(a*TAU*1590)+.52*np.sin(a*TAU*864)+.45*airy(.12,2930,.87))
    note(t0,val*.040*u*np.exp(-a*74.)*smooth(a/.0014),pan,.32)

# Overture. The pitch material is built around D, the open fifth, and a recurring ninth.
pad(-1.35,15.3,[38,45,50,57,64],.075,3.2,3.3)
low(-.31,13.9,26,.138)
strike(.01,26,.197)
breeze(4.36,4.3,.019,2.8,.73)
bell(.91,69,.073,9.,-.4,.32,.5)
bell(3.86,76,.061,7.,.39,.073,.61)
mallet(5.82,62,.036,-.43,5.)
mallet(7.34,64,.033,.56,4.6)
pad(5.4,8.8,[48,53,57,65],.051,3.0,1.45)
breeze(11.78,4.8,.042,2.)
# The orbit lifts from the plane.
strike(12.,22,.137);low(11.1,7.6,22,.136)
pad(10.36,10.2,[34,41,50,53,60,69],.067,2.2,3.3)
pad(16.28,8.7,[36,43,50,55,64,67],.059,2.64,2.44)
low(17.2,7.,24,.108)
for i,n in enumerate([62,69,72,65,57,62,67,69,64]):
    mallet(12.04+i*1.175,n,.057 if i in [0,4,7] else .035,.6*math.cos(1.8*i),4.)
breeze(21.14,3.,.023,1.7)
bell(20.95,81,.069,3.,.15)
breeze(23.74,2.25,.034,1.27)
# The critical rays. The pulse accelerates, then breaks in two.
strike(24.,26,.11);low(23.9,14.2,26,.085)
pad(23.3,15.2,[38,45,52,53,62],.048,3.,3.01,.17)
for i in range(21):
    at=24.27+i*.78-i*i*.0109
    amp=.029+.0022*i
    mallet(at,[38,45,50,57,52,53][i%6],amp,.52*math.sin(2.*i),1.62)
    if i>8:tick(at, .34+i*.015, .74 if i%2 else -.74)
breeze(33.37,4.4,.028,2.16,.58)
bell(33.40,74,.095,4.,-.68,.017,.72)
bell(33.45,69,.089,4.,.72,.024,.67)
strike(33.48,26,.145);breeze(37.6,2.2,.018,.91)
# A single emission. Duck the ensemble for four arrivals at the exact wall
# times used by the physical display in director.cpp. The film retimes BL t.
strike(38.63,26,.24)
bell(38.63,50,.20,5.3,.74,.009,1.2)
bell(38.638,81,.055,4.8,-.23,.025,.63)
pad(38.25,18.8,[38,45,52,57,62],.0385,4.1,2.8,.30)
low(39.5,16.7,26,.067)
for ii,(onset,k,side) in enumerate([(46.,62,.52),(46.589923782,69,-.63),(51.674536962,74,-.21),(54.508078476,81,.39)]):
    bell(onset,k,[.278,.206,.167,.145][ii],5.-.31*ii,side,.006,.94,.54)
    bell(onset,k-12,.085,2.6,-side,.012,.31,.34)
    tick(onset,.4,side)
breeze(51.14,4.2,.011,1.9,.3)
breeze(54.39,2.6,.016,1.41,.8)
pad(51.08,6.3,[43,50,57,60,64],.039,3.1,1.79)
# Projector reel, two asymmetric clock trains.
low(56.9,12.2,22,.091)
pad(55.83,13.34,[34,41,50,57,60],.047,1.89,2.7)
for i in range(22):
    t=57.16+.5*i
    tick(t,1 if i%2==0 else .52,-.68)
    tick(t+.169+.002*i*i,.51,.68)
for i,n in enumerate([50,53,57,60,62,65,69,72,74,77,81]):
    mallet(57.02+.995*i,n,.050 if i%2 else .065,.57*math.sin(i*2.44),3.4)
breeze(67.81,3.2,.034,2.19)
strike(68.,24,.148);low(67.8,7.8,24,.112)
pad(66.7,9.1,[36,43,48,55,62,64],.061,1.67,2.92)
for i,n in enumerate([48,55,62,64,67,74,67,64,62,55,52,50,48]):
    mallet(68.02+.5*i,n,.061,.65*math.sin(i*.5),2.8)
breeze(74.52,2.1,.034,1.1)
# A slowly turning spiral of fifths. Two cyclic layers out of phase.
bell(75.39,76,.081,4.9,.12,.14)
breeze(77.88,2.56,.049,2.15)
pad(76.54,10.69,[38,45,50,57,64,69],.068,1.44,2.6)
pad(82.69,10.53,[34,41,50,53,57,60],.076,3.,2.22)
low(77.42,8.33,26,.128);low(84.26,8.71,22,.147)
strike(78.,26,.19)
for i in range(32):
    at=78.0+i*.478-i*i*.00184
    key=([50,57,62,64,69,64,62,57] if i<16 else [46,53,57,60,65,69,65,60])[i%8]
    mallet(at,key,.05+.035*(i%4==0),.66*math.sin(i*.63),2.59)
    if i>5:mallet(at+.24,key+12,.021,-.61*math.sin(i*.63),2.19)
for at in [80.,82.,84.,85.,86.,87.,88.,88.75,89.5,90.25]:
    strike(at,26 if at<84 else 22,.046+(at-80.)*.0062)
breeze(91.51,6.8,.071,1.9,1.)
# Resolve on open D. The right channel retains the last echo.
strike(92.0,26,.197)
pad(91.25,12.91,[38,45,50,57,64,69],.077,1.78,4.84)
low(91.8,11.8,26,.159)
bell(92.11,62,.112,7.7,-.55,.06,.78)
bell(94.22,69,.109,7.1,.49,.09,.7)
bell(96.32,76,.075,6.95,-.23,.09,.59)
bell(97.82,74,.091,5.91,.06,.033,.66)
bell(99.62,81,.036,4.43,.55,.11,.66)

# Deterministic stereo hall with early specular taps and three decay bands.
for ch in range(2):
    x=timebase(3.33)
    ir=(airy(3.33,176,1.0)*np.exp(-x*1.9)*.56+airy(3.33,900,1.33)*np.exp(-x*2.4)
        +airy(3.33,4620,.93)*np.exp(-x*4.97)*.63)
    ir*=smooth((x-.036)/.048)
    ir*=.38/math.sqrt(np.sum(ir*ir))
    for delay,gain in [(.051,.232),(.107,-.171),(.183,.149),(.266,-.114),(.351,.09),(.457,-.067)]:
        ir[int(R*(delay+.011*ch))]+=gain
    size=524288;width=size-len(ir)+1
    response=np.fft.rfft(ir,n=size)
    source=rev[ch]+.21*rev[1-ch]
    for start in range(0,F,width):
        wet=np.fft.irfft(np.fft.rfft(source[start:start+width],n=size)*response)
        n=min(F-start,size)
        out[ch,start:start+n]+=wet[:n]
env=smooth(np.arange(R)/(.032*R));out[:,:R]*=env
tail=smooth(np.arange(3*R)[::-1]/(2.8*R));out[:,-3*R:]*=tail
# A soft limiter leaves headroom for AAC.
out=np.tanh(1.65*out)*.94
print('Score RMS %.3f dB, peak %.3f dB'%(20*np.log10(np.std(out)),20*np.log10(np.max(np.abs(out)))))
dest=Path(__file__).resolve().parents[1]/'qa/film/Lightcone.wav'
dest.parent.mkdir(parents=True,exist_ok=True)
with wave.open(str(dest),'wb') as f:
    f.setparams((2,2,R,F,'NONE','PCM'))
    f.writeframes(np.rint(out.T*32767).astype('<i2').tobytes())

