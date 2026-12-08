#!/usr/bin/env python3
# difftest.py: differential testing of the compiler against g++ (CppCompilerLib/DifferentialTestingPlan.txt steps 4
# and 5).  Csmith writes random programs; gcc or g++ checks each is valid (-pedantic-errors), builds it -m32 at -O0
# and -O2 and runs it; TestCppCompilerLib (TEST_CPP_DIFFERENTIAL) builds it and runs it on the W65C816 and the
# 65C64; the checksums printed are compared.  README.md beside this says how to run it and what a run leaves.
#
#   python3 difftest.py -exe <TestCppCompilerLib> [-root <folder>] [-runs <folder>] [-seeds 1-100] [-sets a,b]
#                       [-langs c,cpp] [-jobs 12] [-steps 20] [-slow 0.1] [-min-free 50] [-commit <id>] [-hours <h>]
import argparse, csv, datetime, itertools, json, os, re, shutil, subprocess, sys, threading, time
from collections import Counter
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait

HERE = os.path.dirname(os.path.abspath(__file__))
CSMITH_INCLUDE = '/usr/include/csmith'				#libcsmith-dev's runtime headers.
CSMITH_HEADERS = ('csmith.h', 'random_inc.h', 'safe_math.h')
TARGETS = ('W65C816', '65C64')
NATIVE_TIMEOUT = 5									#Seconds a native program may run before it is dropped.
RUNNER_TIMEOUT = 600								#Seconds for one TestCppCompilerLib process, both targets.

#The option sets (DifferentialTestingPlan.txt question 10): a keeps everything Csmith writes, made for a 16 bit int
#so its bit-fields fit the W65C816's; b leaves out bit-fields, unions, volatiles and packed structs.  Floats are off
#by Csmith's default in both.
SETS = {
	'a': (['--no-argc'], 2),
	'b': (['--no-argc', '--no-bitfields', '--no-unions', '--no-volatiles', '--no-packed-struct'], 4),
}
CHECKSUM = re.compile(r'checksum = ([0-9A-F]{8})')


def Run(aszArgs, fTimeout, szCwd=None, dEnv=None):
	#(return code or 'timeout', stdout, stderr, seconds).
	fStart = time.time()
	try:
		c = subprocess.run(aszArgs, cwd=szCwd, env=dEnv, capture_output=True, timeout=fTimeout)
		return c.returncode, c.stdout.decode('latin-1'), c.stderr.decode('latin-1'), time.time() - fStart
	except subprocess.TimeoutExpired as e:
		return 'timeout', (e.stdout or b'').decode('latin-1'), (e.stderr or b'').decode('latin-1'), time.time() - fStart


def Checksum(szText):
	m = CHECKSUM.search(szText or '')
	return m.group(1) if m else None


def CopyRuntime(szDest):
	#Csmith's runtime headers from libcsmith-dev with the one change, and our platform_generic.h (question 14).
	os.makedirs(szDest)
	for szName in CSMITH_HEADERS:
		shutil.copy(os.path.join(CSMITH_INCLUDE, szName), szDest)
	szCsmith = os.path.join(szDest, 'csmith.h')
	with open(szCsmith, encoding='latin-1') as f:
		szText = f.read()
	szText = szText.replace('char* vname', 'const char* vname')		#A string literal is no char* in C++11.
	with open(szCsmith, 'w', encoding='latin-1') as f:
		f.write(szText)
	shutil.copy(os.path.join(HERE, 'platform_generic.h'), szDest)


def CopyTree(szRoot, szTree):
	#A private copy of the test's folder (CLAUDE.md: tests write in their folder), with the libraries it reads through
	#symbolic links to szRoot's; the copy's test folder, where the runner runs.
	szTestDir = os.path.join(szTree, 'CommonLibraries', 'Tests', 'TestCppCompilerLib', 'TestCppCompilerLib')
	shutil.copytree(os.path.join(szRoot, 'CommonLibraries', 'Tests', 'TestCppCompilerLib', 'TestCppCompilerLib'), szTestDir, ignore=shutil.ignore_patterns('Output'))
	os.symlink(os.path.join(szRoot, 'CommonLibraries', 'Libraries'), os.path.join(szTree, 'CommonLibraries', 'Libraries'))
	os.makedirs(os.path.join(szTree, 'HCP65'))
	os.symlink(os.path.join(szRoot, 'HCP65', 'Libraries'), os.path.join(szTree, 'HCP65', 'Libraries'))
	return szTestDir


