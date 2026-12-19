// Part angles are copied by value. The graphics keep their models alive
// through draw and release. No retail vector or sub-object address crosses C.
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GE3DLine.h"
class GEViewport;
#include "lle/GEPhysicalModel.h"
#include "ee/EEUnit.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEWheel.h"
#include "ee/EERenderLists.h"
#include "api/layer.h"

// Turrets use the source graphic at fill time. Orbitals and wheels come
// from the complex unit's per-instance state captured under the read lock.
template<class T>
static int copy_turn(T *const *parts, unsigned long n, uint32_t index, uint32_t *bits, ee_model **model) {
    if (!parts || index >= n || !parts[index]) return 0;
    const auto& part = *parts[index];
    static_assert(sizeof part.mAngle == sizeof *bits);
    std::memcpy(bits, &part.mAngle, sizeof *bits);
    *model = layer::as<ee_model *>(part.mModel);
    return 1;
}
extern "C" int native_turn_counts(const ee_unit *cu, uint32_t *a, uint32_t *b) {
    const auto& unit = *layer::obj<EEComplexUnit>(cu);
    if (unit.mNumOrbitals > UINT32_MAX || unit.mNumWheels > UINT32_MAX ||
        (unit.mNumOrbitals && !unit.mOrbitals) || (unit.mNumWheels && !unit.mWheels)) return 0;
    *a = unit.mNumOrbitals;
    *b = unit.mNumWheels;
    return 1;
}
extern "C" int native_copy_turn(const ee_unit *cu, int wheel, uint32_t i, uint32_t *bits, ee_model **model) {
    const auto& unit = *layer::obj<EEComplexUnit>(cu);
    if (wheel) return copy_turn(unit.mWheels, unit.mNumWheels, i, bits, model);
    return copy_turn(unit.mOrbitals, unit.mNumOrbitals, i, bits, model);
}
extern "C" void native_resize_parts(void *record, uint32_t turrets, uint32_t orbitals, uint32_t wheels) {
    auto& r = *layer::obj<EERenderUnit>(record);
    r.mTurretAngles.resize(turrets);
    r.mTurretModels.resize(turrets);
    r.mOrbitalAngles.resize(orbitals);
    r.mOrbitalModels.resize(orbitals);
    r.mWheelAngles.resize(wheels);
    r.mWheelModels.resize(wheels);
}
extern "C" void native_write_part(void *record, int kind, uint32_t i, uint32_t bits, ee_model *model) {
    auto& r = *layer::obj<EERenderUnit>(record);
    auto& angles = kind == 0 ? r.mTurretAngles : kind == 1 ? r.mOrbitalAngles : r.mWheelAngles;
    auto& models = kind == 0 ? r.mTurretModels : kind == 1 ? r.mOrbitalModels : r.mWheelModels;
    if (i >= angles.size() || i >= models.size()) return;
    std::memcpy(&angles[i], &bits, sizeof bits);
    if (kind == 0) {
        auto *source = r.mSource;
        models[i] = source && i < source->mTurretParts.size() && source->mTurretParts[i]
            ? source->mTurretParts[i]->mModel : nullptr;
    } else models[i] = layer::obj<GEModel>(model);
}
extern "C" float *native_part_angles(void *record, int kind, uint32_t required) {
    auto& r = *layer::obj<EERenderUnit>(record);
    auto& angles = kind == 0 ? r.mTurretAngles : kind == 1 ? r.mOrbitalAngles : r.mWheelAngles;
    return required && required <= angles.size() ? angles.data() : nullptr;
}
