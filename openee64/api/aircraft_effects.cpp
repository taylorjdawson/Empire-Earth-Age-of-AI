// The four Step2 sites share the wreck policy but have separate next handlers.
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "ee/EEAircraftEffects.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEAirplaneCrashEffect
extern "C" decltype(&EEAirplaneCrashEffect) sNext_air_crash_effect
    __asm__(EE_MOD_DECORATED("?EEAirplaneCrashEffect@@YAJPEAVEEEffectManager@@PEAVEEUnit@@PEAVEEGraphicEffect@@@Z$next", AGE_NEXT_air_crash_effect));
// over: EEHelicopterCrashEffect
extern "C" decltype(&EEHelicopterCrashEffect) sNext_heli_crash_effect
    __asm__(EE_MOD_DECORATED("?EEHelicopterCrashEffect@@YAJPEAVEEEffectManager@@PEAVEEUnit@@PEAVEEGraphicEffect@@@Z$next", AGE_NEXT_heli_crash_effect));
// over: EEAirplaneCrashSplash
extern "C" decltype(&EEAirplaneCrashSplash) sNext_air_crash_splash
    __asm__(EE_MOD_DECORATED("?EEAirplaneCrashSplash@@YAJPEAVEEEffectManager@@AEAVGE3DPoint@@PEAVEEGraphicEffect@@@Z$next", AGE_NEXT_air_crash_splash));
// over: EEHelicopterCrashSplash
extern "C" decltype(&EEHelicopterCrashSplash) sNext_heli_crash_splash
    __asm__(EE_MOD_DECORATED("?EEHelicopterCrashSplash@@YAJPEAVEEEffectManager@@AEAVGE3DPoint@@PEAVEEGraphicEffect@@@Z$next", AGE_NEXT_heli_crash_splash));

// Match the C installer declarations. A nonzero decision means the mod supplies
// the effect. The callback borrows the arguments only for this decision.
extern "C" {
typedef int (*SuppressCrash)(ee_effect_mgr*, ee_unit*, void*, int*, int, int, int);
typedef int (*SuppressSplash)(ee_effect_mgr*, float*, void*, int*);
}
static SuppressCrash sAirplaneCrashEffect, sHelicopterCrashEffect;
static SuppressSplash sAirplaneCrashSplash, sHelicopterCrashSplash;

static bool suppressCrash(SuppressCrash hook, EEEffectManager* manager, EEUnit* unit, EEGraphicEffect* effect)
{
    return hook && hook(layer::as<ee_effect_mgr*>(manager), layer::as<ee_unit*>(unit), effect, nullptr, 0, 0, 0);
}

static bool suppressSplash(SuppressSplash hook, EEEffectManager* manager, const GE3DPoint& point, EEGraphicEffect* effect)
{
    if (!hook) return false;
    float xyz[] = {point.GetX(), point.GetY(), point.GetZ()};
    return hook(layer::as<ee_effect_mgr*>(manager), xyz, effect, nullptr);
}

extern "C" int patch_air_crash_effect(SuppressCrash hook)
{
    sAirplaneCrashEffect = hook;
    return hook != nullptr;
}

long EEAirplaneCrashEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect)
{
    if (suppressCrash(sAirplaneCrashEffect, inManager, inUnit, inEffect)) return 0;
    return sNext_air_crash_effect(inManager, inUnit, inEffect);
}

extern "C" int patch_heli_crash_effect(SuppressCrash hook)
{
    sHelicopterCrashEffect = hook;
    return hook != nullptr;
}

long EEHelicopterCrashEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect)
{
    if (suppressCrash(sHelicopterCrashEffect, inManager, inUnit, inEffect)) return 0;
    return sNext_heli_crash_effect(inManager, inUnit, inEffect);
}

extern "C" int patch_air_crash_splash(SuppressSplash hook)
{
    sAirplaneCrashSplash = hook;
    return hook != nullptr;
}

long EEAirplaneCrashSplash(EEEffectManager* inManager, GE3DPoint& inPoint, EEGraphicEffect* inEffect)
{
    if (suppressSplash(sAirplaneCrashSplash, inManager, inPoint, inEffect)) return 0;
    return sNext_air_crash_splash(inManager, inPoint, inEffect);
}

extern "C" int patch_heli_crash_splash(SuppressSplash hook)
{
    sHelicopterCrashSplash = hook;
    return hook != nullptr;
}

long EEHelicopterCrashSplash(EEEffectManager* inManager, GE3DPoint& inPoint, EEGraphicEffect* inEffect)
{
    if (suppressSplash(sHelicopterCrashSplash, inManager, inPoint, inEffect)) return 0;
    return sNext_heli_crash_splash(inManager, inPoint, inEffect);
}
