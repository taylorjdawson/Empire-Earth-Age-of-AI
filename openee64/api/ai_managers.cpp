// Age of AI on OpenEE64: the names of his game/api/ai_managers.c (and gen/ai_managers.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <vector>
#include <deque>
#include <map>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEViewport.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSFile.h"
#include "lle/USingleton.h"
#include "ee/EmpireEarth.h"
#include "ee/EEPhysics.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEEvent.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPResearchManager.h"
#include "ee/EEAIRandom.h"
#include "ee/EEModOverride.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIForest.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGLoadTransport.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EECPBuildManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPPersonnel.h"
#include "ee/EEWheel.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEModManager.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModOwnNumbers.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIKindIDs.h"
#include "ee/EETown.h"
#include "ee/EEAIChokePoint.h"
#include "ee/EEAEManager.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUGLocation.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAGTask.h"
#include "ee/EECPUnitRequirement.h"
#include "ee/EECPCombatStrategy.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include "ee/EEAIFOSubGroupFilter.h"
#include <EEAIFunctionObjects.h>
#include "ee/EEModOverride.h"
#include "api/layer.h"

// his deque of epoch e's build requests (read by game/world.c's build_queue_count / build_queue_entry, below):
// OpenEE64 keeps them in a vector by epoch, NULL past it
extern "C" uint8_t *build_mgr_queue_at(const ee_build_mgr *bm, int e)
{
    EECPBuildManager* theManager = layer::obj<EECPBuildManager>(bm);
    return e >= 0 && static_cast<size_t>(e) < theManager->mQueues.size()
        ? reinterpret_cast<uint8_t *>(&theManager->mQueues[static_cast<size_t>(e)]) : NULL;
}

// a build queue's entries (his game/world.c build_queue_count, build_queue_entry): the EECPBuildQueue read as itself,
// entry i from the front narrowed to his {type, x, y}, NULL past the end
extern "C" unsigned build_queue_count(const void *dq)
{
    return dq != NULL ? static_cast<unsigned>(static_cast<const EECPBuildQueue*>(dq)->size()) : 0;
}
extern "C" int *build_queue_entry(const void *dq, unsigned i, int *out)
{
    const EECPBuildQueue* theQueue = static_cast<const EECPBuildQueue*>(dq);
    if (theQueue == NULL || i >= theQueue->size())
        return NULL;
    const EECPBuildRequest& theRequest = (*theQueue)[i];
    out[0] = static_cast<int>(theRequest.first);
    out[1] = static_cast<int>(theRequest.second.mX);
    out[2] = static_cast<int>(theRequest.second.mY);
    return out;
}

// one building of type into its epoch's queue as the AI's own requests make it: retail's request(type, 1, 0), appended
// without the duplicate test, its cost added to the demand. His g_on_build_ask (econ.c's census of who asks, test
// games only) is not told: it is internal to the C unit
extern "C" void build_mgr_request_one(ee_build_mgr *bm, int type)
{
    layer::obj<EECPBuildManager>(bm)->QueueBuilding(static_cast<unsigned long>(type), true, false);
}

// entry {type, x, y} at the back of epoch e's build queue, as retail's deque push_back (0x468C37) does it: no duplicate
// test, no cost reserved. An epoch past OpenEE64's queues adds nothing (retail wrote past its 14)
extern "C" void build_mgr_queue_add(ee_build_mgr *bm, int e, int *entry)
{
    EECPBuildManager* theManager = layer::obj<EECPBuildManager>(bm);
    if (e < 0 || static_cast<size_t>(e) >= theManager->mQueues.size())
        return;
    long theX = entry[1];
    long theY = entry[2];
    theManager->mQueues[e].push_back(EECPBuildRequest(static_cast<unsigned long>(entry[0]), U2DPoint<long>(theX, theY)));
}

extern "C" uint8_t civ_mgr_get_flag(const ee_civ_mgr *cm, int i)
{
    const EECPCivilizationManager* theManager = layer::obj<EECPCivilizationManager>(cm);
    bool theFlag = false;
    switch (i) {
    case 0: theFlag = theManager->mBuildingCountsChecked; break;
    case 1: theFlag = theManager->mFirstUpdateDone; break;
    case 2: theFlag = theManager->mEpochResearchRequested; break;
    case 3: theFlag = theManager->mB7B; break;
    case 4: theFlag = theManager->mAdvancingEpoch; break;
    case 5: theFlag = theManager->mScheduleEpochAdvance; break;
    case 6: theFlag = theManager->mEpochAdvanceEnabled; break;
    case 7: theFlag = theManager->mBuildingCountsEnabled; break;
    case 8: theFlag = theManager->mMoraleBuildingsEnabled; break;
    }
    return theFlag ? 1 : 0;
}

extern "C" uint32_t civ_mgr_get_timer(const ee_civ_mgr *cm, int i)
{
    const EECPCivilizationManager* theManager = layer::obj<EECPCivilizationManager>(cm);
    switch (i) {
    case 0: return layer::as<uint32_t>(theManager->mNextEpochAdvanceTime);
    case 1: return layer::as<uint32_t>(theManager->mLastCountCheck);
    case 2: return layer::as<uint32_t>(theManager->mNextRepairTime);
    case 3: return layer::as<uint32_t>(theManager->mNextGarrisonTime);
    case 4: return layer::as<uint32_t>(theManager->mNextFortressTime);
    case 5: return layer::as<uint32_t>(theManager->mNextMoraleBuildingTime);
    case 6: return layer::as<uint32_t>(theManager->mNextAirportSiteTime);
    }
    return 0;
}

extern "C" void civ_mgr_set_timer(ee_civ_mgr *cm, int i, uint32_t v)
{
    EECPCivilizationManager* theManager = layer::obj<EECPCivilizationManager>(cm);
    unsigned long theTime = layer::as<unsigned long>(v);
    switch (i) {
    case 0: theManager->mNextEpochAdvanceTime = theTime; break;
    case 1: theManager->mLastCountCheck = theTime; break;
    case 2: theManager->mNextRepairTime = theTime; break;
    case 3: theManager->mNextGarrisonTime = theTime; break;
    case 4: theManager->mNextFortressTime = theTime; break;
    case 5: theManager->mNextMoraleBuildingTime = theTime; break;
    case 6: theManager->mNextAirportSiteTime = theTime; break;
    }
}

