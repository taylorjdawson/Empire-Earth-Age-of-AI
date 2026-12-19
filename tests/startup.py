"""Exercise native startup with synthetic arguments and the real observer code."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
startup = (root / 'dll/eeaimod.c').read_text()
autotest = (root / 'dll/test/autotest.c').read_text()
game = (api / 'game.cpp').read_text()
observer = autotest[autotest.index('internal void startup_observe'):autotest.index('#else\ninternal char __cdecl hook_parse_cmdline')]
tick = autotest[autotest.index('internal void autotest_tick('):]
assert tick.index('if (!g_autotest) return;') < tick.index('autotest_clock(now);') < tick.index('pin_server_pace();')
assert 'native_startup_install(startup_observe);' in startup
native = game[game.index('static void (*sStartupObserver)'):game.index('#endif\n\n// over: EEExitAfterConfirmation')]
labels = (api / 'gen/next.h').read_text()
for key, symbol in [('parse_cmdline', '_Z18EEParseCommandLinePKc'), ('load_saved', '_Z25EELoadGameFromCommandLineRK7UString')]:
    assert f'#define AGE_NEXT_{key} "{symbol}$next"' in labels
native, count = re.subn(r'extern "C" (.*\(\*sNext_.*?\)) __asm__\(.*?;', r'static \1;', native)
assert count == 2
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / 'callbacks.inc').write_text(observer + native)
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'check'], check=True)
    subprocess.run([work / 'check'], check=True)
