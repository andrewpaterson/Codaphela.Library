#!/usr/bin/env python3
# reduce.py: a failing program kept by difftest.py, shrunk by cvise while it still fails the same way
# (CppCompilerLib/DifferentialTestingPlan.txt step 6).  README.md beside this says how to run it.
#
#   python3 reduce.py <run>/failures/<set>-<lang>-<seed> -exe <TestCppCompilerLib> [-target W65C816|65C64]
#                     [-root <folder>] [-jobs 12] [-hours 1] [-steps 20]
#   python3 reduce.py -test <reduce.json> <program>		(cvise's interestingness test; cvise runs it)
#
# The program's Csmith runtime is put into it first (its #include "..." lines that name a file of the run's runtime),
# so cvise shrinks the runtime too and the result stands alone.  The failure kept is the first target's that didn't
# agree (or -target's), and a smaller program is kept only if, on that target:
#   refused: gcc or g++ -pedantic-errors accepts it, clang finds nothing of the kinds below in it, and this
#     compiler refuses it with the same first error (difftest.Message's form);
#   anything else (differs, unfinished, stopped, bad stores, no checksum, crashed, timeout): it is valid as above;
#     gcc or g++ -m32 at -O0 and -O2, and clang -m32, build it with no warning of the kinds that hide undefined
#     behaviour, and run it to the same checksum within 5 s; and this compiler's outcome is the same (for differs, a
#     checksum other than the native one).  Last, as they are slowest: built with UBSan and ASan it runs clean to
#     the same checksum.  Reducers make undefined behaviour from defined programs, hence two compilers and both
#     sanitizers.
# Leaves reduced.<c|cpp> and reduce.json (what was kept, sizes, times) in the failure's folder; the work folder is
# deleted.
import argparse, json, os, re, shutil, signal, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import difftest

NATIVE_TIMEOUT = 5
GCC_WARNINGS = ['-Wall', '-Wextra', '-Werror=format', '-Werror=uninitialized', '-Werror=maybe-uninitialized', '-Werror=sequence-point', '-Werror=return-type',
				'-Werror=array-bounds', '-Werror=div-by-zero', '-Werror=shift-count-overflow', '-Werror=shift-negative-value',
				'-Werror=aggressive-loop-optimizations', '-Werror=stringop-overflow']
CLANG_WARNINGS = ['-Wall', '-Wextra', '-Werror=format', '-Werror=uninitialized', '-Werror=sometimes-uninitialized', '-Werror=conditional-uninitialized',
				  '-Werror=unsequenced', '-Werror=return-type', '-Werror=array-bounds', '-Werror=division-by-zero',
				  '-Werror=shift-count-overflow', '-Werror=shift-negative-value']
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"\s*$')


def Inline(szText, szRuntime, aszOpen=()):
	#szText with each #include "x" whose x is in szRuntime replaced by x's text, at every #include (the headers'
	#guards keep a second copy empty, and a copy in a dead branch mustn't stand for the live one); the others (in
	#branches for platforms nobody defines) are left for cvise to remove.  aszOpen: the files being inlined, so a
	#file including itself isn't followed.
	aszLines = []
	for szLine in szText.splitlines():
		m = INCLUDE.match(szLine)
		szPath = os.path.join(szRuntime, m.group(1)) if m else None
		if szPath and os.path.exists(szPath) and m.group(1) not in aszOpen:
			with open(szPath, encoding='latin-1') as f:
				aszLines.append(Inline(f.read(), szRuntime, aszOpen + (m.group(1),)))
		else:
			aszLines.append(szLine)
	return '\n'.join(aszLines)


