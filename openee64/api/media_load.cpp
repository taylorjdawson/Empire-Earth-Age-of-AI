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
#include "ee/EEMediaModel.h"
#include <atomic>

// over: EEGraphicObject::AcquireMediaModel
extern "C" GEModel *(*sNext_media_model)(EEGraphicObject *, const EEMediaModel&) __asm__(EE_MOD_DECORATED("?AcquireMediaModel@EEGraphicObject@@QEAAPEAVGEModel@@AEBUEEMediaModel@@@Z$next", AGE_NEXT_media_model));

extern "C" { typedef int (*wall_prepare)(ee_rasterizer *, ee_model *); }
static std::atomic<wall_prepare> prepareWall{nullptr};

extern "C" int patch_media_load(wall_prepare prepare)
{
    prepareWall.store(prepare);
    return prepare != nullptr;
}

// Only the game thread reads the unit database, after type resolution.
// Snapshot numeric media IDs, never player, model or graphic addresses.
// The loader can decline during a refresh and never waits on game code.
struct WallCatalog {
    long ids[16];
    unsigned count, parts;
};
static WallCatalog catalog{};
static std::atomic_flag editing = ATOMIC_FLAG_INIT;

extern "C" void native_wall_catalog(const int *types, unsigned count, unsigned part_mask)
{
    WallCatalog next{};
    next.parts = part_mask;
    if (types && gUnitClassTable && count <= sizeof(next.ids) / sizeof(*next.ids)) {
        for (unsigned i = 0; i < count; ++i) {
            if (types[i] < 0 || static_cast<unsigned long>(types[i]) >= gUnitClassTableSize) continue;
            auto *unit = gUnitClassTable[types[i]];
            auto *graphic = unit ? unit->mModel : nullptr;
            if (graphic && graphic->mMediaIndex > 0) next.ids[next.count++] = graphic->mMediaIndex;
        }
    }
    while (editing.test_and_set(std::memory_order_acquire)) {}
    catalog = next;
    editing.clear(std::memory_order_release);
}

static bool wallPart(const EEGraphicObject *owner, unsigned long part)
{
    if (part > EEMediaModel::kRoot || editing.test_and_set(std::memory_order_acquire)) return false;
    const auto snapshot = catalog;
    editing.clear(std::memory_order_release);
    for (unsigned i = 0; i < snapshot.count; ++i) {
        if (snapshot.ids[i] != owner->mMediaIndex) continue;
        if (part < EEMediaModel::kRoot) return (snapshot.parts & (1u << part)) != 0;
        // Unnamed slots alias the root. A named slot gets its own request.
        for (unsigned p = 0; p < EEMediaModel::kRoot; ++p)
            if ((snapshot.parts & (1u << p)) && (!owner->mModelNames[p] || !owner->mModelNames[p]->GetLength()))
                return true;
        break;
    }
    return false;
}

struct WallPreparation {
    GERasterizer *rasterizer;
    wall_prepare prepare;
};

static bool preparePrivate(GEModel *model, void *context)
{
    auto *work = static_cast<WallPreparation *>(context);
    auto *ras = GERasterizer::GetActiveRasterizer();
    if (!ras || work->rasterizer != ras || !model || model->GetReferenceCount() != 1 || !model->mMaterials || model->mMaterialCount > 256)
        return false;
    for (unsigned long i = 0; i < model->mMaterialCount; ++i) {
        auto *material = model->mMaterials[i];
        if (!material || material->GetReferenceCount() != 1) return false;
        for (unsigned long j = 0; j < i; ++j)
            if (material == model->mMaterials[j]) return false;
    }
    return work->prepare(layer::as<ee_rasterizer *>(ras), layer::as<ee_model *>(model)) > 0;
}

GEModel* EEGraphicObject::AcquireMediaModel(const EEMediaModel& inRequest)
{
    const auto prepare = prepareWall.load();
    if (!prepare || inRequest.mPrepare || !wallPart(this, inRequest.mPart))
        return sNext_media_model(this, inRequest);
    WallPreparation work{GERasterizer::GetActiveRasterizer(), prepare};
    if (!work.rasterizer) return sNext_media_model(this, inRequest);
    auto request = inRequest;
    request.mPrepare = preparePrivate;
    request.mContext = &work;
    return sNext_media_model(this, request);
}
