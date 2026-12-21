"""Checks that CommonLibraries stands alone: no library, test or tool of it needs the HCP65 repository to build natively
(AssemblerLibPlan.txt step 7).  What needs HCP65's libraries is HCP65's, as its 65 suites are (Tests in ../HCP65).

    python3 CheckAlone.py
        Reads CommonLibraries' own files (git's list, else every file but the build folders) and says what reaches
        HCP65: a code file including an HCP65 library's header; a CMake file, property sheet, project, solution, card
        or run configuration naming an HCP65 folder.  None does: TestBaseLib's HCP65 build, which linked Libc65 and
        HCP65/User's start up, is HCP65's TestBaseLibHCP65 (AssemblerLibPlan.txt Q20).  Scripts and pages may name
        HCP65.
        Exits 1 if anything reaches it.
    python3 CheckAlone.py -build <dir> [-only Suite,...] [-jobs N]
        Copies CommonLibraries (the files git has, untracked ones too) into <dir>/CommonLibraries, with nothing beside
        it, checks the copy as above, then configures and builds each CMake project of the copy's Tests, Tools and
        CMake/Tests (Release, 64-bit, in <dir>/build/<name>) and runs each one's tests with ctest, BASELIB_BREAK=0.
        One line a project: built or not, its ctest result and its totals.  Exits 1 if any fails.  The builds are
        large: run it where there is memory to spare (on a small machine under a memory cap, -jobs 4).
"""
import os
import re
import shutil
import subprocess
import sys

COMMON = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
#HCP65's libraries (HCP65/Libraries and the emulator's HCP65Lib) and the folders of HCP65 a program includes from
#(User, Coprocessor, Kernal): a header of one included is HCP65 needed.
HCP65_LIBRARIES = ['Assembler65Lib', 'CppCompiler65Lib', 'Libc65', 'DeviceRomLib', 'HCP65Lib', 'User', 'Coprocessor',
				   'Kernal']
SKIPPED_FOLDERS = {'.git', 'Output', 'Post', 'x64', 'Win32', 'Debug', 'Release', '__pycache__', 'Listing'}
CODE = ('.h', '.hpp', '.cpp', '.c', '.inl', '.inc')
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]((?:\.\./)*)(%s)/' % '|'.join(HCP65_LIBRARIES))
INCLUDE_PATH = re.compile(r'^\s*#\s*include\s*[<"][^>"]*\bHCP65/')
FOLDER = re.compile(r'(^|[\\/"\'$})(;=>])HCP65[\\/]')


def OwnFiles(szRoot):
	#CommonLibraries' files, relative to it: git's (tracked, and untracked but not ignored), else every one.
	if os.path.isdir(os.path.join(szRoot, '.git')):
		szOut = subprocess.run(['git', '-C', szRoot, 'ls-files', '-co', '--exclude-standard', '-z'], capture_output=True, check=True).stdout
		return sorted(s for s in szOut.decode('utf-8').split('\0') if s and os.path.isfile(os.path.join(szRoot, s)))
	aszFiles = []
	for szDir, aszDirs, aszNames in os.walk(szRoot):
		aszDirs[:] = sorted(s for s in aszDirs if s not in SKIPPED_FOLDERS)
		aszFiles += [os.path.relpath(os.path.join(szDir, s), szRoot).replace(os.sep, '/') for s in sorted(aszNames)]
	return aszFiles


def Text(szPath):
	return open(szPath, encoding='utf-8-sig', errors='replace').read()


def CheckCode(szFile, szText, aszFaults):
	for iLine, szLine in enumerate(szText.split('\n'), 1):
		if INCLUDE.match(szLine) or INCLUDE_PATH.match(szLine):
			aszFaults.append('%s:%d: includes HCP65\'s %s' % (szFile, iLine, szLine.strip()))


def CheckCMake(szFile, szText, aszFaults):
	for iLine, szLine in enumerate(szText.split('\n'), 1):
		szCode = szLine.split('#', 1)[0]
		if FOLDER.search(szCode) or 'HCP65_LIBRARIES_DIR' in szCode:
			aszFaults.append('%s:%d: names HCP65: %s' % (szFile, iLine, szLine.strip()))


def CheckNamed(szFile, szText, aszFaults):
	#A project, sheet, solution, card or run configuration: an item, reference, include path or project row in HCP65.
	for cMatch in FOLDER.finditer(szText):
		iLine = szText.count('\n', 0, cMatch.start()) + 1
		aszFaults.append('%s:%d: names HCP65: %s' % (szFile, iLine, szText.split('\n')[iLine - 1].strip()))


