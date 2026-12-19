// Run the actual C policies and native bridges against synthetic host state. No save or profile writes.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include "ee/EEModOverride.h"
#include "ee/EEMessageID.h"
#include "api/layer.h"
extern "C" {
void configure_herd(int), configure_menu(int), configure_player(ee_player*, int, int, int, int);
int notice_count();
}
constexpr long wide = 1L << 36;
enum { kErrorOK, kSlotNone = 255, kSinglePlayerPlayerNameEditBox = 8 };

struct EEPlayer {
    long mPlayerID;
    struct {
        std::vector<unsigned short> values;
        auto& GetPurchasedUpgrades() { return values; }
    } mCivilization;
};
struct EEUnit { EEPlayer* mPlayer; unsigned area; bool wall = false; };
struct EEComplexUnit : EEUnit {};
struct EECPResourceManager { bool BuildSettlementFor(EEComplexUnit*); };
static thread_local long tInBuildSettlementFor;
#include "player.inc"
static int clears, clicks, dropoffs;
static unsigned long clicked;
decltype(sNext_discard_order) sNext_discard_order = [](EEPlayer*) { ++clears; };
decltype(sNext_panel_commands) sNext_panel_commands = [](EEPlayer* p) { return p->mPlayerID == 1; };
decltype(sNext_click_unit) sNext_click_unit = [](EEPlayer*, unsigned long id, bool fog, bool clear) {
    assert(!fog && clear);
    clicked = id;
};
decltype(sNext_build_settlement_for) sNext_build_settlement_for = [](EECPResourceManager*, EEComplexUnit*) {
    assert(tInBuildSettlementFor == 1);
    return ++dropoffs == 1;
};
static void testPlayer()
{
    EEPlayer local{0}, human{1}, other{2};
    auto* who = layer::as<ee_player*>(&local);
    auto& attrs = local.mCivilization.values;
    attrs = {37, 38, 39 + 64, 2, 60, 61};
    auto initial = attrs;
    EEDiscardOrderSelection(&local);
    assert(!EECanShowCommands(&local) && clears == 1);
    configure_player(who, 0, 0, 0, 1);
    EEDiscardOrderSelection(&local);
    assert(!EECanShowCommands(&local) && clears == 2 && attrs == initial);
    configure_player(who, 1, 1, 0, 0);
    assert(attrs == initial && EECanShowCommands(&local) && EECanShowCommands(&human) && !EECanShowCommands(&other));
    EEDiscardOrderSelection(&local);
    assert(clears == 2);
    EEDiscardOrderSelection(&other);
    assert(clears == 3);
    configure_player(who, 1, 0, 1, 0);
    assert(attrs == initial);
    configure_player(who, 1, 0, 0, 0);
    configure_player(who, 1, 0, 0, 0);
    assert((attrs == std::vector<unsigned short>{37, 2, 61}));
    patch_select_unit([](ee_player* p, uint32_t id, uint8_t fog, uint8_t clear) {
        ++clicks;
        player_select_unit(p, id, fog, clear);
    });
    EESelectClickedUnit(&local, UINT32_MAX, false, true);
    assert(clicked == UINT32_MAX && clicks == 1);
    EESelectClickedUnit(&local, wide, false, true);
    assert(clicked == wide && clicks == 1);
    EECPResourceManager resources;
    EEComplexUnit gatherer;
    assert(resources.BuildSettlementFor(&gatherer));
    patch_dropoff_check([](void* manager, ee_unit* unit) {
        assert(tInBuildSettlementFor == 1);
        return dropoff_check(manager, unit);
    });
    assert(!resources.BuildSettlementFor(&gatherer) && dropoffs == 2 && !tInBuildSettlementFor);
}