// over: EECPResourceManager::FindResourceTarget
// over: EECPResourceManager::FindFarm
// over: EECPResourceManager::FindForestTarget
// EECPResourceManager's three searches for one citizen, in ONE unit: his patch_find_mine (FindResourceTarget),
// patch_find_food (FindFarm, the forage bush search) and patch_find_wood (FindForestTarget). They share the thread's
// note of its last search, by which the overseas mine search (his call site 5) is told from the others.
extern "C" {
typedef ee_unit *(*find_mine_hook)(ee_resource_mgr *, int, ee_unit *, uintptr_t);
typedef ee_unit *(*find_food_hook)(ee_resource_mgr *, uintptr_t, uintptr_t, ee_unit *);
typedef ee_unit *(*find_wood_hook)(ee_resource_mgr *, uintptr_t, ee_unit *);
}
static find_mine_hook sHook_find_mine;
static find_food_hook sHook_find_food;
static find_wood_hook sHook_find_wood;

// the thread's last search, when it was a mine search from the end (AssignGatherers' searches): its manager and
// resource; NULL after any other search
static thread_local EECPResourceManager* sMineSearchManager;
static thread_local long sMineSearchResource;
// his call site index while his mine hook runs: 5 the overseas search, -1 any other
static thread_local int sMineSite = -1;

// as his patch_calls: the sites are counted in *of; a site is taken only while it still calls the game's function,
// so the first hook stays (his test/trace.c installs a second one after sites.c)
extern "C" int patch_find_mine(find_mine_hook h, int *of)
{
    if (of != NULL)
        *of += 6;
    if (sHook_find_mine != NULL && sHook_find_mine != h)
        return 0;
    sHook_find_mine = h;
    return 6;
}
extern "C" int patch_find_food(find_food_hook h, int *of)
{
    if (of != NULL)
        *of += 6;
    if (sHook_find_food != NULL && sHook_find_food != h)
        return 0;
    sHook_find_food = h;
    return 6;
}
extern "C" int patch_find_wood(find_wood_hook h, int *of)
{
    if (of != NULL)
        *of += 2;
    if (sHook_find_wood != NULL && sHook_find_wood != h)
        return 0;
    sHook_find_wood = h;
    return 2;
}

