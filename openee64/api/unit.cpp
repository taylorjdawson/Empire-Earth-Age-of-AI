// Age of AI on OpenEE64: the names of his game/api/unit.c (and gen/unit.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSRestorable.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEGraphicObject.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEDoppelganger.h"
#include "ee/EEDoppelgangerManager.h"
#include <vector>
#include <math.h>
#include "lle/GE2DPoint.h"
#include "lle/U2DPoint.h"
#include "lle/FSFileSpec.h"
#include "ee/EEPhysics.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEModOverride.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <typeinfo>
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/GEModel.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEMiniMap.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCTransport.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "ee/EEAIContinentManager.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EETown.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EmpireEarth.h"
#include "ee/EEAIRandom.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEPathManager.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEGameSound.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUnitAction.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "ee/EEModEvents.h"
#include "ee/EEEffectManager.h"
#include "ee/EECameraControl.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAIForest.h"
#include "ee/EEEffectKindIDs.h"
#include "lle/ESChecksum.h"
#include "ee/EEGhostUnit.h"
#include "lle/GEViewport.h"
#include "ee/EEUnitPicker.h"
#include <map>
#include <deque>
#include <functional>
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GEBoundingBox.h"
#include "lle/FSFile.h"
#include "lle/UResourceFile.h"
#include "lle/USingleton.h"
#include "lle/UReferenceCounter.h"
#include "lle/LowLevelEngineCore.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEMathInline.h"
#include "ee/EETileCoordinate.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIAStarFastStorage.h"
#include "ee/EEAIAStarBoundedStorage.h"
#include "ee/EEAIAStarGraphStorage.h"
#include "ee/EEAIAStarGoalBase.h"
#include "ee/EEAIAStarGraphGoalBase.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIAStarPathfindingGoalBase.h"
#include "ee/EEAIAStarBoundedPathGoal.h"
#include "ee/EEAIAStarPathGraphGoal.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEAIPathGoalModifiers.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EEUCAmbient.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEDebugTrace.h"
#include "ee/EEGameVariant.h"
#include "ee/EERandomMapClass.h"
#include "ee/EECivilizationManager.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEFOFindNewTargetNearOldTarget.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEFOLocationScreenBase.h"
#include "ee/EEAIUnitTargetingTable.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModManager.h"
#include "ee/EESMObject.h"
#include "ee/EESMTConditionWrapper.h"
#include "ee/EESMTEffectWrapper.h"
#include "ee/EESMTrigger.h"
#include "ee/EESMCondition.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEAnimal.h"
#include "ee/EEFormation.h"
#include "ee/EEFCircle.h"
#include "ee/EEFInwardCircle.h"
#include "ee/EEHerd.h"
#include "ee/EEGlobalConstants.h"
#include "lle/GEOrientation.h"
#include "lle/GEMaterial.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEEffect2D.h"
#include "ee/EEEffect3D.h"
#include "ee/EEE3DBlastWave.h"
#include "ee/EEModSaveLayout.h"
#include "ee/EEUCUpgradeTable.h"
#include "EEDataText.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/FSPersistent.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEButtonObject.h"
#include "ee/EEUnitClassRecord.h"
#include "ee/EEDbObject.h"
#include "ee/EEDatabase.h"
#include "ee/EEUCAirAnimal.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EEUCBomb.h"
#include "ee/EEUCFortress.h"
#include "ee/EEUCHelicopter.h"
#include "ee/EEUCHelicopterPriest.h"
#include "ee/EEUCHelicopterTransport.h"
#include "ee/EEUCLand.h"
#include "ee/EEUCLandCitizen.h"
#include "ee/EEUCLandMilitaryHero.h"
#include "ee/EEUCLandPriest.h"
#include "ee/EEUCLandTransport.h"
#include "ee/EEUCMiningBuilding.h"
#include "ee/EEUCMissile.h"
#include "ee/EEUCNaval.h"
#include "ee/EEUCNavalBuilding.h"
#include "ee/EEUCNavalCitizen.h"
#include "ee/EEUCNavalPriest.h"
#include "ee/EEUCNavalTransport.h"
#include "ee/EEUCProjectile.h"
#include "ee/EEUCResource.h"
#include "ee/EEUCSeaAnimal.h"
#include "ee/EEUCSubmergedNaval.h"
#include "ee/EEUCTorpedo.h"
#include "ee/EEFOFindNewTargetInMeleeRange.h"
#include "lle/TSCriticalSection.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include <stdlib.h>
#include "ee/EEUnitTrigger.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGLoadTransport.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPBuildManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" char ballistic(ee_unit *u, ee_unit_stats *type, float *from, float *to, float *pitch)
{
    static_assert(sizeof(GE3DPoint) == 3 * sizeof(float), "his float[3] and our point differ in size");
    bool theReachable = EEGetBallisticPitch(layer::obj<EEComplexUnit>(u), layer::obj<EEUnitClassUpgrade>(type),
                                            reinterpret_cast<const GE3DPoint*>(from), reinterpret_cast<const GE3DPoint*>(to), pitch);
    return theReachable ? 1 : 0;
}

extern "C" int doppelganger_anim(ee_doppelganger *doppelganger)
{
    return layer::as<int>(layer::obj<EEDoppelganger>(doppelganger)->GetAnimation());
}

extern "C" uint8_t doppelganger_dead(ee_doppelganger *doppelganger)
{
    return layer::obj<EEDoppelganger>(doppelganger)->IsFoundation() ? 1 : 0;
}

extern "C" uint8_t doppelganger_finished(ee_doppelganger *doppelganger)
{
    return layer::obj<EEDoppelganger>(doppelganger)->IsBuilt() ? 1 : 0;
}

extern "C" int doppelganger_frame(ee_doppelganger *doppelganger)
{
    return layer::as<int>(layer::obj<EEDoppelganger>(doppelganger)->GetFrame());
}

extern "C" uint8_t doppelganger_has_transform(ee_doppelganger *doppelganger)
{
    return layer::obj<EEDoppelganger>(doppelganger)->IsComplex() ? 1 : 0;
}

extern "C" void doppelganger_transform(ee_doppelganger *doppelganger, void *out)
{
    layer::obj<EEDoppelganger>(doppelganger)->GetTransformation(*layer::obj<GETransformation>(out));
}

extern "C" char explored_by(ee_unit *site, ee_player *pl)
{
    EETile* theTile = static_cast<EETile*>(layer::obj<RTSUnit>(site)->mTile);
    return theTile->IsVisibleTo(layer::obj<EEPlayer>(pl)) ? 1 : 0;
}

void EEPreviewPlacement(const GE2DPoint& inLocation);

extern "C" void ghost_unit_preview(float *loc) {
    EEPreviewPlacement(GE2DPoint(loc[0], loc[1]));
}

extern "C" ee_unit **herd_get_members_begin(const ee_herd *o)
{
    return reinterpret_cast<ee_unit **>(layer::obj<EEHerd>(o)->mUnits.data());
}

extern "C" ee_unit **herd_get_members_end(const ee_herd *o)
{
    EEHerd* theHerd = layer::obj<EEHerd>(o);
    return reinterpret_cast<ee_unit **>(theHerd->mUnits.data() + theHerd->mUnits.size());
}

extern "C" char line_of_fire_at_game(uint32_t x, uint32_t y, uint32_t tx, uint32_t ty, ee_unit **blocker, uint32_t *p6, uint32_t *p7)
{
    long theX = 0;
    long theY = 0;
    // his tile numbers are ints passed as uint32: the sign kept where long is 8 bytes
    bool theResult = EEIsLineBlocked(layer::as<long>(layer::as<int32_t>(x)), layer::as<long>(layer::as<int32_t>(y)),
                                     layer::as<long>(layer::as<int32_t>(tx)), layer::as<long>(layer::as<int32_t>(ty)),
                                     layer::as<EEUnit**>(blocker), &theX, &theY);
    *p6 = layer::as<uint32_t>(theX);
    *p7 = layer::as<uint32_t>(theY);
    return layer::as<char>(theResult);
}

