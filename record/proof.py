"""Optional rendering and layout checks. Publishes nothing and uses a fresh browser context."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import os,sys
folder=Path(__file__).resolve().parents[1]/"qa/record"
target=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else folder/"Return-Signal.html"
with sync_playwright() as p:
    browser=p.chromium.launch(channel="chrome",headless=True,args=['--mute-audio'])
    page=browser.new_page()
    page.on("pageerror",lambda e: print("ERROR",str(e)))
    page.on("console",lambda m:print(m.type,m.text[:190]) if m.type in ["warning","error"] else None)
    page.goto(target.as_uri())
    page.wait_for_timeout(650)
    for w,h in [(1440,900),(390,844),(1280,720),(2560,1440),(360,740),(768,1024),(932,430)]:
        page.set_viewport_size({"width":w,"height":h})
        page.wait_for_timeout(100)
        page.evaluate("plotBase=null;redraw();")
        print(w,h,page.evaluate("()=>[document.body.scrollWidth,document.body.scrollHeight, ...['#visual','.copy','#cover'].map(q=>{let r=document.querySelector(q).getBoundingClientRect();return [r.x,r.y,r.width,r.height].map(Math.round)})]"))
        page.screenshot(path=folder/f"layout-{w}.png",full_page=True)
    browser.close()
