#!/usr/bin/env python3
"""The Analyse command's findings on each commit's lines, found in the background (ExistingFacilitiesPlan.txt step 5).

    python analysis_hook.py install        Write the post-commit hook into each repository below, or add its two lines
                                           to the end of the one a repository has (Git LFS's).
    python analysis_hook.py uninstall      Take those lines out again (and the hook, if it was only this one's).
    python analysis_hook.py status         Each repository's runs: waiting, running, or what they found.
    python analysis_hook.py show [<commit>]  Print a run's findings (the latest finished one by default; "all" for the
                                           latest whole run's).
    python analysis_hook.py all [<text>...]  A whole run, by hand now and then: every finding, not only a commit's
                                           lines, over every solution of every repository (or those whose path has
                                           one of the texts in it).  Waits for the hook's runs, and they for it.

On Windows every run, a commit's or a whole one, reads the PC's solutions in MSVC's configuration (HOST_OPTIONS).

The hook (post-commit) runs `analysis_hook.py commit <repository>`, which starts the run of the commit in the background
and returns at once, saying where its findings will be, and what each run of that repository finished since the last
commit found.  The run is `hcp65index -analyse -changed <commit>~1..<commit>` over solutions that have the files the
commit changed, its diff read in the committing repository.  They are the repository's SOLUTIONS if those have any of
the files, and the smallest others that have the rest (choose_solutions).  Most repositories' SOLUTIONS are the IDE's
and LogiCim's, which take in most of CommonLibraries' libraries and HCP65's assembler and compiler: about eight minutes
and 8 GB, however small the commit, as the unused and duplicate checks need the whole solution.  A commit that changes
no C++ has no run, but is told of the checks it turns off or sets for review (a `.inspections` file's lines).  Runs go one at a time on the machine (a lock in ../CodeAnalysis), and a run that gets the lock
takes the other commits of its repository waiting for it with it, as one range: a burst of commits is one run.  The
files analysed are the working tree's, so a line another session has since changed may be out by a few.

A run says which of the changed files it didn't analyse (in no solution it read, or a unit that didn't parse), as no
findings on those means nothing, and `status` and the next commit say how many.

Findings go to <repository>/.git/analysis/<commit>.txt (<commit>.part while running, <commit>.waiting before), the
last KEEP of them kept.  A run that stops on an error says so there ("Run failed"), as nothing else would.  Read them
and answer them before the next commit: change the code, or keep a finding out with //noinspection <Check>: <reason> on
the line above it.  ANALYSIS_HOOK=0 in the environment skips the run (a series of mechanical commits, a rebase); a
commit made during a rebase or merge is skipped anyway.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import time
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent  # The folder the repositories are checked out in.
SHARED_SOLUTIONS = ('HCP65-IDE/HCP65IDE/HCP65IDE.sln', 'LogiCim/LogiCim/LogiCim.sln')
SOLUTIONS = {  # Those each repository's commits are analysed in, if they have any of the files changed.
    'CommonLibraries': SHARED_SOLUTIONS,
    'HCP65': SHARED_SOLUTIONS,
    'HCP65-IDE': SHARED_SOLUTIONS,
    'LogiCim': SHARED_SOLUTIONS,
    'SFT65': ('SFT65/SFT-Emulator/SFTEmulator.sln', 'SFT65/Sprites/SFTSprites.sln'),
}
REPOSITORIES = [name for name in SOLUTIONS if (ROOT / name / '.git').exists()]
EVERY_REPOSITORY = ('CommonLibraries', 'HCP65', 'HCP65-IDE', 'LogiCim', 'HCP65-Sculpt', 'SFT65', 'SiberCity', 'StarControlRedux',
                    'IntoOblivionX')  # Whose solutions are looked in.
NOT_OURS = ('/Input/', '/Templates/', '/CMake/Tests/')  # Test data, and what a new project starts from.
CPP = ('.c', '.cc', '.cpp', '.h', '.hpp', '.inl')
GIT_OWN = ('GIT_DIR', 'GIT_WORK_TREE', 'GIT_INDEX_FILE', 'GIT_PREFIX', 'GIT_COMMON_DIR', 'GIT_OBJECT_DIRECTORY',
           'GIT_ALTERNATE_OBJECT_DIRECTORIES', 'GIT_NAMESPACE')  # What git sets for a hook: not for the gits run from here.
MOST_ADDED = 4  # Solutions added to the usual ones for one run; a file in none read is said to be not analysed.
# Units that don't parse in a run worth a warning: a Linux configuration has 8 of Windows' own, and MSVC's 3 of X11's.
MANY_UNPARSED = 50
WORK = ROOT / 'CodeAnalysis'  # The lock, the private copy of hcp65index and the whole runs.
WHOLE_RUNS = WORK / 'WholeRuns'
KEEP = 20
KEEP_WHOLE = 5
MARK = '# Written by CommonLibraries/analysis_hook.py.'
WINDOWS = sys.platform == 'win32'
# Every run's: each solution is read in its first configuration, for the PC's Linux's, which leaves out Windows' code.
HOST_OPTIONS = ['-hostconfig', 'Debug|MSVC-x64'] if WINDOWS else []


def leave_git_environment():
    """Takes git's own variables out of the environment.

    A hook runs with the commit's: GIT_INDEX_FILE names the index it was made from, which for git commit -- <paths> is a
    temporary one, gone when the commit ends.  Left in, every git started from here (and from hcp65index) reads the
    other repositories through that index, or through none: a background run found no solution in any of them.
    """
    for name in GIT_OWN:
        os.environ.pop(name, None)


def git(repository, *arguments):
    """git's output in the repository, stripped; None if it fails."""
    result = subprocess.run(['git', '-C', str(repository)] + list(arguments), capture_output=True, text=True)
    return result.stdout.strip() if result.returncode == 0 else None


