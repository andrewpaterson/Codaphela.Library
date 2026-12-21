#!/usr/bin/env python3
"""Check the filters (the Solution Explorer tree) of every Visual Studio project in the Codaphela repositories.

    python filters.py                 Report every defect; exit 1 if there is one.
    python filters.py -big            Also list the filters holding more than 20 files (the ones to read and split).
    python filters.py -big 10         The same with another limit.
    python filters.py <path> ...      Only the projects under these folders or these .vcxproj files.

A project's filters say where each of its files shows in Visual Studio's and the HCP65 IDE's tree.  They don't change
a build, so nothing but this keeps them right.  The rules (BaseLib is the model):

  - Every project has a .vcxproj.filters, and every item of the project is in it, in a filter.  Nothing is at the
    project's root, and nothing is listed twice.
  - Every filter used is declared once, its parents too, and every declared filter holds a file (in it or below).
  - Every item is on disk.
  - C++ is under Source, in a filter named for what it is (Source\\Mesh, Source\\Texture): never directly in Source,
    but for the one main file of a program or a test.  Non-C++ has its own top-level filter (Assembly, Docs, Plans,
    Resources, Output for Log.txt, Shaders, XML...).
  - No Source Files, Header, Headers, Header Files, Resource or Resource Files, and no catch-alls (Common, Misc,
    Maybe, Specific) anywhere in the tree.

Test fixtures are skipped: anything under an Input, Output, Expected, Before or Checks folder, and CMake/Tests (the
CMake module's test solution).  Each defect is printed as "<path>:1:1: error: ..." (the IDE's Build pane opens it).
"""

import argparse
import os
import re
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parent.parent
SKIP_FOLDERS = {'.git', '.vs', '.venv', '.idea', 'x64', 'Win32', 'Debug', 'Release', 'node_modules', '__pycache__'}
FIXTURE_FOLDERS = {'input', 'output', 'expected', 'before', 'checks'}
BANNED_TOP = {'Source Files', 'Header', 'Headers', 'Header Files', 'Resource', 'Resource Files'}
BANNED_ANYWHERE = {'Common', 'Misc', 'Maybe', 'Specific'}
PROGRAM_TYPES = {'Application', 'Makefile'}
CPP = {'.c', '.cc', '.cpp', '.cxx', '.h', '.hpp', '.inl'}
BIG = 20


def local(tag):
    return tag.split('}', 1)[1] if '}' in tag else tag


def is_fixture(path):
    parts = [part.lower() for part in Path(path).relative_to(ROOT).parts]
    if any(part in FIXTURE_FOLDERS for part in parts):
        return True
    return any(parts[i] == 'cmake' and parts[i + 1] == 'tests' for i in range(len(parts) - 1))


def projects(roots):
    """The real .vcxproj files under roots."""
    found = []
    for root in roots:
        root = Path(root).resolve()
        if root.is_file():
            found.append(root)
            continue
        for folder, folders, files in os.walk(root):
            folders[:] = sorted(name for name in folders if name not in SKIP_FOLDERS)
            if is_fixture(folder):
                folders[:] = []
                continue
            found.extend(Path(folder) / name for name in sorted(files) if name.endswith('.vcxproj'))
    return found


def read_xml(path):
    return ET.fromstring(Path(path).read_bytes().decode('utf-8-sig'))


def project_items(root):
    """(type, include) of a .vcxproj's files, and its configuration type."""
    items = []
    kind = None
    for element in root.iter():
        name = local(element.tag)
        if name == 'ConfigurationType' and kind is None:
            kind = (element.text or '').strip()
        include = element.get('Include')
        if include is None or name in ('ProjectConfiguration', 'ProjectReference', 'Reference', 'Filter', 'BuildMacro'):
            continue
        items.append((name, include))
    return items, kind


def filters_content(root):
    """The declared filters (in order) and the items, (type, include, filter or None), of a .vcxproj.filters."""
    declared = []
    items = []
    for group in root:
        if local(group.tag) != 'ItemGroup':
            continue
        for element in group:
            name = local(element.tag)
            include = element.get('Include')
            if include is None:
                continue
            if name == 'Filter':
                declared.append(include)
                continue
            child = next((c for c in element if local(c.tag) == 'Filter'), None)
            items.append((name, include, (child.text or '').strip() if child is not None else None))
    return declared, items


def on_disk(folder, include):
    include = unquote(include)
    if '$(' in include or '*' in include:
        return True
    return (folder / include.replace('\\', os.sep)).exists()


