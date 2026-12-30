"""Compile Phoenix aggregate histories in parallel. No game or database access."""
import argparse, json, math, os, re
from collections import Counter, defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
KEY = re.compile(r'bc2v2_(?:cq|sp)\d{1,3}_[0-9a-f]{8}')
WIDTH = dict(stuck=12, vstuck=3, water=3, walk=3, drive=3, kill=3, death=3, spot=6)

def compile_map(task):
    file, catalog = task
    key = file.stem
    cells = defaultdict(Counter)
    traffic = defaultdict(Counter)
    totals = Counter()
    raw = []
    source = file.read_text(encoding='utf-8-sig', errors='replace')
    match = re.search(r'Levels/([A-Za-z0-9_]+)',source)
    code = match[1].lower() if match else ''
    meta = catalog.get(code, {})
    for line in source.splitlines():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        kind, *words = line.split()
        if WIDTH.get(kind) != len(words):
            raise ValueError(f'{key} unknown record or incorrect length')
        v = list(map(float,words))
        if not all(math.isfinite(f) and abs(f)<1000000 for f in v):
            raise ValueError(key+' invalid number')
        totals[kind] += 1
        raw.append(kind+' '+' '.join(format(f,'.12g') for f in v))
        if kind in ('walk','drive','death','kill'):
            traffic[math.floor(v[0]/8),math.floor(v[1]/8)][kind] += max(0,v[2])
            continue
        x,y,z = math.floor(v[0]/8), math.floor(v[1]/4), math.floor(v[2]/8)
        if kind == 'stuck':
            c = cells[x,y,z]
            c['fail'] += max(0,v[10]) + .25*max(0,v[4]) + 2*(v[11]>0)
            c['resolved'] += sum(max(0,f) for f in v[5:10])
        elif kind == 'vstuck':
            cells[x,y,z]['jam'] += 1
    # Smooth with a prior, reducing confidence where people traversed the area.
    # XZ-only evidence can dampen a penalty but cannot create one on another floor.
    rows = []
    for (x,y,z),c in sorted(cells.items()):
        t = traffic[x,z]
        f = c['fail']
        j = c['jam']
        foot = .75*f/(3+f+c['resolved']+math.log1p(t['walk']))
        jam = j/(1+j+.4*math.log1p(t['drive']))
        light = min(.85, .94*jam+.12*foot)
        heavy = min(1.15, 1.45*jam+.18*foot)
        if max(foot,light,heavy) >= .005:
            rows.append(f'{x} {y} {z} {foot:.5f} {light:.5f} {heavy:.5f}')
    if len(rows)>4096 or not raw:
        raise ValueError(key+' empty history or profile too large')
    header = '# Phoenix Levels/'+meta.get('code','unknown')+' ('+key+')'
    return (dict(key=key, **meta, records=len(raw), counts=dict(totals), cells=len(rows)),
            '\n'.join([header]+raw)+'\n', '\n'.join([f'PHX1 {key} {len(rows)}']+rows)+'\n')

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cache',type=Path,required=True)
    p.add_argument('--fallback',type=Path)
    p.add_argument('--output',type=Path,default=HERE/'pack')
    p.add_argument('--workers',type=int,default=min(4,os.cpu_count() or 1),choices=range(1,17))
    a = p.parse_args()
    catalog = json.loads((HERE/'catalog.json').read_text(encoding='utf-8-sig'))
    levels = {m['code'].lower():m for m in catalog}
    if len(levels)!=len(catalog):
        raise ValueError('ambiguous level codes')
    out = a.output/'navcache'
    files = {}
    for d in [a.fallback,a.cache]:
        if d:
            if not d.is_dir() or d.resolve()==out.resolve():
                p.error('Use a separate existing input directory')
            files.update({f.stem:f for f in d.glob('*.learn') if KEY.fullmatch(f.stem)})
    if not files:
        p.error('No Phoenix histories')
    with ProcessPoolExecutor(max_workers=a.workers) as pool:
        results = list(pool.map(compile_map, [(files[k],levels) for k in sorted(files)]))
    out.mkdir(parents=True,exist_ok=True)
    if any(f.stem not in files for f in out.glob('*.predict')):
        p.error('Different map set. Choose a fresh output directory.')
    report = []
    for meta,history,model in results:
        report.append(meta)
        for ext,data in [('learn',history),('predict',model)]:
            file = out/(meta['key']+'.'+ext)
            file.with_suffix('.tmp').write_bytes(data.encode('ascii'))
            file.with_suffix('.tmp').replace(file)
        print(meta['key'],meta.get('title','unknown'),meta.get('mode',''),meta['cells'],'cells')
    (a.output/'keys.txt').write_bytes(('\n'.join(r['key'] for r in report)+'\n').encode())
    covered = {r['code'] for r in report if 'code' in r and r['cells']}
    missing = [m for m in catalog if m['code'] not in covered]
    (a.output/'coverage.json').write_bytes((json.dumps(dict(profiles=report,missing=missing),indent=2)+'\n').encode())
    print(len(covered),'of',len(catalog),'map/modes,',sum(r['records'] for r in report),'records,',sum(r['cells'] for r in report),'cells')

if __name__=='__main__':
    main()
