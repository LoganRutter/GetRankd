# Optional file converter. The analysis itself is done in GetRankd.cpp.
import csv
import json
import subprocess
import sys
from pathlib import Path


def read_replay(path):
    if path.suffix.lower() == '.json':
        return json.loads(path.read_text(encoding='utf-8-sig'))
    parser = Path(__file__).resolve().parent / 'rrrocket.exe'
    command = str(parser) if parser.exists() else 'rrrocket'
    result = subprocess.run([command, str(path.resolve())],
                            capture_output=True, text=True, encoding='utf-8', check=True)
    return json.loads(result.stdout)


def convert(paths):
    rows = []
    missing_demos = False
    for number, path in enumerate(paths, 1):
        replay = read_replay(path)
        players = replay['properties']['PlayerStats']
        if not players:
            raise ValueError(f'No player statistics in {path}')
        for p in players:
            name = p['Name']
            if any(c in name for c in ',"\r\n'):
                raise ValueError(f'Unsupported player name in {path}: {name!r}')
            team = {0: 'Blue', 1: 'Orange'}[p['Team']]
            stats = [int(p[k]) for k in ['Score', 'Goals', 'Assists', 'Saves', 'Shots']]
            if 'Demos' not in p:
                missing_demos = True
            rows.append([number, name, team, *stats, int(p.get('Demos', 0))])
    with open('replay_stats.csv', 'w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['match', 'player', 'team', 'score', 'goals', 'assists', 'saves', 'shots', 'demos'])
        writer.writerows(rows)
    print(f'Created replay_stats.csv from {len(paths)} matches.')
    if missing_demos:
        print('Warning: Missing demolition counts were set to zero; ratings may be understated.')


if __name__ == '__main__':
    try:
        if len(sys.argv) < 2:
            raise ValueError('Usage: python import_replays.py game1.replay game2.replay (or JSON files)')
        paths = [Path(arg) for arg in sys.argv[1:]]
        if len(set(p.resolve() for p in paths)) != len(paths):
            raise ValueError('The same file was selected more than once.')
        convert(paths)
    except (OSError, ValueError, KeyError, TypeError, subprocess.SubprocessError) as e:
        print('Import failed:', e, file=sys.stderr)
        sys.exit(1)
