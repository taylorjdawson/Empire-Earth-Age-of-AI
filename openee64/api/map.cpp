// Age of AI on OpenEE64: the names of his game/api/map.c (and gen/map.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <vector>
#include <utility>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/GETextureSet.h"
#include "lle/GE3DLine.h"
#include "lle/GEViewport.h"
#include "lle/GEPhysicalModel.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/URandom.h"
#include "lle/FSFile.h"
#include "ee/EETileLocation.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEEffectsTable.h"
#include "ee/EEMiniMap.h"
#include "ee/EEGraphics.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EETerrainColorTable.h"
#include "ee/EEPersistentTag.h"
#include "ee/EEModOverride.h"
#include <algorithm>
#include <typeinfo>
#include "lle/UMemoryPool.h"
#include "ee/EEDoppelganger.h"
#include "ee/EEDoppelgangerManager.h"
#include <set>
#include <map>
#include "lle/GETransformation.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/USingleton.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaUtilities.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEUnitCollector.h"
#include <string.h>
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAGTask.h"
#include "ee/EECPUnitSelector.h"
#include <EEAIFunctionObjects.h>
#include "ee/EEAIPathArea.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEAIRectangleArea.h"
#include "ee/EEAIForest.h"
#include "ee/EEAIHill.h"
#include "ee/EEAIChokePoint.h"
#include "ee/EEDeleteVectorContents.h"
#include "ee/EEAIAStarFastStorage.h"
#include "ee/EEAIAStarTerrainStorage.h"
#include "ee/EEAIAStarContinentStorage.h"
#include "ee/EEAIAStarGoalBase.h"
#include "ee/EEAIAStarContinentGoal.h"
#include "ee/EEAIAStarHillStorage.h"
#include "ee/EEAIAStarHillGoal.h"
#include "ee/EEAIAStarPathAreaStorage.h"
#include "ee/EEAIAStarPathAreaGoal.h"
#include "ee/EEAIAStarPathSectorStorage.h"
#include "ee/EEAIAStarPathSectorGoal.h"
#include "ee/EEAIAStarGraphStorage.h"
#include "ee/EEAIAStarGraphTerrainStorage.h"
#include "ee/EEAIAStarGraphGoalBase.h"
#include "ee/EEAIAStarGraphContinentalChainGoal.h"
#include "ee/EEPathManager.h"
#include "ee/EEScenarioManager.h"
#include "ee/EESMArea.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAIAStarMachine.h"
#include "ee/EEAIAStarMachineSteps.h"
#include "ee/EEDebugTrace.h"
#include <list>
#include "lle/GERectangle.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/Graphics Engine.h"
#include "lle/TSCriticalSection.h"
#include "lle/UList.h"
#include "lle/GERhombus.h"
#include "lle/GELine.h"
#include "lle/GEBitmap.h"
#include "lle/UIControl.h"
#include "ee/EEColorTable.h"
#include "ee/EEUIMiniMap.h"
#include "lle/GERenderState.h"
#include "lle/GEScreen.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/FSFileSpec.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEButtonObject.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEUserInterface.h"
#include "lle/UResourceFile.h"
#include "ee/EETown.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnitClassImprovement.h"
#include "lle/NEMessage.h"
#include "ee/EESavedGroup.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEHerd.h"
#include "ee/EEVectorIO.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EETeam.h"
#include "ee/EEUUUnitFunctor.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIEHotKeyEvents.h"
#include "ee/EEAnimal.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModProperties.h"
#include "lle/ISKeyCode.h"
#include "ee/EEGlobalConstants.h"
#include "ee/EEAIKindIDs.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" ee_color_type *color_type(uint32_t id) {
    return layer::as<ee_color_type*>(EETerrainTypeTable::Get(layer::as<unsigned long>(id)));
}

extern "C" void *continent_mgr_shore_to_unload(ee_continent_mgr *continent_mgr, ee_unit *transport)
{
    return layer::obj<EEAIContinentManager>(continent_mgr)->GetContinentAt(layer::obj<EEUnit>(transport));
}

