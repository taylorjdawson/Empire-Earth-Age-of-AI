// Synthetic graphics, clock and event backends for the actual control, adapters and C policies.
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include <thread>
#include "api/layer.h"

#define LLE_API
#define LLE_GEFONT_H
struct GEFont {
    int refs = 0;
    void Reference() { ++refs; }
    void Dereference() { assert(refs > 0); --refs; }
};
struct UWideString {
    std::string value;
    UWideString(int) {}
    UWideString(const char* s) : value(s) {}
    operator const char*() const { return value.c_str(); }
};
struct GERectangle {
    float left = 0, right = 0;
    GERectangle(float l, float, float r, float) : left(l), right(r) {}
    float GetLeft() const { return left; }
    float GetRight() const { return right; }
};
#include "lle/GE2DPoint.h"
#include "lle/GEColor.h"
#include "lle/GEText.h"
void GEText::ComputeTextExtent()
{
    mTextExtent.left = 3;
    mTextExtent.right = 3 + 2.5f * mText.value.size();
}

struct UIControl { long DrawTextA() { return 51; } };
struct Timer { int remaining = 2; int GetTimeLeft() { return remaining; } };
struct Draw { std::string text; float x, y; GEColor rgb; };
struct UIForm {
    std::vector<Draw> draws;
    UIControl* owner;
    GERectangle* clip;
    GEText* message;
    long DrawClippedText(const GERectangle& rect, GEText* t, UIControl* c) {
        assert(c == owner && &rect == clip);
        draws.push_back({t->GetText().value, t->GetLocation().GetX(), t->GetLocation().GetY(), t->GetFgColor()});
        return t == message ? 99 : 17;
    }
};
struct EEUICChatLine : UIControl {
    bool mShowing = true;
    GERectangle mTextRectangle{1,2,3,4};
    Timer timer, *mTimer = &timer;
    GEText *mDrawnName, *mDrawnMessage;
    UIForm form;
    UIForm* GetForm() { return &form; }
    long DrawTextA();
};

#define EE_MOD_NATIVE
#define internal static
#define WINAPI
#define __thiscall
using HANDLE = void*;
using DWORD = uint32_t;
using LONG = int32_t;
using BOOL = int;
using LONGLONG = int64_t;
struct LARGE_INTEGER { LONGLONG QuadPart; };
constexpr DWORD INFINITE = UINT32_MAX, WAIT_TIMEOUT = 258, FALSE = 0;
constexpr unsigned long kTSWaitInfinite = INFINITE;
constexpr long kTSWaitTimeout = -1, kTSWaitFailed = -2;
struct TSEvent {} tick, interval, quit, force;
TSEvent* events[] = {&interval, &quit, &force};
using os_lock = std::mutex;
static void os_lock_enter(os_lock* l) { l->lock(); }
static void os_lock_leave(os_lock* l) { l->unlock(); }
static LONG os_atomic_add(volatile LONG* v, LONG delta) { return __atomic_fetch_add(v, delta, __ATOMIC_SEQ_CST); }
static DWORD clockMs = 100;
static DWORD os_ticks() { return clockMs; }
static void os_perf_count(LARGE_INTEGER* li) { li->QuadPart = clockMs; }
static void os_perf_freq(LARGE_INTEGER* li) { li->QuadPart = 1000; }
static void os_sleep(DWORD ms) { clockMs += ms; }

struct Lock {
    int held = 0;
    void Enter() { assert(!held++); }
    void Leave() { assert(!--held); }
};
struct NESynchronousCommunications { bool server = true; bool IsServer() { return server; } };
struct NESynchronousServer : NESynchronousCommunications {
    Lock lock, *mIncomingPlayerInputsLock = &lock;
    struct Inputs {
        Lock* lock;
        size_t count = 0;
        size_t size() const { assert(lock->held); return count; }
    } mIncomingPlayerInputs{&lock};
} server;
struct ee_physics { int steps = 0; bool running = true; } physics;
static int g_turbo, g_speed_fast, g_speed_steps = 1, g_mp, gameMs = 1;
static LONG g_in_step, g_handed, g_handed_at_tick;
static bool g_srv_send_next = true;
static FILE* g_log;
static os_lock g_lock;
static ee_server* game_server() { return layer::as<ee_server*>(&server); }
static ee_physics* game_physics() { return &physics; }
static int server_get_sent(ee_server*) { return 1; }
static int server_get_done(ee_server*) { return 1; }
static unsigned game_time() { return gameMs; }
static bool game_paused() { return false; }
static int physics_get_tick_ms(ee_physics*) { return 22; }
static int physics_get_steps_granted(ee_physics* p) { return p->steps; }
static bool physics_get_running(ee_physics* p) { return p->running; }

#include "chains.inc"

