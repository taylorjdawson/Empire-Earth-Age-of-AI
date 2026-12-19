// Age of AI on OpenEE64: of his game/api/hooks.c (and gen/hooks.c), the override of the render list's fill, apart
// from hooks.cpp: it needs the render object's own unit's headers, which clash with that file's (docs/openee64.md).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GEPolygonArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderLists.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEMusicManager.h"
#include "ee/EEPhysics.h"
#include "ee/EEMouse.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EERenderObject::FillUnit
// EERenderObject::FillUnit: his patch_draw_record_fill
// his draw record (float *record) is the EERenderUnit's address: his code reads its GETransformation, the 16 floats
// it starts with (+0x00), and passes the rest on - an address, not a run of numbers past them
extern "C" { typedef void (*draw_record_fill_hook)(void *, ee_unit *, float *, void *, void *); }
static draw_record_fill_hook sHook_draw_record_fill;
extern "C" int patch_draw_record_fill(draw_record_fill_hook h) { sHook_draw_record_fill = h; return 1; }
extern "C" void (*sNext_draw_record_fill)(EERenderObject*, EEUnit*, EERenderUnit*, EERenderUnitMap&, EERenderFrameInfo&) __asm__(EE_MOD_DECORATED("?FillUnit@EERenderObject@@QEAAXPEAVEEUnit@@PEAUEERenderUnit@@AEAV?$EERenderList@UEERenderUnit@@@@AEAUEERenderFrameInfo@@@Z$next", "_ZN14EERenderObject8FillUnitEP6EEUnitP12EERenderUnitR12EERenderListIS2_ER17EERenderFrameInfo$next"));
void EERenderObject::FillUnit(EEUnit* inUnit, EERenderUnit* outUnit, EERenderUnitMap& ioMap, EERenderFrameInfo& ioInfo)
{
    if (sHook_draw_record_fill == NULL) {
        sNext_draw_record_fill(this, inUnit, outUnit, ioMap, ioInfo);
        return;
    }
    sHook_draw_record_fill(layer::as<void *>(this), layer::as<ee_unit *>(inUnit), reinterpret_cast<float *>(outUnit),
                           layer::give<void *>(ioMap), layer::give<void *>(ioInfo));
}
extern "C" void draw_record_fill(void *collection, ee_unit *u, float *record, void *p3, void *p4)
{
    sNext_draw_record_fill(layer::obj<EERenderObject>(collection), layer::arg(u),
                           reinterpret_cast<EERenderUnit*>(record), layer::arg(p3), layer::arg(p4));
}

// Native draw records. Borrow fields only for the duration of a fill or draw.
// In particular, no caller can keep an address across GrowFullPools.
#include <iterator>
#include "ee/EEUnitClassIDs.h"
#include "ee/EETechTreeTechID.h"

static vec3 draw_colour(const GEColor& c) { return {c.GetRed(), c.GetGreen(), c.GetBlue()}; }

extern "C" vec3 draw_record_get_color(const void *o) { return draw_colour(layer::obj<EERenderUnit>(o)->mPlayerColor); }
extern "C" void draw_record_set_color(void *o, vec3 v) { layer::obj<EERenderUnit>(o)->mPlayerColor = GEColor(v.x, v.y, v.z); }
extern "C" vec3 draw_record_get_tint(const void *o) { return draw_colour(layer::obj<EERenderUnit>(o)->mTintColor); }
extern "C" void draw_record_set_tint(void *o, vec3 v) { layer::obj<EERenderUnit>(o)->mTintColor = GEColor(v.x, v.y, v.z); }
extern "C" vec3 material_get_colour(const ee_material *o) { return draw_colour(layer::obj<GEMaterial>(o)->GetColor()); }
extern "C" void material_set_colour(ee_material *o, vec3 v) { layer::obj<GEMaterial>(o)->SetColor(GEColor(v.x, v.y, v.z)); }

extern "C" vec3 draw_small_record_get_pos(const void *o) {
    const auto& p = layer::obj<EERenderShadow>(o)->mLocation;
    return {p.mX, p.mY, p.mZ};
}
extern "C" void draw_small_record_set_pos(void *o, vec3 v) {
    layer::obj<EERenderShadow>(o)->mLocation = GE3DPoint(v.x, v.y, v.z);
}
extern "C" float *draw_record_opacity(uint8_t *rec) { return &layer::obj<EERenderUnit>(rec)->mOpacity; }
extern "C" float *draw_small_record_opacity(uint8_t *rec) { return &layer::obj<EERenderShadow>(rec)->mOpacity; }

