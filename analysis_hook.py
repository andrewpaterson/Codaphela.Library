#!/usr/bin/env python3
"""The Analyse command's findings on each commit's lines, found in the background (ExistingFacilitiesPlan.txt step 5).

    python analysis_hook.py install        Write the post-commit hook into each repository below, or add its two lines
                                           to the end of the one a repository has (Git LFS's).
    python analysis_hook.py uninstall      Take those lines out again (and the hook, if it was only this one's).
    python analysis_hook.py status         Each repository's runs: waiting, running, or what they found.
    python analysis_hook.py show [<commit>]  Print a run's findings (the latest finished one by default).

The hook (post-commit) runs `analysis_hook.py commit <repository>`, which starts the run of the commit in the background
and returns at once, saying where its findings will be, and what each run of that repository finished since the last
commit found.  The run is `hcp65index -analyse -changed <commit>~1..<commit>` over the repository's SOLUTIONS, its diff
read in the committing repository.  For most they are the IDE's and LogiCim's, which take in CommonLibraries' libraries
and HCP65's assembler and compiler: about six minutes and 8 GB, however small the commit, as the unused and duplicate
checks need the whole solution.  SFT65's are its own, the emulator's and its programs': about a minute and a half.  So
runs go one at a time on the machine (a lock in ../build/Analysis), and a run that gets the lock takes the other commits
of its repository waiting for it with it, as one range: a burst of commits is one run.  The files analysed are the
working tree's, so a line another session has since changed may be out by a few.

Findings go to <repository>/.git/analysis/<commit>.txt (<commit>.part while running, <commit>.waiting before), the
last KEEP of them kept.  Read them and answer them before the next commit: change the code, or keep a finding out
with //noinspection <Check>: <reason> on the line above it.  ANALYSIS_HOOK=0 in the environment skips the run (a
series of mechanical commits, a rebase); a commit made during a rebase or merge is skipped anyway.
"""

import argparse
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent  # The folder the repositories are checked out in.
SHARED_SOLUTIONS = ('HCP65-IDE/HCP65IDE/HCP65IDE.sln', 'LogiCim/LogiCim/LogiCim.sln')
SOLUTIONS = {  # Those each repository's commits are analysed in.
    'CommonLibraries': SHARED_SOLUTIONS,
    'HCP65': SHARED_SOLUTIONS,
    'HCP65-IDE': SHARED_SOLUTIONS,
    'LogiCim': SHARED_SOLUTIONS,
    'SFT65': ('SFT65/SFT-Emulator/SFTEmulator.sln', 'SFT65/Sprites/SFTSprites.sln'),
}
REPOSITORIES = [name for name in SOLUTIONS if (ROOT / name / '.git').exists()]
WORK = ROOT / 'build' / 'Analysis'  # The lock and the private copy of hcp65index.
KEEP = 20
MARK = '# Written by CommonLibraries/analysis_hook.py.'
WINDOWS = sys.platform == 'win32'


def git(repository, *arguments):
    """git's output in the repository, stripped; None if it fails."""
    result = subprocess.run(['git', '-C', str(repository)] + list(arguments), capture_output=True, text=True)
    return result.stdout.strip() if result.returncode == 0 else None


def results_folder(repository):
    folder = Path(git(repository, 'rev-parse', '--absolute-git-dir')) / 'analysis'
    folder.mkdir(exist_ok=True)
    return folder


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
    """A finished run's 'On the changed lines' line, or its error."""
    for line in path.read_text(errors='replace').splitlines():
        if line.startswith('On the changed lines:') or line.startswith('hcp65index: error') or line.startswith('Run failed'):
            return line.replace(', shown above.', '.')
        if line.startswith('Taken with the run of '):
            return line.split(':')[0]
    return 'no findings line (see the file)'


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
    (folder / (hash + '.waiting')).write_text('%s\n' % time.time())
    options = {'stdin': subprocess.DEVNULL, 'stdout': subprocess.DEVNULL, 'stderr': subprocess.DEVNULL, 'close_fds': True}
    if WINDOWS:
        options['creationflags'] = subprocess.DETACHED_PROCESS | subprocess.CREATE_NEW_PROCESS_GROUP | subprocess.CREATE_NO_WINDOW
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
        waiting = [path.stem for path in folder.glob('*.waiting')]
        times = {hash: int(git(repository, 'show', '-s', '--format=%ct', hash) or 0) for hash in waiting}
        waiting.sort(key=lambda hash: times[hash])
        first, last = waiting[0], waiting[-1]
        part = folder / (last + '.part')
        for hash in waiting:
            (folder / (hash + '.waiting')).unlink()
        for hash in waiting[:-1]:
            (folder / (hash + '.txt')).write_text('Taken with the run of %s: %s\n' % (last, folder / (last + '.txt')))
        program = WORK / hcp65index().name
        shutil.copy2(hcp65index(), program)  # A copy, so that hcp65index can be built while it runs.
        command = [str(program), '-analyse', '-root', str(ROOT), '-repository', str(repository),
                   '-changed', '%s~1..%s' % (first, last)] + [str(ROOT / solution) for solution in SOLUTIONS[repository.name]]
        start = time.time()
        with open(part, 'w') as output:
            output.write('Commits: %s\n' % ', '.join('%s %s' % (hash[:9], git(repository, 'show', '-s', '--format=%s', hash)) for hash in waiting))
            output.write('Command: %s\n\n' % ' '.join(command))
            output.flush()
            result = subprocess.run(command, cwd=str(ROOT), stdout=output, stderr=subprocess.STDOUT)
            output.write('\n%s: exit code %d, %.0f s\n' % ('Done' if result.returncode == 0 else 'Run failed', result.returncode, time.time() - start))
        part.replace(folder / (last + '.txt'))
    for path in finished(folder)[KEEP:]:
        path.unlink()


def status(arguments):
    for name in REPOSITORIES:
        folder = results_folder(ROOT / name)
        rows = ['    %s waiting' % path.stem[:9] for path in folder.glob('*.waiting')]
        rows += ['    %s running' % path.stem[:9] for path in folder.glob('*.part')]
        rows += ['    %s %s' % (path.stem[:9], summary_line(path)) for path in finished(folder)[:5]]
        print('%s:' % name)
        print('\n'.join(rows) if rows else '    no runs')


def show(arguments):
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
    command = commands.add_parser('commit')  # The hook's.
    command.add_argument('repository')
    command.set_defaults(function=commit)
    command = commands.add_parser('run')  # The background run's.
    command.add_argument('repository')
    command.add_argument('commit')
    command.set_defaults(function=run)
    arguments = parser.parse_args()
    arguments.function(arguments)


if __name__ == '__main__':
    main()