extern "C" char line_of_fire_game(ee_unit *shooter, ee_unit *target, ee_unit **blocker, uint32_t *p4, int *p5)
{
    long theX = 0;
    long theY = 0;
    bool theResult = EEIsLineToUnitBlocked(layer::obj<EEComplexUnit>(shooter), layer::obj<EEUnit>(target),
                                           layer::as<EEUnit**>(blocker), &theX, &theY);
    *p4 = layer::as<uint32_t>(theX);
    *p5 = layer::as<int>(theY);
    return layer::as<char>(theResult);
}

// over: EEUCBasicCitizen::FindNextResource
// EEUCBasicCitizen::FindNextResource: his patch_citizen_next_resource (the hunters' next animal)
extern "C" { typedef ee_unit *(*citizen_next_resource_fn)(ee_unit_type *, ee_unit *, ee_unit *, int, void *); }
static citizen_next_resource_fn sHook_citizen_next_resource;
// his two call sites are our two callers: both hooked
extern "C" int patch_citizen_next_resource(citizen_next_resource_fn h, int *of)
{
    sHook_citizen_next_resource = h;
    if (of != NULL)
        *of += 2;
    return 2;
}
extern "C" EEUnit* (*sNext_citizen_next_resource)(EEUCBasicCitizen*, EEComplexUnit*, EEUnit*, unsigned long, std::vector<EEUnit*>*) __asm__(EE_MOD_DECORATED("?FindNextResource@EEUCBasicCitizen@@QEAAPEAVEEUnit@@PEAVEEComplexUnit@@PEAV2@KPEAV?$vector@PEAVEEUnit@@V?$allocator@PEAVEEUnit@@@std@@@std@@@Z$next", AGE_NEXT_citizen_next_resource));

// serves his hook_citizen_next_resource
EEUnit* EEUCBasicCitizen::FindNextResource(EEComplexUnit* inUnit, EEUnit* inResource, unsigned long inKind, std::vector<EEUnit*>* ioUnits)
{
    if (sHook_citizen_next_resource == NULL)
        return sNext_citizen_next_resource(this, inUnit, inResource, inKind, ioUnits);
    return layer::as<EEUnit*>(sHook_citizen_next_resource(layer::as<ee_unit_type *>(this), layer::as<ee_unit *>(inUnit),
                                                          layer::as<ee_unit *>(inResource), static_cast<int>(inKind),
                                                          layer::as<void *>(ioUnits)));
}

// "the original" his hook_citizen_next_resource calls (the function underneath)
extern "C" ee_unit *citizen_next_resource(ee_unit_type *type, ee_unit *u, ee_unit *resource, int kind, void *excluded)
{
    return layer::as<ee_unit *>(sNext_citizen_next_resource(layer::obj<EEUCBasicCitizen>(type), layer::as<EEComplexUnit*>(u),
                                                            layer::as<EEUnit*>(resource), static_cast<unsigned long>(kind),
                                                            layer::as<std::vector<EEUnit*>*>(excluded)));
}

