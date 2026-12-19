// Age of AI on OpenEE64: the names of his game/api/messages.c (and gen/messages.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <map>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GERectangle.h"
#include "lle/NEMessage.h"
#include "lle/U2DPoint.h"
#include "lle/UIEvent.h"
#include "lle/UResourceFile.h"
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
#include "lle/GETerrainMesh.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DPolygon.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/FSRestorable.h"
#include "lle/FSPersistent.h"
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEMouse.h"
#include "ee/EEMiniMap.h"
#include "ee/EECheatCodes.h"
#include "ee/EmpireEarth.h"
#include "ee/EEUserInterface.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEClient.h"
#include "ee/EEServer.h"
#include "ee/EEAction.h"
#include "ee/EEAAddChatMessage.h"
#include "ee/EEUIEProcessTimerExpired.h"
#include "ee/EEMedia.h"
#include "ee/EESoundObject.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEFormation.h"
#include "ee/EEPhysics.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGPatrol.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEActiveGroup.h"
#include "ee/EEUGExplore.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/EEAIArea.h"
#include "ee/EETown.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUCTransport.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEGameSound.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEUIManager.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include <new>
#include <vector>
#include "lle/NESynchronousCommunications.h"
#include "ee/EEModNative.h"
#include <mbstring.h>
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/UIButton.h"
#include "lle/UIBlinkingButton.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UIFormManager.h"
#include "ee/EEAUserPauseGame.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEUISCIFormManager.h"
#include "ee/EEUIESLLoadScreen.h"
#include "ee/EEUIESLSaveScreen.h"
#include "ee/EEUIEGameSettingsEvents.h"
#include "ee/EEUIEMainGameOptionsEvents.h"
#include "ee/EEUIEMainGameOptionsEvents.h"
#include "ee/EEGamePreferences.h"
#include "ee/EECameraControl.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEUIFMGStatusButton.h"
#include "ee/EEUIFMGUnitHack.h"
#include "ee/EEUIManagerEvents.h"
#include "ee/EEUIEMGHotKeyStatusButton.h"
#include "ee/EEUIEMainGameEvents.h"
#include "lle/NEProtocol.h"
#include "ee/EERenderObject.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" void attack_msg_make(ee_attack_msg *msg, int from, unsigned target, int queued)
{
    // his callers' buffers are 0x40 bytes, aligned 8
    static_assert(sizeof(EEMAttackUnit) <= 0x40 && alignof(EEMAttackUnit) <= 8, "EEMAttackUnit does not fit his buffer");
    EEMAttackUnit* theMessage = new (msg) EEMAttackUnit(static_cast<long>(static_cast<int32_t>(target)),
                                                        static_cast<uint8_t>(queued) != 0, false);
    theMessage->SetOriginatingSlot(static_cast<unsigned char>(from));
}

extern "C" const char *chat_msg_get_text(const ee_chat_msg *msg)
{
    return layer::obj<EEMInGameChat>(msg)->mText.mString;
}

// Queue recipient changes through the same stock input path as the chat
// and diplomacy events. ds_send_text queues the chat and restores the choices.
extern "C" void chat_type_send(int type)
{
    if (gCommunications)
        gCommunications->ProcessLocalUserInput(new EEMSelectPlayerChatType(static_cast<long>(type)), kSlotNone);
}

extern "C" void chat_pick_send(int player, int on)
{
    if (gCommunications && player >= 0 && player < 17)
        gCommunications->ProcessLocalUserInput(new EEMSelectCustomPlayerForChat(player, on != 0), kSlotNone);
}

extern "C" void *chat_msg_init(ee_chat_msg *chat_msg, void *wide_text)
{
    return new (chat_msg) EEMInGameChat(*static_cast<const UWideString *>(wide_text));
}

extern "C" void *cheat_msg_init(ee_cheat_msg *cheat_msg, int code, int arg)
{
    return new (cheat_msg) EEMCheatCode(static_cast<long>(code), static_cast<long>(arg));
}

