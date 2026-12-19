#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GEPolygonArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderLists.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EERenderObject::WalkVisibleTiles
extern "C" { typedef int (*visible_hook)(void *, void *); }
static visible_hook sVisible;
static bool sReservePicker;
extern "C" void native_reserve_picker(void) {
    sReservePicker = true;
}
extern "C" int patch_visible_walk(visible_hook hook) {
    sVisible = hook;
    return hook != nullptr;
}
extern "C" void (*sNext_visible_walk)(EERenderObject*, EEVisibleWalk&) __asm__(EE_MOD_DECORATED("?WalkVisibleTiles@EERenderObject@@QEAAXAEAUEEVisibleWalk@@@Z$next", AGE_NEXT_visible_walk));

// The engine enters with the picker locked and reset. Only the outermost
// borrow may use the collector. A decline has no effects on the host lists.
void EERenderObject::WalkVisibleTiles(EEVisibleWalk& walk) {
    static bool busy;   // protected by the host picker lock
    if (sReservePicker && !busy && !gUnitPicker.mCount && gUnitPicker.mUnits.empty()) {
        // Reset has already grown the picker if full. Reserve only as much
        // as the picker can admit, up to the old hash's half-full limit.
        auto& index = gUnitPicker.mUnits;
        const auto count = std::min<unsigned long>(gUnitPicker.mCapacity, 1UL << 17);
        if (index.bucket_count() * double(index.max_load_factor()) < count) index.reserve(count);
    }
    if (sVisible && !busy) {
        busy = true;
        int handled = sVisible(this, &walk);
        busy = false;
        if (handled) return;
    }
    sNext_visible_walk(this, walk);
}

// The live collector takes one frame by value. Keep picker references,
// both sets and the growing record pools with the owner. All calls below
// are synchronous, including the ordinary FillUnit override chain.
static void collect_part(EERenderObject& ro, EEVisibleWalk& walk, EERenderFrameInfo& frame,
                         EETile *tile, EEUnit *unit) {
    if (!ro.IsUnitDrawn(unit, tile, walk.mUnits) || gUnitPicker.Contains(unit)) return;
    auto& lists = EERenderLists::sInstance;
    if (unit->GetUnitClass()->mIsTree) {
        auto& n = lists.mRenderShadowCount;
        if (n >= lists.mRenderShadows.size()) return;
        auto& out = lists.mRenderShadows[n];
        auto& map = ro.GetUnitOpacity(unit, out.mOpacity) ? lists.mShadows1 : lists.mShadows0;
        ro.FillObject(unit, &out, map, frame);
        ++n;
    } else {
        auto& n = lists.mRenderUnitCount;
        if (n >= lists.mRenderUnits.size()) return;
        if (unit->mComplexUnit) walk.mCount += 1.0f;
        auto& out = lists.mRenderUnits[n];
        auto& map = ro.GetUnitOpacity(unit, out.mOpacity) ? lists.mUnits1 : lists.mUnits0;
        ro.FillUnit(unit, &out, map, frame);
        ++n;
    }
}
static bool collect_memory(EERenderObject& ro, EEVisibleWalk& walk, EERenderFrameInfo& frame,
                           EEDoppelganger *memory, long x, long y) {
    if (memory->mPlayer != walk.mPlayer) return false;
    auto *unit = memory->mUnit;
    if (unit->mTileNode && unit->mComplexUnit->IsFoundation() && memory->GetPlayer() != walk.mPlayer) return false;
    auto *type = unit->GetUnitClass();
    if (type->mTileSize > 1 && !walk.mDoppelgangers.insert(memory).second) return false;
    auto& lists = EERenderLists::sInstance;
    if (type->mIsTree) {
        auto& n = lists.mRenderShadowCount;
        auto& pool = lists.mRenderShadows;
        if (n >= pool.size()) return false;
        ro.FillDoppelgangerObject(memory, &pool[n], n, lists.mShadows0, pool.size(), x, y, frame);
    } else {
        auto& n = lists.mRenderUnitCount;
        auto& pool = lists.mRenderUnits;
        if (n >= pool.size()) return false;
        auto& map = type->mIsObstacle ? lists.mUnits1 : lists.mUnits0;
        ro.FillDoppelgangerUnit(memory, &pool[n], n, map, pool.size(), x, y, frame);
    }
    return true;
}
extern "C" uint32_t native_collect_live(void *owner, void *context) {
    auto& ro = *layer::obj<EERenderObject>(owner);
    auto& walk = *layer::obj<EEVisibleWalk>(context);
    auto& map = *walk.mMap;
    EERenderFrameInfo frame = walk.mInfo;
    uint32_t memories = 0;
    auto rows = map.mTerrainMesh.GetNumVisibleTileRows();
    for (unsigned long row = 0; row < rows; ++row) {
        long y, first, last;
        map.mTerrainMesh.GetVisibleTileRow(row, y, first, last);
        for (long x = first; x <= last; ++x) {
            if (!map.IsTileUsed(x, y)) continue;
            auto *tile = map.GetTile(x, y);
            if (!tile->mUnits && tile->mDoppelgangers.empty()) continue;
            if (!tile->IsVisibleTo(walk.mPlayer) && !gFreeCamera) continue;
            for (auto *node = tile->mUnits; node; node = node->mNext) {
                auto *part = node->mUnit->mComplexUnit;
                if (!part) {
                    collect_part(ro, walk, frame, tile, node->mUnit);
                    continue;
                }
                while (part->mPreviousPart) part = part->mPreviousPart;
                while (part) {
                    collect_part(ro, walk, frame, tile, part);
                    part = part->mComplexUnit ? part->mComplexUnit->mNextPart : nullptr;
                }
            }
            if (tile->IsSeenBy(walk.mPlayer) || gFreeCamera) continue;
            for (unsigned long i = 0; i < tile->GetNumDoppelgangers(); ++i)
                if (collect_memory(ro, walk, frame, tile->mDoppelgangers[i], x, y)) ++memories;
        }
    }
    walk.mInfo = frame;
    return memories;
}

