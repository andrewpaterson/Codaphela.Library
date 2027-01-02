# Sweep.py: the test sweep (Tests/TestSpeedPlan.txt step 5): every solution on the list built and its suites run, in
# Release|x64, Release|Win32 and Debug|x64, and Debug|Win32 for a solution that fails in a Release configuration, built
# as soon as it has failed (a builder of its own waits for those; -configs leaves Debug|Win32 out).
#
#   python Sweep.py [-only <text>,...] [-configs Release|x64,...] [-skip <suite>,...] [-new] [-builds N] [-cores N]
#
# An item is a solution in one configuration: built (MSBuild -m:2, with SweepBuild.props's changes), then its suites
# run.  Each configuration has a builder doing its items one after another, and up to -builds of them (3 unless given)
# build at once: two builds of one configuration would share the libraries' intermediate folders (BaseLib\Release\ and
# so on), two of different configurations don't.  A built item's suites run as soon as nothing else is running in their
# directories (a suite writes Log.txt and Output\ where it runs, so one suite's configurations take turns; a *65 suite's
# are its own and its non-65 suite's, which it copies) and the suites running weigh no more than -cores (DefaultCores()
# unless given: three quarters of the hardware threads, 12 of 16, leaving the rest for the builds and the machine's
# other work; a suite's weight is the processes or threads it runs, given by the sweep that has it).  An item's suites
# run one after another, but those the sweep says run together (TOGETHER: a *65 suite on its two processors) at the same
# time, each with its own log, and their weights added up.  Among the built items the one whose suites took longest last
# time runs first, and each configuration builds those first.  Builds wait for BUILD_FREE memory free and runs for
# RUN_FREE.  Each item's result is a line in Output/SweepResults.txt, and its build's log is Output/Builds/<item>.log;
# an item already there isn't done again, so a stopped sweep goes on where it was (-new starts again).  While
# Output/Sweep.pause exists the sweep starts no build and no suite, so another session can have the machine.  -only runs
# the items whose name has one of the texts in it; -skip leaves those suites out (their solutions are still built),
# saying so in the item's result.  -builds 1 -cores 1 does one thing at a time.
#
# This sweeps CommonLibraries' suites, for a CommonLibraries checked out alone.  HCP65's Tests/Sweep.py sweeps these
# and the rest (HCP65's, HCP65-IDE's, LogiCim's and HCP65-Sculpt's) as one sweep with this code, its results in its own
# Output (AssemblerLibPlan.txt Q21).  Don't run the two at once: they build the same libraries in the same intermediate
# folders.
import os, re, shutil, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUTPUT = os.path.join(HERE, "Output")
RESULTS = os.path.join(OUTPUT, "SweepResults.txt")
PAUSE = os.path.join(OUTPUT, "Sweep.pause")
MSBUILD = r"C:\Program Files (x86)\Microsoft Visual Studio\2019\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
RUN_PARALLEL = os.path.join(HERE, "RunParallel.py")
BUILD_PROPS = os.path.join(HERE, "SweepBuild.props")	#The sweep's builds' changes to Common.props (no browse information).
PARALLEL = []				#By exe: the suites run side by side in parts, by RunParallel.py, as many processes as their weight.
BUILD_FREE = 3 << 30		#A build needs this much memory free to start...
RUN_FREE = 2 << 30			#...and a suite this much.
WEIGHTS = {}				#By exe; 1 for the others.
PARALLEL_JOBS = 4			#RunParallel.py's processes for a suite with no weight.
#What a solution calls the projects' platforms, which MSBuild is given: a solution's configurations are names of its
#own (HCP65-IDE's ConfigurationsPlan.txt, C11-2).  The configurations here, and the folders the programs are built
#in, are the projects'.
SOLUTION_PLATFORMS = {"x64": "MSVC-x64", "Win32": "MSVC-x86"}
RELEASE = ["Release|x64", "Release|Win32"]
CONFIGS = RELEASE + ["Debug|x64"]
CONDITIONAL = "Debug|Win32"	#Only for a solution whose build or suite failed in a Release configuration (the user, 2026-11-18).
#Seconds the longest solutions' suites take (Release|x64), for the order until a sweep has kept its own.
DEFAULT_SECONDS = {}

sys.path.insert(0, os.path.dirname(RUN_PARALLEL))
from RunParallel import FreeMemory