extern "C" void load_msg_make(ee_load_msg *msg, int from, unsigned transport, int unit)
{
    EEMLoadTransport* theMessage = layer::obj<EEMLoadTransport>(msg);
    theMessage->mOriginatingSlot = static_cast<unsigned char>(from);
    theMessage->mTransportID = static_cast<int32_t>(transport);
    theMessage->mPassengerID = static_cast<int32_t>(unit);
}

namespace layer {
void (*gModMessageOn[16])(int, const uint8_t*, int);
}

extern "C" void mod_msg_on(int subject, void (*f)(int from_slot, const uint8_t *data, int n))
{
    if (subject >= 0 && subject < 16) layer::gModMessageOn[subject] = f;
}

namespace layer {
extern void (*gModMessageOn[16])(int, const uint8_t*, int);
bool gModMessageRegistered;

// the mod's own message (kind 0xaf): a subject, the bytes' count, the bytes
class ModMessage : public EEMessage {
public:
    ModMessage(unsigned char* inData) { this->ImportMessage(inData); }
    ModMessage(int inSubject, const void* inData, int inCount)
        : EEMessage(0xaf, true), mSubject(static_cast<uint8_t>(inSubject)), mCount(static_cast<uint16_t>(inCount))
    {
        memcpy(this->mData, inData, this->mCount);
    }
    virtual bool GetCanSendWhilePaused() const { return true; }
    virtual void ExportMessage(unsigned char** outData, unsigned long& outSize)
    {
        unsigned long theSize = this->ExportSize();
        *outData = new unsigned char[theSize];
        unsigned long theLocation = this->ExportHeader(*outData);
        (*outData)[theLocation] = this->mSubject;
        (*outData)[theLocation + 1] = 0;
        memcpy(*outData + theLocation + 2, &this->mCount, 2);
        memcpy(*outData + theLocation + 4, this->mData, this->mCount);
        outSize = theSize;
    }
    virtual unsigned long ExportSize() { return 4 + 4 + this->mCount; }
    virtual void ImportMessage(unsigned char* inData)
    {
        unsigned long theLocation = this->ImportHeader(inData);
        this->mSubject = inData[theLocation];
        memcpy(&this->mCount, inData + theLocation + 2, 2);
        if (this->mCount > sizeof(this->mData)) {
            this->mCount = 0;
            this->mSubject = 0xff;
        }
        memcpy(this->mData, inData + theLocation + 4, this->mCount);
    }
    virtual bool IsResponse(NEMessage* inMessage) { return false; }
    virtual void Execute()
    {
        if (this->mSubject < 16 && gModMessageOn[this->mSubject] != NULL)
            gModMessageOn[this->mSubject](this->GetOriginatingSlot(), this->mData, this->mCount);
    }
    virtual char* GetMessageLabel() const { return const_cast<char*>("eeaimod"); }

    uint8_t mSubject;
    uint16_t mCount;
    uint8_t mData[480];
};

// the kind's function for gMessageClasses
NEMessage* MakeModMessage(unsigned char* inMemory) { return new ModMessage(inMemory); }

// called once from the module's EEModMain, where alone a registration is taken
void RegisterModMessage(const EEModHost* inHost, const EEMod& inMod)
{
    EEModRegisterClass(inHost, inMod, gMessageClasses, 0xaf, &MakeModMessage);
    gModMessageRegistered = true;
}
}

extern "C" int mod_msg_send(int subject, const void *data, int n)
{
    if (gCommunications == NULL || subject < 0 || subject >= 16 || n < 0 || n > 480 || !layer::gModMessageRegistered) return 0;
    gCommunications->ProcessLocalUserInput(new layer::ModMessage(subject, data, n), 0xff);
    return 1;
}

extern "C" void *msg_chat_alloc(void)
{
    return ::operator new(sizeof(EEMInGameChat));
}

