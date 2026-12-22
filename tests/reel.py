"""Quantify timing, brightness and frame-to-frame changes on the encoded copy."""
import sys,subprocess as sp,shutil
from pathlib import Path
import numpy as np
ff=shutil.which('ffmpeg') or next(Path('qa/deps/imageio_ffmpeg/binaries').glob('ffmpeg*.exe'))
movie=sys.argv[1]
fps=int(sys.argv[2])
letter='--letter' in sys.argv
cmd=[str(ff),'-xerror','-hide_banner','-loglevel','error','-nostdin','-i',movie,'-vf','scale=192:108:flags=area,format=gray','-f','rawvideo','pipe:1']
prev=None
luma=[];change=[]
with sp.Popen(cmd,stdout=sp.PIPE) as p:
    while True:
        b=p.stdout.read(192*108)
        if not b:break
        r=np.frombuffer(b,np.uint8).astype(np.float32)
        luma.append(float(np.mean(r)))
        change.append(0 if prev is None else float(np.mean(abs(r-prev))))
        prev=r
    rc=p.wait()
t=np.arange(len(luma))/fps
print("Frames",len(t),"duration",len(t)/fps,"read rc",rc)
assert rc==0 and len(t)==fps*(45 if letter else 104)
change=np.asarray(change);luma=np.asarray(luma)
bounds=[(0,5),(5,14),(14,21),(21,24),(24,32),(32,36.65),(36.65,42),(42,45)] if letter else [(0,12),(12,24),(24,38),(38,57),(57,68),(68,75),(75,78),(78,92),(92,104)]
for a,b in bounds:
    mask=(t>a+.10)&(t<b-.12)
    high=mask&(change>np.quantile(change[mask],.99))
    print('%03d-%03d s   avg %.1f   delta p50 %.2f  p99 %.2f  max %.2f @ %.3f s'%(a,b,np.mean(luma[mask]),
         np.median(change[mask]),np.quantile(change[mask],.99),np.max(change[mask]),np.argmax(change*mask)/fps))
if letter:assert luma[(t>.5)&(t<43.3)].min()>1.
else:assert luma[(t<103.1)&(abs(t-57)>.17)&(abs(t-75)>.17)&(abs(t-92)>.22)&(abs(t-38)>.22)].min()>1.
print('MOVIE_OK')

