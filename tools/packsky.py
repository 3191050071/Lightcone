"""Encode the published stellar irradiance layers for direct GPU lookup.
Uses CPU peak localization on the rasterized star survey, not a catalog of IDs.
"""
import struct
from catalog import BASE,ART,SIZES,source
import numpy as np
import OpenEXR

def read(k):
    filename=k+"_2020_4k_gal.exr"
    path=source(filename,SIZES[filename])
    sky=OpenEXR.File(str(path)).channels()["RGB"].pixels.astype(np.float32)
    assert sky.shape==(2048,4096,3) and np.isfinite(sky).all()
    return sky

def peaks():
    c=read("hiptyc")
    v=c.max(axis=2)
    ok=v>.005
    for j,k in [(j,k) for j in [-1,0,1] for k in [-1,0,1] if j or k]:
        adjacent=np.roll(v,(j,k),axis=(0,1))
        ok&=(v>adjacent) if (j,k)<(0,0) else (v>=adjacent)
    y,x=np.where(ok)
    # Collect flux and first moments over a three by three neighborhood.
    flux=np.zeros((y.size,3),np.float32)
    ox=np.zeros_like(flux[:,0]);oy=ox.copy();z=ox.copy()
    for j in [-1,0,1]:
        for k in [-1,0,1]:
            a=c[np.clip(y+j,0,2047),(x+k)%4096]
            w=a.max(axis=1)
            flux+=a
            ox+=k*w;oy+=j*w;z+=w
    # A cell contains at most four disjoint 8-connected local maxima.
    index=(y//4)*1024+(x//4)
    locx=np.clip(x%4+.5+np.clip(ox/z,-.49,.49),0,4)
    locy=np.clip(y%4+.5+np.clip(oy/z,-.49,.49),0,4)
    brightness=np.maximum(.0001,flux.max(axis=1)*np.cos((y+.5)/2048*np.pi-np.pi/2))
    tone=(flux[:,0]-flux[:,2])/flux.max(axis=1)
    def byte(x):return np.clip(np.rint(x),0,255).astype('<u4')
    code=byte(locx*63.75) | byte(locy*63.75)<<8
    code|=byte(1+np.log2(1+brightness*300)*21.8)<<16
    code|=byte(127.5+127.5*tone)<<24
    assert np.bincount(index).max()<=4
    order=np.argsort(index)
    pairs=np.stack([index[order],code[order]],axis=1).astype('<u4')
    print('peak count',len(pairs),'brightness',np.quantile(brightness,[.05,.25,.5,.75,.90,.99,.999,1]))
    return pairs

def diffuse():
    c=read("milkyway")
    lum=np.maximum(.000001,c.mean(axis=2))
    ratios=c/lum[:,:,None]
    print("diffuse",np.quantile(lum,[.01,.10,.50,.80,.95,.99,.999,1]))
    print("r b",np.quantile(ratios[:,:,0],[.05,.50,.95]),np.quantile(ratios[:,:,2],[.05,.50,.95]))
    # 8-bit logarithmic mean radiance + two four-bit chromaticities.
    def nibble(x):return np.clip(np.rint((x-.4)*12.5),0,15).astype('<u2')
    word=np.clip(np.rint(np.log2(1+lum*32768)*17),0,255).astype('<u2')
    word|=nibble(ratios[:,:,0])<<8
    word|=nibble(ratios[:,:,2])<<12
    return word
if __name__=="__main__":
    stars=peaks()
    mw=diffuse()
    with (ART/"sky.lc").open("wb") as f:
        f.write(struct.pack("<4sIII",b"LCG1",4096,2048,len(stars)))
        f.write(mw.tobytes())
        f.write(stars.tobytes())
    print('sky.lc', (ART/"sky.lc").stat().st_size)

