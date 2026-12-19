// Exercise the pinned host's angle comparator and tag lookup without installing either hook.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <map>
#include "UMTables.h"
#include "api/layer.h"

struct EEUnit {
    int x, y;
    int GetTileX() const { return x; }
    int GetTileY() const { return y; }
};
struct EEUUAngleLess {
    EEUnit* mUnit;
    bool operator()(EEUnit*, EEUnit*) const;
};
struct GEModel {};
struct EETagPointList {};
struct EEGraphicObject {
    GEModel* mModels[14]{};
    std::map<long, std::map<const GEModel*, EETagPointList*>*> mTagPointMaps;
    EETagPointList* GetTagPoints(unsigned long, long);
};
#include "lookups.inc"
extern "C" void hook_range_sort(void**, void**, ee_unit*);
extern "C" void range_sort(void**, void**, ee_unit*) { assert(false); }

int main()
{
    EEUnit origin{10, 10}, attackers[17]{};
    EEUUAngleLess less{&origin};
    void *actual[17], *expected[17];
    bool selfLess = false;
    for (int i = 0; i < 17; ++i) {
        attackers[i] = {10 + i % 5, 8 + i % 3};
        actual[i] = expected[i] = &attackers[i];
        selfLess |= less(&attackers[i], &attackers[i]);
    }
    // A rounded first operand can compare below itself. Never feed this
    // comparator to an unguarded partition when that happens.
    assert(selfLess);
    std::stable_sort(expected, expected + 17, [&](void* a, void* b) {
        return (float)EEGetUnitAngle(&origin, static_cast<EEUnit*>(a)) <
               (float)EEGetUnitAngle(&origin, static_cast<EEUnit*>(b));
    });
    hook_range_sort(actual, actual + 17, layer::as<ee_unit*>(&origin));
    assert(std::equal(actual, actual + 17, expected));

    GEModel model, other;
    EETagPointList tags;
    EEGraphicObject graphic;
    graphic.mModels[0] = &model;
    graphic.mModels[1] = &other;
    std::map<const GEModel*, EETagPointList*> lists{{&model, &tags}};
    graphic.mTagPointMaps[5] = &lists;
    assert(graphic.GetTagPoints(0, 5) == &tags);
    assert(!graphic.GetTagPoints(1, 5) && !graphic.GetTagPoints(0, 6));
    // A null inner map is unsafe to call on this engine revision.
}
