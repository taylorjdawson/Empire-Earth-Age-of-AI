// Age of AI on OpenEE64: the names of his game/api/ui.c (and gen/ui.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <cmath>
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
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/SESoundManager.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPhysics.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEMedia.h"
#include "ee/EEGameSound.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEEffect2D.h"
#include "ee/EEEffect3D.h"
#include <vector>
#include "lle/GE3DLine.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEWorld.h"
#include "ee/EEEffectManager.h"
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
#include "ee/EEModOverride.h"
#include "GEWindow.h"
#include "lle/U2DRectangle.h"
#include "lle/GERhombus.h"
#include "lle/GELine.h"
#include "lle/TSCriticalSection.h"
#include "lle/UResourceFile.h"
#include "lle/Input System.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "lle/GERectangle.h"
#include "lle/UIControlsTable.h"
#include "lle/UIEntity.h"
#include <stdio.h>
#include <string.h>
#include <deque>
#include <map>
#include "lle/NEMessage.h"
#include "lle/U2DPoint.h"
#include "lle/GEBitmap.h"
#include "lle/GEModelManager.h"
#include "lle/FSFileSpec.h"
#include "lle/FSFile.h"
#include "lle/FSMemoryFile.h"
#include "lle/ESChecksum.h"
#include "lle/TSScheduler.h"
#include "lle/USingleton.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/ISKeyboard.h"
#include "lle/ISKeyCode.h"
#include "lle/ISMouse.h"
#include "lle/UIHotKey.h"
#include "lle/UIFormManager.h"
#include "lle/FSRestorable.h"
#include "lle/FSPersistent.h"
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEHumanPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EETeam.h"
#include "ee/EEGameState.h"
#include "ee/EEGameOptions.h"
#include "ee/EEStatisticsRecord.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEColorTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EECampaignFormManager.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEPCalamityHelper.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/URandom.h"
#include "lle/TSReadWriteLock.h"
#include "ee/EEUserInterface.h"
#include "ee/EESaveLoad.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEGameStateLoader.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEStartingResources.h"
#include "ee/EEStringIDs.h"
#include "ee/EEGameOptions.h"
#include <mbstring.h>
#include <algorithm>
#include "lle/TMPoll.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIButton.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/UITextLabel.h"
#include "lle/UIEditBox.h"
#include "lle/UIListBox.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UILBString.h"
#include "lle/UIComboBox.h"
#include "lle/UIFileComboBox.h"
#include "lle/UISlider.h"
#include "lle/UICheckBox.h"
#include "lle/UIRadioButton.h"
#include "lle/UITriStateCheckBox.h"
#include "ee/EEAction.h"
#include "ee/EEUIManager.h"
#include "ee/EECivilization.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESMEffect.h"
#include "ee/EESETSBaseObject.h"
#include "ee/EESETriggerScreen.h"
#include "ee/EESEEChangeEffectAction.h"
#include "ee/EESEEGCPlace.h"
#include "ee/EESEEPlace.h"
#include "ee/EESEEvents.h"
#include "ee/EECalamityClass.h"
#include "ee/EECalamityManager.h"
#include "ee/EESETSEScenarioComboBox.h"
#include "ee/EESETSUICBPlayer.h"
#include "ee/EESETSEffectControls.h"
#include "ee/EESETSEffectType.h"
#include "ee/EEMouse.h"
#include "ee/EEAScroll.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "ee/EESMArea.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EESMObject.h"
#include "ee/EESEPlayerScreen.h"
#include "ee/EEMessage.h"
#include "ee/EESETSConditionControls.h"
#include "ee/EEALasso.h"
#include "ee/EEAMouseClick.h"
#include "ee/EESEALasso.h"
#include "ee/EESEAMouseClick.h"
#include "ee/EESETSAMouseClick.h"
#include "ee/EESETSALasso.h"
#include "ee/EEUICSelectUnits.h"
#include "ee/EESEUICTriggerSelectUnits.h"
#include "ee/EESETSOUnitList.h"
#include "ee/EESETSAComboBox.h"
#include "ee/EESETSAEditBox.h"
#include "ee/EESETSObject.h"
#include "lle/UIESliderChange.h"
#include "ee/EEUIFSEBrushGroup.h"
#include "lle/TMPoll.h"
#include "ee/EESEPlayerScreen.h"
#include "ee/EESEATechTree.h"
#include "ee/EESEBSelect.h"
#include "ee/EESETSConditionControls.h"
#include <string>
#include <list>
#include "platform/PlatWindow.h"
#include "ee/EECommunications.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEAreaUtilities.h"
#include "lle/UIScrollBar.h"
#include "lle/UITLScrolling.h"
#include "ee/EEServer.h"
#include "ee/EEUIBSavedGroup.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEUIFMGMainGroup.h"
#include <locale.h>
#include "lle/UIStatusBar.h"
#include "lle/UIBlinkingButton.h"
#include "lle/SECD.h"
#include "lle/SEMixer.h"
#include "ee/EEClient.h"
#include "ee/EEWonNet.h"
#include "ee/EEROUserInterface.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEMusicManager.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEPathManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EEMiniMap.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EESMDialogMessage.h"
#include "ee/EEUIEChatLogEvents.h"
#include "ee/EECBUIListBox.h"
#include "ee/EECivilizationManager.h"
#include "ee/EECivilizationBuilder.h"
#include "ee/EEUIEPDCSEvents.h"
#include "ee/EEUIEWonNetServerSelectEvents.h"
#include "ee/EEUIFError.h"
#include "ee/EEABootClientFromCanceledGame.h"
#include "ee/RTSMousePointer.h"
#include "ee/EEAQuickSaveLoad.h"
#include "ee/EEModCivilizations.h"
#include "ee/EEModEvents.h"
#include "lle/UILayoutUtility.h"
#include "lle/UIEMouseWheelScroll.h"
#include "lle/UIFileListBox.h"
#include "lle/UIBitmap.h"
#include "ee/EEARemovePlayer.h"
#include "ee/EEGameVariant.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EEUICPing.h"
#include "ee/EEUIELobbyEvents.h"
#include "ee/EEUIEPostGameSummaryEvents.h"
#include "ee/EETechTreeTechID.h"
#include <typeinfo>
#include "lle/UIBFull.h"
#include "ee/EEUIAnchorRules.h"
#include "lle/SEConductor.h"
#include "ee/EEUIECameraEvents.h"
#include "ee/EEUIECampaignEditorEvents.h"
#include "ee/EEUIECampaignSelectScreenEvents.h"
#include "ee/EEUIEChatEvents.h"
#include "ee/EEUIEChooseCustomCampaignEvents.h"
#include "ee/EEUIECivilizationBuilderEvents.h"
#include "ee/EEUIEDiplomacyEvents.h"
#include "ee/EEUIEEmpireEarthEditorsEvents.h"
#include "ee/EEUIEFormationChange.h"
#include "ee/EEUIEGameSettingsEvents.h"
#include "ee/EEUIEGrabScroll.h"
#include "ee/EEUIEHotKeyEvents.h"
#include "ee/EEUIEHotKeyZoom.h"
#include "ee/EEUIEKeyboardScroll.h"
#include "ee/EEUIEMainGameEvents.h"
#include "ee/EEUIEMainGameOptionsEvents.h"
#include "ee/EEUIEMainScreenEvents.h"
#include "ee/EEUIEPlayCampaignEvents.h"
#include "ee/EEUIEProcessTimerExpired.h"
#include "ee/EEUIESLLoadScreen.h"
#include "ee/EEUIESLSaveScreen.h"
#include "ee/EEUIESaveLoadEvents.h"
#include "ee/EEUIEScenarioIntroEvents.h"
#include "ee/EEUIEScenarioLoadEvents.h"
#include "ee/EEUIESinglePlayerEvents.h"
#include "ee/EEUIESinglePlayerLoadEvents.h"
#include "ee/EEUIEWheelZoom.h"
#include "ee/EEUIEWonNetArenaGameEvents.h"
#include "ee/EEUIEWonNetArenaRoomEvents.h"
#include "ee/EEUIEWonNetModifyUserAccountEvents.h"
#include "ee/EEUIEWonNetStatsEvents.h"
#include "ee/EEUIECivilizationBuilderEvents.h"
#include "ee/EEDSUIEvents.h"
#include "lle/UIBitmapBackground.h"
#include "ee/EEUIFMGUnitHack.h"
#include "ee/EEUIBGenericBackground.h"
#include "ee/EEUIManagerEvents.h"
#include "ee/EEFormEventID.h"
#include "ee/EEControlEventID.h"
#include <stdint.h>
#include <math.h>
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EETown.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIRandom.h"
#include "ee/EEWheel.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUGGather.h"
#include "ee/EEAIPathSector.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEUICCommandUnits.h"
class EESEARotateUnits;
#include "ee/EESEUICCommandUnits.h"
#include "ee/EEDoppelganger.h"
#include "ee/EEAIArea.h"
#include "ee/EEHerd.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EEModOverride.h"
#include "ee/EECheatCodes.h"
#include "lle/ISKeyCode.h"
#include <climits>
#include "api/layer.h"

// The C callers pass four floats in bottom, left, right, top order. Build
// the native rectangle by value instead of treating the array as a C++ object.
static GERectangle controlRectangle(const float rect[4])
{
    return GERectangle(rect[1], rect[3], rect[2], rect[0]);
}

// A code-created form, like EEUIFError. The only native caller (ds_make) needs
// no trailing retail storage. UIForm::Init reads the keyboard and starts all groups disabled.
extern "C" ee_ui_form *ui_form_new(unsigned extra, unsigned controls_n, unsigned groups)
{
    if (extra || !gUIManager || !gISKeyboard)
        return nullptr;
    UIForm* form = new UIForm(controls_n, groups ? groups : 1, gUIManager, ~0UL, true);
    form->GetEntityGroup(0)->Enable();
    return layer::as<ee_ui_form*>(form);
}

extern "C" ee_uim *ui_form_get_manager(const ee_ui_form *o)
{
    return layer::as<ee_uim*>(layer::obj<UIForm>(o)->GetManager());
}

extern "C" void ui_form_add_press_hotkey(void *form, unsigned long key, void *ev)
{
    // AddHotKey consumes the reference. Only the initial press fires.
    layer::obj<UIForm>(form)->AddHotKey(key, kKeyNone, kKeyNone, kKeyNone,
        static_cast<UIEvent*>(ev), nullptr, nullptr, nullptr, 0, false);
}

extern "C" void ui_form_set_form_update_event(ee_ui_form *ui_form, ee_ui_event *e)
{
    // SetFormUpdateEvent keeps its own reference. The caller releases its copy.
    layer::obj<UIForm>(ui_form)->SetFormUpdateEvent(layer::obj<UIEvent>(e));
}

extern "C" ee_ui_control *text_label_new(unsigned id, const void *text, void *font, const float rect[4],
                                         ee_ui_form *form, int *index)
{
    if (!text || !font || !form || !index || *index < 0 || static_cast<unsigned>(*index) >= layer::obj<UIForm>(form)->GetControlCount())
        return nullptr;
    UITextLabel* label = new UITextLabel(*static_cast<const UWideString*>(text), static_cast<GEFont*>(font), id,
                                         controlRectangle(rect), layer::obj<UIForm>(form), 0, *index, 0);
    ++*index;
    label->GetGEText()->SetFgColor(GEColor(0.99607843f, 0.96862745f, 0.1254902f));
    label->GetGEText()->SetIsTransparent(true);
    return layer::as<ee_ui_control*>(static_cast<UIControl*>(label));
}

extern "C" void ui_label_text_set_transparent(ee_ui_label_text *o, uint8_t v)
{
    layer::obj<GEText>(o)->SetIsTransparent(v != 0);
}

extern "C" void ui_text_label_set_alignment(ui_text_label *o, uint32_t v)
{
    layer::obj<UITextLabel>(o)->SetAlignment(v);
}

