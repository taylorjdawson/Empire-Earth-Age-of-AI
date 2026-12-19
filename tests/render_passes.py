"""After gen_openee64.py, check real pass dispatch and compare model transforms."""
import os
import re
from pathlib import Path
import subprocess
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'

# Check the whole production unit against actual engine headers before isolating it.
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
for name in ('ageofai.c', 'api/render_passes.cpp', 'api/engine_display.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
overrides, next_slots, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown

for name in ('patch_frame_passes', 'patch_effect_passes', 'patch_model_transforms'):
    assert name in calls and name not in external, name
for name in ('patch_units_ground_pass', 'patch_units_pick_rect', 'patch_units_pick_mouse', 'patch_prepare_transforms',
             'patch_rain_draw', 'patch_snow_draw', 'patch_disease_draw', 'patch_virus_draw', 'patch_hurricane_draw',
             'patch_water_splash_draw', 'patch_particle2d_draw', 'patch_particle3d_draw'):
    assert name not in calls, name
for name in ('native_wall_finish', 'native_wall_indices', 'native_wall_vertices'):
    assert calls[name] == {'ws_skirt_make'} and name not in external, name
assert {'wx_make', 'wx_caps', 'patch_acquire', 'graphics_lock'}.isdisjoint(calls)
cpp = (ROOT / 'openee64/api/render_passes.cpp').read_text()
labels = (ROOT / 'openee64/api/gen/next.h').read_text()
names = re.findall(r'AGE_NEXT_(\w+)', cpp)
assert len(set(names)) == len(names) == 12
for key in names:
    symbol = re.search(r'#define AGE_NEXT_' + key + r' "(.*?)\$next"', labels)[1]
    assert symbol in overrides and symbol in next_slots, symbol
c = (ROOT / 'dll/engine/collect.c').read_text()
assert 'g_uc_during_ok = passes && g_uc_installed;' in c
graphics = ENGINE / 'src/Low-Level Engine/Graphics Engine'


def method(file, name):
    src = (graphics / file).read_text()
    return src[src.index(name):].split('\n}', 1)[0] + '\n}\n'


with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    body = cpp[cpp.index('// Frame picks'):]
    (out / 'passes.inc').write_text('\n'.join(line for line in body.splitlines() if '__asm__' not in line))
    pieces = [c[c.index('internal int uc_frame_during'):c.index('#else', c.index('internal int uc_frame_during'))],
              c[c.index('#define PT_SLOTS'):c.index('internal void pt_clock(')],
              c[c.index('internal pt_e *pt_entry'):c.index('// (read, drawn and put back')],
              c[c.index('internal float ws_progress'):c.index('#else', c.index('internal float ws_progress'))] + '#endif',
              c[c.index('internal void mt_quat'):c.index('// the first frame of the pose')]]
    (out / 'policy.inc').write_text('\n'.join(pieces))
    stock = method('GEModel.cpp', 'void GEModel::PrepareTransforms()').replace('::PrepareTransforms()', '::Stock()')
    apply = method('GETransformation.cpp', 'void GETransformation::Apply(const GETransformation&')
    (out / 'stock.inc').write_text(apply + stock)
    owner = ENGINE / 'src/Empire Earth/Data Pre-Loading Thread/EEGraphicObject.cpp'
    source = owner.read_text()
    methods = ['GEModel* EEGraphicObject::AcquireMediaModel', 'long EEGraphicObject::LoadMedia()',
               'long EEGraphicObject::UnloadMedia()']
    (out / 'media.inc').write_text(''.join(sig + source.split(sig, 1)[1].split('\n}', 1)[0] + '\n}\n' for sig in methods))
    for name in ('render_passes', 'media_owner'):
        exe = out / name
        subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                        ROOT / 'tests' / (name + '.cpp'), '-o', exe], check=True)
        subprocess.run([exe], check=True)
print('PASS scoped frame calls, effect locks and restoration, pose interpolation and stock matrix comparison, media acquisition')
