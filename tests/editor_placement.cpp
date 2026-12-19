#include <cassert>
#include <climits>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "api/layer.h"

struct GE2DPoint { float x, y; };
struct EEGhostUnit { int x; };
struct Player { long mPlayerID = 2; };
struct Unit { Player* mPlayer; };
struct World {
    std::vector<EEGhostUnit*> mGhostUnits;
    Player owner;
    Unit unit{&owner};
    Unit* GetUnit(unsigned long id) { return id == 0x80000001UL ? &unit : nullptr; }
} gWorld;
static std::vector<size_t> previewSizes;
static void sNext_se_ghost_preview(const GE2DPoint& loc) {
    previewSizes.push_back(gWorld.mGhostUnits.size());
    if (loc.y < 0) throw 1;
    if (!gWorld.mGhostUnits.empty()) gWorld.mGhostUnits[0]->x = int(loc.x);
}

struct EEAction {
    int refs = 1;
    virtual ~EEAction() = default;
    void Dereference() { if (!--refs) delete this; }
};
struct EEAUndo : EEAction {};
struct EEARedo : EEAction {};
struct Queue {
    std::vector<EEAction*> actions;
    void PostAction(EEAction* action) { ++action->refs; actions.push_back(action); }
} queue;
auto* gUserInterface = &queue;
struct EESEADeleteUnit {
    struct Immediate {};
    unsigned long serial;
    long player;
    EESEADeleteUnit(Immediate, unsigned long id, long owner) : serial(id), player(owner) {}
};
static int removals;
extern "C" void eesea_delete_unit_run(ee_se_delete* action) {
    auto* a = layer::obj<EESEADeleteUnit>(action);
    assert(a->serial == 0x80000001UL && a->player == 2);
    ++removals;
}

struct UIForm {};
struct EESEUnit {};
struct EEUIFSETerrain {};
enum { kEditorTabTerrain = 2 };
struct EEUIFScenarioEditor : UIForm {
    void* GetTabFont(long tab) { assert(tab == kEditorTabTerrain); return this; }
};
static int deleted;
struct UIControl { virtual ~UIControl() { ++deleted; } };
struct EEMod {} mod;
using EEModFunction = void (*)();
using EEModEditorUnitsFunction = void (*)(EESEUnit*, EEUIFScenarioEditor*);
using EEModEditorUnitsMadeFunction = void (*)(EESEUnit*, EEUIFScenarioEditor*, unsigned long&);
using EEModEditorUnitListedFunction = bool (*)(long, long, long, bool);
using EEModEditorTerrainFunction = void (*)(EEUIFSETerrain*, EEUIFScenarioEditor*);
using EEModEditorTerrainMadeFunction = void (*)(EEUIFSETerrain*, EEUIFScenarioEditor*, unsigned long&);
struct Host {
    std::map<std::string, EEModFunction> events;
    bool refuse = true;
    bool mOn(const EEMod&, const char* name, EEModFunction f) {
        if (refuse) return false;
        return events.emplace(name, f).second;
    }
} host;
namespace layer {
auto* gModHost = &host;
auto* gMod = &mod;
}

using EditorSets = std::vector<std::vector<unsigned long>>;
struct GEColor { float mRed, mGreen, mBlue; };
struct GETerrainMesh {
    EditorSets mRegisteredColorSets;
    GEColor mColorTable[256]{};
    void RegisterColorSet(std::vector<unsigned long>& slots, unsigned long& id) {
        id = mRegisteredColorSets.size();
        mRegisteredColorSets.push_back(slots);
    }
};
struct ee_color_type { unsigned id, set; int shown; };
struct ee_se_color_list { std::vector<std::vector<GEColor>> colors; int selected; };
struct ee_se_terrain { ee_se_color_list list; std::vector<ee_color_type*> types; };
static ee_color_type* native_editor_color_type(unsigned i) { static ee_color_type types[96]; return &types[i]; }
static auto* se_terrain_get_color_list(ee_se_terrain* p) { return &p->list; }
static auto se_terrain_color_type_count(ee_se_terrain* p) { return p->types.size(); }
static void se_terrain_color_type_pop(ee_se_terrain* p) { p->types.pop_back(); }
static void se_terrain_color_type_push(ee_se_terrain* p, ee_color_type* t) { p->types.push_back(t); }
static void color_type_set_id(ee_color_type* t, unsigned i) { t->id = i; }
static void color_type_set_set(ee_color_type* t, unsigned i) { t->set = i; }
static void color_type_set_in_editor(ee_color_type* t, int i) { t->shown = i; }
static unsigned se_color_list_count(ee_se_color_list* l) { return l->colors.size(); }
static int se_color_list_get_selected(ee_se_color_list* l) { return l->selected; }
static void se_color_list_select(ee_se_color_list* l, unsigned i, int, int) { l->selected = int(i); }
static void se_color_list_remove(ee_se_color_list* l, unsigned i) { l->colors.erase(l->colors.begin() + i); }
static void se_color_list_add_colors(ee_se_color_list* l, float (*c)[3], unsigned n) {
    auto& line = l->colors.emplace_back();
    for (unsigned i = 0; i < n; ++i) line.push_back({c[i][0], c[i][1], c[i][2]});
}
static FILE* g_log;
static void* g_fx_map;
static int renders, installs, reads;
static void render_new_map() { ++renders; }
static int map_file_loading() { return 1; }
static const uint8_t record[] = {1, 1, 0, 3, 30, 100, 254, 1, 0, 1, 3};
static const uint8_t* mf_record(const char* tag, uint32_t* n) {
    assert(!strcmp(tag, "TPAL"));
    ++reads;
    *n = sizeof record;
    return record;
}
using mesh_color_table_fn = void (*)(void*, void*);
#define internal static
#define __thiscall
#define EE_MOD_NATIVE
#include "editor.inc"