extern "C" void ui_button_set_focused_text_color(ee_ui_button *ui_button, float *rgb)
{
    layer::obj<UIButton>(ui_button)->SetFocusedTextColor(GEColor(rgb[0], rgb[1], rgb[2]));
}

extern "C" ee_bitmap *uim_get_sb_up_normal(const ee_uim *o)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(o)->GetSBBitmapUpNormal());
}

extern "C" ee_bitmap *uim_get_sb_up_pressed(const ee_uim *o)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(o)->GetSBBitmapUpPressed());
}

extern "C" ee_bitmap *uim_get_sb_down_normal(const ee_uim *o)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(o)->GetSBBitmapDownNormal());
}

extern "C" ee_bitmap *uim_get_sb_down_pressed(const ee_uim *o)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(o)->GetSBBitmapDownPressed());
}

extern "C" ee_bitmap *uim_get_drag_bar(const ee_uim *o)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(o)->GetDragBarBitmap());
}

extern "C" ee_bitmap *uim_create_bitmap_for_scaled_control(ee_uim *uim, ee_bitmap *bitmap, void *rect)
{
    return layer::as<ee_bitmap*>(layer::obj<UIManager>(uim)->CreateBitmapForScaledControl(
        layer::obj<GEBitmap>(bitmap), controlRectangle(static_cast<const float*>(rect))));
}

extern "C" float bitmap_get_x_scale(ee_bitmap *bitmap)
{
    return layer::obj<GEBitmap>(bitmap)->GetXScale();
}

extern "C" void bitmap_set_xy_scale(ee_bitmap *bitmap, float x, float y)
{
    layer::obj<GEBitmap>(bitmap)->SetXYScale(x, y);
}

extern "C" ee_ui_control *button_new(unsigned long id, void *normal, void *focused, void *pressed, const float rect[4], ee_ui_form *form, unsigned long index, unsigned long border)
{
    UIButton* theButton = new UIButton(id, static_cast<GEBitmap*>(normal), static_cast<GEBitmap*>(focused), static_cast<GEBitmap*>(pressed),
                                       controlRectangle(rect), layer::obj<UIForm>(form), index, border);
    return layer::as<ee_ui_control *>(static_cast<UIControl*>(theButton));
}

extern "C" void button_set_text(ee_ui_control *b, const void *wstr, void *font)
{
    layer::obj<UIButton>(b)->SetText(*static_cast<const UWideString*>(wstr), static_cast<GEFont*>(font));
}

extern "C" int click_mark_on_id(const void *on)
{
    return layer::as<int>(layer::obj<RTSUnit>(on)->mUnitID);
}

extern "C" int effect_mgr_add_at(ee_effect_mgr *effect_mgr, float *pos, void *effect, int *handle)
{
    EEEffectHandle theHandle = kNoEffectHandle;
    if (handle)
        theHandle.mValue = (unsigned long)(uint32_t)*handle;
    long theResult = layer::obj<EEEffectManager>(effect_mgr)->EEEffectManager::CreatePlacedEffect(
        *layer::obj<GE3DPoint>(pos), layer::obj<EEGraphicEffect>(effect), handle ? &theHandle : NULL);
    if (handle)
        *handle = (int)theHandle.mValue;
    return (int)theResult;
}

extern "C" ee_gfx *effect_mgr_get(ee_effect_mgr *effect_mgr, int handle)
{
    EEEffectHandle theHandle = { (unsigned long)(uint32_t)handle };
    return layer::as<ee_gfx *>(layer::obj<EEEffectManager>(effect_mgr)->EEEffectManager::GetEffect(theHandle));
}

extern "C" void *game_color_rgb(uint32_t idx)
{
    return const_cast<GEColor*>(&EEGetPlayerColor(layer::as<unsigned long>(idx)));
}

extern "C" int gfx_alive(int handle)
{
    EEEffectHandle theHandle = { static_cast<unsigned long>(static_cast<uint32_t>(handle)) };
    return gEffectManager != NULL && gEffectManager->GetEffect(theHandle) != NULL ? 1 : 0;
}

// his enum (dll/game/api/ui.c:481): only its value crosses
enum gfx_kind : unsigned int;

// the game's own CreateEffect past his click hook (layer/_override_click_mark.cpp)
extern "C" int effect_mgr_add(ee_effect_mgr *effect_mgr, void *on, float *pos, void *kind, int *handle, int arg);

extern "C" void gfx_mark(enum gfx_kind k, const ee_unit_type *size_of, int x, int y, int owner)
{
    EEEffectManager* theManager = gEffectManager;
    EEGraphicEffect* theKind = EEGraphicEffect::Get(static_cast<unsigned long>(k));
    EEMap* theMap = gWorld.GetMap();
    long theSize = theMap != NULL ? theMap->mSize : 0;
    if (theManager == NULL || theKind == NULL || x < 0 || y < 0 || x >= theSize || y >= theSize)
        return;
    EETile* theTile = theMap->mTiles[static_cast<size_t>(y) * static_cast<size_t>(theSize) + static_cast<size_t>(x)];
    float thePosition[3] = { static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f,
                             theTile != NULL && theTile->mHeight > 0.0f ? theTile->mHeight : 0.0f };
    int theNumber = 0;
    effect_mgr_add(layer::as<ee_effect_mgr *>(theManager), NULL, thePosition, theKind, &theNumber, 0);
    EEEffectHandle theHandle = { static_cast<unsigned long>(static_cast<uint32_t>(theNumber)) };
    EEEffect* theEffect = theNumber != 0 ? theManager->GetEffect(theHandle) : NULL;
    if (theEffect == NULL)
        return;
    EEE3DCommandConfirmation* theMark = dynamic_cast<EEE3DCommandConfirmation*>(theEffect);
    if (size_of != NULL && theMark != NULL) {
        float theScale = layer::obj<EEUnitClass>(size_of)->mSelectionSize * 1.25f;
        theMark->mStartSize *= theScale;
        theMark->mEndSize = theScale;
    }
    theEffect->mIsLocalOnly = true;
    theEffect->mPlayer = static_cast<long>(owner);
    theEffect->mIsSaved = false;
}

extern "C" void gfx_remove(int handle)
{
    EEEffectHandle theHandle = { static_cast<unsigned long>(static_cast<uint32_t>(handle)) };
    if (gEffectManager != NULL && gEffectManager->GetEffect(theHandle) != NULL)
        gEffectManager->DestroyEffect(theHandle);
}

// EEUIEDSOpen::ProcessEvent fills one row per opponent between the local
// resources and OK. The civilization follows the status, chat box and name.
static constexpr unsigned kOpponentStart = 19;
static constexpr unsigned kOpponentStride = 11;
static constexpr unsigned kCivilizationColumn = 3;
static_assert(kOpponentStart + 15 * kOpponentStride == kDiplomacyOKButton);

extern "C" unsigned diplomacy_rows(void)
{
    return (kDiplomacyOKButton - kOpponentStart) / kOpponentStride;
}

extern "C" void *diplomacy_row_civ(ee_ui_form *f, unsigned row)
{
    UIForm* theForm = layer::obj<UIForm>(f);
    if (!theForm || theForm->GetFormID() != kFormDiplomacy || row >= diplomacy_rows())
        return nullptr;
    const unsigned theIndex = kOpponentStart + row * kOpponentStride + kCivilizationColumn;
    if (!theForm->mControls || theIndex >= theForm->GetControlCount())
        return nullptr;
    return dynamic_cast<UITextLabel*>(theForm->GetControl(theIndex));
}

extern "C" void label_set_text(void *label, void *wstr)
{
    layer::obj<UITextLabel>(label)->SetText(*static_cast<const UWideString*>(wstr), true);
}

// over: EEUIEMGDisplayDiplomacy::ProcessEvent
// The retail event hook can only forward a 32-bit argument. Keep the entity
// and full-width result on the calling thread for the stock fallback.
extern "C" { typedef uint32_t (*diplomacy_hook)(eeuiemg_display_diplomacy*, ee_ui_form*, uint32_t); }
static diplomacy_hook sHook_diplomacy_button;
namespace {
struct DiplomacyCall;
thread_local DiplomacyCall* sDiplomacyCall;
struct DiplomacyCall {
    DiplomacyCall* outer = sDiplomacyCall;
    UIEntity* entity;
    bool forwarded = false;
    long result = 0;
    explicit DiplomacyCall(UIEntity* inEntity) : entity(inEntity) { sDiplomacyCall = this; }
    ~DiplomacyCall() { sDiplomacyCall = outer; }
};
}
extern "C" long (*sNext_diplomacy_button)(EEUIEMGDisplayDiplomacy*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEMGDisplayDiplomacy@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_diplomacy_button));

extern "C" int patch_diplomacy_button(diplomacy_hook hook)
{
    sHook_diplomacy_button = hook;
    return hook != nullptr;
}

long EEUIEMGDisplayDiplomacy::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!sHook_diplomacy_button)
        return sNext_diplomacy_button(this, inForm, inEntity);
    DiplomacyCall call(inEntity);
    uint32_t result = sHook_diplomacy_button(layer::as<eeuiemg_display_diplomacy*>(this), layer::as<ee_ui_form*>(inForm), 0);
    return call.forwarded ? call.result : static_cast<int32_t>(result);
}

extern "C" uint32_t eeuiemg_display_diplomacy_execute(eeuiemg_display_diplomacy *ev, ee_ui_form *form, uint32_t)
{
    DiplomacyCall* call = sDiplomacyCall;
    long result = sNext_diplomacy_button(layer::obj<EEUIEMGDisplayDiplomacy>(ev), layer::obj<UIForm>(form),
                                         call ? call->entity : nullptr);
    if (call) {
        call->forwarded = true;
        call->result = result;
    }
    return static_cast<uint32_t>(result);
}

// over: EEAMouseClick::Execute
// over: EEEffectManager::CreateEffect
// EEAMouseClick::Execute and EEEffectManager::CreateEffect: his patch_click_mark (the click's one call of his
// effect_mgr_add: CreateEffect has other callers, so it listens only while the click's function runs)
extern "C" { typedef int (*click_mark_hook)(ee_effect_mgr *, void *, float *, void *, int *, int); }
static click_mark_hook sHook_click_mark;
extern "C" int patch_click_mark(click_mark_hook h) { sHook_click_mark = h; return 1; }
extern "C" void (*sNext_click_mark_click)(EEAMouseClick*, float, float, bool, unsigned long, bool, float, bool) __asm__(EE_MOD_DECORATED("?Execute@EEAMouseClick@@UEAAXMM_NK0M0@Z$next", "_ZN13EEAMouseClick7ExecuteEffbmbfb$next"));
extern "C" long (*sNext_click_mark)(EEEffectManager*, EEUnit*, GE3DPoint&, EEGraphicEffect*, EEEffectHandle*, long) __asm__(EE_MOD_DECORATED("?CreateEffect@EEEffectManager@@QEAAJPEAVEEUnit@@AEAVGE3DPoint@@PEAVEEGraphicEffect@@PEAUEEEffectHandle@@J@Z$next", "_ZN15EEEffectManager12CreateEffectEP6EEUnitR9GE3DPointP15EEGraphicEffectP14EEEffectHandlel$next"));
// set while a click's function runs on this thread and has not made its confirmation effect yet
static thread_local bool tClickMarkDue;

// Serves hook_click_mark (transports.c): says that the click's confirmation is the next one made on this thread
void EEAMouseClick::Execute(float inX, float inY, bool inMove, unsigned long inModifiers, bool inIsRotating, float inFacing,
                            bool inForceMove)
{
    bool theOuter = tClickMarkDue;
    tClickMarkDue = sHook_click_mark != NULL;
    sNext_click_mark_click(this, inX, inY, inMove, inModifiers, inIsRotating, inFacing, inForceMove);
    tClickMarkDue = theOuter;
}

