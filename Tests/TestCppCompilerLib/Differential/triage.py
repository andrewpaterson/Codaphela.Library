#!/usr/bin/env python3
# triage.py: whose fault a kept failure is (CppCompilerLib/DifferentialTestingPlan.txt step 7).  README.md beside
# this says how to run it.
#
#   python3 triage.py <run>/failures/<set>-<lang>-<seed> -exe <TestCppCompilerLib> [-target W65C816|65C64]
#                     [-root <folder>] [-runtime <folder>] [-steps 20] [-commit <id>]
#
# The program is the reduced one if reduce.py has made it, else the one kept.  Each target that didn't agree is run
# again with this build first: a failure that has gone says so ("no longer fails") and is put in no pile.  The others
# are put in the first of four piles that fits, in this order:
#   a. not the compiler's: undefined or implementation-defined behaviour the generator let through.  For a program
#      that runs: UBSan or ASan stops it, or only the W65C816 differs and the AVR (avr-gcc on simavr, a 16 bit int)
#      prints the W65C816's checksum, so it depends on the width of int.  For a refusal on the W65C816: avr-gcc
#      refuses it too.  (Signed narrowing isn't one: the compiler keeps the low bits as g++ does,
#      Docs/compiler/reference/conversions.md, so a difference there is the compiler's.)
#   b. g++'s or clang's, or behaviour the sanitizers can't see (the order of a call's arguments): gcc at -O0 and -O2
#      and clang at -O0 and -O2 don't all print one checksum, and the sanitizers are clean.  Either way not the
#      compiler's, and dropped.
#   c. doesn't fit: refused as too big for the target (a bank, the memory map, the W65C816's stack; asked before a,
#      as avr-gcc's own size limits would otherwise make it a), or unfinished but ending as g++ does given ten times
#      the steps.
#   d. the compiler's: everything else.  The program is run again with each of triage's switches alone (README.md's
#      "The runner") and those that cure it are named, to point at the pass at fault.  A refusal whose first error
#      known.txt lists is "known": counted against the item it names, not new.
# Leaves triage.json in the failure's folder and prints a line per target.
import argparse, json, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import difftest

NATIVE_TIMEOUT = 5
AVR_MCU = 'atmega1284p'								#16 KB of RAM, the most of simavr's cores (step 1).
AVR_RAM = 16384
AVR_STACK = 1024									#A program whose data and bss leave less for the stack doesn't fit.
SWITCHES = ('TEST_CPP_DIFFERENTIAL_NO_OPTIMISE', 'TEST_CPP_DIFFERENTIAL_NO_INLINE', 'TEST_PROJECT65_STACK_ARGUMENTS', 'TEST_PROJECT65_NO_TAIL_CALLS')
TOO_BIG = re.compile(r"Code is bigger than a bank|Sections end past the limit|The frame is too big")
RUNS = ('differs', 'bad stores', 'no checksum', 'stopped')		#Wrong code: what a program that ran can do wrong.


