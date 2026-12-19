// Age of AI on OpenEE64: the names of his game/api/random_map.c (and gen/random_map.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <mbstring.h>
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/GELine.h"
#include "lle/UITextLabel.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GE3DLine.h"
#include "lle/GEPhysicalModel.h"
#include "lle/PIMModule.h"
#include "lle/U2DPoint.h"
#include "lle/U2DFractal.h"
#include "lle/UResourceFile.h"
#include "ee/EmpireEarth.h"
#include "ee/EEModDataFiles.h"
#include "platform/PlatString.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEUnitClassIDs.h"
#include "ee/EEUCLandCitizen.h"
#include "ee/EEUserInterface.h"
#include "ee/EEGameOptions.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEGlobalConstants.h"
#include "ee/EEModOverride.h"
#include <math.h>
#include <vector>
#include <utility>
#include "lle/GEVector.h"
#include "lle/GE3DPlane.h"
#include "lle/GETextureSet.h"
#include "lle/U2DRectangle.h"
#include "lle/URandom.h"
#include "lle/FSFile.h"
#include "ee/EETileLocation.h"
#include "ee/EETileCoordinate.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEEffectsTable.h"
#include "ee/EEMiniMap.h"
#include "ee/EEGraphics.h"
#include "ee/EETerrainColorTable.h"
#include "ee/EEPersistentTag.h"
#include "lle/UWideString.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

static bool GroundSetHasPoint(EEMap* inMap, int inX, int inY)
{
    return inY >= 0 && inY <= inMap->mSize
        && inMap->mTerrainMesh.GetIsValidPoint(static_cast<unsigned long>(inX), static_cast<unsigned long>(inY));
}

extern "C" void map_ground_set(ee_map *map, const float *h)
{
    EEMap* theMap = layer::obj<EEMap>(map);
    GETerrainMesh& theMesh = theMap->mTerrainMesh;
    int n = layer::as<int>(theMap->mSize);
    for (int y = 0; y <= n; y++) {
        for (int x = 0; x <= n; x++) {
            if (!GroundSetHasPoint(theMap, x, y))
                continue;
            float z = h[y * (n + 1) + x];
            theMesh.SetZ(static_cast<unsigned long>(x), static_cast<unsigned long>(y), z);
            if (z < 0)
                theMesh.SetWaterColorSet(static_cast<unsigned long>(x), static_cast<unsigned long>(y));
        }
    }
    for (int y = 0; y <= n; y++) {
        for (int x = 0; x <= n; x++) {
            if (!GroundSetHasPoint(theMap, x, y))
                continue;
            theMesh.ComputeVertexNormal(static_cast<unsigned long>(x), static_cast<unsigned long>(y));
            EETile* theTile = x < n && y < n ? theMap->mTiles[y * n + x] : NULL;
            if (theTile == NULL || !GroundSetHasPoint(theMap, x + 1, y) || !GroundSetHasPoint(theMap, x, y + 1)
                || !GroundSetHasPoint(theMap, x + 1, y + 1))
                continue;
            float lo = h[y * (n + 1) + x];
            if (h[y * (n + 1) + x + 1] < lo)
                lo = h[y * (n + 1) + x + 1];
            if (h[(y + 1) * (n + 1) + x] < lo)
                lo = h[(y + 1) * (n + 1) + x];
            if (h[(y + 1) * (n + 1) + x + 1] < lo)
                lo = h[(y + 1) * (n + 1) + x + 1];
            // his store of the tile's byte 3; ours keeps the space bit
            if (theMesh.GetIsValidTile(static_cast<unsigned long>(x), static_cast<unsigned long>(y)))
                theMesh.SetWaterInfo(static_cast<unsigned long>(x), static_cast<unsigned long>(y), lo < 0 ? 1 : 0);
            theTile->mHeight = lo;
        }
    }
    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            if (theMap->mTiles[y * n + x] != NULL)
                theMesh.ComputeShorelines(static_cast<unsigned long>(x), static_cast<unsigned long>(y));
        }
    }
}

