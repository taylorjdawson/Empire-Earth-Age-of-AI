"""Verify the real Mac acquisition path and exercise wall policy on synthetic media."""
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
for name in ('ageofai.c', 'api/media_load.cpp', 'api/engine_display.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
overrides, next_slots, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown

assert calls['patch_media_load'] == {'draw_many_install'}
assert calls['native_wall_catalog'] == {'walls_new_game'}
assert {'patch_media_load', 'native_wall_catalog'}.isdisjoint(external)
assert {'graphics_lock', 'patch_acquire', 'wx_make', 'wx_caps', 'ws_acquire', 'hook_acquire', 'ws_gfx_loaded'}.isdisjoint(calls)
assert calls['ws_skirt_make'] == {'ws_prepare_media'}
for name in ('native_wall_finish', 'native_wall_indices', 'native_wall_vertices', 'rasterizer_create_polygon_array',
             'rasterizer_create_vertex_array', 'polygons_get_count'):
    assert calls[name] == {'ws_skirt_make'}, (name, calls[name])
for name in ('dmg_model_acquire', 'dmg_model_release'):
    assert 'ws_fit_piece' in calls[name]
labels = (ROOT / 'openee64/api/gen/next.h').read_text()
symbol = re.search(r'#define AGE_NEXT_media_model "(.*?)\$next"', labels)[1]
assert symbol in overrides and symbol in next_slots

# Compile the inactive extension builder separately. Only a renderer
# owning its unfold table could call it. Never route it through the loader.
source = ROOT / 'openee64/ageofai.c'
extensions = subprocess.check_output(
    [*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
     '-include', source, '-x', 'c', '-o', '-', '-'], cwd=ENGINE, text=True,
    input='int build_extensions(ee_rasterizer *r, ee_model *m, uint32_t *n) { return wx_make(r,m,n); }\n')
_, _, _, folded, _ = openee64_check.inspect_ir({'extensions.c': extensions}, platform)
assert folded['wx_make'] == {'build_extensions'}
for name in ('native_wall_finish', 'native_wall_indices', 'native_wall_vertices', 'rasterizer_create_polygon_array',
             'rasterizer_create_vertex_array', 'polygons_get_count'):
    assert folded[name] == {'ws_skirt_make', 'wx_make'}, (name, folded[name])
assert {'wx_caps', 'wx_make'} <= folded['polygons_get_indices']

cpp = (ROOT / 'openee64/api/media_load.cpp').read_text()
walls = (ROOT / 'dll/engine/walls.c').read_text()
display = (ROOT / 'openee64/api/engine_display.cpp').read_text()
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    (out / 'media.inc').write_text(cpp[cpp.index('extern "C" { typedef int'):])
    (out / 'buffers.inc').write_text(display[display.index('extern "C" int native_wall_buffers'):])
    (out / 'lod.inc').write_text(display[display.index('extern "C" uint32_t material_lod_first'):
                                         display.index('// over: EEGetDamageTagPoints')])
    constants = re.findall(r'^#define WS_(?:SKIRT|SKIRT_EDGE|UV_MARGIN) .*$', walls, re.M)
    policy = walls[walls.index('internal float ws_uv_in'):walls.index('// HALVES (the player')]
    prepare = walls.split('internal int ws_prepare_media(', 1)[1].split('\n}', 1)[0]
    fit = walls.split('internal int ws_fit_piece(', 1)[1].split('\n}', 1)[0]
    (out / 'policy.inc').write_text('\n'.join(constants) + '\n' + policy + '\nstatic int ws_prepare_media(' +
                                    prepare + '\n}\nstatic int ws_fit_piece(' + fit + '\n}\n')
    exe = out / 'media'
    subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ENGINE / 'include', '-I', out, Path(__file__).with_suffix('.cpp'),
                    '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('PASS native loader chain, private skirt publication, stock fallback, failed allocations, retry, fit leases')
