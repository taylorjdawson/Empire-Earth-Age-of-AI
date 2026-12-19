// Exercise the real five maps, rotation and scene teardown. Only the
// effects and the lock probes are stand-ins. A release may delete self.
#include <cassert>
#include <deque>
#include <map>
#include <new>
#include <vector>
#include "api/layer.h"
struct GETexture {};
struct EEEffect;
#include "queue_type.inc"
static EEEffectQueue gEffectQueues[5];
static bool world_locked, copy_locked;
static std::vector<int> order;
struct EEEffect {
    int id, pass, refs{}, prepares{};
    GETexture *key;
    void PrepareQueue() { assert(world_locked); ++prepares; }
    long Queue(EEEffectQueue *queues) {
        if (pass < 0) return 10;
        queues[pass][key].push_back(this);
        return 0;
    }
    void Reference() { ++refs; }
    void Release() {
        assert(world_locked && !copy_locked && refs > 0);
        --refs;
        order.push_back(id);
    }
};
static int next_calls;
static void sNext_scene_effects() {
    assert(world_locked && !copy_locked);
    ++next_calls;
#include "unload.inc"
}
#include "queues.inc"

#define internal static
#define EE_MOD_NATIVE
#define __cdecl
static int g_cp_cs;
static void os_lock_enter(int *) { assert(world_locked && !copy_locked); copy_locked = true; }
static void os_lock_leave(int *) { assert(copy_locked); copy_locked = false; }
static bool cleared, discarded;
static void uc_corpses_clear() { assert(world_locked); cleared = true; }
static void tl_clear() { assert(world_locked); }
static void tl_discard() { discarded = true; }
static struct { int on; } g_tl;
static struct Map {} map;
static ee_map *game_map() { return layer::as<ee_map *>(&map); }
static ee_map *g_fx_map, *g_cp_view_map;
static int g_fx_made, g_fx_retired, g_fx_sims, g_fx_state, g_fx_on, g_fx_takes;
static int g_cp_view[5], g_cp_stale, g_cp_new, g_cp_read;
static uint8_t *g_fx_p, *g_fx_r;
enum { FX_EMPTY, FX_BUILDING, FX_READY };
#include "take.inc"
#include "cleanup.inc"

int main() {
    world_locked = true;
    GETexture texture{};
    assert(uintptr_t(&texture) > UINT32_MAX);
    EEEffect old{1, 4, 0, 0, &texture}, current{2, 1, 0, 0, &texture}, rejected{3, -1, 0, 0, &texture};
    assert(native_queue_effect(&old, native_live_queues()));
    EEReleaseSceneEffects();
    assert(next_calls == 1 && !old.refs && !cleared && gEffectQueues[4].empty());
    assert(patch_scene_effects(fx_hook_scene_release));
    assert(native_create_queues(&g_fx_p, &g_fx_r));
    assert(!native_queue_effect(&rejected, g_fx_p) && rejected.prepares == 1 && !rejected.refs);
    assert(native_queue_effect(&old, native_live_queues()));
    assert(native_queue_effect(&current, g_fx_p) && native_queue_effect(&current, g_fx_p));
    int visits = 0;
    native_visit_queues(g_fx_p, [](void *ctx, int pass, uintptr_t key, void *obj) {
        assert(pass == 1 && key == uintptr_t(static_cast<EEEffect *>(obj)->key));
        ++*static_cast<int *>(ctx);
        return 0;
    }, &visits);
    assert(visits == 1 && current.refs == 2);
    g_fx_made = g_fx_on = 1;
    g_fx_map = game_map();
    g_fx_state = FX_BUILDING;
    collect_fx_take();
    assert(!g_fx_retired && gEffectQueues[4].size() == 1);
    g_fx_state = FX_READY;
    collect_fx_take();
    assert(g_fx_retired && g_fx_state == FX_EMPTY && g_fx_sims && gEffectQueues[4].empty());
    assert(gEffectQueues[1][&texture].size() == 2 && current.refs == 2 && old.refs == 1);
    assert(native_queue_effect(&current, g_fx_p));
    g_fx_state = FX_READY;
    collect_fx_take();
    assert(g_fx_state == FX_READY && g_fx_retired);
    g_cp_view[4] = 1;
    g_cp_view_map = g_fx_map;
    order.clear();
    EEReleaseSceneEffects();
    assert(cleared && discarded && !g_fx_p && !g_fx_r && !g_fx_map && !g_fx_made && !g_fx_retired);
    assert(g_fx_state == FX_EMPTY && !g_fx_sims && g_cp_read == -1 && g_cp_new == -1);
    assert(!g_cp_view[4] && !g_cp_view_map && g_cp_stale && next_calls == 2);
    assert(!old.refs && !current.refs && (order == std::vector<int>{1, 2, 2, 2}));
    // Old map has already destroyed the effect. Its retired pointer must
    // never be dereferenced in the replacement scene.
    Map other;
    g_fx_map = layer::as<ee_map *>(&other);
    assert(native_create_queues(&g_fx_p, &g_fx_r));
    auto *stale = new EEEffect{7, 0, 0, 0, &texture};
    assert(native_queue_effect(stale, g_fx_r));
    delete stale;
    EEReleaseSceneEffects();
    EEReleaseSceneEffects();
    assert(next_calls == 4 && order.size() == 4 && !copy_locked);
}
