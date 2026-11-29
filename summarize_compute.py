import csv
import random
import statistics
from collections import defaultdict
from pathlib import Path

samples = defaultdict(dict)
with Path(__file__).with_name('compute-measurements.csv').open() as stream:
    for row in csv.DictReader(stream):
        samples[row['queue'], row['phase'], row['build']][int(row['pair'])] = row
rng = random.Random(28208)
for base in ['main', 'pr27872']:
    for queue in ['compute','graphics']:
        for phase in ['replacement','resident']:
            a, b = [samples[queue, phase, variant] for variant in [base,base+'-hit']]
            keys = sorted(set(a) & set(b))
            if not keys: continue
            left = [float(a[k]['ms_per_batch']) for k in keys]
            right = [float(b[k]['ms_per_batch']) for k in keys]
            gain = [100*(1-y/x) for x,y in zip(left,right)]
            boots = sorted(statistics.median(rng.choices(gain,k=len(keys))) for _ in range(5000))
            ahead = sorted({int(b[k]['built_ahead']) for k in keys})
            print(f'{base:8} {queue:8} {phase:12} n={len(keys)} ms={statistics.median(left):.3f}/{statistics.median(right):.3f} gain={statistics.median(gain):+.1f}% CI=[{boots[125]:+.1f},{boots[4874]:+.1f}] wins={sum(x>0 for x in gain)} ahead={ahead}')

