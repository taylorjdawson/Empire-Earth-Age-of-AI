// Age of AI on OpenEE64: the names of his game/api/tech.c (and gen/tech.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEEvent.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EmpireEarth.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModManager.h"
#include "ee/EEModEvents.h"
#include "lle/UResourceFile.h"
#include "ee/EEModOverride.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEModSaveLayout.h"
#include "ee/EEPlayer.h"
#include <stdlib.h>
#include "ee/EEGameVariant.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEButtonObject.h"
#include "ee/EEAEManager.h"
#include "ee/EETechTreeRecord.h"
#include <vector>
#include "ee/EEModCivilizations.h"
#include <iterator>
#include <map>
#include <deque>
#include <stdio.h>
#include <string.h>
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEEffectManager.h"
#include "lle/SESoundManager.h"
#include "ee/EEGameSound.h"
#include "ee/EECameraControl.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include <math.h>
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIForest.h"
#include "ee/EEEffectKindIDs.h"
#include <stdint.h>
#include <typeinfo>
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/SESMInstanceNode.h"
#include "lle/GEModel.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEUnitVectorItem.h"
#include "lle/U2DRectangle.h"
#include "ee/EETown.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIRandom.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEPathManager.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUGGather.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GEMaterial.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEEffect2D.h"
#include "ee/EEEffect3D.h"
#include "lle/GE3DLine.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEE2DExplosion.h"
#include "ee/EEE2DFire.h"
#include "ee/EEE2DMuzzleFlash.h"
#include "ee/EEE2DImpact.h"
#include "ee/EEE2DImpactBlood.h"
#include "ee/EEE2DShockwave.h"
#include "ee/EEE2DExhaustTrail.h"
#include "ee/EEE2DFireTrail.h"
#include "ee/EEE2DPlasmaPulse.h"
#include "ee/EEE2DLightGlow.h"
#include "ee/EEE2DLightning.h"
#include "ee/EEE2DMarchingIcons.h"
#include "ee/EEE2DCircularMarchingIcons.h"
#include "ee/EEE2DSquareMarchingIcons.h"
#include "ee/EEE2DParticle.h"
#include "ee/EEE2DPulseWave.h"
#include "ee/EEE2DSmokePlume.h"
#include "ee/EEE2DSmokeMuzzleBlast.h"
#include "ee/EEE2DWinterBreath.h"
#include "ee/EEE2DLinearProjectile.h"
#include "ee/EEE2DWaterRipple.h"
#include "ee/EEE2DVortex.h"
#include "ee/EEE2DVelocityParticle.h"
#include "ee/EEE3DIcon.h"
#include "ee/EEE3DBlastWave.h"
#include "ee/EEE3DNuclearExplosion.h"
#include "ee/EEE3DAdditivePass.h"
#include "ee/EEE3DHurricane.h"
#include "ee/EEE3DDisease.h"
#include "ee/EEE3DSmokeGenerator.h"
#include "ee/EEE3DDestructionSmoke.h"
#include "ee/EEE3DFarm.h"
#include "ee/EEE3DDamageSmoke.h"
#include "ee/EEE3DParticleEmitter.h"
#include "ee/EEE3DMultiEffect.h"
#include "ee/EEEDamagedEffect.h"
#include "ee/EEE3DTeleport.h"
#include "ee/EEE3DCommandConfirmation.h"
#include "ee/EEE3DVirus.h"
#include "ee/EEE3DTimeWarp.h"
#include "ee/EEE3DShield.h"
#include "ee/EEE3DTracerBeam.h"
#include "ee/EEE3DTracers.h"
#include "ee/EEE3DLinearProjectile.h"
#include "ee/EEE3DEarthquake.h"
#include "ee/EEE3DMarchingLine.h"
#include "ee/EEE3DVolcano.h"
#include "ee/EEE3DWaterSplash.h"
#include "ee/EEE3DGoal.h"
#include "ee/EEE3DStorm.h"
#include "ee/EEE3DSnow.h"
#include "ee/EEE3DRain.h"
#include "ee/EEE3DPulseCannonBall.h"
#include "ee/EEE3DParticle.h"
#include "lle/GEPhysicalModel.h"
#include "lle/FSFile.h"
#include "lle/U2DPoint.h"
#include "lle/USingleton.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPDiplomacyManager.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPExplorationManager.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPDefenseCommander.h"
#include "ee/EECPBuildManager.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include <EEAIFunctionObjects.h>
#include "ee/EECalamityManager.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EETeam.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAIArea.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEGameOptions.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" void energy_wall_make(ee_unit *u)
{
    EEComplexUnit* theUnit = layer::obj<EEComplexUnit>(u);
    EEEffectManager* theManager = gWorld.GetEffectManager();
    EEGraphicEffect* theKind = EEGraphicEffect::Get(kGraphicEffectSpaceWallEnergyWall);
    if (theManager == NULL || theKind == NULL)
        return;
    // what Art of Conquest's EECreateSpaceWallEnergyWall (0x64f8c0) does: that function is in its mod's module
    EEEffectHandle theHandle = kNoEffectHandle;
    theManager->CreateUnitEffect(theUnit, theKind, &theHandle, false, 0, 0);
    theUnit->mFireEffect = theHandle;
}