#The list of what is tested (the user's, memory: test-sweep-howto): (solution, suites, configurations).  A suite is
#(name, the directory it runs in, its exe's name, its arguments).  A configuration list of None is every one.
def Suite(szRepo, szTest, aszArgs=None):
	return (szTest, os.path.join(ROOT, szRepo, "Tests", szTest, szTest), szTest, aszArgs or [])


#A suite that copies another suite's directory (HCP65's *65 suites, TestProject65CopyDirectory) doesn't run beside it.
COPIES = {}					#By exe.
#By exe: an item's suites of these run at the same time, each writing its own log (TESTLIB_LOG, SuiteLog), not one
#after another (a *65 suite on its two processors: they work in their own Output/<target>).  Not a PARALLEL suite's,
#whose parts' logs RunParallel.py adds up into Log.txt.
TOGETHER = []


def Configure(szOutput, dWeights, dSeconds, dCopies, aszParallel, aszTogether=()):
	#Another sweep's settings (HCP65's Tests/Sweep.py): where its results go, and its suites' weights, times, copies,
	#those RunParallel.py runs and those run together, added to these (its sweep has these suites too).
	global OUTPUT, RESULTS, PAUSE
	OUTPUT = szOutput
	RESULTS = os.path.join(OUTPUT, "SweepResults.txt")
	PAUSE = os.path.join(OUTPUT, "Sweep.pause")
	WEIGHTS.update(dWeights)
	DEFAULT_SECONDS.update(dSeconds)
	COPIES.update(dCopies)
	PARALLEL.extend(aszParallel)
	TOGETHER.extend(aszTogether)


def SuiteLog(sSuite, bTogether):
	#The log a suite writes where it runs: Log.txt, or its own (TestSupportLib65_816Log.txt) when it runs with others.
	return (re.sub(r"\W+", "_", sSuite[0]) + "Log.txt") if bTogether else "Log.txt"


def Together(aRun):
	#Which of an item's suites (those run, not skipped) run at the same time: those of a TOGETHER exe, if two or more.
	aiTogether = [i for i, sSuite in enumerate(aRun) if sSuite[2] in TOGETHER]
	return aiTogether if len(aiTogether) > 1 else []


def ItemWeight(aRun):
	#An item's weight: its heaviest suite's, or its together suites' added up if that is more.
	aiTogether = Together(aRun)
	return max([WEIGHTS.get(sSuite[2], 1) for sSuite in aRun] + [sum(WEIGHTS.get(aRun[i][2], 1) for i in aiTogether), 0])


def BuildsDir():
	#Each item's build log, MSBuild's at normal verbosity (what each project compiled): Output/Builds/<item>.log.
	return os.path.join(OUTPUT, "Builds")


def SuiteDirs(sSuite):
	#The directories a suite works in: the one it runs in, and the one it copies.
	asDirs = set([sSuite[1]])
	if sSuite[2] in COPIES:
		asDirs.add(Suite("CommonLibraries", COPIES[sSuite[2]])[1])
	return asDirs


def Items():
	aItems = []
	for szTest in ["TestBaseLib", "TestStandardLib", "TestSupportLib", "TestMicroprocessorLib", "TestInputLib", "TestThreadLib",
				   "TestWindowLib", "TestGerberLib", "TestJavaParserLib", "TestCppCompilerLib", "TestVulkanLib", "TestSceneViewLib",
				   "TestVulkanWindowLib", "TestEmulatorLib", "TestSoundLib"]:
		aszArgs = ["--test", "param1", "--param:2"] if szTest == "TestThreadLib" else []
		aItems.append((os.path.join(ROOT, "CommonLibraries", "Tests", szTest, szTest + ".sln"), [Suite("CommonLibraries", szTest, aszArgs)], None))
	return aItems


def Key(szSolution, szConfig):
	return "%s|%s" % (os.path.basename(szSolution), szConfig)


def Done():
	#What SweepResults.txt has: each item's line, and each suite's time (for the order).
	asLines = {}
	if os.path.exists(RESULTS):
		with open(RESULTS, encoding="utf-8") as f:
			for szLine in f:
				aszParts = szLine.rstrip("\n").split("\t")
				if len(aszParts) >= 3 and not szLine.startswith("#"):
					asLines[aszParts[0]] = aszParts[2]
	return asLines