// The copy pool stores cargo fractions as float bits. Never expose the host vector to C.
extern "C" void native_draw_bars(void *rec, float own, const uint32_t *cargo, uint32_t count) {
    static_assert(sizeof(float) == sizeof(*cargo));
    auto& bars = layer::obj<EERenderUnit>(rec)->mHealthBars;
    bars.resize(size_t(count) + 1);
    bars[0] = own;
    if (count) std::memcpy(bars.data() + 1, cargo, sizeof(*cargo) * count);
}
extern "C" void native_clear_draw_bars(void *rec) { layer::obj<EERenderUnit>(rec)->mHealthBars.clear(); }

extern "C" int draw_record_tints_model(const void *rec) {
    return layer::obj<EERenderUnit>(rec)->mUnitClassIndex == kUnitTypeWaypoint;
}
extern "C" int type_is_path_point(const ee_unit_type *t) { return layer::obj<EEUnitClass>(t)->GetUnitType() == kUnitTypePathPoint; }
extern "C" uint32_t producing_none(void) { return kTechNone; }
extern "C" int show_hidden_mode(void) { return static_cast<int>(gRenderEnvironment.mShowHiddenUnits); }

extern "C" ee_model *graphics_anim_model(const ee_dmg_model *g, int anim) {
    if (!g) return nullptr;
    auto& models = layer::obj<EEGraphicObject>(g)->mModels;
    return size_t(anim) < std::size(models) ? layer::as<ee_model *>(models[anim]) : nullptr;
}
extern "C" ee_texture *graphics_anim_texture(const ee_dmg_model *g, int anim) {
    if (!g) return nullptr;
    auto& textures = layer::obj<EEGraphicObject>(g)->mTextures;
    return size_t(anim) < std::size(textures) ? layer::as<ee_texture *>(textures[anim]) : nullptr;
}
extern "C" uintptr_t native_shadow_key(const ee_dmg_model *g) {
    return g ? reinterpret_cast<uintptr_t>(layer::obj<EEGraphicObject>(g)->mShadowTexture) : 0;
}
extern "C" ee_box *model_box(const ee_model *m, uint32_t frame) {
    auto *model = layer::obj<GEModel>(m);
    if (!model || !model->mBoundingBoxes || frame >= model->GetFrameCount()) return nullptr;
    return layer::as<ee_box *>(&model->mBoundingBoxes[frame]);
}

// Both retail pairs of pool limits are the number of constructed slots in the host.
static uint32_t draw_size(size_t n) { return n > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(n); }
extern "C" uint32_t draw_room(void) { return draw_size(EERenderLists::sInstance.mRenderUnits.size()); }
extern "C" uint32_t draw_small_room(void) { return draw_size(EERenderLists::sInstance.mRenderShadows.size()); }
extern "C" uint32_t drawn_room(void) { return draw_room(); }
extern "C" uint32_t drawn_small_room(void) { return draw_small_room(); }
extern "C" uint32_t draw_count(void) { return draw_size(EERenderLists::sInstance.mRenderUnitCount); }
extern "C" uint32_t draw_small_count(void) { return draw_size(EERenderLists::sInstance.mRenderShadowCount); }

// The host uses virtual dispatch for both editions. The collector holds one
// reference per distinct tree graphic and a separate one for each host record.
extern "C" void graphics_acquire(ee_dmg_model *g) { layer::obj<EEGraphicObject>(g)->LoadMedia(); }
extern "C" void graphics_release(ee_dmg_model *g) { layer::obj<EEGraphicObject>(g)->UnloadMedia(); }
extern "C" void native_select_unit_record(void *rec) {
    EERenderLists::sInstance.mSelectedUnits.push_back(layer::obj<EERenderUnit>(rec));
}
extern "C" void native_select_tree_record(void *rec) {
    EERenderLists::sInstance.mSelectedObjects.push_back(layer::obj<EERenderShadow>(rec));
}

// Private tree list only. The engine owns the main render pools.
#include <new>
extern "C" uint8_t *native_tree_list(uint32_t count) {
    return reinterpret_cast<uint8_t *>(new (std::nothrow) EERenderShadow[count]());
}
extern "C" void native_tree_delete(uint8_t *list) { delete[] layer::obj<EERenderShadow>(list); }
extern "C" uint8_t *native_tree_at(uint8_t *list, uint32_t i, int reset) {
    auto& record = layer::obj<EERenderShadow>(list)[i];
    if (reset) record = EERenderShadow{};
    return reinterpret_cast<uint8_t *>(&record);
}