extern "C" void *msg_cheat_alloc(void)
{
    return ::operator new(sizeof(EEMCheatCode));
}

extern "C" void msg_execute(ee_msg *msg)
{
    layer::obj<EEMessage>(msg)->Execute();
}

// over: EEMInGameChat::Execute
// EEMInGameChat::Execute: his patch_msg_ingame_chat (hook_ingame_chat, dll/ai/diplo.c:1834)
extern "C" { typedef void (*msg_ingame_chat_hook)(ee_chat_msg *); }
static msg_ingame_chat_hook sHook_msg_ingame_chat;
extern "C" int patch_msg_ingame_chat(msg_ingame_chat_hook h) { sHook_msg_ingame_chat = h; return 1; }
extern "C" void (*sNext_msg_ingame_chat)(EEMInGameChat*) __asm__(EE_MOD_DECORATED("?Execute@EEMInGameChat@@UEAAXXZ$next", "_ZN13EEMInGameChat7ExecuteEv$next"));
void EEMInGameChat::Execute()
{
    if (sHook_msg_ingame_chat == NULL) {
        sNext_msg_ingame_chat(this);
        return;
    }
    sHook_msg_ingame_chat(layer::as<ee_chat_msg *>(this));
}
// the original his hook calls
extern "C" void chat_msg_execute(ee_chat_msg *o)
{
    sNext_msg_ingame_chat(layer::obj<EEMInGameChat>(o));
}

// over: EEMLoadTransport::Execute
// EEMLoadTransport::Execute: his patch_msg_load
extern "C" { typedef void (*msg_load_hook)(ee_load_msg *); }
static msg_load_hook sHook_msg_load;
extern "C" int patch_msg_load(msg_load_hook h) { sHook_msg_load = h; return 1; }
extern "C" void (*sNext_msg_load)(EEMLoadTransport*) __asm__(EE_MOD_DECORATED("?Execute@EEMLoadTransport@@UEAAXXZ$next", "_ZN16EEMLoadTransport7ExecuteEv$next"));

// Serves hook_msg_load (transports.c): the load command's message
void EEMLoadTransport::Execute()
{
    if (sHook_msg_load == NULL) {
        sNext_msg_load(this);
        return;
    }
    sHook_msg_load(layer::as<ee_load_msg *>(this));
}

// the original his hook calls
extern "C" void load_msg_execute(ee_load_msg *o)
{
    sNext_msg_load(layer::obj<EEMLoadTransport>(o));
}

// over: EEMPayTribute::Execute
// EEMPayTribute::Execute: his patch_msg_pay_tribute (hook_tribute, ai/diplo.c)
extern "C" { typedef void (*msg_pay_tribute_hook)(ee_tribute_msg *); }
static msg_pay_tribute_hook sHook_msg_pay_tribute;
extern "C" int patch_msg_pay_tribute(msg_pay_tribute_hook h) { sHook_msg_pay_tribute = h; return 1; }
extern "C" void (*sNext_msg_pay_tribute)(EEMPayTribute*) __asm__(EE_MOD_DECORATED("?Execute@EEMPayTribute@@UEAAXXZ$next", "_ZN13EEMPayTribute7ExecuteEv$next"));

// Serves hook_tribute: the tribute message as it is carried out
void EEMPayTribute::Execute()
{
    if (sHook_msg_pay_tribute == NULL) {
        sNext_msg_pay_tribute(this);
        return;
    }
    sHook_msg_pay_tribute(layer::as<ee_tribute_msg *>(this));
}

// the original his hook calls
extern "C" void tribute_msg_execute(ee_tribute_msg *tribute_msg)
{
    sNext_msg_pay_tribute(layer::obj<EEMPayTribute>(tribute_msg));
}

