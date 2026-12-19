#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>

#define internal static
struct UString { const char* text; };
static bool g_log = true;
static std::string output;

template<class... Args>
void log_locked(const char* format, Args... values)
{
    if (!g_log) return;
    char line[128];
    int size = std::snprintf(line, sizeof line, format, values...);
    assert(size > 0 && static_cast<size_t>(size) < sizeof line);
    output += line;
}

#include "callbacks.inc"

int main()
{
    static int parses, loads;
    static const char* command = "synthetic argument";
    static const UString name{"synthetic name"};
    static long status = 1L << 34;
    sNext_load_saved = [](const UString& arg) {
        assert(&arg == &name);
        ++loads;
        return status;
    };
    sNext_parse_cmdline = [](const char* arg) {
        ++parses;
        if (!arg) return true;
        assert(arg == command);
        assert(EELoadGameFromCommandLine(name) == status);
        return false;
    };
    assert(!EEParseCommandLine(command) && output.empty());
    native_startup_install(startup_observe);
    assert(EEParseCommandLine(nullptr));
    assert(!EEParseCommandLine(command));
    status = -(1L << 33) + 1;
    assert(EELoadGameFromCommandLine(name) == status);
    assert(parses == 3 && loads == 3);
    assert(output == "# cmdline parse started\n# cmdline parse returned 1\n"
                     "# cmdline parse started\n# cmdline loadgame started\n"
                     "# cmdline loadgame returned 17179869184\n# cmdline parse returned 0\n"
                     "# cmdline loadgame started\n# cmdline loadgame returned -8589934591\n");
    output.clear();
    g_log = false;
    autotest_clock(0);
    assert(!EEParseCommandLine(command) && output.empty());
    g_log = true;
    for (uint32_t t : {0u, 1u, 9999u, 10000u, 10000u, 40u, UINT32_MAX, 0u})
        autotest_clock(t);
    assert(output == "# autotest: simulation_ms=0\n# autotest: simulation_ms=10000\n"
                     "# autotest: simulation_ms=40\n# autotest: simulation_ms=4294967295\n"
                     "# autotest: simulation_ms=0\n");
    puts("PASS startup, nested save, full status, private arguments, clock throttling and reset");
}
