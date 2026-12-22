"""Test real file:// playback, interaction, sample accuracy, import and offline behavior."""
from playwright.sync_api import sync_playwright
from pathlib import Path
from array import array
import sys,math,wave,struct,io,os,time
def wait(page,expr):
    until=time.monotonic()+9
    while time.monotonic()<until:
        if page.evaluate("Boolean("+expr+")"):return
        page.wait_for_timeout(45)
    raise AssertionError((expr,page.evaluate("[t,s,side,intent,busy,ctx?.state,document.querySelector('#notice').textContent]")))
root=Path(__file__).resolve().parents[1]
qa=root/'qa'/'record'
qa.mkdir(parents=True,exist_ok=True)
target=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else qa/'Return-Signal.html'
channel=sys.argv[2] if len(sys.argv)>2 else 'chrome'
def tone(sec,rate):
    x=io.BytesIO()
    with wave.open(x,'wb') as f:
        f.setparams((1,2,rate,0,'NONE','not compressed'))
        f.writeframes(array('h',(round(9999*math.sin(2*math.pi*440*i/rate)) for i in range(round(sec*rate)))).tobytes())
    return x.getvalue()
def compare(name,count):
    with wave.open(str(name),'rb') as f:
        assert f.getnchannels()==2 and f.getframerate()==48000
        assert f.getsampwidth()==2 and f.getnframes()==count,(f.getparams(),count)
        return array('h',f.readframes(count))
