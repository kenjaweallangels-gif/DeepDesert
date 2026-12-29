from pathlib import Path
import shutil, os
out=Path(os.environ.get('OUTPUT','Captures/Flight08'))
html="""<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Deep Desert · Полёт</title>
<style>body{background:#161618;color:#fff4db;font:17px system-ui;margin:3vw auto;width:min(92vw,1260px)}main{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(445px,100%),1fr));gap:22px}img,video{width:100%;display:block}video{max-height:73vh;background:#101012}figure{margin:0}figcaption{padding:10px 0;color:#e4c397}h1{font-weight:500;letter-spacing:2px}nav{display:flex;flex-wrap:wrap;gap:8px;margin:18px 0 42px}button{background:#2c2825;color:#ffdfab;border:1px solid #55463d;border-radius:4px;padding:10px;cursor:pointer}button:hover,button:focus{background:#5b4530}</style>
<h1>Deep Desert · Полёт</h1><video id="film" controls playsinline preload="metadata" poster="airborne.png" src="DeepDesert.mp4"></video><nav>"""
for t,label in [(0,'Стоянка'),(3.3,'Запуск'),(5,'Взлёт'),(10,'Над дюнами'),(15,'Кабина'),(21,'Разворот'),(26,'Вид сверху'),(31.5,'Снижение'),(36,'Посадка'),(38,'Пыль')]:
 html+=f'<button onclick="const v=document.querySelector(\'video\');v.currentTime={t};v.play()">0:{int(t):02d}　{label}</button>'
html+='</nav><main>'
for n,f,name in [(124,'start','Раскрутка крыльев'),(189,'lift','Взлёт'),(521,'cockpit','Кабина пилота'),(695,'airborne','Разворот'),(846,'above','Над дюнами'),(1126,'touchdown','Посадка')]:
 src=Path(f'Saved/Flight08/f{n:05d}.png')
 shutil.copyfile(src,out/(f+'.png'))
 html+=f'<figure><a href="{f}.png"><img alt="{name}" src="{f}.png"></a><figcaption>{name}</figcaption></figure>'
(out/'index.html').write_text(html+'</main></html>')
# The previous pass remains alongside Flight08. Keep its images unchanged.
comparisons=[('touchdown','Посадка'),('cockpit','Кабина'),('start','Запуск крыльев')]
if all((out.parent/"Flight04"/(f+'.png')).exists() for f,_ in comparisons):
 html="""<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>Deep Desert · Сравнение</title>
<style>body{background:#161618;color:#fff4db;font:17px system-ui;margin:28px auto;width:min(95vw,1150px)}h1,h2{font-weight:500}a{color:#ffd19b}figure{position:relative;margin:0}img{width:100%;display:block}figure img+img{position:absolute;inset:0;clip-path:inset(0 0 0 var(--at,50%))}figure:after{content:'';position:absolute;left:var(--at,50%);top:0;height:100%;width:2px;background:#ffe3ae}label{display:flex;align-items:center;gap:14px;padding:12px 0 26px;color:#ffdaa4}input{flex:1;accent-color:#e8bc83}figure{touch-action:pan-y;cursor:ew-resize}</style>
<a href="index.html">← Полёт</a><h1>Deep Desert · Два прохода</h1><p>Передвигайте границу по кадру. Слева показана версия 04, справа версия 08.</p>"""
 for f,name in comparisons:
  html+=f'<h2>{name}</h2><figure><img draggable="false" alt="{name}, версия 04" src="../Flight04/{f}.png"><img draggable="false" alt="{name}, версия 08" src="{f}.png"></figure><label>04<input type="range" min="0" max="100" value="50" aria-label="{name}">08</label>'
 html+="""<script>for(const fig of document.querySelectorAll('figure')){
 const slider=fig.nextElementSibling.querySelector('input');
 slider.oninput=()=>fig.style.setProperty('--at',slider.value+'%');
 function slide(e){slider.value=(e.clientX-fig.getBoundingClientRect().left)*100/fig.clientWidth;slider.oninput()}
 fig.onpointerdown=e=>{fig.setPointerCapture(e.pointerId);slide(e)};
 fig.onpointermove=e=>{if(fig.hasPointerCapture(e.pointerId))slide(e)};
}</script></html>"""
 (out/'compare.html').write_text(html)
 p=out/'index.html'
 p.write_text(p.read_text().replace('</nav>', '</nav><p><a style="color:#ffdfab" href="compare.html">Сравнить с предыдущей версией</a></p>'))
