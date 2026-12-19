// Compile production C and C++ against real host lists and synthetic unit state.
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
#include <set>
#include <unordered_set>
#include <algorithm>
struct EEPlayer {};
struct Type { bool mIsTree, mIsObstacle; int mTileSize; };
struct EEComplexUnit;
struct EEUnit {
    int id;
    Type type;
    EEComplexUnit *mComplexUnit{};
    void *mTileNode{};
    Type *GetUnitClass() { return &type; }
};
struct EEComplexUnit : EEUnit {
    EEComplexUnit *mNextPart{}, *mPreviousPart{};
    bool IsFoundation() { return mTileNode; }
};
struct EEDoppelganger {
    EEPlayer *mPlayer;
    EEUnit *mUnit;
    EEPlayer *owner;
    EEPlayer *GetPlayer() { return owner; }
};
struct RTSTileUnitNode { EEUnit *mUnit; RTSTileUnitNode *mNext; };
struct EETile {
    RTSTileUnitNode *mUnits{};
    std::vector<EEDoppelganger *> mDoppelgangers;
    bool explored{}, seen{};
    bool IsVisibleTo(EEPlayer *) { return explored; }
    bool IsSeenBy(EEPlayer *) { return seen; }
    auto GetNumDoppelgangers() { return mDoppelgangers.size(); }
};
struct EEMap {
    struct Mesh {
        unsigned long GetNumVisibleTileRows() { return 2; }
        void GetVisibleTileRow(unsigned long i, long& y, long& a, long& b) { y = 7 + i; a = i ? 4 : 0; b = 3; }
    } mTerrainMesh;
    EETile tiles[4]{};
    bool IsTileUsed(long x, long y) { return y == 7 && x != 3; }
    EETile *GetTile(long x, long) { assert(x < 3); return &tiles[x]; }
};
static bool gFreeCamera;
static struct {
    std::unordered_set<EEUnit *> mUnits;
    unsigned long mCapacity = 1536, mCount{};
    bool Contains(EEUnit *u) { return u->id == 4; }
} gUnitPicker;
#include "context.inc"
static EERenderLists& lists = EERenderLists::sInstance;
struct EERenderObject {
    std::vector<int> events;
    void WalkVisibleTiles(EEVisibleWalk&);
    void stock(EEVisibleWalk&);
    bool IsUnitDrawn(EEUnit *u, EETile *, std::set<EEUnit *>& met) {
        events.push_back(u->id);
        return met.insert(u).second && (u->type.mIsTree ? lists.mRenderShadowCount < lists.mRenderShadows.size()
                                                         : lists.mRenderUnitCount < lists.mRenderUnits.size());
    }
    bool GetUnitOpacity(EEUnit *u, float& opacity) {
        events.push_back(10 + u->id);
        opacity = 0.5f;
        return u->id % 2;
    }
    void FillUnit(EEUnit *u, EERenderUnit *r, EERenderUnitMap& m, EERenderFrameInfo& f) {
        assert(&lists.mRenderUnits.at(lists.mRenderUnitCount) == r && r->mOpacity == 0.5f);
        assert(f.mPickedUnit && f.mYaw == 0.75f && f.mAmbient && !f.mCasterOnly);
        events.push_back((&m == &lists.mUnits1 ? 30 : 20) + u->id);
        f.mNumFightingUnits += 1;
    }
    void FillObject(EEUnit *u, EERenderShadow *r, EERenderShadowMap& m, EERenderFrameInfo&) {
        assert(&lists.mRenderShadows.at(lists.mRenderShadowCount) == r && r->mOpacity == 0.5f);
        events.push_back((&m == &lists.mShadows1 ? 50 : 40) + u->id);
    }
    void FillDoppelgangerUnit(EEDoppelganger *d, EERenderUnit *r, unsigned long& n, EERenderUnitMap& m,
                              unsigned long cap, long x, long y, EERenderFrameInfo&) {
        if (n >= cap) return;
        assert(&lists.mRenderUnits.at(n) == r && &m == &lists.mUnits1 && x == 0 && y == 7);
        events.push_back(60 + d->mUnit->id);
        ++n;
    }
    void FillDoppelgangerObject(EEDoppelganger *d, EERenderShadow *r, unsigned long& n, EERenderShadowMap& m,
                                unsigned long cap, long x, long y, EERenderFrameInfo&) {
        if (n >= cap) return;
        assert(&lists.mRenderShadows.at(n) == r && &m == &lists.mShadows0 && x == 0 && y == 7);
        events.push_back(70 + d->mUnit->id);
        ++n;
    }
};
#include "stock_walk.inc"
static int next_calls;
static void sNext_visible_walk(EERenderObject *owner, EEVisibleWalk& walk) {
    ++next_calls;
    owner->stock(walk);
}
#include "live.inc"
#define internal static
static int g_uc_own, g_uc_during, g_uc_during_on, g_uc_fill, g_uc_drawn, g_uc_opacity, g_cp_on, g_cp_smooth;
static struct { bool on; } g_tl;
static uint32_t g_uc_walk_gen, g_uc_walks, g_uc_dopp;
#include "gate.inc"

