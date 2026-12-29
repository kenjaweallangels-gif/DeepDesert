from pathlib import Path
lines=[dict(item.split('=',1) for item in s.split('CONTROL ')[1].split()) for s in Path('worm.log').read_text(errors='replace').splitlines() if 'CONTROL t=' in s]
samples=[(float(d['t']),float(d['attack']),int(d['puffs'])) for d in lines]
assert any(t<4 and a<0 for t,a,n in samples)
assert any(7<t<13 and a>1 and n>120 for t,a,n in samples)
assert any(t>38 and a>32 for t,a,n in samples)
assert all(a<=b for (_,a,_),(_,b,_) in zip(samples,samples[1:]))
print('Final seconds, attack time, dust count',samples[-1])