// over: EEReplaceUnit
// over: EEBuildGate
// over: ConvertEventUnits
// EEReplaceUnit serves two of his installers, each one call site of it: patch_gate_convert (the call in EEBuildGate)
// and patch_upgrade_convert (the call in ConvertEventUnits). Which caller is on the stack is counted in overrides of
// the two callers; every other call of EEReplaceUnit goes to the function underneath.
struct EEEventEffect;
extern "C" { typedef int (*unit_convert_hook)(ee_unit *, int, ee_unit_type *); }
static unit_convert_hook sHook_gate_convert;
static unit_convert_hook sHook_upgrade_convert;
static thread_local long tInBuildGate;
static thread_local long tInConvertEventUnits;
static thread_local EEComplexUnit* tConverted;   // what the function underneath gave his hook's call of the original
extern "C" int patch_gate_convert(unit_convert_hook h) { sHook_gate_convert = h; return 1; }
extern "C" int patch_upgrade_convert(unit_convert_hook h) { sHook_upgrade_convert = h; return 1; }
extern "C" EEComplexUnit* (*sNext_unit_convert)(EEComplexUnit*, unsigned long, EEUnitClass*) __asm__(EE_MOD_DECORATED("?EEReplaceUnit@@YAPEAVEEComplexUnit@@PEAV1@KPEAVEEUnitClass@@@Z$next", "_Z13EEReplaceUnitP13EEComplexUnitmP11EEUnitClass$next"));
extern "C" void (*sNext_build_gate)(EETileCoordinate&, long, long, long) __asm__(EE_MOD_DECORATED("?EEBuildGate@@YAXAEAV?$U2DPoint@J@@JJJ@Z$next", "_Z11EEBuildGateR8U2DPointIlElll$next"));
extern "C" long (*sNext_convert_event_units)(EEEventEffect*, long, long, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?ConvertEventUnits@@YAJPEAUEEEventEffect@@JJPEAVEEComplexUnit@@@Z$next", "_Z17ConvertEventUnitsP13EEEventEffectllP13EEComplexUnit$next"));

// his patch_gate_convert: the gate's five replacements happen while this is on the stack
void EEBuildGate(EETileCoordinate& inTile, long inPlayer, long inTechnology, long inDirection)
{
    tInBuildGate++;
    sNext_build_gate(inTile, inPlayer, inTechnology, inDirection);
    tInBuildGate--;
}

// his patch_upgrade_convert: a line upgrade's replacements happen while this is on the stack
long ConvertEventUnits(EEEventEffect* inEffect, long inPlayerIndex, long inID, EEComplexUnit* inUnit)
{
    tInConvertEventUnits++;
    long theResult = sNext_convert_event_units(inEffect, inPlayerIndex, inID, inUnit);
    tInConvertEventUnits--;
    return theResult;
}

// his hook_gate_convert or hook_upgrade_convert, by the caller; the unit handed back is the one the function
// underneath made (his hooks return the original's result as an int, which cannot hold a pointer here)
EEComplexUnit* EEReplaceUnit(EEComplexUnit* inUnit, unsigned long inPlayer, EEUnitClass* inClass)
{
    unit_convert_hook theHook = NULL;
    if (tInBuildGate > 0)
        theHook = sHook_gate_convert;
    else if (tInConvertEventUnits > 0)
        theHook = sHook_upgrade_convert;
    if (theHook == NULL)
        return sNext_unit_convert(inUnit, inPlayer, inClass);
    long theGate = tInBuildGate;
    long theEvent = tInConvertEventUnits;
    tInBuildGate = 0;               // a replacement made inside this one (GateReplaced) is not his site
    tInConvertEventUnits = 0;
    tConverted = NULL;
    theHook(layer::as<ee_unit *>(inUnit), layer::give<int>(inPlayer), layer::as<ee_unit_type *>(inClass));
    EEComplexUnit* theNew = tConverted;
    tInBuildGate = theGate;
    tInConvertEventUnits = theEvent;
    return theNew;
}

extern "C" int unit_convert(ee_unit *u, int pi, ee_unit_type *new_td)
{
    EEComplexUnit* theNew = sNext_unit_convert(layer::arg(u), layer::arg(pi), layer::arg(new_td));
    tConverted = theNew;
    return (int)(intptr_t)theNew;   // his int: only a token here, the override hands back tConverted
}

// over: EEUnitAction::Evaluate
// EEUnitAction::Evaluate: his patch_goalset_ask (his two call sites are the two calls in EEComplexUnit::AIStep, the only
// callers, so the function itself carries the hook)
extern "C" { typedef int (*goalset_ask_hook)(ee_ai_state *, ee_unit *, int *); }
static goalset_ask_hook sHook_goalset_ask;
// his installer counts its two call sites
extern "C" int patch_goalset_ask(goalset_ask_hook h, int *of)
{
    sHook_goalset_ask = h;
    if (of != NULL)
        *of += 2;
    return 2;
}
extern "C" long (*sNext_goalset_ask)(EEUnitAction*, EEComplexUnit*, EEUnitAction*&) __asm__(EE_MOD_DECORATED("?Evaluate@EEUnitAction@@QEAAJPEAVEEComplexUnit@@AEAPEAV1@@Z$next", "_ZN12EEUnitAction8EvaluateEP13EEComplexUnitRPS_$next"));
// the caller's place for the next action while his hook runs: his hook's out is an int, too small for a pointer of
// ours, and all he asks of it is whether it is 0
static thread_local EEUnitAction** tGoalsetAskNext;

// Serves hook_goalset_ask (landing.c). The game calls this with no object when a unit lost its action (AIStep after
// DropFinishedGoals): the object is only handed on, never read here
long EEUnitAction::Evaluate(EEComplexUnit* inUnit, EEUnitAction*& outAction)
{
    if (sHook_goalset_ask == NULL)
        return sNext_goalset_ask(this, inUnit, outAction);
    EEUnitAction** theOuter = tGoalsetAskNext;
    int theHasNext = 1;
    tGoalsetAskNext = &outAction;
    long theResult = layer::as<long>(sHook_goalset_ask(layer::as<ee_ai_state *>(this), layer::as<ee_unit *>(inUnit), &theHasNext));
    tGoalsetAskNext = theOuter;
    return theResult;
}

// the original his hook calls: the next action goes to the caller's place, and *out says whether there is one (read
// only when the answer is 1, as the game leaves the place unset otherwise)
extern "C" int ai_state_ask(ee_ai_state *ai_state, ee_unit *u, int *out)
{
    EEUnitAction* theNone = NULL;
    EEUnitAction** theNext = tGoalsetAskNext != NULL ? tGoalsetAskNext : &theNone;
    long theResult = sNext_goalset_ask(layer::obj<EEUnitAction>(ai_state), layer::arg(u), *theNext);
    if (out != NULL)
        *out = (theResult != 1 || *theNext != NULL) ? 1 : 0;
    return layer::as<int>(theResult);
}

// over: EEComplexUnit::FleeAfterCalamity
// Both ActionChanged implementations call this with 0 after casting. Preserve
// other long arguments verbatim, including any future expansion-specific flags.
extern "C" { typedef void (*cast_done_hook)(ee_unit*, char); }
static cast_done_hook sCastDone;
extern "C" int patch_cast_done(cast_done_hook hook)
{
    if (!hook || (sCastDone && sCastDone != hook))
        return 0;
    sCastDone = hook;
    return 1;
}

extern "C" void (*sNext_cast_done)(EEComplexUnit*, long)
    __asm__(EE_MOD_DECORATED("?FleeAfterCalamity@EEComplexUnit@@QEAAXJ@Z$next", AGE_NEXT_cast_done));

extern "C" int unit_after_cast(const ee_unit *u)
{
    return u && layer::obj<EEComplexUnit>(u)->GetCommandType() == kActionPostCalamityFlee;
}

extern "C" void unit_rest(ee_unit *u)
{
    EEComplexUnit* unit = layer::obj<EEComplexUnit>(u);
    unit->StartAction(kActionIdle);
    if (EEUnitClass* type = unit->GetUnitClass())
        type->ActionChanged(unit);
}

extern "C" void unit_cast_done(ee_unit *unit, char p)
{
    sNext_cast_done(layer::obj<EEComplexUnit>(unit), p);
}

void EEComplexUnit::FleeAfterCalamity(long inArg)
{
    if (!sCastDone || inArg != 0 || GetCommandType() != kActionPostCalamityFlee)
        return sNext_cast_done(this, inArg);
    sCastDone(layer::as<ee_unit*>(this), 0);
}

// over: EEUnitClass::ActionChanged
// The retail thunk identifies the installer only. Both editions dereference
// mGoalState before PathToGoal. Follow their exhausted-path branch on null.
static void (*sMoveGoal)(void);
extern "C" int patch_move_goal(void (*thunk)(void))
{
    if (!thunk || (sMoveGoal && sMoveGoal != thunk))
        return 0;
    sMoveGoal = thunk;
    return 1;
}

// Both editions call the unmarked UnitGoalDone in the idle case. The naval and space
// buildings forward it here. Keep the original action (including the expansion's) and
// mask only the hand-back of a held carrier. With another order queued the computer
// player already leaves it detached. Transports need the real flag for TransportIdle.
extern "C" { typedef int (*carrier_idle_filter)(ee_player *, ee_unit *); }
static carrier_idle_filter sKeepCarrier;
extern "C" int patch_carrier_idle(carrier_idle_filter keep)
{
    if (!keep || (sKeepCarrier && sKeepCarrier != keep))
        return 0;
    sKeepCarrier = keep;
    return 1;
}

// Carrier arrivals and movement recovery share the one ActionChanged entry.
// Recovery re-enters through the unit class so the idle rules still apply.
extern "C" void (*sNext_action_changed)(EEUnitClass*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?ActionChanged@EEUnitClass@@UEAAXPEAVEEComplexUnit@@@Z$next", AGE_NEXT_action_changed));

void EEUnitClass::ActionChanged(EEComplexUnit* inUnit)
{
    const auto action = inUnit->GetCommandType();
    if (sMoveGoal && action == kActionPrepareToMove && !inUnit->mGoalState) {
        inUnit->ReleaseHealEffect();
        inUnit->StartAction(kActionIdle);
        inUnit->GetUnitClass()->ActionChanged(inUnit);
        if (inUnit->mGoalState && !gWorldClearing)
            inUnit->mGoalState->SetStartTime(gPhysics->mGameTime);
        return;
    }

    if (sKeepCarrier && action == kActionIdle && inUnit->mIsDetachedFromAI &&
        inUnit->mPlayer && inUnit->mPlayer->mComputerPlayer == inUnit->mPlayer &&
        !inUnit->mGoalQueues.empty() && inUnit->mGoalQueues[0].mGoals.size() <= 1 &&
        sKeepCarrier(layer::as<ee_player *>(inUnit->mPlayer), layer::as<ee_unit *>(inUnit))) {
        inUnit->mIsDetachedFromAI = false;
        sNext_action_changed(this, inUnit);
        inUnit->mIsDetachedFromAI = true;
        return;
    }
    sNext_action_changed(this, inUnit);
}

// over: EEComplexUnit::GetInverseMaxVelocity
// EEComplexUnit::GetInverseMaxVelocity: his patch_ripple_speed (hook_ripple_speed; his one call site is its one caller, EEUnitClass::UpdateRipples)
extern "C" { typedef float (*ripple_speed_hook)(ee_unit *); }
static ripple_speed_hook sHook_ripple_speed;
extern "C" int patch_ripple_speed(ripple_speed_hook h) { sHook_ripple_speed = h; return 1; }
extern "C" float (*sNext_ripple_speed)(EEComplexUnit*) __asm__(EE_MOD_DECORATED("?GetInverseMaxVelocity@EEComplexUnit@@QEAAMXZ$next", "_ZN13EEComplexUnit21GetInverseMaxVelocityEv$next"));

// Serves hook_ripple_speed (groupmove.c): one over the top speed the ripple timer runs by
float EEComplexUnit::GetInverseMaxVelocity()
{
    if (sHook_ripple_speed == NULL)
        return sNext_ripple_speed(this);
    return sHook_ripple_speed(layer::as<ee_unit *>(this));
}

// the original his hook calls
extern "C" float unit_inv_speed(ee_unit *unit)
{
    return sNext_ripple_speed(layer::obj<EEComplexUnit>(unit));
}

// over: EEUnit::MoveTo
// EEUnit::MoveTo: his patch_set_tile
extern "C" { typedef void (*set_tile_hook)(ee_unit *, uint32_t, uint32_t, char); }
static set_tile_hook sHook_set_tile;
// his result is the call sites patched, their number added to *of: one function here stands for all of them
extern "C" int patch_set_tile(set_tile_hook h, int *of) { sHook_set_tile = h; if (of != NULL) *of += 1; return 1; }
extern "C" void (*sNext_set_tile)(EEUnit*, long, long, bool) __asm__(EE_MOD_DECORATED("?MoveTo@EEUnit@@QEAAXJJ_N@Z$next", "_ZN6EEUnit6MoveToEllb$next"));

// serves his hook_set_tile (dll/engine/offmap.c): a tile off the map brought back to the nearest tile on it
void EEUnit::MoveTo(long inX, long inY, bool inUpdateTiles)
{
    if (sHook_set_tile == NULL) {
        sNext_set_tile(this, inX, inY, inUpdateTiles);
        return;
    }
    sHook_set_tile(layer::as<ee_unit *>(this), static_cast<uint32_t>(inX), static_cast<uint32_t>(inY), inUpdateTiles ? 1 : 0);
}

// the original his hook calls; his unsigned tile through 32 signed bits (-10000 must stay -10000 where long is 64 bits)
extern "C" void unit_set_tile(ee_unit *unit, uint32_t x, uint32_t y, char link) { sNext_set_tile(layer::obj<EEUnit>(unit), static_cast<long>(static_cast<int32_t>(x)), static_cast<long>(static_cast<int32_t>(y)), link != 0); }

// over: EEComplexUnit::LastDereference
// EEComplexUnit::LastDereference: his patch_unit_release (hook_unit_release, dll/ai/attack.c:1955)
extern "C" { typedef void (*unit_release_hook)(ee_unit *); }
static unit_release_hook sHook_unit_release;
extern "C" int patch_unit_release(unit_release_hook h) { sHook_unit_release = h; return 1; }
extern "C" void (*sNext_unit_release)(EEComplexUnit*) __asm__(EE_MOD_DECORATED("?LastDereference@EEComplexUnit@@UEAAXXZ$next", "_ZN13EEComplexUnit15LastDereferenceEv$next"));
void EEComplexUnit::LastDereference()
{
    if (sHook_unit_release == NULL) {
        sNext_unit_release(this);
        return;
    }
    sHook_unit_release(layer::as<ee_unit *>(this));
}
// the original his hook calls
extern "C" void ee_complex_unit_release(ee_unit *o)
{
    sNext_unit_release(layer::obj<EEComplexUnit>(o));
}

// over: EECPPersonnel::UnloadTransport
// Retail declines the continent lookup inside this method. Leave the host's air, sea and space
// destination searches and random draws together, and skip all of them for a reserved ship.
extern "C" { typedef int (*idle_unload_filter)(ee_unit *); }
static idle_unload_filter sBlockIdleUnload;
extern "C" int patch_idle_unload(idle_unload_filter block) { sBlockIdleUnload = block; return block != NULL; }
extern "C" void (*sNext_idle_unload)(EECPPersonnel*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?UnloadTransport@EECPPersonnel@@QEAAXPEAVEEComplexUnit@@@Z$next", AGE_NEXT_idle_unload));
void EECPPersonnel::UnloadTransport(EEComplexUnit* inUnit)
{
    if (sBlockIdleUnload && sBlockIdleUnload(layer::as<ee_unit *>(inUnit)))
        return;
    sNext_idle_unload(this, inUnit);
}

// over: EECPResourceManager::FerryGatherers
// Only this caller of the unload constructor can be refused there. RequestFerry has already
// detached the ship. A refused allocation still returns true and advances the expansion timer.
extern "C" { typedef int (*ferry_gatherers_filter)(ee_unit *, int, int); }
static ferry_gatherers_filter sBlockFerry;
extern "C" int patch_ferry_gatherers(ferry_gatherers_filter block) { sBlockFerry = block; return block != NULL; }
extern "C" bool (*sNext_ferry_gatherers)(EECPResourceManager*, std::vector<EEComplexUnit*>&, EEComplexUnit*, EEUnit*) __asm__(EE_MOD_DECORATED("?FerryGatherers@EECPResourceManager@@QEAA_NAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@PEAVEEComplexUnit@@PEAVEEUnit@@@Z$next", AGE_NEXT_ferry_gatherers));
bool EECPResourceManager::FerryGatherers(std::vector<EEComplexUnit*>& inUnits, EEComplexUnit* inTransport, EEUnit* inResource)
{
    if (sBlockFerry && sBlockFerry(layer::as<ee_unit *>(inTransport), layer::as<int>(inResource->GetTileX()), layer::as<int>(inResource->GetTileY())))
        return true;
    return sNext_ferry_gatherers(this, inUnits, inTransport, inResource);
}

// over: EECPResourceManager::TransportIdle
// EECPResourceManager::TransportIdle: his patch_unload_retry_give (his one call site of the unit's give_goal is this
// function's queueing of the repeated unload)
extern "C" { typedef void (*unload_retry_give_hook)(ee_unit *, ee_goal *, int); }
static unload_retry_give_hook sHook_unload_retry_give;
extern "C" int patch_unload_retry_give(unload_retry_give_hook h) { sHook_unload_retry_give = h; return 1; }
extern "C" void (*sNext_unload_retry_give)(EECPResourceManager*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?TransportIdle@EECPResourceManager@@QEAAXPEAVEEComplexUnit@@@Z$next", "_ZN19EECPResourceManager13TransportIdleEP13EEComplexUnit$next"));

// Serves hook_unload_retry_give (landing.c): for a transport whose goal is an unload this is the game's own text,
// the new goal handed to his hook where the game queues it (he queues or deletes it); every other case is the
// function underneath. The goal's kind stands for its class: only EEUGUnloadTransport is made with it
void EECPResourceManager::TransportIdle(EEComplexUnit* inUnit)
{
    EEUnitGoal* theActive = inUnit->mActiveGoal;
    if (sHook_unload_retry_give == NULL || theActive == NULL || theActive->mKind != kGoalUnloadTransport) {
        sNext_unload_retry_give(this, inUnit);
        return;
    }
    EEUGUnloadTransport* theUnload = static_cast<EEUGUnloadTransport*>(theActive);
    if (inUnit->GetNumCargoUnits() > 0 && inUnit->mIsDetachedFromAI) {
        // (a goal that cannot unload there is left as the game leaves it)
        EEUGUnloadTransport* theGoal = new EEUGUnloadTransport(inUnit, theUnload->mDestination.GetX(), theUnload->mDestination.GetY(), true);
        if (theGoal->CanUnloadAtDestination())
            sHook_unload_retry_give(layer::as<ee_unit *>(inUnit), layer::as<ee_goal *>(theGoal), 0);
    }
}

// over: EEBuildWallGhosts
// EEBuildWallGhosts: his patch_wall_ghosts (his one call site is its one caller, EEPreviewWall)
extern "C" { typedef void (*wall_ghosts_hook)(ee_tile_vec *, void *, uint32_t, ee_player *, float); }
static wall_ghosts_hook sHook_wall_ghosts;
extern "C" int patch_wall_ghosts(wall_ghosts_hook h) { sHook_wall_ghosts = h; return 1; }
extern "C" void (*sNext_wall_ghosts)(std::vector<EETileCoordinate>&, std::vector<long>&, long, EEPlayer*, float) __asm__(EE_MOD_DECORATED("?EEBuildWallGhosts@@YAXAEAV?$vector@V?$U2DPoint@J@@V?$allocator@V?$U2DPoint@J@@@std@@@std@@AEAV?$vector@JV?$allocator@J@std@@@2@JPEAVEEPlayer@@M@Z$next", AGE_NEXT_wall_ghosts));
void EEBuildWallGhosts(std::vector<EETileCoordinate>& inTiles, std::vector<long>& inCorners, long inTechnology, EEPlayer* inPlayer, float inRotation)
{
    if (sHook_wall_ghosts == NULL || inTechnology < 0 || inTechnology > UINT32_MAX) {
        sNext_wall_ghosts(inTiles, inCorners, inTechnology, inPlayer, inRotation);
        return;
    }
    sHook_wall_ghosts(layer::give<ee_tile_vec *>(inTiles), layer::give<void *>(inCorners), layer::give<uint32_t>(inTechnology), layer::as<ee_player *>(inPlayer), inRotation);
}
extern "C" void wall_ghosts(ee_tile_vec *tiles, void *codes, uint32_t tech, ee_player *pl, float rotation) { sNext_wall_ghosts(layer::arg(tiles), layer::arg(codes), layer::arg(tech), layer::arg(pl), layer::arg(rotation)); }

// over: EEMakeWallJunctions
// EEMakeWallJunctions: his patch_wall_joints (his two call sites are its two callers)
extern "C" { typedef void (*wall_joints_hook)(ee_unit_vec *, void *, ee_player *, ee_map *); }
static wall_joints_hook sHook_wall_joints;
extern "C" int patch_wall_joints(wall_joints_hook h, int *of) { sHook_wall_joints = h; if (of != NULL) *of += 2; return 2; }
extern "C" void (*sNext_wall_joints)(std::vector<EEComplexUnit*>&, std::vector<EETileCoordinate>&, EEPlayer*, EEMap*) __asm__(EE_MOD_DECORATED("?EEMakeWallJunctions@@YAXAEAV?$vector@PEAVEEComplexUnit@@V?$allocator@PEAVEEComplexUnit@@@std@@@std@@AEAV?$vector@V?$U2DPoint@J@@V?$allocator@V?$U2DPoint@J@@@std@@@2@PEAVEEPlayer@@PEAVEEMap@@@Z$next", AGE_NEXT_wall_joints));
void EEMakeWallJunctions(std::vector<EEComplexUnit*>& inUnits, std::vector<EETileCoordinate>& inTiles, EEPlayer* inPlayer, EEMap* inMap)
{
    if (sHook_wall_joints == NULL) {
        sNext_wall_joints(inUnits, inTiles, inPlayer, inMap);
        return;
    }
    sHook_wall_joints(layer::give<ee_unit_vec *>(inUnits), layer::give<void *>(inTiles), layer::as<ee_player *>(inPlayer), layer::as<ee_map *>(inMap));
}
extern "C" void wall_joints(ee_unit_vec *pieces, void *tiles, ee_player *pl, ee_map *map) { sNext_wall_joints(layer::arg(pieces), layer::arg(tiles), layer::arg(pl), layer::arg(map)); }

// over: EEShapeWall
// EEShapeWall: his patch_wall_piece (his three call sites are its three callers)
extern "C" { typedef void (*wall_piece_hook)(ee_unit *, int, int); }
static wall_piece_hook sHook_wall_piece;
extern "C" int patch_wall_piece(wall_piece_hook h, int *of) { sHook_wall_piece = h; if (of != NULL) *of += 3; return 3; }
extern "C" void (*sNext_wall_piece)(EEComplexUnit*, long, long) __asm__(EE_MOD_DECORATED("?EEShapeWall@@YAXPEAVEEComplexUnit@@JJ@Z$next", "_Z11EEShapeWallP13EEComplexUnitll$next"));
void EEShapeWall(EEComplexUnit* inUnit, long inCorner, long inRaisedCorners)
{
    if (sHook_wall_piece == NULL) {
        sNext_wall_piece(inUnit, inCorner, inRaisedCorners);
        return;
    }
    sHook_wall_piece(layer::as<ee_unit *>(inUnit), layer::give<int>(inCorner), layer::give<int>(inRaisedCorners));
}
extern "C" void wall_piece(ee_unit *u, int code, int raised) { sNext_wall_piece(layer::arg(u), layer::arg(code), layer::arg(raised)); }

extern "C" unsigned site_gatherers(ee_unit *site)
{
    return static_cast<unsigned>(gWorld.GetResourceUsers(layer::obj<EEUnit>(site)));
}

namespace layer {
// his ints (x, y, x, y ...) over our tile coordinates, whose longs are 8 bytes off Windows: a copy per thread the begin call makes
int* TileVecInts(const ee_tile_vec* inTiles, bool inEnd, bool inFill)
{
    static thread_local const void* sOf;
    static thread_local std::vector<int> sInts;
    if (inFill || sOf != inTiles) {
        const std::vector<EETileCoordinate>& theTiles = *obj<std::vector<EETileCoordinate> >(inTiles);
        sInts.resize(theTiles.size() * 2);
        for (size_t i = 0; i < theTiles.size(); i++) {
            sInts[i * 2] = static_cast<int>(theTiles[i].mX);
            sInts[i * 2 + 1] = static_cast<int>(theTiles[i].mY);
        }
        sOf = inTiles;
    }
    return sInts.data() + (inEnd ? sInts.size() : 0);
}
}

extern "C" int *tile_vec_get_begin(const ee_tile_vec *o)
{
    return layer::TileVecInts(o, false, true);
}

namespace layer { int* TileVecInts(const ee_tile_vec* inTiles, bool inEnd, bool inFill); }

extern "C" int *tile_vec_get_end(const ee_tile_vec *o)
{
    return layer::TileVecInts(o, true, false);
}

extern "C" float unit_accel(ee_unit *unit)
{
    return layer::obj<EEComplexUnit>(unit)->GetAcceleration();
}

extern "C" unsigned unit_ai_state_id(const ee_unit *u)
{
    EEUnitAction* theAction = layer::obj<EEComplexUnit>(u)->mCommand;
    return theAction != NULL ? static_cast<unsigned>(theAction->mType) : 0;
}

extern "C" void unit_assign_goal(ee_unit *unit, ee_goal *goal, int8_t append, int prio)
{
    layer::obj<EEComplexUnit>(unit)->SetGoal(layer::as<EEUnitGoal*>(goal), append != 0, static_cast<long>(prio));
}

void EEChangeUnit(unsigned long inAttribute, bool inPercentage, EEUnit* inUnit, long inMinimum, unsigned long inMaximum,
                  bool inRandom, long inMode);

extern "C" void unit_attr_set(enum sm_unit_attr attr, char percent, ee_unit *u, int value, int hi, char outside, enum sm_unit_op op)
{
    EEChangeUnit(layer::as<unsigned long>(attr), percent != 0, layer::obj<EEUnit>(u), layer::as<long>(value),
                 layer::as<unsigned long>(hi), outside != 0, layer::as<long>(op));
}

extern "C" void unit_clear_goals(ee_unit *unit, uint32_t slot)
{
    layer::obj<EEComplexUnit>(unit)->ClearGoalQueue(layer::as<unsigned long>(slot));
}

extern "C" int unit_count_inside(ee_unit *unit)
{
    return layer::as<int>(layer::obj<EEComplexUnit>(unit)->GetNumCargoUnits());
}

extern "C" void unit_destroy(ee_unit *unit, int die, int p3, int p4)
{
    layer::obj<EEUnit>(unit)->Kill(die != 0, p3 != 0, p4 != 0);
}

extern "C" void unit_drop_goals(ee_unit *unit, uint32_t slot)
{
    layer::obj<EEComplexUnit>(unit)->ClearGoals(layer::as<long>(slot));
}

extern "C" int unit_get_busy(const ee_unit *o)
{
    return static_cast<int>(layer::obj<EEComplexUnit>(o)->mCitizenBuildQueue.size());
}

extern "C" vec2 unit_get_push(const ee_unit *o)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(o);
    vec2 thePush;
    thePush.x = theUnit->mPushVelocityX;
    thePush.y = theUnit->mPushVelocityY;
    return thePush;
}

namespace layer {
// his ints, one per queued order (its technology): a copy per thread the begin call makes
int* QueueInts(const ee_unit* inUnit, bool inEnd, bool inFill)
{
    static thread_local const void* sOf;
    static thread_local std::vector<int> sInts;
    if (inFill || sOf != inUnit) {
        const std::vector<EEProductionEntry>& theQueue = obj<EEComplexUnit>(inUnit)->mBuildQueue;
        sInts.resize(theQueue.size());
        for (size_t i = 0; i < theQueue.size(); i++)
            sInts[i] = static_cast<int>(theQueue[i].mTechnology);
        sOf = inUnit;
    }
    return sInts.data() + (inEnd ? sInts.size() : 0);
}
}

extern "C" int *unit_get_queue_begin(const ee_unit *o)
{
    return layer::QueueInts(o, false, true);
}

extern "C" int *unit_get_queue_end(const ee_unit *o)
{
    return layer::QueueInts(o, true, false);
}

namespace layer { int* QueueInts(const ee_unit* inUnit, bool inEnd, bool inFill); }

extern "C" int unit_get_waypoints_left(const ee_unit *o)
{
    return static_cast<int>(layer::obj<EEComplexUnit>(o)->mWaypoints.size());
}

extern "C" uint8_t *unit_inside_at(const ee_unit *o)
{
    // his begin / end / capacity pointers in a row, as he reads them: a copy per thread
    static thread_local EEComplexUnit** sImage[3];
    std::vector<EEComplexUnit*>& theCargo = layer::obj<EEComplexUnit>(o)->mCargo;
    sImage[0] = theCargo.data();
    sImage[1] = theCargo.data() + theCargo.size();
    sImage[2] = theCargo.data() + theCargo.capacity();
    return reinterpret_cast<uint8_t*>(sImage);
}

extern "C" ee_unit *unit_inside_get(ee_unit *h, int i)
{
    EEComplexUnit* theHolder = layer::obj<EEUnit>(h)->mComplexUnit;
    return layer::as<ee_unit *>(theHolder->mCargo[static_cast<size_t>(i)]);
}

extern "C" int unit_inside_n(ee_unit *h)
{
    EEComplexUnit* theHolder = h != NULL ? layer::obj<EEUnit>(h)->mComplexUnit : NULL;
    return theHolder != NULL ? static_cast<int>(theHolder->mCargo.size()) : 0;
}

extern "C" uint8_t unit_is_foundation(ee_unit *unit)
{
    return layer::as<uint8_t>(layer::obj<EEUnit>(unit)->IsFoundation());
}

extern "C" float unit_max_turn(ee_unit *unit)
{
    return layer::obj<EEComplexUnit>(unit)->GetMaxAngularVelocity();
}

extern "C" ee_goal *unit_order_at(ee_unit *u, int i)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(u);
    if (theUnit->mGoalQueues.empty())
        return NULL;
    std::deque<EEUnitGoal*>& theGoals = theUnit->mGoalQueues[0].mGoals;
    if (i < 0 || static_cast<size_t>(i) >= theGoals.size())
        return NULL;
    return layer::as<ee_goal *>(theGoals[static_cast<size_t>(i)]);
}

extern "C" int unit_orders(ee_unit *u)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(u);
    if (theUnit->mGoalQueues.empty())
        return 0;
    return static_cast<int>(theUnit->GetQueueGoals(0).size());
}

extern "C" uint8_t unit_path_point_shown(ee_unit *unit)
{
    return layer::as<uint8_t>(layer::obj<EEUnit>(unit)->Fn27C0B4());
}

extern "C" int unit_plagued(ee_unit *u)
{
    EEComplexUnit* theUnit = u != NULL ? layer::obj<EEUnit>(u)->mComplexUnit : NULL;
    // his unit.contagion_plague: 1 in both games
    return theUnit != NULL && (theUnit->mCalamityFlags & 1ul) != 0 ? 1 : 0;
}

extern "C" int unit_pop_waypoint(ee_unit *unit)
{
    return layer::as<int>(layer::obj<EEComplexUnit>(unit)->NextWaypoint());
}

extern "C" void unit_set_gathered(ee_unit *unit, ee_unit *resource)
{
    layer::obj<EEComplexUnit>(unit)->SetGatheredResource(layer::obj<EEUnit>(resource));
}

extern "C" void unit_set_push(ee_unit *o, vec2 v)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(o);
    theUnit->mPushVelocityX = v.x;
    theUnit->mPushVelocityY = v.y;
}