extern "C" int dock_shore_ok(const ee_map *map, int x, int y, int s)
{
    EEMap* theMap = layer::obj<EEMap>(map);
    int theSize = static_cast<int>(theMap->mSize);
    int theLand = 0;
    for (int theY = y - 1; theY <= y + s; theY++) {
        for (int theX = x - 1; theX <= x + s; theX++) {
            if (theX >= x && theX < x + s && theY >= y && theY < y + s)
                continue;
            if (theX < 0 || theY < 0 || theX >= theSize || theY >= theSize)
                continue;
            EETile* theTile = theMap->mTiles[theY * theSize + theX];
            if (theTile == NULL)
                continue;
            long theType = theTile->mTerrainType;
            if (theType != kTerrainDeepWater && theType != kTerrainShallowWater && theType != kTerrainCliff
                && theType != kTerrainSpace)
                theLand++;
        }
    }
    // 3: his map.dock_shore_min, the same in both games
    return theLand >= 3 ? 1 : 0;
}

extern "C" ee_grid_cell *grid_cell_at(ee_grid_cell *cells, int i)
{
    return layer::as<ee_grid_cell *>(layer::obj<RTSRegion<EEComplexUnit*> >(cells) + i);
}

extern "C" ee_unit **grid_cell_get_units_begin(const ee_grid_cell *o)
{
    return layer::as<ee_unit **>(layer::obj<RTSRegion<EEComplexUnit*> >(o)->data());
}

extern "C" ee_unit **grid_cell_get_units_end(const ee_grid_cell *o)
{
    RTSRegion<EEComplexUnit*>* theRegion = layer::obj<RTSRegion<EEComplexUnit*> >(o);
    return layer::as<ee_unit **>(theRegion->data() + theRegion->size());
}

extern "C" int grid_get_cell_size(const ee_grid *o)
{
    return layer::as<int>(layer::obj<RTSRegionTable<EEComplexUnit*> >(o)->mRegionSize);
}

extern "C" ee_grid_cell *grid_get_cells(const ee_grid *o)
{
    return layer::as<ee_grid_cell *>(layer::obj<RTSRegionTable<EEComplexUnit*> >(o)->mRegions);
}

extern "C" int grid_get_nx(const ee_grid *o)
{
    return layer::as<int>(layer::obj<RTSRegionTable<EEComplexUnit*> >(o)->mRegionsX);
}

extern "C" int grid_get_ny(const ee_grid *o)
{
    return layer::as<int>(layer::obj<RTSRegionTable<EEComplexUnit*> >(o)->mRegionsY);
}

extern "C" unsigned short map_area(ivec2 p, int kind)
{
    long theX = static_cast<long>(p.x);
    long theY = static_cast<long>(p.y);
    EETileCoordinate theTile(theX, theY);
    return gContinentManager.GetContinent(theTile, static_cast<long>(kind));
}

extern "C" ee_corner *map_corner(const ee_map *map, int x, int y)
{
    EEMap* theMap = layer::obj<EEMap>(map);
    if (y < 0 || static_cast<uint32_t>(y) > static_cast<uint32_t>(theMap->mSize))
        return NULL;
    GETerrainMesh::GETMPointRow& theRow = theMap->mTerrainMesh.mPointRows[y];
    uint32_t theIndex = static_cast<uint32_t>(x) - static_cast<uint32_t>(theRow.mStart);
    if (theIndex >= static_cast<uint32_t>(theRow.mCount))
        return NULL;
    return layer::as<ee_corner *>(&theRow.mPoints[theIndex]);
}

extern "C" int map_has_space(const ee_map *m)
{
    if (m == NULL)
        return 0;
    return static_cast<int32_t>(layer::obj<EEMap>(m)->mTerrainMesh.mSpaceTileCount) > 0 ? 1 : 0;
}

extern "C" void map_place(ee_map *map, ee_unit *u)
{
    layer::obj<EEMap>(map)->PlaceUnitOnGround(layer::obj<EEUnit>(u));
}