// Serves hook_click_mark (transports.c): the click's confirmation effect (one of its two kinds, the first made while
// the click's function runs) goes through his hook, every other effect is the game's. His handle is an int: ours
// crosses through one by value
long EEEffectManager::CreateEffect(EEUnit* inUnit, GE3DPoint& inLocation, EEGraphicEffect* inEffect, EEEffectHandle* outHandle,
                                   long inUnknown)
{
    if (sHook_click_mark == NULL || !tClickMarkDue
        || (inEffect != EEGraphicEffect::Get(kGraphicEffectCommandConfirmationMouseClickUnit)
            && inEffect != EEGraphicEffect::Get(kGraphicEffectCommandConfirmationMouseClickNoUnit)))
        return sNext_click_mark(this, inUnit, inLocation, inEffect, outHandle, inUnknown);
    tClickMarkDue = false;
    int theHandle = outHandle != NULL ? (int)outHandle->mValue : 0;
    long theResult = layer::as<long>(sHook_click_mark(layer::as<ee_effect_mgr *>(this), layer::give<void *>(inUnit), layer::give<float *>(inLocation),
                                                      layer::give<void *>(inEffect), outHandle != NULL ? &theHandle : NULL,
                                                      layer::give<int>(inUnknown)));
    if (outHandle != NULL)
        outHandle->mValue = (unsigned long)(unsigned int)theHandle;
    return theResult;
}

// the original his hook calls (and his own effects): the handle left as it was when no effect is made, as the game
// leaves it
extern "C" int effect_mgr_add(ee_effect_mgr *effect_mgr, void *on, float *pos, void *kind, int *handle, int arg)
{
    EEEffectHandle theHandle;
    theHandle.mValue = handle != NULL ? (unsigned long)(unsigned int)*handle : 0;
    long theResult = sNext_click_mark(layer::obj<EEEffectManager>(effect_mgr), layer::arg(on), layer::arg(pos), layer::arg(kind),
                                      handle != NULL ? &theHandle : NULL, layer::arg(arg));
    if (handle != NULL)
        *handle = (int)theHandle.mValue;
    return layer::as<int>(theResult);
}

// over: EECPPlayerInteractionManager::SendChat
// EECPPlayerInteractionManager::SendChat(long, long): his patch_native_chat (hook_native_chat, dll/voice/persona.c:1668)
extern "C" { typedef char (*native_chat_hook)(ee_native_chat *, int, int); }
static native_chat_hook sHook_native_chat;
// his installer adds its five call sites to *of and gives the number redirected
extern "C" int patch_native_chat(native_chat_hook h, int *of)
{
    sHook_native_chat = h;
    if (of != NULL)
        *of += 5;
    return 5;
}
extern "C" bool (*sNext_native_chat)(EECPPlayerInteractionManager*, long, long) __asm__(EE_MOD_DECORATED("?SendChat@EECPPlayerInteractionManager@@QEAA_NJJ@Z$next", "_ZN28EECPPlayerInteractionManager8SendChatEll$next"));
bool EECPPlayerInteractionManager::SendChat(long inStringID, long inType)
{
    if (sHook_native_chat == NULL)
        return sNext_native_chat(this, inStringID, inType);
    return sHook_native_chat(layer::as<ee_native_chat *>(this), layer::give<int>(inStringID), layer::give<int>(inType)) != 0;
}
// "the original" his hook calls (persona.c:1677): the function underneath, never the override
extern "C" char native_chat_say(ee_native_chat *o, int base, int ms)
{
    return sNext_native_chat(layer::obj<EECPPlayerInteractionManager>(o), layer::arg(base), layer::arg(ms)) ? 1 : 0;
}

extern "C" ee_ui_control *setup_screen_cancel(const ee_ui_form *f)
{
    UIForm* theForm = layer::obj<UIForm>(f);
    if (theForm == NULL || theForm->mControls == NULL)
        return NULL;
    for (long i = 0; i < theForm->mControlCount; i++) {
        UIControl* theControl = theForm->mControls[i];
        UIEvent* theEvent = theControl != NULL ? theControl->GetTriggerEvent(kControlTriggerButtonUp) : NULL;
        if (theEvent != NULL && typeid(*theEvent) == typeid(EEUIELECancel))
            return layer::as<ee_ui_control *>(theControl);
    }
    return NULL;
}

extern "C" ee_ui_control *setup_screen_map_list(const ee_ui_form *f)
{
    UIForm* theForm = layer::obj<UIForm>(f);
    if (theForm == NULL || theForm->mControls == NULL)
        return NULL;
    for (long i = 0; i < theForm->mControlCount; i++) {
        UIControl* theControl = theForm->mControls[i];
        UIEvent* theEvent = theControl != NULL ? theControl->GetTriggerEvent(kControlTriggerSelectionChanged) : NULL;
        if (theEvent != NULL && typeid(*theEvent) == typeid(EEUIELEGameMapType))
            return layer::as<ee_ui_control *>(theControl);
    }
    return NULL;
}

extern "C" void ui_button_on_click(ee_ui_control *b, void *ev)
{
    layer::obj<UIControl>(b)->SetTriggerEvent(kControlTriggerButtonUp, static_cast<UIEvent*>(ev));
}

extern "C" int ui_control_bg(const ee_ui_control *c, float color[3], float *opacity)
{
    const UIControl* theControl = layer::obj<UIControl>(c);
    theControl->GetBgColor(*reinterpret_cast<GEColor*>(color));
    *opacity = theControl->GetBgOpacity();
    return 1;
}

extern "C" void ui_control_fire_click(ee_ui_control *c)
{
    layer::obj<UIControl>(c)->FireTriggerEvent(kControlTriggerButtonUp);
}

extern "C" void ui_control_release_captured_keyboard(ee_ui_control *ui_control)
{
    layer::obj<UIControl>(ui_control)->ReleaseCapturedKeyboard();
}

extern "C" void ui_control_release_captured_mouse(ee_ui_control *ui_control)
{
    layer::obj<UIControl>(ui_control)->ReleaseCapturedMouse();
}

extern "C" void ui_control_set_bg_color(ee_ui_control *ui_control, void *color)
{
    layer::obj<UIControl>(ui_control)->SetBgColor(*static_cast<const GEColor*>(color));
}

extern "C" void ui_control_set_bg_opacity(ee_ui_control *ui_control, float opacity)
{
    layer::obj<UIControl>(ui_control)->SetBgOpacity(opacity);
}

extern "C" void ui_control_set_dirty(ee_ui_control *ui_control, uint8_t dirty)
{
    layer::obj<UIControl>(ui_control)->SetDirty(dirty != 0);
}

extern "C" void ui_control_set_display_mode(ee_ui_control *ui_control, uint32_t mode)
{
    layer::obj<UIControl>(ui_control)->SetDisplayMode(static_cast<unsigned long>(mode));
}

extern "C" void ui_control_set_rectangle(ee_ui_control *ui_control, void *rect)
{
    layer::obj<UIControl>(ui_control)->SetRectangle(controlRectangle(static_cast<const float*>(rect)));
}

// Half-open window edges, rounded as the retail scissor does. The engine
// copies these bounds with the control before rendering either pass.
extern "C" void native_ui_pane_clip(ee_ui_control *control, float left, float top, float right, float bottom)
{
    layer::obj<UIControl>(control)->SetPaneClip({ceilf(left), ceilf(top), ceilf(right), ceilf(bottom), true});
}

// UI database row numbers from spec/game/ui.cs. The engine owns the shared fonts.
extern "C" ee_font *ui_font_numbers(unsigned long height)
{
    return layer::as<ee_font *>(UIFontTable::CreateClosestFont(28, height));
}

extern "C" ee_font *ui_font_title(unsigned long height)
{
    return layer::as<ee_font *>(UIFontTable::CreateClosestFont(18, height));
}

extern "C" void ui_control_change_font(ee_ui_control *ui_control, void *font)
{
    // A missing font table entry cannot be passed to GEText::SetFont.
    if (font)
        layer::obj<UIControl>(ui_control)->ChangeFont(static_cast<GEFont*>(font));
}

extern EE_DATA GEFont* gU531930; // the engine's shared edit font

namespace {
using DiplomacyKeyboard = long (*)(ee_ui_control*, int, long);

// As in ds_edit_keyboard, sample Enter before stock editing and submit afterwards.
class DiplomacyEdit final : public UIEditBox {
    DiplomacyKeyboard mKeyboard;
public:
    DiplomacyEdit(unsigned id, unsigned long chars, const GERectangle& rect, UIForm* form,
                  unsigned long index, DiplomacyKeyboard keyboard)
        : UIEditBox(id, gU531930, chars, false, rect, form, index, 2, false, false), mKeyboard(keyboard) {}

    long UpdateKeyboard() override
    {
        int enter = UIControl::EnterKeyPressed();
        long status = UIEditBox::UpdateKeyboard();
        return mKeyboard(layer::as<ee_ui_control*>(static_cast<UIControl*>(this)), enter, status);
    }
};
}

extern "C" ee_ui_control *native_diplomacy_edit(unsigned id, unsigned long chars, const float rect[4],
                                                ee_ui_form *form, int *index, DiplomacyKeyboard keyboard)
{
    if (!gU531930 || !form || !index || *index < 0 || !keyboard)
        return nullptr;
    UIControl* box = new DiplomacyEdit(id, chars, controlRectangle(rect), layer::obj<UIForm>(form), *index, keyboard);
    ++*index;
    return layer::as<ee_ui_control*>(box);
}

static UIEditBox* editBox(void* box)
{
    return static_cast<UIEditBox*>(layer::obj<UIControl>(box));
}

extern "C" void edit_box_set_rectangle(ee_ui_control *box, const float rect[4])
{
    UIEditBox* theBox = editBox(box);
    const GERectangle theRect = controlRectangle(rect);
    theBox->SetRectangle(theRect);
    // ChangeWidth refreshes the inner text area. Pixel endpoints are inclusive.
    const float theWidth = theRect.GetWidth() + 1.0f;
    theBox->ChangeWidth(theWidth > 0 ? static_cast<unsigned long>(theWidth) : 0);
}

extern "C" void edit_box_set_text(ee_ui_control *box, const void *wstr)
{
    editBox(box)->SetText(*static_cast<const UWideString*>(wstr));
}

extern "C" const char *edit_text(void *edit)
{
    return editBox(edit)->GetText(0);
}

extern "C" void edit_box_set_caret(ee_ui_control *box, unsigned long col)
{
    editBox(box)->SetCaretLocation(col, 0);
}

extern "C" void edit_box_tabbed_to(ee_ui_control *box)
{
    editBox(box)->TabbedTo();
}

extern "C" void edit_box_select_text(ee_ui_control *box)
{
    editBox(box)->SelectText();
}

extern "C" ee_ui_form *ui_current_form(void *uim)
{
    return layer::as<ee_ui_form *>(layer::obj<UIManager>(uim)->GetCurrentForm());
}

extern "C" uint32_t ui_event_execute(ee_ui_event *ui_event, ee_ui_form *form, uint32_t arg)
{
    // the second argument is the entity the event is for: his 32-bit value can only be 0 here
    UIEntity* theEntity = reinterpret_cast<UIEntity*>(static_cast<uintptr_t>(arg));
    return static_cast<uint32_t>(layer::obj<UIEvent>(ui_event)->ProcessEvent(layer::as<UIForm*>(form), theEntity));
}

extern "C" ee_ui_event *ui_event_new(int creator, ee_ui_form *form, int id)
{
    if (gUIManager == NULL || creator < 0 || static_cast<size_t>(creator) >= gUIManager->mControlEventCallbacks.size())
        return NULL;
    // his list is the order the game registers its creators in
    return layer::as<ee_ui_event *>(gUIManager->mControlEventCallbacks[creator](layer::obj<UIForm>(form), static_cast<unsigned long>(id)));
}

