"""Run after gen_openee64.py. Exercise the diplomacy adapters offline under ASan and UBSan."""
import os
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()


def extract(path, start, end='\n}'):
    source = path.read_text(encoding='latin-1')
    first = source.index(start)
    return source[first:source.index(end, first) + len(end)]


api = ROOT / 'openee64/api'
ui = api / 'ui.cpp'
functions = ['void ui_form_place', 'void ui_form_set_design_size', 'void ui_form_show',
             'float ui_label_measure', 'void edit_box_center_text']
# Use the declarations seen by the real C callers and reject a generated fallback.
declarations = []
bodies = []
missing = (api / 'gen/missing.h').read_text()
for fn in functions:
    assert f'openee64_missing("{fn.split()[1]}"' not in missing
    declarations.append(extract(api / 'gen/game_api.h', fn + '(', ';'))
    bodies.append(extract(ui, 'extern "C" ' + fn + '('))
# Drive the real native message submission into a recording queue.
switch = extract(ENGINE / 'src/Empire Earth/User Interface Thread/EEUserInterface.cpp',
                 'long EEUserInterface::SwitchToForm(')
set_text = extract(ENGINE / 'include/lle/GEText.h', 'void SetText(const UWideString&', '\n    }')
width = extract(ROOT / 'dll/screens/diplomacy.c', 'internal float ds_width(')

with tempfile.TemporaryDirectory() as folder:
    source = Path(folder) / 'ui.cpp'
    source.write_text(r"""
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#define internal static
#define LLE_API
struct GERectangle {
    float left, right, top, bottom;
    float GetLeft() const { return left; }
    float GetRight() const { return right; }
    float GetTop() const { return top; }
    float GetHeight() const { return bottom - top; }
    void SetTop(float v) { top = v; }
    void SetLeft(float v) { left = v; }
};
#include "lle/UILayoutUtility.h"
UILayoutUtility::UILayoutUtility() = default;
struct UIForm {
    UILayoutUtility layout;
    unsigned long w, h;
    void SetLayout(UILayoutUtility& l) { layout = l; }
    void SetDesignedSize(unsigned long width, unsigned long height) { w = width; h = height; }
};
struct Queue {
    UIForm* pushed = nullptr;
    long Post(int id, void* form, void* data, bool wait) {
        assert(id == 0x414 && !data && wait);
        pushed = static_cast<UIForm*>(form);
        return 0;
    }
};
struct EEUserInterface {
    Queue* mThread;
    long SwitchToForm(UIForm*);
};
EEUserInterface* gUserInterface;
""" + switch + r"""
using UWideString = std::string;
struct GEFont {
    long height;
    long GetHeight() const { return height; }
};
struct GEText {
    GEFont* font;
    UWideString mText;
    GERectangle extent;
    GEFont* GetFont() { return font; }
    void ComputeTextExtent() { extent = {3, 3 + 5.5f * mText.size(), 0, 10}; }
    const GERectangle& GetTextExtent() { return extent; }
""" + set_text + r"""
};
struct UIControl {
    GEText* text = nullptr;
    GEText* GetGEText() { return text; }
};
struct UITextLabel : UIControl {};
struct UIEditBox : UIControl {
    GERectangle rect, mTextRectangle;
    float border;
    const GERectangle& GetRectangle() { return rect; }
    float GetLayoutBorder() { return border; }
};
using ee_ui_form = UIForm;
using ee_ui_control = UIControl;
namespace layer { template<class T> T* obj(void* p) { return static_cast<T*>(p); } }
extern "C" {
""" + '\n'.join(declarations) + '\n}\n' + '\n'.join(bodies) + r"""
struct { UIControl* measure; } g_ds;
float ds_px(int n) { return n; }
""" + width + r"""
int main() {
    UIForm f{};
    ui_form_place(&f, .125f, .75f, .25f, .875f);
    ui_form_set_design_size(&f, 1024, 768);
    assert(f.w == 1024 && f.h == 768);
    ui_form_set_design_size(&f, 1365, 768);
    assert(f.w == 1365 && f.h == 768);
    assert(f.layout.GetLeftOffsetType() == kLayoutProportional && f.layout.GetLeftOffset() == .125f);
    assert(f.layout.GetRightOffsetType() == kLayoutProportional && f.layout.GetRightOffset() == .75f);
    assert(f.layout.GetTopOffsetType() == kLayoutProportional && f.layout.GetTopOffset() == .25f);
    assert(f.layout.GetBottomOffsetType() == kLayoutProportional && f.layout.GetBottomOffset() == .875f);
    Queue queue;
    EEUserInterface ui{&queue};
    gUserInterface = &ui;
    ui_form_show(&f);
    assert(queue.pushed == &f);

    UITextLabel label;
    assert(ds_width("abc") == 27);
    g_ds.measure = &label;
    assert(ds_width("abc") == 27);
    GEFont font{12};
    GEText text{&font};
    label.text = &text;
    assert(ds_width("abc") == 16.5f && text.mText == "abc");
    assert(ds_width("") == 0 && text.mText.empty());

    UIEditBox box;
    box.rect = {20, 200, 30, 57};
    box.mTextRectangle = {0, 195, 0, 52};
    box.border = 2;
    edit_box_center_text(&box);
    assert(box.mTextRectangle.top == 0);
    box.text = &text;
    edit_box_center_text(&box);
    assert(box.mTextRectangle.top == 37 && box.mTextRectangle.left == 27);
    font.height = 22;
    box.border = 2.25f;
    edit_box_center_text(&box);
    assert(box.mTextRectangle.top == 32.25f && box.mTextRectangle.left == 22.25f);
    font.height = 0;
    box.border = 4;
    edit_box_center_text(&box);
    assert(box.mTextRectangle.top == 32.25f && box.mTextRectangle.left == 22.25f);
    assert(box.mTextRectangle.bottom == 52 && box.mTextRectangle.right == 195);
}
""")
    binary = source.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ENGINE / 'include', source, '-o', binary], check=True)
    subprocess.run([binary], check=True)
    print('PASS diplomacy layout, resize, push message, timeline measurement and edit inset')
