// ---- autotest mode (ageofai_autotest.ini next to the DLL) ----
// The game itself accepts:  "Empire Earth.exe" -loadgame "name.ees"   (file in Data\Saved Games\,
// name must not contain '-' or '/'). This mode adds: skip intro movies, quit after N game minutes.
internal struct { int skip_intro, scenario_mode, turbo, game_seed; double quit_minutes; float speed; } g_auto;

#include "test/netgame.c"
#include "test/randmap.c"

// A slot's DDrawCompat log: DDrawCompat (as ddraw.dll) writes DDrawCompat-<exe>[n].log beside the exe, n the first one
// no running game holds - its name says nothing of the slot, and the log nothing of the process. The game holds its own
// open, so it is found among this process's file handles and named in the mod's log; run_test.ps1 moves it into the
// slot's folder once the game has ended (the game folder keeps only the player's). By the first tick ddraw is loaded.
#ifdef _WIN32
internal void slot_ddrawcompat_log(void) {
    static int done;
    if (!g_slot || done) return;
    done = 1;
    WCHAR w[MAX_PATH];
    for (uintptr_t h = 4; h < 0x10000; h += 4) {   // handle values are multiples of 4; another kind is no disk file
        if (GetFileType((HANDLE)h) != FILE_TYPE_DISK) continue;
        DWORD n = GetFinalPathNameByHandleW((HANDLE)h, w, MAX_PATH, 0);
        const WCHAR *b = n && n < MAX_PATH ? wcsrchr(w, L'\\') : NULL;
        if (!b || _wcsnicmp(b + 1, L"DDrawCompat-", 12) || _wcsicmp(w + n - 4, L".log")) continue;
        char a[MAX_PATH * 2];
        const WCHAR *p = wcsncmp(w, L"\\\\?\\", 4) ? w : w + 4;   // the \\?\ GetFinalPathNameByHandle puts first
        if (WideCharToMultiByte(CP_ACP, 0, p, -1, a, sizeof a, NULL, NULL)) log_line("# slot: ddrawcompat log %s\n", a);
        return;
    }
}
#else
internal void slot_ddrawcompat_log(void) {}   // Linux/macOS have no DDrawCompat (no ddraw at all)
#endif

internal void autotest_first_tick(ee_player *pl) {
    if (g_autotest) randmap_ai_toggles(pl);
    slot_ddrawcompat_log();
}

internal void load_autotest(const char *ini) {
    g_autotest = os_file_attr(ini) != INVALID_FILE_ATTRIBUTES;
    if (!g_autotest) return;
    g_auto.skip_intro = ini_int("autotest", "skip_intro", 1, ini);
    g_auto.quit_minutes = ini_num("autotest", "quit_minutes", 0, ini);   // 3.2: 3 minutes 12 seconds
    g_auto.scenario_mode = ini_int("autotest", "scenario_mode", 0, ini);
    g_auto.turbo = ini_int("autotest", "turbo", 0, ini);
    g_auto.game_seed = ini_int("autotest", "game_seed", 0, ini);
    os_ini_get("autotest", "setup", "", g_setup_path, sizeof g_setup_path, ini);
    mp_load(ini);   // before randmap_load: the unit limit counts the humans
    randmap_load(ini);
    g_auto.speed = (float)ini_num("autotest", "speed", 0, ini);
}

internal void apply_game_speed(float s) {
    *game_speed_var() = s;
    void *obj = game_state();
    ((void (__thiscall *)(void *))(*(void ***)obj)[11])(obj);
}

// Replace `call AddMovie` (callee pops its one argument) with `add esp,4; nop; nop`.
internal BOOL skip_intro_movies(void) { return patch_skip_intro(); }

// Diagnostics for the game's own command-line handling (both __cdecl).

