"""Check the arm64 effect chains and execute the manager with synthetic wrecks."""
import os
import re
from pathlib import Path
import subprocess
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'

api = ROOT / 'openee64/api'
cpp = (api / 'effect_lifetime.cpp').read_text()


def method(src, name):
    start = src.index(name)
    return src[start:src.index('\n}', start) + 2] + '\n'


def inline(src, name):
    return next(line for line in src.splitlines() if name in line and '{' in line) + '\n'


host = ENGINE / 'src/Empire Earth'
headers = ENGINE / 'include/ee'
manager = (host / 'Graphics Thread/EEEffectManager.cpp').read_text()
unit = (host / 'Units/EEUnit.cpp').read_text()
effect = (host / 'Graphics Thread/EEEffect.cpp').read_text()
assert 'this->mUnit->Dereference();' in method(effect, 'EEEffect::~EEEffect()')
assert 'this->mUnit->Reference();' in method(effect, 'EEEffect::EEEffect(EEUnit*')
remains = (ROOT / 'dll/engine/collect_remains.c').read_text()
physics = (ROOT / 'dll/engine/collect_remains_physics.c').read_text()
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'stock.inc').write_text(''.join(method(manager, name) for name in (
        'void EEEffectManager::AddEffect(', 'long EEEffectManager::DestroyQueued(',
        'long EEEffectManager::DestroyEffect(', 'void EEEffectManager::RemoveEffect(')) +
        method(manager, 'void EEEffectManager::Update()').replace('::Update()', '::StockUpdate()') +
        method(unit, 'void EECreateUnitDeathEffect(').replace('EECreateUnitDeathEffect(', 'StockDeath('))
    (out / 'kill.inc').write_text(method(unit, 'void EEUnit::Kill('))
    (out / 'dereference.inc').write_text(inline((headers / 'EEUnit.h').read_text(), 'void Dereference()'))
    effect_header = (headers / 'EEEffect.h').read_text()
    (out / 'release.inc').write_text(inline(effect_header, 'virtual void LastDereference()') +
                                     inline(effect_header, 'void Release()'))
    adapter, n = re.subn(r'extern "C" ([^\n]+\(\*sNext_.*?\))\n    __asm__\([^\n]+;',
                         r'extern "C" { \1; }', cpp[cpp.index('// over:'):])
    assert n == 2
    (out / 'adapter.inc').write_text(adapter)
    constants = ''.join(next(line for line in physics.splitlines() if line.startswith('#define ' + name + ' ')) + '\n'
                        for name in ('US_FX_SPLASH', 'US_FX_CRASH', 'US_FX_BOOM', 'US_BLAST_SOUND', 'US_BLAST_VOL'))
    (out / 'policy.inc').write_text(constants + method(physics, 'internal void us_pose_at(') +
        inline(physics, 'internal void us_pose(') + inline(remains, 'internal int us_effects_on(') +
        method(remains, 'internal int __thiscall us_hook_remove_effect(') +
        method(remains, 'internal void __thiscall us_hook_effects_step('))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    Path(__file__).with_suffix('.cpp'), '-o', out / 'test'], check=True)
    subprocess.run([out / 'test'], check=True)
print('PASS update, death, queued and completed effects, held references and matrix restoration')

# Check the whole production unit against actual engine headers and the generated arm64 labels.
sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
import ee
import xbuild
import openee64_check
import override_texts
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
includes = [xbuild.COMPAT, ENGINE / 'include',
            *[ENGINE / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
            *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
platform = xbuild.posix_module(target, target.out / 'game', ROOT / 'openee64', includes, ['-O1'])
override_texts.use_itanium()
texts = {}
for name in ('ageofai.c', 'api/effect_lifetime.cpp', 'api/gen/ui.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
overrides, next_slots, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown

labels = (api / 'gen/next.h').read_text()
for tag in ('effects_step', 'unit_remove_effect'):
    symbol = re.search(r'#define AGE_NEXT_' + tag + r' "(.*?)\$next"', labels)[1]
    assert symbol in overrides & next_slots, symbol
    assert {symbol, symbol + '$base'} <= platform.exported
    assert any(e['name'] == symbol and e['kind'] == 'simulation' for e in platform.marked)
    name = 'patch_' + tag
    assert calls[name] == {'collect_install'} and name not in external
    assert f'int {name}(' not in (api / 'gen/left_out.cpp').read_text()
for name in ('native_effect_pose', 'effect_mgr_step'):
    assert calls[name] == {'us_hook_effects_step'} and name not in external
assert 'us_hook_remove_effect' not in calls['effect_mgr_add_on_unit']
assert 'us_hook_effects_step' in calls['effect_mgr_add_on_unit'] & calls['effect_mgr_add_at']
assert not any('EEPhysics4Tick' in n for n in overrides)
aoc = target.out / 'game/native/Mod/aoc.dylib'
defined = set(subprocess.check_output(['nm', '-gUj', aoc], text=True).splitlines())
assert not defined & {'__ZN9EEPhysics4TickEv', '__ZN15EEEffectManager6UpdateEv',
                      '__Z23EECreateUnitDeathEffectP15EEEffectManagerP6EEUnitP15EEGraphicEffect'}
print('PASS arm64 chains, installers, generated callers and expansion ownership')
