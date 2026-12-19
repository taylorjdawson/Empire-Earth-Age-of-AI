"""Read one private, completed two-computer macOS AoC trial. Print aggregates only."""
import argparse
import configparser
from datetime import datetime
import json
from pathlib import Path
import re
import sys

AOC, AI = 'Art of Conquest', 'Age of AI'
MODS = [AOC, AI]
COMPUTERS = {2, 3}


def require(condition):
    if not condition:
        raise ValueError


def records(path):
    with path.open(encoding='latin1') as stream:
        for line in stream:
            require(line.endswith('\n'))
            yield line.strip()


def config(out, rate):
    ini = configparser.ConfigParser(interpolation=None, delimiters=('=',))
    ini.read_string((out / 'config.ini').read_text(encoding='latin1'))
    require(not ini.defaults())
    require(list(ini['Mods'].items()) == [(name.lower(), '1') for name in MODS])
    require(rate > 0 and all(ini.getint('Game', f'{key} PTs per Second') == rate for key in ('Min', 'Max')))
    return {'mods': len(MODS), 'pt_rate': rate}


def table(game, folder):
    # Compare IR names in kOverrides, without the extra Mach-O underscore.
    text = (game / 'native' / folder / 'EEModOverrides.cpp').read_text()
    names = re.findall(r'\{"([^"]+)", \(void\*\)&EEModOverride\d+, &EEModNext\d+\},', text)
    count, = re.findall(r'EEModOverrides = \{(\d+), kOverrides\};', text)
    require(len(names) == len(set(names)) == int(count) > 0)
    return set(names)


def overrides(game, mods):
    expected = [table(game, folder) for folder in ('Mod', 'openee64')]
    actual, kinds = [set(), set()], {}
    active, started = [], 0
    for line in records(mods / 'mods.log'):
        require('NOT RUNNING' not in line)
        if line.startswith('on '):
            require(not started and not actual[0])
            active.append(re.sub(r'\s+', ' ', line))
        elif ': its native module overrides ' in line:
            name, symbol, kind, over = re.fullmatch(
                r'(.+): its native module overrides (\S+) \((simulation|ai|presentation)\)(.*)', line).groups()
            require(len(active) == 2 and started < 2 and name == MODS[started])
            require(symbol in expected[started] and symbol not in actual[started])
            require(kinds.setdefault(symbol, kind) == kind)
            stacked = started == 1 and symbol in actual[0]
            require(over == (', over the override of ' + AOC if stacked else ''))
            actual[started].add(symbol)
        elif ': its native module ' in line and line.endswith(' started'):
            require(started < 2 and line == MODS[started] + ': its native module ' +
                    ('aoc', 'ageofai')[started] + '.dylib started')
            require(actual[started] == expected[started])
            started += 1
    require(started == 2 and len(active) == 2)
    for line, name, identity in zip(active, MODS, ('unearthed.aoc', 'grille.ageofai')):
        require(re.fullmatch('on ' + re.escape(name + ' (' + identity) + r' [^,]*, simulation\)', line))
    overlap = actual[0] & actual[1]
    require(overlap)
    return {'aoc_overrides': len(actual[0]), 'ai_overrides': len(actual[1]), 'over_aoc': len(overlap)}


def progress(out):
    summary = json.loads((out / 'summary.json').read_bytes())
    require(summary['result'] == 'PASS' and summary['exercise'] == 'ai-game')
    # setup_lobby places one human at control 30 and two computers after it. Player zero is Gaia.
    slots = [(s['control'], s['value']) for s in summary['lobby'] if 30 <= s['control'] < 38]
    require(slots == list(enumerate(['#0', 'Computer', 'Computer'] + ['Open'] * 5, 30)))
    samples = json.loads((out / 'samples.json').read_bytes())
    require(isinstance(samples, list) and samples)
    frames = samples + [summary['final']]
    for frame in frames:
        require((frame['map'], frame['world_players'], frame['local']) == (1, 4, 1))
        require(all(type(frame[k]) is int and frame[k] >= 0 for k in ('ticks', 'game_ms')))
        players = [p for p in frame['players'] if p['index'] in COMPUTERS]
        require(sorted(p['index'] for p in players) == [2, 3] and all(p['observer'] == 0 for p in players))
    for a, b in zip(frames, frames[1:]):
        require(a['ticks'] <= b['ticks'] and a['game_ms'] <= b['game_ms'])
    ticks = frames[-1]['ticks'] - frames[0]['ticks']
    start, end = frames[0]['game_ms'], frames[-1]['game_ms']
    require(ticks > 0 and end > start)
    launched = datetime.strptime(summary['started'], '%Y-%m-%d %H:%M:%S')
    return {'samples': len(samples), 'ticks_advanced': ticks, 'game_ms_advanced': end - start}, (start, end, launched)


