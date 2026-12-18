import tempfile, subprocess, os
from pathlib import Path
import shutil
out=Path(tempfile.mkdtemp())
print(out)
from playwright.sync_api import sync_playwright
p=sync_playwright().start()
b=p.chromium.launch(executable_path=shutil.which('chromium'))
page=b.new_page(viewport=dict(width=1280,height=900),has_touch=True,offline=True)
errors=[]
page.on('pageerror',lambda e:errors.append(str(e)))
page.set_content(Path('dist/index.html').read_text(encoding='utf-8'))
page.wait_for_timeout(250)
page.screenshot(path=str(out/'start.png'))
page.set_viewport_size(dict(width=375,height=812))
page.wait_for_timeout(200)
page.screenshot(path=str(out/'mobile.png'))
page.set_default_timeout(2500)
def snap(name):
    page.wait_for_timeout(90)
    page.screenshot(path=str(out/(name+'.png')))
q=page.locator
def tap(s):q(s).first.tap()
def check(s,text):assert text in q(s).first.inner_text(), q(s).first.inner_text()
check('#conclusion','6.25')
tap('#conclusion')
snap('analysis')
check('#content','Δ')
tap('#close')
tap('#params button')
q('input').fill('0')
tap('.primary')
check('.selected','−2')
assert 'Δ' not in q('#conclusion').inner_text()
tap('.knob')
check('#params','0.01')
def center(s):
    r=q(s).first.bounding_box()
    return (r['x']+r['width']/2,r['y']+r['height']/2)
x,y=center('.knob')
page.mouse.move(x,y)
page.mouse.down()
page.mouse.move(x,y-25,steps=4)
page.mouse.up()
check('#params','0.02')
tap('#next')
assert q('.knob').last.is_disabled()
tap('#add')
q('#content button').last.tap()
check('#count','3')
assert q('.knob').nth(1).is_disabled()
tap('#conclusion')
q('select').first.select_option('2')
q('select').nth(1).select_option('3')
snap('pair')
tap('#close')
tap('#next')
check('#conclusion','f₂ 与 f₃')
tap('.row button')
tap('.row button')
tap('.row button:last-child')
check('#count','2')
print('controls OK')
def graph():
    page.wait_for_timeout(100)
    return q('canvas').evaluate('c=>c.toDataURL()')
initial=graph()
snap("before")
x,y=center('canvas')
page.mouse.move(x,y)
page.mouse.wheel(0,-120)
assert graph()!=initial
tap('#reset')
assert graph()==initial
cdp=page.context.new_cdp_session(page)
def touch(event,positions):
    cdp.send('Input.dispatchTouchEvent',{'type':'touch'+event,'touchPoints':[{'x':x+dx,'y':y+dy,'id':i} for i,(dx,dy) in enumerate(positions)]})
for before,after in [([(0,0)],[(40,-30)]),([(-25,0),(25,0)],[(-50,0),(50,0)])]:
    touch('Start',before)
    touch('Move',after)
    touch('End',[])
    assert graph()!=initial
    tap('#reset')
    snap("after"+str(len(before)))
    assert graph()==initial
print('gestures OK')
tap('.row button:last-child')
tap('.row button:last-child')
tap('#add')
tap('#content button')
check('#count','1')
assert not errors,errors
print('empty / restart OK')
# 圆周跨过正负 π，往返后系数恢复
import math
x,y=center('.knob')
for sign in [1,-1]:
    page.mouse.move(x+26,y)
    page.mouse.down()
    for i in range(1,49):
        a=i*sign*math.pi/24
        page.mouse.move(x+26*math.cos(a),y+26*math.sin(a))
    page.mouse.up()
    if sign==1:assert '1'!=q('#params b').first.inner_text().split('=')[-1].strip()
check('#params','k = 1')
print('dial OK')
exe='esbuild.cmd' if os.name=='nt' else 'esbuild'
code=subprocess.check_output(['node_modules/.bin/'+exe,'tests/performance.ts','--bundle'],text=True)
page.on('console',lambda msg:print(msg.text[:100]))
page.add_script_tag(content=code)
b.close()
p.stop()
