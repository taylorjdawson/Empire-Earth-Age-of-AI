// Exercise the production adapters with observable host methods and queue ownership.
#include "api/layer.h"
#include <atomic>
#include <cassert>
#include <string>
#include <vector>
#define EE_DATA

struct EEPhysics {
    struct { int GetSeed() const { return -2; } } mRandom;
    int ticks = 0;
    void RunSimulationTick();
};
long gU531CF0 = 39;
static int steps, starts, calls, seeds, movies;
static unsigned seed;
static bool skipped;
struct EEMStartLoading { void Execute(); };
void sNext_phys_step(EEPhysics* p) { ++p->ticks; }
void sNext_skip_intro(bool skip) { ++movies; skipped = skip; }
void sNext_srand(unsigned value) { ++seeds; seed = value; }
void sNext_start_exec(EEMStartLoading*) { ++starts; }

static int stopped;
struct EEMStopActiveGroup {
    int slot = 0;
    void SetOriginatingSlot(unsigned char s) { slot = s; }
    void Execute() { stopped = slot; }
};
struct GE2DPoint { float x, y; };
struct EEMessage { virtual ~EEMessage() = default; };
struct EEMHackANewUnit : EEMessage {
    long type;
    GE2DPoint xy;
    unsigned player;
    EEMHackANewUnit(long t, GE2DPoint p, unsigned char owner) : type(t), xy(p), player(owner) {}
};

struct Action {
    int refs = 1;
    virtual ~Action() = default;
    virtual void Virtual4() = 0;
    void Dereference() { if (!--refs) delete this; }
};
struct EEUserInterface {
    Action* queued = nullptr;
    void PostAction(Action* a) { assert(!queued); queued = a; ++a->refs; }
    void run() {
        Action* action = queued;
        assert(action && action->refs == 1);
        queued = nullptr;
        try { action->Virtual4(); } catch (...) { action->Dereference(); throw; }
        action->Dereference();
    }
} ui, *gUserInterface = &ui;
static int pops, saved, saves, centers;
void EESaveDonePop(EEUserInterface*);
void sNext_save_done_pop(EEUserInterface* p) { assert(p == &ui); ++pops; }
using UString = std::string;
struct EEASaveGame : Action {
    UString file;
    EEASaveGame(UString name, bool flag, UString dir) : file(name) { assert(flag && dir == "test/"); }
    void Virtual4() override {
        ++saves;
        if (file == "error") throw 1;
        if (file == "done") EESaveDonePop(gUserInterface);
    }
};
struct Map { bool GetTile(int x, int y) { return x == 4 && y == 5; } } map;
struct { Map* mMap; } gWorld{&map};
struct EEACenterCamera : Action {
    void SetLocation(int x, int y) { assert(x == 4 && y == 5); gUserInterface->PostAction(this); }
    void Virtual4() override { ++centers; }
};

struct EEUnit {} resource, storage;
struct EEComplexUnit : EEUnit {} worker;
struct EECPResourceManager {
    std::vector<EEComplexUnit*> mMines;
    void SendToGather(EEComplexUnit*, EEUnit*, EEUnit*);
} manager;
struct EECPUnitManager { void BalanceProduction(EEComplexUnit*); } production;
struct EECPResourceCenter { EEUnit* GetUnit() { return &storage; } };
static int gathers, balances, observed;
void sNext_gather(EECPResourceManager* m, EEComplexUnit* w, EEUnit* r, EEUnit* s)
{
    assert(m == &manager && w == &worker && r == &resource && s == &storage);
    ++gathers;
}
void sNext_train_citizens(EECPUnitManager* m, EEComplexUnit* w)
{
    assert(m == &production && w == &worker);
    ++balances;
}
enum { kControlTriggerSelectionChanged, kControlTriggerButtonUp };
struct UIControl {
    virtual ~UIControl() = default;
    int events[2]{};
    int* GetTriggerEvent(int i) { return &events[i]; }
};
struct UIComboBox : UIControl {
    struct List { unsigned GetLineCount() { return 2; } } list;
    List* GetListBox() { return &list; }
    unsigned line = 0;
    void SetCurrentSelection(unsigned l) { line = l; }
    void FireTriggerEvent(int i) { ++events[i]; }
};