extern "C" void *map_view_row(const ee_map *map, unsigned y)
{
    return &layer::obj<EEMap>(map)->mTerrainMesh.mTileRows[y];
}

// over: RTSMap::ExploreUnseen
// RTSMap::ExploreUnseen: his patch_cp_explore_all (hook_cp_explore_all, dll/ai/intel.c:573)
extern "C" { typedef void (*cp_explore_all_hook)(ee_map *, ee_player *); }
static cp_explore_all_hook sHook_cp_explore_all;
extern "C" int patch_cp_explore_all(cp_explore_all_hook h) { sHook_cp_explore_all = h; return 1; }
extern "C" void (*sNext_cp_explore_all)(RTSMap*, EEPlayer*) __asm__(EE_MOD_DECORATED("?ExploreUnseen@RTSMap@@QEAAXPEAVEEPlayer@@@Z$next", "_ZN6RTSMap13ExploreUnseenEP8EEPlayer$next"));
// counted by the override of EEComputerPlayer::Update (patch_cp_update's unit)
extern thread_local int gLayerComputerPlayerUpdateDepth;

// his patch is the one call in a computer player's first update: the cheat's and the world's calls stay the game's
void RTSMap::ExploreUnseen(EEPlayer* inPlayer)
{
    if (sHook_cp_explore_all == NULL || gLayerComputerPlayerUpdateDepth == 0) {
        sNext_cp_explore_all(this, inPlayer);
        return;
    }
    sHook_cp_explore_all(layer::as<ee_map *>(this), layer::as<ee_player *>(inPlayer));
}

// the original his hook calls
extern "C" void map_explore_all(ee_map *map, ee_player *pl)
{
    sNext_cp_explore_all(layer::obj<RTSMap>(map), layer::obj<EEPlayer>(pl));
}

// over: EEMiniMap::TellTileVisibility
// EEMiniMap::TellTileVisibility: his patch_minimap_tile
extern "C" { typedef void (*minimap_tile_hook)(void *, ee_tile *, int, int); }
static minimap_tile_hook sHook_minimap_tile;
extern "C" int patch_minimap_tile(minimap_tile_hook h) { sHook_minimap_tile = h; return 1; }
extern "C" void (*sNext_minimap_tile)(EEMiniMap*, EETile*, long, long) __asm__(EE_MOD_DECORATED("?TellTileVisibility@EEMiniMap@@QEAAXPEAVEETile@@JJ@Z$next", "_ZN9EEMiniMap18TellTileVisibilityEP6EETilell$next"));

// serves his hook_minimap_tile (dll/engine/sight.c): the game's count of the tile, then the rest of the 16-bit count
void EEMiniMap::TellTileVisibility(EETile* inTile, long inX, long inY)
{
    if (sHook_minimap_tile == NULL) {
        sNext_minimap_tile(this, inTile, inX, inY);
        return;
    }
    sHook_minimap_tile(layer::as<void *>(this), layer::as<ee_tile *>(inTile), layer::as<int>(inX), layer::as<int>(inY));
}

// the original his hook calls
extern "C" void minimap_tile(ee_minimap *minimap, ee_tile *tile, int x, int y) { sNext_minimap_tile(layer::obj<EEMiniMap>(minimap), layer::obj<EETile>(tile), layer::as<long>(x), layer::as<long>(y)); }

// over: EEPlayer::RefreshTerrainVisibility
// EEPlayer::RefreshTerrainVisibility: his patch_view_sight_copy
extern "C" { typedef void (*view_sight_copy_hook)(ee_player *); }
static view_sight_copy_hook sHook_view_sight_copy;
extern "C" int patch_view_sight_copy(view_sight_copy_hook h) { sHook_view_sight_copy = h; return 1; }
extern "C" void (*sNext_view_sight_copy)(EEPlayer*) __asm__(EE_MOD_DECORATED("?RefreshTerrainVisibility@EEPlayer@@QEAAXXZ$next", "_ZN8EEPlayer24RefreshTerrainVisibilityEv$next"));