namespace layer {
// his event of his own: what it does is his exec(event, form, arg)
class OwnEvent : public UIEvent {
public:
    OwnEvent(void* inExec) : mExec(inExec) {}
    virtual ~OwnEvent() {}
    virtual long ProcessEvent(UIForm* inForm, UIEntity* inEntity)
    {
        typedef uint32_t (*Exec)(void*, ee_ui_form*, uint32_t);
        (void)inEntity;   // does not fit his 32-bit argument: 0
        return static_cast<long>(reinterpret_cast<Exec>(this->mExec)(this, layer::as<ee_ui_form *>(inForm), 0));
    }
    void* mExec;
};
}

extern "C" void *ui_event_own(void **vt, void *exec)
{
    (void)vt;
    return static_cast<UIEvent*>(new layer::OwnEvent(exec));
}

extern "C" void ui_form_add_control(ee_ui_form *form, ee_ui_control *c, unsigned long group)
{
    layer::obj<UIForm>(form)->AddControl(layer::obj<UIControl>(c), group);
}

extern "C" int ui_form_group_of(const ee_ui_form *f, const ee_ui_control *c)
{
    UIForm* theForm = layer::obj<UIForm>(f);
    UIEntity* theControl = layer::obj<UIControl>(c);
    if (theForm->mEntityGroups == NULL)
        return -1;
    for (long theGroup = 0; theGroup < theForm->mControlGroupCount; theGroup++) {
        UIEntityGroup* theEntities = theForm->mEntityGroups[theGroup];
        if (theEntities == NULL)
            continue;
        for (size_t i = 0; i < theEntities->mEntities.size(); i++)
            if (theEntities->mEntities[i] == theControl)
                return static_cast<int>(theGroup);
    }
    return -1;
}

extern "C" void *ui_get_font_label(void)
{
    return gU531934;
}

extern "C" void ui_show_line(void *ui, const void *rgb, void *name, void *line, int ms)
{
    layer::obj<EEUserInterface>(ui)->AddChatLogEntry(*static_cast<const GEColor*>(rgb), *static_cast<const UWideString*>(name),
                                                     *static_cast<const UWideString*>(line), static_cast<unsigned long>(ms), 0);
}

// his code and arg are ints, OpenEE64's are longs: parsed into longs and copied back. They start as his values because
// ParseCheatCode leaves the parameter alone unless the line ends in a number, as retail did with his own ints
extern "C" void cheat_codes_parse(ee_cheat_codes *cheat_codes, void *wtext, int *code, int *arg)
{
    long theCode = *code;
    long theParameter = *arg;
    layer::obj<EECheatCodes>(cheat_codes)->ParseCheatCode(*layer::obj<UWideString>(wtext), theCode, theParameter);
    *code = layer::as<int>(theCode);
    *arg = layer::as<int>(theParameter);
}

// his effect_mgr_add_on_unit: the handle his code passes is the game's own, handed to his hook of the same call
// (dll/engine/collect_remains.c), or NULL - an EEEffectHandle's address his spec types int*, passed on as it is
extern "C" int effect_mgr_add_on_unit(ee_effect_mgr *effect_mgr, ee_unit *unit, void *effect, int *handle,
                                      int keeps_unit, int tag_point, int goal)
{
    EEEffectManager *theManager = layer::obj<EEEffectManager>(effect_mgr);
    return static_cast<int>(theManager->EEEffectManager::CreateUnitEffect(
        layer::obj<EEUnit>(unit), static_cast<EEGraphicEffect*>(effect), reinterpret_cast<EEEffectHandle*>(handle),
        keeps_unit != 0, tag_point, goal));
}

// Diplomacy uses a code-built form. Set its fractional edges once and its
// design dimensions on resize. UIForm keeps a copy of the layout.
extern "C" void ui_form_place(ee_ui_form *f, float left, float right, float top, float bottom)
{
    UILayoutUtility theLayout;
    theLayout.SetLeft(kLayoutProportional, left);
    theLayout.SetRight(kLayoutProportional, right);
    theLayout.SetTop(kLayoutProportional, top);
    theLayout.SetBottom(kLayoutProportional, bottom);
    layer::obj<UIForm>(f)->SetLayout(theLayout);
}

extern "C" void ui_form_set_design_size(ee_ui_form *f, int w, int h)
{
    layer::obj<UIForm>(f)->SetDesignedSize(static_cast<uint32_t>(w), static_cast<uint32_t>(h));
}

extern "C" void ui_form_show(ee_ui_form *f)
{
    // SwitchToForm posts the push (0x414) to the UI thread for both the
    // custom screen and the game's own diplomacy form.
    gUserInterface->SwitchToForm(layer::obj<UIForm>(f));
}

extern "C" float ui_label_measure(ee_ui_control *label, const char *s)
{
    // ds_width reserves a label for measuring. GEText::SetText updates the
    // extent using its current font without changing the label's line layout.
    GEText* theText = label ? static_cast<UITextLabel*>(layer::obj<UIControl>(label))->GetGEText() : nullptr;
    if (!theText)
        return 0;
    theText->SetText(UWideString(s));
    const GERectangle& theExtent = theText->GetTextExtent();
    return theExtent.GetRight() - theExtent.GetLeft();
}

extern "C" void edit_box_center_text(ee_ui_control *box)
{
    // ds_put_edit has already set the rectangle and font. Adjust only the
    // first line's origin, keeping the right and bottom clipping edges.
    UIEditBox* theBox = editBox(box);
    GEText* theText = theBox->GetGEText();
    GEFont* theFont = theText ? theText->GetFont() : nullptr;
    if (!theFont || theFont->GetHeight() <= 0)
        return;
    const GERectangle& theRect = theBox->GetRectangle();
    float theInset = std::floor((theRect.GetHeight() - static_cast<float>(theFont->GetHeight())) / 2);
    float theBorder = theBox->GetLayoutBorder();
    if (theInset < theBorder)
        theInset = theBorder;
    theBox->mTextRectangle.SetTop(theRect.GetTop() + theInset);
    theBox->mTextRectangle.SetLeft(theRect.GetLeft() + theInset);
}

// The editor owns the selected units. Only the mouse pick adds a reference.
extern "C" int editor_selection_n(const ee_editor_form *f)
{
    if (!f)
        return 0;
    const auto count = layer::obj<EEUIFScenarioEditor>(f)->GetSelectedUnitCount();
    return count > INT32_MAX ? INT32_MAX : static_cast<int>(count);
}

extern "C" ee_unit *editor_selection_unit(const ee_editor_form *f, int i)
{
    if (i < 0 || i >= editor_selection_n(f))
        return nullptr;
    return layer::as<ee_unit *>(layer::obj<EEUIFScenarioEditor>(f)->GetSelectedUnit(i));
}

extern "C" unsigned editor_unit_under_mouse(void)
{
    EEUnit* unit = gMouse ? gUnitPicker.PickUnit(gMouse->mPosition, 0) : nullptr;
    if (!unit)
        return UINT32_MAX;
    const unsigned id = static_cast<unsigned>(unit->GetUnitID());
    unit->Dereference();
    return id;
}

extern "C" vec3 eeseuic_command_units_get_press_at(const eeseuic_command_units *o)
{
    if (!o)
        return {};
    const auto& point = layer::obj<EESEUICCommandUnits>(o)->mPosition;
    return {point.GetX(), point.GetY(), point.GetZ()};
}

// over: EECreateEditorForm
extern "C" EEUIFScenarioEditor* (*sNext_editor_form)(UIManager*)
    __asm__(EE_MOD_DECORATED("?EECreateEditorForm@@YAPEAVEEUIFScenarioEditor@@PEAVUIManager@@@Z$next", AGE_NEXT_editor_form));

static void *(*editorFactory)(ee_editor_form *, void *);
extern "C" int patch_editor_form(void *(*hook)(ee_editor_form *, void *))
{
    if (!hook || (editorFactory && editorFactory != hook))
        return 0;
    editorFactory = hook;
    return 1;
}

EEUIFScenarioEditor* EECreateEditorForm(UIManager* inManager)
{
    // No unconstructed object crosses the interface. editor_form_init calls the actual factory.
    return editorFactory ? layer::obj<EEUIFScenarioEditor>(editorFactory(nullptr, inManager))
                         : sNext_editor_form(inManager);
}

extern "C" void *editor_form_init(ee_editor_form *, void *owner)
{
    return sNext_editor_form(layer::obj<UIManager>(owner));
}

extern "C" int apply_editor_layout(ee_editor_form *form, int w, int h)
{
    // The factory's result is not yet in the manager during construction. On later switches
    // use the manager's retained form. Keep its design and per-control anchors for hit testing.
    auto* editor = form ? layer::obj<EEUIFScenarioEditor>(form) :
                   gUIManager ? gUIManager->GetScenarioEditorForm() : nullptr;
    if (!editor || !editor->GetIsMapped() || w < 800 || h < 600)
        return 0;
    editor->SetRectangle(GERectangle(0, 0, float(w - 1), float(h - 1)));
    editor->SetAllControlsDirty();
    return 1;
}

// over: EEResizeEditor
extern "C" void (*sNext_editor_resize)(EEUserInterface*, unsigned long, unsigned long)
    __asm__(EE_MOD_DECORATED("?EEResizeEditor@@YAXPEAVEEUserInterface@@KK@Z$next", AGE_NEXT_editor_resize));

using EditorResize = void (*)(int, int, int, int);
static EditorResize editorResize;
extern "C" int patch_editor_resolution(EditorResize hook)
{
    if (!hook || (editorResize && editorResize != hook))
        return 0;
    editorResize = hook;
    return 1;
}

void EEResizeEditor(EEUserInterface* inUI, unsigned long inWidth, unsigned long inHeight)
{
    if (!editorResize || inUI != gUserInterface || inWidth > INT_MAX || inHeight > INT_MAX)
        return sNext_editor_resize(inUI, inWidth, inHeight);
    editorResize(static_cast<int>(inWidth), static_cast<int>(inHeight), 0, 1);
}

static thread_local bool resizingEditor;
extern "C" void native_resize_editor(int width, int height)
{
    struct Restore {
        bool previous = resizingEditor;
        ~Restore() { resizingEditor = previous; }
    } restore;
    resizingEditor = true;
    sNext_editor_resize(gUserInterface, width, height);
}

extern "C" void *key_scroll_new(int dir)
{
    return static_cast<UIEvent*>(new EEUIEKeyboardScroll(dir));
}

extern "C" void *toggle_perspective_new(void)
{
    return static_cast<UIEvent*>(new EEUIEMGTogglePerspective);
}

// AddHotKey takes the caller's event reference. The arrows repeat, F2 and Ctrl-Z/Y fire on press.
extern "C" void ui_form_add_hotkey(void *form, unsigned long key, void *ev)
{
    layer::obj<UIForm>(form)->AddHotKey(key, kKeyNone, kKeyNone, kKeyNone, nullptr, layer::obj<UIEvent>(ev),
                                        nullptr, nullptr, 0, true);
}

extern "C" void ui_form_add_ctrl_hotkey(void *form, unsigned long key, void *ev)
{
    layer::obj<UIForm>(form)->AddHotKey(key, kKeyControl, kKeyNone, kKeyNone, layer::obj<UIEvent>(ev), nullptr,
                                        nullptr, nullptr, 0, false);
}

// Camera events. The retail callbacks only forward the two keyboard words and the other
// events' last word. Keep the real UI pointers in the synchronous call, including re-entry.
// If the callback forwarded the result, preserve the whole native long as well.
namespace {
struct CameraDispatch {
    static thread_local CameraDispatch* current;
    CameraDispatch* previous;
    UIForm* form;
    UIEntity* entity;
    long result = 0;

    CameraDispatch(UIForm* f, UIEntity* e) : previous(current), form(f), entity(e) { current = this; }
    ~CameraDispatch() { current = previous; }

