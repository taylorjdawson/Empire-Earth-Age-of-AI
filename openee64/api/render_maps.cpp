// Render-thread borrows only. EERenderObject owns the records and clears the
// lists before reuse. Entry pointers (including null textures) are non-owning.
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETransformation.h"
#include "ee/EERenderLists.h"
#include "api/layer.h"

// The collector's six list indices, in diagnostic display order.
extern "C" void *native_render_map(int index) {
    auto& lists = EERenderLists::sInstance;
    switch (index) {
        case 0: return &lists.mUnits0;
        case 1: return &lists.mUnits1;
        case 2: return &lists.mUnits2;
        case 3: return &lists.mShadows0;
        case 4: return &lists.mShadows1;
        case 5: return &lists.mShadows2;
        default: return nullptr;
    }
}

// Use the list passed to FillUnit even when it is not one of the six above
// (for example, the mirror pass). No transfer of media references here.
extern "C" void native_insert_unit(void *map, void *texture, void *record) {
    layer::obj<EERenderUnitMap>(map)->insert({layer::obj<GETexture>(texture), layer::obj<EERenderUnit>(record)});
}
extern "C" void native_insert_tree(void *map, void *texture, void *record) {
    layer::obj<EERenderShadowMap>(map)->insert({layer::obj<GETexture>(texture), layer::obj<EERenderShadow>(record)});
}

// begin() orders the list lazily. Only diagnostics need to walk it here.
template<class List>
static size_t render_size(List& list) {
    auto first = list.begin();
    return list.end() - first;
}
extern "C" size_t native_render_size(int index) {
    void *map = native_render_map(index);
    if (!map) return 0;
    return index < 3 ? render_size(*layer::obj<EERenderUnitMap>(map)) : render_size(*layer::obj<EERenderShadowMap>(map));
}
template<class List>
static bool render_matches(List& list, size_t at, uintptr_t key, const void *record) {
    if (at >= render_size(list)) return false;
    const auto& entry = list.begin()[at];
    return reinterpret_cast<uintptr_t>(entry.first) == key && entry.second == record;
}
extern "C" int native_render_matches(int index, size_t at, uintptr_t key, const void *record) {
    void *map = native_render_map(index);
    if (!map) return false;
    return index < 3 ? render_matches(*layer::obj<EERenderUnitMap>(map), at, key, record)
                     : render_matches(*layer::obj<EERenderShadowMap>(map), at, key, record);
}