extern "C" int energy_wall_piece(ee_unit *u)
{
    EEUnit* theUnit = layer::obj<EEUnit>(u);
    EEUnitClass* theClass = theUnit->mUnitClass;
    return theClass != NULL && theClass->mUnitType == kUnitTypeWallSpace && theUnit->mHitPoints > 0
        && !theUnit->IsFoundation();
}

extern "C" int energy_wall_wanted(ee_unit *u)
{
    EEUnit* theUnit = layer::obj<EEUnit>(u);
    EEUnitClass* theClass = theUnit->mUnitClass;
    // no such effect kind (Art of Conquest not loaded): nothing to give, as his test of the make function
    if (EEGraphicEffect::Get(kGraphicEffectSpaceWallEnergyWall) == NULL)
        return 0;
    if (theClass == NULL || theClass->mUnitType != kUnitTypeWallSpace || theUnit->mHitPoints <= 0 || theUnit->IsFoundation())
        return 0;
    EEComplexUnit* theWall = layer::obj<EEComplexUnit>(u);
    if (!theWall->mIsBuilt || theWall->mFireEffect.mValue != 0)
        return 0;
    EEPlayer* thePlayer = theUnit->mPlayer;
    EETechTree* theTree = thePlayer != NULL ? thePlayer->mTechnologies : NULL;
    EETechTreeNode* theNode = theTree != NULL ? theTree->Get(kTechWallSpace) : NULL;
    return theNode != NULL && theNode->GetIsAvailable() ? 1 : 0;
}

// over: EETechTreeEpoch::ResearchKind
// over: EEComputerPlayer::EnterEpoch
// EETechTreeEpoch::ResearchKind, only where EEComputerPlayer::EnterEpoch calls it: his patch_epoch_upgrades
extern "C" {
typedef void (*epoch_upgrades_hook)(ee_tech *, int);
typedef void (*epoch_upgrades_aoc_hook)(ee_tech *, int, int);
}
static epoch_upgrades_hook sHook_epoch_upgrades;
static epoch_upgrades_aoc_hook sHook_epoch_upgrades_aoc;
// whether the next ResearchKind on this thread is the one call EnterEpoch makes (his one call site)
static thread_local bool tEpochUpgradesCall = false;
extern "C" int patch_epoch_upgrades(epoch_upgrades_hook h, epoch_upgrades_aoc_hook h_aoc)
{
    sHook_epoch_upgrades = h;
    sHook_epoch_upgrades_aoc = h_aoc;
    return 1;
}
extern "C" void (*sNext_epoch_upgrades)(EETechTreeEpoch*, long, bool) __asm__(EE_MOD_DECORATED("?ResearchKind@EETechTreeEpoch@@QEAAXJ_N@Z$next", "_ZN15EETechTreeEpoch12ResearchKindElb$next"));
extern "C" void (*sNext_epoch_upgrades_enter)(EEComputerPlayer*, long) __asm__(EE_MOD_DECORATED("?EnterEpoch@EEComputerPlayer@@QEAAXJ@Z$next", "_ZN16EEComputerPlayer10EnterEpochEl$next"));

// serves his hook_epoch_upgrades: marks the computer player's epoch entry, whose ResearchKind call is his site
void EEComputerPlayer::EnterEpoch(long inEpoch)
{
    if (sHook_epoch_upgrades == NULL && sHook_epoch_upgrades_aoc == NULL) {
        sNext_epoch_upgrades_enter(this, inEpoch);
        return;
    }
    bool theWas = tEpochUpgradesCall;
    tEpochUpgradesCall = true;
    sNext_epoch_upgrades_enter(this, inEpoch);
    tEpochUpgradesCall = theWas;
}

// serves his hook_epoch_upgrades / hook_epoch_upgrades_aoc: the epoch's upgrades of a computer player entering it
void EETechTreeEpoch::ResearchKind(long inKind, bool inEpochOnly)
{
    if (!tEpochUpgradesCall || (sHook_epoch_upgrades == NULL && sHook_epoch_upgrades_aoc == NULL)) {
        sNext_epoch_upgrades(this, inKind, inEpochOnly);
        return;
    }
    tEpochUpgradesCall = false;   // the one call of the site: what the research underneath calls is not it
    ee_tech *theNode = layer::as<ee_tech *>(static_cast<EETechTreeNode*>(this));
    if (sHook_epoch_upgrades_aoc != NULL)
        sHook_epoch_upgrades_aoc(theNode, static_cast<int>(inKind), inEpochOnly ? 1 : 0);
    else
        sHook_epoch_upgrades(theNode, static_cast<int>(inKind));
}