// serves his hook_view_sight_copy (dll/engine/sight.c): the game's fill, then each tile's whole 16-bit count
void EEPlayer::RefreshTerrainVisibility()
{
    if (sHook_view_sight_copy == NULL) {
        sNext_view_sight_copy(this);
        return;
    }
    sHook_view_sight_copy(layer::as<ee_player *>(this));
    if (gWorld.mMap != NULL)
        gWorld.mMap->mTerrainMesh.NoteSightChanged();   // his hook writes the counts itself: the fog of war is told
}

// the original his hook calls (and godmode.c:90, sight.c's sightcount)
extern "C" void player_view_sight_copy(ee_player *player) { sNext_view_sight_copy(layer::obj<EEPlayer>(player)); }

extern "C" int space_dock_ok(const ee_map *map, int x, int y, int s)
{
    EEMap* theMap = layer::obj<EEMap>(map);
    int theSize = static_cast<int>(theMap->mSize);
    int theSpace = 0;
    int theAll = 0;
    for (int theY = y; theY < y + s; theY++) {
        for (int theX = x; theX < x + s; theX++) {
            if (theX < 0 || theY < 0 || theX >= theSize || theY >= theSize)
                return 0;
            EETile* theTile = theMap->mTiles[theY * theSize + theX];
            if (theTile == NULL)
                return 0;
            theAll++;
            if (theTile->mTerrainType == kTerrainSpace)
                theSpace++;
        }
    }
    return theSpace > 0 && theSpace < theAll && 2 * theSpace != theAll ? 1 : 0;
}

extern "C" void tile_change_kind(ee_tile *tile, int kind, int *pos, void *map)
{
    long theX = pos[0];
    long theY = pos[1];
    EETileLocation theLocation(theX, theY);
    RTSMap* theMap = layer::obj<EEMap>(map);
    layer::obj<EETile>(tile)->SetTerrainType(layer::as<long>(kind), theLocation, theMap);
}

extern "C" int tile_is_cliff(const ee_tile *t)
{
    return layer::obj<EETile>(t)->mTerrainType == kTerrainCliff ? 1 : 0;
}

extern "C" int tile_is_deep(const ee_tile *t)
{
    return layer::obj<EETile>(t)->mTerrainType == kTerrainDeepWater ? 1 : 0;
}

extern "C" int tile_is_shallows(const ee_tile *t)
{
    return layer::obj<EETile>(t)->mTerrainType == kTerrainShallowWater ? 1 : 0;
}

extern "C" int tile_is_space(const ee_tile *t)
{
    return layer::obj<EETile>(t)->mTerrainType == kTerrainSpace ? 1 : 0;
}

extern "C" void *tilenode_get_next(const void *node)
{
    return layer::obj<RTSTUnitList>(node)->mNext;
}

extern "C" ee_unit *tilenode_get_object(const void *node)
{
    return layer::as<ee_unit *>(layer::obj<RTSTUnitList>(node)->mUnit);
}

extern "C" unsigned unit_region(ee_unit *u)
{
    EEAIContinent* theContinent = gContinentManager.GetContinentAt(layer::obj<EEUnit>(u));
    return theContinent != NULL ? static_cast<unsigned>(theContinent->mID) : 0;
}

extern "C" uint16_t *viewrow_count_at(const void *row, unsigned x)
{
    GETerrainMesh::GETMTileRow* theRow = layer::obj<GETerrainMesh::GETMTileRow>(row);
    uint32_t theIndex = static_cast<uint32_t>(x) - static_cast<uint32_t>(theRow->mStart);
    if (theIndex >= static_cast<uint32_t>(theRow->mCount))
        return NULL;
    return layer::as<uint16_t *>(&theRow->mTiles[theIndex].mReferenceCount);
}