extern "C" EEUnit* (*sNext_find_mine)(EECPResourceManager*, long, EEComplexUnit*, bool) __asm__(EE_MOD_DECORATED("?FindResourceTarget@EECPResourceManager@@QEAAPEAVEEUnit@@JPEAVEEComplexUnit@@_N@Z$next", "_ZN19EECPResourceManager18FindResourceTargetElP13EEComplexUnitb$next"));
extern "C" EEUnit* (*sNext_find_food)(EECPResourceManager*, bool, bool, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?FindFarm@EECPResourceManager@@QEAAPEAVEEUnit@@_N0PEAVEEComplexUnit@@@Z$next", "_ZN19EECPResourceManager8FindFarmEbbP13EEComplexUnit$next"));
extern "C" EEUnit* (*sNext_find_wood)(EECPResourceManager*, long, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?FindForestTarget@EECPResourceManager@@QEAAPEAVEEUnit@@JPEAVEEComplexUnit@@@Z$next", "_ZN19EECPResourceManager16FindForestTargetElP13EEComplexUnit$next"));

// his mine_site (dll/game/api/patching.c:81) on OpenEE64: which of the mine searches his hook is running for. The
// address he passes (a return address) says nothing here.
extern "C" int mine_site(uintptr_t) { return sMineSite; }

// serves hook_find_mine (patch_find_mine)
EEUnit* EECPResourceManager::FindResourceTarget(long inResource, EEComplexUnit* inUnit, bool inBackwards)
{
    // the overseas search of AssignGatherers: no unit given, straight after another mine search from the end of the
    // same manager and resource (the first search of a resource never follows one: each resource is searched once
    // a pass, and its first search finds no idle citizen only after another resource's search took them)
    bool theOverseas = inUnit == NULL && inBackwards && sMineSearchManager == this && sMineSearchResource == inResource;
    sMineSearchManager = (inBackwards && !theOverseas) ? this : NULL;
    sMineSearchResource = inResource;
    if (sHook_find_mine == NULL)
        return sNext_find_mine(this, inResource, inUnit, inBackwards);
    int theOuter = sMineSite;
    sMineSite = theOverseas ? 5 : -1;
    ee_unit* theResult = sHook_find_mine(layer::as<ee_resource_mgr *>(this), layer::as<int>(inResource), layer::as<ee_unit *>(inUnit), inBackwards ? 1 : 0);
    sMineSite = theOuter;
    return layer::as<EEUnit*>(theResult);
}
extern "C" ee_unit *resource_mgr_find_mine(ee_resource_mgr *o, int type, ee_unit *unit, uintptr_t rev) { return layer::as<ee_unit *>(sNext_find_mine(layer::obj<EECPResourceManager>(o), layer::as<long>(type), layer::as<EEComplexUnit*>(unit), (rev & 0xFF) != 0)); }

// serves hook_find_food (patch_find_food)
EEUnit* EECPResourceManager::FindFarm(bool inNeedsDropSite, bool inNear, EEComplexUnit* inUnit)
{
    sMineSearchManager = NULL;
    if (sHook_find_food == NULL)
        return sNext_find_food(this, inNeedsDropSite, inNear, inUnit);
    return layer::as<EEUnit*>(sHook_find_food(layer::as<ee_resource_mgr *>(this), inNeedsDropSite ? 1 : 0, inNear ? 1 : 0, layer::as<ee_unit *>(inUnit)));
}
extern "C" ee_unit *resource_mgr_find_food(ee_resource_mgr *o, uintptr_t need_drop, uintptr_t near_base, ee_unit *unit) { return layer::as<ee_unit *>(sNext_find_food(layer::obj<EECPResourceManager>(o), (need_drop & 0xFF) != 0, (near_base & 0xFF) != 0, layer::as<EEComplexUnit*>(unit))); }

// serves hook_find_wood (patch_find_wood)
EEUnit* EECPResourceManager::FindForestTarget(long inCount, EEComplexUnit* inUnit)
{
    sMineSearchManager = NULL;
    if (sHook_find_wood == NULL)
        return sNext_find_wood(this, inCount, inUnit);
    return layer::as<EEUnit*>(sHook_find_wood(layer::as<ee_resource_mgr *>(this), layer::as<uintptr_t>(inCount), layer::as<ee_unit *>(inUnit)));
}
extern "C" ee_unit *resource_mgr_find_wood(ee_resource_mgr *o, uintptr_t flag, ee_unit *unit) { return layer::as<ee_unit *>(sNext_find_wood(layer::obj<EECPResourceManager>(o), layer::as<long>(flag), layer::as<EEComplexUnit*>(unit))); }

// over: EECPCivilizationManager::GetFishingBoatClass
extern "C" { typedef int (*fish_type_hook)(ee_civ_mgr *); }
static fish_type_hook sHook_fish_type;
// his installer patches two call sites: it gives 2, and adds 2 to *of where one is given
extern "C" int patch_fish_type(fish_type_hook h, int *of)
{
    sHook_fish_type = h;
    if (of != NULL)
        *of += 2;
    return 2;
}
extern "C" long (*sNext_fish_type)(EECPCivilizationManager*) __asm__(EE_MOD_DECORATED("?GetFishingBoatClass@EECPCivilizationManager@@QEAAJXZ$next", "_ZN23EECPCivilizationManager19GetFishingBoatClassEv$next"));

// EECPCivilizationManager::GetFishingBoatClass: his patch_fish_type
long EECPCivilizationManager::GetFishingBoatClass()
{
    if (sHook_fish_type == NULL)
        return sNext_fish_type(this);
    return layer::as<long>(sHook_fish_type(layer::as<ee_civ_mgr *>(this)));
}

// the original his hook calls
extern "C" int civ_mgr_fish_type(ee_civ_mgr *civ_mgr)
{
    return layer::as<int>(sNext_fish_type(layer::obj<EECPCivilizationManager>(civ_mgr)));
}

// over: EECPUnitManager::FindBuilder
// EECPUnitManager::FindBuilder: his patch_pick_builder (WHO BUILDS)
extern "C" { typedef ee_unit *(*unit_mgr_pick_builder_fn)(ee_unit_mgr *, float *, int); }
static unit_mgr_pick_builder_fn sHook_pick_builder;
// his three call sites are our three callers: all of them hooked
extern "C" int patch_pick_builder(unit_mgr_pick_builder_fn h, int *of)
{
    sHook_pick_builder = h;
    if (of != NULL)
        *of += 3;
    return 3;
}
extern "C" EEComplexUnit* (*sNext_pick_builder)(EECPUnitManager*, GE2DPoint&, long) __asm__(EE_MOD_DECORATED("?FindBuilder@EECPUnitManager@@QEAAPEAVEEComplexUnit@@AEAVGE2DPoint@@J@Z$next", "_ZN15EECPUnitManager11FindBuilderER9GE2DPointl$next"));

// serves his hook_pick_builder: the place as his float[2] (GE2DPoint is two floats, x then y)
EEComplexUnit* EECPUnitManager::FindBuilder(GE2DPoint& inLocation, long inUnitClass)
{
    if (sHook_pick_builder == NULL)
        return sNext_pick_builder(this, inLocation, inUnitClass);
    return layer::as<EEComplexUnit*>(sHook_pick_builder(layer::as<ee_unit_mgr *>(this), layer::give<float *>(inLocation),
                                                        static_cast<int>(inUnitClass)));
}

// his deque of the gatherers of resource r (game/world.c's deque helpers read it)
extern "C" uint8_t *resource_mgr_list_at(const ee_resource_mgr *rm, int r)
{
    EECPResourceManager* theManager = layer::obj<EECPResourceManager>(rm);
    const int theLists = static_cast<int>(sizeof(theManager->mGatherers) / sizeof(theManager->mGatherers[0]));
    return r >= 0 && r < theLists ? reinterpret_cast<uint8_t *>(&theManager->mGatherers[r]) : NULL;
}

// "the original" his hook_pick_builder calls (the function underneath)
extern "C" ee_unit *unit_mgr_pick_builder(ee_unit_mgr *unit_mgr, float *pos, int type)
{
    return layer::as<ee_unit *>(sNext_pick_builder(layer::obj<EECPUnitManager>(unit_mgr), *reinterpret_cast<GE2DPoint*>(pos),
                                                   static_cast<long>(type)));
}

// over: EECPBuildManager::StartBuilding
// EECPBuildManager::StartBuilding: his patch_place (hook_place_game, the build manager's one placement of a queue entry)
extern "C" { typedef char (*build_mgr_place_fn)(ee_build_mgr *, int, int, int); }
static build_mgr_place_fn sHook_place;
extern "C" int patch_place(build_mgr_place_fn h) { sHook_place = h; return 1; }
extern "C" bool (*sNext_place)(EECPBuildManager*, EECPBuildRequest) __asm__(EE_MOD_DECORATED("?StartBuilding@EECPBuildManager@@QEAA_NU?$pair@KV?$U2DPoint@J@@@std@@@Z$next", AGE_NEXT_place));

// serves his hook_place_game: the request's type and tile as his (type, x, y)
bool EECPBuildManager::StartBuilding(EECPBuildRequest inRequest)
{
    if (sHook_place == NULL)
        return sNext_place(this, inRequest);
    return sHook_place(layer::as<ee_build_mgr *>(this), static_cast<int>(inRequest.first),
                       static_cast<int>(inRequest.second.mX), static_cast<int>(inRequest.second.mY)) != 0;
}

// "the original" his hook_place calls (the function underneath)
extern "C" char build_mgr_place(ee_build_mgr *build_mgr, int type, int x, int y)
{
    long theX = x;
    long theY = y;
    EECPBuildRequest theRequest(static_cast<unsigned long>(type), U2DPoint<long>(theX, theY));
    return sNext_place(layer::obj<EECPBuildManager>(build_mgr), theRequest) ? 1 : 0;
}

// over: EECPResourceManager::AssignGatherers
// EECPResourceManager::AssignGatherers: his patch_rm_assign_citizens (hook_assign_citizens, dll/eeaimod.c:207)
extern "C" { typedef char (*rm_assign_citizens_hook)(ee_resource_mgr *); }
static rm_assign_citizens_hook sHook_rm_assign_citizens;
extern "C" int patch_rm_assign_citizens(rm_assign_citizens_hook h) { sHook_rm_assign_citizens = h; return 1; }
extern "C" void (*sNext_rm_assign_citizens)(EECPResourceManager*) __asm__(EE_MOD_DECORATED("?AssignGatherers@EECPResourceManager@@QEAAXXZ$next", "_ZN19EECPResourceManager15AssignGatherersEv$next"));
void EECPResourceManager::AssignGatherers()
{
    if (sHook_rm_assign_citizens == NULL) {
        sNext_rm_assign_citizens(this);
        return;
    }
    sHook_rm_assign_citizens(layer::as<ee_resource_mgr *>(this));
}
// "the original" his hook calls (eeaimod.c:209, :216). Ours returns nothing: his char is 0 (he only hands it back,
// and the override drops it as the game's one caller does)
extern "C" char resource_mgr_assign_citizens(ee_resource_mgr *o)
{
    sNext_rm_assign_citizens(layer::obj<EECPResourceManager>(o));
    return 0;
}

// over: EECPUnitManager::StartProduction
// EECPUnitManager::StartProduction: his patch_train_units (the budget over every unit order of the game)
extern "C" { typedef uintptr_t (*unit_mgr_train_fn)(ee_unit_mgr *, int *, uintptr_t); }
static unit_mgr_train_fn sHook_train_units;
// his five call sites are our five callers: all of them hooked
extern "C" int patch_train_units(unit_mgr_train_fn h, int *of)
{
    sHook_train_units = h;
    if (of != NULL)
        *of += 5;
    return 5;
}
extern "C" bool (*sNext_train_units)(EECPUnitManager*, EECPUMRequest&, long&) __asm__(EE_MOD_DECORATED("?StartProduction@EECPUnitManager@@QEAA_NAEAUEECPUMRequest@@AEAJ@Z$next", "_ZN15EECPUnitManager15StartProductionER13EECPUMRequestRl$next"));

// his train_site (game/api/patching.c): which of the game's calls his train hook serves - 0 while the override below
// runs it for the game's own requests (the game's five callers are not told apart), -1 for the mod's own orders (his C
// calls hook_train_units itself). The address he passes, a return address, says nothing here
static thread_local int sTrainSite = -1;
extern "C" int train_site(uintptr_t)
{
    return sTrainSite;
}

// serves his train hook, entered here only for the game's own requests: the request as his int[4] (type, count,
// town, continent) and the count started as his unsigned, both copied back
bool EECPUnitManager::StartProduction(EECPUMRequest& inRequest, long& outMade)
{
    if (sHook_train_units == NULL)
        return sNext_train_units(this, inRequest, outMade);
    int theRequest[4];
    theRequest[0] = static_cast<int>(inRequest.mUnitClass);
    theRequest[1] = static_cast<int>(inRequest.mCount);
    theRequest[2] = static_cast<int>(inRequest.mTownID);
    theRequest[3] = static_cast<int>(inRequest.mContinent);
    unsigned theMade = static_cast<unsigned>(outMade);
    int theOuterSite = sTrainSite;
    sTrainSite = 0;
    uintptr_t theResult = sHook_train_units(layer::as<ee_unit_mgr *>(this), theRequest, reinterpret_cast<uintptr_t>(&theMade));
    sTrainSite = theOuterSite;
    inRequest.mUnitClass = static_cast<unsigned long>(theRequest[0]);
    inRequest.mCount = static_cast<unsigned long>(theRequest[1]);
    inRequest.mTownID = static_cast<long>(theRequest[2]);
    inRequest.mContinent = static_cast<unsigned short>(theRequest[3]);
    outMade = static_cast<long>(theMade);
    return (theResult & 0xFF) != 0;
}

// his deque of the unit requests of list i (read by game/world.c's um_request_count / um_request, below): OpenEE64
// keeps them in a vector by epoch, NULL past it
extern "C" uint8_t *unit_mgr_request_at(const ee_unit_mgr *um, int i)
{
    EECPUnitManager* theManager = layer::obj<EECPUnitManager>(um);
    return i >= 0 && static_cast<size_t>(i) < theManager->mRequests.size()
        ? reinterpret_cast<uint8_t *>(&theManager->mRequests[static_cast<size_t>(i)]) : NULL;
}

// a request list's entries (his game/world.c um_request_count, um_request): the std::deque<EECPUMRequest> read as
// itself, request i from the front narrowed to his {type, count, town, continent}, NULL past the end
extern "C" unsigned um_request_count(const void *dq)
{
    return dq != NULL ? static_cast<unsigned>(static_cast<const std::deque<EECPUMRequest>*>(dq)->size()) : 0;
}
extern "C" int *um_request(const void *dq, unsigned i, int *out)
{
    const std::deque<EECPUMRequest>* theRequests = static_cast<const std::deque<EECPUMRequest>*>(dq);
    if (theRequests == NULL || i >= theRequests->size())
        return NULL;
    const EECPUMRequest& theRequest = (*theRequests)[i];
    out[0] = static_cast<int>(theRequest.mUnitClass);
    out[1] = static_cast<int>(theRequest.mCount);
    out[2] = static_cast<int>(theRequest.mTownID);
    out[3] = static_cast<int>(theRequest.mContinent);
    return out;
}

// his deque of the unit manager's units of a type (game/world.c's deque helpers read it: every caller goes through
// deque_front / deque_count / deque_at), NULL when it has none, as retail's 0x48F8AF
extern "C" uint8_t *unit_mgr_type_list(ee_unit_mgr *unit_mgr, int type)
{
    static_assert(sizeof(std::deque<EEComplexUnit*>::value_type) == sizeof(void *), "his deque_at reads pointer-sized elements");
    return reinterpret_cast<uint8_t *>(layer::obj<EECPUnitManager>(unit_mgr)->GetUnits(layer::as<long>(type)));
}

// patch_train_town selects producers for the mod's negative town ID only. FindNearestTown
// has no override entry. Keep ordinary requests on the game's StartProduction chain.
extern "C" int native_economy_aoc()
{
    return gModManager.FindActive("unearthed.aoc") != NULL;
}

extern "C" ee_town *native_training_town()
{
    // The retail byte buffer cannot hold an EETown with native vectors and pointers.
    static EETown theTown(NULL, 0);
    return layer::as<ee_town *>(&theTown);
}
extern "C" void town_set_id(ee_town *o, int id)
{
    layer::obj<EETown>(o)->mTownID = id;
}
extern "C" ee_town *unit_town(ee_unit *unit)
{
    return layer::as<ee_town *>(layer::obj<EEComplexUnit>(unit)->FindNearestTown());
}

extern "C" { typedef ee_town *(*train_town_hook)(ee_unit *); }
static train_town_hook sHook_train_town;
extern "C" int patch_train_town(train_town_hook h)
{
    if (!h || (sHook_train_town && h != sHook_train_town))
        return 0;
    sHook_train_town = h;
    return 1;
}

// After the C budget and substitution checks, use the final technology's producers.
// Keep the game's maker order, queue sort, round robin and waiting counters. No
// continent fallback for a pin that lost its last eligible producer.
static bool TrainPinned(EECPUnitManager* manager, const EECPUMRequest& request, long& made)
{
    made = 0;
    const unsigned long type = request.mUnitClass;
    if (!request.mCount || type >= gUnitClassTableSize || !gUnitClassTable[type] ||
        !manager->mPlayer || !manager->mPlayer->mTechnologies)
        return false;
    const long tech = gUnitClassTable[type]->mTechnology;
    EETechTreeNode* node = manager->mPlayer->mTechnologies->Get(tech);
    if (!node || !node->mData)
        return false;
    std::vector<EEComplexUnit*> producers;
    for (unsigned long i = 0; i < node->mData->mUnitClasses.size(); ++i) {
        const unsigned long maker = node->GetUnitClass(i);
        if (maker >= gUnitClassTableSize || !gUnitClassTable[maker] || !gUnitClassTable[maker]->IsBuilding())
            continue;
        auto* units = manager->GetUnits(maker);
        if (!units)
            continue;
        for (EEComplexUnit* unit : *units) {
            if (unit && unit->mIsBuilt && sHook_train_town(layer::as<ee_unit *>(unit)) == native_training_town())
                producers.push_back(unit);
        }
    }
    if (producers.empty())
        return false;
    if (native_economy_aoc() && !producers.front()->GetUnitClass()->IsLandBuilding()) {
        producers.erase(std::remove_if(producers.begin(), producers.end(),
            [](EEComplexUnit* unit) { return !unit->mCargoRoom; }), producers.end());
        if (producers.empty())
            return false;
    }
    USort(producers.begin(), producers.end(), [](EEComplexUnit* a, EEComplexUnit* b) {
        return a->GetBuildQueueSize() < b->GetBuildQueueSize();
    });
    for (unsigned long i = 0; i < request.mCount; ++i)
        producers[i % producers.size()]->QueueResearch(tech, false);
    auto& waiting = manager->mWaitingCounts[type];
    if (request.mCount <= waiting)
        waiting -= request.mCount;
    made = static_cast<long>(request.mCount);
    if (made <= manager->mNumWaiting)
        manager->mNumWaiting -= made;
    manager->mNumInProduction += made;
    return true;
}

// "the original" his train code calls (the function underneath); b: his unsigned for the count started, or 0
extern "C" uintptr_t unit_mgr_train(ee_unit_mgr *unit_mgr, int *req, uintptr_t b)
{
    EECPUMRequest theRequest;
    theRequest.mUnitClass = static_cast<unsigned long>(req[0]);
    theRequest.mCount = static_cast<unsigned long>(req[1]);
    theRequest.mTownID = static_cast<long>(req[2]);
    theRequest.mContinent = static_cast<unsigned short>(req[3]);
    unsigned* theCount = reinterpret_cast<unsigned*>(b);
    long theMade = theCount != NULL ? static_cast<long>(*theCount) : 0;
    EECPUnitManager* manager = layer::obj<EECPUnitManager>(unit_mgr);
    const bool pinned = sHook_train_town && theRequest.mTownID < 0 &&
        theRequest.mTownID == layer::obj<EETown>(native_training_town())->mTownID;
    if (pinned && req[1] < 0)
        theRequest.mCount = 0;
    bool theResult = pinned ? TrainPinned(manager, theRequest, theMade) : sNext_train_units(manager, theRequest, theMade);
    req[0] = static_cast<int>(theRequest.mUnitClass);
    req[1] = static_cast<int>(theRequest.mCount);
    req[2] = static_cast<int>(theRequest.mTownID);
    req[3] = static_cast<int>(theRequest.mContinent);
    if (theCount != NULL)
        *theCount = static_cast<unsigned>(theMade);
    return theResult ? 1 : 0;
}

// THE RESEARCH MANAGER'S LISTS by index (his research_mgr_pool_* and research_mgr_epoch_*, dll/game/api/ai_managers.c
// on retail): the candidate techs (mCandidates) and each epoch's tech ids (mEpochIDs), std::vector<long>s read as
// themselves and narrowed to his int - one path on every build, where his int* could walk them only while a long is
// 4 bytes. Epoch -1 is the candidate list, as retail's lists lie (the candidates just before the epochs'); a list
// out of range has no entries
static const std::vector<long>* ResearchList(const ee_research_mgr* inManager, int inEpoch)
{
    const EECPResearchManager* theManager = layer::obj<EECPResearchManager>(inManager);
    if (inEpoch == -1)
        return &theManager->mCandidates;
    return inEpoch >= 0 && static_cast<size_t>(inEpoch) < theManager->mEpochIDs.size() ? &theManager->mEpochIDs[inEpoch]
                                                                                       : NULL;
}
static int ResearchListAt(const std::vector<long>* inList, int inIndex)
{
    return inList != NULL && inIndex >= 0 && static_cast<size_t>(inIndex) < inList->size()
        ? static_cast<int>((*inList)[static_cast<size_t>(inIndex)]) : 0;
}

extern "C" int research_mgr_pool_count(const ee_research_mgr *rs)
{
    return static_cast<int>(layer::obj<EECPResearchManager>(rs)->mCandidates.size());
}
extern "C" int research_mgr_pool_at(const ee_research_mgr *rs, int i)
{
    return ResearchListAt(ResearchList(rs, -1), i);
}
// candidate i out of the list, the rest moved up (as the game's planner takes one)
extern "C" void research_mgr_pool_remove(ee_research_mgr *rs, int i)
{
    std::vector<long>& theCandidates = layer::obj<EECPResearchManager>(rs)->mCandidates;
    if (i >= 0 && static_cast<size_t>(i) < theCandidates.size())
        theCandidates.erase(theCandidates.begin() + i);
}
extern "C" int research_mgr_epoch_count(const ee_research_mgr *rs, int e)
{
    const std::vector<long>* theList = ResearchList(rs, e);
    return theList != NULL ? static_cast<int>(theList->size()) : 0;
}
extern "C" int research_mgr_epoch_id(const ee_research_mgr *rs, int e, int i)
{
    return ResearchListAt(ResearchList(rs, e), i);
}

extern "C" void resource_mgr_assign(ee_resource_mgr *rm, ee_unit *u, ee_unit *site)
{
    layer::obj<EECPResourceManager>(rm)->SendToGather(layer::obj<EEComplexUnit>(u), layer::obj<EEUnit>(site), nullptr);
}

// EECPResourceManager::GetIdleFarms and GetUnfinishedFarms: his patch_farms (two hooks: the fields nobody works, the
// unfinished fields; unbuilt NULL: the fields only)
extern "C" { typedef void *(*farms_hook)(ee_resource_mgr *, uintptr_t, uintptr_t); }
static farms_hook sHook_farms;
static farms_hook sHook_unbuilt_farms;
// as his: each site asked for is counted in *of; the first hook stays
extern "C" int patch_farms(farms_hook h, farms_hook unbuilt, int *of)
{
    int theTaken = 0;
    if (of != NULL)
        *of += unbuilt != NULL ? 2 : 1;
    if (sHook_farms == NULL || sHook_farms == h) {
        sHook_farms = h;
        theTaken++;
    }
    if (unbuilt != NULL && (sHook_unbuilt_farms == NULL || sHook_unbuilt_farms == unbuilt)) {
        sHook_unbuilt_farms = unbuilt;
        theTaken++;
    }
    return theTaken;
}
extern "C" void (*sNext_farms)(EECPResourceManager*, long, std::vector<EEComplexUnit*>&) __asm__(EE_MOD_DECORATED("?GetIdleFarms@EECPResourceManager@@QEAAXJAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@@Z$next", AGE_NEXT_farms));
extern "C" void (*sNext_unbuilt_farms)(EECPResourceManager*, long, std::vector<EEComplexUnit*>&) __asm__(EE_MOD_DECORATED("?GetUnfinishedFarms@EECPResourceManager@@QEAAXJAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@@Z$next", AGE_NEXT_unbuilt_farms));

// his 'out' is the address of our std::vector<EEComplexUnit*>
void EECPResourceManager::GetIdleFarms(long inMax, std::vector<EEComplexUnit*>& outUnits)
{
    if (sHook_farms == NULL) {
        sNext_farms(this, inMax, outUnits);
        return;
    }
    sHook_farms(layer::as<ee_resource_mgr *>(this), layer::as<uintptr_t>(inMax), reinterpret_cast<uintptr_t>(&outUnits));
}
extern "C" void *resource_mgr_farms(ee_resource_mgr *o, uintptr_t count, uintptr_t out)
{
    sNext_farms(layer::obj<EECPResourceManager>(o), layer::as<long>(count), *reinterpret_cast<std::vector<EEComplexUnit*>*>(out));
    return NULL;
}

void EECPResourceManager::GetUnfinishedFarms(long inMax, std::vector<EEComplexUnit*>& outUnits)
{
    if (sHook_unbuilt_farms == NULL) {
        sNext_unbuilt_farms(this, inMax, outUnits);
        return;
    }
    sHook_unbuilt_farms(layer::as<ee_resource_mgr *>(this), layer::as<uintptr_t>(inMax), reinterpret_cast<uintptr_t>(&outUnits));
}
extern "C" void *resource_mgr_unbuilt_farms(ee_resource_mgr *o, uintptr_t count, uintptr_t out)
{
    sNext_unbuilt_farms(layer::obj<EECPResourceManager>(o), layer::as<long>(count), *reinterpret_cast<std::vector<EEComplexUnit*>*>(out));
    return NULL;
}

extern "C" void **resource_mgr_get_fish_begin(const ee_resource_mgr *o)
{
    return reinterpret_cast<void **>(layer::obj<EECPResourceManager>(o)->mFish.data());
}

extern "C" void **resource_mgr_get_fish_end(const ee_resource_mgr *o)
{
    std::vector<EEComplexUnit*>& theFish = layer::obj<EECPResourceManager>(o)->mFish;
    return reinterpret_cast<void **>(theFish.data() + theFish.size());
}

extern "C" uint32_t resource_mgr_get_timer(const ee_resource_mgr *rm, int i)
{
    const EECPResourceManager* theManager = layer::obj<EECPResourceManager>(rm);
    switch (i) {
    case 0: return layer::as<uint32_t>(theManager->mNextFishingBoatTime);
    case 1: return layer::as<uint32_t>(theManager->mTime170);
    case 2: return layer::as<uint32_t>(theManager->mNextWantedGatherersTime);
    case 3: return layer::as<uint32_t>(theManager->mNextAssignGatherersTime);
    case 4: return layer::as<uint32_t>(theManager->mNextResourceCheckTime);
    }
    return 0;
}

// EECPResourceManager::FindMines (it collects the animals to hunt): his patch_hunt
extern "C" { typedef void *(*hunt_hook)(ee_resource_mgr *, uintptr_t, uintptr_t, uintptr_t); }
static hunt_hook sHook_hunt;
// as his patch_calls: the sites are counted in *of; the first hook stays
extern "C" int patch_hunt(hunt_hook h, int *of)
{
    if (of != NULL)
        *of += 2;
    if (sHook_hunt != NULL && sHook_hunt != h)
        return 0;
    sHook_hunt = h;
    return 2;
}
extern "C" void (*sNext_hunt)(EECPResourceManager*, unsigned long, bool, std::vector<EEComplexUnit*>&) __asm__(EE_MOD_DECORATED("?FindMines@EECPResourceManager@@QEAAXK_NAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@@Z$next", AGE_NEXT_hunt));

// his 'out' is the address of our std::vector<EEComplexUnit*>
void EECPResourceManager::FindMines(unsigned long inCount, bool inNear, std::vector<EEComplexUnit*>& outUnits)
{
    if (sHook_hunt == NULL) {
        sNext_hunt(this, inCount, inNear, outUnits);
        return;
    }
    sHook_hunt(layer::as<ee_resource_mgr *>(this), layer::as<uintptr_t>(inCount), inNear ? 1 : 0, reinterpret_cast<uintptr_t>(&outUnits));
}
extern "C" void *resource_mgr_hunt(ee_resource_mgr *o, uintptr_t n, uintptr_t f, uintptr_t out)
{
    sNext_hunt(layer::obj<EECPResourceManager>(o), layer::as<unsigned long>(n), (f & 0xFF) != 0, *reinterpret_cast<std::vector<EEComplexUnit*>*>(out));
    return NULL;
}

// proposed for his list_filter (sites.c:354): the out vector's first element, one past its last, and cut to end at e
extern "C" ee_unit **unit_vec_begin(void *v)
{
    return reinterpret_cast<ee_unit **>(layer::obj<std::vector<EEComplexUnit*> >(v)->data());
}
extern "C" ee_unit **unit_vec_end(void *v)
{
    std::vector<EEComplexUnit*>* theUnits = layer::obj<std::vector<EEComplexUnit*> >(v);
    return reinterpret_cast<ee_unit **>(theUnits->data() + theUnits->size());
}
extern "C" void unit_vec_set_end(void *v, ee_unit **e)
{
    std::vector<EEComplexUnit*>* theUnits = layer::obj<std::vector<EEComplexUnit*> >(v);
    theUnits->resize(static_cast<size_t>(reinterpret_cast<EEComplexUnit**>(e) - theUnits->data()));
}

// his build plan (retail cm+8, econ.c cmd_plan: key the unit type, value the count) is mUnitCounts, a map, read as
// itself on every build (never its C++ library's tree nodes): the plan is the map, an entry the map's own pair, and
// the entry after one the next key's (his walk starts at the plan: this thread's map). After the last, the plan.
namespace {
thread_local const std::map<long, long>* sPlanWalked = nullptr;
ee_plan_node *PlanEntry(const std::map<long, long>* inMap, std::map<long, long>::const_iterator inAt)
{
    return inAt == inMap->end() ? reinterpret_cast<ee_plan_node *>(const_cast<std::map<long, long>*>(inMap))
                                : reinterpret_cast<ee_plan_node *>(const_cast<std::pair<const long, long>*>(&*inAt));
}
}

extern "C" ee_plan_node *civ_mgr_get_plan(const ee_civ_mgr *o)
{
    EECPCivilizationManager* theManager = layer::obj<EECPCivilizationManager>(o);
    sPlanWalked = &theManager->mUnitCounts;
    return reinterpret_cast<ee_plan_node *>(&theManager->mUnitCounts);
}

extern "C" ee_plan_node *plan_node_get_next(const ee_plan_node *o)
{
    const std::map<long, long>* theMap = sPlanWalked;
    if (!theMap)
        return nullptr;
    if (reinterpret_cast<const void *>(o) == theMap)
        return PlanEntry(theMap, theMap->begin());
    return PlanEntry(theMap, theMap->upper_bound(reinterpret_cast<const std::pair<const long, long>*>(o)->first));
}

// the plan entry's unit type (the map's key)
extern "C" int plan_node_get_unknown_c(const ee_plan_node *o)
{
    return static_cast<int>(reinterpret_cast<const std::pair<const long, long>*>(o)->first);
}

// the plan entry's count (the map's value)
extern "C" int plan_node_get_unknown_10(const ee_plan_node *o)
{
    return static_cast<int>(reinterpret_cast<const std::pair<const long, long>*>(o)->second);
}

// his wall_mgr_build_wall: his tiles (int[2]) as the points of longs BuildWall takes and may move - copied in and
// back, 8-byte longs on Linux and macOS
extern "C" void wall_mgr_build_wall(ee_wall_mgr *wall_mgr, int *from, int *to, int type, char flag)
{
    if (from == NULL || to == NULL)
        return;
    U2DPoint<long> theFrom, theTo;
    theFrom.mX = from[0], theFrom.mY = from[1];
    theTo.mX = to[0], theTo.mY = to[1];
    layer::obj<EECPWallManager>(wall_mgr)->EECPWallManager::BuildWall(theFrom, theTo, type, flag != 0);
    from[0] = static_cast<int>(theFrom.mX), from[1] = static_cast<int>(theFrom.mY);
    to[0] = static_cast<int>(theTo.mX), to[1] = static_cast<int>(theTo.mY);
}

// his build_gate: a gate at his tile (int[2]), which EEBuildGate takes as a point of longs and may move - copied in
// and back, 8-byte longs on Linux and macOS
extern "C" void build_gate(int *tile, int pi, int tech, int dir)
{
    if (tile == NULL)
        return;
    EETileCoordinate theTile;
    theTile.mX = tile[0], theTile.mY = tile[1];
    EEBuildGate(theTile, pi, tech, dir);
    tile[0] = static_cast<int>(theTile.mX), tile[1] = static_cast<int>(theTile.mY);
}

// over: EECPUnitManager::Update
// over: EECPUnitManager::GetWantedCitizens
// cz_install replaces only the request in the unit manager's update. The civilization
// manager's opening AddCosts asks the same question before that update starts.
extern "C" { typedef int (*citizens_wanted_hook)(ee_unit_mgr *); }
static citizens_wanted_hook sHook_citizens_wanted;
static thread_local EECPUnitManager* tCitizenRequest;
extern "C" int patch_citizens_wanted(citizens_wanted_hook h)
{
    if (!h || (sHook_citizens_wanted && sHook_citizens_wanted != h))
        return 0;
    sHook_citizens_wanted = h;
    return 1;
}

extern "C" void (*sNext_citizen_update)(EECPUnitManager*, unsigned long) __asm__(EE_MOD_DECORATED("?Update@EECPUnitManager@@QEAAXK@Z$next", AGE_NEXT_citizen_update));
extern "C" long (*sNext_citizens_wanted)(EECPUnitManager*) __asm__(EE_MOD_DECORATED("?GetWantedCitizens@EECPUnitManager@@QEAAJXZ$next", AGE_NEXT_citizens_wanted));
void EECPUnitManager::Update(unsigned long inTime)
{
    struct Restore {
        EECPUnitManager* previous;
        ~Restore() { tCitizenRequest = previous; }
    } scope{tCitizenRequest};
    tCitizenRequest = this;
    sNext_citizen_update(this, inTime);
}

long EECPUnitManager::GetWantedCitizens()
{
    if (!sHook_citizens_wanted || tCitizenRequest != this)
        return sNext_citizens_wanted(this);
    return sHook_citizens_wanted(layer::as<ee_unit_mgr *>(this));
}

extern "C" int unit_mgr_citizens_wanted(ee_unit_mgr *o)
{
    return layer::as<int>(sNext_citizens_wanted(layer::obj<EECPUnitManager>(o)));
}

// over: EECPIntelligencePlayerFile::CountUnit
// Keep the engine's predicate and any lower filter. The host's first-admission
// flag belongs to this Update invocation, including during nested observers.
extern "C" { typedef int (*intel_file_filter)(ee_player*, ee_intel_file*, ee_unit*, int, int); }
static intel_file_filter sIntelFilter;
extern "C" int patch_intel_file_hp(intel_file_filter filter)
{
    if (!filter || (sIntelFilter && sIntelFilter != filter))
        return 0;
    sIntelFilter = filter;
    return 1;
}
extern "C" bool (*sNext_intel_file_hp)(EECPIntelligencePlayerFile*, EEComputerPlayer*, EEUnit*, bool) __asm__(EE_MOD_DECORATED("?CountUnit@EECPIntelligencePlayerFile@@QEAA_NPEAVEEComputerPlayer@@PEAVEEUnit@@_N@Z$next", AGE_NEXT_intel_file_hp));
bool EECPIntelligencePlayerFile::CountUnit(EEComputerPlayer* inPlayer, EEUnit* inUnit, bool inFirst)
{
    const bool alive = sNext_intel_file_hp(this, inPlayer, inUnit, inFirst);
    if (!sIntelFilter || !inPlayer || mOwner != inPlayer)
        return alive;
    // Call even on a rejected head. Its coordinates may already be in mBounds.
    const int known = sIntelFilter(layer::as<ee_player *>(static_cast<EEPlayer*>(inPlayer)),
        layer::as<ee_intel_file *>(this), layer::as<ee_unit *>(inUnit), alive, inFirst);
    return alive && known;
}

// The retail trace treated the storage unit as an int and production as returning
// a machine word. Observe gather without round-tripping its pointers through C.
extern "C" void (*sNext_gather)(EECPResourceManager*, EEComplexUnit*, EEUnit*, EEUnit*)
    __asm__(EE_MOD_DECORATED("?SendToGather@EECPResourceManager@@QEAAXPEAVEEComplexUnit@@PEAVEEUnit@@1@Z$next", AGE_NEXT_gather));
extern "C" void (*sNext_train_citizens)(EECPUnitManager*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?BalanceProduction@EECPUnitManager@@QEAAXPEAVEEComplexUnit@@@Z$next", AGE_NEXT_train_citizens));

using GatherObserver = void (*)(ee_resource_mgr*, ee_unit*, ee_unit*);
using ProductionTrace = void (*)(ee_unit_mgr*, ee_unit*);
static GatherObserver testGather;
static ProductionTrace testProduction;

extern "C" int native_trace_orders(GatherObserver gather, ProductionTrace production)
{
    if (!gather || !production) return 0;
    testGather = gather;
    testProduction = production;
    return 2;
}

void EECPResourceManager::SendToGather(EEComplexUnit* inUnit, EEUnit* inResource, EEUnit* inStorage)
{
    if (testGather)
        testGather(layer::as<ee_resource_mgr*>(this), layer::as<ee_unit*>(inUnit),
                   layer::as<ee_unit*>(inResource));
    sNext_gather(this, inUnit, inResource, inStorage);
}

void EECPUnitManager::BalanceProduction(EEComplexUnit* inUnit)
{
    if (!testProduction) return sNext_train_citizens(this, inUnit);
    testProduction(layer::as<ee_unit_mgr*>(this), layer::as<ee_unit*>(inUnit));
}

extern "C" void native_balance_production(ee_unit_mgr *m, ee_unit *unit)
{
    sNext_train_citizens(layer::obj<EECPUnitManager>(m), layer::obj<EEComplexUnit>(unit));
}

// The list named "hunt" in the test pipe is the manager's mMines vector.
extern "C" ee_unit *native_test_hunt(ee_resource_mgr *m, unsigned i, unsigned *count)
{
    const auto& units = layer::obj<EECPResourceManager>(m)->mMines;
    if (count) *count = static_cast<unsigned>(units.size());
    return i < units.size() ? layer::as<ee_unit*>(units[i]) : nullptr;
}

extern "C" ee_unit *native_test_drop(const ee_zone *zone)
{
    return layer::as<ee_unit*>(layer::obj<EECPResourceCenter>(zone)->GetUnit());
}

extern "C" int native_trace_targets(uintptr_t out)
{
    const auto* units = reinterpret_cast<const std::vector<EEComplexUnit*>*>(out);
    return units ? static_cast<int>(units->size()) : 0;
}
