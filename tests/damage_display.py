"""Arm64 damage slot fixture. Add --check-target after the paired build and generation."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
TARGET = os.environ['OPENEE64_TARGET']
assert TARGET == 'macos-arm64'
sys.path[:0] = [str(ENGINE / 'tests/mods'), str(ROOT / 'scripts/build')]
import damage_points as host
import openee64_bindings
import override_texts

tables = ROOT / 'scripts/build/openee64'
api = ROOT / 'openee64/api'
name = host.NAME
signature, = [line.split('\t')[1] for line in (tables / 'next.tsv').read_text().splitlines()
              if line.startswith('damage_points\t')]
assert signature == override_texts.itanium_demangled(name)
mark, = [line.split('\t') for line in (tables / 'marks.tsv').read_text().splitlines()
         if line.startswith('patch_damage_points\t')]
assert mark[1] == 'EEGetDamageTagPoints'
assert 'EE_OVERRIDABLE(presentation)\n' + mark[2] + '\n' in (ENGINE / mark[3]).read_text()


def check_target():
    import ee
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target(TARGET)
    game = target.out / 'game'
    assert openee64_bindings.load(TARGET, None).select(signature) == name
    entries = json.loads((game / 'overridable.json').read_text())
    assert [entry['kind'] for entry in entries if entry['name'] == name] == ['presentation']
    assert '#define AGE_NEXT_damage_points "' + name + '$next"' in (api / 'gen/next.h').read_text()
    assert 'patch_damage_points(' not in (api / 'gen/left_out.cpp').read_text()
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, game, api.parent, inc, ['-O1'])
    src = api.parent / 'ageofai.c'
    ir = subprocess.check_output([*plat.head(src, 'exe', ()), '-S', '-emit-llvm', '-Xclang',
                                  '-disable-llvm-passes', '-o', '-', src], text=True, cwd=ENGINE)
    defence = next(f.split('\n}', 1)[0] for f in ir.split('\ndefine ') if '@defence_install(' in f.split('\n', 1)[0])
    assert re.search(r'@patch_damage_points\([^\n]*@damage_points_thunk', defence)
    assert not re.search(r'\bcall\b[^\n]*@(dmg_model_map_at|dmg_model_damage_points)\(', ir)
    print('PASS paired export, next label and generated defence installer path')


parser = argparse.ArgumentParser()
parser.add_argument('--check-target', action='store_true')
if parser.parse_args().check_target:
    check_target()

with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    host.prepare(tmp)
    fixture = Path(host.__file__).with_suffix('.cpp').read_text()
    # The inline destructor must count releases in the same object across both translation units.
    fixture = fixture.replace('static int released;', 'inline int released;')
    (tmp / 'host.cpp').write_text('#define main runSteps\n' + fixture)
    host.compile_host(tmp, tmp / 'host.cpp')
    (tmp / 'model.inc').write_text(fixture.split('#include "graphic.inc"')[0])
    (tmp / 'symbols.inc').write_text(f'#define DAMAGE_NAME "{name}"\n#define AGE_NEXT_damage_points DAMAGE_NAME "$next"\n')
    adapter = (api / 'engine_display.cpp').read_text()
    start = adapter.index('// over: EEGetDamageTagPoints')
    end = adapter.index('\n}', adapter.index(mark[2], start)) + 2
    (tmp / 'adapter.inc').write_text(adapter[start:end])
    source = (ROOT / 'dll/ai/defence.c').read_text(encoding='latin-1')
    guard = source[source.index('#ifdef EE_MOD_NATIVE\n// The native presentation hook'):]
    guard = guard[:guard.index('\n#endif') + len('\n#endif')]
    install = re.search(r'BOOL guard = patch_damage_points\(damage_points_thunk\);', source).group()
    (tmp / 'hook.c').write_text('''#include <stdio.h>
#define internal static
#define EE_MOD_NATIVE
#define os_atomic_xchg(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
typedef int LONG, BOOL;
static FILE *g_log;
int patch_damage_points(void (*)(void));
''' + guard + '''
int install_guard(void) {
    if (!g_log) g_log = tmpfile();
    ''' + install + '''
    return guard;
}
int warning_count(void) {
    rewind(g_log);
    int n = 0, c;
    while ((c = getc(g_log)) != EOF) n += c == '\\n';
    return n;
}
''')
    subprocess.run(['clang', *host.FLAGS[1:], '-std=c11', '-c', 'hook.c', '-o', 'hook.o'], cwd=tmp, check=True)
    subprocess.run([*host.FLAGS, '-std=c++17', '-I', tmp, '-I', ENGINE / 'include', Path(__file__).with_suffix('.cpp'),
                    'host.ll', 'hook.o', '-o', 'test'], cwd=tmp, check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS native damage hook, chain, malformed maps, both effect steps and release')