// his unit_vis_get_seen and tile_get_sight: the tile's visibility words, two players to a 32-bit word, which his code
// reads as one 16-bit value per player (seen[player]) as the game does (EETile::GetVisibility: word player / 2, half
// player & 1). Every build is little-endian (x86-64, arm64), so a word's low half is the even player's: the same
// memory, a pointer of another width on purpose - not a number of another size
static_assert(std::is_same_v<decltype(EETile::mVisibility), uint32_t*>, "the tile's visibility words changed");
#if defined(__BYTE_ORDER__)
static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__, "his 16-bit halves of the visibility words: little-endian");
#endif
extern "C" uint16_t *unit_vis_get_seen(const ee_unit_vis *o)
{
    return reinterpret_cast<uint16_t *>(layer::obj<EETile>(o)->mVisibility);
}
extern "C" uint16_t *tile_get_sight(const ee_tile *o)
{
    return reinterpret_cast<uint16_t *>(layer::obj<EETile>(o)->mVisibility);
}

extern "C" void (*sNext_map_elevation_change)(RTSMap*, long*, long*, long*, long*, float, float, float, float, bool)
    __asm__(EE_MOD_DECORATED("?Raise@RTSMap@@QEAAXPEAJ000MMMM_N@Z$next", AGE_NEXT_map_elevation_change));

// his map_elevation_change: RTSMap::Raise over his bounds (int), which it takes as longs and may move - copied in and
// back, 8-byte longs on Linux and macOS
extern "C" void map_elevation_change(ee_map *map, int *x_lo, int *x_hi, int *y_hi, int *y_lo, float p5, float p6,
                                     float p7, float p8, int8_t p9)
{
    int *theHis[4] = {x_lo, x_hi, y_hi, y_lo};
    long theBounds[4] = {0, 0, 0, 0};
    for (int i = 0; i < 4; i++)
        theBounds[i] = theHis[i] != NULL ? *theHis[i] : 0;
    sNext_map_elevation_change(layer::obj<EEMap>(map), x_lo ? &theBounds[0] : NULL, x_hi ? &theBounds[1] : NULL,
                                          y_hi ? &theBounds[2] : NULL, y_lo ? &theBounds[3] : NULL, p5, p6, p7, p8,
                                          p9 != 0);
    for (int i = 0; i < 4; i++)
        if (theHis[i] != NULL)
            *theHis[i] = static_cast<int>(theBounds[i]);
}

// Palette scans include the bottom row. Index within a row is relative to
// its first corner, unlike the absolute x used by map_corner.
extern "C" const ee_corner_row *map_corner_row(const ee_map *map, unsigned y)
{
    EEMap* m = layer::obj<EEMap>(map);
    if (!m || !m->mTerrainMesh.mPointRows || y > m->mSize)
        return nullptr;
    return layer::as<const ee_corner_row *>(&m->mTerrainMesh.mPointRows[y]);
}

extern "C" ee_corner *corner_row_at(const ee_corner_row *row, unsigned i)
{
    auto* r = layer::obj<GETerrainMesh::GETMPointRow>(row);
    if (!r || !r->mPoints || i >= r->mCount)
        return nullptr;
    return layer::as<ee_corner *>(&r->mPoints[i]);
}

// Native terrain color indices are unsigned long, including inside every registered set.
using EditorColors = std::vector<GEColor>;
using EditorSets = std::vector<std::vector<unsigned long>>;
using EditorColorHook = void (*)(void*, void*);
static EditorColorHook sEditorColorTable;
extern "C" void (*sNext_mesh_color_table)(GETerrainMesh*, EditorColors&)
    __asm__(EE_MOD_DECORATED("?EEInstallTerrainPalette@@YAXPEAVGETerrainMesh@@AEAV?$vector@VGEColor@@V?$allocator@VGEColor@@@std@@@std@@@Z$next", AGE_NEXT_mesh_color_table));

void EEInstallTerrainPalette(GETerrainMesh* inMesh, std::vector<GEColor>& inColors)
{
    if (sEditorColorTable) sEditorColorTable(inMesh, &inColors);
    else sNext_mesh_color_table(inMesh, inColors);
}

