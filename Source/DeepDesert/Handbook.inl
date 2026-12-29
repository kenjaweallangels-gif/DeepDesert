// Deliberately hidden on entry and during every capture. The top section
// is a route selector and the lower section follows the live control mode.
void ADesertGuide::DrawHUD(){
 Super::DrawHUD();
 auto* pc=GetOwningPlayerController();
 auto* pilot=pc?Cast<ABasinPilot>(pc->GetPawn()):nullptr;
 if(!Canvas||!pilot||!pilot->HandbookOpen||!GEngine)return;
 float w=Canvas->SizeX,h=Canvas->SizeY;
 float scale=FMath::Min(w/1180.f,h/750.f);
 float x=26.f*scale,y=(h-634*scale)*.5f;
 auto slab=[&](float a,float b,float sx,float sy,C ink){
  DrawRect(ink,x+a*scale,y+b*scale,sx*scale,sy*scale);
 };
 auto label=[&](float a,float b,float size,float cap,const FString& text,C ink){
  auto* font=GEngine->GetLargeFont();
  float tw=0,th=0;
  GetTextSize(text,tw,th,font,1.f);
  float q=scale*FMath::Min(size/FMath::Max(1.f,th),cap/FMath::Max(1.f,tw));
  DrawText(text,ink,x+a*scale,y+b*scale,font,q,false);
 };
 C light(.91,.855,.736),accent(.987,.505,.147),muted(.53,.585,.585),edge(.104,.145,.154);
 slab(0,0,464,634,C(.009,.015,.017,.962));slab(0,0,464,3,accent);
 label(24,22,17,370,TEXT("DEEP DESERT    /    ПОЛЕВОЙ СПРАВОЧНИК"),accent);
 label(24,52,34,400,TEXT("Управление"),light);
 label(24,103,17,388,TEXT("ПЕРЕХОДЫ ПЕШКОМ"),muted);
 const TCHAR* slots[]={TEXT("3"),TEXT("4"),TEXT("7"),TEXT("0")};
 const TCHAR* names[]={TEXT("Бархан и орнитоптер"),TEXT("Подземная галерея"),TEXT("Датчики и сборщик"),TEXT("Пост перевозчика")};
 int active=pilot->DeskMode?3:pilot->IsHall?1:pilot->FieldMode?2:
    Barchan::inside(pilot->Pos.X,pilot->Pos.Y)?0:-1;
 for(int k=0;k<4;k++){
  bool selected=k==active&&!pilot->Flying;
  float b=136+k*40;
  slab(24,b,40,31,selected?accent:edge);
  label(38,b+3,23,20,slots[k],selected?C(.018,.021,.022):light);
  label(80,b+2,24,345,names[k],selected?accent:light);
 }
 const int minute39=int(pilot->Hour39*60.)%1440;
 slab(484,0,350,253,C(.009,.015,.017,.962));slab(484,0,350,3,accent);
 label(505,22,17,290,TEXT("ПУСТЫНЯ   /   МЕСТНОЕ ВРЕМЯ"),accent);
 label(505,50,34,120,pilot->SunLock39?FString(TEXT("Фикс.")):FString::Printf(TEXT("%02d:%02d"),minute39/60,minute39%60),light);
 label(639,59,19,170,pilot->SunLock39?TEXT("Свет закреплён"):pilot->Rate39==0?TEXT("Пауза"):pilot->Rate39==1?TEXT("Сутки за час"):TEXT("Сутки за 144 с"),muted);
 label(505,101,21,306,TEXT("F6        Время суток"),light);
 label(505,136,21,306,TEXT("F7        Скорость времени"),light);
 label(505,174,21,306,TEXT("Home   Высокие дюны"),pilot->Flying?muted:light);
 label(505,209,21,306,pilot->Deep39?TEXT("End      Выйти из лабиринта"):TEXT("End      Лабиринт"),pilot->Flying?muted:light);
 slab(24,309,416,1,edge);
 label(24,325,17,395,pilot->Deep39?TEXT("В ЛАБИРИНТЕ"):pilot->Flying?TEXT("В КАБИНЕ"):active<0?TEXT("НА ПОВЕРХНОСТИ"):TEXT("НА ЭТОМ УЧАСТКЕ"),accent);
 int line=0;
 auto hint=[&](const TCHAR* key,const TCHAR* action){
  float b=358+line++*((!pilot->Flying&&active==0&&Shelf34::nearby(pilot->Pos.X,pilot->Pos.Y))?31:36);
  label(24,b,21,103,key,muted);label(133,b,22,308,action,light);
 };
 if(pilot->Deep39){
  hint(TEXT("WASD"),TEXT("Идти по тоннелям"));
  hint(TEXT("Мышь"),TEXT("Направить луч"));
  hint(TEXT("6"),pilot->Torch39?TEXT("Погасить фонарь"):TEXT("Включить фонарь"));
  hint(TEXT("End"),TEXT("Вернуться"));
 }else if(pilot->Flying){
  hint(TEXT("WASD"),TEXT("Движение"));
  hint(TEXT("Пробел"),TEXT("Набрать высоту"));
  hint(TEXT("Лев. Ctrl"),TEXT("Снижение и посадка"));
  hint(TEXT("V  /  C"),TEXT("Кабина / внешние камеры"));
  hint(TEXT("E"),TEXT("Выйти после остановки"));
 }else if(active==0&&Shelf34::nearby(pilot->Pos.X,pilot->Pos.Y)){
  hint(TEXT("5"),pilot->Blocks35.elapsed<0?TEXT("Запустить обвал"):pilot->Blocks35.launched<77?TEXT("Камнепад"):TEXT("Обвал завершён"));

  hint(TEXT("1"),pilot->CrescentGust?TEXT("Унять ветер"):TEXT("Поднять ветер"));
  hint(TEXT("6"),TEXT("Восстановить камни и песок"));
  hint(TEXT("V"),pilot->Low36?TEXT("Встать"):TEXT("Осмотреть песок вблизи"));
  hint(TEXT("F8"),pilot->Weather37==0?TEXT("Солнце ниже"):pilot->Weather37==1?TEXT("Солнце выше"):TEXT("Обычный свет"));
  hint(TEXT("2 / 3"),TEXT("Арка / орнитоптер"));
 }else if(active==0&&Sill33::nearSite(pilot->Pos.X,pilot->Pos.Y)){
  hint(TEXT("WASD"),TEXT("Пройти через арку"));
  hint(TEXT("5"),pilot->Talus.open?TEXT("Остановить осыпь"):pilot->Talus.supplied>2.87995?TEXT("Запас исчерпан"):TEXT("Выпустить песок из трещины"));
  hint(TEXT("1"),pilot->CrescentGust?TEXT("Унять ветер"):TEXT("Поднять ветер"));
  hint(TEXT("2 / 6"),TEXT("Заново / к подножию"));
  hint(TEXT("3"),TEXT("Вернуться к орнитоптеру"));
 }else if(active==1){
  hint(TEXT("WASD"),TEXT("Идти по галерее"));
  hint(TEXT("5"),pilot->Condensate.open?TEXT("Закрыть затвор"):TEXT("Открыть затвор"));
  hint(TEXT("6"),pilot->HandLamp?TEXT("Погасить фонарь"):TEXT("Включить фонарь"));
  hint(TEXT("4"),TEXT("Вернуться на поверхность"));
 }else if(active==2){
  hint(TEXT("8"),pilot->Attack<0?TEXT("Вызвать подземный толчок"):TEXT("Сценарий запущен"));
  hint(TEXT("9"),TEXT("Обзорные камеры"));
  hint(TEXT("G"),TEXT("Камеры сборщика"));
  hint(TEXT("WASD"),TEXT("Идти вокруг прибора"));
 }else if(active==3){
  hint(TEXT("5"),pilot->RackTime<0?TEXT("Вызвать перевозчик"):TEXT("Задание принято"));
  hint(TEXT("6"),pilot->VanesForced?TEXT("Автоматические жалюзи"):TEXT("Закрыть жалюзи"));
  hint(TEXT("8"),TEXT("Камеры во время переноса"));
  hint(TEXT("WASD"),TEXT("Идти по настилу"));
 }else{
  hint(TEXT("E"),TEXT("Занять место пилота"));
  hint(TEXT("WASD"),TEXT("Идти пешком"));
  if(active==0){
   hint(TEXT("1"),pilot->CrescentGust?TEXT("Остановить порыв"):TEXT("Поднять ветер"));
   hint(TEXT("2"),TEXT("К каменной арке"));
   hint(TEXT("6"),TEXT("Западное подножие арки"));
  }else{
   hint(TEXT("B"),TEXT("Песчаная буря"));
   hint(TEXT("J"),TEXT("Наблюдать за атакой"));
   hint(TEXT("O"),TEXT("К пещере у мачты"));
  }
 }
 slab(24,555,416,1,edge);
 label(24,572,20,416,TEXT("Tab   Скрыть        R   Сброс        Esc   Выход"),light);
 label(24,603,16,416,TEXT("Для переходов используйте верхний ряд цифр"),muted);
}
