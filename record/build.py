"""Assemble the self-contained offline record. The native tools render the disc."""
from pathlib import Path
import base64,subprocess,shutil,sys
root=Path(__file__).resolve().parents[1]
source=root/'record'
assets=root/'qa/record'
assets.mkdir(exist_ok=True,parents=True)
cover=assets/'disc.jpg'
if not cover.exists():
    raw=root/'release/Wallpapers/02_Vortex.png'
    ff=shutil.which('ffmpeg') or next((root/'qa/deps/imageio_ffmpeg/binaries').glob('ffmpeg*.exe'),None)
    if not raw.exists() or not ff:raise SystemExit('Build 02_Vortex via tools/stills.ps1 -Destination release/Wallpapers, and supply FFmpeg.')
    subprocess.run([ff,'-hide_banner','-nostdin','-loglevel','error','-i',raw,'-frames:v','1','-vf','scale=2240:1260:flags=lanczos','-q:v','2','-pix_fmt','yuvj444p','-n',cover],check=True)
def read(name):return (source/name).read_text(encoding='utf-8')
def encode(path):return base64.b64encode(path.read_bytes()).decode('ascii')
text=read('index.html').replace('/*STYLE*/',read('record.css')).replace('/*CLOCKS*/',read('clocks.js')).replace('/*SCRIPT*/',read('deck.js'))
text=text.replace('{{DISC}}',encode(cover)).replace('{{PCM}}',encode(root/'data/letter.pcm'))
destination=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else (assets/'Return-Signal.html')
destination.write_text(text,encoding='utf-8',newline='\n')
print("EMBED_OK",destination.stat().st_size)