// A test slot's own network ports: the engine's network server - a single-player game runs through it too - binds UDP
// 33334 and TCP 33335 (push/mov immediates in TCP Protocol.dll). A second game can't, NEProtocol::Publish fails and
// NESynchronousServer::ProcessLocalUserInput later reads its missing record object (+0x16C): a crash. Slot n: +2n.
// At the command line, not in DllMain: the engine loads the module later (LoadLibrary under the loader lock is none of
// ours); loaded here it stays, and the engine's own LoadLibrary gets this copy. A slot that joins another's game
// (netgame.c) connects to that slot's ports.
// A PLAYER'S SECOND GAME (not a test's): the same crash when another game holds the ports - the player 2026-12-05, Art
// of Conquest started while Empire Earth ran, dead 10 s in (NERecordPlayback::Process reading 0 under
// ProcessLocalUserInput). So a player's game looks whether the ports are free (a bind of its own, at once let go) and,
// held, takes the first free pair past the test slots' (slot 31 on), with a notice: a game it hosts isn't found by other
// PCs, which look on the standard ports; one it joins it still finds (its connects stay on them).
#ifdef _WIN32
typedef uintptr_t (WINAPI *ws_socket_fn)(int af, int type, int proto);
typedef int (WINAPI *ws_bind_fn)(uintptr_t s, const void *addr, int len);
typedef int (WINAPI *ws_close_fn)(uintptr_t s);
typedef int (WINAPI *ws_startup_fn)(WORD version, void *data);
typedef int (WINAPI *ws_cleanup_fn)(void);
// 1: UDP 33334 + add or TCP 33335 + add already bound by another program (0 as well when Winsock can't be had)
internal int ports_taken(int add) {
    HMODULE w = LoadLibraryA("ws2_32.dll");
    ws_startup_fn up = w ? (ws_startup_fn)(void *)GetProcAddress(w, "WSAStartup") : NULL;
    ws_cleanup_fn down = w ? (ws_cleanup_fn)(void *)GetProcAddress(w, "WSACleanup") : NULL;
    ws_socket_fn so = w ? (ws_socket_fn)(void *)GetProcAddress(w, "socket") : NULL;
    ws_bind_fn bi = w ? (ws_bind_fn)(void *)GetProcAddress(w, "bind") : NULL;
    ws_close_fn cl = w ? (ws_close_fn)(void *)GetProcAddress(w, "closesocket") : NULL;
    static uint8_t wsa[512];   // (WSADATA: 400 bytes)
    if (!up || !down || !so || !bi || !cl || up(0x0202, wsa)) return 0;
    int taken = 0;
    for (int k = 0; k < 2; k++) {
        uintptr_t s = so(2, k ? 1 : 2, 0);   // AF_INET; SOCK_DGRAM for 33334, SOCK_STREAM for 33335
        if (s == ~(uintptr_t)0) continue;
        int port = 33334 + k + add;
        uint8_t a[16] = { 2, 0, (uint8_t)(port >> 8), (uint8_t)port };   // sockaddr_in: any address, the port big-endian
        if (bi(s, a, sizeof a)) taken = 1;
        cl(s);
    }
    down();
    return taken;
}
internal void slot_ports(void) {
    static int done;
    if (done) return;
    done = 1;
    int add = 2 * g_slot;
    if (!g_slot) {
        if (!ports_taken(0)) return;
        for (int s = 31; s <= 60 && !add; s++) if (!ports_taken(2 * s)) add = 2 * s;
        if (!add) {
            notice("another game holds the network ports", "UDP 33334 and TCP 33335 taken, and no free pair found past them - "
                   "this game will crash when it starts one: close the other game first (test/autotest.c slot_ports)");
            return;
        }
    }
    char p[MAX_PATH];
    wsprintfA(p, "%sTCP Protocol.dll", g_game_dir);
    HMODULE m = GetModuleHandleA("TCP Protocol.dll");
    if (!m) m = LoadLibraryA(p);
    int n = patch_tcp_ports(m, add, 2 * mp_connect_slot());
    char t[120];
    wsprintfA(t, "%d/%d, connecting to %d/%d (%d of 8 patched)", 33334 + add, 33335 + add,
              33334 + 2 * mp_connect_slot(), 33335 + 2 * mp_connect_slot(), n);
    log_line("# %s: network ports %s\n", g_slot ? "slot" : "ports", t);
    if (!g_slot)
        notice("another game holds the network ports", "another Empire Earth or Art of Conquest runs: this one plays on UDP %d / TCP %d "
               "(%d of 8 patched) - a multiplayer game it hosts isn't found by other PCs (test/autotest.c slot_ports)",
               33334 + add, 33335 + add, n);
}
#else
internal void slot_ports(void) {}   // Linux/macOS have no retail TCP Protocol.dll to move the ports in
#endif
#if defined(EE_MOD_NATIVE) && defined(__APPLE__)
// Native diagnostics receive only the operation and result. Keep arguments
// (including save names and connection settings) in the engine.
internal void startup_observe(int loading, int finished, long result) {
    const char *op = loading ? "loadgame" : "parse";
    if (finished) log_locked("# cmdline %s returned %ld\n", op, result);
    else log_locked("# cmdline %s started\n", op);
}

