#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "api/layer.h"
#define LLE_API
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
class GEVector {};
#include "lle/GE3DPoint.h"
#include <cmath>

// Exercise the installed C policies and C++ dispatch without display/audio devices.
struct GEVertexArray {
    std::vector<GE3DPoint> points;
    unsigned long GetType() { return 0; }
    unsigned long GetSize() { return points.size(); }
    void GetPoint(GE3DPoint& p, unsigned long i) { p = points.at(i); }
    void SetPoint(const GE3DPoint& p, unsigned long i) { points.at(i) = p; }
};
struct GEPolygonArray {
    virtual ~GEPolygonArray() = default;
    virtual unsigned long GetSize() { return 0; }
};
struct GEMaterial {
    unsigned long mLODCount, mVertexStartingIndex, mVertexRangeLength;
    unsigned long *mPolygonStartingIndices, *mPolygonRangeLengths;
};
struct GEModel {
    unsigned long mFrameCount, mLODCount, mMaterialCount;
    GEVertexArray **mVertexArrays;
    GEPolygonArray **mPolygonArrays;
    GEMaterial **mMaterials;
};
static bool UIsNone32(unsigned long id) { return static_cast<uint32_t>(id) == 0xffffffffu; }
struct DX7PolygonArray : GEPolygonArray {
    unsigned short *mIndices;
    unsigned long mIndexCount;
    unsigned long GetSize() { return 1; }
};
struct EEE3DFarm {
    struct Point { float mX, mY; };
    inline static std::vector<Point> sCircle;
    inline static bool sCircleBuilt;
    long DrawPass2();
    long Step();
};
struct EEGraphicEffect {
    static EEGraphicEffect *Get(unsigned long n) {
        static EEGraphicEffect effect;
        return n == 1 ? &effect : nullptr;
    }
};
struct EESoundObject {
    struct Name { int GetLength() { return 1; } } mName;
    bool mIsLoading = false;
    int mMediaCount = 0;
    int loadResult = -1;
    static EESoundObject *Get(unsigned long n) {
        static EESoundObject sample;
        return n == 1 ? &sample : nullptr;
    }
    int LoadMedia() { return loadResult; }
    float GetVolume() { return 0.5f; }
    bool GetLooping() { return true; }
    int GetSampleID() { return 17; }
};
static void EEComputeSoundParameters(float volume, GE3DPoint& at, float& audible, float& pan, float& pitch, float range) {
    assert(at.GetX() == 1 && at.GetY() == 2 && at.GetZ() == 3 && range == 4);
    audible = volume;
    pan = -1;
    pitch = 2;
}
struct Manager {
    unsigned long id = -1;
    int calls = 0;
    unsigned long Play(int sample, float volume, float pan, float pitch, bool loop, char *name) {
        assert(sample == 17 && volume == 0.25f && pan == -1 && pitch == 2 && loop && !name);
        ++calls;
        return id;
    }
};
static Manager *gSoundManager;
static long sNext_farm_pass2(EEE3DFarm *);
static long sNext_farm_step(EEE3DFarm *);
#include "farm.inc"

#define internal static
#define EE_MOD_NATIVE
#define __thiscall
using LONGLONG = long long;
static int g_headless, g_uc_anim_smooth = 1, g_cp_smooth, g_cp_cs_ok = 1;
static uint8_t camera;
static uint8_t *game_free_camera_at() { return &camera; }
static GEVertexArray array;
static ee_vertices *va = layer::as<ee_vertices *>(&array);
struct ee_model { ee_vertices *first; };
static ee_model model{va};
static int farm_fx_get_stalks_drawn(ee_farm_fx *) { return 1; }
static ee_model *farm_fx_get_stalks(ee_farm_fx *) { return &model; }
static ee_graphic_effect *farm_fx_get_graphic_effect(ee_farm_fx *) {
    return layer::as<ee_graphic_effect *>(EEGraphicEffect::Get(1));
}
static ee_vertices **model_get_vertices(ee_model *m) { return &m->first; }
static float graphic_effect_get_period(ee_graphic_effect *) { return 10; }
static int farm_fx_get_rows(ee_farm_fx *) { return 2; }
static uint32_t vertices_get_type(ee_vertices *) { return 1; }
static uint32_t vertices_get_count(ee_vertices *) { return array.GetSize(); }
static double g_pt_show_ms = 40;
static LONGLONG g_pt_show_at = 2;
static void pt_clock() { ++g_pt_show_at; }
static int rd_qpc_ms(int ms) { return ms; }
static int farm_fx_get_sway_up(ee_farm_fx *) { return 0; }
static int farm_fx_get_sway_down(ee_farm_fx *) { return 1; }
static float phase = 3;
static float farm_fx_get_sway_left(ee_farm_fx *) { return phase; }
static void farm_fx_set_sway_left(ee_farm_fx *, float p) { phase = p; }
static int g_fx_remake_cs;
static void os_lock_enter(int *lock) { assert(!*lock); ++*lock; }
static void os_lock_leave(int *lock) { assert(*lock == 1); --*lock; }
#include "sway.inc"

