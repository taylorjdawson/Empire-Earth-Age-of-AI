// Synthetic resources and queues for the native adapters. No window or game.
#include <cassert>
#include <cstdio>
#include <vector>
#define LLE_API
#define internal static
#include "api/layer.h"
#include "lle/GEColor.h"
#include "lle/ISKeyCode.h"
#include "lle/NEMessageID.h"

struct GEBitmap {
    float x = 1, y = 1;
    float GetXScale() const { return x; }
    void SetXYScale(float a, float b) { x = a; y = b; }
};
struct GERectangle {
    float l, t, r, b;
    GERectangle(float l, float t, float r, float b) : l(l), t(t), r(r), b(b) {}
};
struct UIManager {
    GEBitmap base[5];
    GEBitmap* GetSBBitmapUpNormal() { return base; }
    GEBitmap* GetSBBitmapUpPressed() { return base + 1; }
    GEBitmap* GetSBBitmapDownNormal() { return base + 2; }
    GEBitmap* GetSBBitmapDownPressed() { return base + 3; }
    GEBitmap* GetDragBarBitmap() { return base + 4; }
    GEBitmap* CreateBitmapForScaledControl(GEBitmap* src, const GERectangle& rc) {
        assert(rc.l == 1 && rc.t == 2 && rc.r == 3 && rc.b == 4);
        return new GEBitmap(*src);
    }
} manager, *gUIManager;
static bool gISKeyboard;
struct UIEvent {
    int refs = 1;
    bool active = false;
    void Reference() { ++refs; }
    void Dereference() { assert(refs > 0); --refs; }
    void Initialize() { active = true; }
    void Uninitialize() { active = false; }
};
struct Group { bool enabled = false; void Enable() { enabled = true; } };
struct UIForm {
    std::vector<Group> groups;
    unsigned long count;
    UIManager* manager;
    UIEvent *mFormUpdateEvent = nullptr, *escape = nullptr;
    UIForm(unsigned long n, unsigned long g, UIManager* m, unsigned long id, bool gdi)
        : groups(g), count(n), manager(m) { assert(id == ~0UL && gdi); }
    unsigned long GetControlCount() { return count; }
    Group* GetEntityGroup(int i) { return &groups.at(i); }
    UIManager* GetManager() { return manager; }
    void AddHotKey(unsigned long k, unsigned long a, unsigned long b, unsigned long c, UIEvent* press,
                   UIEvent* repeat, UIEvent* release, UIEvent* twice, unsigned long group, bool always) {
        assert(k == 1 && a == kKeyNone && b == kKeyNone && c == kKeyNone);
        assert(press && !repeat && !release && !twice && group == 0 && !always);
        escape = press;
    }
    void SetFormUpdateEvent(UIEvent*);
};
struct GEText {
    GEColor color;
    bool transparent = false;
    void SetFgColor(const GEColor& c) { color = c; }
    void SetIsTransparent(bool v) { transparent = v; }
};
struct UIControl {};
struct GEFont {} font;
struct UWideString {} text;
struct UITextLabel : UIControl {
    GEText label;
    unsigned long align = 0;
    UITextLabel(const UWideString& s, GEFont* f, unsigned long id, const GERectangle& rc,
                UIForm* form, unsigned long kind, unsigned long index, unsigned long border) {
        assert(&s == &text && f == &font && id == 103 && index == 3 && form && !kind && !border);
        assert(rc.l == 1 && rc.t == 2 && rc.r == 3 && rc.b == 4);
    }
    GEText* GetGEText() { return &label; }
    void SetAlignment(unsigned long v) { align = v; }
};
struct UIButton { GEColor focus; void SetFocusedTextColor(const GEColor& c) { focus = c; } };

