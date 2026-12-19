// Exercise the C installer and C++ override in the engine fixture's actual arm64 slot.
#include "model.inc"
#include "symbols.inc"

extern "C" int install_guard(void);
extern "C" int warning_count(void);
extern int runSteps();
using Lookup = EETagPointList* (EEGraphicObject*, unsigned long, long);
extern Lookup EEGetDamageTagPoints;
extern "C" Lookup* slot __asm__("_" DAMAGE_NAME "$slot");
extern "C" Lookup original __asm__("_" DAMAGE_NAME "$base");

// Only the mod's definition is renamed so both definitions fit in this executable.
#define EEGetDamageTagPoints overridden
#include "adapter.inc"
#undef EEGetDamageTagPoints

static int forwarded;
static EETagPointList* next(EEGraphicObject* graphic, unsigned long part, long kind)
{
    ++forwarded;
    return original(graphic, part, kind);
}
decltype(sNext_damage_points) sNext_damage_points = next;
static void other() { assert(false); }

int main()
{
    assert(slot == original);
    slot = overridden;
    assert(!EEGetDamageTagPoints(nullptr, ULONG_MAX, LONG_MIN) && forwarded == 1);
    assert(!patch_damage_points(nullptr));
    assert(install_guard() && install_guard() && !patch_damage_points(other));
    EEGraphicObject graphic;
    GEModel model;
    graphic.mModels[13] = &model;
    constexpr long kind = (1L << 34) + 1;
    EETagPointList tags{0};
    Lists entries{{&model, &tags}};
    graphic.mTagPointMaps[kind] = &entries;
    graphic.mTagPointMaps[7] = nullptr;
    assert(EEGetDamageTagPoints(&graphic, 13, kind) == &tags);
    assert(!EEGetDamageTagPoints(&graphic, 13, 1)); // ordinary absent kind
    assert(forwarded == 3 && !warning_count());
    assert(!EEGetDamageTagPoints(nullptr, 0, kind));
    assert(!EEGetDamageTagPoints(&graphic, 13, 7));
    assert(!EEGetDamageTagPoints(&graphic, ULONG_MAX, kind));
    assert(!EEGetDamageTagPoints(&graphic, 1, kind));
    assert(forwarded == 3 && warning_count() == 1);
    assert(graphic.mTagPointMaps.size() == 2 && entries.at(&model) == &tags);
    assert(!runSteps()); // both real Step implementations, including media release
    assert(forwarded > 3 && warning_count() == 1);
    slot = original;
    assert(EEGetDamageTagPoints(&graphic, 13, kind) == &tags);
}
