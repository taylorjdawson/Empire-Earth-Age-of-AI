"""Run the actual C trigger commands with generated accessors and instrumented native scenario objects."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
gen = api / 'gen'
source = (root / 'dll/test/scen.c').read_text(encoding='latin1')
names = set(re.findall(r'\b((?:trigger_|trig_|scen_|scenario_|sm_)\w+)\(', source))
prototypes = [l for l in (gen / 'game_api.h').read_text().splitlines()
              if re.match(r'^[\w *]+\b(\w+)\([^;{}]*\);', l) and l.split('(')[0].split()[-1].strip('*') in names]
generated = [l for path in sorted(gen.glob('scenario*.cpp')) for l in path.read_text().splitlines()
             if l.startswith('extern "C"') and l.split('(')[0].split()[-1].strip('*') in names]
world = (api / 'world.cpp').read_text()
bodies = world[world.index('template<class T>\nstatic sm_view scenarioView'):].split('// End scenario pipe')[0]
with tempfile.TemporaryDirectory() as temp:
    work = Path(temp)
    (work / 'prototypes.inc').write_text('\n'.join(prototypes))
    (work / 'scenario.inc').write_text('\n'.join(generated) + '\n' + bodies)
    args = ['-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', work,
            '-I', root / 'dll', '-I', api.parent]
    subprocess.run(['clang', '-std=c2x', *args, '-c', Path(__file__).with_suffix('.c'), '-o', work / 'cmd.o'], check=True)
    subprocess.run(['clang++', '-std=c++20', *args, Path(__file__).with_suffix('.cpp'), work / 'cmd.o',
                    '-o', work / 'scenario'], check=True)
    subprocess.run([work / 'scenario'], check=True)
print(f'PASS native scenario command fixture and {len(generated)} generated accessors')
