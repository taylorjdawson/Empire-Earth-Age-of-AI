"""Verify the generated native timer accessors with the mod's real minute tick."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
api = (root / 'openee64/api/gen/player.cpp').read_text()
bindings = '\n'.join(line for line in api.splitlines() if 'next_pop_cap' in line)
econ = (root / 'dll/ai/econ.c').read_text(encoding='latin-1')
begin = econ.index('internal void pop_cap_tick(')
tick = econ[begin:econ.index('\n}', begin) + 2]

with tempfile.TemporaryDirectory() as folder:
    main = Path(folder) / 'timer.cpp'
    main.write_text(r"""
#include <cassert>
#include "api/layer.h"
struct ee_player { long mNextPopulationTime; int updates; };
using EEComputerPlayer = ee_player;
#define internal static
void hook_pop_cap(ee_player* player) { ++player->updates; }
""" + bindings + '\n' + tick + r"""
int main() {
    ee_player a{}, b{990000};
    pop_cap_tick(&a, 200);
    assert(a.updates == 1 && a.mNextPopulationTime == 60200);
    pop_cap_tick(&a, 60199);
    assert(a.updates == 1);
    pop_cap_tick(&a, 60200);
    assert(a.updates == 2 && a.mNextPopulationTime == 120200);
    pop_cap_tick(&b, 100); // a deadline left over from another game
    assert(b.updates == 1 && b.mNextPopulationTime == 60100);
    assert(a.mNextPopulationTime == 120200);
    player_set_next_pop_cap(&b, UINT32_MAX);
    assert(player_get_next_pop_cap(&b) == UINT32_MAX);
    assert(b.mNextPopulationTime == 4294967295L);
    if (sizeof(long) != sizeof(uint32_t))
        assert(!player_next_pop_cap_at(&b));
}
""")
    exe = main.with_suffix('')
    subprocess.run(['clang++', '-std=c++17', '-I', str(root / 'openee64'), '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', str(main), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('Native population timer passed')
