// Stand-ins for unrelated record members only. Use the engine list and the
// collector's actual insertion, comparison and batching code.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "api/layer.h"
#define LLE_API
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
class GEVector {};
#include "lle/GE3DPoint.h"
class GETransformation {};
using UWideString = std::wstring;
#include "ee/EERenderLists.h"
EERenderLists EERenderLists::sInstance;
#include "maps.inc"

#define EE_MOD_NATIVE
#define internal static
#define REPLY(...) ((void)0)
using LONG = long;
static void os_atomic_inc(long *value) { ++*value; }
static int differences;
static void log_locked(const char *, ...) { differences++; }
static bool fail_growth;
static void *grow(void *p, size_t n) { return fail_growth ? nullptr : realloc(p, n); }
#define realloc grow
#include "dll/engine/collect_maps.c"
#undef realloc

int main() {
    auto& lists = EERenderLists::sInstance;
    auto *u = lists.mRenderUnits.data();
    auto *s = lists.mRenderShadows.data();
    void *expected[] = {&lists.mUnits0, &lists.mUnits1, &lists.mUnits2,
                        &lists.mShadows0, &lists.mShadows1, &lists.mShadows2};
    assert(!native_render_map(-1) && !native_render_map(6));
    uintptr_t high = 0x200000001ULL, low = 0x100000001ULL;
    for (auto mode : {"game", "check", "own"}) {
        um_pipe(nullptr, mode);
        um_walk_begin();
        for (int i = 0; i < 6; i++) {
            assert(um_map(i) == expected[i] && um_index(expected[i]) == i);
            for (int j = 0; j < 4; j++) {
                void *pair[] = {reinterpret_cast<void *>(j == 1 ? low : j == 2 ? 0 : high),
                                i < 3 ? (void *)&u[j] : (void *)&s[j]};
                uc_map_insert(um_map(i), pair, i >= 3);
            }
            assert(um_count(i) == (mode[0] == 'o' ? 0 : 4));
        }
        void *mirror[] = {nullptr, u};
        uc_map_insert(&lists.mMirrorUnits, mirror, 0);
        assert(lists.mMirrorUnits.begin()->second == u);
        lists.mMirrorUnits.clear();
        um_walk_end();
        assert(!differences);
        for (int i = 0; i < 6; i++) {
            assert(um_count(i) == 4);
            int order[] = {2, 1, 0, 3};
            uintptr_t keys[] = {0, low, high, high};
            for (int j = 0; j < 4; j++)
                assert(native_render_matches(i, j, keys[j], i < 3 ? (void *)&u[order[j]] : (void *)&s[order[j]]));
            assert(!native_render_matches(i, 4, 0, u));
            if (i < 3) layer::obj<EERenderUnitMap>(expected[i])->clear();
            else layer::obj<EERenderShadowMap>(expected[i])->clear();
            assert(!um_count(i));
        }
    }
    assert(g_um.compared == 6 && g_um.builds == 1);
    // A preexisting entry, a full batch, then failed scratch growth. Equal
    // textures must stay in arrival order across the fallback.
    native_insert_unit(um_map(0), nullptr, u);
    um_walk_begin();
    for (int i = 1; i <= 1025; i++) {
        fail_growth = i == 1025;
        void *pair[] = {nullptr, &u[i % 512]};
        uc_map_insert(um_map(0), pair, 0);
    }
    fail_growth = false;
    um_pipe(nullptr, "check");
    um_walk_end();
    assert(um_count(0) == 1026 && g_um.unclean == 1);
    for (int i = 0; i <= 1025; i++) assert(native_render_matches(0, i, 0, &u[i % 512]));
    um_walk_begin();
    um_walk_end();
    assert(differences == 1 && g_um.differ == 1);
}