def Seconds(szResult):
	#The time an item's suites took, from its result line (0 if it has none).
	return sum(int(x) for x in re.findall(r"failed \((\d+)s\)", szResult))


def Record(szKey, szBegan, szText):
	with open(RESULTS, "a", encoding="utf-8") as f:
		f.write("%s\t%s\t%s\n" % (szKey, szBegan, szText))
	print("%s\t%s" % (szKey, szText), flush=True)


def Say(szText):
	print("%s %s" % (time.strftime("%H:%M:%S"), szText), flush=True)


def WaitWhilePaused():
	if os.path.exists(PAUSE):
		Say("paused (%s)" % PAUSE)
		while os.path.exists(PAUSE):
			time.sleep(10)
		Say("going on")


def FindExe(szSolution, szConfig, szName):
	#Where MSBuild put a suite's exe: x64 builds under x64\, Win32 ones not.
	szBuild, szPlatform = szConfig.split("|")
	szDir = os.path.dirname(szSolution)
	for szPath in [os.path.join(szDir, "x64", szBuild, szName + ".exe"), os.path.join(szDir, szBuild, szName + ".exe"),
				   os.path.join(szDir, szName, "x64", szBuild, szName + ".exe"), os.path.join(szDir, szName, szBuild, szName + ".exe")]:
		if os.path.exists(szPath) and ((szPlatform == "x64") == ("\\x64\\" in szPath)):
			return szPath
	return None


