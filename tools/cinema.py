"""Render the original short directly from the numerical instruments.
The native executable is independent of this optional Python/FFmpeg pipeline.
Usage: python tools/cinema.py qa/film/proof.mp4 --w 1024 --fps 24 --spp 2
"""
from pathlib import Path
import argparse,os,subprocess,shutil,sys,time

base=Path(__file__).resolve().parents[1]
os.chdir(base)
ff=shutil.which('ffmpeg') or next((base/'qa/deps/imageio_ffmpeg/binaries').glob('ffmpeg*.exe'),None)
if not ff:raise SystemExit('Install FFmpeg or use imageio-ffmpeg in qa/deps.')
parser=argparse.ArgumentParser()
parser.add_argument("dest",type=Path)
parser.add_argument("--w",type=int,default=2560)
parser.add_argument("--fps",type=int,default=60)
parser.add_argument("--spp",type=int,default=6)
parser.add_argument("--crf",type=int,default=16)
parser.add_argument("--preset",default='fast')
parser.add_argument("--start",type=int,default=0)
parser.add_argument("--stop",type=int,default=None)
parser.add_argument("--letter",action="store_true")
args=parser.parse_args()
length=45 if args.letter else 104
if args.stop is None:args.stop=length
if args.dest.exists():raise SystemExit(f"Destination already exists: {args.dest}")
if not 0<=args.start<args.stop<=length or args.w%32:raise SystemExit("Invalid frame range or width")
args.dest.parent.mkdir(exist_ok=True,parents=True)
dest=args.dest.absolute()
job=Path("qa")/("letter" if args.letter else "film")
log=job/(args.dest.stem+"-render.log")
audio=job/("Received.wav" if args.letter else "Lightcone.wav")
title="光锥 · 回信" if args.letter else "光锥 · 一次闪光，四次抵达"
w=args.w;h=w*9//16;fps=args.fps
raw=[str(base/('out/return.exe' if args.letter else 'out/director.exe')),'video',str(w),str(fps),str(args.spp),str(fps*args.start),str(fps*args.stop)]
compress=[str(ff),'-nostdin','-hide_banner','-loglevel','error','-n','-f','rawvideo','-pix_fmt','bgra',
          '-video_size',f'{w}x{h}','-framerate',str(fps),'-i','pipe:0']
if audio.exists():
    compress+=['-ss',str(args.start),'-t',str(args.stop-args.start),'-i',str(audio),
               '-map','0:v','-map','1:a','-c:a','aac','-b:a','256k','-ar','48000']
if args.letter and audio.exists():compress+=['-af','volume=0.5']
compress+=['-vf','scale=out_color_matrix=bt709:in_range=full:out_range=tv,format=yuv420p',
           '-pix_fmt','yuv420p','-c:v','libx264','-threads','9','-preset',args.preset,'-crf',str(args.crf),
           '-colorspace','bt709','-color_trc','bt709','-color_primaries','bt709','-movflags','+faststart',
           '-metadata','title='+title,'-metadata','artist=Lightcone',
           '-metadata','comment=Original procedural rendering. Star maps: NASA Goddard Space Flight Center Scientific Visualization Studio.',
           str(dest)]
st=time.monotonic()
flags=subprocess.CREATE_NO_WINDOW|subprocess.BELOW_NORMAL_PRIORITY_CLASS
with log.open('wb') as report:
    with subprocess.Popen(raw,stdout=subprocess.PIPE,stderr=report,creationflags=flags) as renderer:
        with subprocess.Popen(compress,stdin=renderer.stdout,creationflags=flags) as encoder:
            renderer.stdout.close()
            enc=encoder.wait()
        gen=renderer.wait()
if enc or gen:raise SystemExit(f"{log} failed: encoder={enc}, renderer={gen}")
print(f"RENDER_OK {dest} {w}x{h} {fps} fps {args.spp} spp {dest.stat().st_size} bytes {(time.monotonic()-st):.1f} s")

