"""Decode the native test's AAC track and correlate with an independently
calculated frequency sweep. Compare the audio delay with the first video PTS.
The extra --letter option uses the clean Received.wav for the 4K master.
"""
from pathlib import Path
import sys,subprocess as sp,shutil,math,re,wave
import numpy as np
ff=shutil.which('ffmpeg') or next(Path('qa/deps/imageio_ffmpeg/binaries').glob('ffmpeg*.exe'))
report=Path('qa/reports/native.txt')
movie=sys.argv[1] if len(sys.argv)>1 else next(l[7:] for l in report.read_text(encoding='utf8').splitlines() if l.startswith('LETTER '))
rate=48000
cmd=[str(ff),'-hide_banner','-nostdin','-xerror','-i',movie,'-map','0:a:0','-ac','1','-ar',str(rate),'-f','f32le','pipe:1']
track=sp.run(cmd,stdout=sp.PIPE,stderr=sp.PIPE,check=True)
audio=np.frombuffer(track.stdout,dtype='<f4').astype(np.float64)
def pts(kind):
    listing=[s for s in track.stderr.decode(errors='replace').split('\n') if kind+': ' in s and 'Stream #' in s]
    m=re.search(r'start:?\s*(\d+\.?\d*)',listing[0])
    return float(m.group(1)) if m else 0.
if '--letter' in sys.argv:
    with wave.open('qa/letter/Received.wav') as sound:
        data=np.frombuffer(sound.readframes(sound.getnframes()),'<i2').astype(float)
        ref=data.reshape(-1,2).mean(axis=1)/32768
else:
    unit=1.3271244e20*1.e6/299792458.**3
    stop=.12
    def until(r):return 2./3*r*np.sqrt(r/2)
    def v(r):
        x=np.sqrt(.5*r)
        return (-until(r)+r-4*x+4*np.log1p(x))*math.sqrt(.975)*unit
    lo=stop;hi=16.
    for _ in range(60):
        r=(lo+hi)*.5
        if v(stop)-v(r)>1.5:hi=r
        else:lo=r
    duration=(until(r)-until(stop))*unit
    t=np.arange(len(audio))/rate-.65
    q=np.maximum(0.,duration-t)/unit+until(stop)
    r=np.cbrt(4.5*q*q)
    source=1.5+v(r)-v(stop)
    ref=(np.sin(2*np.pi*440*source)+.53*np.sin(2*np.pi*697*source))*np.exp(-3*np.mod(source*3,1))
    ref[(t<=0)|(t>=duration)]=0.
size=1<<((len(audio)+len(ref)-1).bit_length())
corr=np.fft.irfft(np.fft.rfft(audio,size)*np.conj(np.fft.rfft(ref,size)),size)
corr/=np.linalg.norm(audio)*np.linalg.norm(ref)
index=int(np.argmax(corr))
shift=index if index<len(audio) else index-size
offset=shift/rate+pts('Audio')-pts('Video')
print('Peak normalized correlation %.6f, waveform lag %d samples, audio PTS %.6f, video PTS %.6f'%(corr[index],shift,pts('Audio'),pts('Video')))
print('Net A/V offset %.4f ms'%(offset*1000))
if abs(offset)>.005 or corr[index]<.91:raise SystemExit('Unexpected sync')
print('SYNC_OK')