with sync_playwright() as p:
    errors=[]
    browser=p.chromium.launch(channel=channel,headless=True,args=['--mute-audio'])
    ctx=browser.new_context(viewport={'width':1440,'height':900},accept_downloads=True,offline=True)
    pg=ctx.new_page()
    pg.set_default_timeout(9000)
    pg.on('pageerror',lambda e: errors.append(str(e)[:200]))
    pg.on("console",lambda m:errors.append(m.text[:200]) if m.type=='error' else None)
    pg.on('request',lambda r:errors.append("Remote request "+r.url[:70]) if r.url.startswith(('http:','https:')) else None)
    pg.goto(target.as_uri())
    ev=pg.evaluate
    def ready(): wait(pg,"!busy && heard && !document.querySelector('#save').disabled")
    def download(label):
        ready()
        with pg.expect_download() as dl:pg.click('#save')
        fn=qa/(channel+'-'+label+'.wav')
        dl.value.save_as(fn)
        print("WAVE",dl.value.suggested_filename,fn.stat().st_size)
        return fn
    ready()
    print("Offline open",channel,ev("[q.duration,q.length,q.horizon,q.inside,q.rate(0)]"))
    assert not errors,errors
    received=compare(download('default'),2038509)
    ref=root/'qa'/'letter'/'Received.wav'
    if ref.is_file():
        with wave.open(str(ref),'rb') as f:
            f.setpos(31200)
            expected=array('h',f.readframes(2038509))
        delta=max(abs(a-b) for a,b in zip(received,expected,strict=True))
        print("Native WAV cross-check",len(received),"samples, max",delta)
        assert delta<=1
    pg.click('#play');wait(pg,"t>.2 && t<2 && unit && ctx.state==='running'")
    pg.keyboard.press('Space')
    assert ev('!intent&&!unit')
    u=ev('s')
    pg.keyboard.press('a')
    assert ev("side===0 && Math.abs(s-"+repr(u)+")<1e-10")
    pg.click('#play');wait(pg,"unit&&unit.channel===0")
    pg.click('#fall');wait(pg,"unit&&unit.channel===1")
    assert ev("s>=0 && Math.abs(q.source(t)-s)<1e-8")
    pg.click('#play')
    pg.click('#jump')
    wait(pg,"unit&&unit.channel===1&& t>33.98 && t<35.9")
    wait(pg,"t>q.horizon && document.querySelector('#where').textContent==='视界内'")
    pg.click('#play')
    print("Continuous horizon, A/B, keyboard",ev("[s,t,q.rate(t)]"))
    pg.screenshot(path=qa/(channel+'-inside.png'))
    w=pg.locator('#wave').bounding_box()
    def hit(f,x):pg.mouse.click(w['x']+w['width']*f,w['y']+w['height']*x)
    hit(.375,.23);assert abs(ev('s')-9)<.05
    hit(.5,.77);assert abs(ev('t')-.5*ev("q.length"))<.05
    rect=pg.locator('#dial').bounding_box()
    pg.mouse.click(rect['x']+rect['width']*.5,rect['y']+rect['height']*.11)
    assert abs(ev('t/q.length')-.5)<.003
    hit(.999,.77)
    pg.click('#play')
    wait(pg,'!intent && t===q.length')
    pg.click('#play');wait(pg,'intent && t>.10 && t<.85')
    pg.click('#play')
    pg.click('#match');ready()
    assert ev('Math.abs(q.length-57.25227365555)<1e-8 && Math.abs(q.horizon)<1e-9 && Math.abs(q.start-2)<1e-11')
    compare(download('match'),2748110)
    pg.screenshot(path=qa/(channel+'-match.png'))
    pg.click('#reset')
    pg.locator('#mass').focus()
    pg.keyboard.press('End')
    wait(pg,'q.mass>11')
    pg.click('#play')
    wait(pg,'unit&&intent&&q.mass>11')
    slider=pg.locator('#mass').bounding_box()
    y=slider['y']+.5*slider['height']
    pg.mouse.move(slider['x']+slider['width']-.6,y)
    pg.mouse.down();pg.mouse.move(slider['x']+1,y,steps=14);pg.mouse.up()
    wait(pg,'unit && q.mass<.251')
    pg.click('#play')
    assert ev('!busy && heard[0].length===Math.ceil(q.length*48000)')
    compare(download('last'),math.ceil(ev('q.length')*48000))
    print('Rapid mass drag',ev("[mass,q.length,t,s]"))
    pg.click('#about');assert pg.is_visible('dialog')
    pg.keyboard.press('Escape');assert not pg.is_visible('dialog')
    pg.click('#mute');assert ev('volume===0')
    pg.click('#mute');assert ev('volume>0')
    def upload(data,name='校准 音调.wav'):
        pg.set_input_files('#upload',{'name':name,'mimeType':'audio/wav','buffer':data})
    upload(tone(4,44100))
    wait(pg,'!original && !busy && Math.abs(q.duration-4)<.002')
    values=compare(download('mono'),math.ceil(ev('q.length')*48000))
    assert values[::2]==values[1::2]
    left=values[::2]
    rising=sum(x<=0<y for x,y in zip(left,left[1:]))
    print("Mono 44.1 kHz 440 Hz count",rising)
    assert abs(rising-1760)<=1
    upload(tone(.1,48000))
    wait(pg,"document.querySelector('#notice').textContent.includes('短于')")
    upload(b'empty-data','bad.wav')
    wait(pg,"document.querySelector('#notice').textContent.includes('读不了')")
    assert ev("!original&&Math.abs(q.duration-4)<.002")
    pg.evaluate("""data=>{
        const drop=new DataTransfer();
        drop.items.add(new File([Uint8Array.from(atob(data),x=>x.charCodeAt(0))],'拖入测试.wav',{type:'audio/wav'}));
        window.dispatchEvent(new DragEvent('drop',{dataTransfer:drop,bubbles:true}));
    }""", __import__('base64').b64encode(tone(.5,48000)).decode())
    wait(pg,'!original && !busy && q.duration===.5')
    upload(tone(31,8000))
    wait(pg,'!busy && q.duration===30')
    pg.click('#restore');ready()
    assert ev('q.mass===1&&original&&q.duration===24')
    print("Import/drop/failure/truncate/restore OK")
    assert not errors,errors
    mobile=browser.new_context(viewport={'width':390,'height':844},device_scale_factor=2,has_touch=True,is_mobile=True,offline=True)
    phone=mobile.new_page()
    phone.on('pageerror',lambda e:errors.append(str(e)[:200]))
    phone.goto(target.as_uri())
    wait(phone,"!busy")
    phone.tap('#match');wait(phone,"!busy && q.start<2.01")
    phone.tap('#jump');wait(phone,"!!unit && t>.12")
    phone.tap('#play');phone.tap('#ship')
    phone.tap('#wave',position={'x':110,'y':10})
    assert phone.evaluate("!intent && t>5 && side===0")
    phone.screenshot(path=qa/(channel+'-mobile.png'),full_page=True)
    print("Touch emulation",phone.evaluate("[s,t,side]"))
    assert not errors,errors
    browser.close()
    print('OFFLINE_RECORD_OK')

