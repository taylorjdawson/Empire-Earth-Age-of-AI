// Exercise the real adapters, next bodies, factory dispatch and manager list on synthetic effects.
#include <cassert>
#include <cstdio>
#include <map>
#include <vector>
#define LLE_API
#include "lle/UReferenceCounter.h"
#include "ee/EEModOverride.h"
#include "ee/EEAircraftEffects.h"
#include "api/layer.h"

extern "C" {
#define __thiscall
#include "declarations.inc"
int install_aircraft();
int retail_forwards(int, int);
}
class GE3DPoint {
public:
    float mX, mY, mZ;
    float GetX() const { return mX; }
    float GetY() const { return mY; }
    float GetZ() const { return mZ; }
};
class EEUnit : public UReferenceCounter {};
class EEGraphicEffect {
public:
    int mDetailLevel, mKind;
};
struct EEEffectHandle { unsigned long mValue; };
static int made, destroyed, setups;
static long result;
static EEUnit aircraft;
static GE3DPoint point{8.5f, -3.25f, 0.0f};
static EEGraphicEffect graphic{1, 1};
struct EEEffect : UReferenceCounter {
    EEEffectHandle mHandle{};
    EEEffect *mNext{}, *mPrevious{};
    EEEffect() { ++made; }
    ~EEEffect() override { ++destroyed; }
    long SetUp() { ++setups; return result; }
    void Release() { Dereference(); }
};
class EEEffectManager {
public:
    EEEffect* mEffects{};
    std::map<unsigned long, EEEffect*> mEffectsByHandle;
    void AddEffect(EEEffect*, bool);
    void RemoveEffect(EEEffect*);
    void ClearEffects();
    long CreateUnitEffect(EEUnit*, EEGraphicEffect*, EEEffectHandle*, bool, long, long);
    long CreatePlacedEffect(GE3DPoint&, EEGraphicEffect*, EEEffectHandle*);
} manager;
static unsigned long sEffectManagerHandle = 1UL << 35;
static int gEffectDetail = 1;
static EEEffect* unitEffect(EEUnit* u, EEGraphicEffect* effect, bool keep, long tag, long goal, long& status) {
    assert(u == &aircraft && effect == &graphic && !keep && !tag && !goal && status == 0);
    return new EEEffect;
}
static EEEffect* placedEffect(GE3DPoint& p, EEGraphicEffect* effect) {
    assert(&p == &point && effect == &graphic);
    return new EEEffect;
}
using EEUnitEffectFunction = decltype(&unitEffect);
using EEPlacedEffectFunction = decltype(&placedEffect);
struct { EEUnitEffectFunction Find(int kind) { return kind == 1 ? unitEffect : nullptr; } } gUnitEffectClasses;
struct { EEPlacedEffectFunction Find(int kind) { return kind == 1 ? placedEffect : nullptr; } } gPlacedEffectClasses;
#include "stock.inc"
#include "adapters.inc"

// A distinct next function per label catches cross-wiring even when stock bodies are identical.
static int site, calls;
static void next(int expected, EEEffectManager* m) {
    assert(site == expected && m == &manager);
    ++calls;
}
decltype(sNext_air_crash_effect) sNext_air_crash_effect = [](EEEffectManager* m, EEUnit* u, EEGraphicEffect* e) {
    next(0, m);
    return stockEEAirplaneCrashEffect(m, u, e);
};
decltype(sNext_heli_crash_effect) sNext_heli_crash_effect = [](EEEffectManager* m, EEUnit* u, EEGraphicEffect* e) {
    next(1, m);
    return stockEEHelicopterCrashEffect(m, u, e);
};
decltype(sNext_air_crash_splash) sNext_air_crash_splash = [](EEEffectManager* m, GE3DPoint& p, EEGraphicEffect* e) {
    next(2, m);
    return stockEEAirplaneCrashSplash(m, p, e);
};
decltype(sNext_heli_crash_splash) sNext_heli_crash_splash = [](EEEffectManager* m, GE3DPoint& p, EEGraphicEffect* e) {
    next(3, m);
    return stockEEHelicopterCrashSplash(m, p, e);
};

static void check(int suppressMask) {
    const auto before = sEffectManagerHandle;
    const int start = made;
    int count = 0;
    for (site = 0; site < 4; ++site) {
        const bool forward = !(suppressMask & (1 << site));
        const bool create = forward && graphic.mKind == 1 && graphic.mDetailLevel <= gEffectDetail;
        const long expected = create ? result : forward && graphic.mKind != 1 ? 10 : 0;
        calls = 0;
        long status;
        switch (site) {
        case 0: status = EEAirplaneCrashEffect(&manager, &aircraft, &graphic); break;
        case 1: status = EEHelicopterCrashEffect(&manager, &aircraft, &graphic); break;
        case 2: status = EEAirplaneCrashSplash(&manager, point, &graphic); break;
        default: status = EEHelicopterCrashSplash(&manager, point, &graphic); break;
        }
        count += create;
        assert(calls == forward && status == expected);
        assert(aircraft.GetReferenceCount() == 1 && point.mX == 8.5f && point.mY == -3.25f && point.mZ == 0);
        assert(made == start + count && setups == made && sEffectManagerHandle == before + count);
        assert(manager.mEffectsByHandle.size() == count);
        if (create) {
            assert(manager.mEffectsByHandle.at(sEffectManagerHandle) == manager.mEffects);
            assert(manager.mEffects->GetReferenceCount() == 2);
        }
    }
    manager.ClearEffects();
    assert(!manager.mEffects && manager.mEffectsByHandle.empty() && destroyed == made);
}

static int decisions;
static int crash(ee_effect_mgr* m, ee_unit* u, void* e, int* handle, int keep, int tag, int goal) {
    assert(layer::obj<EEEffectManager>(m) == &manager && layer::obj<EEUnit>(u) == &aircraft);
    assert(e == &graphic && !handle && !keep && !tag && !goal);
    ++decisions;
    return 1;
}
static int splash(ee_effect_mgr* m, float* p, void* e, int* handle) {
    assert(layer::obj<EEEffectManager>(m) == &manager && e == &graphic && !handle);
    assert(p[0] == point.mX && p[1] == point.mY && p[2] == point.mZ);
    p[0] = 90;  // decision buffer is separate from the physics position
    ++decisions;
    return 1;
}

int main() {
    result = 1L << 36;
    check(0);
    assert(patch_air_crash_effect(crash));
    check(1);
    assert(patch_heli_crash_splash(splash));
    check(9);
    assert(patch_heli_crash_effect(crash));
    check(11);
    assert(patch_air_crash_splash(splash));
    check(15);
    assert(decisions == 10);
    assert(install_aircraft());
    for (int mask = 0; mask < 8; ++mask)
        for (int fill = 0; fill <= 3; ++fill)
            check(retail_forwards(mask, fill) ? 0 : 15);
    result = 0;
    graphic.mKind = 0;
    check(0);
    graphic = {2, 1};
    check(0);
    graphic = {1, 1};
    check(0);
    assert(install_aircraft() && !retail_forwards(7, 2));
    check(15);
    assert(!patch_air_crash_effect(nullptr) && !patch_heli_crash_effect(nullptr));
    assert(!patch_air_crash_splash(nullptr) && !patch_heli_crash_splash(nullptr));
    check(0);
    std::printf("PASS 32 retail decisions per site, independent chains, %d effects released\n", destroyed);
}
