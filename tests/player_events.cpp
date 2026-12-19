#include <cassert>
#include <cstdint>
#include <cstring>
#include <limits>

#define internal static
#define EE_MOD_NATIVE
#ifndef __APPLE__
#define __APPLE__
#endif
#ifndef __cdecl
#define __cdecl
#endif
struct EEPlayer { unsigned id; };
using ee_player = EEPlayer;
static unsigned player_get_index(ee_player *p) { return p->id; }
namespace layer {
template<class T> T as(EEPlayer* p) { return p; }
}
struct GEColor {
    float r, g, b;
    GEColor(float r = 0, float g = 0, float b = 0) : r(r), g(g), b(b) {}
};
struct pcolor { int idx; float rgb[3]; };
static pcolor g_ai_colors[16];
static int g_color_human[17], g_ai_color_k, g_ai_color_n;
static GEColor colors[17];
static void *game_color_rgb(unsigned i) { assert(i < 17); return &colors[i]; }

#include "player.inc"

static unsigned calls, left;
static unsigned long last;
static void slot(unsigned long i, GEColor& rgb) {
    ++calls;
    last = i;
    rgb = GEColor(1, 0, 0);
}
static void leaving(EEPlayer* player) {
    ++left;
    for (auto *p : g_players) assert(player != p);
}

int main() {
    EEPlayer a{0}, b{15}, c{4};
    sNext_player_leaving = leaving;
    EEComputerPlayerLeaving(&c);
    players_install();
    ctl_note_player(&a);
    ctl_note_player(&b);
    g_players[8] = &a;
    EEComputerPlayerLeaving(&a);
    assert(!g_players[0] && !g_players[8] && g_players[15] == &b);
    ctl_note_player(&c);
    EEComputerPlayerLeaving(&b);
    assert(!g_players[15] && g_players[4] == &c);
    EEComputerPlayerLeaving(&c);
    assert(!g_players[4] && left == 4);

    sNext_slot_color = slot;
    GEColor result;
    EEComputerSlotColor(0, result);
    assert(result.r == 1 && calls == 1);
    assert(patch_player_color(hook_player_color));
    g_ai_color_n = 2;
    g_ai_colors[0] = {-1, {.25f, .5f, .75f}};
    g_ai_colors[1].idx = 16;
    colors[16] = GEColor(0, 1, 0);
    colors[2] = GEColor(0, 0, 1);
    EEComputerSlotColor(std::numeric_limits<unsigned long>::max(), result);
    assert(result.r == 1 && last == std::numeric_limits<unsigned long>::max() && !g_ai_color_k);
    EEComputerSlotColor(0, result);
    g_ai_colors[0].rgb[0] = 0;
    assert(result.r == .25f && result.g == .5f && result.b == .75f);
    EEComputerSlotColor(1, result);
    assert(result.r == 0 && result.g == 1 && result.b == 0);
    EEComputerSlotColor(2, result);
    assert(result.b == 1 && g_ai_color_k == 2 && calls == 5);
    assert(!patch_player_color(nullptr));
    EEComputerSlotColor(2, result);
    assert(result.r == 1 && calls == 6);
}
