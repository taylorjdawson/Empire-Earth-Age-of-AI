"""Aircraft suppression, native forwarding, stock manager ownership and arm64 call-site checks."""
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
SRC = ENGINE / 'src/Empire Earth'
SITES = ('air_crash_effect', 'heli_crash_effect', 'air_crash_splash', 'heli_crash_splash')


def body(text, start):
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    bindings = (API / 'gen/game_api.h').read_text(encoding='latin-1').splitlines()
    prefixes = ('typedef int (__thiscall *effect_mgr_add_on_unit_fn)', 'typedef int (__thiscall *effect_mgr_add_at_fn)',
                *('int patch_' + tag + '(' for tag in SITES))
    decls = [line for line in bindings if line.startswith(prefixes)]
    assert len(decls) == len(prefixes), decls
    (work / 'declarations.inc').write_text('\n'.join(decls) + '\n')
    remains = (ROOT / 'dll/engine/collect_remains.c').read_text()
    hooks = remains[remains.index('internal int us_effects_on(void) {'):remains.index('// the same death effect as')]
    (work / 'decisions.inc').write_text(hooks)
    collect = (ROOT / 'dll/engine/collect.c').read_text()
    install = body(collect, 'internal void collect_install(void) {')
    start = install.index('patch_air_crash_effect(')
    chain = install[start:install.index(' && patch_unit_remove_effect(', start)]
    (work / 'install.inc').write_text('return ' + chain + ';\n')
    cpp = (API / 'aircraft_effects.cpp').read_text()
    (work / 'adapters.inc').write_text(cpp[cpp.index('// over:'):])
    manager = (SRC / 'Graphics Thread/EEEffectManager.cpp').read_text()
    stock = ''.join(body(manager, ret + ' EEEffectManager::' + name + '(') for ret, name in
                    [('void', 'AddEffect'), ('void', 'RemoveEffect'), ('void', 'ClearEffects'),
                     ('long', 'CreatePlacedEffect'), ('long', 'CreateUnitEffect')])
    for model in ['Airplane', 'Helicopter']:
        source = (SRC / 'Physics Thread' / ('EEPM' + model + '.cpp')).read_text()
        for kind in ['Effect', 'Splash']:
            name = 'EE' + model + 'Crash' + kind
            stock += body(source, 'long ' + name + '(').replace(name, 'stock' + name)
    (work / 'stock.inc').write_text(stock)
    flags = ['-g', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', work, '-I', API.parent, '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'aircraft_effects.c',
                    '-o', work / 'hooks.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'aircraft_effects.cpp', work / 'hooks.o',
                    '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
    import ee
    import openee64_check
    import override_texts
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    texts = {}
    for src in (API.parent / 'ageofai.c', API / 'aircraft_effects.cpp'):
        texts[src.relative_to(API.parent).as_posix()] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
             '-o', '-', src], text=True, cwd=ENGINE)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    override_texts.use_itanium()
    missing = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
    assert not missing, missing
    assert overrides == labels and len(overrides) == 4 and not conflicts, (overrides ^ labels, conflicts)
    bindings = (API / 'gen/next.h').read_text()
    left_out = (API / 'gen/left_out.cpp').read_text()
    for tag in SITES:
        assert 'patch_' + tag + '(' not in left_out, tag
        name = bindings.split('#define AGE_NEXT_' + tag + ' "')[1].split('$next"')[0]
        assert name in overrides, tag
        assert calls['patch_' + tag] == {'collect_install'} and 'patch_' + tag not in external, tag
    print('PASS four arm64 aircraft decisions in collect_install and four distinct next bindings')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as path:
        fixture(Path(path))
    if args.check_target:
        check_target()
