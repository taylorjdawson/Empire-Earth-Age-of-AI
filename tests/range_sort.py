"""Exercise the paired escape sort offline. Use --check-target after arm64 generation."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
API = ROOT / 'openee64/api'
TABLES = ROOT / 'scripts/build/openee64'
sys.path[:0] = [str(ENGINE / 'tests/mods'), str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
import escape_sort
import openee64_bindings
import override_entry
import override_texts


def section(path, start, stop):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(stop, i)]


def function(path, start):
    return section(path, start, '\n}') + '\n}\n'


def row(table, key):
    rows = [r.split('\t') for r in (TABLES / table).read_text().splitlines() if r.startswith(key + '\t')]
    assert len(rows) == 1
    return rows[0][1:]


def bindings(work, mark, target):
    name = mark['name']
    signature = row('next.tsv', 'range_sort')[0]
    portable = openee64_bindings.portable_signature
    assert portable(override_texts.itanium_demangled(name)) == portable(signature)
    method, declaration, source = row('marks.tsv', 'patch_range_sort')
    assert method == 'EESortEscapeAttackers' and source == 'src/' + escape_sort.UNIT
    assert declaration in (ENGINE / source).read_text(encoding='latin-1')
    assert f'function\tattack_functions.range_sort\t{method}\t{source}' in (TABLES / 'names.tsv').read_text()
    assert 'function\tunit_functions.unit_distance\tEEGetUnitAngle\t' in (TABLES / 'names.tsv').read_text()
    label = f'#define AGE_NEXT_range_sort "{name}$next"'
    if target:
        escape_sort.target(mark)
        assert label in (API / 'gen/next.h').read_text().splitlines()
        distance = section(API / 'gen/unit.cpp', 'extern "C" float unit_distance(', '\n')
        assert 'EEGetUnitAngle(' in distance
        (work / 'bindings.inc').write_text('#include "api/layer.h"\n')
        game = ENGINE / 'build/xbuild/macos-arm64/game'
        ir = (game / 'obj/Empire_Earth__User_Interface_Thread__EEFOFindNewTargetNearOldTarget.cpp.entry.ll').read_text()
        caller = re.search(r'^define [^\n]*@_Z16EEGetEscapePoint\w+\([^\n]*\).*?^\}', ir, re.M | re.S)
        assert caller and caller[0].count('@' + name + '(') == 1 and name + '$base' not in caller[0]
    else:
        # No linked target required. Use the symbol measured by the engine fixture.
        layer = section(API / 'layer.h', '#include <cstdint>', 'extern "C" {')
        (work / 'bindings.inc').write_text(layer + 'struct ee_unit;\n' + label + '\n')
        distance = '''extern "C" float unit_distance(ee_unit* a, ee_unit* b) {
            return static_cast<float>(EEGetUnitAngle(layer::obj<EEUnit>(a), layer::obj<EEUnit>(b)));
        }'''
    (work / 'distance.inc').write_text(distance + '\n')


def run(work, target):
    mark = escape_sort.check(work)
    bindings(work, mark, target)
    math = ENGINE / 'src/Low-Level Engine/Utilities/UMath.cpp'
    escape = ENGINE / 'src' / escape_sort.UNIT
    (work / 'angles.inc').write_text(
        function(ENGINE / 'include/lle/LowLevelEngineCore.h', 'inline long UMFloatToLong(') +
        section(math, 'static const float kOneThird', 'static const float kMinusInfinity') +
        function(math, 'double UMArcCos(') + function(math, 'double UMArcTan2(') +
        function(escape, 'double EEGetUnitAngle(') +
        function(escape, 'inline bool EEUUAngleLess::operator()') +
        function(escape, 'void EESortEscapeAttackers('))
    (work / 'adapter.inc').write_text(section(API / 'attack.cpp', '// over: EESortEscapeAttackers',
                                             'extern "C" void strategy_set_unknown_3c('))
    attack = ROOT / 'dll/ai/attack.c'
    assert 'patch_range_sort(hook_range_sort)' in function(attack, 'internal void attack_install(void) {')
    (work / 'hook.c').write_text('''#define internal
#define __cdecl
typedef struct ee_unit ee_unit;
float unit_distance(ee_unit *, ee_unit *);
void range_sort(void **, void **, ee_unit *);
''' + function(attack, 'internal void __cdecl hook_range_sort('))
    common = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
    subprocess.run(['clang', '-std=c11', *common, '-c', work / 'hook.c', '-o', work / 'hook.o'], check=True)
    cxx = ['clang++', '-std=c++17', '-I', work, '-I', math.parent, '-I', ENGINE / 'include',
           '-I', ROOT / 'openee64', Path(__file__).with_suffix('.cpp')]
    ir = subprocess.check_output([*cxx, '-S', '-emit-llvm', '-o', '-'], text=True)
    assert override_entry.module_scan({'range': ir}, [mark]) == [mark['name']]
    assert mark['name'] + '$next' in ir
    subprocess.run([*cxx, *common, work / 'hook.o', '-o', work / 'fixture'], check=True)
    subprocess.run([work / 'fixture'], check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        run(Path(folder), args.check_target)
