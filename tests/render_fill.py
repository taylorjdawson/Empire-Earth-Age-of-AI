"""After gen_openee64.py, run the production record sizing and ghost placement offline."""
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
for name in ('ageofai.c', 'api/render_fill.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown

for name in ('patch_render_pools', 'patch_ghost_record', 'native_hover_record', 'native_bar_id', 'native_fighting',
             'native_gate_side', 'native_marker_place', 'game_free_camera_at', 'fill_consts_now', 'map_tile_lit',
             'ground_point', 'arc_cos', 'world_unit', 'group_contains', 'pick_list_entry', 'pick_entry_get_unit'):
    assert name in calls and name not in external, name
for name in ('patch_draw_list', 'patch_draw_small', 'ghost_records', 'ghost_record_size', 'ghost_record_tile',
             'draw_record_init', 'draw_record_destroy', 'ghost_record_push', 'engine_display_hover_name_at'):
    assert name not in calls, name

render = (ENGINE / 'src/Empire Earth/Graphics Thread/EERenderObject.cpp').read_text()
cpp = (ROOT / 'openee64/api/render_fill.cpp').read_text()
c = (ROOT / 'dll/engine/collect.c').read_text()
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    stock = render.split('void EERenderObject::FillGhostRecord(', 1)[1].split('\n}', 1)[0]
    (out / 'stock.inc').write_text('void EERenderObject::stock(' + stock + '\n}')
    body = cpp[cpp.index('// over: EERenderObject::PrepareRecordPools'):]
    (out / 'policies.inc').write_text('\n'.join(line for line in body.splitlines()
                                                if '__asm__' not in line and not line.startswith('#include')))
    (out / 'mode.inc').write_text(c[c.index('internal int uc_ghost_own('):].split('\n}', 1)[0] + '\n}')
    exe = out / 'render_fill'
    subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/render_fill.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('render fill: stock placement, host growth, mode guards, hover, selection, terrain and copied inputs passed')