class CSweep:
	def __init__(self, aOrder, iBuilds, iCores, aszSkip, aItems=None, asDone=None, szOnly=""):
		#aItems, the sweep's list, gives a solution failing in a Release configuration its Debug|Win32 item at once (one
		#of asDone, the items done before, isn't done again; szOnly is -only): None for none.
		self.aOrder = aOrder				#(key, solution, config, suites, seconds last time), each configuration's in the order they build.
		self.iBuilds = iBuilds				#Configurations building at once (-builds).
		self.iCores = iCores				#The weight of the suites running at once (-cores).
		self.aszSkip = aszSkip				#Suites left out (-skip).
		self.cLock = threading.Condition()
		self.iBuilding = 0					#Builds going on.
		self.aBuilt = []					#Built and waiting to run: (index, build result text, build began, ok).
		self.asRunDirs = set()				#The directories suites are running in.
		self.iWeight = 0					#The weight of the items running...
		self.iRunning = 0					#...and how many there are.
		self.iFinished = 0					#Items recorded.
		self.asFailed = set()				#Solutions that failed in a Release configuration.
		self.aItems = aItems
		self.asDone = asDone or {}
		self.szOnly = szOnly
		self.adQueues = {}					#By configuration: the items still to build, in order.
		for i, sItem in enumerate(aOrder):
			self.adQueues.setdefault(sItem[2], []).append(i)
		self.asConditional = set(sItem[1] for sItem in aOrder if sItem[2] == CONDITIONAL)	#Solutions given a Debug|Win32 item.
		self.iOpenRelease = sum(1 for sItem in aOrder if sItem[2] in RELEASE)				#Release items not recorded yet.

	def NextBuild(self, szConfig):
		#Under the lock: the configuration's next item to build, or None when it has no more.  The Debug|Win32 builder
		#waits while a Release item can still fail and give it one.
		while True:
			aiQueue = self.adQueues.get(szConfig)
			if aiQueue:
				return aiQueue.pop(0)
			if (szConfig != CONDITIONAL) or (self.aItems is None) or (self.iOpenRelease == 0):
				return None
			self.cLock.wait()

	def AddConditional(self, szSolution):
		#Under the lock: a solution that failed in a Release configuration gets its Debug|Win32 item, built next.
		if (self.aItems is None) or (szSolution in self.asConditional):
			return
		self.asConditional.add(szSolution)
		for sItem in Order([sItem for sItem in self.aItems if sItem[0] == szSolution], [CONDITIONAL], self.asDone, self.szOnly):
			self.adQueues.setdefault(CONDITIONAL, []).append(len(self.aOrder))
			self.aOrder.append(sItem)
			Say("%s: %s, as it failed in a Release configuration" % (sItem[0], CONDITIONAL))

	def Builder(self, szConfig):
		#One configuration's items, one after another.
		while True:
			with self.cLock:
				iItem = self.NextBuild(szConfig)
				if iItem is None:
					return
				while self.iBuilding >= self.iBuilds:
					self.cLock.wait()
				self.iBuilding += 1
			szKey, szSolution, szConfig, aSuites, _ = self.aOrder[iItem]
			szBegan = time.strftime("%Y-%m-%d %H:%M:%S")
			szText, bOk = "build FAILED (sweep error)", False
			try:
				WaitWhilePaused()
				while FreeMemory() < BUILD_FREE:
					time.sleep(5)
				szBuild, szPlatform = szConfig.split("|")
				szBegan = time.strftime("%Y-%m-%d %H:%M:%S")
				fStart = time.time()
				os.makedirs(BuildsDir(), exist_ok=True)
				szLog = os.path.join(BuildsDir(), szKey.replace("|", "-") + ".log")
				sResult = subprocess.run([MSBUILD, szSolution, "-m:2", "-nodeReuse:false", "-p:Configuration=" + szBuild, "-p:Platform=" + SOLUTION_PLATFORMS[szPlatform],
										  "-p:ForceImportBeforeCppTargets=" + BUILD_PROPS,
										  "-v:m", "-nologo", "-flp:LogFile=%s;Verbosity=normal;Encoding=UTF-8" % szLog],
										 capture_output=True, text=True, errors="replace")
				szOutput = sResult.stdout + sResult.stderr
				aszErrors = sorted(set(re.sub(r" \[.*", "", szLine).strip() for szLine in szOutput.splitlines() if " error " in szLine))
				bOk = sResult.returncode == 0
				szText = "build %s (%ds)%s" % ("ok" if bOk else "FAILED", time.time() - fStart,
											   (": " + " | ".join(szError[:160] for szError in aszErrors[:3])) if aszErrors else "")
				Say("%s: %s" % (szKey, szText.split(":")[0]))
			except Exception as e:
				szText = "build FAILED (sweep error: %s)" % e
			finally:
				with self.cLock:
					self.iBuilding -= 1
					self.aBuilt.append((iItem, szText, szBegan, bOk))
					self.cLock.notify_all()

	def Suites(self, iItem, bBuilt):
		#The suites an item runs in its configuration (none if its build failed), and those not skipped.
		szKey, szSolution, szConfig, aSuites, _ = self.aOrder[iItem]
		aRun = [sSuite for sSuite in aSuites if (len(sSuite) <= 4) or (szConfig in sSuite[4])] if bBuilt else []
		return aRun, [sSuite for sSuite in aRun if sSuite[0] not in self.aszSkip]

	def Pick(self):
		#The built item to run next, under the lock: the one whose suites took longest last time that can start now.
		if os.path.exists(PAUSE):
			return None
		bMemory = (self.iRunning == 0) or (FreeMemory() >= RUN_FREE)
		sPick = None
		for sBuilt in self.aBuilt:
			_, aRun = self.Suites(sBuilt[0], sBuilt[3])
			iWeight = ItemWeight(aRun)
			if aRun and (not bMemory or (self.iRunning and (self.iWeight + iWeight > self.iCores)) or any(SuiteDirs(sSuite) & self.asRunDirs for sSuite in aRun)):
				continue
			if (sPick is None) or (self.aOrder[sBuilt[0]][4] > self.aOrder[sPick[0][0]][4]):
				sPick = (sBuilt, aRun, iWeight)
		return sPick

	def RunSuite(self, szSolution, szConfig, sSuite, szLogName="Log.txt"):
		szName, szRunDir, szExe, aszArgs = sSuite[:4]
		szPath = FindExe(szSolution, szConfig, szExe)
		if not szPath:
			return "%s: no exe" % szName
		if szExe in PARALLEL:
			aszCommand = [sys.executable, RUN_PARALLEL, os.path.dirname(szRunDir), "-exe", szPath, "-jobs", str(WEIGHTS.get(szExe, PARALLEL_JOBS))]
		else:
			aszCommand = [szPath] + aszArgs
		asEnv = dict(os.environ)
		asEnv.pop("TESTLIB_LOG", None)
		if szLogName != "Log.txt":
			asEnv["TESTLIB_LOG"] = szLogName
		szLog = os.path.join(szRunDir, szLogName)
		if os.path.exists(szLog):
			os.remove(szLog)
		Say("start %s %s" % (szName, szConfig))
		fStart = time.time()
		sResult = subprocess.run(aszCommand, cwd=szRunDir, env=asEnv, capture_output=True, text=True, errors="replace")
		szText = ""
		if os.path.exists(szLog):
			with open(szLog, encoding="utf-8", errors="replace") as f:
				szText = f.read()
		sRun = re.search(r"Total Tests Run: (\d+)", szText)
		sFailed = re.search(r"Total Failed: (\d+)", szText)
		sFirst = re.search(r"^Failed: ([A-Z]:\S+ line \d+)", szText, re.M)
		szResult = "%s: exit %d, %s run, %s failed (%ds)%s" % (szName, sResult.returncode, sRun.group(1) if sRun else "?", sFailed.group(1) if sFailed else "?",
															   time.time() - fStart, (" first: " + sFirst.group(1)) if sFirst else "")
		Say("end %s %s" % (szConfig, szResult))
		return szResult

	def RunItem(self, sBuilt, aRun, iWeight):
		iItem, szText, szBegan, bBuilt = sBuilt
		szKey, szSolution, szConfig, aSuites, _ = self.aOrder[iItem]
		aszParts = [szText]
		bFailed = not bBuilt
		try:
			aSuites = self.Suites(iItem, bBuilt)[0]
			aszResults = ["%s: skipped" % sSuite[0] if sSuite[0] in self.aszSkip else None for sSuite in aSuites]
			aiRun = [i for i, szResult in enumerate(aszResults) if szResult is None]
			aiTogether = [aiRun[i] for i in Together([aSuites[i] for i in aiRun])]

			def RunOne(i):
				try:
					WaitWhilePaused()
					aszResults[i] = self.RunSuite(szSolution, szConfig, aSuites[i], SuiteLog(aSuites[i], i in aiTogether))
				except Exception as e:
					aszResults[i] = "%s: sweep error: %s" % (aSuites[i][0], e)

			aThreads = [threading.Thread(target=RunOne, args=(i,)) for i in aiTogether]
			for cThread in aThreads:
				cThread.start()
			for i in aiRun:
				if i not in aiTogether:
					RunOne(i)
			for cThread in aThreads:
				cThread.join()
			aszParts += aszResults
			bFailed |= any(not re.search(r"exit 0, \d+ run, 0 failed", aszResults[i]) for i in aiRun)
		except Exception as e:
			aszParts.append("sweep error: %s" % e)
			bFailed = True
		finally:
			with self.cLock:
				if bFailed and (szConfig in RELEASE):
					self.asFailed.add(szSolution)
					self.AddConditional(szSolution)
				if szConfig in RELEASE:
					self.iOpenRelease -= 1
				Record(szKey, szBegan, "; ".join(aszParts))
				for sSuite in aRun:
					self.asRunDirs -= SuiteDirs(sSuite)
				self.iWeight -= iWeight
				self.iRunning -= 1
				self.iFinished += 1
				self.cLock.notify_all()

	def Run(self):
		aszConfigs = []
		for sItem in self.aOrder:
			if sItem[2] not in aszConfigs:
				aszConfigs.append(sItem[2])
		if (self.aItems is not None) and (CONDITIONAL not in aszConfigs):
			aszConfigs.append(CONDITIONAL)
		aBuilders = [threading.Thread(target=self.Builder, args=(szConfig,)) for szConfig in aszConfigs]
		for cBuilder in aBuilders:
			cBuilder.start()
		aRunners = []
		with self.cLock:
			while self.iFinished < len(self.aOrder):
				sPick = self.Pick()
				if sPick is None:
					self.cLock.wait(5)	#Woken by a build or a run ending; the timeout looks at free memory and the pause again.
					continue
				sBuilt, aRun, iWeight = sPick
				self.aBuilt.remove(sBuilt)
				for sSuite in aRun:
					self.asRunDirs |= SuiteDirs(sSuite)
				self.iWeight += iWeight
				self.iRunning += 1
				cRunner = threading.Thread(target=self.RunItem, args=(sBuilt, aRun, iWeight))
				cRunner.start()
				aRunners.append(cRunner)
		for cThread in aBuilders + aRunners:
			cThread.join()