def Compiler(szLang):
	return ['gcc', '-std=c99'] if szLang == 'c' else ['g++', '-std=c++14']


def Ours(szExe, szTestDir, szFile, szInclude, iSteps, szTargets=None, aszSwitches=()):
	#TestCppCompilerLib's TEST_CPP_DIFFERENTIAL on szFile, run in szTestDir: each target's JSON line, with its checksum.
	#aszSwitches: triage's environment variables (README.md's "The runner"), each set to 1.
	dEnv = dict(os.environ, TEST_CPP_DIFFERENTIAL=szFile, TEST_CPP_DIFFERENTIAL_INCLUDE=szInclude, TEST_CPP_DIFFERENTIAL_STEPS=str(iSteps), BASELIB_BREAK='0')
	if szTargets:
		dEnv['TEST_CPP_DIFFERENTIAL_TARGETS'] = szTargets
	for szSwitch in aszSwitches:
		dEnv[szSwitch] = '1'
	rc, out, err, t = Run([szExe], RUNNER_TIMEOUT, szTestDir, dEnv)
	dTargets = {}
	for szLine in out.splitlines():
		if szLine.startswith('{"target"'):
			d = json.loads(szLine)
			d['checksum'] = Checksum(d['console'])
			dTargets[d['target']] = d
	return {'rc': rc, 'wall_s': round(t, 2), 'stderr': err[-2000:], 'targets': dTargets}


def Outcome(dOurs, szTarget, szReference):
	#What a target did with a program whose native checksum is szReference.
	d = dOurs['targets'].get(szTarget)
	if d is None:
		return 'timeout' if dOurs['rc'] == 'timeout' else 'crashed'
	if d['how'] != 'ended':
		return d['how']
	if d['bad_accesses'] or d['frame_writes']:
		return 'bad stores'
	if d['checksum'] is None:
		return 'no checksum'
	return 'agrees' if d['checksum'] == szReference else 'differs'


def FirstError(dOurs, szTarget):
	#A refused target's first error, as Message gives it.
	return Message((dOurs['targets'][szTarget]['errors'].splitlines() or [''])[0])


def Message(szError):
	#An error without its place, the name it is about and its types: "Test.cpp (915, 37): ... [l_1363]" -> "...".
	szError = re.sub(r'^.*?\(\d+, \d+\): ', '', szError)
	szError = re.sub(r' \[[^\]]*\]$', '', szError)
	szError = re.sub(r'\b(unsigned |signed )?(char|short|int|long|long long)\b', 'T', szError)
	return szError.strip()


