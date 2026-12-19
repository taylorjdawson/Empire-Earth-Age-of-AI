"""Compile the candidate hook with the host predicate and both real C filter policies."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64'])
HOST = ENGINE / 'src/Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'


def extract(path, start, end='\n}'):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)]


with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    (tmp / 'stock.inc').write_text(extract(HOST, 'bool EEUUTargetSearch::IsCandidate('))
    (tmp / 'bridge.inc').write_text(extract(ROOT / 'openee64/api/attack.cpp', '// over: EEUUTargetSearch::IsCandidate',
                                          'layer::obj<EEUUTargetSearch>(o)->mPlayer);\n}'))
    (tmp / 'filters.inc').write_text('\n'.join([
        extract(ROOT / 'dll/game/world.c', 'typedef int (*target_skip_fn)', 'return g_target_hooked;\n}'),
        extract(ROOT / 'dll/ai/spoils.c', 'internal int sp_building('),
        extract(ROOT / 'dll/ai/spoils.c', 'internal int sp_target_skip('),
        extract(ROOT / 'dll/engine/groupmove.c', 'internal int ff_harmless_building(ee_unit *me, ee_player *pl, ee_unit *cand) {'),
        extract(ROOT / 'dll/engine/groupmove.c', 'internal int ff_target_skip('),
    ]))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', tmp, '-I', ENGINE / 'include', '-I', ROOT / 'openee64',
                    ROOT / 'tests/target_search.cpp', '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('Native auto-target eligibility, surrender and formation filters passed')