def results_folder(repository):
    folder = Path(git(repository, 'rev-parse', '--absolute-git-dir')) / 'analysis'
    folder.mkdir(exist_ok=True)
    return folder


def file_key(path):
    """A file's full path as it is compared: Visual Studio's paths differ in case and slashes."""
    return os.path.normpath(str(path)).replace('\\', '/').lower()


def every_solution():
    """The repositories' own solutions, relative to ROOT: those git tracks, but test data."""
    solutions = []
    for name in EVERY_REPOSITORY:
        if (ROOT / name / '.git').exists():
            files = ['%s/%s' % (name, line) for line in (git(ROOT / name, 'ls-files', '*.sln') or '').splitlines()]
            solutions += [path for path in files if not any(part in path for part in NOT_OURS) and (ROOT / path).exists()]
    return solutions


def project_files(project, read={}):
    """The keys of the C++ files a .vcxproj lists (each read once)."""
    key = file_key(project)
    if key not in read:
        text = Path(project).read_text(encoding='utf-8-sig', errors='replace') if Path(project).exists() else ''
        names = [name.replace('\\', '/') for name in re.findall(r'<(?:ClCompile|ClInclude|None) Include="([^"]+)"', text)]
        read[key] = {file_key(Path(project).parent / name) for name in names if name.lower().endswith(CPP)}
    return read[key]


def solution_files(solution):
    """The keys of the C++ files a solution's projects list."""
    path = ROOT / solution
    files = set()
    if path.exists():
        for name in re.findall(r'"([^"]+\.vcxproj)"', path.read_text(encoding='utf-8-sig', errors='replace')):
            files |= project_files(path.parent / name.replace('\\', '/'))
    return files


def changed_files(repository, first, last):
    """The C++ files the commits from first to last add or change, relative to ROOT."""
    names = git(repository, '-c', 'core.quotePath=false', 'diff', '--name-only', '--no-renames', '--diff-filter=d', first + '~1', last) or ''
    return ['%s/%s' % (repository.name, name) for name in names.splitlines()
            if name.lower().endswith(CPP) and not any(part in '/' + name for part in NOT_OURS)]


def oldest_first(repository, hashes):
    """The commits, each after those it was made from: by their times, two made in the same second could change places."""
    order = (git(repository, 'rev-list', '--topo-order', '--reverse', *hashes) or '').splitlines() if hashes else []
    places = {hash: place for place, hash in enumerate(order)}
    return sorted(hashes, key=lambda hash: places.get(hash, -1))


