"""Decode video in a separate local Chrome profile and verify time advances after seek."""
from pathlib import Path
import tempfile, subprocess, sys, os, json, select, time
with tempfile.TemporaryDirectory() as work:
    version=sys.argv[2] if len(sys.argv)>2 else '32'
    expected={'32':4,'33':5,'34':6,'35':7,'36':8}[version]
    page=Path(f'Captures/DeepDesert{version}.html').resolve()
    assert page.is_file()
    r,w=os.pipe()
    rr,ww=os.pipe()
    proc=subprocess.Popen(['bash','-c',f'exec 3<&{r} 4>&{ww}; exec google-chrome --headless --disable-background-networking --disable-gpu --no-first-run --no-default-browser-check --user-data-dir={work}/profile --remote-debugging-pipe'],pass_fds=(r,ww),stderr=subprocess.DEVNULL)
    os.close(r);os.close(ww)
    buf=b''
    def call(method,session=None,**params):
        global buf
        msg=dict(id=1,method=method,params=params)
        if session:msg['sessionId']=session
        os.write(w,json.dumps(msg).encode()+b'\0')
        while True:
            while b'\0' not in buf:
                if not select.select([rr],[],[],20)[0]:raise TimeoutError(method)
                chunk=os.read(rr,65536)
                if not chunk:raise RuntimeError('Chrome closed')
                buf+=chunk
            data,buf=buf.split(b'\0',1)
            rec=json.loads(data)
            if rec.get('id')==1:return rec['result']
    try:
        tid=call('Target.createTarget',url='about:blank')['targetId']
        sid=call('Target.attachToTarget',targetId=tid,flatten=True)['sessionId']
        call('Page.navigate',sid,url=page.as_uri())
        time.sleep(2)
        def js(expr):
            result=call('Runtime.evaluate',sid,expression=expr,returnByValue=True)
            assert 'exceptionDetails' not in result, result
            return result['result'].get('value')
        import base64
        def screen(file):
            shot=call('Page.captureScreenshot',sid,format='png')
            Path(file).write_bytes(base64.b64decode(shot['data']))
        def view(w,h,mobile):
            call('Emulation.setDeviceMetricsOverride',sid,width=w,height=h,deviceScaleFactor=1,mobile=mobile)
            time.sleep(.25)
            assert js("document.documentElement.scrollWidth<=innerWidth")
        def wait_until(expr):
            for _ in range(110):
                if js(expr):return
                time.sleep(.08)
            raise RuntimeError(expr)
        if expected>=5:
            for width in [360,480,768,821,1024,1100]:view(width,820,width<=820)
        view(1280,820,False)
        wait_until(f"document.querySelectorAll('nav button').length==={expected}&&Array.from(document.images).every(i=>i.naturalWidth>0)")
        if expected>=7:wait_until("document.querySelector('video').readyState>=1 && document.querySelectorAll('aside button').length===11")
        screen(sys.argv[1]+'/player.png')
        js("var film=document.querySelector('video');film.muted=true")
        def compare_check():
            js("document.querySelector('#compare input').focus()")
            for key,code,expect in [('End',35,'100%'),('Home',36,'0%'),('ArrowRight',39,'1%')]:
                for kind in ['keyDown','keyUp']:
                    call("Input.dispatchKeyEvent",sid,type=kind,key=key,code=key,windowsVirtualKeyCode=code)
                wait_until(f"document.querySelector('#compare').style.getPropertyValue('--split')==='{expect}'")
            js("var range34=document.querySelector('#compare input');range34.value=50;range34.dispatchEvent(new Event('input'));range34.blur();scrollTo(0,0)")
        if expected>=6:compare_check()
        for i in range(expected):
            js(f"document.querySelectorAll('nav button')[{i}].click()")
            wait_until("film.readyState>=1 && film.duration===42 && film.videoWidth===1920")
            if expected>=6:
                visible=i<expected-5
                assert js("document.querySelector('#change').hidden")!=visible
                if visible:
                    wait_until("Array.from(document.querySelectorAll('#compare img')).every(q=>q.complete && q.naturalWidth>0 && q.src.includes(entries["+str(i)+"][0]))")
                    compare_check()
            for path in js("Array.from(document.querySelectorAll('a')).map(a=>a.getAttribute('href'))"):
                assert (page.parent/path).is_file()
            count=js("document.querySelectorAll('aside button').length")
            assert count>=7
            for j in range(count):
                js(f"document.querySelectorAll('aside button')[{j}].click()")
                wait_until(f"film.error===null && !film.paused && !film.seeking && film.readyState>=2 && film.currentTime>points[{j}][0]+.04 && rows[{j}].getAttribute('aria-pressed')==='true'")
            print(js('document.title'),count,'chapter starts, OK',flush=True)
        js("film.pause();select(0)")
        view(390,844,True)
        wait_until("film.readyState>=1 && film.duration===42")
        js("document.querySelectorAll('aside button')[1].click()")
        wait_until("film.error===null && !film.paused && !film.seeking && film.readyState>=2 && film.currentTime>points[1][0]+.4")
        js("film.pause()")
        time.sleep(.3)
        screen(sys.argv[1]+'/phone.png')
        if expected>=6:
            compare_check()
            js("document.querySelector('#change').scrollIntoView()")
            time.sleep(.25)
            screen(sys.argv[1]+'/compare.png')
        print('Desktop + mobile layout OK')
    finally:
        os.close(w);proc.wait(timeout=10)