// The copied collector has its own narrow counters. Reject a pool it
// cannot describe before touching the frame. No pool can grow mid-walk.
#include "api/visible.h"
extern "C" void native_read_frame(void *info, native_frame *out) {
    const auto& f = *layer::obj<EERenderFrameInfo>(info);
    *out = {layer::as<ee_unit *>(f.mPickedUnit), f.mYaw, f.mNumFightingUnits, f.mFrame, 0, f.mAmbient, f.mCasterOnly};
}
extern "C" void native_write_fighting(void *info, float value) {
    layer::obj<EERenderFrameInfo>(info)->mNumFightingUnits = value;
}
extern "C" int native_visible_begin(void *context, native_visible *out) {
    auto& walk = *layer::obj<EEVisibleWalk>(context);
    const auto& lists = EERenderLists::sInstance;
    auto units = lists.mRenderUnits.size(), shadows = lists.mRenderShadows.size();
    if (units > UINT32_MAX || shadows > UINT32_MAX || lists.mRenderUnitCount > units ||
        lists.mRenderShadowCount > shadows || walk.mInfo.mCasterOnly) return 0;
    native_read_frame(&walk.mInfo, &out->info);
    out->info.sway = walk.mSwayClock;
    out->map = layer::as<ee_map *>(walk.mMap);
    out->player = layer::as<ee_player *>(walk.mPlayer);
    out->units = &walk.mUnits;
    out->memories = &walk.mDoppelgangers;
    out->complex_n = &walk.mCount;
    out->rows = walk.mMap->mTerrainMesh.GetNumVisibleTileRows();
    out->n = lists.mRenderUnitCount;
    out->sn = lists.mRenderShadowCount;
    out->room = units;
    out->small_room = shadows;
    return 1;
}
extern "C" void native_visible_row(void *context, unsigned long row, long *y, long *first, long *last) {
    layer::obj<EEVisibleWalk>(context)->mMap->mTerrainMesh.GetVisibleTileRow(row, *y, *first, *last);
}
extern "C" void native_visible_end(void *context, const native_visible *state) {
    auto& lists = EERenderLists::sInstance;
    auto& walk = *layer::obj<EEVisibleWalk>(context);
    lists.mRenderUnitCount = state->n;
    lists.mRenderShadowCount = state->sn;
    native_write_fighting(&walk.mInfo, state->info.fighting);
}
extern "C" uint8_t *native_slot(int tree, uint32_t index) {
    auto& lists = EERenderLists::sInstance;
    if (tree) return index < lists.mRenderShadows.size() ? layer::as<uint8_t *>(&lists.mRenderShadows[index]) : nullptr;
    return index < lists.mRenderUnits.size() ? layer::as<uint8_t *>(&lists.mRenderUnits[index]) : nullptr;
}
extern "C" int native_listed(ee_unit *u) {
    return gUnitPicker.Contains(layer::obj<EEUnit>(u));
}
extern "C" int native_first_unit(void *units, ee_unit *u, int dry) {
    auto& seen = *layer::obj<std::set<EEUnit*>>(units);
    auto *unit = layer::obj<EEUnit>(u);
    return dry ? !seen.count(unit) : seen.insert(unit).second;
}
extern "C" int native_first_memory(void *memories, ee_doppelganger *d) {
    return layer::obj<std::set<EEDoppelganger*>>(memories)->insert(layer::obj<EEDoppelganger>(d)).second;
}