static void chat()
{
    GEFont font;
    {
        GEText name(&font), message(&font);
        chat_to entry{"A -> B -> C", "C", {1,0,0}, {0,0,1}};
        chat_remember(&entry);
        name.SetText(entry.title);
        name.SetLocation(1.75f, 9.0f);
        name.SetFgColor({0,1,0});
        message.SetText("Hello");
        EEUICChatLine line;
        line.mDrawnName = &name;
        line.mDrawnMessage = &message;
        line.form = {{}, &line, &line.mTextRectangle, &message};
        sNext_chat_name = [](UIForm* f, const GERectangle& r, GEText* t, UIControl* c) {
            auto* original = static_cast<EEUICChatLine*>(c)->mDrawnName;
            assert(original->GetText().value == "A -> B -> C");
            f->DrawClippedText(r, t, c);
        };
        auto& d = line.form.draws;
        assert(line.DrawTextA() == 99 && d.size() == 2 && d[0].text == entry.title);
        d.clear();
        assert(native_chat_name(chat_name_pieces));
        line.mShowing = false;
        assert(line.DrawTextA() == 51 && d.empty());
        line.mShowing = true;
        line.timer.remaining = 1;
        assert(line.DrawTextA() == 51 && d.empty());
        line.timer.remaining = 2;
        assert(line.DrawTextA() == 99 && d.size() == 4 && d[3].text == "Hello");
        assert(d[0].text == "A -> B" && d[0].x == 1.75f && d[0].rgb == GEColor(1,0,0));
        assert(d[1].text == " -> " && d[1].x == 16 && d[1].rgb == GEColor(1,1,1));
        assert(d[2].text == "C" && d[2].x == 26 && d[2].rgb == GEColor(0,0,1));
        assert(d[2].y == 9 && name.GetFgColor() == GEColor(0,1,0) && font.refs == 2);
        native_chat_title copy;
        assert(chat_name_pieces(entry.title, &copy));
        for (int i = 0; i < 16; ++i) {
            snprintf(entry.title, sizeof entry.title, "%d -> C", i);
            chat_remember(&entry);
        }
        assert(!strcmp(copy.from, "A -> B"));
        d.clear();
        assert(line.DrawTextA() == 99 && d.size() == 2 && d[0].text == name.GetText().value);
    }
    assert(font.refs == 0);

    // Replacement of an existing title must publish the two colours together.
    chat_to same{"X -> Y", "Y", {0,0,0}, {1,0,0}};
    chat_remember(&same);
    std::thread writer([same]() mutable {
        for (int i = 0; i < 10000; ++i) {
            same.from_rgb[0] = i % 2;
            same.to_rgb[0] = 1 - same.from_rgb[0];
            chat_remember(&same);
        }
    });
    for (int i = 0; i < 10000; ++i) {
        native_chat_title copy;
        assert(chat_name_pieces(same.title, &copy));
        assert(copy.from_rgb[0] + copy.to_rgb[0] == 1);
    }
    writer.join();
}

static std::vector<unsigned long> waits;
static std::vector<long> results;
static long nextSend(TSEvent** in, unsigned long count, unsigned long ms)
{
    assert(count == 3 && waits.size() < 500);
    for (int i = 0; i < 3; ++i) assert(in[i] == events[i]);
    waits.push_back(ms);
    if (ms != INFINITE) clockMs += ms;
    if (results.empty()) return kTSWaitTimeout;
    long result = results.front();
    results.erase(results.begin());
    return result;
}
static void send(unsigned long ms, std::vector<long> signals, long expected, std::vector<unsigned long> delays)
{
    waits.clear();
    results = signals;
    assert(NEWaitForSendTick(events, 3, ms) == expected);
    assert(waits == delays && results.empty());
}

int main()
{
    chat();
    sNext_send_wait = nextSend;
    static unsigned long timeout;
    sNext_sim_wait = [](TSEvent* ev, unsigned long ms) { assert(ev == &tick); timeout = ms; return 17L; };
    send(999, {1}, 1, {999});
    assert(RTSWaitForTimerTick(&tick, 3000) == 17 && timeout == 3000);
    assert(patch_sim_wait(hook_speed_wait) && patch_send_wait(hook_speed_send));
    send(700, {}, -1, {700});
    g_speed_fast = 1;
    g_speed_steps = 2;
    send(700, {}, -1, {175});
    send(INFINITE, {0}, 0, {INFINITE});
    send(12, {-2}, -2, {12});
    assert(RTSWaitForTimerTick(&tick, 3000) == 17 && timeout == 1);
    physics.steps = 1;
    DWORD now = os_ticks();
    assert(RTSWaitForTimerTick(&tick, 3000) == 0);
    assert(RTSWaitForTimerTick(&tick, 3000) == 0 && os_ticks() == now + 11);
    send(400, {-1,2}, 2, {175,1});
    g_mp = 1;
    send(400, {}, -1, {175});
    g_mp = 0;
    g_speed_steps = 1;
    send(900, {}, -1, {350});
    send(1UL << 34, {1}, 1, {1UL << 34});

    assert(patch_sim_wait(hook_sim_wait) && patch_send_wait(hook_send_wait));
    g_turbo = 1;
    assert(RTSWaitForTimerTick(&tick, 3000) == 0);
    physics.running = false;
    send(800, {2}, 2, {800});
    physics.running = true;
    send(800, {1}, 1, {1});
    physics.steps = 0;
    assert(RTSWaitForTimerTick(&tick, 3000) == 17 && timeout == 1);
    g_in_step = 1;
    send(800, {0}, 0, {1});
    g_in_step = 0;
    g_handed = 2;
    send(800, {1}, 1, {0});
    assert(g_handed_at_tick == 0);
    send(800, {-1,2}, 2, {0,1});
    server.mIncomingPlayerInputs.count = 2;
    send(800, {}, -1, {0});
    assert(g_handed_at_tick == 2 && !server.lock.held);
    g_handed = 5;
    waits.clear();
    now = os_ticks();
    assert(NEWaitForSendTick(events, 3, 800) == -1 && os_ticks() - now == 201 && g_handed_at_tick == 5);
    g_turbo = 0;
    send(125, {}, -1, {50,50,25,0});
    send(INFINITE, {-1,1}, 1, {50,50});
    gameMs = 0;
    send(11, {}, -1, {11});
    patch_send_wait(nullptr);
    patch_sim_wait(nullptr);
    send(400, {2}, 2, {400});
    assert(RTSWaitForTimerTick(&tick, 3000) == 17 && timeout == 3000);
}