// The Windows test server reads a retail clock address. The Mac test
// path already receives simulation milliseconds, including after a reload.
internal void autotest_clock(uint32_t now) {
    static uint32_t last;
    static int seen;
    if (!g_log || (seen && now >= last && now - last < 10000)) return;
    seen = 1;
    last = now;
    log_locked("# autotest: simulation_ms=%u\n", now);
}
#else
internal char __cdecl hook_parse_cmdline(const char *cmd) {
    slot_ports();
    log_line("# cmdline parse: \"%s\"\n", cmd ? cmd : "(null)");
    char r = parse_cmdline(cmd);
    log_line("# cmdline parse returned %d (1 = continue to main menu)\n", r);
    return r;
}

internal int __cdecl hook_load_saved(void *name) {
    log_line("# cmdline loadgame: calling loader\n");
    int r = load_saved(name);
    log_line("# cmdline loadgame: loader returned %d\n", r);
    return r;
}

#endif

// Autotest setup=<file>[;<file>...] (paths relative to the game folder): scripts run from the game's start (scripts.c THE SCRIPTS' START)
internal void run_setup(uint32_t now);

// The lockstep server tunes its pace to the machine (NESynchronousServer::TuneForSlowCPU, Low-Level Engine rva 0x55099):
// steps a second (+0x1FB) = 1000 / (the clients' measured time x +0x170), held within +0x1B8..+0x1B4, and the steps a
// tick (+0x1F9) follow; each turn message hands the physics its step rate, and the step's game time (1000 * speed /
// rate) follows it. Its measure is real time: in a long test game (turbo, other games beside it) the server went from 43
// to 124 steps a second at a moment of its own in each run (Small Islands Large, 8 at a time: minutes 31-40), the steps
// from 170 to 60 ms - and two runs of the same game_seed parted there. Test runs hold the pace every game has from its
// first steps on (44 a second: 15 steps a 350 ms tick; the range is 15-125) - a constant, the same on every machine (the
// constructor's 120 is tuned down to 44 before the first tick: held at 120 the runs parted at once). A player's game
// keeps the tuning. The host's alone: a PC that joined has a client there (EEClient, no such fields), and the
// host's server sets the pace for every PC.
#define TEST_STEPS_A_SECOND 44
internal void pin_server_pace(void) {
    ee_server *srv = game_server();
    const unsigned rate = TEST_STEPS_A_SECOND;
    if (!net_hosting() || (server_get_rate_max(srv) == rate && server_get_rate_min(srv) == rate)) return;
    if (g_log) fprintf(g_log, "# autotest: server pace held at %u steps a second (its range was %u-%u, now %u)\n", rate,
                       server_get_rate_min(srv), server_get_rate_max(srv), server_get_rate(srv));
    server_set_rate_max(srv, rate);
    server_set_rate_min(srv, rate);
}

internal void autotest_tick(uint32_t now) {
    if (!g_autotest) return;
#if defined(EE_MOD_NATIVE) && defined(__APPLE__)
    autotest_clock(now);
#endif
    pin_server_pace();
    if (g_setup_path[0] && now >= 2000) run_setup(now);
    float cur = *game_speed_var();
    if (g_auto.speed > 0 && (cur < g_auto.speed - 0.01f || cur > g_auto.speed + 0.01f)) {
        apply_game_speed(g_auto.speed);
        if (g_log) {
            os_lock_enter(&g_lock);
            fprintf(g_log, "# autotest: game speed %.2f -> %.2f at t=%u\n", cur, g_auto.speed, now);
            fflush(g_log);
            os_lock_leave(&g_lock);
        }
    }
    if (g_auto.quit_minutes <= 0 || now < (uint32_t)(g_auto.quit_minutes * 60000.0 + 0.5)) return;
    os_lock_enter(&g_lock);   // the pipe, the LLM worker and the render thread write the log too
    if (g_log) {
        fprintf(g_log, "# autotest: reached %g game minutes, exiting\n", g_auto.quit_minutes);
        fclose(g_log);
        g_log = NULL;
    }
    os_lock_leave(&g_lock);
    os_exit_now(0);   // ExitProcess crashes in the game's other threads
}

// Autotest game_seed: starting a game from the menu (EEUIELEStart::vf1 0x5C9B91, 0x67E1D6) seeds the C library
// with the clock, srand(TMGetTime()), and sends rand() along with the start message (0x5D, +0x14) - the game's
// random seed, so random-map runs differ even with the same map seed. With game_seed every srand uses that seed,
// and the start message carries it whichever start built it (hook_start_exec, trace.c: the load-game start a test
// run uses puts TMGetTime() in it directly).
internal srand_hook g_srand;
internal void __cdecl hook_srand(unsigned seed) {
    (void)seed;
    g_srand((unsigned)g_auto.game_seed);
}

internal BOOL install_srand(void) {   // the exe imports srand from msvcrt.dll
    return patch_srand(hook_srand, &g_srand);
}
