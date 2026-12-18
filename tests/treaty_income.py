"""After generation, run python -IB tests/treaty_income.py with OPENEE64 set to the matching host."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
HERE = ROOT / 'tests'


def section(path, start, stop):
    source = path.read_text(encoding='latin-1')
    i = source.index(start)
    return source[i:source.index(stop, i)]


with tempfile.TemporaryDirectory() as folder:
    d = Path(folder)
    (d / 'treaty.inc').write_text(section(ROOT / 'dll/ai/treaty.c', '#define SHARE_STEP ', 'internal void talk_note_for'))
    (d / 'adapters.inc').write_text(section(ROOT / 'openee64/api/player.cpp', '// over: EEPlayer::AddGatheredResource',
                                           '// over: EEComputerPlayer::Pay'))
    (d / 'host.inc').write_text(section(ENGINE / 'src/Empire Earth/Player/EEPlayer.cpp',
                                        'void EEPlayer::AddGatheredResource(', '// FUNCTION: EXE 0x56b08a'))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', d]
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'treaty_income.c', '-o', d / 'share.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, '-I', ENGINE / 'include', '-I', ROOT / 'openee64',
                    HERE / 'treaty_income.cpp', d / 'share.o', '-o', d / 'fixture'], check=True)
    subprocess.run([d / 'fixture'], check=True)
