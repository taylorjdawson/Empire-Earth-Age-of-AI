"""After native generation, exercise diplomacy's real C callback and C++ edit adapter offline."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
ui = (root / 'openee64/api/ui.cpp').read_text()
screen = (root / 'dll/screens/diplomacy.c').read_text(encoding='latin1')
api = (root / 'dll/game/api/api.c').read_text(encoding='latin1')


def extract(text, start, end='\n}'):
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)] + '\n'


with tempfile.TemporaryDirectory() as folder:
    source = Path(folder) / 'keyboard.cpp'
    source.write_text(r"""
#include <cassert>
#include <climits>
#include "api/layer.h"
#define EE_MOD_NATIVE
#define internal static
struct GERectangle {
    GERectangle(float l, float t, float r, float b) { assert(l == 1 && t == 2 && r == 3 && b == 4); }
};
struct UIForm {} form;
struct GEFont {} font;
GEFont* gU531930;
static bool enter;
static int polls, updates, sends, accepts, freed;
struct UIControl {
    virtual ~UIControl() { ++freed; }
    static bool EnterKeyPressed() { ++polls; return enter; }
    virtual long UpdateKeyboard() = 0;
};
struct UIEditBox : UIControl {
    UIEditBox(unsigned long id, GEFont* f, unsigned long chars, bool numbers, const GERectangle&,
              UIForm* owner, unsigned long index, unsigned long border, bool multi, bool password) {
        assert(id == index + 100 && f == &font && owner == &form && border == 2);
        assert(chars == (index == 5 ? 99 : index + 1) && !numbers && !multi && !password);
    }
    long UpdateKeyboard() override {
        ++updates;
        assert(polls == updates);
        enter = false;
        return LONG_MAX;
    }
};
struct {
    ee_ui_control* input;
    int enter_was;
    struct { ee_ui_control* box[2]; bool open; } amt;
} g_ds;
static void ds_send() { assert(!enter); ++sends; }
static void ds_amt_ok() { assert(!enter); ++accepts; g_ds.amt.open = false; }
extern "C"
""" + extract(api, 'ee_ui_control *native_diplomacy_edit(', ';')
        + extract(ui, 'static GERectangle controlRectangle(')
        + ui[ui.index('namespace {\nusing DiplomacyKeyboard'):ui.index('static UIEditBox* editBox(')]
        + extract(screen, 'internal long ds_edit_submit(') + r"""
int main() {
    int index = 5;
    auto make = [&](unsigned long n) {
        const float rect[] = {4,1,3,2};
        return native_diplomacy_edit(index+100, n, rect, layer::as<ee_ui_form*>(&form), &index, ds_edit_submit);
    };
    assert(!make(99) && index == 5);
    gU531930 = &font;
    g_ds.input = make(99);
    g_ds.amt.box[0] = make(7);
    g_ds.amt.box[1] = make(8);
    assert(index == 8);
    auto poll = [](ee_ui_control* c, bool pressed) {
        enter = pressed;
        assert(layer::obj<UIControl>(c)->UpdateKeyboard() == LONG_MAX);
    };
    poll(g_ds.input, true);
    poll(g_ds.input, true);
    poll(g_ds.input, false);
    assert(sends == 1 && !accepts);
    g_ds.amt.open = true;
    poll(g_ds.input, true);
    poll(g_ds.input, false);
    for (auto box : g_ds.amt.box) {
        g_ds.amt.open = true;
        poll(box, true);
        assert(!g_ds.amt.open);
        delete layer::obj<UIControl>(box);
    }
    delete layer::obj<UIControl>(g_ds.input);
    assert(updates == 7 && sends == 1 && accepts == 2 && freed == 3);
}
""")
    exe = source.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', root / 'openee64', source, '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('PASS diplomacy edit construction, stock keyboard ordering, chat and amount callbacks')