extern "C" void unit_set_state(ee_unit *unit, int state)
{
    layer::obj<EEComplexUnit>(unit)->StartAction(layer::as<long>(state));
}

extern "C" int unit_set_waypoint_at(ee_unit *u, int i, float x, float y)
{
    std::deque<EEComplexUnitWaypoint>& theWaypoints = layer::obj<EEComplexUnit>(u)->mWaypoints;
    if (i < 0 || static_cast<size_t>(i) >= theWaypoints.size())
        return 7;
    GE3DPoint& theLocation = theWaypoints[static_cast<size_t>(i)].mLocation;
    theLocation.mX = x;
    theLocation.mY = y;
    return 0;
}

extern "C" float unit_turn_accel(ee_unit *unit)
{
    return layer::obj<EEComplexUnit>(unit)->GetAngularAcceleration();
}

extern "C" uint8_t unit_unload_one(ee_unit *unit, ee_unit *cargo)
{
    return layer::as<uint8_t>(layer::obj<EEComplexUnit>(unit)->UnloadCargoNow(layer::obj<EEComplexUnit>(cargo)));
}

extern "C" uint8_t unit_update_hidden(ee_unit *unit)
{
    return layer::as<uint8_t>(layer::obj<EEUnit>(unit)->UpdateHidden());
}

