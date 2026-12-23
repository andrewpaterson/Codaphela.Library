# TestAnalysisHook.py: tests of analysis_hook.py's choice of solutions and what it says it didn't analyse, over small
# solutions written in a temporary folder (hcp65index isn't run):
#
#   python -B TestAnalysisHook.py
import os, subprocess, sys, tempfile, unittest, unittest.mock
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import analysis_hook


class CTestAnalysisHook(unittest.TestCase):
	def setUp(self):
		self.cFolder = tempfile.TemporaryDirectory()
		self.addCleanup(self.cFolder.cleanup)
		self.cRoot = Path(self.cFolder.name)
		self.aszSolutions = []
		for cPatch in (unittest.mock.patch.object(analysis_hook, "ROOT", self.cRoot),
					   unittest.mock.patch.object(analysis_hook, "every_solution", lambda: self.aszSolutions)):
			cPatch.start()
			self.addCleanup(cPatch.stop)
		self.Solution("App.sln", {"Base": ["Base.cpp", "Base.h"], "App": ["App.cpp"]})
		self.Solution("Tool.sln", {"Base": ["Base.cpp", "Base.h"], "Tool": ["Tool.cpp"]})
		self.Solution("TestRaster.sln", {"Base": ["Base.cpp", "Base.h"], "Raster": ["Raster.cpp"], "TestRaster": ["TestRaster.cpp"]})
		self.Solution("Emulator.sln", {"Base": ["Base.cpp", "Base.h"], "Raster": ["Raster.cpp"], "Emulator": ["Emulator.cpp", "Extra.cpp", "More.cpp"]})

	#A solution of the projects, each in its own folder with its files, listed as Visual Studio does (in another case).
	def Solution(self, szName, dProjects):
		aszLines = []
		for szProject, aszFiles in dProjects.items():
			cFolder = self.cRoot / "Lib" / szProject
			cFolder.mkdir(parents=True, exist_ok=True)
			szItems = "".join('<ClCompile Include="..\\%s\\%s" />\n' % (szProject.upper(), szFile) for szFile in aszFiles)
			(cFolder / (szProject + ".vcxproj")).write_text(szItems, encoding="utf-8-sig")
			aszLines.append('Project("{0}") = "%s", "Lib\\%s\\%s.vcxproj", "{1}"\n' % (szProject, szProject, szProject))
		(self.cRoot / szName).write_text("".join(aszLines))
		self.aszSolutions.append(szName)

	def Choose(self, *aszChanged):
		return analysis_hook.choose_solutions(["App.sln", "Tool.sln"], list(aszChanged))

	def testUsualOnly(self):
		self.assertEqual((["App.sln", "Tool.sln"], []), self.Choose("Lib/Base/Base.h", "Lib/App/App.cpp"))

	def testSmallestInPlaceOfUsual(self):
		self.assertEqual((["TestRaster.sln"], []), self.Choose("Lib/Raster/Raster.cpp"))

	def testMostFilesBeforeSmallest(self):
		self.assertEqual((["Emulator.sln"], []), self.Choose("Lib/Raster/Raster.cpp", "Lib/Emulator/Extra.cpp"))

	def testAddedToUsual(self):
		self.assertEqual((["App.sln", "Tool.sln", "TestRaster.sln"], []), self.Choose("Lib/Base/Base.cpp", "Lib/Raster/Raster.cpp"))

	def testInNone(self):
		self.assertEqual(([], ["Lib/Raster/Lost.h"]), self.Choose("Lib/Raster/Lost.h"))
		self.assertEqual((["App.sln", "Tool.sln"], ["Lib/Raster/Lost.h"]), self.Choose("Lib/Raster/Lost.h", "Lib/Base/Base.h"))

	def testMostAdded(self):
		with unittest.mock.patch.object(analysis_hook, "MOST_ADDED", 1):
			self.assertEqual((["Emulator.sln"], ["Lib/TestRaster/TestRaster.cpp"]),
							 self.Choose("Lib/TestRaster/TestRaster.cpp", "Lib/Emulator/Emulator.cpp", "Lib/Emulator/More.cpp"))

	def testCoverage(self):
		szOutput = "Analysed 9 files.\nNot analysed, units that didn't parse: 2\n  Lib\\Base\\Base.cpp\n  Lib\\Other.cpp\nRead App.sln in Debug|x64\n"
		aszUnits = analysis_hook.unparsed_units(szOutput)
		self.assertEqual(["Lib/Base/Base.cpp", "Lib/Other.cpp"], aszUnits)
		self.assertEqual(["Changed files not analysed: 2 of 3.", "  Lib/Lost.h (in no solution this run read)", "  Lib/Base/Base.cpp (didn't parse)"],
						 analysis_hook.coverage_lines(["Lib/Base/Base.cpp", "Lib/App/App.cpp", "Lib/Lost.h"], ["Lib/Lost.h"], aszUnits))
		self.assertEqual([], analysis_hook.coverage_lines(["Lib/App/App.cpp"], [], aszUnits))
		self.assertEqual(["Warning: 60 units didn't parse, so findings are missing."],
						 analysis_hook.coverage_lines(["Lib/App/App.cpp"], [], ["x.cpp"] * 60))

	def testSummary(self):
		cPath = self.cRoot / "run.txt"
		cPath.write_text("On the changed lines: 0 findings, shown above.\n\nChanged files not analysed: 1 of 2.\n"
						 "  Lost.h (in no solution this run read)\nDone: exit code 0, 5 s\n")
		self.assertEqual("On the changed lines: 0 findings. Changed files not analysed: 1 of 2.", analysis_hook.summary_line(cPath))

	def testSummaryTurnedOff(self):
		cPath = self.cRoot / "1.txt"
		cPath.write_text("On the changed lines: 0 findings, shown above.\nTurned off by .inspections: StubBody, UnusedLocal\n"
						 "This change turns off: UnusedLocal (.inspections).\n")
		self.assertEqual("On the changed lines: 0 findings. This change turns off: UnusedLocal (.inspections).", analysis_hook.summary_line(cPath))

	def testSummarySetForReview(self):
		cPath = self.cRoot / "1.txt"
		cPath.write_text("On the changed lines: 1 finding, shown above.\nSeverities set by .inspections: DeadStore review\n"
						 "This change sets for review: DeadStore (.inspections).\n")
		self.assertEqual("On the changed lines: 1 finding. This change sets for review: DeadStore (.inspections).", analysis_hook.summary_line(cPath))

	def testChecksSet(self):
		cRepository = self.cRoot / "Repo"
		(cRepository / "Tools").mkdir(parents=True)

		def Commit(szRoot, szTools):
			(cRepository / ".inspections").write_text(szRoot)
			(cRepository / "Tools" / ".inspections").write_text(szTools)
			for aszArguments in (["add", "."], ["commit", "-m", "1"]):
				subprocess.run(["git", "-C", str(cRepository), "-c", "user.name=T", "-c", "user.email=t@example.com", "-c", "core.hooksPath=none"]
							   + aszArguments, check=True, capture_output=True)

		subprocess.run(["git", "init", str(cRepository)], check=True, capture_output=True)
		Commit("StubBody off\n", "StubBody on\n")
		Commit("StubBody off\n# UnusedLocal off\nUnusedField off  # noisy\nDeadStore review\n", "StubBody on\nLongFunction off\nUnusedLocal warning\n")
		self.assertEqual(["UnusedField (.inspections)", "LongFunction (Tools/.inspections)"], analysis_hook.checks_set(cRepository, "HEAD", "HEAD", "off"))
		self.assertEqual(["DeadStore (.inspections)"], analysis_hook.checks_set(cRepository, "HEAD", "HEAD", "review"))
		self.assertEqual([], analysis_hook.changed_files(cRepository, "HEAD", "HEAD"))
		Commit("UnusedField off  # noisy\n", "StubBody on\nLongFunction off\n")
		self.assertEqual([], analysis_hook.checks_set(cRepository, "HEAD", "HEAD", "off"))
		self.assertEqual([], analysis_hook.checks_set(cRepository, "HEAD", "HEAD", "review"))

	def testChangedFiles(self):
		cRepository = self.cRoot / "Repo"
		cRepository.mkdir()

		def Git(*aszArguments):
			subprocess.run(["git", "-C", str(cRepository), "-c", "user.name=T", "-c", "user.email=t@example.com", "-c", "core.hooksPath=none"]
						   + list(aszArguments), check=True, capture_output=True)

		Git("init")
		for szFile in ("Gone.cpp", "Kept.cpp"):
			(cRepository / szFile).write_text("1\n")
		Git("add", ".")
		Git("commit", "-m", "1")
		(cRepository / "Gone.cpp").unlink()
		(cRepository / "Input").mkdir()
		for szFile in ("New.h", "Plan.txt", "Input/Data.cpp"):
			(cRepository / szFile).write_text("2\n")
		Git("add", "-A")
		Git("commit", "-m", "2")
		szHead = analysis_hook.git(cRepository, "rev-parse", "HEAD")
		self.assertEqual(["Repo/New.h"], analysis_hook.changed_files(cRepository, szHead, szHead))

	#A hook's environment names the commit's index, a temporary one that is gone for git commit -- <paths>: with it a
	#repository's files aren't listed (so no solution was found), and without git's own variables they are.
	def testGitEnvironment(self):
		cRepository = self.cRoot / "Repo"
		cRepository.mkdir()
		subprocess.run(["git", "-C", str(cRepository), "init"], check=True, capture_output=True)
		(cRepository / "App.sln").write_text("")
		subprocess.run(["git", "-C", str(cRepository), "add", "App.sln"], check=True, capture_output=True)
		with unittest.mock.patch.dict(os.environ, {"GIT_INDEX_FILE": str(self.cRoot / "next-index-1.lock"), "GIT_PREFIX": ""}):
			self.assertEqual("", analysis_hook.git(cRepository, "ls-files", "*.sln"))
			analysis_hook.leave_git_environment()
			self.assertNotIn("GIT_INDEX_FILE", os.environ)
			self.assertEqual("App.sln", analysis_hook.git(cRepository, "ls-files", "*.sln"))

	#Commits made in the same second, as a script's are: by their times they had no order, and a run's range could end
	#before the last of them.
	def testOldestFirst(self):
		cRepository = self.cRoot / "Repo"
		cRepository.mkdir()
		dDates = {"GIT_AUTHOR_DATE": "2026-12-23T12:00:00", "GIT_COMMITTER_DATE": "2026-12-23T12:00:00"}
		subprocess.run(["git", "-C", str(cRepository), "init"], check=True, capture_output=True)
		aszHashes = []
		for i in range(5):
			subprocess.run(["git", "-C", str(cRepository), "-c", "user.name=T", "-c", "user.email=t@example.com", "-c", "core.hooksPath=none",
							"commit", "--allow-empty", "-m", str(i)], check=True, capture_output=True, env=dict(os.environ, **dDates))
			aszHashes.append(analysis_hook.git(cRepository, "rev-parse", "HEAD"))
		self.assertEqual(aszHashes, analysis_hook.oldest_first(cRepository, sorted(aszHashes)))
		self.assertEqual(aszHashes[1:4], analysis_hook.oldest_first(cRepository, [aszHashes[3], aszHashes[1], aszHashes[2]]))
		self.assertEqual([], analysis_hook.oldest_first(cRepository, []))

	def testCounts(self):
		cCounts = self.cRoot / "App.analysis"
		cKept = self.cRoot / "Kept.analysis"
		cCounts.write_text("usual")
		with analysis_hook.Counts("App.sln", cKept):
			self.assertFalse(cCounts.exists())
			cCounts.write_text("whole")
		self.assertEqual(("usual", "whole"), (cCounts.read_text(), cKept.read_text()))
		with analysis_hook.Counts("App.sln", cKept):
			self.assertEqual("whole", cCounts.read_text())
		cCounts.unlink()
		with analysis_hook.Counts("App.sln"):
			cCounts.write_text("other")
		self.assertFalse(cCounts.exists())


if __name__ == "__main__":
	unittest.main()