int main() {
    EEPlayer player, other;
    EEComplexUnit a{{1, {false, true, 2}}}, b{{2, {false, false, 1}}}, foundation{{6, {false, false, 2}}};
    a.mComplexUnit = &a;
    b.mComplexUnit = &b;
    a.mNextPart = &b;
    b.mPreviousPart = &a;
    foundation.mComplexUnit = &foundation;
    foundation.mTileNode = &foundation;
    EEUnit tree{3, {true, false, 1}}, picked{4}, hidden{5};
    RTSTileUnitNode skip{&picked}, leaf{&tree, &skip}, head{&b, &leaf}, duplicate{&a}, unseen{&hidden};
    EEDoppelganger building{&player, &a}, remembered{&player, &tree}, enemy{&other, &a}, site{&player, &foundation, &other};
    EEMap map;
    map.tiles[0] = {&head, {&building, &building, &enemy, &site, &remembered}, true, false};
    map.tiles[1] = {&duplicate, {&remembered}, true, true};
    map.tiles[2] = {&unseen, {}, false, false};
    EERenderObject ro;
    EERenderFrameInfo info{&picked, 0.75f, 2, 0x100000023UL, true, false};
    float count = 0;
    std::set<EEUnit *> units;
    std::set<EEDoppelganger *> memories;
    EEVisibleWalk w{&map, &player, info, count, units, memories, 0x200000024UL};
    auto run = [&](bool full) {
        units.clear();
        memories.clear();
        info.mNumFightingUnits = 2;
        count = 1;
        lists.mRenderUnitCount = full ? lists.mRenderUnits.size() : 1;
        lists.mRenderShadowCount = full ? lists.mRenderShadows.size() : 1;
        ro.events.clear();
        ro.WalkVisibleTiles(w);
        auto result = ro.events;
        result.insert(result.end(), {int(units.size()), int(memories.size()), int(count), int(info.mNumFightingUnits),
                                     int(lists.mRenderUnitCount), int(lists.mRenderShadowCount)});
        return result;
    };
    auto buckets = gUnitPicker.mUnits.bucket_count();
    auto expected = run(false);
    assert(gUnitPicker.mUnits.bucket_count() == buckets);
    assert(next_calls == 1 && count == 3 && info.mNumFightingUnits == 4);
    assert(lists.mRenderUnitCount == 4 && lists.mRenderShadowCount == 3 && memories.size() == 1);
    assert(std::find(expected.begin(), expected.end(), 35) == expected.end());
    assert(patch_visible_walk(collect_at) && run(false) == expected && next_calls == 2);
    native_reserve_picker();
    gUnitPicker.mUnits.insert(&picked);
    gUnitPicker.mCount = 1;
    buckets = gUnitPicker.mUnits.bucket_count();
    assert(run(false) == expected && gUnitPicker.mUnits.bucket_count() == buckets && gUnitPicker.mUnits.count(&picked));
    gUnitPicker.mCount = 0;
    gUnitPicker.mUnits.clear();
    assert(run(false) == expected && gUnitPicker.mUnits.bucket_count() >= gUnitPicker.mCapacity);
    g_uc_own = 1;
    for (int *flag : {&g_uc_during, &g_uc_during_on, &g_uc_fill, &g_uc_drawn, &g_uc_opacity, &g_cp_on, &g_cp_smooth}) {
        *flag = 1;
        int before = next_calls;
        assert(run(false) == expected && next_calls == before + 1 && !g_uc_walks);
        *flag = 0;
    }
    for (bool free : {false, true}) for (bool full : {false, true}) {
        gFreeCamera = free;
        g_uc_own = 0;
        auto reference = run(full);
        g_uc_own = 1;
        int before = next_calls;
        assert(run(full) == reference && next_calls == before);
        assert(g_uc_dopp == (full || free ? 0 : 2));
        assert(units.count(&hidden) == free);
    }
    assert(g_uc_walks == 4 && g_uc_walk_gen == 4);
    patch_visible_walk([](void *o, void *context) {
        static_cast<EERenderObject *>(o)->WalkVisibleTiles(*static_cast<EEVisibleWalk *>(context));
        return 1;
    });
    gFreeCamera = false;
    int before = next_calls;
    assert(run(false) == expected && next_calls == before + 1);
    native_visible v{};
    assert(native_visible_begin(&w, &v) && v.info.frame == info.mFrame && v.info.sway == w.mSwayClock);
    assert(v.info.ambient && v.info.fighting == 4 && v.info.yaw == info.mYaw);
    assert(native_slot(0, v.n) == reinterpret_cast<uint8_t *>(&lists.mRenderUnits.at(v.n)));
    assert(native_slot(1, v.sn) == reinterpret_cast<uint8_t *>(&lists.mRenderShadows.at(v.sn)));
    assert(!native_slot(0, v.room) && !native_slot(1, v.small_room));
    auto *key = layer::as<ee_unit *>(&hidden);
    assert(native_first_unit(v.units, key, 1) && native_first_unit(v.units, key, 0) && !native_first_unit(v.units, key, 1));
    assert(!native_first_memory(v.memories, layer::as<ee_doppelganger *>(&building)));
    ++v.n;
    v.info.fighting = 11;
    v.info.picked = nullptr;
    native_visible_end(&w, &v);
    assert(lists.mRenderUnitCount == 5 && info.mNumFightingUnits == 11 && info.mPickedUnit == &picked);
    info.mCasterOnly = true;
    assert(!native_visible_begin(&w, &v));
    info.mCasterOnly = false;
    unsigned long count_u, count_t;
    uint32_t before_hash, after_hash;
    assert(native_draw_digest(&count_u, &count_t, &before_hash) && count_u == 5 && count_t == 3);
    lists.mRenderUnits[2].mWheelAngles.push_back(0.75f);
    assert(native_draw_digest(&count_u, &count_t, &after_hash) && after_hash != before_hash);
    lists.mRenderUnitCount = 1UL << 33;
    assert(!native_draw_digest(&count_u, &count_t, &after_hash));
    assert(!native_visible_begin(&w, &v));
}