# dll/ai/econ_rows.c log_header and log_state. Count only complete heartbeat rows
# after cp_update_own announced taking over each player (dll/eeaimod.c).
HEADER = ('time_ms,player,phase,difficulty,cheat,' +
          ','.join(f'{key}{n}' for key in ('stock', 'demand', 'target', 'list') for n in range(7)) +
          ',rm_init,t_farm,t_20s,t_targets,t_assign,t_cleanup,cm_project,cm_t_epoch,cm_t_bcount,cm_t_milbldg,'
          'cm_t_build,cm_t_e817,cm_t_59s,cm_flags74,toggles_ef4,epoch')


def activity(mods, window):
    rows = records(mods / AI / 'ageofai/ageofai_log.csv')
    session = datetime.strptime(next(rows), '# session %Y-%m-%d %H:%M:%S')
    # Both timestamps are local. The harness starts its timer immediately after spawning the game.
    require(-1 <= (session - window[2]).total_seconds() <= 120)
    require(next(rows) == HEADER)
    owned = set()
    beats = {i: 0 for i in COMPUTERS}
    last = {}
    loaded = playing = False
    for line in rows:
        require(not line.startswith(('# session ', 'time_ms,', '# vanilla_compatible:', '# log: ')))
        require(not line.startswith("# collide: the spaceships' hook FAILED"))
        if line.startswith('# eeaimod loaded:'):
            require(not loaded and line == '# eeaimod loaded: hook targets=ok assign=ok update=ok')
            loaded = True
        elif line.startswith('# game start: mode='):
            require(loaded and not playing)
            playing = True
        elif match := re.fullmatch(r"# game ai: P(\d+) at \d+\.\d min: the game's computer player is off for it "
                                   r"\(aoai_enabled=1\) - only the mod's own code plays it", line):
            player = int(match[1])
            require(playing and player in COMPUTERS and player not in owned)
            owned.add(player)
        elif re.match(r'^\d+,', line):
            fields = line.split(',')
            require(len(fields) == len(HEADER.split(',')))
            require(fields[5:7] == ['0', '0'])
            if fields[2] != 'tick':
                continue
            require(all(re.fullmatch(r'-?\d+', x) for x in fields[:2] + fields[3:39] + fields[40:46] + fields[-1:]))
            require(re.fullmatch(r'(?:0x[0-9a-f]+|\(nil\))', fields[39]))
            require(re.fullmatch('[0-9a-f]{18}', fields[-3]) and re.fullmatch('[0-9a-f]{36}', fields[-2]))
            ms, player = map(int, fields[:2])
            require(player in COMPUTERS and ms > last.get(player, -1))
            last[player] = ms
            if player in owned and window[0] <= ms <= window[1]:
                beats[player] += 1
    require(min(beats.values()) > 0)
    return {'active_computers': len(owned), 'heartbeats': sum(beats.values()), 'min_per_computer': min(beats.values())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('game', 'data', 'out'):
        parser.add_argument('--' + arg, type=Path, required=True)
    parser.add_argument('--pt-rate', type=int, default=20)
    args = parser.parse_args()
    result = {}
    mods = args.data / 'Mods'
    try:
        stage = 'config'
        result.update(config(args.out, args.pt_rate))
        stage = 'module_order_or_overrides'
        result.update(overrides(args.game, mods))
        stage = 'harness_progress'
        counts, window = progress(args.out)
        result.update(counts)
        stage = 'ai_activity'
        result.update(activity(mods, window))
    except (OSError, ValueError, KeyError, TypeError, AttributeError, StopIteration, configparser.Error, RecursionError):
        # Never echo exceptions. They may contain a player's text, path, address or command line.
        print(json.dumps(dict(result, result='FAIL', failed=stage)))
        return 1
    print(json.dumps(dict(result, result='PASS')))
    return 0


if __name__ == '__main__':
    sys.exit(main())
