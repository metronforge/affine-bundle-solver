"""Check observation coverage and reproduce the report from raw rows."""
import csv
import sys
from pathlib import Path
from statistics import median

root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parent / 'raw'

def rows(name, paths):
    with (root / name).open() as f:
        data = list(csv.DictReader(f))
    assert len(data) == len(paths)*3*10
    for n in (64, 257, 512):
        for path in paths:
            group = [r for r in data if int(r['n']) == n and r['path'] == path]
            assert [int(r['trial']) for r in group] == list(range(-1, 9))
            assert all(int(r['total_ns']) > 0 for r in group)
            yield n, path, group[1:]

for n, path, block in rows('profile.csv', ['unique', 'check']):
    print(n, path, *(round(100*median(int(r[k])/int(r['total_ns']) for r in block), 2)
                     for k in list(block[0])[4:]))

times = {(n, p): median(int(r['total_ns']) for r in block)
         for n, p, block in rows('timing.csv',
                                ['unique', 'base1', 'snapshot1', 'base8', 'snapshot8'])}
for n in (64, 257, 512):
    print(n, 'unique(ns)', times[n, 'unique'], 'snapshot(bytes)', 8*(n*n+2*n))
    for k in ('1', '8'):
        base, reuse = (times[n, p+k] for p in ('base', 'snapshot'))
        print(k, base, reuse, round(100*(1-reuse/base), 2))