extern "C" ee_unit **unit_vec_get_begin(const ee_unit_vec *o)
{
    // EEComplexUnit derives singly from EEUnit: the same address
    return layer::as<ee_unit **>(layer::obj<std::vector<EEComplexUnit*> >(o)->data());
}

extern "C" ee_unit **unit_vec_get_end(const ee_unit_vec *o)
{
    std::vector<EEComplexUnit*>* theUnits = layer::obj<std::vector<EEComplexUnit*> >(o);
    return layer::as<ee_unit **>(theUnits->data() + theUnits->size());
}

extern "C" int unit_waypoint_at(ee_unit *u, int i, float *pt)
{
    std::deque<EEComplexUnitWaypoint>& theWaypoints = layer::obj<EEComplexUnit>(u)->mWaypoints;
    if (i < 0 || static_cast<size_t>(i) >= theWaypoints.size())
        return 7;
    const GE3DPoint& theLocation = theWaypoints[static_cast<size_t>(i)].mLocation;
    pt[0] = theLocation.mX;
    pt[1] = theLocation.mY;
    pt[2] = theLocation.mZ;
    return 0;
}

// over: EEComplexUnit::StartProduction
// his patch_queue_empty (engine/queue_refund.c, [patches] queue_refund): the game drops each unavailable entry at a queue's
// front with a refund, but leaves the one that empties the queue unrefunded - exactly when the building is built and
// every entry is unavailable. Retail patched the loop's exit; here the last entry is refunded after the original
static bool sQueueRefund;
extern "C" int patch_queue_empty(void (*thunk)(void), uintptr_t *end, uintptr_t *next)
{
    (void)thunk;
    if (end != NULL)
        *end = 0;
    if (next != NULL)
        *next = 0;
    sQueueRefund = true;
    return 1;
}
extern "C" void (*sNext_start_production)(EEComplexUnit*) __asm__(EE_MOD_DECORATED("?StartProduction@EEComplexUnit@@QEAAXXZ$next", "_ZN13EEComplexUnit15StartProductionEv$next"));
void EEComplexUnit::StartProduction()
{
    EETechTreeNode* theLast = NULL;
    if (sQueueRefund && this->mIsBuilt && !this->mBuildQueue.empty()) {
        EETechTree* theTree = this->GetPlayer()->GetTechTree();
        bool theNone = true;
        for (size_t i = 0; i < this->mBuildQueue.size() && theNone; i++) {
            EETechTreeNode* theNode = theTree->Get(this->mBuildQueue[i].mTechnology);
            theNone = theNode != NULL && !theNode->GetIsAvailable();
        }
        if (theNone)
            theLast = theTree->Get(this->mBuildQueue.back().mTechnology);
    }
    sNext_start_production(this);
    if (theLast != NULL && this->mBuildQueue.empty())
        this->GetPlayer()->RefundTechnology(theLast, this->GetUnitClass()->GetUnitType(), 1.0f);
}

