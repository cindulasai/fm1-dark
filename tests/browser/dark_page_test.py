# SPDX-License-Identifier: GPL-3.0-only
# Optional acceptance test: requires Playwright and Chromium; serve a built Dark site first.
from pathlib import Path
import argparse,json,hashlib,urllib.request,urllib.parse
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[2]
parser=argparse.ArgumentParser(description="Exercise the real FM1 Dark package in its browser emulator.")
parser.add_argument("--url",default="http://127.0.0.1:8766/")
parser.add_argument("--output",type=Path,default=ROOT/"build/browser-check")
parser.add_argument("--firmware",type=Path,default=ROOT/"dist/fm1-dark.fwsc")
parser.add_argument("--new-bank",action="store_true")
args=parser.parse_args();out=args.output;out.mkdir(parents=True,exist_ok=True)
URL=args.url.rstrip("/")+"/"
manifest=json.loads(urllib.request.urlopen(URL+"release.json").read())
expected_sha=hashlib.sha256(args.firmware.read_bytes()).hexdigest()
assert manifest["firmware_sha256"]==expected_sha,"The page serves a different package"
HOOK="""(() => {const orig=WebAssembly.instantiate;WebAssembly.instantiate=async function(...a){const r=await orig.apply(WebAssembly,a);if(r.instance?.exports.panel_hit)window.__panel=r.instance.exports;return r;};const c=AudioNode.prototype.connect;AudioNode.prototype.connect=function(dest,...rest){if(window.AudioWorkletNode&&this instanceof AudioWorkletNode&&!this.__tap){this.__tap=true;const a=this.context.createAnalyser();a.fftSize=2048;c.call(this,a);const b=new Float32Array(2048);window.__darkPeak=()=>{a.getFloatTimeDomainData(b);return b.reduce((m,x)=>Math.max(m,Math.abs(x)),0)}}return c.call(this,dest,...rest)}})();"""
with sync_playwright() as p:
 browser=p.chromium.launch(headless=True,args=["--autoplay-policy=no-user-gesture-required"])
 context=browser.new_context(viewport={"width":1440,"height":1200});context.add_init_script(HOOK)
 page=context.new_page();errors=[];page.on("pageerror",lambda e:errors.append(str(e)))
 packages=[]
 page.on("response",lambda response: packages.append(response) if urllib.parse.urlsplit(response.url).path.endswith(".fwsc") else None)
 page.goto(URL,wait_until="networkidle");f=next(f for f in page.frames if "/emu/" in f.url)
 def key(k):
  page.keyboard.down(k);page.wait_for_timeout(180);page.keyboard.up(k);page.wait_for_timeout(500)
 def start():
  f.locator("#start").click();f.wait_for_function("() => /^FM1 Dark · 160 MHz/.test(document.querySelector('#status').textContent)",timeout=60000);page.wait_for_timeout(2000)
  if not f.locator("#big").is_visible(): f.locator("#bigscreen").click()
  f.locator("#big").click()
 def pixels(x,y,w,h):return f.evaluate("([x,y,w,h]) => Array.from(document.querySelector('#big').getContext('2d').getImageData(x,y,w,h).data)",[x,y,w,h])
 def wheel(enc,delta):
  pt=f.evaluate("""enc=>{const e=window.__panel,c=document.querySelector('#panel');const hits=[];for(let i=0;i<7;i++)if(e.panel_enc_id(i)===enc){for(let y=4;y<c.height;y+=8)for(let x=4;x<c.width;x+=8)if(e.panel_hit(x,y)===i)hits.push([x,y]);}if(!hits.length)throw Error('no knob hit');return {x:hits.reduce((s,p)=>s+p[0],0)/hits.length/c.width,y:hits.reduce((s,p)=>s+p[1],0)/hits.length/c.height}}""",enc)
  f.locator("#panel").scroll_into_view_if_needed();box=f.locator("#panel").bounding_box();page.mouse.move(box['x']+pt['x']*box['width'],box['y']+pt['y']*box['height']);page.mouse.wheel(0,delta);page.wait_for_timeout(1200)
 start()
 assert packages and hashlib.sha256(packages[-1].body()).hexdigest()==expected_sha, "The emulator fetched a different package"
 key("Space");f.wait_for_function("() => window.__darkPeak && window.__darkPeak()>0.005",timeout=30000)
 key("a");f.locator("#big").screenshot(path=str(out/"before-grit.png"));before=pixels(67,208,52,30);wheel(3,-1600);f.locator('#big').screenshot(path=str(out/'after-grit.png'));assert pixels(67,208,52,30)!=before,'Grit display did not change'
 before=pixels(177,208,52,30);wheel(5,-800);assert pixels(177,208,52,30)!=before,'Drift display did not change'
 key("1");before=pixels(12,85,216,145);wheel(2,-800);assert pixels(12,85,216,145)!=before,'FX value did not change'
 f.locator("#big").screenshot(path=str(out/"fx.png"))
 key("7");expected=pixels(190,133,40,20);f.locator("#big").screenshot(path=str(out/"before-save.png"));key("Space");key("8");page.wait_for_timeout(2000)
 expected=pixels(190,133,40,20)
 f.evaluate("document.querySelector('#save-now').click()")
 f.wait_for_function("async()=>{const {SaveStore}=await import('./persistence.js');return (await new SaveStore().list()).some(r=>r.sectors.length>0)}",timeout=30000)
 f.locator("#big").screenshot(path=str(out/"after-save.png"));saved=f.evaluate("async()=>{const {SaveStore}=await import('./persistence.js');return (await new SaveStore().list()).map(r=>({hash:r.hash,sectors:r.sectors.length}))}")
 (out/"saved.json").write_text(json.dumps(saved,indent=2));page.reload(wait_until="networkidle");f=next(f for f in page.frames if "/emu/" in f.url);start();f.locator("#big").screenshot(path=str(out/"after-reload.png"));assert pixels(190,133,40,20)==expected,'Grit setting did not survive browser reload'
 key("Space");page.wait_for_timeout(1500)
 if args.new_bank:
  before=pixels(12,25,216,26)
  wheel(6,-2240)
  assert pixels(12,25,216,26)!=before, "The preset name did not change"
  f.wait_for_function("() => window.__darkPeak()>0.005",timeout=30000)
  key("a")
  f.locator("#big").screenshot(path=str(out/"new-bank.png"))
  key("3");key("3")
  before=pixels(12,85,216,128)
  wheel(2,-40)
  assert pixels(12,85,216,128)!=before, "Lead Pitch glide mode did not change"
  f.locator("#big").screenshot(path=str(out/"lead-pitch.png"))
 f.locator("#bigscreen").click();page.screenshot(path=str(out/"desktop.png"),full_page=True)
 peak=f.evaluate("window.__darkPeak()")
 page.set_viewport_size({"width":390,"height":844});page.wait_for_timeout(800);assert page.evaluate("document.documentElement.scrollWidth <= innerWidth"),'outer page overflows phone width';page.screenshot(path=str(out/"phone.png"),full_page=True)
 assert not errors,errors
 result={"version":manifest["version"],"firmware_sha256":expected_sha,"play_and_manual_key":True,"grit_and_drift_visible_changes":True,"fx_control_visible_change":True,"grit_retained_after_browser_reload":True,"browser_saves":saved,"phone_outer_overflow":False,"peak":peak,"page_errors":errors}
 (out/"result.json").write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));browser.close()
