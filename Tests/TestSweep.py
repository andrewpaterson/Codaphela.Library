# TestSweep.py: tests of Sweep.py's scheduling, with stand-ins for MSBuild and the suites (nothing is built or run):
#
#   python -B TestSweep.py
#
# A stand-in build takes a moment and fails for the solutions a test says; a stand-in suite takes the time a test
# gives it and writes the totals a TestLib log has where it runs, in the log TESTLIB_LOG names (Log.txt without it).
import contextlib, io, os, shutil, subprocess, sys, tempfile, threading, time, unittest, unittest.mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import Sweep


class CStandIns:
	#What the stand-ins did: each build and suite run with when it began and ended, and the logs written.
	def __init__(self, asFailBuilds, dSeconds):
		self.asFailBuilds = asFailBuilds	#(solution's name, configuration) whose builds fail.
		self.dSeconds = dSeconds			#Seconds a suite (by its name and arguments) runs, 0.05 if not given.
		self.aRuns = []						#(what, configuration, began, ended).
		self.aszLogs = []
		self.aszBuildCommands = []
		self.cLock = threading.Lock()

	def Run(self, aszCommand, cwd=None, env=None, **_):
		fBegan = time.time()
		if aszCommand[0] == Sweep.MSBUILD:
			szConfig = [x for x in aszCommand if x.startswith("-p:Configuration=")][0].split("=")[1]
			szPlatform = {"MSVC-x64": "x64", "MSVC-x86": "Win32"}[[x for x in aszCommand if x.startswith("-p:Platform=")][0].split("=")[1]]
			szWhat = "build " + os.path.basename(aszCommand[1])
			self.aszBuildCommands.append(aszCommand)
			szKey = szConfig + "|" + szPlatform
			time.sleep(0.05)
			iCode = 1 if (os.path.basename(aszCommand[1]), szKey) in self.asFailBuilds else 0
			szOutput = "x.cpp(1): error C2065: stand-in\n" if iCode else ""
		else:
			szWhat = " ".join([os.path.basename(aszCommand[0])] + aszCommand[1:])
			szKey = ""
			time.sleep(self.dSeconds.get(szWhat, 0.05))
			szLog = (env or {}).get("TESTLIB_LOG", "Log.txt")
			with open(os.path.join(cwd, szLog), "w") as f:
				f.write("Total Tests Run: 5\nTotal Failed: 0\n")
			with self.cLock:
				self.aszLogs.append(szLog)
			iCode, szOutput = 0, ""
		with self.cLock:
			self.aRuns.append((szWhat, szKey, fBegan, time.time()))
		return subprocess.CompletedProcess(aszCommand, iCode, szOutput, "")

	def Find(self, szWhat, szConfig=None):
		aFound = [sRun for sRun in self.aRuns if sRun[0] == szWhat and (szConfig is None or sRun[1] == szConfig)]
		assert len(aFound) == 1, (szWhat, szConfig, self.aRuns)
		return aFound[0]