    uint32_t forwarded(long code)
    {
        result = code;
        return static_cast<uint32_t>(code);
    }

    long finish(uint32_t code) const
    {
        return code == static_cast<uint32_t>(result) ? result : static_cast<int32_t>(code);
    }
};
thread_local CameraDispatch* CameraDispatch::current;

template<class Hook>
int registerCameraHook(Hook& slot, Hook hook)
{
    if (!hook || (slot && slot != hook))
        return 0;
    slot = hook;
    return 1;
}
}

// over: EEUIEKeyboardScroll::ProcessEvent
extern "C" long (*sNext_camera_keyboard)(EEUIEKeyboardScroll*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEKeyboardScroll@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_camera_keyboard));
using KeyboardScrollHook = uint32_t (*)(ee_key_scroll *, uint32_t, uint32_t);
static KeyboardScrollHook camera_keyboard;
extern "C" int patch_key_scroll_execute(KeyboardScrollHook hook)
{
    return registerCameraHook(camera_keyboard, hook);
}

long EEUIEKeyboardScroll::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!camera_keyboard)
        return sNext_camera_keyboard(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(camera_keyboard(layer::as<ee_key_scroll *>(this), 0, 0));
}

extern "C" uint32_t eeuie_keyboard_scroll_execute(ee_key_scroll *self, uint32_t, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_camera_keyboard(layer::obj<EEUIEKeyboardScroll>(self), call->form, call->entity));
}

// over: EEUIEHotKeyZoom::ProcessEvent
extern "C" long (*sNext_camera_hot_key)(EEUIEHotKeyZoom*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEHotKeyZoom@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_camera_hot_key));
using HotKeyZoomHook = uint32_t (*)(eeuie_hot_key_zoom *, ee_ui_form *, uint32_t);
static HotKeyZoomHook camera_hot_key;
extern "C" int patch_hot_key_zoom_execute(HotKeyZoomHook hook)
{
    return registerCameraHook(camera_hot_key, hook);
}

