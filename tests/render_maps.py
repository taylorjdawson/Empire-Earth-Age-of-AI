"""After gen_openee64.py, run the production render maps and C collector offline."""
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
for name in ('ageofai.c', 'api/render_maps.cpp', 'api/engine_display.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown
helpers = {'native_insert_unit', 'native_insert_tree', 'native_render_map', 'native_render_size', 'native_render_matches'}
helpers.update('''native_copy_pose native_model_visible native_turret_count unit_graphics
                  unit_holds_food engine_display_ambient_sounds_at tree_has_ambient
                  opacity_consts_now opacity_view_inverse opacity_viewport player_stance_to ro_units_opacity
                  transform_apply transform_apply_vector transform_assign transform_identity transform_mul_export
                  transform_scale transform_set_position tree_shift unit_dead unit_moved unit_rotting viewport_far
                  viewport_near'''.split())
assert helpers <= calls.keys() and not helpers & external
assert not {'engine_display_sort_maps_at', 'sort_map_insert', 'sort_map_clear', 'sort_map_clear_trees'} & calls.keys()

with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    code = (ROOT / 'openee64/api/render_maps.cpp').read_text()
    (out / 'maps.inc').write_text(code[code.index('// The collector'):])
    exe = out / 'render_maps'
    subprocess.run(['clang++', '-std=c++20', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT, '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/render_maps.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('render maps: six lists, mirror, ordering, reuse, growth fallback, comparison and ABI passed')


def method(source, name):
    start = source.index(name)
    return source[start:source.index('\n}', start) + 2] + '\n'


matrix = (ENGINE / 'src/Low-Level Engine/Graphics Engine/GETransformation.cpp').read_text()
render = (ENGINE / 'src/Empire Earth/Graphics Thread/EERenderObject.cpp').read_text()
actions = (ENGINE / 'include/ee/EEUnitAction.h').read_text()
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    body = ''.join(method(matrix, name) for name in (
        'GETransformation::GETransformation()', 'GETransformation::GETransformation(const GETransformation&',
        'void GETransformation::Apply(const GETransformation&', 'void GETransformation::MakeIdentity(',
        'void GETransformation::Scale(', 'void GETransformation::SetScale('))
    (out / 'matrix.inc').write_text(body)
    constants = [line for line in render.splitlines() if line.startswith((
        'static const float kEERenderObject_F441350 ', 'static const float kEERenderObject_F44136C ',
        'EE_BASE_ONLY(static float kCloaked'))]
    commands = re.findall(r'\b(kAction(?:Dead|UnitRotting) = \d+),', actions)
    assert len(constants) == 5 and len(commands) == 2
    (out / 'opacity.inc').write_text('#define EE_BASE_ONLY(x) x\nenum { ' + ', '.join(commands) + ' };\n'
                                     + '\n'.join(constants) + '\n' + method(render, 'bool EERenderObject::GetUnitOpacity('))
    code = (ROOT / 'openee64/api/engine_display.cpp').read_text()
    start = code.index('static_assert(sizeof(GETransformation::mMatrix)')
    end = code.index('\n}', code.index('extern "C" int native_model_visible(', start))
    (out / 'math.inc').write_text(code[start:end + 2])
    physical = (ENGINE / 'src/Low-Level Engine/Graphics Engine/GEPhysicalModel.cpp').read_text()
    (out / 'physical.inc').write_text(method(physical, 'GEPhysicalModel::~GEPhysicalModel()')
                                      + method(physical, 'void GEPhysicalModel::GetViewSphere('))
    collect = (ROOT / 'dll/engine/collect.c').read_text()
    (out / 'view.inc').write_text(method(collect, 'internal int uc_view_cu('))
    exe = out / 'render_math'
    subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fno-access-control', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/render_math.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('render math: host matrices, stock opacity decision, visibility, clipping, borrowed models and event dispatch passed')