// over: EECPCivilizationManager::RepairBuildings
// Both editions send a new build goal through SetGoal(worker, goal, true, 0).
// Keep the edition's target selection, gate handling and bookkeeping intact.
extern "C" { typedef void (*repair_goal_hook)(ee_unit*, ee_goal*, int8_t, int); }
static repair_goal_hook sRepairGoal;
extern "C" int patch_repair_goal(repair_goal_hook hook)
{
    if (!hook || (sRepairGoal && sRepairGoal != hook))
        return 0;
    sRepairGoal = hook;
    return 1;
}

extern "C" void native_discard_repair_goal(ee_goal *goal)
{
    delete layer::obj<EEUnitGoal>(goal);
}

namespace {
thread_local EEPlayer* tRepairPlayer;
struct RepairScope {
    EEPlayer* previous;
    explicit RepairScope(EEPlayer* player) : previous(tRepairPlayer) { tRepairPlayer = player; }
    ~RepairScope() { tRepairPlayer = previous; }
};
}

extern "C" void (*sNext_repair_goal)(EECPCivilizationManager*)
    __asm__(EE_MOD_DECORATED("?RepairBuildings@EECPCivilizationManager@@QEAAXXZ$next", AGE_NEXT_repair_goal));
void EECPCivilizationManager::RepairBuildings()
{
    if (!sRepairGoal)
        return sNext_repair_goal(this);
    RepairScope scope(mPlayer);
    sNext_repair_goal(this);
}