class CRun:
	def __init__(self, a):
		self.a = a
		self.szRoot = os.path.abspath(a.root)
		self.szRuns = os.path.abspath(os.path.expanduser(a.runs))
		self.szExe = os.path.abspath(a.exe)
		os.makedirs(self.szRuns, exist_ok=True)
		szDay = datetime.date.today().isoformat()
		n = 1
		while os.path.exists(os.path.join(self.szRuns, '%s-%d' % (szDay, n))):
			n += 1
		self.szDir = os.path.join(self.szRuns, '%s-%d' % (szDay, n))
		self.szRuntime = os.path.join(self.szDir, 'runtime', 'csmith')
		self.szTree = os.path.join(self.szDir, 'tree')
		self.szFailures = os.path.join(self.szDir, 'failures')
		self.cLock = threading.Lock()
		self.aszRefusals = set()		#(target, first error) pairs a kept program has shown (question 15).

	def Prepare(self):
		#The run's folder: Csmith's runtime with our header, a private copy of the test's folder (CLAUDE.md: tests
		#rewrite their folder's Output), a folder per set and language to generate in, each with its platform.info.
		CopyRuntime(self.szRuntime)
		self.szTestDir = CopyTree(self.szRoot, self.szTree)
		os.makedirs(self.szFailures)
		for szSet in self.a.sets:
			for szLang in self.a.langs:
				szGen = self.GenDir(szSet, szLang)
				os.makedirs(szGen)
				with open(os.path.join(szGen, 'platform.info'), 'w') as f:
					f.write('integer size = %d\npointer size = 4\n' % SETS[szSet][1])

	def GenDir(self, szSet, szLang):
		return os.path.join(self.szDir, 'gen', '%s-%s' % (szSet, szLang))

	def Native(self, szFile, szLang, szOpt, szWork):
		szExe = os.path.join(szWork, 'native' + szOpt)
		rc, out, err, fCompile = Run(Compiler(szLang) + ['-m32', szOpt, '-w', '-I' + self.szRuntime, szFile, '-o', szExe], 300)
		if rc != 0:
			return {'built': False, 'compile_s': round(fCompile, 3)}
		rc, out, err, fRun = Run([szExe], NATIVE_TIMEOUT)
		os.remove(szExe)
		return {'built': True, 'rc': rc, 'checksum': Checksum(out), 'compile_s': round(fCompile, 3), 'run_s': round(fRun, 3)}


	def One(self, tJob):
		szSet, szLang, iSeed = tJob
		szName = '%s-%s-%d' % (szSet, szLang, iSeed)
		szWork = os.path.join(self.szDir, 'work', szName)
		os.makedirs(szWork)
		szFile = os.path.join(szWork, 'p%d.%s' % (iSeed, szLang))
		d = {'set': szSet, 'lang': szLang, 'seed': iSeed, 'times': {}}

		aszArgs = ['csmith', '--seed', str(iSeed)] + SETS[szSet][0] + (['--lang-cpp', '--cpp11'] if szLang == 'cpp' else [])
		rc, out, err, t = Run(aszArgs, 120, self.GenDir(szSet, szLang))
		d['times']['generate'] = t
		d['lines'] = out.count('\n')
		if rc != 0:
			d['outcome'] = 'not generated'
			d['times']['strict'] = 0
			shutil.rmtree(szWork)
			return d
		with open(szFile, 'w', encoding='latin-1') as f:
			f.write(out)

		rc, out, err, t = Run(Compiler(szLang) + ['-m32', '-pedantic-errors', '-fsyntax-only', '-I' + self.szRuntime, szFile], 300)
		d['times']['strict'] = t
		d['valid'] = rc == 0
		if d['valid']:
			fStart = time.time()
			d['O0'] = self.Native(szFile, szLang, '-O0', szWork)
			if d['O0'].get('rc') == 0 and d['O0'].get('checksum') and d['O0']['run_s'] <= self.a.slow:
				d['O2'] = self.Native(szFile, szLang, '-O2', szWork)
			d['times']['native'] = time.time() - fStart

		if not d['valid']:
			d['outcome'] = 'not valid'
		elif not d['O0'].get('built') or d['O0'].get('rc') != 0 or not d['O0'].get('checksum'):
			d['outcome'] = 'native failed'
		elif d['O0']['run_s'] > self.a.slow:
			d['outcome'] = 'native slow'
		elif d['O2'].get('checksum') != d['O0']['checksum']:
			d['outcome'] = 'native O0 != O2'
		else:
			d['ours'] = Ours(self.szExe, self.szTestDir, szFile, self.szRuntime, self.a.steps)
			d['times']['ours'] = d['ours']['wall_s']
			d['targets'] = {t: Outcome(d['ours'], t, d['O0']['checksum']) for t in TARGETS}
			d['first_errors'] = {t: FirstError(d['ours'], t) for t in TARGETS if d['targets'][t] == 'refused'}
			d['outcome'] = 'agrees' if all(o == 'agrees' for o in d['targets'].values()) else 'failed'

		d['kept'] = d['outcome'] == 'failed' and self.Keep(d)
		if d['kept']:
			szKeep = os.path.join(self.szFailures, szName)
			os.makedirs(szKeep)
			shutil.move(szFile, szKeep)
			d['commit'] = self.szCommit
			with open(os.path.join(szKeep, 'outcome.json'), 'w') as f:
				json.dump(d, f, indent=1)
		shutil.rmtree(szWork)
		return d

	def Keep(self, d):
		#Whether a failing program keeps its folder (DifferentialTestingPlan.txt step 5, question 15): always for wrong
		#code, a crash, a hang, bad stores or no checksum; a program only refused keeps one if one of its first errors
		#is new to the run.  The rest are counted, by message, in summary.csv and report.txt.
		aszErrors = set(d['first_errors'].items())
		with self.cLock:
			bNew = not aszErrors <= self.aszRefusals
			self.aszRefusals |= aszErrors
		return bNew or any(o not in ('agrees', 'refused') for o in d['targets'].values())

	def CommitOf(self):
		if self.a.commit:
			return self.a.commit
		szRepo = os.path.join(self.szRoot, 'CommonLibraries')
		rc, out, err, t = Run(['git', '-C', szRepo, 'rev-parse', '--short', 'HEAD'], 60)
		if rc != 0:
			return 'unknown'
		rc2, out2, err2, t2 = Run(['git', '-C', szRepo, 'status', '--porcelain', '--untracked-files=no'], 60)
		return out.strip() + ('+uncommitted' if out2.strip() else '')

	def Go(self):
		a = self.a
		iFree = shutil.disk_usage(self.szRuns).free
		if iFree < a.min_free * (1 << 30):
			print('%.1f GB free in %s, less than the %d GB a run needs (-min-free)' % (iFree / (1 << 30), self.szRuns, a.min_free))
			return 2
		self.szCommit = self.CommitOf()
		self.Prepare()
		rc, out, err, t = Run(['csmith', '--version'], 60, self.szDir)
		if os.path.exists(os.path.join(self.szDir, 'platform.info')):
			os.remove(os.path.join(self.szDir, 'platform.info'))		#Csmith writes the host's where it runs.
		szCsmith = ' '.join(out.split())
		dRun = {'started': datetime.datetime.now().isoformat(timespec='seconds'), 'commit': self.szCommit, 'csmith': szCsmith, 'exe': self.szExe, 'root': self.szRoot,
				'seeds': a.seeds, 'sets': a.sets, 'langs': a.langs, 'jobs': a.jobs, 'steps_millions': a.steps, 'slow_s': a.slow}
		print('Run %s: commit %s, %s' % (self.szDir, self.szCommit, szCsmith), flush=True)

		#The seeds in order, each with every set and language; with -hours no program starts after that time, and an
		#open range ("1001-") runs until it.
		iFirst, szLast = a.seeds.split('-')
		iFirst = int(iFirst)
		cSeeds = itertools.count(iFirst) if szLast == '' else range(iFirst, int(szLast) + 1)
		iJobs = None if szLast == '' else (int(szLast) - iFirst + 1) * len(a.sets) * len(a.langs)
		cJobs = ((s, l, i) for i in cSeeds for s in a.sets for l in a.langs)
		fDeadline = time.time() + a.hours * 3600 if a.hours else None
		iLastSeed = None
		aszColumns = ['set', 'lang', 'seed', 'lines', 'outcome', 'kept', 'native', 'native_s'] + ['%s_%s' % (t, k) for t in TARGETS for k in ('outcome', 'checksum', 'steps', 'compile_s', 'first_error')] + ['runner_s', 'generate_s', 'strict_s', 'native_total_s']
		aResults = []
		fStart = time.time()
		with open(os.path.join(self.szDir, 'summary.csv'), 'w', newline='') as fCsv, ThreadPoolExecutor(a.jobs) as cPool:
			cWriter = csv.writer(fCsv)
			cWriter.writerow(aszColumns)
			setRunning = set()
			i = 0
			while True:
				#Twice the jobs in flight, so the pool never waits for the next to be submitted.
				while len(setRunning) < 2 * a.jobs and (fDeadline is None or time.time() < fDeadline):
					tJob = next(cJobs, None)
					if tJob is None:
						break
					iLastSeed = tJob[2]
					setRunning.add(cPool.submit(self.One, tJob))
				if not setRunning:
					break
				setDone, setRunning = wait(setRunning, return_when=FIRST_COMPLETED)
				for cFuture in setDone:
					d = cFuture.result()
					aResults.append(d)
					dO0 = d.get('O0', {})
					aRow = [d['set'], d['lang'], d['seed'], d['lines'], d['outcome'], 'yes' if d.get('kept') else '', dO0.get('checksum', ''), dO0.get('run_s', '')]
					for szTarget in TARGETS:
						dT = d.get('ours', {}).get('targets', {}).get(szTarget, {})
						aRow += [d.get('targets', {}).get(szTarget, ''), dT.get('checksum') or '', dT.get('steps', ''), dT.get('compile_s', ''), d.get('first_errors', {}).get(szTarget, '')]
					aRow += [d.get('ours', {}).get('wall_s', ''), round(d['times']['generate'], 3), round(d['times']['strict'], 3), round(d['times'].get('native', 0), 3)]
					cWriter.writerow(aRow)
					fCsv.flush()
					i += 1
					if i % 100 == 0:
						print('%d of %s' % (i, iJobs or 'until %s' % time.strftime('%H:%M', time.localtime(fDeadline))), flush=True)
		fWall = time.time() - fStart

		shutil.rmtree(os.path.join(self.szDir, 'gen'))
		shutil.rmtree(os.path.join(self.szDir, 'work'), ignore_errors=True)
		shutil.rmtree(self.szTree)
		dRun['finished'] = datetime.datetime.now().isoformat(timespec='seconds')
		dRun['seeds'] = '%d-%d' % (iFirst, iLastSeed) if iLastSeed is not None else a.seeds
		dRun['last_seed'] = iLastSeed
		dRun['hours'] = a.hours
		dRun['wall_s'] = round(fWall)
		with open(os.path.join(self.szDir, 'run.json'), 'w') as f:
			json.dump(dRun, f, indent=1)
		szReport = Report(aResults, dRun, self.szDir)
		with open(os.path.join(self.szDir, 'report.txt'), 'w') as f:
			f.write(szReport)
		print(szReport)
		return 0