struct EEHerd { std::vector<EEUnit*> mUnits; uint16_t mContinent; void Update(unsigned long); };
struct { unsigned GetContinentID(EEUnit* u) { return u->area; } } gContinentManager;
struct GE2DPoint { float x,y; GE2DPoint(float a, float b) : x(a), y(b) {} };
struct GE3DPoint {
    float x,y,z;
    float GetX() const { return x; } float GetY() const { return y; } float GetZ() const { return z; }
    void SetX(float v) { x=v; } void SetY(float v) { y=v; } void SetZ(float v) { z=v; }
};
struct EEMap { long GetSize() { return 16; } } map;
struct { EEMap* mMap; } gWorld{&map};
struct EEUnitClass {};
using EETileCoordinate = std::pair<long,long>;
using Tiles = std::vector<EETileCoordinate>;
static EEUnit post{};
static EETileCoordinate tile;
static void EEGetUnitsOnTile(long x, long y, std::vector<EEUnit*>& out)
{
    assert(x >= 0 && y >= 0 && x < map.GetSize() && y < map.GetSize());
    if (tile == EETileCoordinate{x,y}) out.push_back(&post);
}
extern "C" int energy_wall_piece(ee_unit* u) { return layer::obj<EEUnit>(u)->wall; }
static void EEGetWallLineXY(GE2DPoint a, GE2DPoint b, Tiles& out) { out = {{a.x,a.y},{b.x,b.y}}; }
static void EEExtendWallLine(Tiles& in, EEPlayer*, EEUnitClass*, Tiles& out) { out = in; out.emplace_back(8,9); }
static void EEPickWallPieces(Tiles& in, std::vector<long>& out, EEMap*) { out.push_back(in.size()); }
static int previews;
static void sNext_wall_ghosts(Tiles& tiles, std::vector<long>& layout, long tech, EEPlayer*, float rot)
{
    assert((tiles == Tiles{{1,2},{3,4},{8,9}}) && layout.at(0) == 3 && tech == UINT32_MAX && rot == .5f);
    ++previews;
}
void EEPreviewWall(Tiles& tiles, long tech, long player)
{
    assert((tiles == Tiles{{-2,4},{8,0}}) && tech == 7 && player == 3);
    ++previews;
}
#include "unit.inc"
decltype(sNext_energy_link) sNext_energy_link = stockLink;
static std::vector<unsigned> areas;
decltype(sNext_herd_update) sNext_herd_update = [](EEHerd* h, unsigned long now) {
    assert(now == wide);
    areas.push_back(h->mContinent);
};
static void testWorld()
{
    EEUnit a{nullptr,5}, b{nullptr,6}, zero{nullptr,0};
    EEHerd h{{&a,&b,&a}, 1};
    configure_herd(0);
    h.Update(wide);
    configure_herd(1);
    h.Update(wide);
    h.mUnits = {nullptr,&zero,&b,&a};
    h.Update(wide);
    h.mUnits.clear();
    h.Update(wide);
    h.mUnits.assign(16,&a);
    h.mUnits.insert(h.mUnits.end(), 17, &b);
    h.Update(wide);
    assert((areas == std::vector<unsigned>{1,5,6,6,5}));
    float from[]{1,2}, to[]{3,4};
    native_wall_line(from, to, nullptr, nullptr, nullptr, UINT32_MAX, .5f);
    int xy[]{-2,4,8,0};
    native_wall_preview(xy, 2, 7, 3);
    assert(previews == 2);
    EEPlayer owner{3};
    post = {&owner,0,true};
    GE3DPoint pos{1,2,3}, point{};
    unsigned long bits = ~0UL;
    EEPlaceWallLink(point, pos, 5, bits, 2, 3, 4, 3);
    assert(!point.x && !point.y && point.z == 8 && bits == ~0UL);
    native_energy_links();
    for (int i = 1; i <= 8; ++i) {
        for (int dx : {-1,1,0}) {
            tile = {3+dx, dx ? 4 : 3};
            bool suppress = !(i & 1) && (!dx || (dx == -1) == (i == 2 || i == 6));
            bits = ~0UL;
            EEPlaceWallLink(point, pos, 5, bits, i, 3, 4, 3);
            assert(point.x == 1 && point.y == 2 && point.z == 8);
            assert(bits == (suppress ? ~(1UL << i) : ~0UL));
        }
    }
    bits = ~0UL;
    EEPlaceWallLink(point, pos, 5, bits, 2, 3, 4, 4);
    post.wall = false;
    EEPlaceWallLink(point, pos, 5, bits, 2, 3, 4, 3);
    EEPlaceWallLink(point, pos, 5, bits, 2, 0, 0, 3);
    assert(bits == ~0UL);
}