long EEUIEHotKeyZoom::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!camera_hot_key)
        return sNext_camera_hot_key(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(camera_hot_key(layer::as<eeuie_hot_key_zoom *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_hot_key_zoom_execute(eeuie_hot_key_zoom *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_camera_hot_key(layer::obj<EEUIEHotKeyZoom>(self), layer::obj<UIForm>(form), call->entity));
}

// over: EEUIEWheelZoom::ProcessEvent
extern "C" long (*sNext_camera_wheel)(EEUIEWheelZoom*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEWheelZoom@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_camera_wheel));
using WheelZoomHook = uint32_t (*)(eeuie_wheel_zoom *, ee_ui_form *, uint32_t);
static WheelZoomHook camera_wheel;
extern "C" int patch_wheel_zoom_execute(WheelZoomHook hook)
{
    return registerCameraHook(camera_wheel, hook);
}

long EEUIEWheelZoom::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!camera_wheel)
        return sNext_camera_wheel(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(camera_wheel(layer::as<eeuie_wheel_zoom *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_wheel_zoom_execute(eeuie_wheel_zoom *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_camera_wheel(layer::obj<EEUIEWheelZoom>(self), layer::obj<UIForm>(form), call->entity));
}

// over: EEUIEGrabScroll::ProcessEvent
extern "C" long (*sNext_camera_grab)(EEUIEGrabScroll*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEGrabScroll@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_camera_grab));
using GrabScrollHook = uint32_t (*)(eeuie_grab_scroll *, ee_ui_form *, uint32_t);
static GrabScrollHook camera_grab;
extern "C" int patch_grab_scroll_execute(GrabScrollHook hook)
{
    return registerCameraHook(camera_grab, hook);
}

long EEUIEGrabScroll::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!camera_grab)
        return sNext_camera_grab(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(camera_grab(layer::as<eeuie_grab_scroll *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_grab_scroll_execute(eeuie_grab_scroll *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_camera_grab(layer::obj<EEUIEGrabScroll>(self), layer::obj<UIForm>(form), call->entity));
}

#include "ee/EEUIFSEUndo.h"
#include "ee/EEUIFSERedo.h"
#include "ee/EESEADeleteUnit.h"

extern "C" void se_undo_queue(int redo)
{
    EEAction* action = redo ? static_cast<EEAction*>(new EEARedo) : new EEAUndo;
    gUserInterface->PostAction(action);
    action->Dereference(); // the queue now holds its own reference
}

extern "C" void eesea_delete_unit_run(ee_se_delete*);
extern "C" void se_unit_delete_by_id(int id, int player)
{
    unsigned long serial = static_cast<uint32_t>(id);
    auto* unit = gWorld.GetUnit(serial);
    if (!unit || !unit->mPlayer || unit->mPlayer->mPlayerID != player) return;
    EESEADeleteUnit action(EESEADeleteUnit::Immediate{}, serial, player);
    eesea_delete_unit_run(layer::as<ee_se_delete*>(&action));
}

static int (*sEditorRead)(void*, int, int, uint8_t);
extern "C" long (*sNext_se_quick_read)(FSFileSpec&, bool, bool, bool)
    __asm__(EE_MOD_DECORATED("?LoadSavedGameFile@@YAJAEAVFSFileSpec@@_N11@Z$next", AGE_NEXT_se_quick_read));

long LoadSavedGameFile(FSFileSpec& inFile, bool inArg2, bool inQuiet, bool inResumeGraphics)
{
    if (sEditorRead) return sEditorRead(&inFile, inArg2, inQuiet, inResumeGraphics);
    return sNext_se_quick_read(inFile, inArg2, inQuiet, inResumeGraphics);
}

extern "C" int patch_se_quick_read(int (*hook)(void*, int, int, uint8_t))
{
    sEditorRead = hook;
    return hook != nullptr;
}

extern "C" int scenario_read(void *spec, int a, int b, uint8_t c)
{
    return static_cast<int>(sNext_se_quick_read(*static_cast<FSFileSpec*>(spec), a, b, c));
}

#include "ee/EEUIFSEPaint.h"
#include "ee/EESEAPaint.h"
#include "ee/EEUIFSETerrain.h"

extern "C" unsigned se_terrain_color_type_count(const ee_se_terrain *p)
{
    return static_cast<unsigned>(layer::obj<EEUIFSETerrain>(p)->mColorTypes.size());
}

extern "C" void se_terrain_color_type_pop(ee_se_terrain *p)
{
    layer::obj<EEUIFSETerrain>(p)->mColorTypes.pop_back();
}

extern "C" void se_terrain_color_type_push(ee_se_terrain *p, ee_color_type *t)
{
    layer::obj<EEUIFSETerrain>(p)->mColorTypes.push_back(layer::obj<EETerrainTypeTable>(t));
}

extern "C" uint32_t se_color_list_count(ee_se_color_list *list)
{
    return static_cast<uint32_t>(layer::obj<EESEUITerrainColorLB>(list)->GetLineCount());
}

extern "C" void se_color_list_remove(ee_se_color_list *list, uint32_t index)
{
    layer::obj<EESEUITerrainColorLB>(list)->DeleteLine(index);
}

extern "C" void se_color_list_select(ee_se_color_list *list, uint32_t index, uint8_t notify, uint8_t scroll)
{
    layer::obj<EESEUITerrainColorLB>(list)->ChangeSelectionIndex(index, notify, scroll);
}

extern "C" void se_color_list_add_colors(ee_se_color_list *list, float (*colors)[3], unsigned n)
{
    std::vector<GEColor> line;
    line.reserve(n);
    for (unsigned i = 0; i < n; ++i) line.emplace_back(colors[i][0], colors[i][1], colors[i][2]);
    layer::obj<EESEUITerrainColorLB>(list)->AppendLine(line);
}

#include "ee/EEScenarioEditorIDs.h"
#include "ee/EEModNative.h"

namespace layer {
extern const EEModHost* gModHost;
extern const EEMod* gMod;
}

namespace {
using EditorChanged = void (*)(ee_ui_control*);
class EditorField final : public UIEditBox {
    EditorChanged mChanged;
public:
    EditorField(unsigned id, unsigned long chars, const GERectangle& rect, UIForm* form,
                unsigned long index, EditorChanged changed)
        : UIEditBox(id, gU531930, chars, false, rect, form, index, 2, changed != nullptr, false), mChanged(changed) {}

    long UpdateKeyboard() override
    {
        long result = UIEditBox::UpdateKeyboard();
        if (mChanged) mChanged(layer::as<ee_ui_control*>(static_cast<UIControl*>(this)));
        return result;
    }

    long MouseLButtonUp() override
    {
        long result = UIEditBox::MouseLButtonUp();
        if (!mChanged) SelectText();
        return result;
    }
};

bool editorSlot(ee_ui_form* form, int* index)
{
    return form && index && *index >= 0 && static_cast<unsigned>(*index) < layer::obj<UIForm>(form)->GetControlCount();
}

void addEditorControl(ee_ui_form* form, ee_ui_control* c, long tab)
{
    auto* editor = static_cast<EEUIFScenarioEditor*>(layer::obj<UIForm>(form));
    auto* control = layer::obj<UIControl>(c);
    char name[64];
    snprintf(name, sizeof name, "Editor%ld_%lu", tab, control->GetIndex());
    // The panel owns even a refused control. The engine detaches accepted controls before closed.
    editor->AddModControl(*layer::gMod, name, control, tab);
}

using UnitsMade = void (*)(ee_se_unit*, int*, ee_ui_form*);
using UnitsEvent = void (*)(ee_se_unit*);
using TerrainMade = void (*)(ee_se_terrain*, int*, ee_ui_form*, void*);
using TerrainClosed = void (*)(ee_se_terrain*);
static UnitsMade unitsMade;
static UnitsEvent unitsClosed, unitsUpdate;
static int (*unitListed)(int);
static TerrainMade terrainMade;
static TerrainClosed terrainClosed;

void onUnitsMade(EESEUnit* panel, EEUIFScenarioEditor* editor, unsigned long& index)
{
    if (index > INT_MAX) return;
    int next = static_cast<int>(index);
    unitsMade(layer::as<ee_se_unit*>(panel), &next, layer::as<ee_ui_form*>(static_cast<UIForm*>(editor)));
    index = next;
}

void onUnitsClosed(EESEUnit* panel, EEUIFScenarioEditor*) { unitsClosed(layer::as<ee_se_unit*>(panel)); }
void onUnitsUpdate(EESEUnit* panel, EEUIFScenarioEditor*) { unitsUpdate(layer::as<ee_se_unit*>(panel)); }
bool onUnitListed(long type, long, long, bool listed) { return listed && unitListed(static_cast<int>(type)); }

void onTerrainMade(EEUIFSETerrain* panel, EEUIFScenarioEditor* editor, unsigned long& index)
{
    if (index > INT_MAX) return;
    int next = static_cast<int>(index);
    terrainMade(layer::as<ee_se_terrain*>(panel), &next, layer::as<ee_ui_form*>(static_cast<UIForm*>(editor)),
                editor->GetTabFont(kEditorTabTerrain));
    index = next;
}

void onTerrainClosed(EEUIFSETerrain* panel, EEUIFScenarioEditor*) { terrainClosed(layer::as<ee_se_terrain*>(panel)); }

template <typename Callback>
bool editorEvent(const char* name, Callback callback)
{
    return layer::gModHost && layer::gMod &&
           layer::gModHost->mOn(*layer::gMod, name, reinterpret_cast<EEModFunction>(callback));
}
}

extern "C" int native_editor_units(UnitsMade made, UnitsEvent closed, UnitsEvent update, int (*listed)(int))
{
    unitsMade = made;
    unitsClosed = closed;
    unitsUpdate = update;
    unitListed = listed;
    // Register creation last. A failed registration must never leave a panel with no cleanup.
    if (!editorEvent<EEModEditorUnitsFunction>("editor_units_closed", onUnitsClosed) ||
        !editorEvent<EEModEditorUnitsFunction>("editor_units_update", onUnitsUpdate) ||
        (listed && !editorEvent<EEModEditorUnitListedFunction>("editor_unit_listed", onUnitListed)) ||
        !editorEvent<EEModEditorUnitsMadeFunction>("editor_units_made", onUnitsMade)) return 0;
    return 3;
}

extern "C" int native_editor_terrain(TerrainMade made, TerrainClosed closed)
{
    terrainMade = made;
    terrainClosed = closed;
    return editorEvent<EEModEditorTerrainFunction>("editor_terrain_closed", onTerrainClosed) &&
           editorEvent<EEModEditorTerrainMadeFunction>("editor_terrain_made", onTerrainMade) ? 2 : 0;
}

extern "C" void editor_units_add_control(ee_ui_form *form, ee_ui_control *c)
{
    addEditorControl(form, c, kEditorTabUnits);
}

extern "C" void editor_terrain_add_control(ee_ui_form *form, ee_ui_control *c)
{
    addEditorControl(form, c, kEditorTabTerrain);
}

extern "C" void native_editor_delete(ee_ui_control *control)
{
    if (control) delete layer::obj<UIControl>(control);
}

extern "C" ee_ui_control *native_editor_search(unsigned id, const float rect[4], ee_ui_form *form, int *index,
                                               EditorChanged changed)
{
    if (!gU531930 || !editorSlot(form, index)) return nullptr;
    UIControl* control = new EditorField(id, 5, controlRectangle(rect), layer::obj<UIForm>(form), *index, changed);
    ++*index;
    return layer::as<ee_ui_control*>(control);
}

extern "C" ee_ui_control *edit_box_line_new(unsigned id, unsigned long chars, const float rect[4],
                                            ee_ui_form *form, int *index)
{
    if (!gU531930 || !editorSlot(form, index)) return nullptr;
    UIControl* control = new EditorField(id, chars, controlRectangle(rect), layer::obj<UIForm>(form), *index, nullptr);
    ++*index;
    return layer::as<ee_ui_control*>(control);
}

extern "C" ee_ui_control *check_box_new(unsigned id, const void *text, const float rect[4],
                                        ee_ui_form *form, int *index)
{
    if (!gU531934 || !text || !editorSlot(form, index)) return nullptr;
    UIControl* box = new UICheckBox(id, *static_cast<const UWideString*>(text), gU531934, controlRectangle(rect),
                                    layer::obj<UIForm>(form), *index, 0, false);
    ++*index;
    return layer::as<ee_ui_control*>(box);
}

extern "C" void ui_check_box_check(ui_check_box *box, int on)
{
    layer::obj<UICheckBox>(box)->SetChecked(on != 0);
}

extern "C" ee_ui_control *combo_box_new(unsigned id, void *font, const float rect[4], ee_ui_form *form, int *index)
{
    if (!font || !editorSlot(form, index)) return nullptr;
    auto* box = new UIComboBox(id, 1, {}, static_cast<GEFont*>(font), controlRectangle(rect), 300,
                               layer::obj<UIForm>(form), *index, 255, 0);
    ++*index;
    box->SetListBoxAlwaysDirty(true);
    return layer::as<ee_ui_control*>(static_cast<UIControl*>(box));
}

extern "C" void combo_box_append(ui_combo_box *box, void *wstr)
{
    layer::obj<UIComboBox>(box)->AppendLine(*static_cast<UWideString*>(wstr));
}

extern "C" void combo_box_select(ui_combo_box *box, unsigned line)
{
    layer::obj<UIComboBox>(box)->SetCurrentSelection(line);
}

extern "C" void combo_box_style(ui_combo_box *box)
{
    auto* combo = layer::obj<UIComboBox>(box);
    combo->GetGEText()->SetFgColor(GEColor(0.99607843f, 0.96862745f, 0.1254902f));
    combo->GetGEText()->SetIsTransparent(true);
    combo->SetListBoxSelectedBgColor(GEColor(0.0f, 0.0f, 1.0f));
}

// Native camera events are installed only during EEModMain. The host routes the
// pitch to the minimap outline too, including its choice of zoom and mode.
static bool keepCameraFocus(const EEUnit*, bool) { return false; }
static bool changeEpicPitch;
static float cameraPitch(float zoom, long mode, float pitch)
{
    if (!changeEpicPitch || mode != 1) return pitch;
    // Keep a previous mod's offset from the host curve. GetPitch does not ask the event.
    float original = EECameraControl::GetPitch(zoom, mode);
    return EECameraControl::GetPitch(zoom * 0.95f, mode) + (pitch - original);
}

extern "C" int native_camera_focus(void)
{
    EEModCameraFollowEndsFunction callback = keepCameraFocus;
    return editorEvent("camera_follow_ends", callback);
}

extern "C" int native_camera_pitch(int epic)
{
    changeEpicPitch = epic != 0;
    EEModCameraPitchFunction callback = cameraPitch;
    return editorEvent("camera_pitch", callback);
}

// over: UIEditBox::UpdateKeyboard
extern "C" long (*sNext_edit_focus)(UIEditBox*)
    __asm__(EE_MOD_DECORATED("?UpdateKeyboard@UIEditBox@@UEAAJXZ$next", AGE_NEXT_edit_focus));
static bool releaseOutside;
extern "C" void native_edit_focus(int enabled)
{
    releaseOutside = enabled != 0;
}

long UIEditBox::UpdateKeyboard()
{
    long result = sNext_edit_focus(this);
    if (releaseOutside) {
        UIForm* form = GetForm();
        auto* button = UIManager::GetLMouseButton();
        if (form && form->GetKeyboardCaptured() == this && button && button->JustPressed() &&
            !GetRectangle().Contains(GetMouseLocation()))
            ReleaseCapturedKeyboard();
    }
    return result;
}

// over: UIManager::Push
extern "C" long (*sNext_form_push)(UIManager*, UIForm*)
    __asm__(EE_MOD_DECORATED("?Push@UIManager@@QEAAJPEAVUIForm@@@Z$next", AGE_NEXT_form_push));
// over: UIManager::SwapForm
extern "C" long (*sNext_form_swap)(UIManager*, UIForm*)
    __asm__(EE_MOD_DECORATED("?SwapForm@UIManager@@QEAAJPEAVUIForm@@@Z$next", AGE_NEXT_form_swap));
// over: UIManager::PopTo
extern "C" long (*sNext_form_pop_to)(UIManager*, UIForm*)
    __asm__(EE_MOD_DECORATED("?PopTo@UIManager@@QEAAJPEAVUIForm@@@Z$next", AGE_NEXT_form_pop_to));
// over: UIManager::Pop
extern "C" long (*sNext_form_pop)(UIManager*)
    __asm__(EE_MOD_DECORATED("?Pop@UIManager@@QEAAJXZ$next", AGE_NEXT_form_pop));

using FormChange = long (*)(int, void*, void*, ee_ui_form*);
static FormChange formChange;
static bool redrawForms;
extern "C" void native_form_changes(int redraw, FormChange policy)
{
    redrawForms = redraw != 0;
    formChange = policy;
}

extern "C" long native_form_next(int op, void* manager, ee_ui_form* form)
{
    UIManager* m = layer::obj<UIManager>(manager);
    UIForm* f = layer::obj<UIForm>(form);
    switch (op) {
    case 0: return sNext_form_push(m, f);
    case 1: return sNext_form_swap(m, f);
    case 2: return sNext_form_pop_to(m, f);
    case 3: return sNext_form_pop(m);
    default: return -1;
    }
}

// PopTo calls Pop under the form-stack locks. Run the policy and redraw only once.
static thread_local UIManager* changingForm;
static long changeForm(int op, UIManager* manager, UIForm* form)
{
    auto* f = layer::as<ee_ui_form*>(form);
    if (!formChange || changingForm == manager)
        return native_form_next(op, manager, f);
    struct Restore {
        UIManager* previous = changingForm;
        ~Restore() { changingForm = previous; }
    } restore;
    changingForm = manager;
    long result = formChange(op, manager, nullptr, f);
    if (redrawForms && result == 0) manager->RedrawAll();
    return result;
}

long UIManager::Push(UIForm* form) { return changeForm(0, this, form); }
long UIManager::SwapForm(UIForm* form) { return changeForm(1, this, form); }
long UIManager::PopTo(UIForm* form) { return changeForm(2, this, form); }
long UIManager::Pop() { return changeForm(3, this, nullptr); }

// over: EEUserInterface::ResizeGameScreen
extern "C" void (*sNext_other_resize)(EEUserInterface*, unsigned long, unsigned long, bool, bool)
    __asm__(EE_MOD_DECORATED("?ResizeGameScreen@EEUserInterface@@QEAAXKK_N0@Z$next", AGE_NEXT_other_resize));

static EditorResize otherResize;
extern "C" int patch_other_resolution(EditorResize hook, int *of)
{
    if (of) *of = 1;
    if (!hook || (otherResize && otherResize != hook)) return 0;
    otherResize = hook;
    return 1;
}

void EEUserInterface::ResizeGameScreen(unsigned long w, unsigned long h, bool force, bool flag)
{
    if (resizingEditor || !otherResize || this != gUserInterface || w > INT_MAX || h > INT_MAX)
        return sNext_other_resize(this, w, h, force, flag);
    otherResize(int(w), int(h), force, flag);
}

extern "C" void native_resize_other(int w, int h, int force, int flag)
{
    sNext_other_resize(gUserInterface, w, h, force != 0, flag != 0);
}

#include "ee/EEUIFScenarioEditorEvents.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGStatusButton.h"
#include <tuple>

// Editor input. Keep the UIEntity in the same nested dispatch as keyboard and wheel events.
// over: EEUIEDisableMouseMove::ProcessEvent
extern "C" long (*sNext_disable_mouse_move_execute)(EEUIEDisableMouseMove*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEDisableMouseMove@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_disable_mouse_move_execute));
using EEUIEDisableMouseMoveHook = uint32_t (*)(eeuie_disable_mouse_move *, ee_ui_form *, uint32_t);
static EEUIEDisableMouseMoveHook disable_mouse_move_execute;
extern "C" int patch_disable_mouse_move_execute(EEUIEDisableMouseMoveHook hook)
{
    return registerCameraHook(disable_mouse_move_execute, hook);
}

long EEUIEDisableMouseMove::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!disable_mouse_move_execute)
        return sNext_disable_mouse_move_execute(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(disable_mouse_move_execute(layer::as<eeuie_disable_mouse_move *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_disable_mouse_move_execute(eeuie_disable_mouse_move *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_disable_mouse_move_execute(layer::obj<EEUIEDisableMouseMove>(self), layer::obj<UIForm>(form), call->entity));
}

// over: EEUIERotateCamera::ProcessEvent
extern "C" long (*sNext_rotate_camera_execute)(EEUIERotateCamera*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIERotateCamera@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_rotate_camera_execute));
using EEUIERotateCameraHook = uint32_t (*)(eeuie_rotate_camera *, ee_ui_form *, uint32_t);
static EEUIERotateCameraHook rotate_camera_execute;
extern "C" int patch_rotate_camera_execute(EEUIERotateCameraHook hook)
{
    return registerCameraHook(rotate_camera_execute, hook);
}

long EEUIERotateCamera::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!rotate_camera_execute)
        return sNext_rotate_camera_execute(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(rotate_camera_execute(layer::as<eeuie_rotate_camera *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_rotate_camera_execute(eeuie_rotate_camera *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_rotate_camera_execute(layer::obj<EEUIERotateCamera>(self), layer::obj<UIForm>(form), call->entity));
}

// over: EEUIEReturnToHomeRotation::ProcessEvent
extern "C" long (*sNext_home_rotation_execute)(EEUIEReturnToHomeRotation*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEReturnToHomeRotation@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_home_rotation_execute));
using EEUIEReturnToHomeRotationHook = uint32_t (*)(eeuie_return_to_home_rotation *, ee_ui_form *, uint32_t);
static EEUIEReturnToHomeRotationHook home_rotation_execute;
extern "C" int patch_home_rotation_execute(EEUIEReturnToHomeRotationHook hook)
{
    return registerCameraHook(home_rotation_execute, hook);
}

long EEUIEReturnToHomeRotation::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (!home_rotation_execute)
        return sNext_home_rotation_execute(this, inForm, inEntity);
    CameraDispatch call(inForm, inEntity);
    return call.finish(home_rotation_execute(layer::as<eeuie_return_to_home_rotation *>(this), layer::as<ee_ui_form *>(inForm), 0));
}

