"""Synthetic harness output only. Use OPENEE64 for the host's real override table writer."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(os.environ['OPENEE64']).resolve() / 'tools'))
import override_entry

script = Path(__file__).resolve().parents[1] / 'scripts/test/openee64_trial.py'
private = 'private-fixture-text'
config = '[Mods]\nArt of Conquest = 1\nAge of AI = 1\n[Game]\nMin PTs per Second = 20\nMax PTs per Second = 20\n'
mods = """2 mod folder(s) found
  on   Art of Conquest (unearthed.aoc , simulation)
  on   Age of AI (grille.ageofai 0.1.0, simulation)
Art of Conquest: its native module overrides first (simulation)
Art of Conquest: its native module overrides common (ai)
Art of Conquest: its native module aoc.dylib started
Age of AI: its native module listens for tick_end
Age of AI: its native module overrides common (ai), over the override of Art of Conquest
Age of AI: its native module overrides private-fixture-text (presentation)
Age of AI: its native module ageofai.dylib started
"""
header = 'time_ms,player,phase,difficulty,cheat'
for field in ('stock', 'demand', 'target', 'list'):
    header += ''.join(f',{field}{i}' for i in range(7))
header += (',rm_init,t_farm,t_20s,t_targets,t_assign,t_cleanup,cm_project,cm_t_epoch,cm_t_bcount,'
           'cm_t_milbldg,cm_t_build,cm_t_e817,cm_t_59s,cm_flags74,toggles_ef4,epoch')
when = '2026-01-01 01:23:45'
log = (f'# session {when}\n{header}\n# config: {private}\n# eeaimod loaded: hook targets=ok assign=ok update=ok\n'
       f'# game start: mode=1 name="{private}" game_type=0\n')
for player in (2, 3):
    log += (f"# game ai: P{player} at 0.0 min: the game's computer player is off for it (aoai_enabled=1) "
            "- only the mod's own code plays it\n")
for player in (2, 3):
    log += f'10250,{player},tick' + ',0' * 36 + ',0xfeed' + ',0' * 6 + ',' + '00' * 9 + ',' + '00' * 18 + ',1\n'


def telemetry(n):
    return dict(map=1, ticks=n, game_ms=n * 100, world_players=4, local=1,
                players=[dict(index=i, observer=0, population=5) for i in range(4)])


lobby = [dict(control=i, value=v) for i, v in enumerate(['#0', 'Computer', 'Computer'] + ['Open'] * 5, 30)]
summary = dict(result='PASS', started=when, exercise='ai-game', lobby=lobby, final=telemetry(230), exe=private)
samples = [telemetry(50), telemetry(150)]

with tempfile.TemporaryDirectory(prefix=private) as tmp:
    game, data, out = [Path(tmp) / d for d in ('game', 'data', 'out')]
    for folder, names in [('Mod', ['first', 'common']), ('openee64', ['common', private])]:
        path = game / 'native' / folder
        path.mkdir(parents=True)
        (path / 'EEModOverrides.cpp').write_text(override_entry.module_source(names, darwin=True))
    out.mkdir()
    ai = data / 'Mods/Age of AI/ageofai'
    ai.mkdir(parents=True)
    checks = []

    def run(failed=None, settings=config, messages=mods, activity=log, report=summary, frames=samples):
        (out / 'config.ini').write_text(settings)
        (data / 'Mods/mods.log').write_bytes(messages.replace('\n', '\r\n').encode())
        (ai / 'ageofai_log.csv').write_text(activity)
        (out / 'summary.json').write_text(json.dumps(report))
        (out / 'samples.json').write_text(json.dumps(frames))
        proc = subprocess.run([sys.executable, '-IB', script, '--game', game, '--data', data, '--out', out],
                              text=True, capture_output=True)
        assert not proc.stderr and private not in proc.stdout and '0xfeed' not in proc.stdout
        counts = json.loads(proc.stdout)
        if failed:
            assert proc.returncode == 1 and counts['result'] == 'FAIL' and counts['failed'] == failed, counts
        else:
            assert proc.returncode == 0 and counts == dict(result='PASS', mods=2, pt_rate=20, aoc_overrides=2,
                ai_overrides=2, over_aoc=1, samples=2, ticks_advanced=180, game_ms_advanced=18000,
                active_computers=2, heartbeats=2, min_per_computer=1), counts
        checks.append(failed)

    run()
    run('config', settings=config.replace('Age of AI = 1', 'Age of AI = 0'))
    run('config', settings=config.replace('[Game]', '[Mods]\n' + private))
    run('config', settings=config.replace('Art of Conquest = 1\nAge of AI = 1', 'Age of AI = 1\nArt of Conquest = 1'))
    run('config', settings=config.replace('20', '10', 1))
    for broken in [mods.replace('  on   Age of AI', '  off  Age of AI'), mods.replace('aoc.dylib', 'other'),
                   mods.replace(', over the override of Art of Conquest', ''), mods.replace('first', 'common'),
                   mods.replace('common (ai)', 'common (presentation)', 1),
                   mods.replace('first', 'other'), mods + 'Age of AI: NOT RUNNING, reason\n', mods[:-9],
                   mods.replace('Age of AI: its native module overrides private-fixture-text (presentation)\n', '')]:
        run('module_order_or_overrides', messages=broken)
    run('harness_progress', report=dict(summary, result='FAIL'))
    run('harness_progress', report=dict(summary, lobby=lobby[:2]))
    run('harness_progress', frames=[])
    run('harness_progress', frames=[dict(telemetry(50), local=2)])
    run('harness_progress', frames=[telemetry(230)])
    run('harness_progress', frames=samples[::-1])
    for broken in [log + "# collide: the spaceships' hook FAILED\n", log.replace('tick,0,0,0,0,', 'tick,0,0,1,0,'),
                   log * 2, log[:-4], log.replace('P2', 'P3'), log.replace('10250,3,tick', '10250,3,post_assign'),
                   log.replace('10250,2,tick', '10250,1,tick'), log.replace('10250,2', '50000,2'),
                   log.replace('2026-', '2025-'), log.replace('update=ok', 'update=FAILED')]:
        run('ai_activity', activity=broken)
    (game / 'native/Mod/EEModOverrides.cpp').unlink()
    run('module_order_or_overrides')
print(f'PASS {len(checks)} private trial cases with aggregate-only output')
