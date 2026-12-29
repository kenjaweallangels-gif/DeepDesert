"""Portable RU field guide. Images are original UE capture frames."""
from pathlib import Path
import fitz, sys
root=Path(__file__).resolve().parents[1]
# Upper number row. Primary and secondary frame numbers are zero-based.
scenes=[
 ('3','Crescent29',591,1186,'Перелёт через бархан',
  'На кромке бархана поднимите ветер. От следов на старте до второй площадки около двухсот метров.',
  [('1','Включить или выключить порыв'),('E','Сесть в орнитоптер'),('Пробел','Набрать высоту'),('W  /  V','Вперёд  /  вид из кабины'),('Лев. Ctrl','Снизиться и сесть')],
  'Отпустите W до снижения. Дождитесь остановки, выйдите по E и осмотрите отпечатки опор.'),
 ('4','Cistern30',175,771,'Галерея под скалой',
  'Идите вдоль труб к оранжевому маховику. Сразу под ним виден прибор с расходом и объёмом воды.',
  [('WASD','Двигаться вдоль чаши'),('Мышь','Осмотреть стены и свод'),('6','Включить или погасить фонарь'),('5','Открыть или закрыть затвор'),('4','Вернуться на поверхность')],
  'Перекройте воду. Струя ещё долетает до чаши, затем затихают волны. Выйдите и вернитесь к шкале.'),
 ('7','Fault31',671,405,'Сборщик на разломе',
  'Перед вами три кривые от датчиков вдоль пути червя. Наблюдайте за ними первые восемь секунд.',
  [('8','Запустить проход червя'),('9','Переключить обзорные камеры'),('G','Выбрать камеру на сборщике'),('WASD','Обойти полевой прибор'),('R','Восстановить машину и грунт')],
  'Следите за опорой гусениц. После провала машина кренится, затем зубы задевают внешние узлы.'),
 ('0','Dispatch32',164,702,'Пост перевозчика',
  'С настила можно увидеть работу оператора. Положение рычагов меняется по ходу переноса.',
  [('WASD','Пройти по настилу'),('6','Закрыть жалюзи вручную'),('6 ещё раз','Вернуть автоматику'),('5','Вызвать перевозчик'),('8','Следить за переносом снаружи')],
  'Сравните ветер и натяжение тросов. Когда сборщик встанет на грунт, грузовые захваты откроются.')]
n=int(sys.argv[2]) if len(sys.argv)>2 else 4
if n>=5:
 scenes.insert(0,('2','Window33',18,846,'Песок под каменной аркой',
  'Пройдите до середины арки. Справа над проходом видна трещина. В ней запас песка на две насыпи.',
  [('WASD','Идти по песку'),('5','Открыть или перекрыть осыпь'),('1','Поднять или унять ветер'),('2','Начать проход заново'),('3','Вернуться к орнитоптеру')],
  'Высыпьте часть песка в штиль. Перекройте осыпь, поднимите ветер и снова откройте трещину.'))
if n>=6:
 scenes.insert(0,('6','Shelf34',4,762,'Западное подножие арки',
  'Пройдите между плитами до места, где на песке лежит мелкий щебень. Посмотрите вниз и включите ветер.',
  [('WASD','Двигаться между камнями'),('1','Включить или унять ветер'),('6','Вернуться и восстановить грунт'),('2','Перейти под свод арки'),('3','Вернуться к орнитоптеру')],
  'Выберите один камень. На открытой стороне песок убывает, в укрытии за камнем остаётся нанос.'))
if n>=7:
 scenes.insert(0,('5','Spall35',375,710,'Камнепад в проходе',
  'Пройдите несколько метров и повернитесь вправо к стене с трещинами. Нажмите 5 и следите за нижним краем скалы.',
  [('WASD','Двигаться между камнями'),('Мышь','Осмотреть стену и песок'),('5','Запустить обвал'),('1','Включить или унять ветер'),('6','Восстановить стену и грунт')],
  'Обвал идёт в четыре приёма. После последнего удара посмотрите вниз и включите ветер.'))
if n==8:
 scenes.insert(0,('V','Drift36',364,141,'Ветер у кромки осыпи',
  'Идите к стене. Нажмите 5 и дождитесь конца обвала. Опустите камеру по V. Включите ветер по 1.',
  [('WASD','Двигаться между камнями'),('Мышь','Рассмотреть рябь и следы'),('V','Опустить камеру или встать'),('1','Включить или унять ветер'),('6','Восстановить стену и грунт')],
  'Выберите небольшой обломок. Следите за тем, как меняется уровень песка по обе стороны от него.'))
