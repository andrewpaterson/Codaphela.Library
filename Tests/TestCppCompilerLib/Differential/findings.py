#!/usr/bin/env python3
# findings.py: from kept failures to DifferentialFindings.txt and regression cases (CppCompilerLib/
# DifferentialTestingPlan.txt step 8).  README.md beside this says how to run it.
#
#   python3 findings.py list [<failure or folder> ...]	the failures, the compiler's worst first, grouped
#   python3 findings.py mark <failure> <N>				the failure is finding N's (finding.json in its folder)
#   python3 findings.py mark <failure> <N> -pattern <re>	and so is any failure whose first error matches (patterns.txt)
#   python3 findings.py draft <failure>				a finding's entry to edit, from the failure's files
#   python3 findings.py case <failure> -name DiffNNName -finding N	a regression case from a fixed finding
#
# list takes failure folders, or folders holding them (a run's failures/), ~/CodaphelaDiff/runs/*/failures if none is
# given.  Findings themselves are written by hand: nothing is fixed unasked, and the list is shown worst first (the
# plan's step 8).
import argparse, glob, json, os, re, subprocess, sys, tempfile
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import difftest, reduce

PATTERNS = os.path.join(HERE, 'patterns.txt')
REPOSITORY = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
FINDINGS = os.path.normpath(os.path.join(HERE, '..', '..', '..', 'Libraries', 'CppCompilerLib', 'DifferentialFindings.txt'))
WORST = {'crashed': 0, 'differs': 1, 'bad stores': 1, 'no checksum': 1, 'stopped': 1, 'refused': 2, 'unfinished': 3, 'timeout': 3}
WHAT = ('crashes', 'wrong code', 'valid code refused', 'hangs')
PILES = {'a': 'undefined or implementation-defined behaviour', 'b': 'g++\'s or clang\'s', 'c': 'doesn\'t fit'}


def Load(szFailure, szName):
	szPath = os.path.join(szFailure, szName)
	if not os.path.exists(szPath):
		return None
	with open(szPath) as f:
		return json.load(f)


def Failures(aszPaths):
	if not aszPaths:
		aszPaths = glob.glob(os.path.expanduser('~/CodaphelaDiff/runs/*/failures'))
	aszFailures = []
	for szPath in aszPaths:
		szPath = os.path.abspath(szPath)
		if os.path.exists(os.path.join(szPath, 'outcome.json')):
			aszFailures.append(szPath)
		else:
			aszFailures += sorted(os.path.dirname(p) for p in glob.glob(os.path.join(szPath, '*', 'outcome.json')))
	return aszFailures


def Name(szFailure):
	#<run>/<set>-<lang>-<seed>, or the folder's own name for one outside a run.
	szParent = os.path.dirname(szFailure)
	if os.path.basename(szParent) == 'failures':
		return '%s/%s' % (os.path.basename(os.path.dirname(szParent)), os.path.basename(szFailure))
	return os.path.basename(szFailure)


def Patterns():
	#patterns.txt: (finding, language, compiled pattern, pattern) for each of its lines.
	aPatterns = []
	with open(PATTERNS, encoding='utf-8') as f:
		for szLine in f:
			szLine = szLine.strip()
			if szLine and not szLine.startswith('#'):
				szFinding, szLang, szPattern = (p.strip() for p in szLine.split('|', 2))
				aPatterns.append((int(szFinding), szLang, re.compile(szPattern), szPattern))
	return aPatterns


def Matching(aPatterns, szLang, d):
	#The pattern of patterns.txt a failing target's first error matches, as (finding, pattern), or None.
	szError = d.get('first_error')
	if szError:
		for iFinding, szPatternLang, cPattern, szPattern in aPatterns:
			if szPatternLang == szLang and cPattern.search(szError):
				return (iFinding, szPattern)
	return None


def Fixes():
	#Each fixed finding's commit: its entry's last "Since:" line's, unless a "Still open" line follows it (a fix in
	#parts, not all built).
	dFixes = {}
	iFinding = None
	with open(FINDINGS, encoding='latin-1') as f:
		for szLine in f:
			m = re.match(r'^(\d+)\. ', szLine)
			if m:
				iFinding = int(m.group(1))
				continue
			m = re.match(r'^\s+Since: ([0-9a-f]{7,40})\b', szLine)
			if m and iFinding is not None:
				dFixes[iFinding] = m.group(1)
			elif re.match(r'^\s+Still open', szLine) and iFinding is not None:
				dFixes.pop(iFinding, None)
	return dFixes