#include "harness.inc"

int main()
{
    EEPhysics p;
    p.RunSimulationTick();
    assert(p.ticks == 1 && !steps && !patch_phys_step(nullptr));
    StepCallback hook = [](ee_physics* q) { ++steps; physics_step(q); };
    assert(patch_phys_step(hook) && patch_phys_step(hook));
    assert(!patch_phys_step([](ee_physics*) { assert(false); }) && phys_step_hooked_by(hook));
    p.RunSimulationTick();
    assert(p.ticks == 2 && steps == 1 && input_msgs_done() == 39);
    assert(physics_get_seed(layer::as<ee_physics*>(&p)) == 0xfffffffeu);
    EEMStartLoading start;
    start.Execute();
    assert(starts == 1 && patch_start_exec([](ee_start_msg* m) { ++calls; start_msg_execute(m); }));
    start.Execute();
    assert(starts == 2 && calls == 1);
    EEPlayIntroMovies(false);
    assert(!skipped && patch_skip_intro());
    EEPlayIntroMovies(false);
    assert(skipped && movies == 2);
    EESeedGameRandom(81);
    static SeedCallback original;
    assert(seeds == 1 && seed == 81 && patch_srand([](unsigned n) { original(n + 1); }, &original));
    EESeedGameRandom(91);
    assert(seeds == 2 && seed == 92);

    native_test_stop(7);
    float xy[] = {4.5f, 9.5f};
    auto* msg = dynamic_cast<EEMHackANewUnit*>(layer::obj<EEMessage>(native_test_unit(128, xy, 3)));
    assert(stopped == 7 && msg && msg->player == 3 && msg->type == 128 && msg->xy.x == xy[0] && msg->xy.y == xy[1]);
    delete msg;
    assert(!native_test_center(5, 4) && !ui.queued && native_test_center(4, 5));
    ui.run();
    assert(centers == 1 && !native_test_save("done", "test/"));
    assert(patch_save_done_pop([](ee_ui* u, void* f) { assert(layer::obj<EEUserInterface>(u) == &ui && !f); ++saved; }));
    assert(native_test_save("done", "test/"));
    EESaveDonePop(&ui);
    assert(pops == 1 && !saves);
    ui.run();
    assert(saved == 1 && pops == 1 && saves == 1);
    assert(native_test_save("failed", "test/"));
    ui.run();
    assert(saved == 1 && pops == 1 && saves == 2);
    assert(native_test_save("error", "test/"));
    try { ui.run(); assert(false); } catch (int) {}
    EESaveDonePop(&ui);
    assert(saved == 1 && pops == 2 && saves == 3);

    manager.SendToGather(&worker, &resource, &storage);
    production.BalanceProduction(&worker);
    assert(gathers == 1 && balances == 1 && observed == 0);
    assert(native_trace_orders([](ee_resource_mgr*, ee_unit* u, ee_unit* r) {
        assert(layer::obj<EEComplexUnit>(u) == &worker && layer::obj<EEUnit>(r) == &resource);
        ++observed;
    }, [](ee_unit_mgr* m, ee_unit* u) { ++observed; native_balance_production(m, u); }) == 2);
    manager.SendToGather(&worker, &resource, &storage);
    production.BalanceProduction(&worker);
    assert(gathers == 2 && balances == 2 && observed == 2);
    manager.mMines = {&worker, nullptr};
    unsigned n = 0;
    auto* rm = layer::as<ee_resource_mgr*>(&manager);
    assert(native_test_hunt(rm, 0, &n) == layer::as<ee_unit*>(&worker) && n == 2);
    assert(!native_test_hunt(rm, 2, nullptr) && !native_trace_targets(0));
    assert(native_trace_targets(reinterpret_cast<uintptr_t>(&manager.mMines)) == 2);
    UIControl button;
    UIComboBox combo;
    auto* c = layer::as<ee_ui_control*>(&combo);
    assert(!native_test_select(layer::as<ee_ui_control*>(&button), 0) && !native_test_select(c, 2));
    assert(native_test_select(c, 1) && combo.line == 1);
    assert(*static_cast<int*>(ui_control_select_event(c)) == 1 && !*static_cast<int*>(ui_control_click_event(c)));
}