extern "C" uint32_t eeuie_return_to_home_rotation_execute(eeuie_return_to_home_rotation *self, ee_ui_form *form, uint32_t)
{
    auto* call = CameraDispatch::current;
    return call->forwarded(sNext_home_rotation_execute(layer::obj<EEUIEReturnToHomeRotation>(self), layer::obj<UIForm>(form), call->entity));
}

extern "C" long (*sNext_se_command_move)(EESEUICCommandUnits*, const GE2DPoint&)
    __asm__(EE_MOD_DECORATED("?MouseMove@EESEUICCommandUnits@@UEAAJAEBVGE2DPoint@@@Z$next", AGE_NEXT_se_command_move));

using EditorMove = int (*)(eeseuic_command_units*, void*);
static EditorMove editorMove;
extern "C" int patch_se_command_move(EditorMove hook)
{
    editorMove = hook;
    return hook != nullptr;
}

long EESEUICCommandUnits::MouseMove(const GE2DPoint& inLocation)
{
    if (!editorMove) return sNext_se_command_move(this, inLocation);
    GE2DPoint point(inLocation);
    return editorMove(layer::as<eeseuic_command_units*>(this), &point);
}

extern "C" int eeseuic_command_units_mouse_move(eeseuic_command_units *c, void *at)
{
    return static_cast<int>(sNext_se_command_move(layer::obj<EESEUICCommandUnits>(c), *static_cast<GE2DPoint*>(at)));
}

extern "C" int native_editor_shift(void) { return UIControl::ShiftKeyPressed(); }
extern "C" int native_editor_control(void) { return UIControl::ControlKeyPressed(); }

extern "C" int native_editor_reload(const char *path, int (*read)(void*, int, int, uint8_t))
{
    FSFileSpec spec{UString(path)};
    return read(&spec, 1, 1, 1);
}

// Native camera policy leaves the global fog and visibility flag untouched.
extern "C" long (*sNext_editor_opening_mode)()
    __asm__(EE_MOD_DECORATED("?EEEditorOpeningMode@@YAJXZ$next", AGE_NEXT_editor_opening_mode));
extern "C" bool (*sNext_editor_camera)()
    __asm__(EE_MOD_DECORATED("?EEUseFreeCameraRange@@YA_NXZ$next", AGE_NEXT_editor_camera));
extern "C" bool (*sNext_editor_camera_floor)()
    __asm__(EE_MOD_DECORATED("?EEUseFreeCameraFloor@@YA_NXZ$next", AGE_NEXT_editor_camera_floor));
extern "C" bool (*sNext_rotate_free)()
    __asm__(EE_MOD_DECORATED("?EEAllowCameraRotation@@YA_NXZ$next", AGE_NEXT_rotate_free));
extern "C" void (*sNext_free_turn)(EECameraControl*, const GE3DPoint&)
    __asm__(EE_MOD_DECORATED("?EEFreeCameraTurn@@YAXPEAVEECameraControl@@AEBVGE3DPoint@@@Z$next", AGE_NEXT_free_turn));
extern "C" float (*sNext_camera_eye_z)(GETerrainMesh*, float, float)
    __asm__(EE_MOD_DECORATED("?EECameraEyeHeight@@YAMPEAVGETerrainMesh@@MM@Z$next", AGE_NEXT_camera_eye_z));

static const uint8_t *editorRangeFree, *editorFloorFree, *editorRotateFree;
static void (*editorTurn)(ee_camera*, float*);
static float (*editorEye)(const void*, float, float);

extern "C" int patch_editor_camera(const uint8_t *not_free, const uint8_t *floor_free)
{
    if (!not_free || !floor_free) return 0;
    editorRangeFree = not_free;
    editorFloorFree = floor_free;
    return 3;
}

extern "C" int editor_camera_patches(void) { return 3; } // range, floor, opening mode

long EEEditorOpeningMode()
{
    return editorRangeFree ? 0 : sNext_editor_opening_mode();
}

bool EEUseFreeCameraRange()
{
    return editorRangeFree ? *editorRangeFree != 0 : sNext_editor_camera();
}

bool EEUseFreeCameraFloor()
{
    return editorFloorFree ? *editorFloorFree != 0 : sNext_editor_camera_floor();
}

extern "C" int patch_rotate_free(const uint8_t *allowed)
{
    editorRotateFree = allowed;
    return allowed != nullptr;
}

bool EEAllowCameraRotation()
{
    return editorRotateFree ? *editorRotateFree != 0 : sNext_rotate_free();
}

extern "C" int patch_camera_eye_z(float (*hook)(const void*, float, float))
{
    editorEye = hook;
    return hook ? 2 : 0; // ClampHeight samples both the eye and its forward offset
}

float EECameraEyeHeight(GETerrainMesh* inMesh, float inX, float inY)
{
    return editorEye ? editorEye(inMesh, inX, inY) : sNext_camera_eye_z(inMesh, inX, inY);
}

extern "C" int patch_free_turn(void (*hook)(ee_camera*, float*))
{
    editorTurn = hook;
    return hook != nullptr;
}

void EEFreeCameraTurn(EECameraControl* inCamera, const GE3DPoint& inAngles)
{
    if (!editorTurn) return sNext_free_turn(inCamera, inAngles);
    float angles[] = {inAngles.GetX(), inAngles.GetY(), inAngles.GetZ()};
    editorTurn(layer::as<ee_camera*>(inCamera), angles);
}

// Rotate -> GoTo -> KeepPose writes interpolation state. Never copy the camera's owned keys or unit references.
extern "C" void native_editor_turn(ee_camera *cam, float *angles, float (*lift)(ee_camera*), float limit)
{
    auto& c = *layer::obj<EECameraControl>(cam);
    auto state = std::tie(c.mQ014, c.mQ024, c.mQ04C, c.mQ05C, c.mStartOffset, c.mEndOffset, c.mStartFocus,
                          c.mEndFocus, c.mWait, c.mChanged, c.mRate, c.mWaited, c.mFraction);
    float before = lift(cam);
    auto saved = std::apply([](const auto&... field) { return std::make_tuple(field...); }, state);
    sNext_free_turn(&c, GE3DPoint(angles[0], angles[1], angles[2]));
    float after = lift(cam);
    if (!(before >= 0 && after > limit && after > before + 1e-4f)) return;
    state = saved;
    if (angles[0] != 0) sNext_free_turn(&c, GE3DPoint(angles[0], 0, 0));
}
extern "C" void (*sNext_icon_bar_refresh)(EEUICUnitIconBar*)
    __asm__(EE_MOD_DECORATED("?Update@EEUICUnitIconBar@@QEAAXXZ$next", AGE_NEXT_icon_bar_refresh));
extern "C" long (*sNext_icon_bar_draw_text)(EEUICUnitIconBar*)
    __asm__(EE_MOD_DECORATED("?DrawTextA@EEUICUnitIconBar@@UEAAJXZ$next", AGE_NEXT_icon_bar_draw_text));

using CardRefresh = void (*)(ee_icon_bar*);
static CardRefresh cardRefresh;
static int (*cardDraw)(ee_icon_bar*);

static long cardByType(const EEComplexUnit*, long type, long, long, long current)
{
    return current < 0 ? type : current;
}

extern "C" int native_card_folding(void)
{
    return editorEvent<EEModSelectionCardFunction>("selection_card", cardByType);
}

extern "C" int patch_icon_bar_refresh(CardRefresh hook, CardRefresh *original)
{
    if (!hook || !original) return 0;
    *original = [](ee_icon_bar* bar) { sNext_icon_bar_refresh(layer::obj<EEUICUnitIconBar>(bar)); };
    cardRefresh = hook;
    return 1;
}

void EEUICUnitIconBar::Update()
{
    if (!cardRefresh) return sNext_icon_bar_refresh(this);
    cardRefresh(layer::as<ee_icon_bar*>(this));
}

// FoldCards already maintains buttons, spacing, mean health and the shift-drag ID groups.
extern "C" int native_card_kinds(ee_icon_bar *bar, int *kinds, int capacity)
{
    auto* b = layer::obj<EEUICUnitIconBar>(bar);
    if (!b->mIsFolded || b->mCardUnits.size() > static_cast<size_t>(capacity)) return 0;
    for (size_t i = 0; i < b->mCardUnits.size(); ++i) {
        auto* unit = b->GetUnit(i);
        if (!unit || !unit->GetUnitClass()) return 0;
        kinds[i] = static_cast<int>(unit->GetUnitClass()->mUnitType);
    }
    return static_cast<int>(b->mCardUnits.size());
}

extern "C" int patch_icon_bar_draw_text(int (*hook)(ee_icon_bar*))
{
    cardDraw = hook;
    return hook != nullptr;
}

long EEUICUnitIconBar::DrawTextA()
{
    if (!cardDraw) return sNext_icon_bar_draw_text(this);
    return cardDraw(layer::as<ee_icon_bar*>(this));
}

extern "C" int native_card_counts(ee_icon_bar *bar, int *counts, int capacity)
{
    const auto& numbers = layer::obj<EEUICUnitIconBar>(bar)->mCopiedNumbers;
    if (numbers.size() > static_cast<size_t>(capacity)) return 0;
    for (size_t i = 0; i < numbers.size(); ++i) counts[i] = static_cast<int>(numbers[i]);
    return static_cast<int>(numbers.size());
}

extern "C" int native_card_base_text(ee_icon_bar *bar, int custom)
{
    auto* b = layer::obj<EEUICUnitIconBar>(bar);
    if (!custom) return static_cast<int>(sNext_icon_bar_draw_text(b));
    // Stock DrawTextA draws the counts then forwards to the base. Replace only its counts,
    // leaving the copied frame intact even during a nested draw.
    return static_cast<int>(b->UIControl::DrawTextA());
}

extern "C" int native_queue_base_text(ee_status_button *button)
{
    return static_cast<int>(layer::obj<EEUIFMGStatusButton>(button)->UIButton::DrawTextA());
}

extern "C" ee_text *text_new(ee_font *font)
{
    if (!font) return nullptr;
    auto* text = new GEText(layer::obj<GEFont>(font));
    text->SetIsTransparent(true);
    return layer::as<ee_text*>(text);
}

extern "C" void text_set_font(ee_text *o, ee_font *v)
{
    if (v && layer::obj<GEText>(o)->mFont != layer::obj<GEFont>(v))
        layer::obj<GEText>(o)->SetFont(layer::obj<GEFont>(v));
}

extern "C" void text_set_number(ee_text *t, int n)
{
    char digits[24];
    snprintf(digits, sizeof digits, "%d", n);
    layer::obj<GEText>(t)->SetText(UWideString(digits));
}

extern "C" void ui_form_draw_clipped_text(ee_ui_form *form, const float rect[4], ee_text *text, void *control)
{
    layer::obj<UIForm>(form)->DrawClippedText(controlRectangle(rect), layer::obj<GEText>(text),
                                             layer::obj<UIControl>(control));
}

using ElevationMade = void (*)(ee_se_elevation*, int*, ee_ui_form*);
using ElevationClosed = void (*)(ee_se_elevation*);
static ElevationMade elevationMade;
static ElevationClosed elevationClosed;

