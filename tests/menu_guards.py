"""Compare native build buttons to the retail rules. Exercise the real editor command."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
host = Path(os.environ['OPENEE64'])
ids = (host / 'include/ee/EETechTreeTechID.h').read_text()
header = (root / 'dll/game/api/gen/tech.c').read_text()
out = []
for name, tag in [('SpaceDock', 'space_dock'), ('SpaceTurret', 'space_turret'),
                  ('OrbitalSpaceStation', 'orbital_station'), ('MeteorStorm', 'meteor_storm')]:
    value = re.search(r'kTech' + name + r' = (\d+)', ids)[1]
    assert 'value_tech_' + tag + ' = ' + value + ';' in header
    out.append('constexpr long kTech' + name + ' = ' + value + ';')
for name, value in re.findall(r'value_tech_((?:space_dock|space_turret|orbital_station|meteor_storm)(?:_slot)?|button_row) = (\d+);', header):
    definition = 'constexpr unsigned value_tech_' + name + ' = ' + value + ';'
    if definition not in out:
        out.append(definition)


def extract(path, begin):
    body = (root / path).read_text()
    start = body.index(begin)
    return body[start:body.index('\n}', start)+2]


out.append(extract('dll/game/api/tech.c', 'internal int space_buttons_apart').replace('space_buttons_apart', 'reference'))
out.append(extract('openee64/api/tech.cpp', 'extern "C" int space_buttons_apart'))
out.append(extract('openee64/api/ui_events.cpp', 'extern "C" ee_se_random_map *se_random_map_new'))
out.append(extract('dll/engine/mapgen_dialog.c', 'internal void cmd_edmap'))
assert 'if (g_bm_done || !build_is("aoc")' in (root / 'dll/engine/build_menu.c').read_text()
assert 'gUserInterface->PostAction(this)' in (
    host / 'src/Empire Earth/Scenario Editor Actions/EESEACreateRandomMap.cpp').read_text()
summary = (host / 'src/Empire Earth/UI Events/EEUIEPostGameSummaryEvents.cpp').read_text()
assert 'PGSEpochSpan(theFirst, theManager->mLastTime, gEpochCount)' in summary
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / 'menu.inc').write_text('\n'.join(out))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'check'], check=True)
    subprocess.run([work / 'check'], check=True)