gdHasFix = {}
def HasFix(szFix, szCommit):
	#True if commit szCommit's history holds szFix, False if not, None if git knows one of them not (a rebase
	#rewrites a commit that wasn't pushed).
	if (szFix, szCommit) not in gdHasFix:
		rc = subprocess.run(['git', '-C', REPOSITORY, 'merge-base', '--is-ancestor', szFix, szCommit], capture_output=True).returncode
		gdHasFix[(szFix, szCommit)] = {0: True, 1: False}.get(rc)
	return gdHasFix[(szFix, szCommit)]


def Again(r, dFixes):
	#Whether a failure counted against a fixed finding still fails with a build that has the fix: 'again', or 'unsure'
	#if git can't tell, or None (not fixed, or the build is older than the fix, or it no longer fails).
	szFix = dFixes.get(r['counted'])
	if not szFix or not r['commit'] or (r['d'].get('pile') not in ('d', '?')):
		return None
	bHas = HasFix(szFix, r['commit'])
	return 'again' if bHas else ('unsure' if bHas is None else None)


def AgainText(r, dFixes):
	if r['again'] == 'again':
		return 'FIXED in %s but failing again' % dFixes[r['counted']]
	if r['again'] == 'unsure':
		return 'fixed in %s: git can\'t tell if %s has it' % (dFixes[r['counted']], r['commit'])
	return ''


def Signature(szTarget, d):
	#What two failures share to be the same fault: the target's outcome, the pile, and the first error or the
	#switches that cure it.
	return (szTarget, d.get('kind'), d.get('pile'), d.get('first_error') or ','.join(d.get('cured_by', [])) or d.get('why', ''))


def Rows(aszPaths):
	#Each failing target of the failures in aszPaths, with its triage and its signature; and the signatures a failure
	#marked with a finding has given that finding, or that a failure whose first error matches a pattern of
	#patterns.txt has given the pattern's (a failure's own mark goes first).  Each row's 'counted' is the finding it is
	#counted against, its 'commit' the build that last saw it fail (triage's, else the run's), and its 'again' whether
	#that build has the finding's fix (Again).
	aRows = []
	dMarked = {}
	aPatterns = Patterns()
	for szFailure in Failures(aszPaths):
		dOutcome = Load(szFailure, 'outcome.json')
		dTriage = Load(szFailure, 'triage.json')
		dFinding = Load(szFailure, 'finding.json')
		dReduce = Load(szFailure, 'reduce.json')
		for szTarget, szKind in dOutcome['targets'].items():
			if szKind == 'agrees':
				continue
			d = (dTriage or {}).get('targets', {}).get(szTarget)
			if d is None:
				d = {'kind': szKind, 'pile': '?', 'first_error': dOutcome.get('first_errors', {}).get(szTarget), 'why': 'not triaged'}
			r = {'failure': Name(szFailure), 'target': szTarget, 'd': d, 'finding': (dFinding or {}).get('finding'),
				 'lines': (dReduce or {}).get('lines_after') if (dReduce or {}).get('result', '').startswith(('reduced', 'stopped')) else None}
			r['commit'] = ((dTriage or {}).get('commit') or dOutcome.get('commit') or '').split(' ')[0]
			r['sig'] = Signature(szTarget, d)
			r['pattern'] = Matching(aPatterns, dOutcome['lang'], d)
			if r['finding']:
				dMarked[r['sig']] = r['finding']
			elif r['pattern']:
				dMarked.setdefault(r['sig'], r['pattern'][0])
			aRows.append(r)
	dFixes = Fixes()
	for r in aRows:
		r['counted'] = r['finding'] or dMarked.get(r['sig'])
		r['again'] = Again(r, dFixes)
	return aRows, dMarked


