"""Run after native generation. The fixture borrows stock Play and mixer bodies from the selected engine."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
engine = Path(os.environ['OPENEE64']).resolve()
sound = (api / 'engine_sound.cpp').read_text()
display = (api / 'engine_display.cpp').read_text()
policy = (root / 'dll/engine/sound.c').read_text()
host = engine / 'src/Low-Level Engine/Sound Engine'
mix = (host / 'Mixer/Mixer.cpp').read_text()
manager = (host / 'SESoundManager.cpp').read_text()
graphics = (engine / 'src/Empire Earth/Graphics Thread/EEGraphics.cpp').read_text()
save = graphics[graphics.index('void EEGraphics::SaveScreenShot('):graphics.index('void EEGraphics::RenderTo(')]
assert save.index('this->RenderTo(inCapture);') < save.index('inCapture->mSurface->Save') < save.index('mCaptureComplete->Set()')
render = graphics[graphics.index('void EEGraphics::RenderTo('):]
assert render.index('gOrthographicView = true;') < render.index('gOrthographicView = theSavedB5308E2;') < render.index(
    'gWorld.mCameraControl.SetZoom(theZoom);') < render.index('gWorld.mCameraControl.Update(0.0f);', render.index('SetZoom(theZoom)'))


def body(src, start):
    pos = src.rindex(start)
    return src[pos:src.index('\n}', pos) + 2]


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    # Replace only the loader's imported slots. Keep all signatures and policy code.
    chain = (sound[sound.index('// over: SEConductor'):sound.index('extern "C" ee_sound_mgr *sound_manager')]
             + sound[sound.index('struct FolderSearch;'):sound.index('extern "C" void sound_at(')]
             + sound[sound.index('// The manager and mixer may run'):]
             + display[display.index('// over: EEGetCameraRange'):display.index('// Render collection.')])
    chain, slots = re.subn(r'extern "C" ([^\n]+\(\*sNext_.*?\))\n    __asm__\([^\n]+;', r'extern "C" { \1; }', chain)
    assert slots == 9
    (out / 'chain.inc').write_text(chain)
    (out / 'diagnostics.inc').write_text(policy[policy.index('#define SND_IDS'):policy.index('#else\ninternal uint32_t __thiscall hook_snd_play')]
                                         + '#endif\n')
    stock = [body(manager, 'unsigned long SESoundManager::Play(').replace('::Play(', '::StockPlay('),
             mix[mix.index('enum {'):mix.index('};') + 2]]
    for name in ('SPIMIsChannelBusyPlaying', 'SPIMPlayChannel', 'SPIMSetSampleVolume'):
        stock.append(body(mix, 'extern "C" long ' + name + '('))
    (out / 'stock.inc').write_text('\n'.join(stock))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', root / 'dll', '-I', engine / 'include', '-I', out,
                    Path(__file__).with_suffix('.cpp'), '-o', out / 'test'], check=True)
    subprocess.run([out / 'test'], check=True)
print('PASS stock sound dispatch, reference ownership, diagnostics and scoped screenshot range')