def check(vcxproj, big):
    """The defects of one project, and its filters with more than big files."""
    errors = []
    large = []
    folder = vcxproj.parent
    items, kind = project_items(read_xml(vcxproj))
    filters_path = Path(str(vcxproj) + '.filters')
    if not filters_path.exists():
        return ['has no .vcxproj.filters'], large, vcxproj
    declared, filed = filters_content(read_xml(filters_path))

    for name, count in Counter(declared).items():
        if count > 1:
            errors.append('filter "%s" is declared %d times' % (name, count))
    declared_set = set(declared)
    used = Counter(f for _, _, f in filed if f)
    for name in sorted(declared_set | set(used)):
        parts = name.split('\\')
        for i in range(1, len(parts)):
            parent = '\\'.join(parts[:i])
            if parent not in declared_set:
                errors.append('filter "%s" has no declared parent "%s"' % (name, parent))
                break
    for name in sorted(set(used) - declared_set):
        errors.append('filter "%s" holds files but is not declared' % name)
    for name in sorted(declared_set):
        if not any(f == name or f.startswith(name + '\\') for f in used):
            errors.append('filter "%s" is empty' % name)
    for name in sorted(declared_set | set(used)):
        parts = name.split('\\')
        if parts[0] in BANNED_TOP:
            errors.append('filter "%s": no top-level %s (C++ goes under Source, resources in Resources)' % (name, parts[0]))
        for part in parts:
            if part in BANNED_ANYWHERE:
                errors.append('filter "%s": "%s" is a catch-all; name the filter for what it holds' % (name, part))

    keys = Counter(os.path.normcase(include) for _, include, _ in filed)
    for key, count in keys.items():
        if count > 1:
            errors.append('"%s" is in the filters file %d times' % (key, count))
    in_project = {os.path.normcase(include) for _, include in items}
    for _, include, _ in filed:
        if os.path.normcase(include) not in in_project:
            errors.append('"%s" is in the filters file but not the project' % include)
    for _, include in items:
        if os.path.normcase(include) not in keys:
            errors.append('"%s" is in the project but not the filters file' % include)
        if not on_disk(folder, include):
            errors.append('"%s" is not on disk' % include)

    direct = []
    for _, include, f in filed:
        base = os.path.basename(include.replace('\\', '/'))
        if f is None:
            errors.append('"%s" is at the project\'s root: put it in a filter' % include)
        elif base.lower() == 'log.txt' and f != 'Output':
            errors.append('"%s" is in "%s": Log.txt goes in Output' % (include, f))
        elif f == 'Source':
            direct.append(include)
    programs = kind in PROGRAM_TYPES or kind is None   #MSBuild's default ConfigurationType is Application.
    allowed = 1 if programs else 0
    if len(direct) > allowed:
        what = 'the one main file of a program or test' if programs else 'nothing (a library has no main file)'
        shown = ', '.join(sorted(direct)[:6]) + (', ...' if len(direct) > 6 else '')
        errors.append('%d files directly in Source, which holds %s: %s' % (len(direct), what, shown))

    for name, count in used.items():
        if count > big:
            large.append((count, name))
    return errors, large, filters_path


def main():
    parser = argparse.ArgumentParser(description='Check the filters of every Visual Studio project.')
    parser.add_argument('paths', nargs='*', help='folders or .vcxproj files (default: every repository)')
    parser.add_argument('-big', nargs='?', type=int, const=BIG, default=None,
                        help='list filters holding more than this many files (default %d)' % BIG)
    args = parser.parse_args()

    found = projects(args.paths or [ROOT])
    defects = 0
    large_all = []
    for vcxproj in found:
        try:
            errors, large, shown = check(vcxproj, args.big if args.big is not None else BIG)
        except ET.ParseError as error:
            errors, large, shown = ['does not parse: %s' % error], [], vcxproj
        for error in errors:
            print('%s:1:1: error: %s' % (shown, error))
        defects += len(errors)
        large_all.extend((count, vcxproj.stem, name) for count, name in large)
    if args.big is not None:
        print('\nFilters holding more than %d files:' % args.big)
        for count, project, name in sorted(large_all, reverse=True):
            print('%5d  %-28s %s' % (count, project, name))
    print('%d projects, %d defects' % (len(found), defects), file=sys.stderr)
    return 1 if defects else 0


if __name__ == '__main__':
    sys.exit(main())
