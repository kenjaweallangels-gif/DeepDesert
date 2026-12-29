"""Exercise the local comparison control in a disposable Chrome profile."""
import subprocess,tempfile
from pathlib import Path
src=Path('Captures/Flight08/compare.html').resolve()
with tempfile.TemporaryDirectory() as work:
    root=Path(work)
    doc=root/'check.html'
    html=src.read_text().replace('<meta charset="utf-8">',f'<meta charset="utf-8"><base href="{src.as_uri()}">')
    doc.write_text(html.replace('</html>',"""<script>
    window.addEventListener('load',()=>{
      const images=[...document.images];
      const sliders=[...document.querySelectorAll('input')];
      const ok=sliders.every(x=>{
        x.value=72;
        x.dispatchEvent(new Event('input'));
        return x.parentNode.previousElementSibling.style.getPropertyValue('--at')==='72%';
      });
      if(images.length===6 && images.every(x=>x.naturalWidth===1920) && sliders.length===3 && ok)
       document.body.dataset.passed="yes";
    })
    </script></html>"""))
    run=subprocess.run(['google-chrome','--headless','--disable-gpu','--disable-background-networking','--no-first-run','--no-default-browser-check','--user-data-dir='+str(root/'profile'),'--virtual-time-budget=3000','--dump-dom',doc.as_uri()],capture_output=True,timeout=40)
    assert b'data-passed="yes"' in run.stdout, 'Comparison test failed'
    print('Chrome checked all six images and three interactive dividers')