// The retail spec calls type 0x16e the camera marker. The engine's LevelGround
// and EEUnitClassIDs.h call that same type the volcano.
extern "C" int building_keeps_ground(int id)
{
    return id == kUnitTypeFarm || id == kUnitTypeVolcano || id == kUnitTypeGranary || id == kUnitTypeGranaryImproved;
}

extern "C" void mesh_set_z(void *mesh, unsigned long x, unsigned long y, float z)
{
    layer::obj<GETerrainMesh>(mesh)->SetZ(x, y, z);
}

extern "C" void mesh_compute_normal(void *mesh, unsigned long x, unsigned long y)
{
    layer::obj<GETerrainMesh>(mesh)->ComputeVertexNormal(x, y);
}

extern "C" void mesh_compute_shorelines(void *mesh, unsigned long x, unsigned long y)
{
    layer::obj<GETerrainMesh>(mesh)->ComputeShorelines(x, y);
}

extern "C" int setup_get_start_epoch(const ee_setup *o)
{
    return layer::as<int>(layer::obj<EEGameOptions>(o)->GetEpochStart());
}

extern "C" int setup_get_variant(const ee_setup *o)
{
    return layer::as<int>(layer::obj<EEGameOptions>(o)->GetVariant());
}

extern "C" void map_types_add(const char *name, const char *title, const char *generator)
{
    EERMGenerator entry;
    entry.mName = name;
    entry.mDisplayName = title;
    entry.mModuleName = generator;
    EERandomMap::sRandomMapGenerators.push_back(entry);
}

// The caller supplies physics units. Both games use the three-argument LoadCargo.
extern "C" int unit_board(ee_unit *h, ee_unit *cargo, int force)
{
    return layer::as<int>(layer::obj<EEComplexUnit>(h)->LoadCargo(layer::obj<EEComplexUnit>(cargo), force != 0, false));
}

extern "C" void unit_set_yaw(ee_unit *o, float v)
{
    layer::obj<EEComplexUnit>(o)->mOrientation.SetYaw(v);
}

// The C caller may pass a float array. SetOrientationYPR writes just the rotation,
// retaining the translation column and the last row of the caller's transformation.
extern "C" void transform_orient(void *t, float yaw, float pitch, float roll)
{
    GETransformation rotation(false);
    rotation.SetOrientationYPR(yaw, pitch, roll);
    for (int row = 0; row < 3; ++row)
        memcpy(static_cast<unsigned char*>(t) + row * sizeof rotation.mMatrix[0], rotation.mMatrix[row], 3 * sizeof(float));
}

extern "C" const char *map_type_name_text(const ee_map_type *t)
{
    return layer::obj<EERMGenerator>(t)->mName;
}

extern "C" ee_map_type *map_types_at(unsigned i)
{
    auto& types = EERandomMap::sRandomMapGenerators;
    return i < types.size() ? layer::as<ee_map_type *>(&types[i]) : nullptr;
}

extern "C" unsigned map_types_count(void)
{
    return layer::as<unsigned>(EERMGetNumberOfGenerators());
}

