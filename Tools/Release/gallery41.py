"""Local footage viewer and an optional public, game-only Markdown index."""
import argparse
import datetime as dt
import html
import json
import re
import sys
from pathlib import Path
from report41 import root, read, snapshot
from progress40 import names, number
from edits42 import edits

raw = 'https://raw.githubusercontent.com/kenjaweallangels-gif/DeepDesert/'
cdn = 'https://cdn.jsdelivr.net/gh/kenjaweallangels-gif/DeepDesert@'
pattern = re.compile(r'(\d{8}-\d{6})-(v[0-9]+[a-z]*)-(\d{2})-([A-Za-z]+)-sun([012])')
angles = ('основное солнце', 'низкое солнце', 'высокое солнце')


def parse(tag):
    match = pattern.fullmatch(tag)
    if not match:
        raise ValueError('Unexpected report tag')
    date, version, seq, scene, sun = match.groups()
    stamp = dt.datetime.strptime(date, '%Y%m%d-%H%M%S').strftime('%d.%m · %H:%M')
    if scene=='Clasts' and version=='v42b':
        return stamp, version, seq, 'Камнепад в ущелье', 12
    title = names[scene]
    if sun != '0' or scene == 'Drift':
        title += ' · ' + angles[int(sun)]
    return stamp, version, seq, title, 36 if scene == 'Brink' else 42


def markdown(files):
    # Derive the public gallery solely from the four media paths in each Git tree.
    paths = set(files)
    tags = sorted({p.split('/')[0] for p in paths if p.endswith('/scene.mp4')}, reverse=True)
    print('# Deep Desert · Записи из игры\n')
    print('Проверки в Unreal Engine 5. Камера проходит заданный маршрут. Время подготовки указано по Москве. MP4 · 720p · 30 кадров/с · без звука.\n')
    for i, tag in enumerate(tags):
        stamp, version, seq, title, seconds = parse(tag)
        if any(f'{tag}/still{n}.jpg' not in paths for n in range(1, 4)):
            raise ValueError('Missing photo')
        url = raw + 'playtest-media/' + tag
        print(f'## {title}\n\n{stamp} МСК · {version} · маршрут {seq}\n')
        if version.startswith('v42'):
            scene = pattern.fullmatch(tag).group(4)
            older = 'v42a' if scene=='Clasts' else 'v40b'
            print(f"{edits[scene]}\n\nСлева и в первом кадре — {older}. Справа и во втором кадре — {version}. Камера проходит тот же маршрут.\n")
        stream = cdn + 'playtest-media/' + tag + '/scene.mp4'
        labels = ('До', 'После', 'Ещё кадр') if version.startswith('v42') else ('Кадр 1', 'Кадр 2', 'Кадр 3')
        photos = ' · '.join(f'[{label}]({url}/still{n}.jpg)' for n,label in enumerate(labels,1))
        print(f'[**Смотреть видео · {seconds} с**]({stream}) · [Скачать MP4]({url}/scene.mp4) · {photos}\n')
        if not i:
            for n in (1, 2):
                print(f'[![{title}, кадр {n}]({url}/still{n}.jpg)]({url}/still{n}.jpg)\n')


def entries():
    for path in sorted(root.glob('*/report.json'), reverse=True):
        tag = path.parent.name
        stamp, version, seq, title, seconds = parse(tag)
        record = read(path)
        if record['source'] != tag[16:] or record['seconds'] != seconds:
            raise ValueError('Invalid report metadata')
        public = path.with_name('public-url.txt')
        link = public.read_text().strip() if public.exists() else ''
        if not re.fullmatch(re.escape(raw) + r'[0-9a-f]{40}/' + re.escape(tag), link):
            link = ''
        watch = link.replace(raw, cdn) + '/scene.mp4' if link and path.with_name('stream-ok').is_file() else ''
        extra = dt.datetime.fromisoformat(record['time']) >= dt.datetime.fromisoformat(record['until'])
        caption=edits.get(record['scene'],'') if record.get('comparison') else ''
        yield dict(caption=caption,tag=tag, time=stamp, scene=title, route=seq, version=version, extra=extra,
                   seconds=seconds, url=link, watch=watch, completed=record['completed'],
                   samples=record['render_samples'], baseline=record.get('baseline',version), errors=record['errors'])


def local():
    template = Path(__file__).with_suffix('.html').read_text()
    cards = []
    for e in entries():
        tag = e['tag']
        title = html.escape(e['scene'])
        kind = 'Дополнительная запись' if e['extra'] else 'Маршрут'
        if e['caption']:kind=f"{e['baseline']} → {e['version']} · Сравнение"
        status = f'<a href="{e["url"]}/scene.mp4">Открыть MP4 на GitHub</a>' if e['url'] else 'На этом ПК'
        images = ''.join(f'<a href="{tag}/still{n}.jpg"><img loading="lazy" src="{tag}/still{n}.jpg" alt="{title} · кадр {n}"></a>' for n in range(1, 4))
        cards.append(f"""<article>
<small>{e['time']} МСК &nbsp; / &nbsp; {e['version']} · {kind} {e['route']}</small>
<h2>{title}</h2>
{('<p>'+html.escape(e['caption'])+' Кадры под видео идут в порядке «до», «после» и ещё один вид новой сборки.</p>') if e['caption'] else ''}
<video controls playsinline preload="none" poster="{tag}/still2.jpg" src="{tag}/scene.mp4"></video>
<div class="frames">{images}</div>
<footer><span>Видео {e['seconds']} с · {number(e['samples'])} выборок света на вершину</span>{status}</footer>
</article>""")
    tmp = root / 'index.next'
    tmp.write_text(template.replace('@@CARDS@@', '\n'.join(cards)))
    tmp.replace(root / 'index.html')


def digest():
    status, _, _ = snapshot()
    print(json.dumps(dict(status=status, reports=list(entries())[:4]), ensure_ascii=False))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--digest', action='store_true')
    actions.add_argument('--markdown', action='store_true')
    args = parser.parse_args()
    if args.markdown:
        markdown(sys.stdin.read().splitlines())
    elif args.digest:
        digest()
    else:
        local()
