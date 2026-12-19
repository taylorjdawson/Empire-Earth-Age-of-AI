// The stock tick and Kill own everything except the two calls here.
#include <windows.h>
#include <memory>
#include <new>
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
#include "ee/EmpireEarth.h"
#include "ee/EEUnit.h"
#include "ee/EEEffectManager.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"
#include "api/effect_lifetime.h"

// over: EEEffectManager::Update
extern "C" void (*sNext_effects_step)(EEEffectManager*)
    __asm__(EE_MOD_DECORATED("?Update@EEEffectManager@@QEAAXXZ$next", AGE_NEXT_effects_step));
// over: EECreateUnitDeathEffect
extern "C" void (*sNext_unit_remove_effect)(EEEffectManager*, EEUnit*, EEGraphicEffect*)
    __asm__(EE_MOD_DECORATED("?EECreateUnitDeathEffect@@YAXPEAVEEEffectManager@@PEAVEEUnit@@PEAVEEGraphicEffect@@@Z$next", AGE_NEXT_unit_remove_effect));

namespace {
using Step = void (*)(ee_effect_mgr*);
using SuppressDeath = int (*)(ee_effect_mgr*, ee_unit*, void*, int*, int, int, int);
Step step;
SuppressDeath suppressDeath;

struct Pose {
    EEComplexUnit* unit;
    float rows[3][4];
};

// The manager can drop the last effect referring to a unit, including during DestroyQueued.
// Keep the actual unit alive through restoration. A new lookup might find a replacement.
struct EffectStep {
    static thread_local EffectStep* current;
    EffectStep* outer = current;
    std::unique_ptr<Pose[]> poses;
    unsigned count = 0, capacity = 0;

    EffectStep() { current = this; }
    ~EffectStep() {
        current = outer;
        // Duplicate poses unwind in reverse. Restore every matrix before any finalizer runs.
        for (unsigned i = count; i; --i) {
            Pose& p = poses[i - 1];
            std::memcpy(p.unit->mPhysicalModel.mLocation.mMatrix, p.rows, sizeof p.rows);
        }
        while (count) poses[--count].unit->Dereference();
    }
};
thread_local EffectStep* EffectStep::current;
}

extern "C" int native_effect_pose(ee_unit *unit, unsigned room, const float pose[12])
{
    auto* frame = EffectStep::current;
    if (!frame || !unit || !room) return 0;
    auto* cu = layer::obj<EEUnit>(unit)->GetComplexUnit();
    if (!cu || !cu->GetReferenceCount()) return 0;
    if (!frame->capacity) {
        frame->capacity = room;
        frame->poses.reset(new (std::nothrow) Pose[room]);
    }
    if (!frame->poses || frame->count == frame->capacity) return 0;
    auto& matrix = cu->mPhysicalModel.mLocation.mMatrix;
    auto& saved = frame->poses[frame->count++];
    static_assert(sizeof matrix == 4 * sizeof saved.rows[0]);
    cu->Reference();
    saved.unit = cu;
    std::memcpy(saved.rows, matrix, sizeof saved.rows);
    std::memcpy(matrix, pose, sizeof saved.rows);
    return 1;
}

extern "C" int patch_effects_step(Step hook)
{
    step = hook;
    return hook != nullptr;
}

void EEEffectManager::Update()
{
    if (!step) return sNext_effects_step(this);
    EffectStep frame;
    step(layer::as<ee_effect_mgr*>(this));
}

extern "C" void effect_mgr_step(ee_effect_mgr *manager)
{
    sNext_effects_step(layer::obj<EEEffectManager>(manager));
}

extern "C" int patch_unit_remove_effect(SuppressDeath hook)
{
    suppressDeath = hook;
    return hook != nullptr;
}

void EECreateUnitDeathEffect(EEEffectManager* manager, EEUnit* unit, EEGraphicEffect* effect)
{
    if (suppressDeath && suppressDeath(layer::as<ee_effect_mgr*>(manager), layer::as<ee_unit*>(unit),
                                       effect, nullptr, 0, 0, 0)) return;
    sNext_unit_remove_effect(manager, unit, effect);
}