// "the original" his epoch_upgrades calls (the function underneath)
extern "C" void epoch_upgrades_grant(ee_tech *node, int cat, int only_new)
{
    sNext_epoch_upgrades(static_cast<EETechTreeEpoch*>(layer::obj<EETechTreeNode>(node)), cat, only_new != 0);
}

extern "C" char tech_available(ee_tech *t)
{
    return layer::obj<EETechTreeNode>(t)->GetIsAvailable() ? 1 : 0;
}

extern "C" uint8_t tech_data_get_aoc_new(const ee_tech_data *o)
{
    // the record's "researched with the epoch", as our texts ask it
    return layer::obj<RTSTechTreeNodeData>(o)->IsOutsideEpochs() ? 0 : 1;
}

extern "C" int tech_data_get_cost(const ee_tech_data *d, int r)
{
    // his +0x24 is resource 2's place in the row that starts at +0x1c
    return layer::as<int>(layer::obj<RTSTechTreeNodeData>(d)->mCosts[r]);
}

namespace layer {
// his ints over our unsigned longs: the vector itself where a long is 4 bytes, else a copy per thread the begin call makes
int* MakersInts(const ee_tech_data* inData, bool inEnd, bool inFill)
{
    std::vector<unsigned long>& theClasses = obj<RTSTechTreeNodeData>(inData)->mUnitClasses;
    if (sizeof(unsigned long) == sizeof(int))
        return reinterpret_cast<int*>(theClasses.data()) + (inEnd ? theClasses.size() : 0);
    static thread_local const void* sOf;
    static thread_local std::vector<int> sInts;
    if (inFill || sOf != inData) {
        sInts.resize(theClasses.size());
        for (size_t i = 0; i < theClasses.size(); i++)
            sInts[i] = static_cast<int>(theClasses[i]);
        sOf = inData;
    }
    return sInts.data() + (inEnd ? sInts.size() : 0);
}
}

extern "C" int *tech_data_get_makers_begin(const ee_tech_data *o)
{
    return layer::MakersInts(o, false, true);
}

namespace layer { int* MakersInts(const ee_tech_data* inData, bool inEnd, bool inFill); }

extern "C" int *tech_data_get_makers_end(const ee_tech_data *o)
{
    return layer::MakersInts(o, true, false);
}

extern "C" int tech_kid_count(const ee_tech *o)
{
    EETechTreeEpoch* theEpoch = layer::obj<EETechTreeEpoch>(o);
    if (!theEpoch->mNodesByID.empty())
        return static_cast<int>(theEpoch->mNodesByID.size());
    return static_cast<int>(theEpoch->mNodes.size());
}

extern "C" ee_tech *tech_kid_at(const ee_tech *o, int i)
{
    EETechTreeEpoch* theEpoch = layer::obj<EETechTreeEpoch>(o);
    if (i < 0 || i >= tech_kid_count(o))
        return NULL;
    // Art of Conquest's storage when it is the one filled, else the base game's
    if (!theEpoch->mNodesByID.empty()) {
        std::map<long, EETechTreeNode*>::iterator theNode = theEpoch->mNodesByID.begin();
        std::advance(theNode, i);
        return layer::as<ee_tech *>(theNode->second);
    }
    return layer::as<ee_tech *>(&theEpoch->mNodes[i]);
}

extern "C" ee_tt_epoch *tech_tree_epoch_rec_at(const ee_tech_tree *tt, int e)
{
    return layer::as<ee_tt_epoch *>(&layer::obj<EETechTree>(tt)->mEpochs[layer::as<size_t>(e)]);
}

extern "C" ee_tech *tech_tree_lookup(ee_tech_tree *tech_tree, int id)
{
    return layer::as<ee_tech *>(layer::obj<EETechTree>(tech_tree)->Get(layer::as<long>(id)));
}

// The caller checks for AoC. Its button objects are shared by the players.
// Wait for all four, and never move a slot customized by another data mod.
extern "C" int space_buttons_apart(ee_tech_tree *tt)
{
    if (!tt)
        return 0;
    EETechTree* tree = layer::obj<EETechTree>(tt);
    constexpr long row = 16;
    const struct { long tech, slot, rows; } moves[] = {
        {kTechSpaceDock, 6, 2}, {kTechSpaceTurret, 22, 2},
        {kTechOrbitalSpaceStation, 28, 2}, {kTechMeteorStorm, 10, 1},
    };
    bool ready = true;
    for (const auto& move : moves) {
        EETechTreeNode* node = tree->Get(move.tech);
        EEButtonObject* button = node ? node->mButton : nullptr;
        if (!button)
            ready = false;
        else if (button->mPosition == move.slot)
            button->mPosition += row * move.rows;
    }
    return ready;
}