class TestSweep(unittest.TestCase):
	def setUp(self):
		self.szDir = tempfile.mkdtemp(prefix="TestSweep")
		self.sSaved = (Sweep.subprocess.run, Sweep.FindExe, Sweep.FreeMemory, Sweep.OUTPUT, dict(Sweep.WEIGHTS), list(Sweep.TOGETHER), list(Sweep.PARALLEL))
		Sweep.Configure(os.path.join(self.szDir, "Output"), {}, {}, {}, [])
		os.makedirs(Sweep.OUTPUT)
		Sweep.FindExe = lambda szSolution, szConfig, szName: szName
		Sweep.FreeMemory = lambda: 1 << 40

	def tearDown(self):
		Sweep.subprocess.run, Sweep.FindExe, Sweep.FreeMemory, szOutput, dWeights, aszTogether, aszParallel = self.sSaved
		Sweep.Configure(szOutput, {}, {}, {}, [])
		Sweep.WEIGHTS.clear()
		Sweep.WEIGHTS.update(dWeights)
		Sweep.TOGETHER[:] = aszTogether
		Sweep.PARALLEL[:] = aszParallel
		shutil.rmtree(self.szDir, ignore_errors=True)

	def Solution(self, szName, aSuites, aszConfigs=None):
		#An item: a solution whose suites (name, exe, arguments) run in a folder of their own.
		szRunDir = os.path.join(self.szDir, szName)
		os.makedirs(szRunDir, exist_ok=True)
		return (os.path.join(self.szDir, szName + ".sln"), [(szSuite, szRunDir, szExe, aszArgs) for szSuite, szExe, aszArgs in aSuites], aszConfigs)

	def Sweep(self, aItems, aszArgs, cStandIns):
		Sweep.subprocess.run = cStandIns.Run
		aszArgv = sys.argv
		sys.argv = ["Sweep.py"] + aszArgs
		try:
			iCode = Sweep.main(aItems)
		finally:
			sys.argv = aszArgv
		return iCode, Sweep.Done()

	def testTogetherSuitesRunAtOnce(self):
		#A *65 suite's two processors (TOGETHER) run at the same time, each with its own log, and both are recorded.
		Sweep.TOGETHER.append("TestA65")
		Sweep.WEIGHTS.update({"TestA65": 4})
		cStandIns = CStandIns(set(), {"TestA65": 1.0, "TestA65 816": 1.0})
		aItems = [self.Solution("TestA65", [("TestA65", "TestA65", []), ("TestA65 816", "TestA65", ["816"])], ["Release|x64"])]
		iCode, asDone = self.Sweep(aItems, ["-configs", "Release|x64"], cStandIns)
		self.assertEqual(0, iCode)
		s65C64, s816 = cStandIns.Find("TestA65"), cStandIns.Find("TestA65 816")
		self.assertLess(max(s65C64[2], s816[2]), min(s65C64[3], s816[3]))	#Each began before the other ended.
		self.assertEqual(["TestA65Log.txt", "TestA65_816Log.txt"], sorted(cStandIns.aszLogs))
		self.assertEqual("build ok (0s); TestA65: exit 0, 5 run, 0 failed (1s); TestA65 816: exit 0, 5 run, 0 failed (1s)", asDone["TestA65.sln|Release|x64"])

	def testSuitesNotTogetherTakeTurns(self):
		#An item's other suites run one after another, in Log.txt, and in the order they are listed.
		cStandIns = CStandIns(set(), {"TestB": 0.3, "TestC": 0.3})
		aItems = [self.Solution("TestBC", [("TestB", "TestB", []), ("TestC", "TestC", [])], ["Release|x64"])]
		iCode, asDone = self.Sweep(aItems, ["-configs", "Release|x64"], cStandIns)
		self.assertEqual(0, iCode)
		self.assertLessEqual(cStandIns.Find("TestB")[3], cStandIns.Find("TestC")[2])
		self.assertEqual(["Log.txt", "Log.txt"], cStandIns.aszLogs)
		self.assertRegex(asDone["TestBC.sln|Release|x64"], r"; TestB: exit 0.*; TestC: exit 0")

	def testBuildsTakeSweepBuildProps(self):
		#Every build reads SweepBuild.props after the projects (no browse information), which is there and turns it off.
		cStandIns = CStandIns(set(), {})
		self.Sweep([self.Solution("TestB", [("TestB", "TestB", [])], ["Release|x64", "Debug|x64"])], [], cStandIns)
		self.assertEqual(2, len(cStandIns.aszBuildCommands))
		for aszCommand in cStandIns.aszBuildCommands:
			self.assertIn("-p:ForceImportBeforeCppTargets=" + Sweep.BUILD_PROPS, aszCommand)
		with open(Sweep.BUILD_PROPS, encoding="utf-8") as f:
			szProps = f.read()
		self.assertIn("<BrowseInformation>false</BrowseInformation>", szProps)
		self.assertIn("<PreserveSbr>false</PreserveSbr>", szProps)

	def testItemWeight(self):
		#Suites run together weigh what they add up to; others what the heaviest weighs.
		Sweep.TOGETHER.append("TestA65")
		Sweep.WEIGHTS.update({"TestA65": 4, "TestD": 6})
		sA, sA816, sD = ("TestA65", "", "TestA65", []), ("TestA65 816", "", "TestA65", ["816"]), ("TestD", "", "TestD", [])
		self.assertEqual(8, Sweep.ItemWeight([sA, sA816]))
		self.assertEqual(4, Sweep.ItemWeight([sA]))
		self.assertEqual(6, Sweep.ItemWeight([sD]))
		self.assertEqual(8, Sweep.ItemWeight([sA, sA816, sD]))
		self.assertEqual(0, Sweep.ItemWeight([]))

	def testDebugWin32AsSoonAsReleaseFails(self):
		#A solution failing in Release builds its Debug|Win32 item at once, while another's Release suite still runs.
		cStandIns = CStandIns({("TestE.sln", "Release|x64")}, {"TestF": 1.5})
		aItems = [self.Solution("TestE", [("TestE", "TestE", [])], ["Release|x64", "Debug|Win32"]),
				  self.Solution("TestF", [("TestF", "TestF", [])], ["Release|x64"])]
		iCode, asDone = self.Sweep(aItems, [], cStandIns)
		self.assertEqual(1, iCode)
		self.assertLess(cStandIns.Find("build TestE.sln", "Debug|Win32")[2], cStandIns.Find("TestF")[3])
		self.assertRegex(asDone["TestE.sln|Release|x64"], r"^build FAILED")
		self.assertEqual("build ok (0s); TestE: exit 0, 5 run, 0 failed (0s)", asDone["TestE.sln|Debug|Win32"])
		self.assertNotIn("TestF.sln|Debug|Win32", asDone)

	def testDebugWin32ForEarlierFailures(self):
		#A sweep going on from one that saw a solution fail builds that solution's Debug|Win32, not its Release again.
		with open(Sweep.RESULTS, "w", encoding="utf-8") as f:
			f.write("TestE.sln|Release|x64\t2026-12-10 08:00:00\tbuild ok (1s); TestE: exit 1, 5 run, 1 failed (1s)\n")
		cStandIns = CStandIns(set(), {})
		aItems = [self.Solution("TestE", [("TestE", "TestE", [])], ["Release|x64", "Debug|Win32"])]
		iCode, asDone = self.Sweep(aItems, [], cStandIns)
		self.assertEqual(1, iCode)	#The earlier failure is still in the results.
		self.assertEqual(["build TestE.sln", "TestE"], [sRun[0] for sRun in cStandIns.aRuns])
		self.assertEqual("Debug|Win32", cStandIns.aRuns[0][1])

	def testNoDebugWin32(self):
		#Nothing failing builds no Debug|Win32 item; nor does a failure with -configs given.
		cStandIns = CStandIns(set(), {})
		aItems = [self.Solution("TestE", [("TestE", "TestE", [])], ["Release|x64", "Debug|Win32"])]
		iCode, asDone = self.Sweep(aItems, [], cStandIns)
		self.assertEqual((0, ["TestE.sln|Release|x64"]), (iCode, sorted(asDone)))
		cStandIns = CStandIns({("TestG.sln", "Release|x64")}, {})
		aItems = [self.Solution("TestG", [("TestG", "TestG", [])], ["Release|x64", "Debug|Win32"])]
		iCode, asDone = self.Sweep(aItems, ["-configs", "Release|x64"], cStandIns)
		self.assertEqual(["TestE.sln|Release|x64", "TestG.sln|Release|x64"], sorted(asDone))

	def testDefaultCores(self):
		#-cores is three quarters of the hardware threads unless given, at least one.
		for iThreads, iCores in [(16, 12), (8, 6), (4, 3), (2, 1), (1, 1), (None, 3)]:
			with unittest.mock.patch("os.cpu_count", return_value=iThreads):
				self.assertEqual(iCores, Sweep.DefaultCores())
		aItems = [self.Solution("TestB", [("TestB", "TestB", [])], ["Release|x64"])]
		for aszArgs, szSays in [([], "6 cores at once"), (["-cores", "2"], "2 cores at once")]:
			cOutput = io.StringIO()
			with unittest.mock.patch("os.cpu_count", return_value=8), contextlib.redirect_stdout(cOutput):
				self.Sweep(aItems, aszArgs + ["-new"], CStandIns(set(), {}))
			self.assertIn(szSays, cOutput.getvalue())


if __name__ == "__main__":
	unittest.main()