using WORD = uint16_t;
static ee_material **model_get_materials(ee_model *m) {
    return layer::as<ee_material **>(layer::obj<GEModel>(m)->mMaterials);
}
static unsigned long model_get_material_count(ee_model *m) { return layer::obj<GEModel>(m)->mMaterialCount; }
static uint32_t material_get_vertex_first(ee_material *m) { return layer::obj<GEMaterial>(m)->mVertexStartingIndex; }
static uint32_t material_get_vertex_count(ee_material *m) { return layer::obj<GEMaterial>(m)->mVertexRangeLength; }
static uint32_t material_lod_first(ee_material *m, int l) { return layer::obj<GEMaterial>(m)->mPolygonStartingIndices[l]; }
static uint32_t material_lod_count(ee_material *m, int l) { return layer::obj<GEMaterial>(m)->mPolygonRangeLengths[l]; }
#include "hull.inc"

static void check_points(bool moved) {
    auto& p = array.points;
    assert(p[0].GetX() == (moved ? 13 : 1) && p[0].GetY() == (moved ? 24 : 2) && p[0].GetZ() == 3);
    assert(p[1].GetX() == (moved ? 18 : 4) && p[1].GetY() == (moved ? 27 : 5) && p[1].GetZ() == 6);
    assert(p[2].GetX() == 10 && p[2].GetY() == 20 && p[3].GetX() == 20 && p[3].GetY() == 30);
}
static long sNext_farm_pass2(EEE3DFarm *) {
    assert(g_fx_remake_cs == g_cp_smooth);
    check_points(g_cp_smooth && !camera && EEE3DFarm::sCircleBuilt);
    return 1L << 34;
}
static long sNext_farm_step(EEE3DFarm *) {
    assert(phase == (g_cp_smooth || g_headless ? -1e9f : 3.f));
    ++phase;
    return -7;
}
int main() {
    array.points = {{1,2,3}, {4,5,6}, {10,20,0}, {20,30,0}};
    EEE3DFarm farm;
    assert(farm.DrawPass2() == 1L << 34 && farm.Step() == -7 && phase == 4);
    phase = 3;
    assert(patch_farm_pass2(fsw_hook_draw) && patch_farm_step(fsw_hook_update));
    assert(farm.DrawPass2() == 1L << 34 && farm.Step() == -7 && phase == 4);
    phase = 3;
    g_cp_smooth = 1;
    float table[128];
    EEE3DFarm::sCircleBuilt = true;
    assert(!native_farm_table(table));
    EEE3DFarm::sCircleBuilt = false;
    EEE3DFarm::sCircle.resize(64);
    EEE3DFarm::sCircle[0] = {3,4};
    EEE3DFarm::sCircle[1] = {-2,-3};
    assert(farm.DrawPass2() == 1L << 34);
    EEE3DFarm::sCircleBuilt = true;
    camera = 1;
    assert(farm.DrawPass2() == 1L << 34);
    camera = 0;
    assert(farm.DrawPass2() == 1L << 34 && farm.Step() == -7 && phase == 3);
    assert(!g_fx_remake_cs && !g_fsw_now.on && !g_fsw_now.va);
    check_points(false);
    assert(!native_read_vertex(va, 4, table));
    native_write_vertex(va, 4, 1, 2);
    GEPolygonArray other;
    assert(!polygons_get_indices(layer::as<ee_polygons *>(&other)));
    unsigned short indices[] = {1,2,0};
    DX7PolygonArray polygons;
    polygons.mIndices = indices;
    polygons.mIndexCount = 2;
    auto *poly = layer::as<ee_polygons *>(&polygons);
    assert(!polygons_get_indices(poly));
    polygons.mIndexCount = 3;
    assert(polygons_get_indices(poly) == indices);
    GEVertexArray hullPoints{{{0,-2,0}, {5,2,0}, {1,0,0}}};
    GEVertexArray *points = &hullPoints;
    GEPolygonArray *faces = &polygons;
    unsigned long start = 0, count = 1;
    GEMaterial mat{1, 0, 3, &start, &count};
    GEMaterial *material = &mat;
    GEModel ship{1, 1, 1, &points, &faces, &material};
    auto *mesh = layer::as<ee_model *>(&ship);
    float lo[3] = {0,-4,0}, hi[3] = {5,4,3}, hull[2];
    assert(us_hull_beam(mesh, 0, 1, lo, hi, hull) && hull[0] == -2 && hull[1] == 2);
    assert(!us_hull_beam(mesh, 1, 1, lo, hi, hull));
    start = 1UL << 34;
    assert(!us_hull_beam(mesh, 0, 1, lo, hi, hull));
    start = 0;
    mat.mVertexRangeLength = 4;
    assert(!us_hull_beam(mesh, 0, 1, lo, hi, hull));
    mat.mVertexRangeLength = 3;
    polygons.mIndexCount = 2;
    assert(!us_hull_beam(mesh, 0, 1, lo, hi, hull));
    assert(gfx_kind(static_cast<enum gfx_kind>(1)) == EEGraphicEffect::Get(1));
    Manager manager;
    float pos[] = {1,2,3};
    assert(!sound_play_at(1, pos, 0.5f));
    gSoundManager = &manager;
    assert(!sound_play_at(2, pos, 0.5f) && !sound_play_at(1, pos, 0.5f));
    EESoundObject::Get(1)->loadResult = 0;
    EESoundObject::Get(1)->mIsLoading = true;
    assert(!sound_play_at(1, pos, 0.5f) && !manager.calls);
    EESoundObject::Get(1)->mIsLoading = false;
    assert(!sound_play_at(1, pos, 0) && !manager.calls);
    assert(!sound_play_at(1, pos, 0.5f) && manager.calls == 1);
    manager.id = 0;
    assert(sound_play_at(1, pos, 0.5f) && manager.calls == 2);
}
