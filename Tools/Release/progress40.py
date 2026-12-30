"""Publish local playtest results on queue events and when opening the shortcut."""
from pathlib import Path
import datetime,html,json,os,re,sys,time,subprocess
from urllib.parse import quote
names=dict(Fault='Провал под сборщиком',Crescent='Бархан',Dispatch='Перевозчик',Window='Арка',Spall='Камнепад',Cistern='Подземная галерея',Contact='Посадка',Sirocco='Буря',Leeward='Затишье под скалой',Brink='Кромка дюны',Defile='Ущелье',Shelf='Западная стена',Fissure='Трещина',Tailings='Отвалы',Erg='Море песка',Lift='Подъём сборщика',Wind='Ветер',Mill='Сборщик',Hollow='Грот',Passage='Проход между скалами',Drift='Перенос песка')
def show(t):return datetime.datetime.fromtimestamp(t).strftime('%H:%M')
def number(n):return f'{n:,}'.replace(',',' ')
def render(base,cfg,events,routes):
 data={e['index']:e for e in events}
 logs=base/'Checks'
 valid=[e for e in data.values() if e['state']=='ok']
 bad=sum(e['state']=='error' for e in data.values())
 bake=base/'Field/bake.json'
 light=json.loads(bake.read_text()) if bake.exists() else {}
 actual=(base/'Current').resolve().name
 active=cfg['version']
 recent=next((e for e in reversed(valid) if (logs/e['tag']).is_dir()),None)
 after=base/'Versions'/actual/'comparison.json'
 diff=json.loads(after.read_text()) if after.exists() else {}
 cards,rows=[],[]
 upcoming=None
 for i,(name,width,mode) in enumerate(routes):
  event=data.get(i,{})
  tag=event.get('tag','')
  safe=bool(re.fullmatch('[A-Za-z0-9_-]+',tag))
  state=event.get('state','pending')
  if state not in ('ok','error') and upcoming is None and (i+1==len(routes) or time.time()<cfg['slots'][i+1]):upcoming=i
  status={'ok':'Пройдено','player':'Отложено','error':'Проверить','running':'В работе','pending':'Ожидает'}[state]
  if state not in ('ok','error') and time.time()>=cfg['end']:status='Нет результата'
  if state=='ok' and safe:
   status=f'<a href="Checks/{tag}/metrics.json">{status} ↗</a>'
  version=html.escape(event.get('version',active))
  rows.append(f'<tr><td>{show(cfg["slots"][i])}</td><td>{names.get(name,name)}</td><td>{version}</td><td>{width} px</td><td class="{state}">{status}</td></tr>')
  if event is recent and safe:
   for photo in sorted((logs/tag).glob('f*.jpg'))[:3]:
    ref=quote(photo.relative_to(base).as_posix())
    cards.append(f'<a href="{ref}"><img alt="{names.get(name,name)}" src="{ref}"></a>')
 title='Очередь завершена'
 if upcoming is not None and time.time()<cfg['end']:
  state=data.get(upcoming,{}).get('state','pending')
  title={'running':'Сейчас идёт','player':'Ожидает свободной видеокарты'}.get(state,'По плану в '+show(cfg['slots'][upcoming]))
  title+=' · '+names[routes[upcoming][0]]
 progress=f'{len(valid)} из {len(routes)}'
 tested=sum(e.get('version',active)==actual for e in valid)
 latest='Первые кадры появятся после проверки'
 if recent:
  latest=f'{names[routes[recent["index"]][0]]} · {recent["at"]} · {recent.get("version",active)}'
 stamp=datetime.datetime.fromisoformat(light['at']).strftime('%H:%M') if light else '—'
 def local_file(key):
  rel=diff.get(key,'')
  if not re.fullmatch('[a-zA-Z0-9_./-]+',rel) or '..' in rel or rel.startswith('/') or not (base/rel).is_file():return ''
  return quote(rel)
 before=local_file('before')
 now=local_file('after')
 film=local_file('film')
 generation=time.time_ns()//1000000
 values=dict(REPORTS='' if (base/'Reports/index.html').is_file() else 'hidden',EPOCH=generation,END=cfg['end'],VERSION=actual,UNTIL=show(cfg['end']),UPDATED=show(time.time()),NEXT=title,
    TOTAL=progress,DONE=len(valid),COUNT=len(routes),BAD=bad,TESTED=tested,
    LIGHT=number(light['samples']) if light else '—',STAMP=stamp,LATEST=latest,PREVIOUS=diff.get('previous',''),
    BEFORE=before,AFTER=now,COMPARE='' if now and before else 'hidden',VIDEO=film,PLAY='' if film else 'hidden')
 text=Path(__file__).with_name('progress40.html').read_text()
 for key,val in values.items():text=text.replace('@@'+key+'@@',html.escape(str(val)))
 text=text.replace('@@GALLERY@@',''.join(cards)).replace('@@ROWS@@',''.join(rows))
 tmp=base/f'progress-{os.getpid()}.tmp'
 tmp.write_text(text)
 os.replace(tmp,base/'Progress.html')
 # Allow an already open file:// page to see the next queued result without
 # a local HTTP server. The signal has only a numeric generation counter.
 signal=base/f'progress-{os.getpid()}.js'
 signal.write_text('window.reportTime='+str(generation)+';')
 os.replace(signal,base/'progress-time.js')
if __name__=='__main__':
 from night37 import base,logs,routes
 plans=list(logs.glob('night-*.json'))
 if not plans:raise SystemExit('No scheduled checks')
 plan=max(plans,key=lambda p:p.stat().st_mtime)
 cfg=json.loads(plan.read_text())
 journal=plan.with_suffix('.jsonl')
 events=list(map(json.loads,journal.read_text().splitlines())) if journal.exists() else []
 render(base,cfg,events,routes)
 if '--open' in sys.argv:subprocess.run(['xdg-open',str(base/'Progress.html')],check=True)
