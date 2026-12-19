// Synthetic world and option lists. Include the real native adapters and compare to selected stock bodies.
#include <cassert>
#include <climits>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" {
void configure_neutral(), mutual(), configure_reload(int, int, int), configure_limit(int), configure_sizes(int);
void check_scale(int, int, int), translate(int), set_relation(int, int), change_thread(uint32_t);
int depth(), direction(int, int), war(), draw_count(), tiles(int);
uint32_t proposal();
}
static constexpr long wide = 1L << 36;
struct EEPlayer {
    int mPlayerID;
    long mEnemies[16]{};
    bool IsAlliedWith(EEPlayer*);
    bool stockAllied(EEPlayer*);
    void SetDiplomaticStance(EEPlayer* other, long stance, void*) { mEnemies[other->mPlayerID] = stance; }
};
static EEPlayer first{1}, second{2};
struct EEWorld {
    EEPlayer* mPlayers[3]{nullptr, &first, &second};
    void* mMap{};
    int joins{}, splits{};
    void SetDiplomaticStance(unsigned long, long, long);
    void stockStance(unsigned long, long, long);
    void RebuildTeams();
    void AddTeam(const std::vector<unsigned long>&);
    void AddAlliance(long, long) { ++joins; }
    void BreakAlliance(long, long) { ++splits; }
} world;
struct EEUnit { EEPlayer* owner; };
struct EEComplexUnit : EEUnit {
    long timer;
    void SetReloadTimer(long value) { timer = value; }
    void StartReloadTimer(long);
    bool IsPassableBy(EEComplexUnit*);
};
struct EEUCGate { bool AreEnemiesNear(EEComplexUnit*); bool IsPasserNear(EEComplexUnit*); };
struct EEUGHealUnit { void Work(EEComplexUnit*); };
static EEComplexUnit gate{{&first}}, walker{{&second}};
extern "C" ee_world* game_state() { return layer::as<ee_world*>(&world); }
extern "C" ee_player* game_player(int i) {
    return i > 0 && i < 3 ? layer::as<ee_player*>(world.mPlayers[i]) : nullptr;
}
extern "C" void game_set_stance(int from, int to, int stance) { world.SetDiplomaticStance(from, to, stance); }
extern "C" int player_get_index(const ee_player* p) { return layer::obj<EEPlayer>(p)->mPlayerID; }
extern "C" int player_get_stance(const ee_player* p, int i) { return layer::obj<EEPlayer>(p)->mEnemies[i]; }
extern "C" void player_set_stance(ee_player* p, int i, int value) { layer::obj<EEPlayer>(p)->mEnemies[i] = value; }
extern "C" int unit_owner_index(const ee_unit* u) { return layer::obj<EEUnit>(u)->owner->mPlayerID; }
#include "neutral.inc"
static long special;
decltype(sNext_stance) sNext_stance = [](EEWorld* w, unsigned long a, long b, long stance) {
    if (stance == wide) special = stance;
    else w->stockStance(a, b, stance);
};
decltype(sNext_allied) sNext_allied = [](EEPlayer* p, EEPlayer* q) { return p->stockAllied(q); };
static int teamChecks, healed;
static std::vector<unsigned long> players{1, 2};
decltype(sNext_add_team) sNext_add_team = [](EEWorld*, const std::vector<unsigned long>& list) {
    assert(&list == &players && depth() == 2 && first.mEnemies[2] == 1 && second.mEnemies[1] == 0);
    ++teamChecks;
};
decltype(sNext_teams) sNext_teams = [](EEWorld* w) {
    assert(depth() == 1);
    w->AddTeam(players);
    assert(depth() == 1 && first.mEnemies[2] == 1);
};
decltype(sNext_passable) sNext_passable = [](EEComplexUnit* g, EEComplexUnit* u) {
    return g->owner->mEnemies[u->owner->mPlayerID] == 0;
};
decltype(sNext_gate_enemies) sNext_gate_enemies = [](EEUCGate*, EEComplexUnit* g) {
    return walker.owner->mEnemies[g->owner->mPlayerID] != 0;
};
decltype(sNext_gate_passer) sNext_gate_passer = [](EEUCGate*, EEComplexUnit* g) { return g->IsPassableBy(&walker); };
decltype(sNext_healable) sNext_healable = [](EEUnit* healer, EEComplexUnit* target) {
    return target->owner->mEnemies[healer->owner->mPlayerID] == 0;
};
decltype(sNext_heal_work) sNext_heal_work = [](EEUGHealUnit*, EEComplexUnit* healer) {
    if (EECanHeal(healer, &gate)) ++healed;
};
static void testRelations()
{
    EEUCGate gateClass;
    EEUGHealUnit heal;
    assert(first.IsAlliedWith(&second) && gate.IsPassableBy(&walker));
    configure_neutral();
    assert(gateClass.IsPasserNear(&gate) && !gateClass.AreEnemiesNear(&gate));
    assert(!depth() && EECanHeal(&walker, &gate));
    heal.Work(&walker);
    assert(healed == 1);
    set_relation(2, 0);
    assert(direction(1,2) == 2 && direction(2,1) == 0 && world.splits == 1);
    assert(!player_allied_both(game_player(1), game_player(2)) && first.IsAlliedWith(&first));
    assert(!gate.IsPassableBy(&walker) && walker.IsPassableBy(&gate));
    assert(!gateClass.IsPasserNear(&gate) && !gateClass.AreEnemiesNear(&gate));
    assert(EECanHeal(&gate, &walker) && !EECanHeal(&walker, &gate));
    world.RebuildTeams();
    assert(teamChecks == 1 && depth() == 0 && first.mEnemies[2] == 0);
    heal.Work(&walker);
    assert(healed == 1 && !depth() && !first.mEnemies[2]);
    change_thread(2);
    assert(gate.IsPassableBy(&walker) && !depth() && !first.mEnemies[2]);
    change_thread(1);
    set_relation(2, 1);
    assert(gateClass.AreEnemiesNear(&gate) && !gateClass.IsPasserNear(&gate) && !depth());
    set_relation(0, 1);
    assert(first.IsAlliedWith(&second) && world.joins == 1 && gate.IsPassableBy(&walker));
    mutual();
    game_set_stance(1, 2, 1);
    assert(war() && direction(1,2) == 1 && direction(2,1) == 1 && world.splits == 2);
    game_set_stance(2, 1, 0);
    assert(proposal() == 73 && direction(2,1) == 1);
    world.SetDiplomaticStance(1, 2, wide);
    assert(special == wide);
}

