"""Check the generated diplomacy event chain and the real C install/open/fallback calls."""
from pathlib import Path
import json
import os
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ['OPENEE64'])
api = root / 'openee64/api'
ui = (api / 'ui.cpp').read_text()
screen = (root / 'dll/screens/diplomacy.c').read_text(encoding='latin1')
generated = api / 'gen'
assert 'patch_diplomacy_button(' not in (generated / 'left_out.cpp').read_text()
assert 'eeuiemg_display_diplomacy_execute(' not in (generated / 'missing.h').read_text()
label = re.search(r'#define AGE_NEXT_diplomacy_button "([^"]+)\$next"', (generated / 'next.h').read_text())[1]
marks = json.loads((engine / 'build/xbuild/macos-arm64/game/overridable.json').read_text())
mark, = [m for m in marks if m['name'] == label]
assert mark['kind'] == 'presentation' and mark['signature'] == 'i64 (ptr, ptr, ptr)'
assert mark['unit'].endswith('/EEUIEMainGameEvents.cpp')
assert 'patch_diplomacy_button\tEEUIEMGDisplayDiplomacy::ProcessEvent\t' in (
    root / 'scripts/build/openee64/marks.tsv').read_text()
start = ui.index('extern "C" { typedef uint32_t (*diplomacy_hook)')
bridge = ui[start:ui.index('// EEAMouseClick::Execute and EEEffectManager', start)]
# Use the real cache check. Substitute a factory for the subsequent UI allocations,
# including a failure after the form is stored and before its final index is set.
cache = screen[screen.index('internal int ds_make(void) {'):screen.index('    ee_ui_form *f = ui_form_new(')]
install = screen[screen.index('internal int ds_open(void) {'):screen.index('// the edit box\'s text typed')]
with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    source = tmp / 'button.cpp'
    source.write_text(r"""
#include <cassert>
#include <climits>
#include <cstdio>
#include "api/layer.h"
#include "ee/EEModOverride.h"
#define internal static
#define EE_MOD_NATIVE
#define __thiscall
struct UIForm {} form;
struct UIEntity {} outer, inner;
struct UIEvent { virtual long ProcessEvent(UIForm*, UIEntity*) = 0; };
struct EEUIEMGDisplayDiplomacy : UIEvent { long ProcessEvent(UIForm*, UIEntity*) override; } button;
""" + bridge + r"""
static int originalCalls, placed, shown, made;
static bool active, fail, nested;
static long stock(EEUIEMGDisplayDiplomacy* e, UIForm* f, UIEntity* arg) {
    assert(e == &button && f == &form && arg == (nested ? &inner : &outer));
    ++originalCalls;
    return LONG_MIN + 7;
}
extern "C" {
long (*sNext_diplomacy_button)(EEUIEMGDisplayDiplomacy*, UIForm*, UIEntity*) = stock;
}
struct { bool diplomacy_screen; } g_set;
struct { ee_ui_form* form; int index, refreshed, opened; } g_ds;
static FILE* g_log;
static void log_locked(const char*) { assert(fail); }
static bool local_player() { return active; }
static void ds_place() { assert(g_ds.index); ++placed; }
static void ui_form_show(ee_ui_form* f) { assert(f == g_ds.form); ++shown; }
static void ds_mid_layout(int n) { assert(n == 1 && placed == shown); }
static void ds_amt_hide() { assert(shown > 0); }
""" + cache + r"""
    ++made;
    g_ds.form = layer::as<ee_ui_form*>(&form);
    if (fail) {
        nested = true;
        assert(button.ProcessEvent(&form, &inner) == LONG_MIN + 7);
        nested = false;
        return 0;
    }
    g_ds.index = 1;
    return 1;
}
""" + install + r"""
int main() {
    UIEvent* event = &button;
    auto fallback = [&] { assert(event->ProcessEvent(&form, &outer) == LONG_MIN + 7); };
    fallback();
    diplomacy_screen_install();
    fallback();
    g_set.diplomacy_screen = true;
    fallback();
    assert(originalCalls == 3 && !made && !shown);
    active = fail = true;
    fallback();
    fallback();
    assert(originalCalls == 6 && made == 1 && !shown);
    g_ds = {};
    fail = false;
    for (int i = 0; i < 2; ++i) assert(event->ProcessEvent(&form, &outer) == 0);
    assert(made == 2 && shown == 2 && g_ds.opened == 2 && originalCalls == 6);
    g_set.diplomacy_screen = false;
    fallback();
    assert(shown == 2 && originalCalls == 7 && !sDiplomacyCall);
}
""")
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'openee64', '-I', engine / 'include', source, '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('PASS marked diplomacy button, native installer, nested stock fallback, failure and form reuse')
