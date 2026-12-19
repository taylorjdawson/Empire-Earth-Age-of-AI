// Synthetic owners for resources that would require an engine or a game.
// Include the actual pool, record, colour and point definitions and the mod's C++ adapter.
#include <cassert>
#include <string>
#include <vector>
#include "api/layer.h"
#define LLE_API
#define EE_AOC_VALUE(base, expansion) base
class GEVector;
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
class GETransformation {};
class GEVector {};
using UWideString = std::wstring;
#include "ee/EERenderLists.h"

EERenderLists EERenderLists::sInstance;
EERenderEnvironment gRenderEnvironment;
class EEUnitClass {
public:
    long type;
    long GetUnitType() const { return type; }
};
class GEBoundingBox {};
class GEModel {
public:
    GEBoundingBox *mBoundingBoxes;
    unsigned long GetFrameCount() const { return 2; }
};
class GETexture {};
class EEGraphicObject {
public:
    GEModel *mModels[14];
    GETexture *mTextures[14], *mShadowTexture;
};
class GEMaterial {
public:
    GEColor colour;
    GEColor& GetColor() { return colour; }
    void SetColor(const GEColor& c) { colour = c; }
};

#include "draw_adapter.inc"
#include "draw_callers.inc"

static void check(vec3 v, float x, float y, float z) {
    assert(v.x == x && v.y == y && v.z == z);
}

int main() {
    auto& list = EERenderLists::sInstance;
    assert(draw_count() == 0 && draw_small_count() == 0);
    assert(draw_room() == 512 && draw_small_room() == 1536);
    list.mRenderUnitCount = 3;
    list.mRenderShadowCount = 5;
    auto *u = &list.mRenderUnits[2];
    auto *s = &list.mRenderShadows[4];
    draw_record_set_color(u, {1, 2, 3});
    draw_record_set_tint(u, {4, 5, 6});
    draw_small_record_set_pos(s, {-3, 0, 2});
    *draw_record_opacity(reinterpret_cast<uint8_t *>(u)) = .5f;
    *draw_small_record_opacity(reinterpret_cast<uint8_t *>(s)) = .25f;
    assert(u->mOpacity == .5f && s->mOpacity == .25f);
    u->mUnitClassIndex = kUnitTypeWaypoint;
    u->mIsTinted = false;
    assert(draw_record_tints_model(u));
    u->mUnitClassIndex = kUnitTypePathPoint;
    u->mIsTinted = true;
    assert(!draw_record_tints_model(u));
    EEUnitClass type{kUnitTypePathPoint};
    assert(type_is_path_point(layer::as<ee_unit_type *>(&type)));
    type.type = kUnitTypeWaypoint;
    assert(!type_is_path_point(layer::as<ee_unit_type *>(&type)));
    assert(producing_none() == kTechNone);
    gRenderEnvironment.mShowHiddenUnits = 2;
    assert(show_hidden_mode() == 2);
    GEMaterial mat;
    auto *m = layer::as<ee_material *>(&mat);
    material_set_colour(m, {.25f, 0, 1});
    check(material_get_colour(m), .25f, 0, 1);

    uint32_t pool[] = {0, 0x3e800000, 0x3f000000};
    uc_copy copy{pool};
    uc_obj o{1, 2, 1, .75f, .125f};
    uc_bars(reinterpret_cast<uint8_t *>(u), &copy, &o);
    assert((u->mHealthBars == std::vector<float>{.75f, .25f, .5f}));
    assert(power == .125f);
    o.bars_friend = 0;
    copy.pool = nullptr;
    uc_bars(reinterpret_cast<uint8_t *>(u), &copy, &o);
    assert(u->mHealthBars.size() == 1 && u->mHealthBars.front() == .75f);
    native_clear_draw_bars(u);
    assert(u->mHealthBars.empty());
    o.bars_friend = 1;
    o.n_inside = 0;
    uc_bars(reinterpret_cast<uint8_t *>(u), &copy, &o);
    list.GrowFullPools(true, false);
    assert(draw_room() == 1024 && drawn_room() == draw_room() && draw_small_room() == 1536);
    u = &list.mRenderUnits[2];
    assert(u->mHealthBars.at(0) == .75f && list.mRenderUnits.back().mHealthBars.at(0) == 0);
    check(draw_record_get_color(u), 1, 2, 3);
    check(draw_record_get_tint(u), 4, 5, 6);
    list.GrowFullPools(false, true);
    assert(draw_small_room() == 3072 && drawn_small_room() == draw_small_room() && draw_room() == 1024);
    check(draw_small_record_get_pos(&list.mRenderShadows[4]), -3, 0, 2);
    assert(draw_count() == 3 && draw_small_count() == 5);
    list.mRenderUnitCount = size_t(UINT32_MAX) + 1;
    assert(draw_count() == UINT32_MAX);

    GETexture texture, shadow;
    GEBoundingBox boxes[2];
    GEModel model{boxes};
    EEGraphicObject gfx{};
    gfx.mModels[13] = &model;
    gfx.mTextures[13] = &texture;
    gfx.mShadowTexture = &shadow;
    auto *g = layer::as<ee_dmg_model *>(&gfx);
    assert(draw_anim_key(g, 13) == uintptr_t(&texture));
    assert(draw_shadow_key(g) == uintptr_t(&shadow));
    assert(!graphics_anim_texture(nullptr, 0) && !graphics_anim_model(nullptr, 0));
    for (int i : {-1, 0, 14}) assert(!graphics_anim_texture(g, i) && !graphics_anim_model(g, i));
    auto *object = graphics_anim_model(g, 13);
    assert(layer::obj<GEModel>(object) == &model);
    assert(layer::obj<GEBoundingBox>(model_box(object, 1)) == &boxes[1]);
    assert(!model_box(object, 2) && !model_box(nullptr, 0));
    model.mBoundingBoxes = nullptr;
    assert(!model_box(object, 0));
    test_order();
}