// over: EEComplexUnit::SetGoal
// landing_install's goalset_read protects the command read when keeping a queued goal.
// These installers recognize the retail thunks as registration tokens only. The native
// guards use the engine's own objects and never execute the x86 register shims.
static void (*sGoalRead)(void);
extern "C" int patch_goalset_read(void (*thunk)(void))
{
    if (!thunk || (sGoalRead && sGoalRead != thunk))
        return 0;
    sGoalRead = thunk;
    return 1;
}
extern "C" void (*sNext_goalset_read)(EEComplexUnit*, EEUnitGoal*, bool, long) __asm__(EE_MOD_DECORATED("?SetGoal@EEComplexUnit@@QEAAXPEAVEEUnitGoal@@_NJ@Z$next", AGE_NEXT_goalset_read));
void EEComplexUnit::SetGoal(EEUnitGoal* inGoal, bool inKeepCurrent, long inIndex)
{
    if (sRepairGoal && tRepairPlayer && mPlayer == tRepairPlayer && inKeepCurrent && inIndex == 0 &&
        inGoal && inGoal->mKind == kGoalBuildRepair && static_cast<EEUGBuildRepair*>(inGoal)->mPlayer == tRepairPlayer) {
        // The hook owns the new goal. Accepted orders re-enter here via
        // unit_assign_goal and continue through the ordinary queue guard once.
        RepairScope suspend(nullptr);
        sRepairGoal(layer::as<ee_unit*>(this), layer::as<ee_goal*>(inGoal), 1, 0);
        return;
    }
    if (sGoalRead && inKeepCurrent && !mCommand && (unsigned long)inIndex < mGoalQueues.size() &&
        !mGoalQueues[inIndex].mGoals.empty()) {
        StartAction(kActionIdle);
        // A class without an idle script still cannot save the old command. Let the
        // engine replace that goal and take ownership of the incoming one.
        if (!mCommand)
            inKeepCurrent = false;
    }
    sNext_goalset_read(this, inGoal, inKeepCurrent, inIndex);
}

// over: RTSUnit::FreeNode
// Both retail deletion sites converge here through EEUnit::FreeNode. Leave deletion,
// pointer clearing and mIsNodeFreed to the next layer. LastDereference is separate.
static void (*sNodeFree)(void);
extern "C" int patch_unit_node_free(void (*thunk)(void), int *of)
{
    if (of)
        *of += 2;
    if (!thunk || (sNodeFree && sNodeFree != thunk))
        return 0;
    sNodeFree = thunk;
    return 2;
}
extern "C" void (*sNext_unit_node_free)(RTSUnit*) __asm__(EE_MOD_DECORATED("?FreeNode@RTSUnit@@UEAAXXZ$next", AGE_NEXT_unit_node_free));
void RTSUnit::FreeNode()
{
    if (sNodeFree && mTileNode && (mTileNode->mNext || mTileNode->mPrev))
        Unlink();
    sNext_unit_node_free(this);
}

// over: EEUnit::TakeHit
// over: RTSMiniMap::Ping
// aim_install's alert decision needs the attacking player. Only TakeHit knows it.
// Nested hits temporarily replace the outer context. Damage always runs through
// the next layer (including AoC when active), even when a flash is suppressed.
extern "C" volatile unsigned g_own_hits;
static void (*sAttackAlert)(void);
static thread_local const unsigned long* tHitPlayer;
extern "C" int patch_attack_alert(void (*thunk)(void))
{
    if (!thunk || (sAttackAlert && sAttackAlert != thunk))
        return 0;
    sAttackAlert = thunk;
    return 1;
}
extern "C" void (*sNext_attack_hit)(EEUnit*, EEUnit*, long, unsigned long, long) __asm__(EE_MOD_DECORATED("?TakeHit@EEUnit@@UEAAXPEAV1@JKJ@Z$next", AGE_NEXT_attack_hit));
extern "C" void (*sNext_attack_alert)(RTSMiniMap*, const GE2DPoint&) __asm__(EE_MOD_DECORATED("?Ping@RTSMiniMap@@QEAAXAEBVGE2DPoint@@@Z$next", AGE_NEXT_attack_alert));
void EEUnit::TakeHit(EEUnit* inAttacker, long inDamage, unsigned long inPlayerNumber, long inMode)
{
    struct Restore {
        const unsigned long* previous;
        ~Restore() { tHitPlayer = previous; }
    } scope{tHitPlayer};
    tHitPlayer = &inPlayerNumber;
    sNext_attack_hit(this, inAttacker, inDamage, inPlayerNumber, inMode);
}

void RTSMiniMap::Ping(const GE2DPoint& inPoint)
{
    if (sAttackAlert && tHitPlayer && *tHitPlayer == (unsigned long)::gWorld.mCurrentPlayer) {
        __atomic_fetch_add(&g_own_hits, 1u, __ATOMIC_RELAXED);
        return;
    }
    sNext_attack_alert(this, inPoint);
}

extern "C" void unit_halt(ee_unit *u)
{
    if (!u)
        return;
    unit_clear_goals(u, 0);
    unit_drop_goals(u, 0);
    unit_rest(u);
}

// The editor wraps two callers of EEPreviewPlacement. Keep the render collection caller independent.
static void (*sEditorPreview)(float*);
extern "C" void (*sNext_se_ghost_preview)(const GE2DPoint&)
    __asm__(EE_MOD_DECORATED("?EEPreviewEditorPlacement@@YAXAEBVGE2DPoint@@@Z$next", AGE_NEXT_se_ghost_preview));

void EEPreviewEditorPlacement(const GE2DPoint& inLocation)
{
    if (!sEditorPreview) return sNext_se_ghost_preview(inLocation);
    float location[] = {inLocation.mX, inLocation.mY};
    sEditorPreview(location);
}

extern "C" int patch_se_ghost_preview(void (*hook)(float*), int *of)
{
    *of = 2;
    sEditorPreview = hook;
    return hook ? 2 : 0;
}

extern "C" void ghosts_enter(void) { gWorld.mGhostUnitsLock->Enter(); }
extern "C" void ghosts_leave(void) { gWorld.mGhostUnitsLock->Leave(); }
extern "C" int ghosts_changed(void) { return gGhostUnitsChanged; }

extern "C" ee_ghost_unit *ghost_unit_add(int type, ee_player *pl)
{
    auto* ghost = new EEGhostUnit(type, layer::obj<EEPlayer>(pl), false);
    gWorld.AddGhostUnit(ghost);
    return layer::as<ee_ghost_unit*>(ghost);
}

extern "C" void ghost_units_drop_last(void)
{
    auto& ghosts = gWorld.mGhostUnits;
    if (ghosts.empty()) return;
    auto* ghost = ghosts.back();
    ghosts.pop_back();
    delete ghost;
}

