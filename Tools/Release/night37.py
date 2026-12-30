"""One finite queue of packaged UE scenes. No network, editor or model calls."""
import argparse, datetime, fcntl, json, os, re, time
from pathlib import Path
from survey37 import base,check,logs,player,scenes
# Finish with matched reference views and a full HD pass on each light angle.
routes=[
 ('Fault',1280,0),('Crescent',1600,0),('Dispatch',1600,0),('Window',1920,0),
 ('Spall',1600,1),('Cistern',1920,0),('Contact',1600,0),('Sirocco',1600,0),
 ('Leeward',1920,0),('Brink',1600,0),('Defile',1600,0),('Shelf',1600,2),
 ('Fissure',1920,0),('Tailings',1600,0),('Erg',1920,0),('Lift',1600,0),
 ('Wind',1600,0),('Mill',1920,0),('Hollow',1600,0),('Passage',1600,0),
 ('Drift',1920,1),('Drift',1920,2),('Spall',1920,0),('Drift',1920,0)]
def local(t):return datetime.datetime.fromtimestamp(t).astimezone().strftime('%d.%m %H:%M')
def publish(path,text):
 tmp=path.with_suffix('.next')
 tmp.write_text(text+'\n')
 os.replace(tmp,path)
def report(config,events,status):
 records={e['index']:e for e in events}
 count=sum(e['state']=='ok' for e in records.values())
 alerts=sum(e['state']=='error' for e in records.values())
 rows=['# Deep Desert · Очередь проверок '+config['version'],'',
  f"Обновлено {local(time.time())}. Завершение до {local(config['end'])} по часам ПК.",'',
  f"Успешно {count} из {len(routes)}. Требуют проверки {alerts}. {status}",'',
  'Состояние и число выборок на вершину для последнего расчёта освещения хранится в [Field/bake.json](Field/bake.json).',
  'Игра загружает изменения освещения при запуске. Ручная игра получает приоритет над автоматическими прогонами.','',
  'Камеры проходят заданные маршруты. Проверяются размеры, последовательность, яркость и движение на контрольных кадрах. Для Drift проверяются баланс песка и контакт с осыпью, для Fault проверяется разрушение сборщика. По этим данным нельзя оценить удобство управления или художественное качество.','',
  '| План | Версия | Сцена | Ширина | Солнце | Итог | Кадры | Выборки |',
  '|---|---|---|---|---|---|---|---|']
 for i,(name,width,mode) in enumerate(routes):
  event=records.get(i,{})
  tag=event.get('tag','')
  state=event.get('state')
  label={'ok':'Пройдено','player':'Отложено для игры','error':'Проверить','running':'В работе'}.get(state,'Ожидает')
  if state=='ok':label='[Пройдено](Checks/'+tag+'/metrics.json)'
  if state=='error':label+=' ['+tag+'](Checks/'+tag+'/)'
  metrics=event.get('metrics',{})
  shots=sorted((logs/tag).glob('f*.jpg')) if state=='ok' else []
  photos=' '.join(f'[{j+1}](Checks/{tag}/{shot.name})' for j,shot in enumerate(shots[:3]))
  angle=['Основное','Низкое','Высокое'][mode]
  rows.append(f"| {local(config['slots'][i])} | {event.get('version',config['version'])} | {name} | {width} | {angle} | {label} | {metrics.get('frames','')} {photos} | {metrics.get('spp','')} |")
 publish(base/'RESULTS.md','\n'.join(rows))
 try:
  from progress40 import render
  render(base,config,events,routes)
 except Exception as exc:
  # A missing optional report cannot invalidate a completed simulation.
  print("Progress preview unavailable",repr(exc)[:140],flush=True)
def make_plan(version,start,end):
 if end-start<1200:raise ValueError('Insufficient time for scheduled routes')
 return dict(version=version,start=start,end=end,slots=[int(start+i*(end-600-start)/(len(routes)-1)) for i in range(len(routes))])
def main():
 ap=argparse.ArgumentParser()
 ap.add_argument('version');ap.add_argument('--until',type=int,required=True)
 a=ap.parse_args()
 assert re.fullmatch('[a-zA-Z0-9_-]+',a.version)
 assert all(r[0] in scenes for r in routes)
 game=base/'Versions'/a.version/'Linux'
 assert (game/'DeepDesert.sh').is_file() and (game.parent/'passed.txt').is_file()
 journal=logs/f'night-{a.version}-{a.until}.jsonl'
 plan=journal.with_suffix('.json')
 with open(base/'.night37','a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
  if plan.exists():cfg=json.loads(plan.read_text())
  else:
   cfg=make_plan(a.version,int(time.time()),a.until)
   publish(plan,json.dumps(cfg,indent=2))
  events=[json.loads(line) for line in journal.read_text().splitlines()] if journal.exists() else []
  def update(state,**kwargs):
   e=dict(index=i,tag=tag,version=a.version,state=state,at=local(time.time()),**kwargs)
   with open(journal,'a') as f:f.write(json.dumps(e)+'\n')
   events.append(e)
   print(e,flush=True)
   report(cfg,events,'Очередь включена.')
  report(cfg,events,'Очередь включена.')
  for i,(scene,width,mode) in enumerate(routes):
   if any(e['index']==i and e['state'] in ('ok','error') for e in events):continue
   slot=cfg['slots'][i]
   end=cfg['slots'][i+1] if i+1<len(routes) else a.until-10
   if slot>time.time():time.sleep(slot-time.time())
   waiting=False
   tag=f"{a.version}-{i+1:02d}-{scene}-sun{mode}"
   while time.time()<end-140:
    try:
     with open(base/'.survey','a') as gpu:
      fcntl.flock(gpu,fcntl.LOCK_EX|fcntl.LOCK_NB)
      if player():raise InterruptedError()
      update('running')
      metrics=check(game,scene,width,mode,tag,min(end-12,time.time()+840))
      update('ok',metrics=metrics)
      break
    except (InterruptedError,BlockingIOError):
     if not waiting:update('player')
     waiting=True
     time.sleep(min(60,max(0,end-145-time.time())))
    except Exception as exc:
     update('error',error=repr(exc)[:500])
     break
   else:update('player')
  report(cfg,events,'Очередь завершена.')
if __name__=='__main__':main()
