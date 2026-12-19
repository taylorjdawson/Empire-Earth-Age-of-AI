"""After gen_openee64.py, run the production draw adapters and selected C callers offline."""
import os
from pathlib import Path
import subprocess
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'

# Check the whole production unit against actual engine headers before isolating it.
sys.path.insert(0, str(ENGINE / 'tools'))
import ee
import xbuild
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
includes = [xbuild.COMPAT, ENGINE / 'include',
            *[ENGINE / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
            *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
platform = xbuild.posix_module(target, target.out / 'game', ROOT / 'openee64', includes, ['-O1'])
source = ROOT / 'openee64/api/hooks_render.cpp'
subprocess.run([*platform.head(source, 'exe', ()), '-fsyntax-only', source], cwd=ENGINE, check=True)


def section(path, begin, end):
    code = (ROOT / path).read_text()
    start = code.index(begin)
    return code[start:code.index(end, start)]


adapter = (ROOT / 'openee64/api/hooks_render.cpp').read_text()
keys = ''.join(next(line for line in (ROOT / 'dll/game/api/api.c').read_text().splitlines(True)
                    if line.startswith('#define ' + name)) for name in ('draw_shadow_key', 'draw_anim_key'))
bars = section('dll/engine/collect.c', 'internal void uc_bars(', 'internal int uc_in_bar_ids')
sort = section('dll/engine/render_units.c', 'internal void tl_after(ee_ro_units *ro, float *at, const void *rec) {',
               'internal int tl_pipe(')
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    (out / 'draw_adapter.inc').write_text(adapter[adapter.index('// Native draw records.'):])
    (out / 'draw_callers.inc').write_text(keys + """
#define EE_MOD_NATIVE
#define internal static
struct uc_copy { uint32_t *pool; };
struct uc_obj { int bars_friend; uint32_t n_inside, inside_at; float own_bar, power_bar; };
static float power;
static void draw_record_set_power_bar(uint8_t *, float v) { power = v; }
""" + bars + """
#define TL_GFX 256
#define DRAW_SMALL_REC 1
using LONG = long;
struct ee_ro_units {};
static struct {
    uint8_t rec[4];
    uintptr_t key[4];
    uint32_t order[4], n;
    const void *anchor[2];
    LONG drawn;
} g_tl;
static int tl_of(uint32_t i, int fog) { return g_tl.rec[i] == fog; }
static int tc_draw(ee_ro_units *, float *, int) { return 0; }
static int ut_record(ee_ro_units *, float *, uint8_t *) { return 1; }
static void ro_units_draw_tree(ee_ro_units *, float *, uint8_t *) { assert(false); }
static void InterlockedExchangeAdd(LONG *p, LONG n) { *p += n; }
""" + sort + """
static void test_order() {
    g_tl.n = 4;
    g_tl.anchor[0] = &g_tl;
    g_tl.rec[2] = 1;
    g_tl.key[0] = g_tl.key[3] = 0x200000001ULL;
    g_tl.key[1] = 0x100000001ULL;
    tl_after(nullptr, nullptr, &g_tl);
    assert(g_tl.drawn == 3 && g_tl.order[0] == 1 && g_tl.order[1] == 0 && g_tl.order[2] == 3);
}
""")
    exe = out / 'draw_records'
    subprocess.run(['clang++', '-std=c++17', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/draw_records.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('draw records: pool growth, fields, health bars, animation bounds and full-width tree sort passed')