def Native(aszCompiler, szFile, szExe, aszOptions):
	#The checksum szFile prints built with aszCompiler, or None if it doesn't build, warns, fails or runs too long.
	szExe = os.path.abspath(szExe)
	rc, out, err, t = difftest.Run(aszCompiler + ['-m32'] + aszOptions + [szFile, '-o', szExe], 300)
	if rc != 0:
		return None
	rc, out, err, t = difftest.Run([szExe], NATIVE_TIMEOUT, dEnv=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
	if rc != 0 or err.strip():
		return None
	return difftest.Checksum(out)


def Test(szConfig, szFile):
	#cvise's test: '' if szFile (in the current folder) still fails as the config says, else the check it failed.
	with open(szConfig) as f:
		d = json.load(f)
	szFile = os.path.abspath(szFile)
	szLang = d['lang']
	aszCompiler = difftest.Compiler(szLang)
	rc, out, err, t = difftest.Run(aszCompiler + ['-m32', '-pedantic-errors', '-fsyntax-only', szFile], 300)
	if rc != 0:
		return 'not valid (-pedantic-errors): ' + (err.splitlines() or [''])[0]
	aszClang = ['clang-18', '-std=c99'] if szLang == 'c' else ['clang-18', '-x', 'c++', '-std=c++14']
	if d['kind'] == 'refused':
		#clang's warnings that hide undefined behaviour, without building: an index past an array a reduced
		#program's initialiser makes, which -pedantic-errors doesn't see.
		rc, out, err, t = difftest.Run(aszClang + ['-m32', '-fsyntax-only'] + CLANG_WARNINGS + [szFile], 300)
		if rc != 0:
			return 'clang with warnings: ' + (err.splitlines() or [''])[0]
	szReference = None
	if d['kind'] != 'refused':
		szReference = Native(aszCompiler, szFile, 'n0', ['-O0', '-w'])
		if szReference is None:
			return 'native -O0 failed'

	dOurs = difftest.Ours(d['exe'], d['test_dir'], szFile, d['include'], d['steps'], d['target'])
	if d['kind'] == 'refused':
		if difftest.Outcome(dOurs, d['target'], None) != 'refused':
			return 'not refused'
		szMessage = difftest.FirstError(dOurs, d['target'])
		return '' if szMessage == d['message'] else 'refused with another first error: ' + szMessage
	szOutcome = difftest.Outcome(dOurs, d['target'], szReference)
	if szOutcome != d['kind']:
		return 'the target\'s outcome is ' + szOutcome

	for szCheck, aszC, aszOptions in (('-O2 with warnings', aszCompiler, ['-O2'] + GCC_WARNINGS), ('clang with warnings', aszClang, ['-O1'] + CLANG_WARNINGS),
									  ('UBSan and ASan', aszCompiler, ['-O0', '-w', '-fsanitize=undefined,address', '-fno-sanitize-recover=all'])):
		if Native(aszC, szFile, 'n1', aszOptions) != szReference:
			return szCheck + ' failed or printed another checksum'
	return ''


def KillGroup(cProcess):
	try:
		os.killpg(cProcess.pid, signal.SIGTERM)
		cProcess.wait(30)
	except (ProcessLookupError, subprocess.TimeoutExpired):
		os.killpg(cProcess.pid, signal.SIGKILL)


def Reduce(a):
	szFailure = os.path.abspath(a.failure)
	with open(os.path.join(szFailure, 'outcome.json')) as f:
		dOutcome = json.load(f)
	szLang = dOutcome['lang']
	aszPrograms = [x for x in os.listdir(szFailure) if x.startswith('p') and x.endswith('.' + szLang)]
	if len(aszPrograms) != 1:
		print('%s: no program p<seed>.%s' % (szFailure, szLang))
		return 2
	szTarget = a.target or next(t for t in difftest.TARGETS if dOutcome['targets'][t] != 'agrees')
	szKind = dOutcome['targets'][szTarget]
	if szKind == 'agrees':
		print('%s agrees on %s: nothing to reduce' % (szFailure, szTarget))
		return 2
	szRuntime = os.path.abspath(a.runtime or os.path.join(szFailure, '..', '..', 'runtime', 'csmith'))

	szWork = os.path.join(szFailure, 'reduce')
	shutil.rmtree(szWork, ignore_errors=True)
	os.makedirs(szWork)
	szTestDir = difftest.CopyTree(os.path.abspath(a.root), os.path.join(szWork, 'tree'))
	with open(os.path.join(szFailure, aszPrograms[0]), encoding='latin-1') as f:
		szText = Inline(f.read(), szRuntime) + '\n'
	szFile = os.path.join(szWork, 'reduced.' + szLang)
	with open(szFile, 'w', encoding='latin-1') as f:
		f.write(szText)
	dConfig = {'lang': szLang, 'kind': szKind, 'target': szTarget, 'exe': os.path.abspath(a.exe), 'test_dir': szTestDir,
			   'include': szRuntime, 'steps': a.steps,
			   'message': dOutcome.get('first_errors', {}).get(szTarget) if szKind == 'refused' else None}
	szConfig = os.path.join(szWork, 'reduce.json')
	with open(szConfig, 'w') as f:
		json.dump(dConfig, f, indent=1)
	szScript = os.path.join(szWork, 'test.sh')
	with open(szScript, 'w') as f:
		f.write('#!/bin/sh\nexec python3 %s -test %s %s\n' % (os.path.abspath(__file__), szConfig, os.path.basename(szFile)))
	os.chmod(szScript, 0o755)

	dResult = {'program': aszPrograms[0], 'target': szTarget, 'kind': szKind, 'message': dConfig['message'],
			   'started': time.strftime('%Y-%m-%dT%H:%M:%S'), 'lines_before': szText.count('\n'), 'bytes_before': len(szText)}
	fStart = time.time()
	cWithIt = subprocess.run([sys.executable, os.path.abspath(__file__), '-test', szConfig, szFile], cwd=szWork, capture_output=True, text=True, errors='replace')
	dResult['first_test_s'] = round(time.time() - fStart, 1)
	if cWithIt.returncode != 0:
		dResult['result'] = 'not reduced: the program as it is fails the test (%s)' % (cWithIt.stderr.strip()[-500:] or cWithIt.returncode)
	else:
		print('Reducing %s (%s on %s), %d lines; at most %g hours' % (szFailure, szKind, szTarget, dResult['lines_before'], a.hours), flush=True)
		with open(os.path.join(szWork, 'cvise.log'), 'w') as fLog:
			cProcess = subprocess.Popen(['cvise', '--n', str(a.jobs), '--timeout', '600', '--tidy', szScript, os.path.basename(szFile)], cwd=szWork, stdout=fLog, stderr=subprocess.STDOUT, start_new_session=True)
			try:
				cProcess.wait(a.hours * 3600)
				dResult['result'] = 'reduced' if cProcess.returncode == 0 else 'cvise failed (%d): see the log' % cProcess.returncode
			except subprocess.TimeoutExpired:
				KillGroup(cProcess)
				dResult['result'] = 'stopped at the time limit: the smallest program so far'
		with open(os.path.join(szWork, 'cvise.log')) as f:
			dResult['cvise_log_tail'] = f.read()[-1500:]
	dResult['seconds'] = round(time.time() - fStart)
	with open(szFile, encoding='latin-1') as f:
		szReduced = f.read()
	dResult['lines_after'] = szReduced.count('\n')
	dResult['bytes_after'] = len(szReduced)
	shutil.copy(szFile, os.path.join(szFailure, 'reduced.' + szLang))
	with open(os.path.join(szFailure, 'reduce.json'), 'w') as f:
		json.dump(dResult, f, indent=1)
	shutil.rmtree(szWork)
	print('%s: %s; %d lines to %d in %d s' % (os.path.basename(szFailure), dResult['result'], dResult['lines_before'], dResult['lines_after'], dResult['seconds']))
	return 0


def main():
	if len(sys.argv) == 4 and sys.argv[1] == '-test':
		szFailed = Test(sys.argv[2], sys.argv[3])
		if szFailed:
			sys.stderr.write(szFailed + '\n')
		sys.exit(1 if szFailed else 0)
	p = argparse.ArgumentParser(description='A failing program shrunk by cvise (README.md).')
	p.add_argument('failure', help='a failure\'s folder, <run>/failures/<set>-<lang>-<seed>')
	p.add_argument('-exe', required=True, help='TestCppCompilerLib, the build the failure was found with')
	p.add_argument('-target', choices=difftest.TARGETS, help='the target whose failure is kept; the first that failed if not given')
	p.add_argument('-root', default=os.path.normpath(os.path.join(HERE, '..', '..', '..', '..')), help='the folder holding CommonLibraries and HCP65 the exe was built from')
	p.add_argument('-runtime', help='the Csmith runtime the program was built with; the run\'s runtime/csmith if not given')
	p.add_argument('-jobs', type=int, default=12)
	p.add_argument('-hours', type=float, default=1)
	p.add_argument('-steps', type=int, default=20, help='millions of steps a program may run on the target')
	sys.exit(Reduce(p.parse_args()))


if __name__ == '__main__':
	main()
