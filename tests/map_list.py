"""After paired generation, exercise the native random map registration and selection paths offline."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
API = ROOT / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64']).resolve()


def body(text, start):
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    maps = (ROOT / 'dll/engine/mapgen.c').read_text(encoding='latin-1')
    wire = (ROOT / 'dll/eeaimod.c').read_text(encoding='latin-1')
    install = body(wire, 'internal void install(HMODULE self) {')
    disabled = install.index('if (!g_set.enabled) {')
    sim = install.index('int sim = !g_set.vanilla_compatible;')
    call = install.index('mapgen_install();')
    gate = install.rindex('if (sim) {', sim, call)
    assert disabled < sim < gate < call and install.count('mapgen_install();') == 1
    (work / 'gates.inc').write_text(install[disabled:install.index('\n        }', disabled) + 10] + '\n'
                                    + install[sim:install.index('\n', sim)] + '\n'
                                    + install[gate:install.index('\n    }', call) + 6])
    (work / 'hooks.inc').write_text(
        maps[maps.index('#define MG_NAME'):maps.index('// the seed of the options')]
        + maps[maps.index('internal const char *mapgen_name_text('):maps.index('// THE BIOMES')]
        + body(maps, 'internal void mg_host_seen(')
        + body(maps, 'internal uint8_t __cdecl hook_lobby_check(')
        + body(maps, 'internal int __cdecl hook_random_map_create(')
        + body(maps, 'internal void mapgen_install('))
    bindings = (API / 'gen/game_api.h').read_text(encoding='latin-1').splitlines()
    prefixes = ('typedef int (__cdecl *random_map_types_load_fn)', 'typedef int (__cdecl *random_map_create_fn)',
                'int patch_random_map_types_load(', 'int random_map_types_load(', 'int patch_random_map_create(',
                'int random_map_create(', 'unsigned map_types_count(', 'ee_map_type *map_types_at(',
                'const char *map_type_name_text(', 'void map_types_add(', 'const char *wstring_text(',
                'enum { MOD_MSG_TEST,', 'typedef void (*mod_msg_fn)', 'int mod_msg_install(', 'void mod_msg_on(')
    declarations = [line for line in bindings if line.startswith(prefixes)]
    assert len(declarations) == len(prefixes)
    (work / 'declarations.inc').write_text('\n'.join(declarations) + '\n')
    assert 'patch_random_map_types_load(' not in (API / 'gen/left_out.cpp').read_text()
    assert 'random_map_types_load(' not in (API / 'gen/random_map.cpp').read_text()
    assert 'AGE_NEXT_random_map_types_load "_ZN11EERandomMap10InitializeERK10FSFileSpec$next"' in (
        API / 'gen/next.h').read_text()
    messages = (API / 'messages.cpp').read_text()
    (work / 'messages.inc').write_text(
        body(messages, 'extern "C" void mod_msg_on(') + body(messages, 'extern "C" int mod_msg_install('))
    native = (API / 'random_map.cpp').read_text()
    (work / 'native.inc').write_text(
        body((API / 'game.cpp').read_text(), 'extern "C" const char *wstring_text(')
        + body(native, 'extern "C" void map_types_add(')
        + native[native.index('extern "C" const char *map_type_name_text('):native.index('// over: EERandomMap::Generate')])
    flags = ['-g', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', work,
             '-I', API.parent, '-I', ROOT / 'dll', '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'map_list.c', '-o', work / 'hooks.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'map_list.cpp', work / 'hooks.o',
                    '-o', work / 'test'], check=True)
    subprocess.run([work / 'test', 'cold'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
    import ee
    import openee64_check
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    texts = {}
    for src in (API.parent / 'ageofai.c', API / 'random_map.cpp', API / 'gen/random_map.cpp'):
        texts[src.relative_to(API.parent).as_posix()] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
             '-o', '-', src], text=True, cwd=ENGINE)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    name = '_ZN11EERandomMap10InitializeERK10FSFileSpec'
    assert name in overrides and overrides == labels and not conflicts
    assert 'install' in calls['mod_msg_install'] and 'mapgen_install' in calls['mod_msg_on']
    assert 'mapgen_install' in calls['patch_random_map_types_load']
    assert 'hook_random_map_types_load' in calls['random_map_types_load']
    assert 'hook_random_map_types_load' in calls['mapgen_types_add']
    assert 'mapgen_types_add' in calls['map_types_add']
    assert 'mapgen_name_text' in calls['wstring_text']
    assert not external.intersection({'patch_random_map_types_load', 'random_map_types_load', 'map_types_add'})
    print('PASS arm64 initializer chain, ABI and direct registration calls')


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-target', action='store_true')
args = parser.parse_args()
with tempfile.TemporaryDirectory() as folder:
    fixture(Path(folder))
if args.check_target:
    check_target()
