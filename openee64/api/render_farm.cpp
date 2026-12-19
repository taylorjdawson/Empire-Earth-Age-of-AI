// Farm presentation passes and the wreck-effect inputs. See docs/handoffs/a2-render-fill.md.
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
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"
#include "lle/SESoundManager.h"
#include "lle/U2DPoint.h"
#include "ee/EEEffect3D.h"
#include "ee/EEE3DFarm.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "dx7/DX7PolygonArray.h"

// over: EEE3DFarm::DrawPass2
// over: EEE3DFarm::Step
// Keep the native long result through the entire chain. Calling the
// qualified member here would enter our own override again.
extern "C" { typedef long (*farm_hook)(ee_farm_fx *); }
static farm_hook sFarmDraw, sFarmStep;
extern "C" int patch_farm_pass2(farm_hook hook) {
    sFarmDraw = hook;
    return hook != nullptr;
}
extern "C" int patch_farm_step(farm_hook hook) {
    sFarmStep = hook;
    return hook != nullptr;
}
extern "C" long (*sNext_farm_pass2)(EEE3DFarm*) __asm__(EE_MOD_DECORATED("?DrawPass2@EEE3DFarm@@UEAAJXZ$next", AGE_NEXT_farm_pass2));
extern "C" long (*sNext_farm_step)(EEE3DFarm*) __asm__(EE_MOD_DECORATED("?Step@EEE3DFarm@@UEAAJXZ$next", AGE_NEXT_farm_step));
long EEE3DFarm::DrawPass2() {
    return sFarmDraw ? sFarmDraw(layer::as<ee_farm_fx *>(this)) : sNext_farm_pass2(this);
}
long EEE3DFarm::Step() {
    return sFarmStep ? sFarmStep(layer::as<ee_farm_fx *>(this)) : sNext_farm_step(this);
}
extern "C" long native_farm_draw(ee_farm_fx *farm) {
    return sNext_farm_pass2(layer::obj<EEE3DFarm>(farm));
}
extern "C" long native_farm_step(ee_farm_fx *farm) {
    return sNext_farm_step(layer::obj<EEE3DFarm>(farm));
}

// Never retain host vector storage or infer a vertex stride.
extern "C" int native_farm_table(float *values) {
    const auto& points = EEE3DFarm::sCircle;
    if (!EEE3DFarm::sCircleBuilt || points.size() < 64) return 0;
    for (size_t i = 0; i < 64; ++i) {
        values[i * 2] = points[i].mX;
        values[i * 2 + 1] = points[i].mY;
    }
    return 1;
}
extern "C" int native_read_vertex(ee_vertices *va, uint32_t index, float *xyz) {
    auto *array = layer::obj<GEVertexArray>(va);
    if (!array || index >= array->GetSize()) return 0;
    GE3DPoint p;
    array->GetPoint(p, index);
    xyz[0] = p.GetX();
    xyz[1] = p.GetY();
    xyz[2] = p.GetZ();
    return 1;
}
extern "C" void native_write_vertex(ee_vertices *va, uint32_t index, float x, float y) {
    auto *array = layer::obj<GEVertexArray>(va);
    if (!array || index >= array->GetSize()) return;
    GE3DPoint p;
    array->GetPoint(p, index);
    p.SetX(x);
    p.SetY(y);
    array->SetPoint(p, index);
}
extern "C" uint16_t *polygons_get_indices(const ee_polygons *o) {
    auto *array = dynamic_cast<DX7PolygonArray *>(layer::obj<GEPolygonArray>(o));
    if (!array || array->mIndexCount / 3 < array->GetSize()) return nullptr;
    return array->mIndices;
}

// Validate all LOD-zero spans at host width before the C hull walk narrows
// their offsets. Borrow from this frame only, without assuming a vertex stride.
extern "C" ee_vertices *native_hull_vertices(ee_model *m, int frame, const uint16_t **indices) {
    auto *model = layer::obj<GEModel>(m);
    if (!model || frame < 0 || static_cast<unsigned long>(frame) >= model->mFrameCount ||
        !model->mVertexArrays || !model->mLODCount || !model->mPolygonArrays ||
        !model->mMaterials || model->mMaterialCount > INT32_MAX) return nullptr;
    auto *points = model->mVertexArrays[frame];
    auto *faces = model->mPolygonArrays[0];
    if (!points || points->GetType() || !faces) return nullptr;
    const auto vertices = points->GetSize(), triangles = faces->GetSize();
    if (vertices > UINT32_MAX || triangles > UINT32_MAX / 3) return nullptr;
    for (unsigned long i = 0; i < model->mMaterialCount; ++i) {
        auto *mat = model->mMaterials[i];
        if (!mat || !mat->mLODCount || !mat->mPolygonStartingIndices || !mat->mPolygonRangeLengths ||
            mat->mVertexStartingIndex > vertices || mat->mVertexRangeLength > vertices - mat->mVertexStartingIndex ||
            mat->mPolygonStartingIndices[0] > triangles ||
            mat->mPolygonRangeLengths[0] > triangles - mat->mPolygonStartingIndices[0]) return nullptr;
    }
    *indices = polygons_get_indices(layer::as<ee_polygons *>(faces));
    return *indices ? layer::as<ee_vertices *>(points) : nullptr;
}

enum gfx_kind : unsigned int;
extern "C" void *gfx_kind(enum gfx_kind kind) {
    return EEGraphicEffect::Get(static_cast<unsigned long>(kind));
}
extern "C" int sound_play_at(uint32_t index, const float *pos, float volume) {
    auto *manager = gSoundManager;
    auto *sample = EESoundObject::Get(index);
    if (!manager || !sample || !pos || !sample->mName.GetLength()) return 0;
    if (!sample->mMediaCount && sample->LoadMedia() != 0) return 0;
    if (sample->mIsLoading || UIsNone32(sample->GetSampleID())) return 0;
    GE3DPoint at(pos[0], pos[1], pos[2]);
    float audible = 0.0f, pan = 0.0f, pitch = 1.0f;
    EEComputeSoundParameters(sample->GetVolume() * volume, at, audible, pan, pitch, 4.0f);
    if (!(audible > 0.0f)) return 0;
    return manager->Play(sample->GetSampleID(), audible, pan, pitch, sample->GetLooping(), nullptr) != static_cast<unsigned long>(-1);
}