// over: EERandomMap::CreateRandomMap
// EERandomMap::CreateRandomMap (the static one of seven parameters): his patch_random_map_create
extern "C" { typedef int (*random_map_create_hook)(ee_setup *, void *, int, void *, uint32_t, ee_map *, float *); }
static random_map_create_hook sHook_random_map_create;
// his installer counts the game's two calls of the function (the game start's and the scenario editor's): the one override stands for both
extern "C" int patch_random_map_create(random_map_create_hook h, int *of) { sHook_random_map_create = h; if (of != NULL) *of += 2; return 2; }
extern "C" long (*sNext_random_map_create)(EEGameOptions*, std::vector<EEPlayer*>&, unsigned long, const UWideString&, unsigned long, EEMap*, GE3DPoint&) __asm__(EE_MOD_DECORATED("?CreateRandomMap@EERandomMap@@SAJPEAVEEGameOptions@@AEAV?$vector@PEAVEEPlayer@@V?$allocator@PEAVEEPlayer@@@std@@@std@@KAEBVUWideString@@KPEAVEEMap@@AEAVGE3DPoint@@@Z$next", AGE_NEXT_random_map_create));
static_assert(sizeof(GE3DPoint) == 3 * sizeof(float), "his start is three floats: x, y, the ground's height");
long EERandomMap::CreateRandomMap(EEGameOptions* inOptions, std::vector<EEPlayer*>& inPlayers, unsigned long inPlayer, const UWideString& inGenerator, unsigned long inSeed, EEMap* inMap, GE3DPoint& outLocation)
{
    if (sHook_random_map_create == NULL)
        return sNext_random_map_create(inOptions, inPlayers, inPlayer, inGenerator, inSeed, inMap, outLocation);
    // his players and name are the vector and the string themselves, his start the point's three floats
    return static_cast<long>(sHook_random_map_create(layer::as<ee_setup *>(inOptions), layer::give<void *>(inPlayers), static_cast<int>(inPlayer), layer::give<void *>(inGenerator), static_cast<uint32_t>(inSeed), layer::as<ee_map *>(inMap), layer::give<float *>(outLocation)));
}
extern "C" int random_map_create(ee_setup *setup, void *players, int human, void *name, uint32_t seed, ee_map *map, float *start) { return static_cast<int>(sNext_random_map_create(layer::obj<EEGameOptions>(setup), *layer::obj<std::vector<EEPlayer*> >(players), static_cast<unsigned long>(human), *layer::obj<const UWideString>(name), static_cast<unsigned long>(seed), layer::obj<EEMap>(map), *layer::obj<GE3DPoint>(start))); }

// over: EERandomMap::Initialize
// The C hook loads through the next handler before appending to the sorted list.
// The FSFileSpec stays borrowed and const across the round trip.
extern "C" { typedef int (*random_map_types_load_hook)(void *); }
static random_map_types_load_hook sHook_random_map_types_load;
extern "C" int patch_random_map_types_load(random_map_types_load_hook hook)
{
    if (!hook || (sHook_random_map_types_load && sHook_random_map_types_load != hook))
        return 0;
    sHook_random_map_types_load = hook;
    return 1;
}

extern "C" long (*sNext_random_map_types_load)(const FSFileSpec&) __asm__(EE_MOD_DECORATED("?Initialize@EERandomMap@@SAJAEBVFSFileSpec@@@Z$next", AGE_NEXT_random_map_types_load));

// The C hook only forwards its opaque path and branches on success.
// Preserve the complete native status even when its low 32 bits are zero.
struct MapListCall {
    const FSFileSpec& directory;
    long status = 0;
};

long EERandomMap::Initialize(const FSFileSpec& inDirectory)
{
    if (!sHook_random_map_types_load)
        return sNext_random_map_types_load(inDirectory);
    MapListCall call{inDirectory};
    int result = sHook_random_map_types_load(&call);
    return call.status ? call.status : result;
}

extern "C" int random_map_types_load(void *path)
{
    auto& call = *static_cast<MapListCall*>(path);
    call.status = sNext_random_map_types_load(call.directory);
    return call.status != 0;
}

// over: EERandomMap::Generate
// EERandomMap::Generate: his patch_random_map_generate
extern "C" { typedef int (*random_map_generate_hook)(ee_random_map *); }
static random_map_generate_hook sHook_random_map_generate;
extern "C" int patch_random_map_generate(random_map_generate_hook h) { sHook_random_map_generate = h; return 1; }
extern "C" long (*sNext_random_map_generate)(EERandomMap*) __asm__(EE_MOD_DECORATED("?Generate@EERandomMap@@QEAAJXZ$next", "_ZN11EERandomMap8GenerateEv$next"));
long EERandomMap::Generate() { if (sHook_random_map_generate == NULL) return sNext_random_map_generate(this); return static_cast<long>(sHook_random_map_generate(layer::as<ee_random_map *>(this))); }
extern "C" int random_map_generate(ee_random_map *random_map) { return static_cast<int>(sNext_random_map_generate(layer::obj<EERandomMap>(random_map))); }

extern "C" int terrain_is_land(const ee_terrain *t)
{
    long theType = layer::obj<EETerrainTable>(t)->mTerrainType;
    return theType != kTerrainDeepWater && theType != kTerrainShallowWater && theType != kTerrainCliff;
}