// over: EEMPathTo::Execute
// EEMPathTo::Execute: his patch_path_msg_execute (hook_path_execute, dll/engine/groupmove.c)
extern "C" { typedef void (*path_msg_execute_fn)(ee_path_msg *); }
static path_msg_execute_fn sHook_path_msg_execute;
extern "C" int patch_path_msg_execute(path_msg_execute_fn h) { sHook_path_msg_execute = h; return 1; }
extern "C" void (*sNext_path_msg_execute)(EEMPathTo*) __asm__(EE_MOD_DECORATED("?Execute@EEMPathTo@@UEAAXXZ$next", "_ZN9EEMPathTo7ExecuteEv$next"));
void EEMPathTo::Execute()
{
    if (sHook_path_msg_execute == NULL) { sNext_path_msg_execute(this); return; }
    sHook_path_msg_execute(layer::as<ee_path_msg *>(this));
}
// the game's Execute (or Art of Conquest's, when that mod is underneath)
extern "C" void path_msg_execute(ee_path_msg *o) { sNext_path_msg_execute(layer::obj<EEMPathTo>(o)); }

// over: EEUIEMGChangeGameSpeed::ProcessEvent
// EEUIEMGChangeGameSpeed::ProcessEvent: his patch_speed_key (hook_speed_key, dll/voice/chat.c:231)
extern "C" { typedef uint32_t (*speed_key_hook)(eeuiemg_change_game_speed *, ee_ui_form *, uint32_t); }
static speed_key_hook sHook_speed_key;
// the entity of the event the calling thread is processing: his third argument is 32 bits and cannot carry our
// pointer, and his hook only hands it on to the original, which takes it from here
static thread_local UIEntity* sEntity_speed_key;
extern "C" int patch_speed_key(speed_key_hook h) { sHook_speed_key = h; return 1; }
extern "C" long (*sNext_speed_key)(EEUIEMGChangeGameSpeed*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEMGChangeGameSpeed@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN22EEUIEMGChangeGameSpeed12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIEMGChangeGameSpeed::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_speed_key == NULL)
        return sNext_speed_key(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_speed_key;
    sEntity_speed_key = inEntity;
    uint32_t theResult = sHook_speed_key(layer::as<eeuiemg_change_game_speed *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_speed_key = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
// "the original" his hook calls (chat.c:233, :244): the function underneath, with the entity of the event in hand
extern "C" uint32_t eeuiemg_change_game_speed_execute(eeuiemg_change_game_speed *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;
    return static_cast<uint32_t>(sNext_speed_key(layer::obj<EEUIEMGChangeGameSpeed>(o), layer::as<UIForm*>(form), sEntity_speed_key));
}

extern "C" void path_msg_make(ee_path_msg *msg, int from, float x, float y, int together, int queued)
{
    // his callers' buffers are 0x40 bytes, aligned 8
    static_assert(sizeof(EEMPathTo) <= 0x40 && alignof(EEMPathTo) <= 8, "EEMPathTo does not fit his buffer");
    EEMPathTo* theMessage = new (msg) EEMPathTo(x, y, 0.0f, true, true, static_cast<uint8_t>(queued) != 0,
                                                static_cast<uint8_t>(together) != 0);
    theMessage->SetOriginatingSlot(static_cast<unsigned char>(from));
}

extern "C" void path_msg_set_forced(ee_path_msg *msg, int forced)
{
    layer::obj<EEMPathTo>(msg)->mIsForcedMove = static_cast<uint8_t>(forced) != 0;
}

extern "C" void rebase_msg_make(ee_rebase_msg *msg, int from, unsigned target)
{
    // his callers' buffers are 0x40 bytes, aligned 8
    static_assert(sizeof(EEMReturnToBase) <= 0x40 && alignof(EEMReturnToBase) <= 8, "EEMReturnToBase does not fit his buffer");
    EEMReturnToBase* theMessage = new (msg) EEMReturnToBase(static_cast<long>(static_cast<int32_t>(target)), false);
    theMessage->SetOriginatingSlot(static_cast<unsigned char>(from));
}

extern "C" void select_these_msg_construct(ee_select_these_msg *select_these_msg, void *ids)
{
    // his hand-made vector is four pointers: the first id in the second, the end in the third
    const uint32_t *const *theParts = static_cast<const uint32_t *const *>(ids);
    std::vector<long> theUnitIDs;
    for (const uint32_t *theID = theParts[1]; theID != theParts[2]; theID++)
        theUnitIDs.push_back(static_cast<long>(static_cast<int32_t>(*theID)));
    new (select_these_msg) EEMSelectTheseUnits(theUnitIDs);
}

extern "C" void select_unit_msg_construct(ee_select_unit_msg *select_unit_msg, uint32_t id)
{
    new (select_unit_msg) EEMSelectUnit(static_cast<unsigned long>(id));
}

extern "C" void server_send_all(ee_server *net, void *msg)
{
    layer::obj<NESynchronousCommunications>(net)->ProcessLocalUserInput(layer::obj<NEMessage>(msg), 0xff);
}

extern "C" void unload_msg_make(ee_unload_msg *msg, int from, int x, int y)
{
    EEMUnloadTransport* theMessage = layer::obj<EEMUnloadTransport>(msg);
    theMessage->mOriginatingSlot = static_cast<unsigned char>(from);
    theMessage->mX = static_cast<int32_t>(x);
    theMessage->mY = static_cast<int32_t>(y);
}

namespace layer {
extern const EEModHost* gModHost;
extern const EEMod* gMod;
}

// Retail hooked the game's table fill so his kind was in from the program's start. Here the kind goes into
// gMessageClasses once, while EEModMain runs (install() calls this from there, only with vanilla_compatible off)
extern "C" int mod_msg_install(void)
{
    if (!layer::gModMessageRegistered && layer::gModHost != NULL && layer::gMod != NULL)
        layer::RegisterModMessage(layer::gModHost, *layer::gMod);
    return layer::gModMessageRegistered ? 1 : 0;
}

// Retail put his factory back after every table fill and at each game start. The registry keeps the kind
// mod_msg_install registered, so there is nothing to do (and outside EEModMain the host refuses a registration)
extern "C" void mod_msg_register(void)
{
}

// Editor orders execute synchronously for the temporary player selection. Give each message its
// native constructor, complete object lifetime and virtual dispatch, including the transport case.
extern "C" void native_editor_order(int kind, int from, unsigned target, int queued, float x, float y,
                                    float facing, int attack)
{
    auto execute = [from](EEMessage& message) {
        message.SetOriginatingSlot(static_cast<unsigned char>(from));
        message.Execute();
    };
    long id = static_cast<int32_t>(target);
    switch (kind) {
    case 1: { EEMGatherResource message(id, queued != 0); execute(message); break; }
    case 2: { EEMAttackUnit message(id, queued != 0, false); execute(message); break; }
    case 3: { EEMRepairUnit message(id, queued != 0); execute(message); break; }
    case 4: { EEMLoadTransport message(id, -1, 0); execute(message); break; }
    default: {
        EEMPathTo message(x, y, 0.0f, true, true, queued != 0, false);
        message.mFacing = facing;
        if (attack) message.mIsForcedMove = false;
        execute(message);
        break;
    }
    }
}

extern "C" int select_these_send(const uint32_t *ids, unsigned n)
{
    if (!gCommunications || (n && !ids)) return 0;
    std::vector<long> selected;
    selected.reserve(n);
    for (unsigned i = 0; i < n; ++i) selected.push_back(static_cast<int32_t>(ids[i]));
    gCommunications->ProcessLocalUserInput(new EEMSelectTheseUnits(selected), kSlotNone);
    return 1;
}

// over: EEServer::ProcessLocalUserInput
// over: EEClient::ProcessLocalUserInput
// A mod observer may forward once or consume the input. Keep the host's full result, including nested
// sends from an immediate selection. On refusal the caller's message reference still has to be released.
#include <atomic>
extern "C" { typedef void (*input_hook)(ee_server*, ee_msg*, int); }
static std::atomic<input_hook> sInput{nullptr};
extern "C" long (*sNext_server_input)(EEServer*, NEMessage*, unsigned char)
    __asm__(EE_MOD_DECORATED("?ProcessLocalUserInput@EEServer@@UEAAJPEAVNEMessage@@E@Z$next", AGE_NEXT_server_input));
extern "C" long (*sNext_client_input)(EEClient*, NEMessage*, unsigned char)
    __asm__(EE_MOD_DECORATED("?ProcessLocalUserInput@EEClient@@UEAAJPEAVNEMessage@@E@Z$next", AGE_NEXT_client_input));

namespace {
struct LocalInput {
    static thread_local LocalInput *current;
    LocalInput *outer;
    NESynchronousCommunications *net;
    NEMessage *message;
    bool forwarded = false;
    long result = 7; // the network client's input refusal result
    LocalInput(NESynchronousCommunications *n, NEMessage *m) : outer(current), net(n), message(m) { current = this; }
    ~LocalInput() { current = outer; }
};
thread_local LocalInput *LocalInput::current;

void continueInput(ee_server *net, ee_msg *msg, int slot)
{
    auto* frame = LocalInput::current;
    if (!frame || frame->forwarded || frame->net != layer::obj<NESynchronousCommunications>(net)
        || frame->message != layer::obj<NEMessage>(msg)) return;
    frame->forwarded = true;
    unsigned char player = static_cast<unsigned char>(slot);
    frame->result = frame->net->IsServer()
        ? sNext_server_input(static_cast<EEServer*>(frame->net), frame->message, player)
        : sNext_client_input(static_cast<EEClient*>(frame->net), frame->message, player);
}

template<class Net>
long processInput(Net *net, NEMessage *message, unsigned char player, long (*next)(Net*, NEMessage*, unsigned char))
{
    auto hook = sInput.load();
    if (!hook || !message) return next(net, message, player);
    LocalInput frame(net, message);
    hook(layer::as<ee_server*>(frame.net), layer::as<ee_msg*>(message), player);
    if (!frame.forwarded) message->Dereference();
    return frame.result;
}
}

long EEServer::ProcessLocalUserInput(NEMessage* inMessage, unsigned char inPlayer)
{
    return processInput(this, inMessage, inPlayer, sNext_server_input);
}
long EEClient::ProcessLocalUserInput(NEMessage* inMessage, unsigned char inPlayer)
{
    return processInput(this, inMessage, inPlayer, sNext_client_input);
}

extern "C" void native_server_send(ee_server *net, input_hook hook, input_hook *previous)
{
    if (!net || !hook || !previous || *previous) return;
    auto prior = sInput.load();
    do {
        *previous = prior ? prior : continueInput;
    } while (!sInput.compare_exchange_weak(prior, hook));
}

extern "C" int msg_changes_nothing(const ee_msg *msg)
{
    // Never let the single-player command filter consume transport or session-control messages.
    auto* message = layer::obj<NEMessage>(msg);
    if ((gCommunications && gCommunications->GetIsMultiplayerSession()) || !dynamic_cast<EEMessage*>(message)) return 1;
    switch (message->GetType()) {
    case kMessageSelectUnit:
    case kMessageSelectUnits:
    case kMessageAddUnitsToSelectedGroup:
    case kMessageAddAndRemoveUnitsFromSelectedGroup:
    case kMessageUnselectAllUnits:
    case kMessageSelectTheseUnits:
    case kMessageInGameChat:
    case kMessageGameSpeed:
        return 1;
    default:
        return 0;
    }
}
extern "C" int select_unit_msg_send(unsigned id)
{
    if (!gCommunications || gCommunications->GetIsMultiplayerSession()) return 0;
    return gCommunications->ProcessLocalUserInput(new EEMSelectUnit(id), kSlotNone) == kErrorOK;
}
extern "C" void server_order_seq_add(ee_server *net, int delta)
{
    auto* comm = layer::obj<NESynchronousCommunications>(net);
    auto& seq = comm->IsServer() ? static_cast<EEServer*>(comm)->mFastSelectionID
                                 : static_cast<EEClient*>(comm)->mFastSelectionID;
    seq = static_cast<unsigned char>(seq + delta);
}

extern "C" uint8_t msg_get_kind(const ee_msg *msg)
{
    return layer::obj<NEMessage>(msg)->GetType();
}

extern "C" void (*sNext_start_exec)(EEMStartLoading*)
    __asm__(EE_MOD_DECORATED("?Execute@EEMStartLoading@@UEAAXXZ$next", AGE_NEXT_start_exec));
static void (*testStart)(ee_start_msg*);
extern "C" int patch_start_exec(void (*hook)(ee_start_msg*))
{
    if (!hook) return 0;
    testStart = hook;
    return 1;
}

void EEMStartLoading::Execute()
{
    if (!testStart) return sNext_start_exec(this);
    testStart(layer::as<ee_start_msg*>(this));
}

extern "C" void start_msg_execute(ee_start_msg *msg)
{
    sNext_start_exec(layer::obj<EEMStartLoading>(msg));
}

extern "C" void native_test_stop(int slot)
{
    EEMStopActiveGroup stop;
    stop.SetOriginatingSlot(static_cast<unsigned char>(slot));
    stop.Execute();
}

extern "C" ee_msg *native_test_unit(int type, const float xy[2], int player)
{
    auto* msg = new EEMHackANewUnit(static_cast<long>(type), GE2DPoint(xy[0], xy[1]), static_cast<unsigned char>(player));
    return layer::as<ee_msg*>(static_cast<EEMessage*>(msg));
}

#include "ee/EEACenterCamera.h"
#include "ee/EEASaveGame.h"

extern "C" int native_test_center(int x, int y)
{
    if (!gUserInterface || !gWorld.mMap || !gWorld.mMap->GetTile(x, y)) return 0;
    auto* action = new EEACenterCamera;
    action->SetLocation(x, y);  // posts itself
    action->Dereference();
    return 1;
}

// Scope the successful-save close to the execution of this queued action. A menu
// save completing on another thread still closes its dialog normally.
extern "C" void (*sNext_save_done_pop)(EEUserInterface*)
    __asm__(EE_MOD_DECORATED("?EESaveDonePop@@YAXPEAVEEUserInterface@@@Z$next", AGE_NEXT_save_done_pop));
static void (*testSaved)(ee_ui*, void*);
static thread_local bool savingFromPipe;

class PipeSave final : public EEASaveGame {
public:
    PipeSave(const char* file, const char* directory) : EEASaveGame(UString(file), true, UString(directory)) {}
    void Virtual4() override
    {
        struct Scope {
            bool previous = savingFromPipe;
            Scope() { savingFromPipe = true; }
            ~Scope() { savingFromPipe = previous; }
        } scope;
        EEASaveGame::Virtual4();
    }
};

extern "C" int patch_save_done_pop(void (*saved)(ee_ui*, void*))
{
    if (!saved) return 0;
    testSaved = saved;
    return 1;
}

void EESaveDonePop(EEUserInterface* inUI)
{
    if (savingFromPipe && testSaved) testSaved(layer::as<ee_ui*>(inUI), nullptr);
    else sNext_save_done_pop(inUI);
}

extern "C" int native_test_save(const char *file, const char *directory)
{
    if (!testSaved || !gUserInterface) return 0;
    auto* action = new PipeSave(file, directory);
    gUserInterface->PostAction(action);
    action->Dereference();
    return 1;
}
