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
             'float ui_label_measure', 'void edit_box_center_text',
             'void ui_control_set_rectangle', 'void ui_control_change_font',
             'ee_font *ui_font_numbers', 'ee_font *ui_font_title',
             'void edit_box_set_rectangle', 'void edit_box_set_text', 'const char *edit_text',
             'void edit_box_set_caret', 'void edit_box_tabbed_to', 'void edit_box_select_text']
# Use the declarations seen by the real C callers and reject a generated fallback.
declarations = []
bodies = [extract(ui, 'static GERectangle controlRectangle('), extract(ui, 'static UIEditBox* editBox(')]
missing = (api / 'gen/missing.h').read_text()
for fn in functions:
    name = fn.split()[-1].lstrip('*')
    assert f'openee64_missing("{name}"' not in missing
    declarations.append(extract(api / 'gen/game_api.h', fn + '(', ';'))
    bodies.append(extract(ui, 'extern "C" ' + fn + '('))
# Drive the real native message submission into a recording queue.
switch = extract(ENGINE / 'src/Empire Earth/User Interface Thread/EEUserInterface.cpp',
                 'long EEUserInterface::SwitchToForm(')
set_text = extract(ENGINE / 'include/lle/GEText.h', 'void SetText(const UWideString&', '\n    }')
diplomacy = ROOT / 'dll/screens/diplomacy.c'
width = extract(diplomacy, 'internal float ds_width(')
place = extract(diplomacy, 'internal float ds_whole(', '\n') + extract(diplomacy, 'internal void ds_rect(', '\n')
place += extract(diplomacy, 'internal void ds_put_edit(')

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
    GERectangle() = default;
    GERectangle(float l, float t, float r, float b) : left(l), right(r), top(t), bottom(b) {}
    float GetWidth() const { return right - left; }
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
    void ComputeTextExtent() { extent = {3, 0, 3 + 5.5f * mText.size(), 10}; }
    const GERectangle& GetTextExtent() { return extent; }
""" + set_text + r"""
};
using ee_font = GEFont;
struct UIFontTable {
    static GEFont* CreateClosestFont(unsigned long id, unsigned long height) {
        static GEFont sizes[32];
        sizes[id].height = height;
        return &sizes[id];
    }
};
struct UIControl {
    GERectangle rect;
    virtual void SetRectangle(const GERectangle& r) { rect = r; }
    virtual void ChangeFont(GEFont*) { assert(false); }
    GEText* text = nullptr;
    GEText* GetGEText() { return text; }
};
struct UITextLabel : UIControl {};
struct UIEditBox : UIControl {
    GERectangle mTextRectangle;
    std::string line;
    bool selected = false, focused = false;
    unsigned long caret = 0, width = 0;
    void ChangeWidth(unsigned long w) {
        assert(rect.GetWidth() + 1 == w);
        width = w;
    }
    void ChangeFont(GEFont* f) override {
        assert(width && f);
        text->font = f;
    }
    void SetText(const UWideString& value) { line = value; }
    const char* GetText(unsigned long n) { assert(n == 0); return line.c_str(); }
    void SetCaretLocation(unsigned long col, unsigned long n) { assert(n == 0); caret = col; }
    void TabbedTo() { focused = true; }
    void SelectText() { selected = true; }
    float border;
    const GERectangle& GetRectangle() { return rect; }
    float GetLayoutBorder() { return border; }
};
using ee_ui_form = UIForm;
using ee_ui_control = UIControl;
namespace layer {
template<class T> T* obj(void* p) { return static_cast<T*>(p); }
template<class T> T as(GEFont* f) { return f; }
}
extern "C" {
""" + '\n'.join(declarations) + '\n}\n' + '\n'.join(bodies) + r"""
struct { UIControl* measure; } g_ds;
float ds_px(int n) { return n; }
ee_font* ds_body_font() { return ui_font_numbers(12); }
""" + width + '\n' + place + r"""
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
    box.rect = {20, 30, 200, 57};
    box.mTextRectangle = {0, 0, 195, 52};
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

    float rc[4] = {73, 4, 172, 9};
    ui_control_set_rectangle(&label, rc);
    assert(label.rect.left == 4 && label.rect.right == 172 && label.rect.top == 9 && label.rect.bottom == 73);
    const float collapsed[4] = {12, 10, 9, 3};
    edit_box_set_rectangle(&box, collapsed);
    assert(box.width == 0 && box.rect.left == 10 && box.rect.right == 9);
    ds_put_edit(&box, 6.4f, 3.2f, 85.7f, 29.1f);
    assert(box.rect.left == 6 && box.rect.right == 86 && box.rect.top == 3 && box.rect.bottom == 29);
    assert(box.width == 81 && box.mTextRectangle.left == 13 && box.mTextRectangle.top == 10);
    assert(box.text->font == UIFontTable::CreateClosestFont(28, 12));
    GEFont* title = ui_font_title(34);
    assert(title->height == 34 && title == UIFontTable::CreateClosestFont(18, 34));
    ui_control_change_font(&box, nullptr);
    assert(box.text->font == ds_body_font());

    UWideString amount = "12345";
    edit_box_set_text(&box, &amount);
    amount.clear();
    assert(strcmp(edit_text(&box), "12345") == 0);
    edit_box_tabbed_to(&box);
    edit_box_set_caret(&box, 5);
    assert(box.focused && box.caret == 5);
    edit_box_select_text(&box);
    assert(box.selected);
    edit_box_set_text(&box, &amount);
    assert(!*edit_text(&box));
}
""")
    binary = source.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ENGINE / 'include', source, '-o', binary], check=True)
    subprocess.run([binary], check=True)
    print('PASS diplomacy layout, resize, push message, timeline measurement, fonts and edit controls')