struct GE3DPoint {
    float x{}, y{}, z{};
    void SetX(float f) { x = f; } void SetY(float f) { y = f; } void SetZ(float f) { z = f; }
    float GetX() const { return x; } float GetY() const { return y; } float GetZ() const { return z; }
};
using UWideString = std::string;
using EEModFunction = void (*)();
struct EEGameOptions { unsigned long mMapSize; void GetMapDimensions(long&, long&); };
struct Mod {} mod;
static std::vector<long> dimensions{250}; // Earlier mod owns index six.
static std::map<std::string, long> ids;
static bool EEModGetMapSizeDimensions(long index, long& w, long& h)
{
    if (index < 6 || index-6 >= static_cast<long>(dimensions.size())) return false;
    w = h = dimensions[index-6];
    return true;
}
static std::map<std::string, EEModFunction> events;
static bool accept = false;
struct Host {
    bool mOn(Mod&, const char* name, EEModFunction fn) { return accept && events.emplace(name, fn).second; }
    bool mAddMapSize(Mod&, const char*, const char* key, long w, long h) {
        assert(w == h && !ids.count(key));
        ids[key] = 101 + dimensions.size();
        dimensions.push_back(w);
        return true;
    }
    long mFindString(const char* key) { return ids.count(key) ? ids[key] : -1; }
} host;
namespace layer { Host* gModHost = &host; Mod* gMod = &mod; }
static int stockShots, missileCalls;
static void EEFindDropLocation(EEComplexUnit*, EEUnit** target, GE3DPoint* point, EEUnit* preferred)
{
    ++stockShots;
    *target = preferred;
    *point = {1,2,3};
}
#include "simulation_state.inc"
#include "sectors.inc"
decltype(sNext_sector_choice) sNext_sector_choice = stockSectorClass;
AimNext sNext_shot = EEFindDropLocation;
AimNext sNext_missile = [](EEComplexUnit*, EEUnit** target, GE3DPoint* point, EEUnit* preferred) {
    ++missileCalls;
    *target = preferred;
    *point = {4,5,6};
};
static int stockTimers;
decltype(sNext_reload) sNext_reload = [](EEComplexUnit* unit, long value) {
    ++stockTimers;
    unit->SetReloadTimer(value);
};
decltype(sNext_game_text) sNext_game_text = [](long id, UWideString& out) {
    out = std::to_string(id);
    return id >= 0;
};
decltype(sNext_marker_cap) sNext_marker_cap = [](long n) { return n == 10; };
enum EEGameOptionChoice { kEEChoiceUnitLimit };
static bool EEFindGameOptionChoice(EEGameOptionChoice, long value, unsigned long& out)
{
    if (value < 50 || value > 1200 || value % 50) return false;
    out = static_cast<unsigned long>(value/50-1);
    return true;
}
static constexpr long kUnitLimitStep = 50, kWorldUnitLimit = 26;
static constexpr int kModEventUnitLimitStep = 0;
static Host* gModHandlers[1];
static struct {
    long GetLongValue(long) { return 50; }
    long GetLongValue2(long) { return 2175; }
} gWorldTable;
static long EEModAskUnitLimitStep(long limit, long step)
{
    return reinterpret_cast<long (*)(long,long)>(events.at("unit_limit_step"))(limit, step);
}
#include "host.inc"

