"""Prepare a local copy of two linear, galactic coordinate NASA SVS sky layers.
The original publication and links are documented in docs/SOURCES.md.
No downloads are performed by the executable.
"""
from pathlib import Path
from urllib.request import Request,urlopen
from concurrent.futures import ThreadPoolExecutor
import sys,hashlib,time
BASE=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(BASE/"qa/deps"))
DATA=BASE/"qa/sky"
ART=BASE/"data"
DATA.mkdir(parents=True,exist_ok=True)
ART.mkdir(parents=True,exist_ok=True)
URL="https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000/a004800/a004851/"
SIZES={"hiptyc_2020_4k_gal.exr":19023968,"milkyway_2020_4k_gal.exr":34771211}
DIGEST={
    "hiptyc_2020_4k_gal.exr":"7ddcebdd7f29815a32dffc62b57223adc351a0b3ae6badba38748e13a648892e",
    "milkyway_2020_4k_gal.exr":"fad63b36aa632c691d521cd9d8b828de9d29b4c2784276eec44e54c6cb159a49",
}
def source(name,size):
    path=DATA/name
    alt=BASE/"qa/catalog"/name
    if alt.exists() and alt.stat().st_size==size:path=alt
    if not path.exists() or path.stat().st_size!=size:
        chunk=512*1024
        pieces=DATA/("chunks-"+name)
        pieces.mkdir(exist_ok=True)
        def download(lo):
            hi=min(size,lo+chunk)-1
            cache=pieces/str(lo)
            if cache.exists() and cache.stat().st_size==hi-lo+1:
                return cache.read_bytes()
            for attempt in range(6):
                try:
                    req=Request(URL+name,headers={"Range":f"bytes={lo}-{hi}","Accept-Encoding":"identity"})
                    with urlopen(req,timeout=15) as reply:
                        assert reply.status==206
                        assert reply.headers["Content-Range"]==f"bytes {lo}-{hi}/{size}"
                        part=reply.read()
                    assert len(part)==hi-lo+1
                    cache.write_bytes(part)
                    if lo%(chunk*10)==0:print(name,lo,len(part),flush=True)
                    return part
                except Exception as err:
                    if attempt==5:raise
                    print('retry',name,lo,repr(err),flush=True)
                    time.sleep(1+attempt)
        with ThreadPoolExecutor(max_workers=5) as pool:
            raw=b"".join(pool.map(download,range(0,size,chunk)))
        assert len(raw)==size and raw[:4]==b"\x76\x2f\x31\x01"
        path.write_bytes(raw)
    code=hashlib.sha256(path.read_bytes()).hexdigest()
    if code!=DIGEST[name]:
        raise ValueError(f"Unexpected source file contents for {name}, check publication revision.")
    print(path.name,code,flush=True)
    return path
if __name__=="__main__":
    for k,v in SIZES.items():
        if len(sys.argv)==1 or k.startswith(sys.argv[1]):source(k,v)