def Order(aItems, aszConfigs, asDone, szOnly):
	#The items to do in each configuration, the longest suites (by their last time) first.
	aOrder = []
	for szConfig in aszConfigs:
		aConfig = []
		for i, (szSolution, aSuites, aszItemConfigs) in enumerate(aItems):
			szKey = Key(szSolution, szConfig)
			if (aszItemConfigs and (szConfig not in aszItemConfigs)) or (szKey in asDone) or (szOnly and not any(szText in szKey for szText in szOnly.split(","))):
				continue
			iLast = max([Seconds(szResult) for szItemKey, szResult in asDone.items() if szItemKey.startswith(os.path.basename(szSolution) + "|")] +
						[DEFAULT_SECONDS.get(os.path.basename(szSolution), 0)])
			aConfig.append((-iLast, i, (szKey, szSolution, szConfig, aSuites, iLast)))
		aOrder += [sItem for _, _, sItem in sorted(aConfig)]
	return aOrder


def DefaultCores():
	#The weight of the suites run at once unless -cores is given: three quarters of the hardware threads (the user,
	#2026-12-10), at least one.
	return max(1, (os.cpu_count() or 4) * 3 // 4)


def Option(aszArgs, szName, szDefault):
	return aszArgs[aszArgs.index(szName) + 1] if szName in aszArgs else szDefault


def main(aItems=None):
	#aItems is another sweep's list (HCP65's Tests/Sweep.py), else CommonLibraries'.
	aszArgs = sys.argv[1:]
	szOnly = Option(aszArgs, "-only", "")
	aszConfigs = Option(aszArgs, "-configs", ",".join(CONFIGS)).split(",")
	aszSkip = [x for x in Option(aszArgs, "-skip", "").split(",") if x]
	iBuilds = int(Option(aszArgs, "-builds", "3"))
	iCores = int(Option(aszArgs, "-cores", str(DefaultCores())))
	os.makedirs(OUTPUT, exist_ok=True)
	if ("-new" in aszArgs) and os.path.exists(RESULTS):
		os.rename(RESULTS, RESULTS + time.strftime(".%Y%m%d-%H%M%S"))
		shutil.rmtree(BuildsDir(), ignore_errors=True)
	aItems = aItems if aItems is not None else Items()
	fBegan = time.time()
	asDone = Done()
	aOrder = Order(aItems, aszConfigs, asDone, szOnly)
	#Debug|Win32 for a solution that fails in a Release configuration, built as soon as it has failed (the user,
	#2026-12-10): those that failed in the sweep this one goes on from are on the list from the start.
	bConditional = "-configs" not in aszArgs
	if bConditional:
		asFailed = set()
		for szSolution, aSuites, aszItemConfigs in aItems:
			for szConfig in RELEASE:
				szResult = asDone.get(Key(szSolution, szConfig), "")
				if szResult and (("build FAILED" in szResult) or re.search(r"exit (?!0,)|\? run| [1-9]\d* failed", szResult)):
					asFailed.add(szSolution)
		aOrder += Order([sItem for sItem in aItems if sItem[0] in asFailed], [CONDITIONAL], asDone, szOnly)
	cSweep = CSweep(aOrder, iBuilds, iCores, aszSkip, aItems if bConditional else None, asDone, szOnly)
	Say("%d items, %d builds and %d cores at once" % (len(cSweep.aOrder), iBuilds, iCores))
	cSweep.Run()

	#The summary.
	asDone = Done()
	aszFailures = [szKey + ": " + szResult for szKey, szResult in sorted(asDone.items())
				   if ("build FAILED" in szResult) or re.search(r"exit (?!0,)|\? run| [1-9]\d* failed|no exe|sweep error", szResult)]
	with open(RESULTS, "a", encoding="utf-8") as f:
		f.write("# %s: this run %d s; %d items in all, %d failed\n" % (time.strftime("%Y-%m-%d %H:%M:%S"), time.time() - fBegan, len(asDone), len(aszFailures)))
	Say("done in %d s, %d items, %d failed" % (time.time() - fBegan, len(asDone), len(aszFailures)))
	for szFailure in aszFailures:
		print("  " + szFailure[:300])
	return 1 if aszFailures else 0


if __name__ == "__main__":
	sys.exit(main())
