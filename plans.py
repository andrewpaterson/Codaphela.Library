#!/usr/bin/env python3
"""The plan of plans: every plan in every Codaphela repository, from the status lines at its top.

    python plans.py               The plans being built, not started or parked, and what waits on the user.
    python plans.py -all          Every plan, finished ones too.
    python plans.py -repo HCP65   Only that repository's (may be given more than once).

A plan is a tracked .txt file with a status line in its first 20 lines.  A plan starts with them, before its title:

    Status: <state> <date> — <what is done, or why it stands where it does>
    Next: <the next step to build>                    (optional)
    Waiting on the user: <questions or go-aheads>     (optional; "none" may be written)

The state is one of: in progress, not started, parked, finished, won't do, reference (a record or a set of rulings,
not work).  The date is when the status last changed.  The commit that builds a step updates its plan's status
lines (each repository's CLAUDE.md says so), so this list is as current as the plans are.

A .txt file named like a plan (Plan, Todo, Questions, Tasks, Findings, Review, Handoff in its name) with no status
line is listed at the end, so a new plan isn't missed.  The repositories are repos.py's.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from repos import REPOS, ROOT

STATES = ['in progress', 'not started', 'parked', 'finished', "won't do", 'reference']
OPEN_STATES = ['in progress', 'not started', 'parked']
PLAN_NAME = re.compile(r'Plan|Todo|Questions|Tasks|Findings|Review|Handoff', re.I)
SKIP = re.compile(r'/(Input|Output|Generated|Docs)/|CMakeLists\.txt$', re.I)


def tracked_texts(repo):
    result = subprocess.run(['git', '-C', str(ROOT / repo), 'ls-files', '*.txt'], capture_output=True, text=True)
    return [line for line in result.stdout.splitlines() if line and not SKIP.search('/' + line)]


def read_status(path):
    """The status lines of a plan: a dict of status, next and waiting, or None if it has none."""
    try:
        lines = path.read_text(encoding='utf-8', errors='replace').splitlines()[:20]
    except OSError:
        return None
    found = {}
    for line in lines:
        for key, label in (('status', 'Status:'), ('next', 'Next:'), ('waiting', 'Waiting on the user:')):
            if line.startswith(label) and key not in found:
                found[key] = line[len(label):].strip()
    if 'status' not in found:
        return None
    state = next((s for s in STATES if found['status'].lower().startswith(s)), None)
    found['state'] = state or 'unknown'
    return found


def waits(plan):
    text = plan.get('waiting', '').strip()
    return text and text.lower() not in ('none', 'nothing', '-')


def main():
    if hasattr(sys.stdout, 'reconfigure'):
        #The status lines' dashes, on a console whose code page isn't UTF-8 (Windows).
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    parser = argparse.ArgumentParser(description='The plan of plans.')
    parser.add_argument('-all', action='store_true', help='list finished plans and records too')
    parser.add_argument('-repo', action='append', help='only this repository (repeatable)')
    options = parser.parse_args()

    plans = []
    unmarked = []
    for repo in REPOS:
        if options.repo and repo not in options.repo:
            continue
        if not (ROOT / repo / '.git').exists():
            continue
        for name in tracked_texts(repo):
            status = read_status(ROOT / repo / name)
            if status:
                status['path'] = repo + '/' + name
                plans.append(status)
            elif PLAN_NAME.search(Path(name).name):
                unmarked.append(repo + '/' + name)

    shown = STATES if options.all else OPEN_STATES
    for state in shown + ['unknown']:
        group = [p for p in plans if p['state'] == state]
        if not group:
            continue
        print('%s (%d)' % (state.capitalize(), len(group)))
        for p in group:
            print('  %s' % p['path'])
            print('      %s' % p['status'])
            if p.get('next'):
                print('      Next: %s' % p['next'])
        print()

    waiting = [p for p in plans if waits(p)]
    if waiting:
        print('Waiting on the user (%d)' % len(waiting))
        for p in waiting:
            print('  %s' % p['path'])
            print('      %s' % p['waiting'])
        print()

    if not options.all:
        counts = ', '.join('%d %s' % (len([p for p in plans if p['state'] == s]), s) for s in STATES if s not in OPEN_STATES)
        print('Not listed (-all lists them): %s.' % counts)
    if unmarked:
        print()
        print('Named like a plan, with no status line (%d)' % len(unmarked))
        for path in unmarked:
            print('  ' + path)
    return 0


if __name__ == '__main__':
    sys.exit(main())
