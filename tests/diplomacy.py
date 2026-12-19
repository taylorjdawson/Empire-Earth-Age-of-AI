"""After gen_openee64.py, drive the diplomacy open hook against a synthetic form."""
import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
API = ROOT / 'openee64/api'


def extract(path, start, end='\n}'):
    source = path.read_text(encoding='latin-1')
    first = source.index(start)
    return source[first:source.index(end, first) + len(end)] + '\n'


manager = ENGINE / 'include/ee/EEUIManager.h'
enums = extract(manager, 'enum EEDiplomacyControl {', '\n};') + extract(manager, 'enum EEFormID {', '\n};')
header = API / 'gen/game_api.h'
decl = extract(header, 'unsigned diplomacy_rows(', ';') + extract(header, 'void *diplomacy_row_civ(', ';')
missing = (API / 'gen/missing.h').read_text()
for name in ('diplomacy_rows', 'diplomacy_row_civ'):
    assert f'openee64_missing("{name}"' not in missing
ui = API / 'ui.cpp'
adapters = extract(ui, 'static constexpr unsigned kOpponentStart', '\n}\n')
adapters += extract(ui, 'extern "C" void *diplomacy_row_civ(')
adapters += extract(ui, 'extern "C" void label_set_text(')
diplo = ROOT / 'dll/ai/diplo.c'
caller = extract(diplo, 'internal int is_vassal(')
caller += extract(diplo, 'internal char g_ds_said[')
caller += extract(diplo, 'internal uint32_t __thiscall hook_diplomacy_open(')

with tempfile.TemporaryDirectory() as folder:
    source = Path(folder) / 'diplomacy.cpp'
    source.write_text(r"""
#include <cassert>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <new>
#include <string>
#define internal static
#define __thiscall
using UWideString = std::string;
struct UIControl { virtual ~UIControl() = default; };
struct UITextLabel : UIControl {
    std::string text;
    void SetText(const UWideString& s, bool replace) { assert(replace); text = s; }
};
struct UIForm {
    unsigned long id, count;
    UIControl** mControls;
    unsigned long GetFormID() const { return id; }
    unsigned long GetControlCount() const { return count; }
    UIControl* GetControl(unsigned long i) const { assert(i < count); return mControls[i]; }
};
using ee_ui_form = UIForm;
namespace layer { template<class T> T* obj(void* p) { return static_cast<T*>(p); } }
extern "C" {
""" + decl + '}\n' + enums + adapters + r"""
#define GAME_STRING_ROOM sizeof(UWideString)
struct ee_player { const char* civ = ""; bool out = false, hostile = false; };
static ee_player players[16];
static int own, count, g_lord[16], g_texts_missing;
unsigned local_player_index() { return own; }
unsigned game_player_count() { return count; }
ee_player* player_at(int i) { assert(i > 0 && i < count); return &players[i]; }
bool is_out(ee_player* p) { return p->out; }
bool stance_of(ee_player* p, int) { return p->hostile; }
const char* player_civ_name_at(ee_player* p) { return p->civ; }
const char* sysf(const char*, ee_player*, void*, void*, void*) { return "vassal"; }
const char* wstring_text(const char* s) { return s; }
void wstring_init(void* p) { new (p) UWideString(); }
void wstring_set(void* p, const char* s) { *static_cast<UWideString*>(p) = s; }
void wstring_free(void* p) { static_cast<UWideString*>(p)->~UWideString(); }
struct eeuieds_open {};
UITextLabel labels[15];
uint32_t eeuieds_open_execute(eeuieds_open*, UIForm*, uint32_t arg) {
    for (auto& label : labels) label.text = "stock";
    return arg;
}
""" + caller + r"""
int main() {
    UIControl other;
    UIControl* controls[188]{};
    UIForm form{27, 188, controls};
    assert(diplomacy_rows() == 15);
    for (unsigned r = 0; r < 15; ++r) {
        controls[22 + 11*r] = &labels[r];
        assert(diplomacy_row_civ(&form, r) == &labels[r]);
    }
    assert(!diplomacy_row_civ(nullptr, 0));
    assert(!diplomacy_row_civ(&form, 15) && !diplomacy_row_civ(&form, UINT_MAX));
    form.count = 176;
    assert(!diplomacy_row_civ(&form, 14));
    form.count = 188;
    form.id = 28;
    assert(!diplomacy_row_civ(&form, 0));
    form.id = 27;
    form.mControls = nullptr;
    assert(!diplomacy_row_civ(&form, 0));
    form.mControls = controls;
    controls[22] = &other;
    assert(!diplomacy_row_civ(&form, 0));
    controls[22] = nullptr;
    assert(!diplomacy_row_civ(&form, 0));
    controls[22] = &labels[0];

    // Opponents stay in player order, skipping the local slot wherever it falls.
    count = 16;
    for (own = 1; own < count; ++own) {
        for (int p = 1; p < count; ++p) {
            if (p == own) continue;
            g_lord[p] = own;
            assert(hook_diplomacy_open(nullptr, &form, 17) == 17);
            int row = p > own ? p - 2 : p - 1;
            for (int r = 0; r < 15; ++r)
                assert(labels[r].text == (r == row ? "vassal" : "stock"));
            g_lord[p] = 0;
        }
    }
    players[1].civ = "Example";
    own = 2;
    count = 5;
    g_lord[1] = g_lord[3] = g_lord[4] = 2;
    players[3].hostile = true;
    assert(diplo_screen_vassals(&form) == 2);
    assert(std::string(g_ds_said) == "P1: Example, vassal\nP4: vassal\n");
    players[2].out = true;
    assert(diplo_screen_vassals(&form) == 0);
    players[2].out = false;
    g_texts_missing = 1;
    hook_diplomacy_open(nullptr, &form, 0);
    for (auto& label : labels) assert(label.text == "stock");
}
""")
    binary = source.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', source, '-o', binary], check=True)
    subprocess.run([binary], check=True)
    print('PASS diplomacy row bounds, label type, local slots, vassals and stock text')