def List(a):
	aRows, dMarked = Rows(a.paths)
	dFixes = Fixes()
	aszOut = []
	aOurs = [r for r in aRows if r['d'].get('pile') in ('d', '?')]
	dGroups = defaultdict(list)
	for r in aOurs:
		dGroups[r['sig']].append(r)
	aszOut.append('The compiler\'s (pile d) and not yet triaged (?), worst first:')
	for sig, aR in sorted(dGroups.items(), key=lambda kv: (WORST.get(kv[0][1], 4), kv[0][2] == '?', kv[0][1] or '', kv[0][0] != 'W65C816', str(kv[0][3]))):
		szTarget, szKind, szPile, szWhat = sig
		szFinding = 'finding %s' % dMarked[sig] if sig in dMarked else 'new'
		for szAgain in ('again', 'unsure'):
			aAgain = [r for r in aR if r['again'] == szAgain]
			if aAgain:
				szFinding += ', ' + AgainText(aAgain[0], dFixes)
				break
		aszOut.append('  %-18s %-7s %-11s pile %s  %s  [%s]' % (WHAT[WORST.get(szKind, 3)], szTarget, szKind, szPile, (szWhat or '')[:90], szFinding))
		for r in aR:
			szKnown = ('  known: ' + r['d']['known']) if r['d'].get('known') else ''
			if r['pattern'] and not r['finding']:
				szKnown += '  finding %d by its pattern' % r['pattern'][0]
			if r['again']:
				szKnown += '  ' + AgainText(r, dFixes)
			aszOut.append('      %s%s%s' % (r['failure'], (' (reduced to %d lines)' % r['lines']) if r['lines'] is not None else '', szKnown))
	aszOut.append('Not the compiler\'s:')
	for szPile in ('a', 'b', 'c'):
		aR = [r for r in aRows if r['d'].get('pile') == szPile]
		if aR:
			aszOut.append('  %s, %s: %d' % (szPile, PILES[szPile], len(aR)))
			for r in aR:
				aszOut.append('      %s %s %s: %s' % (r['failure'], r['target'], r['d']['kind'], r['d'].get('why', '')[:110]))
	aR = [r for r in aRows if r['d'].get('pile') is None]
	aszOut.append('No longer failing with the build triage used: %d' % len(aR))
	for r in aR:
		aszOut.append('      %s %s %s%s' % (r['failure'], r['target'], r['d']['kind'], ('  (finding %s)' % r['finding']) if r['finding'] else ''))
	print('\n'.join(aszOut))
	return 0


def Mark(a):
	#With -pattern, the pattern must match the failure's own first error on a failing target; it goes in patterns.txt
	#with the finding and the failure's language, and the failures it matches now are listed, to see it isn't too wide.
	szFailure = os.path.abspath(a.failure)
	if a.pattern:
		try:
			cPattern = re.compile(a.pattern)
		except re.error as e:
			print('Not a regular expression: %s' % e)
			return 2
		dOutcome = Load(szFailure, 'outcome.json')
		dTriage = Load(szFailure, 'triage.json') or {'targets': {}}
		aszErrors = [dTriage['targets'].get(t, {}).get('first_error') or dOutcome.get('first_errors', {}).get(t) for t, k in dOutcome['targets'].items() if k != 'agrees']
		aszErrors = [x for x in aszErrors if x]
		if not any(cPattern.search(x) for x in aszErrors):
			print('The pattern matches none of %s\'s first errors:\n%s' % (Name(szFailure), '\n'.join('  ' + x for x in aszErrors) or '  (it has none: only a refusal has one)'))
			return 2
		if any(p[0] == a.number and p[1] == dOutcome['lang'] and p[3] == a.pattern for p in Patterns()):
			print('patterns.txt has it already')
		else:
			with open(PATTERNS, 'a', encoding='utf-8') as f:
				f.write('%d | %s | %s\n' % (a.number, dOutcome['lang'], a.pattern))
	with open(os.path.join(szFailure, 'finding.json'), 'w') as f:
		json.dump({'finding': a.number}, f)
	print('%s: finding %d' % (Name(szFailure), a.number))
	if a.pattern:
		aRows, dMarked = Rows([])
		aMatched = [r for r in aRows if r['pattern'] == (a.number, a.pattern)]
		print('The pattern matches %d failing target%s of %d failure%s now:' % (len(aMatched), '' if len(aMatched) == 1 else 's', len(set(r['failure'] for r in aMatched)), '' if len(set(r['failure'] for r in aMatched)) == 1 else 's'))
		for r in aMatched:
			print('  %s %s: %s' % (r['failure'], r['target'], r['d']['first_error'][:110]))
	return 0


def NextNumber():
	with open(FINDINGS, encoding='latin-1') as f:
		aiNumbers = [int(m.group(1)) for m in re.finditer(r'^(\d+)\. ', f.read(), re.M)]
	return max(aiNumbers or [0]) + 1


def Program(szFailure, dOutcome):
	szReduced = os.path.join(szFailure, 'reduced.' + dOutcome['lang'])
	if os.path.exists(szReduced):
		return szReduced
	aszKept = [x for x in os.listdir(szFailure) if x.startswith('p') and x.endswith('.' + dOutcome['lang'])]
	return os.path.join(szFailure, aszKept[0]) if aszKept else None