// While the caller owns the ghost lock, show stock just the first ghost for a block placement.
// Keep the actual vector alive, including its capacity and every pointer in its tail.
extern "C" void native_editor_preview(float *loc, int block)
{
    auto& ghosts = gWorld.mGhostUnits;
    GE2DPoint location(loc[0], loc[1]);
    if (!block || ghosts.empty()) return sNext_se_ghost_preview(location);
    struct Restore {
        std::vector<EEGhostUnit*>& current;
        std::vector<EEGhostUnit*> saved;
        ~Restore() { current.swap(saved); }
    } restore{ghosts, {ghosts.front()}};
    ghosts.swap(restore.saved);
    sNext_se_ghost_preview(location);
}

extern "C" void native_editor_retain(ee_unit *unit) { layer::obj<EEUnit>(unit)->Reference(); }
extern "C" void native_editor_release(ee_unit *unit) { layer::obj<EEUnit>(unit)->Dereference(); }

extern "C" void ground_tell(int x_lo, int x_hi, int y_hi, int y_lo)
{
    if (gMiniMap) gMiniMap->RedrawRect(x_lo, x_hi, y_hi, y_lo);
    if (gEffectManager) gEffectManager->ElevationChanged(x_lo, y_hi, x_hi, y_lo);
    if (gMiniMap) gMiniMap->Refresh();
}

extern "C" int editor_get_world_player_count(void) { return static_cast<int>(gWorld.mMaxPlayers); }
extern "C" void *native_editor_effects(void) { return gEffectManager; }

// over: EEHerd::Update
// GetContinentID is the same lookup used by EEHerd::AddUnit and RepairPointers.
extern "C" { typedef void (*herd_before_hook)(ee_herd*, unsigned long); }
static herd_before_hook sHerdBefore;
extern "C" void native_herd_before(herd_before_hook hook) { sHerdBefore = hook; }
extern "C" void (*sNext_herd_update)(EEHerd*, unsigned long)
    __asm__(EE_MOD_DECORATED("?Update@EEHerd@@QEAAXK@Z$next", AGE_NEXT_herd_update));
void EEHerd::Update(unsigned long inTime)
{
    if (sHerdBefore) sHerdBefore(layer::as<ee_herd*>(this), inTime);
    sNext_herd_update(this, inTime);
}
extern "C" uint16_t herd_get_area(const ee_herd *herd) { return layer::obj<EEHerd>(herd)->mContinent; }
extern "C" void herd_set_area(ee_herd *herd, uint16_t area) { layer::obj<EEHerd>(herd)->mContinent = area; }
extern "C" unsigned unit_area(ee_unit *unit)
{
    return unit ? gContinentManager.GetContinentID(layer::obj<EEUnit>(unit)) : 0;
}
extern "C" unsigned native_herd_members(ee_herd *herd, ee_unit **out, unsigned capacity)
{
    const auto& members = layer::obj<EEHerd>(herd)->mUnits;
    unsigned count = 0;
    for (auto* member : members) {
        if (count == capacity) break;
        out[count++] = layer::as<ee_unit*>(member);
    }
    return count;
}

// Use native vectors throughout the preview. The layout and the ghost builder consume the extended line.
extern "C" void native_wall_line(const float *from, const float *to, ee_player *player, ee_unit_type *type,
                                 ee_map *map, uint32_t tech, float rotation)
{
    std::vector<EETileCoordinate> line, built;
    std::vector<long> layout;
    auto* owner = layer::obj<EEPlayer>(player);
    EEGetWallLineXY(GE2DPoint(from[0], from[1]), GE2DPoint(to[0], to[1]), line);
    EEExtendWallLine(line, owner, layer::obj<EEUnitClass>(type), built);
    EEPickWallPieces(built, layout, layer::obj<EEMap>(map));
    sNext_wall_ghosts(built, layout, static_cast<long>(tech), owner, rotation);
}
void EEPreviewWall(std::vector<EETileCoordinate>& inTiles, long inTechnology, long inPlayer);
extern "C" void native_wall_preview(const int *xy, unsigned count, int tech, int player)
{
    std::vector<EETileCoordinate> tiles;
    tiles.reserve(count);
    for (unsigned i = 0; i < count; ++i) tiles.emplace_back(xy[2*i], xy[2*i+1]);
    EEPreviewWall(tiles, tech, player);
}

#include "lle/GEPolygonArray.h"
extern "C" uint32_t polygons_get_count(const ee_polygons *polygons)
{
    return static_cast<uint32_t>(layer::obj<GEPolygonArray>(polygons)->GetSize());
}
extern "C" ee_polygons *rasterizer_create_polygon_array(ee_rasterizer *ras, uint32_t count)
{
    return layer::as<ee_polygons*>(layer::obj<GERasterizer>(ras)->CreatePolygonArray(count));
}
extern "C" ee_vertices *rasterizer_create_vertex_array(ee_rasterizer *ras, uint32_t type, uint32_t count)
{
    return layer::as<ee_vertices*>(layer::obj<GERasterizer>(ras)->CreateVertexArray(type, count));
}

// over: EEPlaceWallLink
// The effect lookup already owns a coherent world view. Check the adjacent tiles in that same view instead
// of publishing a second grid from another tick. Only living, non-foundation posts of the same owner count.
extern "C" int energy_wall_piece(ee_unit*);
static bool sEnergyLinks;
extern "C" void native_energy_links(void) { sEnergyLinks = true; }
static bool hasWallPost(long x, long y, unsigned long owner)
{
    auto* map = gWorld.mMap;
    if (!map || x < 0 || y < 0 || x >= map->GetSize() || y >= map->GetSize()) return false;
    std::vector<EEUnit*> units;
    EEGetUnitsOnTile(x, y, units);
    for (auto* unit : units)
        if (unit && unit->mPlayer && static_cast<unsigned long>(unit->mPlayer->mPlayerID) == owner
            && energy_wall_piece(layer::as<ee_unit*>(unit))) return true;
    return false;
}
extern "C" void (*sNext_energy_link)(GE3DPoint&, const GE3DPoint&, float, unsigned long&, long, long, long, unsigned long)
    __asm__(EE_MOD_DECORATED("?EEPlaceWallLink@@YAXAEAVGE3DPoint@@AEBV1@MAEAKJJJK@Z$next", AGE_NEXT_energy_link));
void EEPlaceWallLink(GE3DPoint& ioPoint, const GE3DPoint& inPosition, float inHeight, unsigned long& ioSegments,
                     long inIndex, long inX, long inY, unsigned long inOwner)
{
    sNext_energy_link(ioPoint, inPosition, inHeight, ioSegments, inIndex, inX, inY, inOwner);
    if (!sEnergyLinks || inIndex < 1 || inIndex > 8) return;
    ioPoint.SetX(inPosition.GetX());
    ioPoint.SetY(inPosition.GetY());
    if ((inIndex & 1) == 0) {
        long dx = inIndex == 2 || inIndex == 6 ? -1 : 1;
        if (hasWallPost(inX + dx, inY, inOwner) || hasWallPost(inX, inY - 1, inOwner))
            ioSegments &= ~(1UL << inIndex);
    }
}

// Use virtual dispatch for all unit kinds and a native output list for EEPlanWall.
// The test wall command does not consume the resulting list of non-owning piece pointers.
extern "C" void unit_damage(ee_unit *unit, ee_unit *attacker, int dmg, int player, int one)
{
    layer::obj<EEUnit>(unit)->TakeHit(layer::obj<EEUnit>(attacker), dmg, static_cast<unsigned long>(player), one);
}

extern "C" void wall_place(float x0, float y0, float x1, float y1, ee_unit_type *td, ee_player *pl,
                           char cost, int skipChecks, ee_tile_vec *)
{
    std::vector<EEUnit*> pieces;
    EEPlanWall(GE2DPoint(x0, y0), GE2DPoint(x1, y1), layer::obj<EEUnitClass>(td),
               layer::obj<EEPlayer>(pl), cost != 0, skipChecks != 0, pieces);
}
