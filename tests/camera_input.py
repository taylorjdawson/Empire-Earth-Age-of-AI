"""Compare the selected host's native input and GX paths with the mod's actual adapters offline."""
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
host = Path(os.environ['OPENEE64']).resolve() / 'src'
api = root / 'openee64/api'
camera = (root / 'dll/engine/camera.c').read_text()
quake = (root / 'dll/engine/quake_shake.c').read_text()
display = (api / 'engine_display.cpp').read_text()
ui = (api / 'ui.cpp').read_text()
gx = (host / 'Low-Level Engine/Graphics Engine/DX7 Display Plug-ins/GX/GX.cpp').read_text()
ee = host / 'Empire Earth'
mini = (ee / 'User Interface Thread/EEUIMiniMap.cpp').read_text()


def body(src, start):
    i = src.index(start)
    return src[i:src.index('\n}', i) + 2]


def policy(src, name):
    return re.search(r'^internal [^\n]*\b' + name + r'\([^;\n]*\) \{.*?^}', src, re.S | re.M).group()


# Engine-owned behavior. Do not assume a retail timer or an independent OS mouse hook.
for base in (ee, host / 'Art of Conquest/Empire Earth'):
    update = body((base / 'Actions/EEAScroll.cpp').read_text(), 'bool EEAScroll::Update(')
    assert '!gMouse->mIsFrozen && !EEGrabScrollHoldsGround()' in update
    assert 'GetFullScreen()' in update and 'sEdges.store(' in update and 'PostAction(' not in update
    assert 'this->ShakeCamera(' in (base / 'Calamities/EECCEarthquake.cpp').read_text()
frame = (ee / 'Graphics Thread/EEGraphics.cpp').read_text()
assert frame.index('EEScrollEdges(theElapsed);') < frame.index('EEScrollGrabGround();')
assert 'kCameraNearDistance * kCameraNearDistance)' in (ee / 'Empire Earth/EECameraControl.cpp').read_text()
assert 'gWorld.mCameraControl.GetViewPitch(' in (ee / 'Map/EEMiniMap.cpp').read_text()
assert 'EEModAskCameraFollowEnds(' in (ee / 'User Interface Thread/EEUIFMGStatusButton.cpp').read_text()
assert mini.count('GetMapScale(this->GetForm(),') == 3
assert 'this->CenterCamera();' in body(mini, 'long EEUIMiniMap::MouseMove(')
assert 'gUserInterface->PostAction(theAction);' in body(mini, 'void EEUIMiniMap::CenterCamera(')
assert 'UIAnchor::MapToDesign(' in (host / 'Low-Level Engine/User Interface/UIControl.cpp').read_text()

with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    # The loader supplies typed slots in the real build. Use synthetic continuations here.
    chains = (display[display.index('// over: EECameraGroundZ'):display.index('\n}', display.index('void EEAScroll::Virtual4(')) + 2]
              + '\n' + ui[ui.index('static thread_local bool resizingEditor;'):ui.index('extern "C" void *key_scroll_new')]
              + ui[ui.index('// Native camera events'):ui.index('\n}', ui.index('extern "C" void native_resize_other(')) + 2])
    chains, n = re.subn(r'extern "C" ([^\n]+\(\*sNext_.*?\))\n    __asm__\([^\n]+;', r'extern "C" { \1; }', chains)
    assert n == 13
    (out / 'chains.inc').write_text(chains)
    (out / 'policy.inc').write_text('\n'.join(
        [policy(camera, n) for n in ('scroll_axis', 'scroll_move', 'edge_step', 'camera_ground_z',
                                     'hook_camera_lift_z', 'hook_cursor_ground_z')]
        + [policy(quake, n) for n in ('quake_offset', 'quake_shake_frame')]))
    (out / 'host.inc').write_text('\n'.join([body(mini, 'static void GetMapScale('),
        body(gx, 'GXRESULT GXDirectDraw::CreateVertexBuffer('), body(gx, 'GXRESULT GXVertexBuffer::Lock(')]))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', out, Path(__file__).with_suffix('.cpp'), '-o', out / 'test'], check=True)
    subprocess.run([out / 'test'], check=True)
print('PASS camera, alternate edge timing, UI ownership, native quake fallback, frame wait and GX storage')