static void onElevationMade(EEUIFSEElevation* panel, EEUIFScenarioEditor* editor, unsigned long& index)
{
    if (index > INT_MAX) return;
    int next = static_cast<int>(index);
    elevationMade(layer::as<ee_se_elevation*>(panel), &next, layer::as<ee_ui_form*>(static_cast<UIForm*>(editor)));
    index = next;
}

static void onElevationClosed(EEUIFSEElevation* panel, EEUIFScenarioEditor*)
{
    elevationClosed(layer::as<ee_se_elevation*>(panel));
}

extern "C" int native_editor_elevation(ElevationMade made, ElevationClosed closed)
{
    elevationMade = made;
    elevationClosed = closed;
    return editorEvent<EEModEditorElevationFunction>("editor_elevation_closed", onElevationClosed) &&
           editorEvent<EEModEditorElevationMadeFunction>("editor_elevation_made", onElevationMade) ? 2 : 0;
}

extern "C" void editor_elevation_add_control(ee_ui_form *form, ee_ui_control *c)
{
    addEditorControl(form, c, kEditorTabElevation);
}

// Append the missing terrain rows before EEUIFSETerrain::Load fills their preview textures.
// Keep the database and the stock list's existing indices unchanged.
extern "C" void native_editor_cliffs(ee_se_terrain *panel, const char *rock1, const char *rock2)
{
    auto* p = layer::obj<EEUIFSETerrain>(panel);
    if (!p->mTerrainType || p->mTerrainType->GetLineCount() != p->mTerrains.size() || !gResource) return;
    for (auto* terrain : EETerrainTable::sTable) {
        if (!terrain || terrain->mTerrainType != kTerrainCliff ||
            std::find(p->mTerrains.begin(), p->mTerrains.end(), terrain) != p->mTerrains.end()) continue;
        EESEUITTData row;
        const char* name = terrain->mName;
        if (name && !strcmp(name, "CliffRock \\")) row.mName = UWideString(rock1);
        else if (name && !strcmp(name, "CliffRock /")) row.mName = UWideString(rock2);
        else gResource->GetString(name && !strcmp(name, "Cliffwinter /") ? 22019 : terrain->mNameID, row.mName);
        auto* type = EETerrainTypeTable::Get(terrain->mColorType);
        auto found = std::find(p->mColorTypes.begin(), p->mColorTypes.end(), type);
        if (type && found != p->mColorTypes.end()) row.mColorSet = found - p->mColorTypes.begin();
        p->mTerrains.push_back(terrain);
        p->mTerrainType->AppendLine(row);
    }
}

// over: EEUIFScenarioEditor::DrawBackground
extern "C" { typedef void (*editor_frame_hook)(ee_editor_form*); }
static editor_frame_hook sBeforeFrame;
extern "C" int native_editor_frame(editor_frame_hook hook)
{
    sBeforeFrame = hook;
    return hook != nullptr;
}
extern "C" long (*sNext_editor_frame)(EEUIFScenarioEditor*, const GERectangle&)
    __asm__(EE_MOD_DECORATED("?DrawBackground@EEUIFScenarioEditor@@UEAAJAEBVGERectangle@@@Z$next", AGE_NEXT_editor_frame));
long EEUIFScenarioEditor::DrawBackground(const GERectangle& inRectangle)
{
    if (sBeforeFrame) sBeforeFrame(layer::as<ee_editor_form*>(this));
    return sNext_editor_frame(this, inRectangle);
}

// over: EEUIEMSEMultiPlayer::ProcessEvent
// The C policy decides only whether to enter. Keep the original entity and result entirely on the host side.
extern "C" { typedef int (*multiplayer_allowed_hook)(void); }
static multiplayer_allowed_hook sAllowMultiplayer;
extern "C" int native_main_multiplayer(multiplayer_allowed_hook hook)
{
    sAllowMultiplayer = hook;
    return hook != nullptr;
}
extern "C" long (*sNext_main_multiplayer)(EEUIEMSEMultiPlayer*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEMSEMultiPlayer@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_main_multiplayer));
long EEUIEMSEMultiPlayer::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sAllowMultiplayer && !sAllowMultiplayer()) return kErrorOK;
    return sNext_main_multiplayer(this, inForm, inEntity);
}

namespace {
class MessageAction final : public EEAction {
public:
    explicit MessageAction(void (*run)(void*)) : EEAction(false), mRun(run) {}
    void Virtual4() override { mRun(this); }
    void Virtual8() override {} // Showing a notice is not undoable.
private:
    void (*mRun)(void*);
};
}
extern "C" void ui_action_queue_own(void **, void *exec)
{
    if (!gUserInterface || !exec) return;
    auto* action = new MessageAction(reinterpret_cast<void (*)(void*)>(exec));
    gUserInterface->PostAction(action);
    action->Dereference();
}

// The single-player form owns edit 8. Persist the name once before each transition (including back and load).
static bool sKeepName;
extern "C" void native_sp_buttons(void) { sKeepName = true; }
static void keepPlayerName(UIForm* form)
{
    if (!sKeepName || !form || form->GetControlCount() <= kSinglePlayerPlayerNameEditBox) return;
    auto* box = dynamic_cast<UIEditBox*>(form->GetControl(kSinglePlayerPlayerNameEditBox));
    if (!box || !box->GetLineCount()) return;
    const char* text = box->GetText(0);
    if (!text || !*text || gPlayerName == text) return;
    char name[64];
    snprintf(name, sizeof name, "%s", text);
    gPlayerName = name;
    gGamePreferences.Save();
}

// over: EEUIESPECampaign::ProcessEvent
extern "C" long (*sNext_sp_campaign)(EEUIESPECampaign*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPECampaign@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_campaign));
long EEUIESPECampaign::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_campaign(this, inForm, inEntity);
}

// over: EEUIESPECivCampaign::ProcessEvent
extern "C" long (*sNext_sp_civ)(EEUIESPECivCampaign*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPECivCampaign@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_civ));
long EEUIESPECivCampaign::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_civ(this, inForm, inEntity);
}

// over: EEUIESPELearningScenarios::ProcessEvent
extern "C" long (*sNext_sp_learning)(EEUIESPELearningScenarios*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPELearningScenarios@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_learning));
long EEUIESPELearningScenarios::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_learning(this, inForm, inEntity);
}

// over: EEUIESPELoadGame::ProcessEvent
extern "C" long (*sNext_sp_load)(EEUIESPELoadGame*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPELoadGame@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_load));
long EEUIESPELoadGame::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_load(this, inForm, inEntity);
}

// over: EEUIESPEMainMenu::ProcessEvent
extern "C" long (*sNext_sp_menu)(EEUIESPEMainMenu*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPEMainMenu@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_menu));
long EEUIESPEMainMenu::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_menu(this, inForm, inEntity);
}

// over: EEUIESPERandomMap::ProcessEvent
extern "C" long (*sNext_sp_random)(EEUIESPERandomMap*, UIForm*, UIEntity*)
    __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIESPERandomMap@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", AGE_NEXT_sp_random));
long EEUIESPERandomMap::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    keepPlayerName(inForm);
    return sNext_sp_random(this, inForm, inEntity);
}

// The single-line field uses the stock Enter trigger (including IME handling). The UI manager
// can still hold the queued event after the terrain tab has detached and deleted the field.
namespace {
class RGBEnter final : public UIEvent {
public:
    UIEditBox* field;
    int (*submit)(const char*);
    RGBEnter(UIEditBox* box, int (*add)(const char*)) : field(box), submit(add) {}

    long ProcessEvent(UIForm* form, UIEntity* entity) override
    {
        if (field && field == entity && field->GetForm() == form) {
            if (submit(field->GetText(0))) field->SetText(UWideString(""));
            else field->SelectText();
        }
        return kErrorOK;
    }
};

class RGBInput final : public UIEditBox {
    RGBEnter* enter;
public:
    RGBInput(unsigned id, const GERectangle& rect, UIForm* form, unsigned long index, int (*submit)(const char*))
        : UIEditBox(id, gU531930, 7, false, rect, form, index, 2, false, false), enter(new RGBEnter(this, submit))
    {
        SetTriggerEvent(kControlTriggerEnterPressed, enter);
        SetText(UWideString("RRGGBB"));
    }

    long MouseLButtonUp() override
    {
        long result = UIEditBox::MouseLButtonUp();
        SelectText();
        return result;
    }

    ~RGBInput() override
    {
        enter->field = nullptr;
        enter->Dereference();
    }
};
}

extern "C" ee_ui_control *native_editor_rgb(unsigned id, const float rect[4], ee_ui_form *form,
                                            int *index, int (*submit)(const char*))
{
    if (!submit || !gU531930 || !editorSlot(form, index)) return nullptr;
    UIControl* box = new RGBInput(id, controlRectangle(rect), layer::obj<UIForm>(form), *index, submit);
    ++*index;
    return layer::as<ee_ui_control*>(box);
}

// over: EEDrawChatName
#include "api/chat.h"
#include <atomic>
extern "C" void (*sNext_chat_name)(UIForm*, const GERectangle&, GEText*, UIControl*)
    __asm__(EE_MOD_DECORATED("?EEDrawChatName@@YAXPEAVUIForm@@AEBVGERectangle@@PEAVGEText@@PEAVUIControl@@@Z$next", AGE_NEXT_chat_name));
static std::atomic<native_chat_lookup> chatLookup{nullptr};

extern "C" int native_chat_name(native_chat_lookup lookup)
{
    chatLookup.store(lookup);
    return lookup != nullptr;
}

void EEDrawChatName(UIForm* form, const GERectangle& clip, GEText* name, UIControl* control)
{
    auto lookup = chatLookup.load();
    native_chat_title title;
    if (!lookup || !name || !name->GetFont() || !lookup(name->GetText(), &title))
        return sNext_chat_name(form, clip, name, control);

    // Use the referencing constructor and assignment. The implicit copy ctor would borrow the font
    // but release it on destruction. A nested draw must still see the complete, unchanged name.
    GEText piece(name->GetFont());
    piece = *name;
    auto width = [&](const char* text) {
        piece.SetText(UWideString(text));
        return piece.GetTextExtent().GetRight() - piece.GetTextExtent().GetLeft();
    };
    const float x = name->GetLocation().GetX(), y = name->GetLocation().GetY();
    const float end = x + width(name->GetText());
    char tail[sizeof title.arrow + sizeof title.to];
    snprintf(tail, sizeof tail, "%s%s", title.arrow, title.to);
    const float arrow = std::floor(end - width(tail));
    const float to = std::floor(end - width(title.to));
    auto draw = [&](float left, const char* text, const float* rgb) {
        piece.SetText(UWideString(text));
        piece.SetLocation(left, y);
        piece.SetFgColor(GEColor(rgb[0], rgb[1], rgb[2]));
        sNext_chat_name(form, clip, &piece, control);
    };
    static const float white[] = {1.0f, 1.0f, 1.0f};
    draw(x, title.from, title.from_rgb);
    draw(arrow, title.arrow, white);
    draw(to, title.to, title.to_rgb);
}

extern "C" void *ui_control_select_event(ee_ui_control *c)
{
    return layer::obj<UIControl>(c)->GetTriggerEvent(kControlTriggerSelectionChanged);
}

extern "C" void *ui_control_click_event(ee_ui_control *c)
{
    return layer::obj<UIControl>(c)->GetTriggerEvent(kControlTriggerButtonUp);
}

extern "C" int native_test_select(ee_ui_control *control, unsigned line)
{
    auto* combo = dynamic_cast<UIComboBox*>(layer::obj<UIControl>(control));
    if (!combo || !combo->GetListBox() || line >= combo->GetListBox()->GetLineCount()) return 0;
    combo->SetCurrentSelection(line);
    combo->FireTriggerEvent(kControlTriggerSelectionChanged);
    return 1;
}