struct NEMessage {
    virtual ~NEMessage() = default;
    unsigned char kind = kMessageAttackUnit;
    unsigned char GetType() const { return kind; }
    int refs = 1;
    void Dereference() { assert(refs == 1); --refs; }
};
struct EEMessage : NEMessage {};
struct EEMSelectUnit : EEMessage {
    unsigned id;
    explicit EEMSelectUnit(unsigned n) : id(n) { kind = kMessageSelectUnit; }
};
struct NESynchronousCommunications {
    bool mp = false;
    bool GetIsMultiplayerSession() const { return mp; }
    virtual bool IsServer() = 0;
    virtual long ProcessLocalUserInput(NEMessage*, unsigned char) = 0;
    unsigned char mFastSelectionID = 0;
};
struct EEServer : NESynchronousCommunications {
    bool IsServer() override { return true; }
    long ProcessLocalUserInput(NEMessage*, unsigned char) override;
};
struct EEClient : NESynchronousCommunications {
    bool IsServer() override { return false; }
    long ProcessLocalUserInput(NEMessage*, unsigned char) override;
};
static NESynchronousCommunications* gCommunications;
#include "input.inc"
static std::string trace;
static input_hook pass, observe;
decltype(sNext_server_input) sNext_server_input = [](EEServer*, NEMessage* msg, unsigned char slot) -> long {
    trace += "S";
    msg->Dereference();
    if (slot == kSlotNone) {
        assert(dynamic_cast<EEMSelectUnit*>(msg)->id == UINT32_MAX);
        delete msg;
        return kErrorOK;
    }
    assert(slot == 5);
    return wide;
};
decltype(sNext_client_input) sNext_client_input = [](EEClient*, NEMessage* msg, unsigned char slot) {
    assert(slot == 4);
    trace += "C";
    msg->Dereference();
    return -wide;
};
static void testInput()
{
    EEServer server;
    EEClient client;
    gCommunications = &server;
    auto* net = layer::as<ee_server*>(gCommunications);
    EEMessage first, nested, blocked, mp;
    assert(server.ProcessLocalUserInput(&first, 5) == wide && !first.refs && trace == "S");
    native_server_send(net, [](ee_server* n, ee_msg* m, int slot) {
        trace += "I";
        if (slot != 5 && !msg_changes_nothing(m)) return;
        if (slot == 5) assert(select_unit_msg_send(UINT32_MAX));
        pass(n, m, slot);
        pass(n, m, slot); // Only one forward of this frame may reach the original.
    }, &pass);
    native_server_send(net, [](ee_server* n, ee_msg* m, int slot) {
        trace += "O";
        observe(n, m, slot);
    }, &observe);
    trace.clear();
    assert(server.ProcessLocalUserInput(&nested, 5) == wide && !nested.refs && trace == "OIOISS");
    server_order_seq_add(net, -1);
    assert(server.mFastSelectionID == 255);
    server_order_seq_add(net, 1);
    assert(server.mFastSelectionID == 0);
    gCommunications = &client;
    trace.clear();
    assert(client.ProcessLocalUserInput(&blocked, 4) == 7 && !blocked.refs && trace == "OI");
    NEMessage transport;
    assert(msg_changes_nothing(layer::as<ee_msg*>(&transport)));
    EEMessage game;
    for (auto kind : {kMessageSelectUnit, kMessageSelectUnits, kMessageAddUnitsToSelectedGroup,
                      kMessageAddAndRemoveUnitsFromSelectedGroup, kMessageUnselectAllUnits,
                      kMessageSelectTheseUnits, kMessageInGameChat, kMessageGameSpeed}) {
        game.kind = kind;
        assert(msg_changes_nothing(layer::as<ee_msg*>(&game)) && msg_get_kind(layer::as<ee_msg*>(&game)) == kind);
    }
    client.mp = true;
    trace.clear();
    assert(!select_unit_msg_send(2) && trace.empty());
    assert(client.ProcessLocalUserInput(&mp, 4) == -wide && !mp.refs && trace == "OIC");
    gCommunications = nullptr;
}