assert 0<n<=len(scenes)
book=fitz.open()
for i in range(n):book.new_page(width=540,height=890)
files=['/usr/share/fonts/truetype/noto/NotoSans-'+f+'.ttf' for f in ['Regular','Bold']]
fonts=[fitz.Font(fontfile=f) for f in files]
cream=(.98,.951,.887); accent=(1,.664,.337); muted=(.682,.744,.729)
dark=(.067,.095,.105); grey=(.136,.186,.201)
for i,(key,name,img,detail,title,intro,rows,remark) in enumerate(scenes[:n]):
 p=book[i]
 for j,path in enumerate(files):p.insert_font(fontname='face'+str(j),fontfile=path)
 def rect(x,y,w,h,c):p.draw_rect(fitz.Rect(x,y,x+w,y+h),fill=c,color=None)
 def txt(x,y,text,size=16,bold=0,color=cream,limit=484):
  width=fonts[bold].text_length(text,fontsize=size)
  assert width<=limit+.1,(text,width,limit)
  p.insert_text(fitz.Point(x,y),text,fontsize=size,fontname='face'+str(bold),color=color)
 def lines(x,y,width,msg,k,size,color=cream):
  words=msg.split()
  for line in range(k):
   if not words:return
   text=words.pop(0)
   while words and fonts[0].text_length(text+' '+words[0],fontsize=size)<width:text+=' '+words.pop(0)
   txt(x,y+line*size*1.38,text,size,0,color,width)
  assert not words,words
 def pic(index,x,y,w):
  path=root/'Saved'/name/f'f{index:05}.jpg'
  assert path.stat().st_size>50000
  p.insert_image(fitz.Rect(x,y,x+w,y+w*9/16),filename=str(path))
 rect(0,0,540,890,dark)
 rect(0,0,540,4,accent)
 txt(28,39,'DEEP DESERT    /    ПОЛИГОН' if n>=7 else 'DEEP DESERT    /    ПОЛЕВОЙ СПРАВОЧНИК',10.2 if n>=6 else 11.7,1,accent)
 for j,(k,*_) in enumerate(scenes[:n]):
  x=351+42*j-42*max(0,n-4)
  rect(x,16,34,32,accent if j==i else grey)
  if scenes[j][1] in ('Window33','Shelf34'):txt(x+5,37,'3, '+k,13,1,dark if j==i else cream,26)
  else:txt(x+12,38,k,15,1,dark if j==i else cream)
  if i!=j:p.insert_link({'kind':fitz.LINK_GOTO,'from':fitz.Rect(x,16,x+34,48),'page':j,'to':fitz.Point(0,0)})
 txt(28,92,title,30,1)
 txt(28,120,'Пешком нажмите '+('3, затем 6' if name in ('Spall35','Drift36') else '3, затем '+key if name in ('Window33','Shelf34') else key)+' в верхнем ряду клавиатуры',15,0,muted)
 pic(img,0,139,540)
 lines(28,472,484,intro,3,16)
 for j,(k,msg) in enumerate(rows):
  y=533+j*34
  rect(28,y-20,102,27,grey)
  txt(38,y,k,14.4,1,accent,91)
  txt(149,y,msg,16,limit=363)
 rect(28,695,484,1,grey)
 pic(detail,28,716,193)
 lines(239,731,273,remark,5,14.2)
 rect(28,844,484,1,grey)
 txt(28,870,'Tab   Справка       R   Сброс       Esc   Выход',12.1,1,muted,332)
 txt(382,870,name+'   /   0'+str(i+1),12.1,1,accent,144)
book.set_toc([[1,s[4],i+1] for i,s in enumerate(scenes[:n])])
book.set_metadata({'title':'Deep Desert · Полевой справочник','subject':'Управление в игре','author':'Deep Desert'})
book.subset_fonts()
book.save(sys.argv[1],garbage=4,deflate=True)
with fitz.open(sys.argv[1]) as out:
 for i,page in enumerate(out):
  assert len(page.get_images())==2 and len(page.get_links())==n-1
  assert scenes[i][4] in page.get_text()
 print(len(out),'pages, verified titles, images and internal links')
