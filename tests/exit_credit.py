"""Exercise both marks offline. Pass --generated to require the paired arm64 labels."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
ENGINE = Path(os.environ['OPENEE64']).resolve() / 'src'
MENU = ENGINE / 'Empire Earth/UI Events/EEUIEMainGameOptionsEvents.cpp'
API = ROOT / 'openee64/api'
DIPLO = ROOT / 'dll/ai/diplo.c'


def section(path, start, end='\n}', *, through=''):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(end, text.index(through, i)) + len(end)] + '\n'


def hit(prefix):
    return section(ENGINE / prefix / 'Empire Earth/Units/EEUnit.cpp',
                   'if (theComplex != NULL && this->mPlayer->mPlayerID != ::gWorld.mPlayers[0]->mPlayerID &&',
                   'this->Kill(true, false, false);')


def fixture(d, generated):
    labels = ['#define AGE_NEXT_kill_credit "_ZN8EEPlayer10CreditKillEP6EEUnitl$next"',
              '#define AGE_NEXT_exit_confirm "_Z23EEExitAfterConfirmationv$next"']
    if generated:
        lines = (API / 'gen/next.h').read_text().splitlines()
        assert all(lines.count(label) == 1 for label in labels)
        for name in ('patch_exit_confirm', 'patch_kill_stat'):
            assert name in (API / 'gen/game_api.h').read_text(encoding='latin-1')
            for file in ('gen/missing.h', 'gen/left_out.cpp'):
                assert name not in (API / file).read_text(encoding='latin-1')
    else:
        gen = d / 'api/gen'
        gen.mkdir(parents=True)
        (gen / 'next.h').write_text('\n'.join(labels) + '\n')
        (gen / 'types.h').write_text('typedef struct ee_player ee_player; typedef struct ee_unit ee_unit;\n')
    assert hit('') == hit('Art of Conquest')
    (d / 'hit.inc').write_text(hit(''))
    (d / 'stock.inc').write_text(
        section(ENGINE / 'Empire Earth/Player/EEPlayer.cpp', 'void EEPlayer::CreditKill(')
        + section(MENU, 'void EEExitAfterConfirmation()'))
    (d / 'menu.inc').write_text(section(MENU, 'static void OnExitGame(UIForm* inForm)\n{')
                                + section(MENU, 'long EEUIEMGOEExitGame::ProcessEvent('))
    (d / 'overrides.inc').write_text(
        section(API / 'player.cpp', '// over: EEPlayer::CreditKill', through='void EEPlayer::CreditKill(')
        + section(API / 'game.cpp', '// over: EEExitAfterConfirmation', through='extern "C" void exit_confirm('))
    install = section(DIPLO, 'internal void diplo_install(')
    assert 'patch_kill_stat(record_kill_stat)' in install and 'patch_exit_confirm(hook_exit_confirm)' in install
    (d / 'diplo.inc').write_text(section(DIPLO, 'internal void record_kill_stat(')
                                 + section(DIPLO, 'internal void __cdecl hook_exit_confirm('))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', d]
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'exit_credit.c', '-o', d / 'diplo.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, '-I', ENGINE.parent / 'include', '-I', API.parent,
                    HERE / 'exit_credit.cpp', d / 'diplo.o', '-o', d / 'fixture'], check=True)
    subprocess.run([d / 'fixture'], check=True)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--generated', action='store_true')
args = parser.parse_args()
with tempfile.TemporaryDirectory() as folder:
    fixture(Path(folder), args.generated)
