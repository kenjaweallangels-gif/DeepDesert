from pathlib import Path
import shutil, os
out=Path(os.environ.get('OUTPUT','Captures/Mill08'))
html="""<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Deep Desert · Добыча</title>
<style>body{background:#171619;color:#fff4db;font:17px system-ui;margin:3vw auto;width:min(92vw,1260px)}main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(445px,100%),1fr));gap:22px}img,video{width:100%;display:block}video{max-height:73vh;background:#101012}figure{margin:0}figcaption{padding:10px 0;color:#e4c397}h1{font-weight:500;letter-spacing:2px}nav{display:flex;flex-wrap:wrap;gap:8px;margin:18px 0 42px}button{background:#2c2825;color:#ffdfab;border:1px solid #55463d;border-radius:4px;padding:10px;cursor:pointer}button:hover,button:focus{background:#5b4530}</style>
<h1>Deep Desert · Добыча</h1><video id="film" controls playsinline preload="metadata" poster="front.png" src="DeepDesert.mp4"></video><nav>"""
chapters=[(0,'Обход'),(5,'Барабаны'),(10,'Ходовая часть'),(15,'Отпечатки траков'),(20,'Конвейер'),(25,'Остановка'),(28,'Пуск'),(31,'Песчаник'),(34,'Вид с воздуха')]
if os.getenv('SHORT_MILL'):
 chapters=chapters[:-1]
 chapters.insert(5,(23,'Охлаждение'))
for t,label in chapters:
 html+=f'<button onclick="const v=document.querySelector(\'video\');v.currentTime={t};v.play()">0:{t:02d}　{label}</button>'
html+='</nav><main>'
for n,f,name in [(124,'front','Сборщик'),(189,'mill','Зубья барабанов'),(373,'tracks','Ходовая часть'),(521,'ruts','Колея'),(695,'belt','Подача материала'),(927,'road','Обработанная полоса'),(967,'strata','Скальная осыпь')]:
 ext='jpg' if n in [373,927,967] else 'png'
 src=Path(f'Saved/Mill08/f{n:05d}.{ext}')
 shutil.copyfile(src,out/f'{f}.{ext}')
 html+=f'<figure><a href="{f}.{ext}"><img alt="{name}" src="{f}.{ext}"></a><figcaption>{name}</figcaption></figure>'
(out/'index.html').write_text(html+'</main></html>')
previous=Path('Captures/Mill07')
if previous.exists() and previous.resolve()!=out.resolve():
 compare="""<section><h2>До и после</h2><p>Передвигайте границу между версиями 07 и 08.</p>
<style>.pair{position:relative}.pair img+img{position:absolute;inset:0;clip-path:inset(0 0 0 50%)}.pair i{position:absolute;left:50%;top:0;bottom:0;background:#fff;width:2px}.pair input{position:absolute;inset:0;opacity:0;width:100%;height:100%;margin:0;cursor:ew-resize}.pair:focus-within{outline:2px solid #ffc96a}section{max-width:980px;margin:3em auto}</style>"""
 for file,title in [('front.png','Сборщик'),('tracks.jpg','Ходовая часть'),('ruts.png','Следы на песке')]:
  if not (previous/file).exists():continue
  shutil.copyfile(previous/file,out/('old-'+file))
  compare+=f'''<h3>{title}</h3><div class="pair"><img alt="Версия 07" src="old-{file}"><img alt="Версия 08" src="{file}"><i></i><input aria-label="{title}, доля старого кадра" type="range" value="50" oninput="this.previousElementSibling.style.left=this.value+'%';this.parentNode.children[1].style.clipPath='inset(0 0 0 '+this.value+'%)'"></div>'''
 (out/'index.html').write_text(html+'</main>'+compare+'</section></html>')
