import csv
import os
import random
import re
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parent
out = root / 'compute-runs'
csv_path = root / 'compute-measurements.csv'
env = dict(os.environ, ANYPS5_REQUIRE_VULKAN='1', ANYPS5_NO_SHADER_CACHE='1', APS5_PREBUILD_THREADS='4')
for key in ['VK_LAYER_PATH', 'VK_INSTANCE_LAYERS', 'VK_LOADER_DEBUG', 'APS5_PROFILE_DRAW']:
    env.pop(key, None)
rng = random.Random(28208)
pairs = [(base, q) for base in ['main', 'pr27872'] for q in ['compute', 'graphics']]
sequence = []
for block in range(12):
    rng.shuffle(pairs)
    for base, queue in pairs:
        order = [base, base + '-hit']
        if (block + (queue == 'graphics') + (base == 'main')) % 2:
            order.reverse()
        sequence.extend((block, queue, name) for name in order)
with csv_path.open('w', newline='') as stream:
    writer = csv.writer(stream)
    writer.writerow(['pair', 'order', 'queue', 'build', 'phase', 'batches', 'ms_per_batch', 'created', 'built_ahead', 'adopted'])
    for index, (block, queue, build) in enumerate(sequence):
        directory = out / build
        result = subprocess.run([str(directory / 'bench.exe'), queue], cwd=directory, env=env, capture_output=True, text=True, errors='replace', timeout=60)
        (directory / f'{block}-{queue}.log').write_text(result.stdout + result.stderr, encoding='utf-8')
        rows = re.findall(r'^BENCH (prime|oldwarm|replacement|resident) (\d+) ([\d.]+) (\d+) (\d+) (\d+)', result.stdout, re.M)
        if result.returncode or len(rows) != 4:
            sys.exit(f'Failed {block=} {queue=} {build=}: {result.returncode}, {result.stderr[-1000:]}')
        if any(int(row[3]) != (24 if row[0] in ['replacement','prime'] else 0) for row in rows):
            sys.exit(f'Unexpected pipeline count: {rows}')
        for row in rows:
            writer.writerow([block + 1, index + 1, queue, build, *row])
        stream.flush()
        if (index + 1) % 8 == 0:
            print(f'{index + 1}/{len(sequence)} runs finished', flush=True)