def Percentile(a, f):
	a = sorted(a)
	return a[min(len(a) - 1, int(f * len(a)))] if a else 0


def Report(aResults, dRun, szDir):
	#The morning's report: programs by outcome, the targets' outcomes, the failures, where the time went, the disk.
	aszLines = []
	fWall = dRun['wall_s']
	aszLines.append('Differential run %s, commit %s, %s' % (os.path.basename(szDir), dRun['commit'], dRun['csmith']))
	aszLines.append('Seeds %s, sets %s, languages %s, %d jobs, %d million steps; %d programs in %d s (%.0f an hour)' % (dRun['seeds'], ','.join(dRun['sets']), ','.join(dRun['langs']), dRun['jobs'], dRun['steps_millions'], len(aResults), fWall, len(aResults) * 3600.0 / max(fWall, 1)))
	aszLines.append('')
	cOutcomes = Counter(d['outcome'] for d in aResults)
	aszLines.append('Programs: ' + ', '.join('%s %d' % (k, v) for k, v in cOutcomes.most_common()))
	aRan = [d for d in aResults if 'targets' in d]
	for szTarget in TARGETS:
		c = Counter(d['targets'][szTarget] for d in aRan)
		aszLines.append('  %s: %s' % (szTarget, ', '.join('%s %d' % (k, v) for k, v in c.most_common())))
	aszLines.append('')
	aszLines.append('Failures other than refusals (each kept in failures/<set>-<lang>-<seed>):')
	cRefused = {t: Counter() for t in TARGETS}
	dExample = {}
	for d in sorted(aRan, key=lambda d: (d['set'], d['lang'], d['seed'])):
		if d['outcome'] != 'failed':
			continue
		aszOdd = []
		for szTarget in TARGETS:
			szOutcome = d['targets'][szTarget]
			if szOutcome == 'refused':
				szMessage = d['first_errors'][szTarget]
				cRefused[szTarget][szMessage] += 1
				if d['kept'] or szMessage not in dExample:
					dExample[szMessage] = '%s-%s-%d' % (d['set'], d['lang'], d['seed'])
			elif szOutcome != 'agrees':
				aszOdd.append('%s %s' % (szTarget, szOutcome))
		if aszOdd:
			aszLines.append('  %s-%s-%d: %s' % (d['set'], d['lang'], d['seed'], '; '.join(aszOdd)))
	for szTarget in TARGETS:
		aszLines.append('  %s refused, by first error (one program each kept, as named):' % szTarget)
		for szMessage, i in cRefused[szTarget].most_common():
			aszLines.append('    %4d  %s (%s)' % (i, szMessage[:120], dExample[szMessage]))
	aszLines.append('')
	dTotals = Counter()
	for d in aResults:
		for k, v in d['times'].items():
			dTotals[k] += v
	fAll = sum(dTotals.values()) or 1
	aszLines.append('Time, summed over the jobs: ' + ', '.join('%s %.0f s (%.0f%%)' % (k, v, 100.0 * v / fAll) for k, v in dTotals.most_common()))
	for szTarget in TARGETS:
		aCompile = [d['ours']['targets'][szTarget]['compile_s'] for d in aRan if szTarget in d['ours']['targets']]
		aSteps = [d['ours']['targets'][szTarget]['steps'] for d in aRan if d['targets'][szTarget] == 'agrees']
		aszLines.append('  %s: compile s median %.2f, max %.2f; steps median %d, p99 %d, max %d' % (szTarget, Percentile(aCompile, 0.5), max(aCompile or [0]), Percentile(aSteps, 0.5), Percentile(aSteps, 0.99), max(aSteps or [0])))
	iBytes = 0
	for szPath, aszDirs, aszFiles in os.walk(szDir):
		iBytes += sum(os.path.getsize(os.path.join(szPath, f)) for f in aszFiles)
	aszLines.append('Disk: the run folder holds %.1f MB' % (iBytes / 1e6))
	return '\n'.join(aszLines) + '\n'