def checks_set(repository, first, last, state):
    """The checks the .inspections lines the commits from first to last add set to state (off, review), each with its file."""
    diff = git(repository, '-c', 'core.quotePath=false', 'diff', '--unified=0', '--no-renames', '--no-ext-diff', '--no-color',
               '--src-prefix=a/', '--dst-prefix=b/', first + '~1', last, '--', '.inspections', '**/.inspections') or ''
    checks = []
    name = ''
    for line in diff.splitlines():
        found = re.match(r'\+[ \t]*([^\s#]+)[ \t]+%s[ \t]*(#|$)' % state, line)
        if line.startswith('+++ b/'):
            name = line[len('+++ b/'):]
        elif found:
            checks.append('%s (%s)' % (found.group(1), name))
    return checks


def choose_solutions(usual, changed):
    """The solutions a run of the changed files reads, and the changed files in none of them.

    The usual ones, if they have any of the files (all of them, as what one doesn't use another may); then, while files
    are left, the solution with the most of them, of those with as many the smallest: a library's own test suite.
    """
    left = {file_key(ROOT / name): name for name in changed}
    chosen = []
    usual_files = set().union(*(solution_files(solution) for solution in usual))
    if usual_files & left.keys():
        chosen = list(usual)
        left = {key: name for key, name in left.items() if key not in usual_files}
    if left:
        others = {solution: solution_files(solution) for solution in every_solution() if solution not in chosen}
        for _ in range(MOST_ADDED):
            best = min(others, key=lambda solution: (-len(others[solution] & left.keys()), len(others[solution]), solution), default=None)
            if best is None or not others[best] & left.keys():
                break
            chosen.append(best)
            files = others.pop(best)
            left = {key: name for key, name in left.items() if key not in files}
    return chosen, sorted(left.values())


def unparsed_units(text):
    """The units a run's output lists as not parsed, relative to ROOT."""
    units = []
    listed = False
    for line in text.splitlines():
        if line.startswith("Not analysed, units that didn't parse:"):
            listed = True
        elif listed and line.startswith('  '):
            units.append(line.strip().replace('\\', '/'))
        elif listed:
            break
    return units


def coverage_lines(changed, missing, unparsed):
    """What a run says of the changed files it didn't analyse, first the line summary_line repeats; none if it did all."""
    keys = {unit.lower() for unit in unparsed}
    broken = [name for name in changed if name.lower() in keys]
    lines = []
    if missing or broken:
        lines.append('Changed files not analysed: %d of %d.' % (len(missing) + len(broken), len(changed)))
        lines += ['  %s (in no solution this run read)' % name for name in missing]
        lines += ["  %s (didn't parse)" % name for name in broken]
    if len(unparsed) >= MANY_UNPARSED:
        lines.append("Warning: %d units didn't parse, so findings are missing." % len(unparsed))
    return lines


class Counts:
    """The counts hcp65index compares a run with, kept beside its first solution: a run over other solutions than the
    usual ones has its own (kept, a file, if it is one to compare with), and leaves the usual ones' as they were."""

    def __init__(self, solution, kept=None):
        self.path = (ROOT / solution).with_suffix('.analysis')
        self.kept = kept

    def __enter__(self):
        self.before = self.path.read_bytes() if self.path.exists() else None
        if self.kept and self.kept.exists():
            self.path.write_bytes(self.kept.read_bytes())
        elif self.path.exists():
            self.path.unlink()

    def __exit__(self, *exception):
        if self.kept and self.path.exists():
            self.kept.write_bytes(self.path.read_bytes())
        if self.before is not None:
            self.path.write_bytes(self.before)
        elif self.path.exists():
            self.path.unlink()


def hcp65index():
    """Where the built hcp65index is."""
    if WINDOWS:
        return ROOT / 'HCP65-IDE' / 'HCP65IDE' / 'x64' / 'Release' / 'hcp65index.exe'
    return ROOT / 'build' / 'HCP65IDERelease' / 'hcp65index'