static void editorSetColors(void* mesh, void* colors)
{
    sNext_mesh_color_table(static_cast<GETerrainMesh*>(mesh), *static_cast<EditorColors*>(colors));
}

extern "C" int patch_mesh_color_table(EditorColorHook hook, EditorColorHook *orig)
{
    if (!hook || !orig) return 0;
    *orig = editorSetColors;
    sEditorColorTable = hook;
    return 1;
}

extern "C" void mesh_set_color_index(void *mesh, unsigned long x, unsigned long y, uint8_t i)
{
    static_cast<GETerrainMesh*>(mesh)->SetColorFromColorTableIndex(x, y, i);
}

extern "C" void terrain_refresh(void) { gCameraFollowing = false; }

extern "C" float *mesh_color(void *mesh, unsigned slot)
{
    static_assert(sizeof(GEColor) == sizeof(float) * 3);
    return &static_cast<GETerrainMesh*>(mesh)->mColorTable[slot].mRed;
}

extern "C" unsigned mesh_register_color_set(void *mesh, uint32_t *slots, unsigned n)
{
    std::vector<unsigned long> indices(slots, slots + n);
    unsigned long id = 0;
    static_cast<GETerrainMesh*>(mesh)->RegisterColorSet(indices, id);
    return static_cast<unsigned>(id);
}

extern "C" uint8_t *mesh_color_sets(void *mesh, unsigned *n)
{
    auto& sets = static_cast<GETerrainMesh*>(mesh)->mRegisteredColorSets;
    *n = static_cast<unsigned>(sets.size());
    return reinterpret_cast<uint8_t*>(&sets);
}

extern "C" unsigned long *native_color_slots(uint8_t *sets, unsigned i, unsigned *n)
{
    auto& slots = (*reinterpret_cast<EditorSets*>(sets))[i];
    *n = static_cast<unsigned>(slots.size());
    return slots.data();
}

extern "C" ee_color_type *native_editor_color_type(unsigned i)
{
    static EETerrainTypeTable records[96]; // TP_TYPES
    return layer::as<ee_color_type*>(&records[i]);
}

extern "C" void native_editor_set_color(void *mesh, unsigned long x, unsigned long y, unsigned long set)
{
    static_cast<GETerrainMesh*>(mesh)->SetColorSet(x, y, set);
}

extern "C" void native_editor_set_water(void *mesh, unsigned long x, unsigned long y)
{
    static_cast<GETerrainMesh*>(mesh)->SetWaterColorSet(x, y);
}

extern "C" int terrain_is_cliff(const ee_terrain *t)
{
    return layer::obj<EETerrainTable>(t)->mTerrainType == kTerrainCliff;
}

// Terrain and elevation actions share UpdateCliffs. All other callers keep the original pass.
extern "C" void (*sNext_map_cliff_pass_paint)(EEMap*, long, long, long, long)
    __asm__(EE_MOD_DECORATED("?UpdateCliffs@EEMap@@QEAAXJJJJ@Z$next", AGE_NEXT_map_cliff_pass_paint));
extern "C" void (*sNext_map_cliff_pass_load)(EEMap*, long, long, long, long)
    __asm__(EE_MOD_DECORATED("?EELoadCliffs@@YAXPEAVEEMap@@JJJJ@Z$next", AGE_NEXT_map_cliff_pass_load));
extern "C" void (*sNext_map_set_texture_load)(EEMap*, long, long, long, bool)
    __asm__(EE_MOD_DECORATED("?EELoadTileTexture@@YAXPEAVEEMap@@JJJ_N@Z$next", AGE_NEXT_map_set_texture_load));
extern "C" void (*sNext_map_set_texture_cliff)(EEMap*, long, long, long, bool)
    __asm__(EE_MOD_DECORATED("?EECliffTileTexture@@YAXPEAVEEMap@@JJJ_N@Z$next", AGE_NEXT_map_set_texture_cliff));
