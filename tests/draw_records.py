"""After gen_openee64.py, run the production draw adapters and selected C callers offline."""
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
for name in ('ageofai.c', 'api/hooks_render.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown
helpers = {'native_clear_draw_bars', 'native_draw_bars', 'native_select_tree_record', 'native_select_unit_record',
           'native_shadow_key', 'native_tree_at', 'native_tree_delete', 'native_tree_list',
           'graphics_acquire', 'graphics_release'}
assert helpers <= calls.keys() and not helpers & external
assert not {'vector_push_small', 'graphics_anim_key', 'dmg_model_get_shadow_key'} & calls.keys()



def section(path, begin, end):
    code = (ROOT / path).read_text()
    start = code.index(begin)
    return code[start:code.index(end, start)]


adapter = (ROOT / 'openee64/api/hooks_render.cpp').read_text()
keys = ''.join(next(line for line in (ROOT / 'dll/game/api/api.c').read_text().splitlines(True)
                    if line.startswith('#define ' + name)) for name in ('draw_shadow_key', 'draw_anim_key'))
getters = ''.join(line for line in (ROOT / 'openee64/api/gen/hooks.cpp').read_text().splitlines(True)
                  if 'draw_small_record_get_' in line and line.startswith('extern "C"'))
trees = section('dll/engine/render_units.c', 'internal uint8_t *tl_record(', '#ifdef _WIN32   // the list')
fog = section('dll/engine/render_units.c', 'internal inline int tl_of(', 'internal int tc_draw(')
snapshot = section('dll/engine/render_tree_chunks.c', '// Cache only the fields', '#define TC_SIDE')
bars = section('dll/engine/collect.c', 'internal void uc_select_record(', 'internal int uc_in_bar_ids')
sort = section('dll/engine/render_units.c', 'internal void tl_after(ee_ro_units *ro, float *at, const void *rec) {',
               'internal int tl_pipe(')
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    # Mechanical retail control. The original key copied all bytes and then reset sway.
    control = out / 'retail.c'
    retail = (ROOT / 'dll/game/api/gen/hooks.c').read_text()
    offsets = set(re.findall(r'of_draw_small_record_sway = (0x[0-9a-fA-F]+);', retail))
    assert len(offsets) == 1
    setter = next(line for line in retail.splitlines() if line.startswith('internal inline void draw_small_record_set_sway('))
    stride = next(line for line in (ROOT / 'dll/game/api/hooks.c').read_text().splitlines()
                  if line.startswith('#define DRAW_SMALL_REC '))
    control.write_text("""
#include <stdint.h>
#include <string.h>
#include <assert.h>
#define internal static
""" + stride + '\n#define of_draw_small_record_sway ' + offsets.pop() + '\n' + setter + '\n' + snapshot + """
int main(void) {
    _Alignas(float) uint8_t record[DRAW_SMALL_REC], expected[DRAW_SMALL_REC];
    memset(record, 0xab, sizeof record);
    memcpy(expected, record, sizeof expected);
    draw_small_record_set_sway(expected, 0.0f);
    tc_key key;
    tc_snapshot(&key, record);
    assert(sizeof key == sizeof expected && !memcmp(key, expected, sizeof key));
    assert(record[of_draw_small_record_sway] == 0xab);
}
""")
    subprocess.run(['clang', '-std=c11', '-Wall', '-Werror', control, '-o', out / 'control'], check=True)
    subprocess.run([out / 'control'], check=True)
    (out / 'draw_adapter.inc').write_text(adapter[adapter.index('// Native draw records.'):])
    (out / 'draw_callers.inc').write_text(keys + """
#define EE_MOD_NATIVE
#define internal static
struct uc_copy { uint32_t *pool; };
struct uc_obj { int bars_friend; uint32_t n_inside, inside_at; float own_bar, power_bar; };
static float power;
static void draw_record_set_power_bar(uint8_t *, float v) { power = v; }
""" + bars + getters + snapshot + """
#define TL_GFX 256

using LONG = long;
struct ee_ro_units {};
static struct {
    uint8_t *rec;
    uintptr_t *key;
    uint32_t *order, n, cap;
    uint16_t *swq;
    const void *anchor[2];
    int ngfx, want[2];
    ee_dmg_model *gfx[TL_GFX];
    LONG drawn;
} g_tl;
""" + trees + fog + """
static int tc_draw(ee_ro_units *, float *, int) { return 0; }
static int ut_record(ee_ro_units *, float *, uint8_t *) { return 1; }
static void ro_units_draw_tree(ee_ro_units *, float *, uint8_t *) { assert(false); }
static void InterlockedExchangeAdd(LONG *p, LONG n) { *p += n; }
""" + sort)
    exe = out / 'draw_records'
    subprocess.run(['clang++', '-std=c++17', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/draw_records.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('draw records: pool growth, fields, bars, animation bounds, media lifetime, tree sort and cache passed')
