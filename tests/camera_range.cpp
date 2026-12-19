// Only the environment around the extracted C policies and C++ adapters is synthetic.
#include <atomic>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>
#include "api/layer.h"
#include "ee/EEModCamera.h"
#include "lle/ISKeyCode.h"

struct UIEntity {};
struct UIEvent { virtual ~UIEvent() = default; };
struct UIForm;
struct EEUIEKeyboardScroll : UIEvent {
    int direction;
    explicit EEUIEKeyboardScroll(int d) : direction(d) {}
    long ProcessEvent(UIForm*, UIEntity*);
};
struct EEUIEMGTogglePerspective : UIEvent {};
struct EEUIEWheelZoom : UIEvent { long ProcessEvent(UIForm*, UIEntity*); };
struct EEUIEHotKeyZoom : UIEvent { long ProcessEvent(UIForm*, UIEntity*); };
struct EEUIEGrabScroll : UIEvent { long ProcessEvent(UIForm*, UIEntity*); };
struct GERectangle {
    float right, bottom;
    GERectangle(float x, float y, float r, float b) : right(r), bottom(b) { assert(x == 0 && y == 0); }
};
struct UIForm {
    std::vector<std::unique_ptr<UIEvent>> events;
    void AddHotKey(unsigned long key, unsigned long a, unsigned long b, unsigned long c, UIEvent* press,
                   UIEvent* repeat, UIEvent* release, UIEvent* twice, unsigned long group, bool always) {
        assert(!release && !twice && !group && b == kKeyNone && c == kKeyNone);
        if (always) {
            const unsigned long keys[] = {kKeyUp, kKeyDown, kKeyLeft, kKeyRight};
            auto* scroll = dynamic_cast<EEUIEKeyboardScroll*>(repeat);
            assert(a == kKeyNone && !press && scroll && keys[scroll->direction] == key);
        } else {
            assert(!repeat && press);
            if (key == kKeyF2) assert(a == kKeyNone && dynamic_cast<EEUIEMGTogglePerspective*>(press));
            else assert(a == kKeyControl);
        }
        events.emplace_back(press ? press : repeat);
    }
};
struct EEUIFScenarioEditor : UIForm {
    bool mapped = true;
    int dirty = 0;
    GERectangle rect{0, 0, 0, 0};
    bool GetIsMapped() const { return mapped; }
    void SetRectangle(GERectangle r) { rect = r; }
    void SetAllControlsDirty() { ++dirty; }
};
struct UIManager {
    EEUIFScenarioEditor* retained = nullptr;
    EEUIFScenarioEditor* GetScenarioEditorForm() { return retained; }
} manager, *gUIManager = &manager;
struct EEUserInterface {
    unsigned long width, height;
} ui, *gUserInterface = &ui;

static bool gOrthographicView;
#include "adapters.inc"
#include "constants.inc"

#define EE_MOD_NATIVE
#define internal static
#define __stdcall
#define __thiscall
static float g_cam_far_old[CAM_FAR_OLD], g_cam_dist = 20, g_cam_view = 38, g_cam_v = 1, g_cam_far_v = 1;
static float g_cam_fov_set, zoom = 1, fraction;
static int g_cam_far_olds, g_rd_on, g_cam_shape;
static ee_map* g_cam_v_map;
static struct FixtureMap {} mapA, mapB;
static ee_map* map = layer::as<ee_map*>(&mapA);
static ee_map* game_map() { return map; }
static ee_camera* game_camera() { return layer::as<ee_camera*>(&ui); }
static float scroll_speed() { return zoom; }
static float camera_get_blend(ee_camera*) { return fraction; }
static int g_ct_keyev, g_ct_grabev, g_wheel_hook, g_res_switches;
static bool out, editor;
static void os_atomic_inc(int* p) { ++*p; }
static void* ui_manager() { return gUIManager; }
static ee_ui_form* ui_current_form(void*) { return nullptr; }
static bool wheel_ours(ee_ui_form*) { return false; }
static bool ui_form_is_game(ee_ui_form*) { return false; }
static bool editor_is_on() { return editor; }
static bool wheel_zoom_free() { return true; }
static bool eeuie_hot_key_zoom_get_zooms_out(eeuie_hot_key_zoom*) { return out; }
static float camera_zoom_max() { return 2; }
static int mouse_wheel_notches() { return 2; }
static float camera_zoom_notches(int n) { return 1 - n * .05f; }
static float requested;
static void camera_zoom_set(float z) { requested = z; }
static void camera_zoom_at_mouse(float z) { requested = z; }
static int g_editor_layout, g_log, g_players[2] = {1, 2};
static float g_mm_fx, g_mm_fy;
static void log_locked(const char*, ...) {}
static void mv_leave() {}
static void editor_picture_size(int* w, int* h) { *w = 1600; *h = 900; }
static void editor_size(int* w, int* h) { editor_picture_size(w, h); }
static void rd_scale_set(int w, int h, int pw, int ph) { assert(w == pw && h == ph); }
static void editor_formation_form(ee_editor_form* f) { assert(f); }
static void editor_undo_hotkeys(ee_editor_form* f) { ui_form_add_ctrl_hotkey(f, 44, new UIEvent); }
static void editor_camera_hotkeys(ee_editor_form* f) { ui_form_add_press_hotkey(f, kKeyF2, toggle_perspective_new()); }