extern "C" void (*sNext_map_cliff_remove)(EEMap*, long, long, long)
    __asm__(EE_MOD_DECORATED("?EERemoveCliffTile@@YAXPEAVEEMap@@JJJ@Z$next", AGE_NEXT_map_cliff_remove));
extern "C" void (*sNext_mesh_set_color_set)(GETerrainMesh*, unsigned long, unsigned long, unsigned long)
    __asm__(EE_MOD_DECORATED("?EEEditorColorSet@@YAXPEAVGETerrainMesh@@KKK@Z$next", AGE_NEXT_mesh_set_color_set));
extern "C" void (*sNext_mesh_set_water_color_set)(GETerrainMesh*, unsigned long, unsigned long)
    __asm__(EE_MOD_DECORATED("?EEEditorWaterColorSet@@YAXPEAVGETerrainMesh@@KK@Z$next", AGE_NEXT_mesh_set_water_color_set));

using EditorPass = void (*)(ee_map*, uint32_t, uint32_t, int, int);
using EditorTexture = void (*)(ee_map*, int, int, int, int8_t);
using EditorRemove = void (*)(ee_map*, uint32_t, uint32_t, uint32_t);
using EditorRaise = void (*)(ee_map*, int*, int*, int*, int*, float, float, float, float, int8_t);
using EditorColor = void (*)(void*, unsigned long, unsigned long, unsigned long);
using EditorWater = void (*)(void*, unsigned long, unsigned long);
static EditorPass cliffLoad, cliffPaint, cliffElevation;
static EditorTexture textureLoad, textureCliff;
static EditorRemove removeCliff;
static EditorRaise raiseGround;
static EditorColor setEditorColor;
static EditorWater setEditorWater;
static thread_local int activeBrush;

extern "C" int native_editor_brush(int brush)
{
    int previous = activeBrush;
    activeBrush = brush;
    return previous;
}

extern "C" int patch_map_cliff_pass_load(EditorPass hook) { cliffLoad = hook; return hook != nullptr; }
extern "C" int patch_map_cliff_pass_paint(EditorPass hook) { cliffPaint = hook; return hook != nullptr; }
extern "C" int patch_map_cliff_pass_elevation(EditorPass hook) { cliffElevation = hook; return hook != nullptr; }
extern "C" int patch_map_cliff_remove(EditorRemove hook) { removeCliff = hook; return hook != nullptr; }
extern "C" int patch_map_set_texture_cliff(EditorTexture hook) { textureCliff = hook; return hook != nullptr; }
extern "C" int patch_map_elevation_change(EditorRaise hook) { raiseGround = hook; return hook != nullptr; }
extern "C" int patch_map_set_texture_load(EditorTexture hook, int *of)
{
    textureLoad = hook;
    if (of) *of = 4;
    return hook ? 4 : 0;
}

extern "C" void tile_make_cliff(ee_tile *t, int *pos, void *map)
{
    tile_change_kind(t, kTerrainCliff, pos, map);
}

void EELoadCliffs(EEMap* inMap, long inLeft, long inRight, long inBottom, long inTop)
{
    if (!cliffLoad) return sNext_map_cliff_pass_load(inMap, inLeft, inRight, inBottom, inTop);
    cliffLoad(layer::as<ee_map*>(inMap), inLeft, inRight, inBottom, inTop);
}

void EEMap::UpdateCliffs(long inLeft, long inRight, long inBottom, long inTop)
{
    auto hook = activeBrush == 1 ? cliffPaint : activeBrush == 2 ? cliffElevation : nullptr;
    if (!hook) return sNext_map_cliff_pass_paint(this, inLeft, inRight, inBottom, inTop);
    hook(layer::as<ee_map*>(this), inLeft, inRight, inBottom, inTop);
}

extern "C" void map_cliff_pass(ee_map *map, uint32_t x_lo, uint32_t x_hi, int y_lo, int y_hi)
{
    // The brush expands by two tiles even at the west edge. Restore the signed left bound on LP64.
    sNext_map_cliff_pass_paint(layer::obj<EEMap>(map), static_cast<int32_t>(x_lo), static_cast<int32_t>(x_hi), y_lo, y_hi);
}