def hook_path(name):
    return Path(git(ROOT / name, 'rev-parse', '--absolute-git-dir')) / 'hooks' / 'post-commit'


def without_mine(text):
    """A hook's lines without the two this file wrote (MARK and the line after it)."""
    lines = text.split('\n')
    if MARK in lines:
        i = lines.index(MARK)
        del lines[i:i + 2]
    return '\n'.join(lines)


def install(arguments):
    """The hook, or two lines added to the end of one a repository has (Git LFS's in some)."""
    line = '"%s" "%s" commit "$(git rev-parse --show-toplevel)" || true' % (Path(sys.executable).as_posix(), Path(__file__).resolve().as_posix())
    for name in REPOSITORIES:
        hook = hook_path(name)
        text = without_mine(hook.read_bytes().decode()) if hook.exists() else '#!/bin/sh\n'
        hook.write_bytes(('%s\n%s\n%s\n' % (text.rstrip('\n'), MARK, line)).encode())
        hook.chmod(0o755)
        print('%s: %s' % (name, hook))


def uninstall(arguments):
    for name in REPOSITORIES:
        hook = hook_path(name)
        if hook.exists() and MARK in hook.read_bytes().decode():
            text = without_mine(hook.read_bytes().decode())
            if text.strip() == '#!/bin/sh':
                hook.unlink()
            else:
                hook.write_bytes((text.rstrip('\n') + '\n').encode())
            print('%s: taken out of %s' % (name, hook))


def summary_line(path):
    """A finished run's 'On the changed lines' line, or its error, what it says it didn't analyse, and the checks turned off or set for review."""
    summary = None
    notes = []
    for line in path.read_text(errors='replace').splitlines():
        if line.startswith('Taken with the run of '):
            return line.split(':')[0]
        if line.startswith(('Changed files not analysed:', 'Warning: ', 'This change turns off: ', 'This change sets for review: ')):
            notes.append(line)
        elif summary is None and line.startswith(('On the changed lines:', 'hcp65index: error', 'Run failed', 'Not run:')):
            summary = line.replace(', shown above.', '.')
    return ' '.join([summary or 'no findings line (see the file)'] + notes)


def finished(folder):
    """The folder's finished runs, newest first."""
    return sorted(folder.glob('*.txt'), key=lambda path: path.stat().st_mtime, reverse=True)


def report_finished(folder):
    """Each run finished since the last commit's report, printed once (reported.list names those printed)."""
    reported = folder / 'reported.list'
    printed = set(reported.read_text().split()) if reported.exists() else set()
    done = [path for path in reversed(finished(folder)) if path.stem not in printed]
    for path in done:
        line = summary_line(path)
        if not line.startswith('Taken with'):
            print('analysis_hook: the run of %s finished: %s' % (path.stem[:9], line))
            print('    %s' % path)
    kept = {path.stem for path in finished(folder)}
    reported.write_text(''.join('%s\n' % stem for stem in sorted((printed & kept) | {path.stem for path in done})))


def commit(arguments):
    repository = Path(arguments.repository)
    folder = results_folder(repository)
    report_finished(folder)
    if os.environ.get('ANALYSIS_HOOK') == '0':
        print('analysis_hook: ANALYSIS_HOOK=0: no run of this commit.')
        return
    gitdir = Path(git(repository, 'rev-parse', '--absolute-git-dir'))
    if any((gitdir / name).exists() for name in ('rebase-merge', 'rebase-apply', 'MERGE_HEAD', 'CHERRY_PICK_HEAD')):
        return
    hash = git(repository, 'rev-parse', 'HEAD')
    if git(repository, 'rev-parse', '--verify', '--quiet', hash + '~1') is None:
        return  # A first commit: nothing to diff against.
    if not changed_files(repository, hash, hash):
        print('analysis_hook: %s changes no C++: no run.' % hash[:9])
        for state, does in (('off', 'turns off'), ('review', 'sets for review')):
            checks = checks_set(repository, hash, hash, state)
            if checks:
                print('    This change %s: %s.' % (does, ', '.join(checks)))
        return
    (folder / (hash + '.waiting')).write_text('%s\n' % time.time())
    options = {'stdin': subprocess.DEVNULL, 'stdout': subprocess.DEVNULL, 'stderr': subprocess.DEVNULL, 'close_fds': True}
    if WINDOWS:
        # A console with no window, which every git and hcp65index the run starts shares.  Not DETACHED_PROCESS: Windows
        # ignores CREATE_NO_WINDOW beside it, and with no console to share each of them opens a terminal of its own.
        options['creationflags'] = subprocess.CREATE_NEW_PROCESS_GROUP | subprocess.CREATE_NO_WINDOW
    else:
        options['start_new_session'] = True
    subprocess.Popen([sys.executable, str(Path(__file__).resolve()), 'run', str(repository), hash], **options)
    print('analysis_hook: the Analyse run of %s starts in the background, after any run before it;' % hash[:9])
    print('    its findings: %s' % (folder / (hash + '.txt')))