def Native(aszCompiler, szFile, szExe, aszOptions):
	#(checksum or None, why not).
	rc, out, err, t = difftest.Run(aszCompiler + ['-m32'] + aszOptions + [szFile, '-o', szExe], 300)
	if rc != 0:
		return None, 'not built: ' + (err.strip().splitlines() or [''])[0][:200]
	rc, out, err, t = difftest.Run([szExe], NATIVE_TIMEOUT, dEnv=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
	os.remove(szExe)
	if rc != 0 or err.strip():
		aszErr = [l for l in err.splitlines() if 'runtime error' in l or 'ERROR' in l] or err.strip().splitlines() or ['']
		return None, 'ended %s: %s' % (rc, re.sub(r'^.*?:\d+:\d+: ', '', aszErr[0])[:200])
	return difftest.Checksum(out), ''


def Avr(szFile, szLang, szRuntime, szWork, bSyntax):
	#avr-gcc's view: with bSyntax only whether it is accepted, else its checksum on simavr.
	aszCompiler = (['avr-gcc', '-std=c99'] if szLang == 'c' else ['avr-g++', '-std=c++14']) + ['-mmcu=' + AVR_MCU, '-I' + szRuntime]
	if bSyntax:
		rc, out, err, t = difftest.Run(aszCompiler + ['-pedantic-errors', '-fsyntax-only', szFile], 300)
		return {'accepted': rc == 0, 'error': '' if rc == 0 else re.sub(r'^.*?:\d+:\d+: ', '', ([l for l in err.splitlines() if 'error' in l] or [''])[0])[:300]}
	szElf = os.path.join(szWork, 'avr.elf')
	rc, out, err, t = difftest.Run(aszCompiler + ['-O0', '-w', szFile, '-o', szElf], 300)
	if rc != 0:
		return {'built': False, 'error': ([l for l in err.splitlines() if 'error' in l or 'overflowed' in l] or [''])[0][:300]}
	rc, out, err, t = difftest.Run(['avr-size', '-A', szElf], 30)
	iRam = sum(int(a[1]) for a in (l.split() for l in out.splitlines()) if len(a) >= 2 and a[0] in ('.data', '.bss'))
	rc, out, err, t = difftest.Run(['simavr', '-m', AVR_MCU, '-f', '16000000', szElf], 60)
	os.remove(szElf)
	return {'built': True, 'checksum': difftest.Checksum(out + err), 'ram': iRam, 'fits': iRam + AVR_STACK <= AVR_RAM}


def Known():
	#known.txt: (pattern, where it is listed) pairs.
	aKnown = []
	with open(os.path.join(HERE, 'known.txt'), encoding='utf-8') as f:
		for szLine in f:
			szLine = szLine.strip()
			if szLine and not szLine.startswith('#'):
				szPattern, szWhere = (p.strip() for p in szLine.split('|', 1))
				aKnown.append((re.compile(szPattern), szWhere))
	return aKnown


def CommitOf(szRoot):
	szRepo = os.path.join(szRoot, 'CommonLibraries')
	rc, out, err, t = difftest.Run(['git', '-C', szRepo, 'rev-parse', '--short', 'HEAD'], 60)
	if rc != 0:
		return 'unknown'
	rc2, out2, err2, t2 = difftest.Run(['git', '-C', szRepo, 'status', '--porcelain', '--untracked-files=no'], 60)
	return out.strip() + ('+uncommitted' if out2.strip() else '')


class CTriage:
	def __init__(self, a):
		self.a = a
		self.szFailure = os.path.abspath(a.failure)
		with open(os.path.join(self.szFailure, 'outcome.json')) as f:
			self.dOutcome = json.load(f)
		self.szLang = self.dOutcome['lang']
		self.szRuntime = os.path.abspath(a.runtime or os.path.join(self.szFailure, '..', '..', 'runtime', 'csmith'))
		aszKept = [x for x in os.listdir(self.szFailure) if x.startswith('p') and x.endswith('.' + self.szLang)]
		self.szOriginal = os.path.join(self.szFailure, aszKept[0]) if len(aszKept) == 1 else None
		szReduced = os.path.join(self.szFailure, 'reduced.' + self.szLang)
		self.szProgram = szReduced if os.path.exists(szReduced) else self.szOriginal
		self.szWork = os.path.join(self.szFailure, 'triage')
		self.aszCompiler = difftest.Compiler(self.szLang)
		self.aszClang = ['clang-18', '-std=c99'] if self.szLang == 'c' else ['clang-18', '-x', 'c++', '-std=c++14']

	def Ours(self, szTarget, aszSwitches=(), iSteps=None):
		return difftest.Ours(os.path.abspath(self.a.exe), self.szTestDir, self.szProgram, self.szRuntime, iSteps or self.a.steps, szTarget, aszSwitches)

	def References(self):
		#gcc and clang at -O0 and -O2, and gcc with UBSan and ASan: their checksums, or why there is none.
		d = {}
		aszI = ['-w', '-I' + self.szRuntime]
		for szName, aszC, aszOptions in (('gcc -O0', self.aszCompiler, ['-O0']), ('gcc -O2', self.aszCompiler, ['-O2']),
										 ('clang -O0', self.aszClang, ['-O0']), ('clang -O2', self.aszClang, ['-O2']),
										 ('sanitizers', self.aszCompiler, ['-O0', '-fsanitize=undefined,address', '-fno-sanitize-recover=all'])):
			szChecksum, szWhy = Native(aszC, self.szProgram, os.path.join(self.szWork, 'native'), aszOptions + aszI)
			d[szName] = szChecksum or szWhy
		return d

	def Refs(self):
		#References, made once and only when wanted: a reduced refusal usually has no main to build.
		if self.dRefs is None:
			self.dRefs = self.References()
		return self.dRefs

	def OneTarget(self, szTarget):
		dOld = self.dOutcome['targets'][szTarget]
		dOurs = self.Ours(szTarget)
		dT = dOurs['targets'].get(szTarget)
		aszErrors = [l for l in (dT['errors'].splitlines() if dT else []) if difftest.Message(l) != '_main']
		if dT and dT['how'] == 'refused' and not aszErrors:
			#Refused only for want of main, as reduce.py's refusals are left: the refusal has gone.
			return self.Pile({'kind': dOld, 'now': 'built'}, None, 'no longer fails with this build (built, but for main)')
		dRefs = self.Refs() if not (dT and dT['how'] == 'refused') else {}
		szReference = dRefs.get('gcc -O0') if difftest.CHECKSUM.match('checksum = ' + str(dRefs.get('gcc -O0'))) else None
		szNow = difftest.Outcome(dOurs, szTarget, szReference)
		d = {'kind': dOld, 'now': szNow}
		if szNow == 'refused':
			d['first_error'] = difftest.Message(aszErrors[0])
			d['errors'] = '\n'.join(aszErrors)[:2000]
			if dOld == 'refused' and d['first_error'] != self.dOutcome.get('first_errors', {}).get(szTarget):
				d['found_first_error'] = self.dOutcome.get('first_errors', {}).get(szTarget)
		elif dT:
			d['checksum'] = dT['checksum']
		if szNow == 'agrees':
			return self.Pile(d, None, 'no longer fails with this build')

		if szNow == 'refused':
			#Too big first: the AVR's own limits (an object over 32 KB) would put it in pile a, wrongly.
			if TOO_BIG.search(d['errors']):
				return self.Pile(d, 'c', 'too big for the ' + szTarget + ': ' + TOO_BIG.search(d['errors']).group(0))
			if szTarget == 'W65C816':
				d['avr'] = Avr(self.szProgram, self.szLang, self.szRuntime, self.szWork, True)
				if not d['avr']['accepted']:
					return self.Pile(d, 'a', 'avr-gcc refuses it too (a 16 bit int): ' + d['avr']['error'])
			for cPattern, szWhere in Known():
				if cPattern.search(d['first_error']):
					d['known'] = szWhere
			return self.Bisect(d, szTarget, szReference)

		if dRefs['sanitizers'] != szReference:
			return self.Pile(d, 'a', 'UBSan or ASan: ' + str(dRefs['sanitizers']))
		if szNow == 'differs' and szTarget == 'W65C816' and self.Other(szTarget) == 'agrees' and self.szOriginal:
			#The width of int, on the program as it was found (a reduced one has lost its AVR branches): the AVR
			#printing what the W65C816 printed then.
			d['avr'] = Avr(self.szOriginal, self.szLang, self.szRuntime, self.szWork, False)
			szFound = self.dOutcome.get('ours', {}).get('targets', {}).get(szTarget, {}).get('checksum')
			if d['avr'].get('checksum') and d['avr']['checksum'] == szFound:
				return self.Pile(d, 'a', 'the AVR (a 16 bit int) prints the W65C816\'s checksum, %s' % szFound)
		if len(set(dRefs[k] for k in ('gcc -O0', 'gcc -O2', 'clang -O0', 'clang -O2'))) > 1:
			return self.Pile(d, 'b', 'gcc and clang at -O0 and -O2 disagree: ' + ', '.join('%s %s' % (k, dRefs[k]) for k in ('gcc -O0', 'gcc -O2', 'clang -O0', 'clang -O2')))
		if szNow == 'unfinished':
			dLonger = self.Ours(szTarget, (), self.a.steps * 10)
			szLonger = difftest.Outcome(dLonger, szTarget, szReference)
			d['ten_times_the_steps'] = szLonger
			if szLonger == 'agrees':
				return self.Pile(d, 'c', 'ends as g++ does in %d steps, more than the %d million allowed' % (dLonger['targets'][szTarget]['steps'], self.a.steps))
		return self.Bisect(d, szTarget, szReference)

	def Other(self, szTarget):
		return next(o for t, o in self.dOutcome['targets'].items() if t != szTarget)

	def Pile(self, d, szPile, szWhy):
		d['pile'] = szPile
		d['why'] = szWhy
		return d

	def Bisect(self, d, szTarget, szReference):
		#Pile d: each switch alone, then all four; a switch "cures" it if the target then agrees (or, for a refusal,
		#builds it).
		dSwitches = {}
		for aszSwitches in [(s,) for s in SWITCHES] + [SWITCHES]:
			dOurs = self.Ours(szTarget, aszSwitches)
			szOutcome = difftest.Outcome(dOurs, szTarget, szReference)
			if d['now'] == 'refused' and szOutcome != 'refused':
				szOutcome = 'built'
			dSwitches['all' if len(aszSwitches) > 1 else aszSwitches[0]] = szOutcome
		d['switches'] = dSwitches
		d['cured_by'] = [k for k, v in dSwitches.items() if v in ('agrees', 'built') and k != 'all']
		szWhy = 'the compiler\'s' + (' (known: %s)' % d['known'] if d.get('known') else '')
		if d['cured_by']:
			szWhy += '; cured by ' + ', '.join(d['cured_by'])
		elif dSwitches['all'] in ('agrees', 'built'):
			szWhy += '; cured only by all four switches together'
		else:
			szWhy += '; no switch cures it'
		return self.Pile(d, 'd', szWhy)

	def Go(self):
		if not self.szProgram:
			print('%s: no program p<seed>.%s' % (self.szFailure, self.szLang))
			return 2
		aszTargets = [self.a.target] if self.a.target else [t for t in difftest.TARGETS if self.dOutcome['targets'][t] != 'agrees']
		shutil.rmtree(self.szWork, ignore_errors=True)
		os.makedirs(self.szWork)
		self.szTestDir = difftest.CopyTree(os.path.abspath(self.a.root), os.path.join(self.szWork, 'tree'))
		dResult = {'program': os.path.basename(self.szProgram), 'commit': self.a.commit or CommitOf(os.path.abspath(self.a.root)), 'found_at': self.dOutcome.get('commit'), 'targets': {}}
		self.dRefs = None
		for szTarget in aszTargets:
			d = self.OneTarget(szTarget)
			dResult['targets'][szTarget] = d
			print('%s %s (%s): %s' % (os.path.basename(self.szFailure), szTarget, d['kind'], ('pile ' + d['pile'] + ', ') if d['pile'] else '') + d['why'], flush=True)
		dResult['references'] = self.dRefs
		with open(os.path.join(self.szFailure, 'triage.json'), 'w') as f:
			json.dump(dResult, f, indent=1)
		shutil.rmtree(self.szWork)
		return 0


def main():
	os.environ['LC_ALL'] = 'C'		#gcc's messages in plain quotes.
	p = argparse.ArgumentParser(description='Whose fault a kept failure is (README.md).')
	p.add_argument('failure', help='a failure\'s folder, <run>/failures/<set>-<lang>-<seed>')
	p.add_argument('-exe', required=True, help='TestCppCompilerLib, a build of the commit to triage with')
	p.add_argument('-target', choices=difftest.TARGETS, help='one target; every one that failed if not given')
	p.add_argument('-root', default=os.path.normpath(os.path.join(HERE, '..', '..', '..', '..')), help='the folder holding CommonLibraries and HCP65 the exe was built from')
	p.add_argument('-runtime', help='the Csmith runtime the program was built with; the run\'s runtime/csmith if not given')
	p.add_argument('-steps', type=int, default=20, help='millions of steps a program may run on a target')
	p.add_argument('-commit', help='the commit the exe was built from, where -root has no git')
	sys.exit(CTriage(p.parse_args()).Go())


if __name__ == '__main__':
	main()