def Check(szRoot):
	aszFaults = []
	for szFile in OwnFiles(szRoot):
		szPath = os.path.join(szRoot, szFile)
		szName = os.path.basename(szFile)
		if szFile.endswith(CODE):
			CheckCode(szFile, Text(szPath), aszFaults)
		elif szName == 'CMakeLists.txt' or szFile.endswith('.cmake'):
			CheckCMake(szFile, Text(szPath), aszFaults)
		elif szFile.endswith(('.props', '.vcxproj', '.vcxproj.filters', '.sln', '.hcp65card', '.hcp65run', '.hcp65solution')):
			CheckNamed(szFile, Text(szPath), aszFaults)
	return aszFaults


def Copy(szDir):
	szTo = os.path.join(szDir, 'CommonLibraries')
	if os.path.exists(szDir) and os.listdir(szDir):
		sys.exit(szDir + ' is not empty: give a new folder')
	for szFile in OwnFiles(COMMON):
		szDest = os.path.join(szTo, szFile)
		os.makedirs(os.path.dirname(szDest), exist_ok=True)
		shutil.copy2(os.path.join(COMMON, szFile), szDest)
	return szTo


def Projects(szRoot):
	aszProjects = []
	for szFolder in ['Tests', 'Tools', os.path.join('CMake', 'Tests')]:
		szPath = os.path.join(szRoot, szFolder)
		for szName in sorted(os.listdir(szPath)) if os.path.isdir(szPath) else []:
			if os.path.isfile(os.path.join(szPath, szName, 'CMakeLists.txt')):
				aszProjects.append((szName, os.path.join(szPath, szName)))
	return aszProjects


def Totals(szOutput):
	aszRun = re.findall(r'Total Tests Run: (\d+)', szOutput)
	aszFailed = re.findall(r'Total Failed: (\d+)', szOutput)
	return ('%s run, %s failed' % (aszRun[-1], aszFailed[-1])) if aszRun and aszFailed else ''


def Build(szDir, aszOnly, iJobs):
	szRoot = Copy(szDir)
	print('Copied CommonLibraries to %s, alone: %s' % (szRoot, ', '.join(sorted(os.listdir(szDir)))), flush=True)
	aszFaults = Check(szRoot)
	for szFault in aszFaults:
		print(szFault)
	bFailed = bool(aszFaults)
	cEnv = dict(os.environ, BASELIB_BREAK='0')
	for szName, szSource in Projects(szRoot):
		if aszOnly and szName not in aszOnly:
			continue
		szBuild = os.path.join(szDir, 'build', szName)
		szLog = os.path.join(szDir, 'build', szName + '.log')
		os.makedirs(os.path.dirname(szLog), exist_ok=True)
		with open(szLog, 'w') as cLog:
			iCode = subprocess.run(['cmake', '-S', szSource, '-B', szBuild, '-DCMAKE_BUILD_TYPE=Release', '-DBASELIB_64=ON'], stdout=cLog, stderr=subprocess.STDOUT).returncode
			if iCode == 0:
				iCode = subprocess.run(['cmake', '--build', szBuild, '-j', str(iJobs)], stdout=cLog, stderr=subprocess.STDOUT).returncode
		if iCode != 0:
			print('%-24s build FAILED (%s)' % (szName, szLog), flush=True)
			bFailed = True
			continue
		cRun = subprocess.run(['ctest', '--test-dir', szBuild, '-V'], capture_output=True, text=True, errors='replace', env=cEnv)
		open(szLog, 'a').write(cRun.stdout + cRun.stderr)
		bNoTests = 'No tests were found' in cRun.stdout + cRun.stderr
		print('%-24s built, %s %s' % (szName, 'no tests' if bNoTests else ('passed' if cRun.returncode == 0 else 'FAILED'), Totals(cRun.stdout)), flush=True)
		bFailed |= cRun.returncode != 0 and not bNoTests
	return bFailed


def main():
	aszArgs = sys.argv[1:]
	if aszArgs[:1] == ['-build'] and len(aszArgs) >= 2:
		aszOnly = []
		iJobs = 4
		i = 2
		while i < len(aszArgs):
			if aszArgs[i] == '-only' and i + 1 < len(aszArgs):
				aszOnly = aszArgs[i + 1].split(',')
			elif aszArgs[i] == '-jobs' and i + 1 < len(aszArgs):
				iJobs = int(aszArgs[i + 1])
			else:
				sys.exit(__doc__)
			i += 2
		sys.exit(1 if Build(os.path.abspath(aszArgs[1]), aszOnly, iJobs) else 0)
	if aszArgs:
		sys.exit(__doc__)
	aszFaults = Check(COMMON)
	for szFault in aszFaults:
		print(szFault)
	print('CommonLibraries: %s' % ('%d places need HCP65' % len(aszFaults) if aszFaults else 'nothing needs HCP65'))
	sys.exit(1 if aszFaults else 0)


if __name__ == '__main__':
	main()
