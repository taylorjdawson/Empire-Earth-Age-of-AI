"""Exercise real intelligence Update, CountUnit and C policy without a game or a host build."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64'])
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'
API = ROOT / 'openee64/api'
HOST = ENGINE / 'src/Empire Earth/AI Thread/EECPIntelligence.cpp'
NAME = '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-target', action='store_true', help='also require the built host and regenerated bindings')
args = parser.parse_args()


def section(text, start, end='\n}'):
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)] + '\n'


def read(path):
    return (ROOT / path).read_text(encoding='latin-1')


host = HOST.read_text()
intel = read('dll/ai/intel.c')
bridge = (API / 'ai_managers.cpp').read_text()
key = 'intel_file_hp'
assert key + '\tEECPIntelligencePlayerFile::CountUnit(EEComputerPlayer*, EEUnit*, bool)' in read('scripts/build/openee64/next.tsv')
assert 'patch_intel_file_hp\tEECPIntelligencePlayerFile::CountUnit\t' in read('scripts/build/openee64/marks.tsv')
if args.check_target:
    game = ENGINE / 'build/xbuild/macos-arm64/game'
    marks = json.loads((game / 'overridable.json').read_text())
    assert [(m['kind'], m['signature']) for m in marks if m['name'] == NAME] == [('ai', 'i1 (ptr, ptr, ptr, i1)')]
    ir = (game / 'obj/Empire_Earth__AI_Thread__EECPIntelligence.cpp.entry.ll').read_text()
    assert sum('@' + NAME + '(' in line and 'call ' in line for line in ir.splitlines()) == 1
    assert 'patch_intel_file_hp(' not in (API / 'gen/left_out.cpp').read_text()
    assert '"' + NAME + '$next"' in (API / 'gen/next.h').read_text()
    assert 'patch_intel_file_hp(intel_file_filter filter);' in (API / 'gen/game_api.h').read_text()

with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    gen = tmp / 'api/gen'
    gen.mkdir(parents=True)
    if not args.check_target:
        # Only the C names needed by the isolated adapter. No simulated host inventory.
        (gen / 'types.h').write_text(''.join(f'typedef struct {t} {t};\n' for t in ('ee_unit', 'ee_player', 'ee_intel_file')))
        (gen / 'next.h').write_text(f'#define AGE_NEXT_intel_file_hp "{NAME}$next"\n')
    # Also compile the new adapter with real engine class declarations and check
    # the target ABI separately from the synthetic objects used to run the loop.
    sys.path.insert(0, str(ENGINE / 'tools'))
    import ee
    import override_entry
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    inc = [tmp, ROOT / 'openee64', xbuild.COMPAT, ENGINE / 'include',
           *[ENGINE / 'src/ThirdParty' / d for d in ('dmusic/include', 'lua/src', 'stb')],
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    src = tmp / 'adapter.cpp'
    src.write_text(bridge[:bridge.index('#include "api/layer.h"')] + '#include "api/layer.h"\n'
                   + section(bridge, '// over: EECPIntelligencePlayerFile::CountUnit', '    return alive && known;\n}'))
    cmd = [target.clang(), *target.base_flags(), '-std=c++17', '-O1', '-w', '-fno-access-control',
           *xbuild.game_dialect_flags(target, True), '-DEE_MOD_NATIVE', '-DLLE_CURRENT_HEADERS', '-DLLE_EXE_HEADERS',
           *[f'-I{path}' for path in inc], '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes', '-o', '-', src]
    text = subprocess.check_output(cmd, text=True)
    functions = [override_entry.Definition(line) for line in text.splitlines() if line.startswith('define ')]
    assert [f.signature() for f in functions if f.name == NAME] == ['i1 (ptr, ptr, ptr, i1)']
    assert NAME + '$next' in text
    (tmp / 'policy.inc').write_text(
        section(read('dll/game/api/ai_managers.c'), 'typedef int (*intel_file_filter)', 'int patch_intel_file_hp(intel_file_filter filter);')
        + section(read('dll/game/players.c'), 'internal int is_enemy(')
        + section(read('dll/game/grid.c'), 'internal int foundation_unseen(')
        + section(read('dll/game/api/map.c'), 'internal inline unsigned sight_count(')
        + section(intel, '#define INTEL_REC', 'internal int g_hif_mem[16][HIF_MEM];')
        + section(intel, 'internal unsigned intel_hash(', ' }')
        + section(intel, 'internal int intel_remembers(')
        + section(intel, 'internal int intel_revealed(')
        + section(read('dll/ai/attack.c'), 'internal int seen_by(')
        + section(intel, 'internal int g_hif_installed;', '    return 1;\n}')
        + section(intel, 'internal void intel_install('))
    (tmp / 'predicate.inc').write_text(section(host, 'bool EECPIntelligencePlayerFile::CountUnit('))
    (tmp / 'adapter.inc').write_text(section(bridge, '// over: EECPIntelligencePlayerFile::CountUnit', '    return alive && known;\n}'))
    methods = ['Reset', 'AddFamily', 'AddUnitType', 'AddUnitClass', 'Update']
    bodies = ''.join(section(host, 'void EECPIntelligencePlayerFile::' + fn + '(') for fn in methods)
    families = sorted(set(re.findall(r'\bkUnitFamily\w+', bodies)))
    (tmp / 'methods.inc').write_text('enum { ' + ', '.join(families) + ' };\n' + bodies)
    bounds = (ENGINE / 'include/lle/U2DRectangle.h').read_text()
    (tmp / 'bounds.inc').write_text(section(bounds, '    void Clear()', '\n    }') +
                                    section(bounds, '    void Extend(', '\n    }'))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', tmp,
             '-I', ENGINE / 'include', '-I', ROOT / 'openee64']
    subprocess.run(['clang', '-std=c11', *flags, '-c', ROOT / 'tests/visibility.c', '-o', tmp / 'policy.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, ROOT / 'tests/visibility.cpp', tmp / 'policy.o', '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS intelligence update, bounds, counts, nested observers and disabled paths')