#include "policy.inc"

static UIEntity held, nested;
static EEUIEGrabScroll grab;
static EEUIFScenarioEditor form;
static unsigned long deliveries;
static constexpr long wide = 0x100000007L;
static long keyboard(EEUIEKeyboardScroll*, UIForm* f, UIEntity* e)
{
    assert(f == &form && e == &held);
    assert(grab.ProcessEvent(f, &nested) == -9);
    assert(CameraDispatch::current->entity == e);
    return wide;
}

int main()
{
    // Install before the host connects $next, as in EEModMain.
    assert(!sNext_camera_range && !camera_shape_open(nullptr));
    assert(camera_lift_reach_set(1000) && !camera_lift_reach_set(NAN));
    g_cam_shape = camera_shape_open(camera_shape_frame);
    assert(g_cam_shape);
    camera_shape_write(1);
    sNext_camera_range = [](long) { return 0.6f; };
    assert(EEGetCameraRange(kCameraRangeFov) == .6f && EEGetCameraRange(kCameraRangeLift) == 1000);
    *camera_fov_at() = 1.2f;
    camera_shape_write(g_cam_v = 2);
    assert(EEGetCameraRange(kCameraRangeEye) == -40 && EEGetCameraRange(kCameraRangeRear) == 56);
    camera_shape_write(g_cam_v = 1);
    assert(EEGetCameraRange(kCameraRangeFov) == 1.2f && EEGetCameraRange(kCameraRangeRear) == 56);
    assert(EEGetCameraRange(kCameraRangeEye) == -20);
    fraction = 1;
    EEGetCameraRange(kCameraRangeFov);
    assert(EEGetCameraRange(kCameraRangeRear) == 38);
    camera_shape_write(g_cam_v = 2);
    map = layer::as<ee_map*>(&mapB);
    EEGetCameraRange(kCameraRangeFov);
    assert(EEGetCameraRange(kCameraRangeEye) == -20 && EEGetCameraRange(kCameraRangeRear) == 38);

    sNext_editor_form = [](UIManager* m) { assert(m == &manager); return &form; };
    sNext_editor_resize = [](EEUserInterface* u, unsigned long w, unsigned long h) { *u = {w, h}; };
    assert(EECreateEditorForm(&manager) == &form && form.events.empty());
    EEResizeEditor(&ui, 1024, 768);
    assert(ui.width == 1024 && g_players[0]);
    assert(patch_editor_form(hook_editor_form) && patch_editor_resolution(hook_editor_resolution));
    g_editor_layout = 1;
    manager.retained = EECreateEditorForm(&manager);
    assert(manager.retained == &form && form.events.size() == 6 && form.dirty == 1);
    assert(form.rect.right == 1599 && form.rect.bottom == 899);
    EEResizeEditor(&ui, 1280, 720);
    assert(ui.width == 1600 && ui.height == 900 && !g_players[0] && !g_players[1] && form.dirty == 2);
    g_editor_layout = 0;
    EEResizeEditor(&ui, 1920, 1080);
    assert(ui.width == 1920 && ui.height == 1080 && g_res_switches == 2);
    EEResizeEditor(&ui, ULONG_MAX, 1080);
    assert(ui.width == ULONG_MAX && g_res_switches == 2);
    form.mapped = false;
    assert(!apply_editor_layout(nullptr, 800, 600) && form.dirty == 2);

    sNext_camera_keyboard = keyboard;
    sNext_camera_grab = [](EEUIEGrabScroll*, UIForm* f, UIEntity* e) {
        assert(f == &form && e == &nested);
        return -9L;
    };
    sNext_camera_hot_key = [](EEUIEHotKeyZoom*, UIForm* f, UIEntity* e) {
        assert(f == &form && e == &held);
        ++deliveries;
        return wide;
    };
    sNext_camera_wheel = [](EEUIEWheelZoom*, UIForm* f, UIEntity* e) {
        assert(f == &form && e == &held);
        return -3L;
    };
    EEUIEWheelZoom wheel;
    EEUIEHotKeyZoom hot;
    assert(wheel.ProcessEvent(&form, &held) == -3);
    assert(patch_wheel_zoom_execute(hook_wheel_zoom) && patch_hot_key_zoom_execute(hook_hot_key_zoom));
    assert(patch_key_scroll_execute(hook_key_scroll_execute) && patch_grab_scroll_execute(hook_grab_scroll));
    auto* arrow = dynamic_cast<EEUIEKeyboardScroll*>(form.events[0].get());
    assert(arrow->ProcessEvent(&form, &held) == wide && g_ct_keyev == 1 && g_ct_grabev == 1);
    assert(!CameraDispatch::current && hot.ProcessEvent(&form, &held) == wide);
    out = true;
    assert(hot.ProcessEvent(&form, &held) == 0 && deliveries == 1 && requested > 1);
    assert(wheel.ProcessEvent(&form, &held) == -3);
    editor = true;
    assert(wheel.ProcessEvent(&form, &held) == 0 && requested == .9f);
}