static void testWeapons()
{
    EEUnit* result;
    GE3DPoint point;
    EEFindShotLocation(&gate, &result, &point, &walker);
    assert(result == &walker && point.z == 3 && stockShots == 1);
    patch_missile_aim([](ee_unit* m, ee_unit** target, float* xyz, void* preferred) {
        unit_aim(m, target, xyz, preferred);
        xyz[2] += 10;
    });
    patch_aim([](ee_unit* u, ee_unit** target, float* xyz, void*) {
        EEUnit* nested;
        GE3DPoint dest;
        EEFindMissileLocation(&walker, &nested, &dest, &gate);
        assert(nested == &gate && dest.x == 4 && dest.z == 16);
        unit_aim(u, target, xyz, &walker);
        xyz[0] -= 2;
    });
    EEFindShotLocation(&gate, &result, &point, nullptr);
    assert(result == &walker && point.x == -1 && point.y == 2 && point.z == 3);
    assert(!tAim && stockShots == 2 && missileCalls == 1);
    for (int edition : {0,1}) {
        configure_reload(edition, 0, 1);
        gate.StartReloadTimer(wide);
        assert(gate.timer == wide);
        configure_reload(edition, edition+1, 1);
        gate.StartReloadTimer(20);
        assert(gate.timer == 20);
    }
    assert(stockTimers == 4 && draw_count() == 0);
    configure_reload(1, 1, 1);
    gate.StartReloadTimer(wide);
    assert(gate.timer == wide && stockTimers == 4 && !draw_count());
    configure_reload(0, 2, 1);
    gate.StartReloadTimer(23);
    assert(gate.timer == 25 && draw_count() == 1 && stockTimers == 4);
    configure_reload(0, 2, 0);
    gate.StartReloadTimer(23);
    assert(gate.timer == 23 && draw_count() == 1);
}

static void testChoices()
{
    configure_sizes(0);
    assert(region(220, 21, 18) && region(221, 7, 14) && region(500, 7, 14));
    assert(tiles(5) == 440 && tiles(6) == 500 && tiles(7) == 0);
    configure_sizes(1);
    assert(region(105, 15, 14) && region(160, 19, 16) && region(220, 21, 18));
    assert(region(221, 21, 18) && region(300, 21, 18) && region(500, 21, 18));
    assert(tiles(-1) == 0 && tiles(0) == 84 && tiles(6) == 500 && tiles(7) == 600);
    assert(tiles(8) == 800 && tiles(9) == 1000 && tiles(10) == 0);
    check_scale(440, 10, 10);
    check_scale(880, 20, 40);
    UWideString name;
    auto& id = ids.at("ageofai_map_size_enormous");
    assert(EEModGetText(id, name) && name == std::to_string(id));
    translate(1);
    assert(EEModGetText(id, name) && name == "Enorm");
    long old = id;
    id = 411;
    assert(EEModGetText(old, name) && name == std::to_string(old));
    assert(EEModGetText(id, name) && name == "Enorm");
    assert(!EEModGetText(-1, name));
    assert(EEModGetText(wide + id, name) && name == std::to_string(wide + id));
    assert(!patch_order_marks_all() && EEGroupMarkerLimitReached(10));
    accept = true;
    assert(patch_order_marks_all() && !EEGroupMarkerLimitReached(10));
    auto marker = reinterpret_cast<bool (*)(EEComplexUnit*,long,bool)>(events.at("command_marker"));
    for (long cmd = 0; cmd < 4; cmd++) assert(marker(&walker, cmd, false));
    assert(!marker(&walker, 4, false) && marker(&walker, 4, true));
    configure_limit(0);
    assert(!events.count("unit_limit_step") && EENextUnitLimit(200) == 250);
    unsigned long slot = 0;
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 250, slot) && slot == 4);
    configure_limit(2175);
    gModHandlers[0] = &host;
    std::vector<long> values;
    for (long n = 50; n <= 2175; n = EENextUnitLimit(n)) values.push_back(n);
    assert((values == std::vector<long>{50,100,150,200,300,400,500,600,700,800,900,1000,1100,1200,1300,1400,1500,2000,2175}));
    for (size_t i = 0; i < values.size(); ++i) {
        assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, values[i], slot) && slot == i);
        assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, values[i] + 1, slot) && slot == i);
    }
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 250, slot) && slot == 3);
    assert(EEModAskUnitLimitStep(wide, 17) == 17);
}
int main()
{
    testRelations();
    testWeapons();
    testChoices();
    puts("PASS nested neutral views, both reload modes, shot chaining, registered map choices, strings and markers");
}