def main():
	p = argparse.ArgumentParser(description='Differential testing of the compiler against g++ (README.md).')
	p.add_argument('-exe', required=True, help='TestCppCompilerLib, a build with TEST_CPP_DIFFERENTIAL')
	p.add_argument('-root', default=os.path.normpath(os.path.join(HERE, '..', '..', '..', '..')), help='the folder holding CommonLibraries and HCP65 the exe was built from')
	p.add_argument('-runs', default='~/CodaphelaDiff/runs', help='where each run\'s folder is made')
	p.add_argument('-seeds', default='1-100', help='first-last')
	p.add_argument('-sets', default='a,b')
	p.add_argument('-langs', default='c,cpp')
	p.add_argument('-jobs', type=int, default=12)
	p.add_argument('-steps', type=int, default=20, help='millions of steps a program may run on a target')
	p.add_argument('-slow', type=float, default=0.1, help='seconds a program may run natively at -O0')
	p.add_argument('-min-free', dest='min_free', type=int, default=50, help='GB that must be free to start')
	p.add_argument('-commit', help='the commit the exe was built from, where -root has no git')
	p.add_argument('-hours', type=float, help='start no program after this many hours; needed for an open range of seeds, "1001-"')
	a = p.parse_args()
	if not re.fullmatch(r'\d+-\d*', a.seeds):
		p.error('-seeds is first-last, or first- with -hours')
	if a.seeds.endswith('-') and not a.hours:
		p.error('an open range of seeds needs -hours')
	a.sets = a.sets.split(',')
	a.langs = a.langs.split(',')
	for szSet in a.sets:
		if szSet not in SETS:
			p.error('no option set %s' % szSet)
	sys.exit(CRun(a).Go())


if __name__ == '__main__':
	main()