def Draft(a):
	#A finding's entry, as DifferentialFindings.txt's are laid out; the title and the reading of the cause are left to
	#be written.
	szFailure = os.path.abspath(a.failure)
	dOutcome = Load(szFailure, 'outcome.json')
	dTriage = Load(szFailure, 'triage.json') or {'targets': {}}
	dReduce = Load(szFailure, 'reduce.json') or {}
	szProgram = Program(szFailure, dOutcome)
	with open(szProgram, encoding='latin-1') as f:
		aszLines = f.read().splitlines()
	aszOut = ['%d. <what fails, in a line>' % NextNumber()]
	aszOut.append('   Program (%s%s):' % ('C' if dOutcome['lang'] == 'c' else 'C++', ', shrunk by cvise' if szProgram.endswith(('reduced.c', 'reduced.cpp')) else ''))
	aszOut += ['       ' + l for l in aszLines[:40]]
	if len(aszLines) > 40:
		aszOut.append('       ... (%d lines in all: %s)' % (len(aszLines), szProgram))
	szNative = (dTriage.get('references') or {}).get('gcc -O0') or dOutcome.get('O0', {}).get('checksum')
	aszOut.append('   %s -pedantic-errors accepts it%s.' % ('gcc' if dOutcome['lang'] == 'c' else 'g++', (', and -m32 prints checksum ' + szNative) if szNative and re.match(r'^[0-9A-F]{8}$', szNative) else ''))
	for szTarget, szKind in dOutcome['targets'].items():
		d = dTriage['targets'].get(szTarget, {})
		if szKind == 'agrees':
			aszOut.append('   The %s agrees.' % szTarget)
			continue
		szDoes = {'refused': 'refuses it: "%s"' % d.get('first_error', dOutcome.get('first_errors', {}).get(szTarget)),
				  'differs': 'prints checksum %s' % d.get('checksum')}.get(szKind, szKind)
		aszOut.append('   The %s %s.  Pile %s: %s.' % (szTarget, szDoes, d.get('pile', '?'), d.get('why', 'not triaged')))
	szRun = Name(szFailure)
	aszOut.append('   From: %s (commit %s): option set %s, %s, seed %s.' % (szRun, dOutcome.get('commit', '?'), dOutcome.get('set', '?'), dOutcome['lang'], dOutcome.get('seed', '?')))
	if dReduce:
		aszOut.append('   Shrunk by cvise: %s lines to %s in %s s (%s).' % (dReduce.get('lines_before'), dReduce.get('lines_after'), dReduce.get('seconds'), dReduce.get('result')))
	if dTriage.get('commit'):
		aszOut.append('   Triaged with commit %s.' % dTriage['commit'])
	aszOut.append('   Cause: <by reading the listing (TEST_CPP_CONFORMANCE_LISTINGS) and the switches that cure it>.')
	print('\n'.join(aszOut))
	return 0


#A case's printing, folded: each printf of the program becomes CasePrint, which folds the format's text and its
#arguments' values into a 32 bit number, the same on both targets and natively at -m32 and -m64 for a program that
#doesn't depend on the width of int (triage's pile a says it doesn't); main returns 7 bits of it.
CASE_PRELUDE = r'''#include <stdarg.h>
#include <stdint.h>
static uint32_t guiCaseFold = 0;
static int CasePrint(const char* sz, ...)
{
	va_list		v;
	int			iLong;
	const char*	szString;
	uint64_t	ulValue;

	va_start(v, sz);
	for (; *sz; sz++)
	{
		if (*sz != '%')
		{
			guiCaseFold = guiCaseFold * 31 + (unsigned char)*sz;
			continue;
		}
		sz++;
		while (*sz == '-' || *sz == '+' || *sz == ' ' || *sz == '#' || (*sz >= '0' && *sz <= '9'))
		{
			sz++;
		}
		iLong = 0;
		while (*sz == 'l' || *sz == 'h')
		{
			iLong += (*sz == 'l');
			sz++;
		}
		if (*sz == 's')
		{
			for (szString = va_arg(v, const char*); *szString; szString++)
			{
				guiCaseFold = guiCaseFold * 31 + (unsigned char)*szString;
			}
			continue;
		}
		if (*sz == '%')
		{
			guiCaseFold = guiCaseFold * 31 + '%';
			continue;
		}
		if (*sz == 'd' || *sz == 'i' || *sz == 'c')
		{
			ulValue = (iLong == 2) ? (uint64_t)va_arg(v, long long) : (iLong == 1) ? (uint64_t)(int64_t)va_arg(v, long) : (uint64_t)(int64_t)va_arg(v, int);
		}
		else
		{
			ulValue = (iLong == 2) ? (uint64_t)va_arg(v, unsigned long long) : (iLong == 1) ? (uint64_t)va_arg(v, unsigned long) : (uint64_t)va_arg(v, unsigned int);
		}
		guiCaseFold = guiCaseFold * 31 + (uint32_t)ulValue;
		guiCaseFold = guiCaseFold * 31 + (uint32_t)(ulValue >> 32);
	}
	va_end(v);
	return 0;
}
'''
CASE_MAIN = r'''int main()
{
	CaseMain();
	return (int)((guiCaseFold ^ (guiCaseFold >> 7) ^ (guiCaseFold >> 14) ^ (guiCaseFold >> 21) ^ (guiCaseFold >> 28)) & 0x7F);
}
'''


