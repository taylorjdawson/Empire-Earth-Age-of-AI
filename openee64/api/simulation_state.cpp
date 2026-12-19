// Typed shot and reload entry points, synchronized option lists and presentation text.
#include <windows.h>
#include <climits>
#include <string>
#include <vector>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DPoint.h"
#include "lle/UWideString.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPhysics.h"
#include "ee/EEModManager.h"
#include "ee/EEModNative.h"
#include "ee/EEModOverride.h"
#include "ee/EEModMapSizes.h"
#include "api/layer.h"

namespace layer {
extern const EEModHost* gModHost;
extern const EEMod* gMod;
}

// over: EEFindShotLocation
// over: EEFindMissileLocation
// Location and pointer outputs belong to the host. The C callback uses three floats and one opaque unit.
extern "C" { typedef void (*aim_hook)(ee_unit*, ee_unit**, float*, void*); }
using AimNext = void (*)(EEComplexUnit*, EEUnit**, GE3DPoint*, EEUnit*);
static aim_hook sShot, sMissile;
static thread_local AimNext tAim;
extern "C" AimNext sNext_shot
    __asm__(EE_MOD_DECORATED("?EEFindShotLocation@@YAXPEAVEEComplexUnit@@PEAPEAVEEUnit@@PEAVGE3DPoint@@PEAV2@@Z$next", AGE_NEXT_shot));
extern "C" AimNext sNext_missile
    __asm__(EE_MOD_DECORATED("?EEFindMissileLocation@@YAXPEAVEEComplexUnit@@PEAPEAVEEUnit@@PEAVGE3DPoint@@PEAV2@@Z$next", AGE_NEXT_missile));
extern "C" int patch_aim(aim_hook hook) { sShot = hook; return hook != nullptr; }
extern "C" int patch_missile_aim(aim_hook hook) { sMissile = hook; return hook != nullptr; }
extern "C" void unit_aim(ee_unit* unit, ee_unit** target, float* point, void* preferred)
{
    GE3DPoint location;
    EEUnit* result = nullptr;
    AimNext next = tAim ? tAim : EEFindDropLocation;
    next(layer::obj<EEComplexUnit>(unit), &result, &location, layer::obj<EEUnit>(preferred));
    *target = layer::as<ee_unit*>(result);
    point[0] = location.GetX();
    point[1] = location.GetY();
    point[2] = location.GetZ();
}
static void aimAt(aim_hook hook, AimNext next, EEComplexUnit* unit, EEUnit** target, GE3DPoint* point, EEUnit* preferred)
{
    if (!hook) return next(unit, target, point, preferred);
    AimNext outer = tAim;
    tAim = next;
    ee_unit* result = nullptr;
    float xyz[3];
    hook(layer::as<ee_unit*>(unit), &result, xyz, preferred);
    tAim = outer;
    *target = layer::obj<EEUnit>(result);
    point->SetX(xyz[0]);
    point->SetY(xyz[1]);
    point->SetZ(xyz[2]);
}
void EEFindShotLocation(EEComplexUnit* unit, EEUnit** target, GE3DPoint* point, EEUnit* preferred)
{
    aimAt(sShot, sNext_shot, unit, target, point, preferred);
}
void EEFindMissileLocation(EEComplexUnit* unit, EEUnit** target, GE3DPoint* point, EEUnit* preferred)
{
    aimAt(sMissile, sNext_missile, unit, target, point, preferred);
}

// over: EEComplexUnit::StartReloadTimer
// Both editions use this method at the two attack goals and twice in FireShot. Same-edition settings
// pass through, including AoC's table-driven draw and rounding. Forced AoC uses reload.c's float and truncation.
extern "C" { typedef long (*reload_hook)(long); }
static reload_hook sReload;
extern "C" void native_reload(reload_hook hook) { sReload = hook; }
extern "C" void (*sNext_reload)(EEComplexUnit*, long)
    __asm__(EE_MOD_DECORATED("?StartReloadTimer@EEComplexUnit@@QEAAXJ@Z$next", AGE_NEXT_reload));
void EEComplexUnit::StartReloadTimer(long inReloadTime)
{
    if (!sReload) return sNext_reload(this, inReloadTime);
    SetReloadTimer(sReload(inReloadTime));
}
extern "C" void unit_reload_wait(ee_unit* unit, int reload)
{
    layer::obj<EEComplexUnit>(unit)->StartReloadTimer(reload);
}

