import csv
import os
import re
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parent
env = dict(os.environ, ANYPS5_REQUIRE_VULKAN='1', ANYPS5_NO_SHADER_CACHE='1', APS5_PREBUILD_THREADS='4')
for name in list(env):
    if name.startswith(('APS5_TRACE_', 'APS5_PROFILE_')) or name in ('VK_INSTANCE_LAYERS', 'VK_LOADER_DEBUG', 'VK_LAYER_PATH'):
        del env[name]
with (root / 'current-main.csv').open('w', newline='') as stream:
    writer = csv.writer(stream)
    writer.writerow('pair order queue build phase batches ms_per_batch created built_ahead adopted'.split())
    for pair in range(12):
        order = ['main', 'candidate']
        if pair % 2:
            order.reverse()
        for i, arm in enumerate(order):
            directory = root / 'compute-runs' / ('trace-' + arm)
            result = subprocess.run([str(directory / 'bench.exe'), 'compute'], cwd=directory, env=env, capture_output=True, text=True, errors='replace', check=True, timeout=60)
            rows = re.findall(r'^BENCH (prime|oldwarm|replacement|resident) (\d+) ([\d.]+) (\d+) (\d+) (\d+)', result.stdout, re.M)
            assert len(rows) == 4
            assert all(int(row[3]) == (24 if row[0] in ('prime','replacement') else 0) for row in rows)
            for row in rows:
                writer.writerow([pair + 1, 2 * pair + i + 1, 'compute', arm, *row])
            stream.flush()