void EELoadTileTexture(EEMap* inMap, long inX, long inY, long inTexture, bool inUnload)
{
    if (!textureLoad) return sNext_map_set_texture_load(inMap, inX, inY, inTexture, inUnload);
    textureLoad(layer::as<ee_map*>(inMap), inX, inY, inTexture, inUnload);
}

void EECliffTileTexture(EEMap* inMap, long inX, long inY, long inTexture, bool inUnload)
{
    if (!textureCliff) return sNext_map_set_texture_cliff(inMap, inX, inY, inTexture, inUnload);
    textureCliff(layer::as<ee_map*>(inMap), inX, inY, inTexture, inUnload);
}

void EERemoveCliffTile(EEMap* inMap, long inX, long inY, long inTerrain)
{
    if (!removeCliff || activeBrush != 2) return sNext_map_cliff_remove(inMap, inX, inY, inTerrain);
    removeCliff(layer::as<ee_map*>(inMap), inX, inY, inTerrain);
}

void RTSMap::Raise(long* ioLeft, long* ioRight, long* ioTop, long* ioBottom, float inHeight, float inSlope,
                   float inEdgeHeight, float inEdgeSlope, bool inRaise)
{
    if (!raiseGround || activeBrush != 2)
        return sNext_map_elevation_change(this, ioLeft, ioRight, ioTop, ioBottom, inHeight, inSlope,
                                         inEdgeHeight, inEdgeSlope, inRaise);
    long* bounds[] = {ioLeft, ioRight, ioTop, ioBottom};
    int values[4], *out[4] = {};
    for (int i = 0; i < 4; ++i) {
        if (!bounds[i]) continue;
        values[i] = static_cast<int>(*bounds[i]);
        out[i] = values + i;
    }
    raiseGround(layer::as<ee_map*>(static_cast<EEMap*>(this)), out[0], out[1], out[2], out[3], inHeight, inSlope,
                inEdgeHeight, inEdgeSlope, inRaise);
    for (int i = 0; i < 4; ++i) if (out[i]) *bounds[i] = values[i];
}

extern "C" int patch_mesh_set_color_set(EditorColor hook, EditorColor *original)
{
    if (!hook || !original) return 0;
    *original = [](void* mesh, unsigned long x, unsigned long y, unsigned long set) {
        sNext_mesh_set_color_set(static_cast<GETerrainMesh*>(mesh), x, y, set);
    };
    setEditorColor = hook;
    return 1;
}

extern "C" int patch_mesh_set_water_color_set(EditorWater hook, EditorWater *original)
{
    if (!hook || !original) return 0;
    *original = [](void* mesh, unsigned long x, unsigned long y) {
        sNext_mesh_set_water_color_set(static_cast<GETerrainMesh*>(mesh), x, y);
    };
    setEditorWater = hook;
    return 1;
}

void EEEditorColorSet(GETerrainMesh* inMesh, unsigned long inX, unsigned long inY, unsigned long inSet)
{
    if (setEditorColor) setEditorColor(inMesh, inX, inY, inSet);
    else sNext_mesh_set_color_set(inMesh, inX, inY, inSet);
}

void EEEditorWaterColorSet(GETerrainMesh* inMesh, unsigned long inX, unsigned long inY)
{
    if (setEditorWater) setEditorWater(inMesh, inX, inY);
    else sNext_mesh_set_water_color_set(inMesh, inX, inY);
}

// The native continent query reports typed identifiers instead of printing object storage.
extern "C" int native_test_path_area(int x, int y, unsigned ids[5])
{
    const auto* area = gContinentManager.GetPathAreaAt(EETileLocation(x, y));
    if (!area) return 0;
    ids[0] = area->mID;
    ids[1] = area->GetLandMassID();
    ids[2] = area->GetWaterBodyID();
    ids[3] = area->GetSurfaceRegionID();
    ids[4] = area->GetSpaceRegionID();
    return 1;
}