struct GERectangle {};
struct EEUIFScenarioEditor { long DrawBackground(const GERectangle&); };
struct UIEntity { virtual ~UIEntity() = default; };
struct UIEditBox : UIEntity {
    std::string text;
    int GetLineCount() const { return 1; }
    const char* GetText(int line) { assert(!line); return text.c_str(); }
};
struct UIForm {
    UIEditBox edit;
    int GetControlCount() const { return 9; }
    UIEntity* GetControl(int id) { assert(id == 8); return &edit; }
};
static std::string gPlayerName;
static struct { int saves; void Save() { ++saves; } } gGamePreferences;
struct EEAction {
    int refs = 1;
    explicit EEAction(bool undo) { assert(!undo); }
    virtual ~EEAction() = default;
    virtual void Virtual4() = 0;
    virtual void Virtual8() = 0;
    void Dereference() { if (!--refs) delete this; }
};
static struct Queue {
    EEAction* pending;
    void PostAction(EEAction* action) { assert(!pending); ++action->refs; pending = action; }
} queue, *gUserInterface = &queue;
#define MENUS(F) \
    F(EEUIEMSEMultiPlayer, main_multiplayer) \
    F(EEUIESPEMainMenu, sp_menu) \
    F(EEUIESPELoadGame, sp_load) \
    F(EEUIESPECampaign, sp_campaign) \
    F(EEUIESPECivCampaign, sp_civ) \
    F(EEUIESPELearningScenarios, sp_learning) \
    F(EEUIESPERandomMap, sp_random)
#define DECLARE(cls, tag) struct cls { long ProcessEvent(UIForm*, UIEntity*); };
MENUS(DECLARE)
#include "ui.inc"
static GERectangle rect;
static UIForm form;
static UIEntity entity;
decltype(sNext_editor_frame) sNext_editor_frame = [](EEUIFScenarioEditor*, const GERectangle& r) {
    assert(&r == &rect);
    trace += "D";
    return wide;
};
#define EVENT(cls, tag) decltype(sNext_##tag) sNext_##tag = [](cls*, UIForm* f, UIEntity* e) { \
    assert(f == &form && e == &entity); return wide; };
MENUS(EVENT)
static void testMenu()
{
    trace.clear();
    EEUIFScenarioEditor editor;
    assert(editor.DrawBackground(rect) == wide && trace == "D");
    native_editor_frame([](ee_editor_form*) { trace += "F"; });
    assert(editor.DrawBackground(rect) == wide && trace == "DFD");
    form.edit.text = "alpha";
    assert(EEUIESPEMainMenu{}.ProcessEvent(&form, &entity) == wide && !gGamePreferences.saves);
    configure_menu(0);
    assert(EEUIEMSEMultiPlayer{}.ProcessEvent(&form, &entity) == kErrorOK);
    assert(queue.pending && queue.pending->refs == 1 && !notice_count());
    queue.pending->Virtual4();
    queue.pending->Dereference();
    queue.pending = nullptr;
    assert(notice_count() == 1);
    configure_menu(1);
    assert(EEUIEMSEMultiPlayer{}.ProcessEvent(&form, &entity) == wide && !queue.pending && !gGamePreferences.saves);
    assert(EEUIESPEMainMenu{}.ProcessEvent(&form, &entity) == wide && gPlayerName == "alpha");
    assert(EEUIESPELoadGame{}.ProcessEvent(&form, &entity) == wide && gGamePreferences.saves == 1);
    form.edit.text.clear();
    assert(EEUIESPECampaign{}.ProcessEvent(&form, &entity) == wide && gGamePreferences.saves == 1);
    form.edit.text.assign(75,'z');
    assert(EEUIESPECivCampaign{}.ProcessEvent(&form, &entity) == wide && gPlayerName.size() == 63);
    form.edit.text = "beta";
    assert(EEUIESPELearningScenarios{}.ProcessEvent(&form, &entity) == wide && gPlayerName == "beta");
    form.edit.text = "gamma";
    assert(EEUIESPERandomMap{}.ProcessEvent(&form, &entity) == wide && gPlayerName == "gamma");
    assert(gGamePreferences.saves == 4);
}
int main()
{
    testPlayer();
    testWorld();
    testInput();
    testMenu();
    puts("PASS player selection, powers, herd, wall, nested input and menu fixtures");
}
