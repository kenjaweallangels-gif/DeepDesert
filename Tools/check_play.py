"""Decode video in a separate local Chrome profile and verify time advances after seek."""
from pathlib import Path
import tempfile, subprocess, sys, os, json, select, time
with tempfile.TemporaryDirectory() as work:
    src=Path(sys.argv[1]).resolve()
    page=Path(work)/'video.html'
    page.write_text(f'<video autoplay muted controls src="{src.as_uri()}"></video>')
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
        def js(expr):return call('Runtime.evaluate',sid,expression=expr,returnByValue=True)['result']['value']
        start=js("var v=document.querySelector('video');[v.duration,v.currentTime,v.videoWidth,v.getVideoPlaybackQuality().totalVideoFrames]")
        print('Start',start)
        duration=float(sys.argv[2]) if len(sys.argv)>2 else (12 if src.name.endswith("preview.mp4") else 42)
        assert abs(start[0]-duration)<.1 and start[1]>0 and start[3]>0
        seek=9 if duration==12 else 31
        js(f'v.currentTime={seek}')
        time.sleep(1.5)
        end=js('[v.currentTime,v.getVideoPlaybackQuality().totalVideoFrames,v.error===null]')
        print('Seek',end)
        assert end[0]>seek+.2 and end[1]>start[3] and end[2]
    finally:
        os.close(w);proc.wait(timeout=10)