// Read the host's tile and cargo containers without manufacturing vector
// headers, offset pointers or retail virtual method slots.
extern "C" uint8_t tile_has_tree(ee_tile *tile) {
    if (tile)
        for (auto *node = layer::obj<EETile>(tile)->mUnits; node; node = node->mNext)
            if (node->mUnit->GetUnitClass()->mIsTree) return 1;
    return 0;
}
extern "C" long double game_cos_fpu(float angle) {
    return UMCos(angle);
}
extern "C" int native_tile_sight(const ee_tile *tile, const ee_player *player, int seen) {
    auto *t = layer::obj<EETile>(tile);
    auto *p = layer::obj<EEPlayer>(player);
    return seen ? t->IsSeenBy(p) : t->IsVisibleTo(p);
}
extern "C" unsigned long native_memories(ee_tile *tile) {
    return layer::obj<EETile>(tile)->GetNumDoppelgangers();
}
extern "C" ee_doppelganger *native_memory(ee_tile *tile, unsigned long index) {
    return layer::as<ee_doppelganger *>(layer::obj<EETile>(tile)->mDoppelgangers[index]);
}
extern "C" uint32_t native_morale(ee_unit *cu) {
    for (auto *effect : layer::obj<EEComplexUnit>(cu)->mAffectingAreaEffects.mItems) {
        auto kind = effect->mTemplate->mKind;
        if (kind == kAreaEffectMoraleFromBuildings || kind == kAreaEffectMoraleFromMilitaryHeroes || kind == kAreaEffectMorale)
            return effect->GetStrength();
    }
    return 0;
}

// A local diagnostic of active record values. Never hash addresses, vendor
// container bytes, padding or the contents of labels.
extern "C" int native_draw_digest(unsigned long *units, unsigned long *trees, uint32_t *hash) {
    const auto& lists = EERenderLists::sInstance;
    if (lists.mRenderUnitCount > lists.mRenderUnits.size() || lists.mRenderShadowCount > lists.mRenderShadows.size())
        return 0;
    *units = lists.mRenderUnitCount;
    *trees = lists.mRenderShadowCount;
    uint32_t h = 2166136261u;
    auto add = [&](uint32_t word) { h = (h ^ word) * 16777619u; };
    auto number = [&](float value) {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof bits);
        add(bits);
    };
    auto values = [&](const std::vector<float>& v) {
        add(v.size());
        for (float f : v) number(f);
    };
    for (unsigned long i = 0; i < *units; ++i) {
        const auto& r = lists.mRenderUnits[i];
        number(r.mOpacity);
        values(r.mHealthBars);
        values(r.mTurretAngles);
        values(r.mOrbitalAngles);
        values(r.mWheelAngles);
    }
    for (unsigned long i = 0; i < *trees; ++i) number(lists.mRenderShadows[i].mOpacity);
    *hash = h;
    return 1;
}