def Case(a):
	#A regression case (the plan's step 8): the program, its printf folded by CASE_PRELUDE, main returning the fold.
	#It must be C++ that g++ -std=c++14 -pedantic-errors takes, and return the same at -m32 and -m64; a program that
	#isn't (C's implicit conversions, other stdio calls) is said so, to be made a case by hand.
	szFailure = os.path.abspath(a.failure)
	dOutcome = Load(szFailure, 'outcome.json')
	szProgram = Program(szFailure, dOutcome)
	with open(szProgram, encoding='latin-1') as f:
		szText = f.read()
	#A program not reduced still includes the run's Csmith runtime: put it in, as reduce.py does.
	szText = reduce.Inline(szText, os.path.abspath(a.runtime or os.path.join(szFailure, '..', '..', 'runtime', 'csmith')))
	if not re.search(r'\bmain\s*\(', szText):
		print('%s has no main (a reduced refusal): write its case by hand, as the valid program it was refused for' % szProgram)
		return 2
	szText = re.sub(r'^\s*#\s*include\s*<stdio\.h>\s*$\n?', '', szText, flags=re.M)
	szText = re.sub(r'\bprintf\s*\(', 'CasePrint(', szText)
	szText = re.sub(r'\bmain\s*\(', 'CaseMain(', szText)
	szSource = CASE_PRELUDE + szText.rstrip('\n') + '\n' + CASE_MAIN
	aszValues = []
	with tempfile.TemporaryDirectory() as szTemp:
		szFile = os.path.join(szTemp, 'case.cpp')
		with open(szFile, 'w', encoding='latin-1') as f:
			f.write(szSource)
		for szBits in ('-m32', '-m64'):
			szExe = os.path.join(szTemp, 'case' + szBits)
			rc, out, err, t = difftest.Run(['g++', '-std=c++14', '-pedantic-errors', szBits, '-w', szFile, '-o', szExe], 300)
			if rc != 0:
				print('g++ -std=c++14 -pedantic-errors %s refuses the case: make it a case by hand\n%s' % (szBits, err[:2000]))
				return 2
			rc, out, err, t = difftest.Run([szExe], 10)
			aszValues.append(rc)
	if aszValues[0] != aszValues[1]:
		print('The case returns %s at -m32 and %s at -m64: it depends on a width; make it a case by hand' % tuple(aszValues))
		return 2
	print('### %s | %s | DifferentialFindings.txt %d: <what it tests>' % (a.name, aszValues[0], a.finding))
	sys.stdout.write(szSource)
	return 0


def main():
	p = argparse.ArgumentParser(description='From kept failures to findings and regression cases (README.md).')
	cSub = p.add_subparsers(dest='command', required=True)
	c = cSub.add_parser('list')
	c.add_argument('paths', nargs='*')
	c = cSub.add_parser('mark')
	c.add_argument('failure')
	c.add_argument('number', type=int)
	c.add_argument('-pattern', help='a regular expression: a failure in the same language whose first error matches it is finding N\'s too')
	c = cSub.add_parser('draft')
	c.add_argument('failure')
	c = cSub.add_parser('case')
	c.add_argument('failure')
	c.add_argument('-name', required=True, help='DiffNNName, NN the finding\'s number')
	c.add_argument('-finding', type=int, required=True)
	c.add_argument('-runtime', help='the Csmith runtime a program not reduced was built with; the run\'s runtime/csmith if not given')
	a = p.parse_args()
	sys.exit({'list': List, 'mark': Mark, 'draft': Draft, 'case': Case}[a.command](a))


if __name__ == '__main__':
	main()
