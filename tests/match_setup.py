"""Exercise the native setup adapters with synthetic data, without a network or a game."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64'])
API = ROOT / 'openee64/api'


def part(path, start, end):
    text = path.read_text(encoding='latin1')
    i = text.index(start)
    return text[i:text.index(end, i)]


with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    setup = API / 'setup.cpp'
    setters = []
    for name in ('setup', 'setup_2', 'player', 'world'):
        text = (API / 'gen' / (name + '.cpp')).read_text()
        setters.extend(re.findall(r'^extern "C" (?:void setup_(?:slot_)?set_\w+|void player_set_extra_gold_iron|'
                                  r'uint32_t world_get_pop_each)\(.*$', text, re.M))
    (work / 'setup.inc').write_text(
        '\n'.join(setters) + '\n'
        + part(setup, 'extern "C" ee_setup_slot *setup_slot_at(', 'extern "C" ee_setup *setup_lobby_source_at(')
        + part(setup, 'class LobbyStep final', '#endif') + '#endif\n'
        + part(API / 'world.cpp', 'extern "C" void world_set_player_count(', '#endif'))
    (work / 'seats.inc').write_text(part(ROOT / 'dll/test/netgame.c', 'internal void mp_local_seat(', 'internal void mp_game_start('))
    (work / 'handover.inc').write_text(part(ROOT / 'dll/test/takeover.c', 'internal int __thiscall hook_victory_check(',
                                             'internal void takeover_install('))
    subprocess.run(['clang++', '-std=c++17', '-g', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', work, '-I', API.parent, '-I', ENGINE / 'include',
                    ROOT / 'tests/match_setup.cpp', '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)