static void preview() {
    EEGhostUnit a{1}, b{7};
    float loc[] = {4, 9};
    native_editor_preview(loc, 1);
    auto& v = gWorld.mGhostUnits;
    v = {&a, &b};
    auto* start = v.data();
    native_editor_preview(loc, 1);
    assert(a.x == 4 && b.x == 7 && v.data() == start);
    native_editor_preview(loc, 0);
    loc[1] = -1;
    try { native_editor_preview(loc, 1); assert(false); } catch (int) {}
    assert(v.data() == start && v.size() == 2 && v[1] == &b);
    assert((previewSizes == std::vector<size_t>{0, 1, 2, 1}));
    v.clear();
}

static void undo() {
    se_undo_queue(0);
    se_undo_queue(1);
    assert(dynamic_cast<EEAUndo*>(queue.actions.at(0)) && dynamic_cast<EEARedo*>(queue.actions.at(1)));
    se_unit_delete_by_id(13, 2);
    se_unit_delete_by_id(int(0x80000001U), 4);
    se_unit_delete_by_id(int(0x80000001U), 2);
    assert(removals == 1 && queue.actions.size() == 2);
    for (auto* a : queue.actions) { assert(a->refs == 1); a->Dereference(); }
}

static void events() {
    static ee_ui_control* control;
    auto made = [](ee_se_unit*, int* index, ee_ui_form*) {
        assert(!control);
        ++*index;
        control = layer::as<ee_ui_control*>(new UIControl);
    };
    auto closed = [](ee_se_unit*) { native_editor_delete(control); control = nullptr; };
    auto update = [](ee_se_unit*) { assert(control); };
    auto filter = [](int type) -> int { return type == 3; };
    assert(!native_editor_units(made, closed, update, filter) && host.events.empty());
    host.refuse = false;
    assert(native_editor_units(made, closed, update, filter) == 3);
    assert(native_editor_terrain([](ee_se_terrain*, int* n, ee_ui_form*, void* font) { assert(font); ++*n; },
                                 [](ee_se_terrain*) {}) == 2);
    EEUIFScenarioEditor editor;
    EESEUnit panel;
    EEUIFSETerrain terrain;
    auto get = [](const char* name) { return host.events.at(name); };
    auto listed = reinterpret_cast<EEModEditorUnitListedFunction>(get("editor_unit_listed"));
    assert(!listed(3, 0, 0, false) && !listed(1, 0, 0, true) && listed(3, 0, 0, true));
    for (int i = 0; i < 2; ++i) {
        unsigned long index = 51;
        reinterpret_cast<EEModEditorUnitsMadeFunction>(get("editor_units_made"))(&panel, &editor, index);
        reinterpret_cast<EEModEditorUnitsFunction>(get("editor_units_update"))(&panel, &editor);
        reinterpret_cast<EEModEditorTerrainMadeFunction>(get("editor_terrain_made"))(&terrain, &editor, index);
        assert(index == 53);
        reinterpret_cast<EEModEditorTerrainFunction>(get("editor_terrain_closed"))(&terrain, &editor);
        reinterpret_cast<EEModEditorUnitsFunction>(get("editor_units_closed"))(&panel, &editor);
        assert(!control && deleted == i + 1);
    }
}

static void palette() {
    GETerrainMesh m;
    m.mRegisteredColorSets = {{1, 2}, {3, 4}, {2, 1}, {1UL << 36, 2}};
    g_tp_color_table = [](void* ptr, void*) {
        ++installs;
        auto* c = static_cast<GETerrainMesh*>(ptr)->mColorTable;
        c[1] = c[3] = {0, 1, 0};
        c[2] = c[4] = {1, 0, 0};
    };
    auto before = m.mRegisteredColorSets;
    hook_tp_color_table(&m, nullptr);
    assert(installs == 1 && renders == 1 && reads == 0 && m.mRegisteredColorSets == before);
    ee_se_terrain panel{};
    ee_color_type stock{};
    panel.types.push_back(&stock);
    panel.list.colors.emplace_back();
    g_tp_list_base = 1;
    g_tp_panel = &panel;
    g_tp_on = 1;
    hook_tp_color_table(&m, nullptr);
    assert(installs == 2 && renders == 2 && reads == 1 && g_tp_shared == 1);
    assert(m.mRegisteredColorSets[1] == before[0] && m.mRegisteredColorSets[2] == before[2]);
    assert(m.mRegisteredColorSets[3] == before[3] && m.mRegisteredColorSets[4] == std::vector<unsigned long>{3});
    assert(g_tp_to[3] == 1 && g_tp_to[4] == 2 && !g_tp_free[2] && g_tp_own[3]);
    assert(m.mColorTable[3].mBlue == 254.f / 255.f && m.mColorTable[1].mBlue == 0);
    tp_list_sync();
    assert(panel.types.size() == 2 && panel.list.colors.size() == 2 && panel.types[0] == &stock);
    assert(panel.types[1]->id == TP_ID && panel.types[1]->set == 4 && panel.types[1]->shown);
    uint8_t buf[256];
    assert(!tp_save(buf, 2) && tp_save(buf, sizeof buf) == sizeof record && !memcmp(buf, record, sizeof record));
    for (unsigned i = 0; i < sizeof record; ++i) { tp_parse(buf, i); assert(!g_tp_types); }
    panel.list.selected = 1;
    tp_list_sync();
    assert(panel.list.selected == 0 && panel.types.size() == 1 && panel.list.colors.size() == 1);
}
int main() { preview(); undo(); events(); palette(); }