struct EEMSelectPlayerChatType { long type; explicit EEMSelectPlayerChatType(long t) : type(t) {} };
struct EEMSelectCustomPlayerForChat {
    long id; bool on;
    EEMSelectCustomPlayerForChat(long id, bool on) : id(id), on(on) {}
};
static std::vector<long> queued;
struct Queue {
    void ProcessLocalUserInput(EEMSelectPlayerChatType* m, int slot) {
        assert(slot == kSlotNone); queued.push_back(100 + m->type); delete m;
    }
    void ProcessLocalUserInput(EEMSelectCustomPlayerForChat* m, int slot) {
        assert(slot == kSlotNone); queued.push_back((m->id + 1) * (m->on ? 1 : -1)); delete m;
    }
} queue, *gCommunications;
enum { TALK_LEN = 128, DS_BAR_W = 20, DS_PICS = 5 };
struct { int sel = 2; ee_bitmap* pic[5]; float pic_base[5]; } g_ds;
float ds_px(float n) { return 1.5f * n; }
struct ee_player { int type = 1, picked = 1; } players[3];
int own_player() { return 1; }
int nplayers() { return 3; }
ee_player* local_player() { return players + 1; }
ee_player* player_at(int i) { return players + i; }
int player_get_chat_to(ee_player* p) { return p->type; }
int player_get_chat_to_player(ee_player* p, int i) { return i == p->picked; }
bool is_out(ee_player*) { return false; }
void os_strcpyn(char* dst, const char* src, size_t n) { snprintf(dst, n, "%s", src); }
void chat_send(const char* line) { assert(!strcmp(line, "test")); queued.push_back(0); }
constexpr bool g_log = false;
void log_locked(const char*, ...) {}
#include "adapters.inc"

int main() {
    assert(!ui_form_new(0, 340, 7));
    gUIManager = &manager;
    assert(!ui_form_new(0, 340, 7));
    gISKeyboard = true;
    assert(!ui_form_new(1, 340, 7));
    auto single = layer::obj<UIForm>(ui_form_new(0, 1, 0));
    assert(single->groups.size() == 1 && single->groups[0].enabled);
    delete single;
    auto f = ui_form_new(0, 340, 7);
    auto form = layer::obj<UIForm>(f);
    assert(form->count == 340 && form->groups.size() == 7);
    for (int i = 0; i < 7; ++i) assert(form->groups[i].enabled == (i == 0));
    UIEvent escape, update;
    ui_form_add_press_hotkey(f, 1, &escape);
    assert(form->escape == &escape && escape.refs == 1);
    ui_form_set_form_update_event(f, layer::as<ee_ui_event*>(&update));
    update.Dereference();
    assert(update.refs == 1 && update.active);
    ui_form_set_form_update_event(f, nullptr);
    assert(!update.refs && !update.active);

    int index = 340;
    float rc[] = {4,1,3,2};
    assert(!text_label_new(103, &text, &font, rc, f, &index) && index == 340);
    index = 3;
    assert(!text_label_new(103, &text, nullptr, rc, f, &index) && index == 3);
    auto c = text_label_new(103, &text, &font, rc, f, &index);
    auto label = layer::obj<UITextLabel>(c);
    assert(index == 4 && label->label.transparent);
    assert(label->label.color == GEColor(0.99607843f, 0.96862745f, 0.1254902f));
    ui_label_text_set_transparent(layer::as<ee_ui_label_text*>(&label->label), 0);
    ui_text_label_set_alignment(layer::as<ui_text_label*>(label), 2);
    assert(!label->label.transparent && label->align == 2);
    UIButton button;
    float rgb[] = {1, .85f, .45f};
    ui_button_set_focused_text_color(layer::as<ee_ui_button*>(&button), rgb);
    assert(button.focus == GEColor(1, .85f, .45f));
    delete label;

    auto m = ui_form_get_manager(f);
    ee_bitmap* src[] = {uim_get_sb_up_normal(m), uim_get_sb_up_pressed(m), uim_get_sb_down_normal(m),
                        uim_get_sb_down_pressed(m), uim_get_drag_bar(m)};
    for (int i = 0; i < 5; ++i) {
        manager.base[i].x = i + 1;
        g_ds.pic_base[i] = bitmap_get_x_scale(src[i]);
        g_ds.pic[i] = uim_create_bitmap_for_scaled_control(m, src[i], rc);
    }
    ds_pics_scale();
    for (int i = 0; i < 5; ++i) {
        auto copy = layer::obj<GEBitmap>(g_ds.pic[i]);
        assert(copy->x == 1.5f * (i + 1) && copy->y == copy->x && manager.base[i].x == i + 1);
        delete copy;
    }
    delete form;

    chat_type_send(3);
    chat_pick_send(1, 1);
    assert(queued.empty());
    gCommunications = &queue;
    chat_pick_send(-1, 1);
    chat_pick_send(17, 1);
    ds_send_text("  test  ");
    assert(queued == std::vector<long>({103, -2, 3, 0, 2, -3, 101}));
    queued.clear();
    players[1] = {3, 2};
    ds_send_text("test");
    ds_send_text("  ");
    g_ds.sel = 1;
    ds_send_text("test");
    assert(queued == std::vector<long>({0}));
}
