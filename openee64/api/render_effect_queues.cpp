// Ownership of the collector's two optional copies of the five effect
// passes. See docs/handoffs/a2-render-fill.md. No world lock is taken in
// the mod. The host supplies the read lock on release and the producer
// must have the write lock before building.
#include <windows.h>
#include <new>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "ee/EEEffect.h"
#include "ee/EERenderObject.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEReleaseSceneEffects
extern "C" { typedef void (*release_copies)(void); }
static release_copies sCleanup;
extern "C" int patch_scene_effects(release_copies cleanup) {
    sCleanup = cleanup;
    return cleanup != nullptr;
}
extern "C" void (*sNext_scene_effects)(void) __asm__(EE_MOD_DECORATED("?EEReleaseSceneEffects@@YAXXZ$next", AGE_NEXT_scene_effects));
void EEReleaseSceneEffects() {
    if (sCleanup) sCleanup();
    sNext_scene_effects();
}

// Only the C++ owner constructs, moves or destroys maps and deques.
// C holds opaque handles and state under the collector lock.
static constexpr size_t passes = sizeof gEffectQueues / sizeof *gEffectQueues;
static_assert(passes == 5);
extern "C" int native_create_queues(uint8_t **pending, uint8_t **retired) {
    auto *storage = new (std::nothrow) EEEffectQueue[passes * 2];
    if (!storage) return 0;
    *pending = layer::as<uint8_t *>(storage);
    *retired = layer::as<uint8_t *>(storage + passes);
    return 1;
}
extern "C" uint8_t *native_live_queues(void) {
    return layer::as<uint8_t *>(&gEffectQueues[0]);
}
extern "C" void native_rotate_queues(uint8_t *pending, uint8_t *retired) {
    auto *next = layer::obj<EEEffectQueue>(pending);
    auto *previous = layer::obj<EEEffectQueue>(retired);
    for (size_t i = 0; i < passes; ++i) {
        previous[i].swap(gEffectQueues[i]);
        gEffectQueues[i].swap(next[i]);
    }
}
extern "C" void native_empty_queues(uint8_t *handle, int release) {
    auto *queues = layer::obj<EEEffectQueue>(handle);
    for (size_t i = 0; i < passes; ++i) {
        if (release) {
            for (auto& entry : queues[i])
                for (EEEffect *effect : entry.second) effect->Release();
        }
        queues[i].clear();
    }
}
extern "C" void native_destroy_queues(uint8_t *pending, int release) {
    if (!pending) return;
    auto *storage = layer::obj<EEEffectQueue>(pending);
    native_empty_queues(layer::as<uint8_t *>(storage + passes), release);
    native_empty_queues(pending, release);
    delete[] storage;
}
extern "C" void native_visit_queues(uint8_t *handle, int (*visit)(void *, int, uintptr_t, void *), void *context) {
    const auto *queues = layer::obj<EEEffectQueue>(handle);
    for (size_t i = 0; i < passes; ++i)
        for (const auto& entry : queues[i])
            for (EEEffect *effect : entry.second)
                if (!visit(context, int(i), reinterpret_cast<uintptr_t>(entry.first), effect)) return;
}
extern "C" int native_queue_effect(void *object, uint8_t *pending) {
    auto *effect = layer::obj<EEEffect>(object);
    effect->PrepareQueue();
    if (effect->Queue(layer::obj<EEEffectQueue>(pending)) != 0) return 0;
    effect->Reference();
    return 1;
}