// over: EEGroupMarkerLimitReached
static bool sAllMarkers;
static bool showMarker(EEComplexUnit*, long command, bool shown)
{
    return (command >= 0 && command <= 3) || shown;
}
extern "C" int patch_order_marks_all(void)
{
    if (!sAllMarkers && layer::gModHost && layer::gMod)
        sAllMarkers = layer::gModHost->mOn(*layer::gMod, "command_marker", reinterpret_cast<EEModFunction>(showMarker));
    return sAllMarkers;
}
extern "C" bool (*sNext_marker_cap)(long)
    __asm__(EE_MOD_DECORATED("?EEGroupMarkerLimitReached@@YA_NJ@Z$next", AGE_NEXT_marker_cap));
bool EEGroupMarkerLimitReached(long inCount)
{
    return !sAllMarkers && sNext_marker_cap(inCount);
}

// Enumeration, index lookup and selection in the native lobby all use the same ordered choice list.
extern "C" { typedef int (*limit_next)(int); }
static limit_next sLimitNext;
static long limitStep(long limit, long step)
{
    if (!sLimitNext || limit < 0 || limit > INT_MAX - 500) return step;
    int next = sLimitNext(static_cast<int>(limit));
    return next > limit ? next - limit : step;
}
extern "C" int native_limit_steps(limit_next next)
{
    if (!next || !layer::gModHost || !layer::gMod) return 0;
    if (!layer::gModHost->mOn(*layer::gMod, "unit_limit_step", reinterpret_cast<EEModFunction>(limitStep))) return 0;
    sLimitNext = next;
    return 1;
}

struct MapText {
    std::string key, word;
};
static std::vector<MapText> sRegisteredSizes;
extern "C" int native_map_size(const char* name, const char* word, int side)
{
    if (!layer::gModHost || !layer::gMod || !word || !name) return 0;
    MapText text{std::string("ageofai_") + word, word};
    if (!layer::gModHost->mAddMapSize(*layer::gMod, name, text.key.c_str(), side, side)) return 0;
    sRegisteredSizes.push_back(text);
    return 1;
}

// over: EEUseGiganticPathSectors
// Use Gigantic's sector and region sizes on wider maps only once the extended sizes are active.
// Pass the clamped side through the chain so other simulation mods still see the size class.
extern "C" bool (*sNext_sector_choice)(long)
    __asm__(EE_MOD_DECORATED("?EEUseGiganticPathSectors@@YA_NJ@Z$next", AGE_NEXT_sector_choice));
bool EEUseGiganticPathSectors(long inSide)
{
    if (!sRegisteredSizes.empty() && inSide > 220) inSide = 220;
    return sNext_sector_choice(inSide);
}

extern "C" int native_map_tiles(int scale)
{
    if (scale < 0) return 0;
    EEGameOptions options;
    options.mMapSize = static_cast<unsigned long>(scale);
    long width = 0, height = 0;
    options.GetMapDimensions(width, height);
    return static_cast<int>(width + height);
}

// over: EEModGetText
// Ask the mod only for its registered text IDs. A miss follows the original mod, install and resource fallback.
extern "C" { typedef const char* (*text_lookup)(const char*); }
static text_lookup sLookup;
extern "C" void native_game_strings(text_lookup lookup) { sLookup = lookup; }
extern "C" bool (*sNext_game_text)(long, UWideString&)
    __asm__(EE_MOD_DECORATED("?EEModGetText@@YA_NJAEAVUWideString@@@Z$next", AGE_NEXT_game_text));
bool EEModGetText(long inID, UWideString& outString)
{
    // mFindString can change after a script reload. A failed lookup (-1) must never match an invalid ID.
    if (sLookup && layer::gModHost && inID >= 0 && inID <= 0xffff) {
        for (const auto& text : sRegisteredSizes) {
            if (layer::gModHost->mFindString(text.key.c_str()) != inID) continue;
            if (const char* value = sLookup(text.word.c_str())) {
                outString = value;
                return true;
            }
            break;
        }
    }
    return sNext_game_text(inID, outString);
}
