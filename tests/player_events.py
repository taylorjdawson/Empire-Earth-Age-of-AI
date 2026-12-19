"""Exercise the native slot and player lifetime callbacks without game data."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
world = (root / 'openee64/api/world.cpp').read_text()
native = world[world.index('static void (*sForgetPlayer)'):world.index('#endif\n\n// over: EEGameState::Create')]
native, n = re.subn(r'extern "C" (.*\(\*sNext_.*?\)) __asm__\(.*?;', r'static \1;', native)
assert n == 2
players = (root / 'dll/game/players.c').read_text()
setup = players[players.index('internal ee_player *g_players'):players.index('// the player whose civilization')]
persona = (root / 'dll/voice/persona.c').read_text()
hook = persona[persona.index('internal void *__cdecl hook_player_color'):persona.index('// THE PLAYER\'S NAME')]
assert 'int okc = !van && patch_player_color(hook_player_color)' in persona
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'player.inc').write_text(native + setup + hook)
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', out, Path(__file__).with_suffix('.cpp'), '-o', out / 'check'], check=True)
    subprocess.run([out / 'check'], check=True)
