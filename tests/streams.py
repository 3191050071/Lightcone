"""Optional codec tests. Generate audio fixtures from the original score."""
import subprocess as sp
import shutil
from pathlib import Path
ff=shutil.which('ffmpeg') or next(Path('qa/deps/imageio_ffmpeg/binaries').glob('ffmpeg*.exe'))
base=Path('qa/letter')
base.mkdir(parents=True,exist_ok=True)
raw=['-nostdin','-loglevel','error','-f','s16le','-ar','48000','-ac','2','-i','data/letter.pcm']
cases=[
    ('mp3',['-t','6','-ar','44100','-c:a','libmp3lame','-b:a','192k']),
    ('m4a',['-t','5.5','-ar','48000','-c:a','aac','-b:a','192k']),
    ('wav',['-t','3.45','-ar','96000','-c:a','pcm_s24le']),
    ('source.wav',['-c:a','pcm_s16le'])]
fixtures=[]
for ext,args in cases:
    path=base/('fixture.'+ext)
    sp.run([ff]+raw+args+['-y',path],check=True)
    fixtures.append(path)
sp.run([Path('out/audio.exe')]+fixtures,check=True)