class Lock:
    """The machine's one run at a time: an exclusive lock on WORK/run.lock, waited for."""

    def __enter__(self):
        WORK.mkdir(parents=True, exist_ok=True)
        self.file = open(WORK / 'run.lock', 'a+')
        while True:
            try:
                if WINDOWS:
                    import msvcrt
                    self.file.seek(0)
                    msvcrt.locking(self.file.fileno(), msvcrt.LK_NBLCK, 1)
                else:
                    import fcntl
                    fcntl.flock(self.file.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
                return self
            except OSError:
                time.sleep(5)

    def __exit__(self, *exception):
        if WINDOWS:
            import msvcrt
            self.file.seek(0)
            msvcrt.locking(self.file.fileno(), msvcrt.LK_UNLCK, 1)
        self.file.close()


def run(arguments):
    repository = Path(arguments.repository)
    folder = results_folder(repository)
    mine = folder / (arguments.commit + '.waiting')
    with Lock():
        if not mine.exists():
            return  # Another run took this commit with it.
        waiting = oldest_first(repository, [path.stem for path in folder.glob('*.waiting')])
        first, last = waiting[0], waiting[-1]
        part = folder / (last + '.part')
        for hash in waiting:
            (folder / (hash + '.waiting')).unlink()
        for hash in waiting[:-1]:
            (folder / (hash + '.txt')).write_text('Taken with the run of %s: %s\n' % (last, folder / (last + '.txt')))
        commits = 'Commits: %s\n' % ', '.join('%s %s' % (hash[:9], git(repository, 'show', '-s', '--format=%s', hash)) for hash in waiting)
        try:
            usual = list(SOLUTIONS[repository.name])
            changed = changed_files(repository, first, last)
            solutions, missing = choose_solutions(usual, changed)
            options = HOST_OPTIONS + ['-repository', str(repository), '-changed', '%s~1..%s' % (first, last)]
            if not solutions:
                part.write_text('%s\nNot run: no solution has the files changed.\n%s\n' % (commits, '\n'.join(coverage_lines(changed, missing, []))))
            elif solutions == usual:
                analyse(part, commits, options, solutions, changed, missing)
            else:
                with Counts(solutions[0]):
                    analyse(part, commits, options, solutions, changed, missing)
        except Exception as error:
            # Its own output goes nowhere (commit), so what stopped it is kept with the findings.
            with open(part, 'a') as output:
                output.write('%s\nRun failed: %s: %s\n\n%s' % (commits, type(error).__name__, error, traceback.format_exc()))
        part.replace(folder / (last + '.txt'))
    for path in finished(folder)[KEEP:]:
        path.unlink()


def analyse(part, heading, options, solutions, changed, missing):
    """hcp65index's run over the solutions, into the file part; its exit code.  Called with the lock held."""
    program = WORK / hcp65index().name
    # A copy, so that hcp65index can be built while it runs.  Renamed into place, not written over the last one, which
    # Linux refuses while anything runs that ("Text file busy").
    new = program.with_name(program.name + '.new')
    shutil.copy2(hcp65index(), new)
    new.replace(program)
    command = [str(program), '-analyse', '-root', str(ROOT)] + options + [str(ROOT / solution) for solution in solutions]
    start = time.time()
    with open(part, 'w') as output:
        output.write('%sCommand: %s\n\n' % (heading, ' '.join(command)))
        output.flush()
        result = subprocess.run(command, cwd=str(ROOT), stdout=output, stderr=subprocess.STDOUT)
        lines = coverage_lines(changed, missing, unparsed_units(part.read_text(errors='replace')))
        output.write('\n%s' % ''.join(line + '\n' for line in lines))
        output.write('%s: exit code %d, %.0f s\n' % ('Done' if result.returncode == 0 else 'Run failed', result.returncode, time.time() - start))
    return result.returncode


def whole_runs():
    return finished(WHOLE_RUNS)


def whole_summary(path):
    """A whole run's 'Analysed' line, or its error, and its warning if it has one."""
    starts = ('Analysed ', 'hcp65index: error', 'Run failed', 'Warning: ')
    return ' '.join(line for line in path.read_text(errors='replace').splitlines() if line.startswith(starts)) or 'no summary (see the file)'


def whole(arguments):
    solutions = [path for path in every_solution() if not arguments.text or any(text.lower() in path.lower() for text in arguments.text)]
    if not solutions:
        sys.exit('analysis_hook: no solution has %s in its path.' % ' or '.join(arguments.text))
    folder = WHOLE_RUNS
    print('analysis_hook: a whole run over %d solutions, after any run before it.' % len(solutions), flush=True)
    with Lock():
        folder.mkdir(parents=True, exist_ok=True)  # Here, as a wait can be long enough for it to be deleted.
        name = time.strftime('%Y-%m-%d-%H%M%S')
        part = folder / (name + '.part')
        with Counts(solutions[0], None if arguments.text else folder / 'Whole.analysis'):  # Compared with the last over everything.
            code = analyse(part, 'Whole run of %d solutions\n' % len(solutions), HOST_OPTIONS, solutions, [], [])
        path = folder / (name + '.txt')
        part.replace(path)
    for old in whole_runs()[KEEP_WHOLE:]:
        old.unlink()
    print(whole_summary(path))
    print('    %s' % path)
    sys.exit(code)


def status(arguments):
    for name in REPOSITORIES:
        folder = results_folder(ROOT / name)
        rows = ['    %s waiting' % path.stem[:9] for path in folder.glob('*.waiting')]
        rows += ['    %s running' % path.stem[:9] for path in folder.glob('*.part')]
        rows += ['    %s %s' % (path.stem[:9], summary_line(path)) for path in finished(folder)[:5]]
        print('%s:' % name)
        print('\n'.join(rows) if rows else '    no runs')
    print('Whole runs:')
    rows = ['    %s running' % path.stem for path in WHOLE_RUNS.glob('*.part')]
    rows += ['    %s %s' % (path.stem, whole_summary(path)) for path in whole_runs()]
    print('\n'.join(rows) if rows else '    none (analysis_hook.py all)')


def show(arguments):
    if arguments.commit == 'all':
        for path in whole_runs()[:1]:
            print('== %s' % path)
            print(path.read_text(errors='replace'))
        return
    for name in REPOSITORIES:
        folder = results_folder(ROOT / name)
        paths = [path for path in finished(folder) if path.stem.startswith(arguments.commit)] if arguments.commit else finished(folder)[:1]
        for path in paths:
            print('== %s' % path)
            print(path.read_text(errors='replace'))
            if not arguments.commit:
                break


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('install').set_defaults(function=install)
    commands.add_parser('uninstall').set_defaults(function=uninstall)
    commands.add_parser('status').set_defaults(function=status)
    command = commands.add_parser('show')
    command.add_argument('commit', nargs='?')
    command.set_defaults(function=show)
    command = commands.add_parser('all')
    command.add_argument('text', nargs='*')
    command.set_defaults(function=whole)
    command = commands.add_parser('commit')  # The hook's.
    command.add_argument('repository')
    command.set_defaults(function=commit)
    command = commands.add_parser('run')  # The background run's.
    command.add_argument('repository')
    command.add_argument('commit')
    command.set_defaults(function=run)
    arguments = parser.parse_args()
    leave_git_environment()
    arguments.function(arguments)


if __name__ == '__main__':
    main()
