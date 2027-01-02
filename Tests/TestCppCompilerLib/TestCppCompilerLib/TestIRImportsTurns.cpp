#include "CppCompilerLib/IRParser.h"
#include "CppCompilerLib/IRImports.h"
#include "TestLib/Assert.h"


#define TEST_IR_IMPORTS_MAX_RESUMES	8


//What the imports resumed (CIRImports::SetResume), in order.
struct STestIRImportsResumes
{
	void*	apvUnits[TEST_IR_IMPORTS_MAX_RESUMES];
	bool	abStale[TEST_IR_IMPORTS_MAX_RESUMES];
	size	uiNum;
};


//////////////////////////////////////////////////////////////////////////
//
// The resume function: records the unit.
//
//////////////////////////////////////////////////////////////////////////
static void TestIRImportsResume(void* pvContext, void* pvUnit, bool bStale)
{
	STestIRImportsResumes*	psResumes;

	psResumes = (STestIRImportsResumes*)pvContext;
	if (psResumes->uiNum < TEST_IR_IMPORTS_MAX_RESUMES)
	{
		psResumes->apvUnits[psResumes->uiNum] = pvUnit;
		psResumes->abStale[psResumes->uiNum] = bStale;
	}
	psResumes->uiNum++;
}


//////////////////////////////////////////////////////////////////////////
//
// Imports with no turns taken, resuming into psResumes.
//
//////////////////////////////////////////////////////////////////////////
static void TestIRImportsBegin(CIRImports* pcImports, STestIRImportsResumes* psResumes)
{
	psResumes->uiNum = 0;
	pcImports->Init(16);
	pcImports->SetResume(TestIRImportsResume, psResumes);
	pcImports->ResetTurns();
}


//////////////////////////////////////////////////////////////////////////
//
// Exports a small function called szName (as a unit in its turn does).
//
//////////////////////////////////////////////////////////////////////////
static void TestIRImportsExport(CIRImports* pcImports, const char* szName)
{
	CIRModule	cModule;
	CCPPErrors	cErrors;
	CIRParser	cParser;
	CChars		szText;

	szText.Init("space default 4\n\nfunction void @");
	szText.Append(szName);
	szText.Append("(i32 %i)\n{\nentry:\n\tret\n}\n");
	cErrors.Init();
	cModule.Init();
	cParser.Init(&cModule, &cErrors);
	AssertTrue(cParser.Parse(szText.Text()));
	cParser.Kill();
	AssertTrue(pcImports->Export(&cModule, cModule.GetFunction(0)));
	AssertNotNull(pcImports->Find(szName));
	cModule.Kill();
	cErrors.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Exports a small function called szName that calls Callee, which the unit
// knows writes nothing if bNoWrites.
//
//////////////////////////////////////////////////////////////////////////
static void TestIRImportsExportCaller(CIRImports* pcImports, const char* szName, bool bNoWrites)
{
	CIRModule	cModule;
	CCPPErrors	cErrors;
	CIRParser	cParser;
	CChars		szText;

	szText.Init("space default 4\n\nfunction void @");
	szText.Append(szName);
	szText.Append("(i32 %i)\n{\nentry:\n\tcall void @Callee(i32 %i)\n\tret\n}\n");
	if (bNoWrites)
	{
		szText.Append("nowrites @Callee\n");
	}
	cErrors.Init();
	cModule.Init();
	cParser.Init(&cModule, &cErrors);
	AssertTrue(cParser.Parse(szText.Text()));
	cParser.Kill();
	AssertTrue(pcImports->Export(&cModule, cModule.GetFunction(0)));
	cModule.Kill();
	cErrors.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit that arrives in its turn goes on; one that arrives before it is
// parked and resumed when the turn before it ends (not before).
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsArriveInOrder(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	int						aiUnits[3];

	TestIRImportsBegin(&cImports, &sResumes);

	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL));
	AssertInt(IRA_Parked, cImports.Arrive(2, &aiUnits[2], NULL));
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], NULL));
	AssertSize(0, sResumes.uiNum);

	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);
	AssertPointer(&aiUnits[1], sResumes.apvUnits[0]);
	AssertFalse(sResumes.abStale[0]);

	//Ending a turn again does nothing.
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);

	cImports.EndTurn(1);
	AssertSize(2, sResumes.uiNum);
	AssertPointer(&aiUnits[2], sResumes.apvUnits[1]);
	AssertFalse(sResumes.abStale[1]);

	cImports.EndTurn(2);
	AssertSize(2, sResumes.uiNum);
	AssertSize(0, cImports.NumStale());
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parked unit watching names (it looked for them and didn't find them)
// is resumed stale when one is exported, not when another is, and not
// again in its turn.  A unit arriving after one was exported is stale at
// once.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsArriveStale(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	int						aiUnits[3];
	CArrayChars				aszWatched;
	CArrayChars				aszEarly;

	TestIRImportsBegin(&cImports, &sResumes);
	aszWatched.Init();
	aszWatched.Add("Watched");
	aszWatched.Add("AlsoWatched");
	aszEarly.Init();
	aszEarly.Add("Early");

	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL));
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], &aszWatched));

	//Unit 0, in its turn, exports.
	TestIRImportsExport(&cImports, "Other");
	AssertSize(0, sResumes.uiNum);
	TestIRImportsExport(&cImports, "AlsoWatched");
	AssertSize(1, sResumes.uiNum);
	AssertPointer(&aiUnits[1], sResumes.apvUnits[0]);
	AssertTrue(sResumes.abStale[0]);
	AssertSize(1, cImports.NumStale());

	//Exporting another it watched, or its turn coming, doesn't resume it again.
	TestIRImportsExport(&cImports, "Watched");
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);

	//Done again (it is resumed stale, so generated again), it arrives in its turn.
	AssertInt(IRA_Turn, cImports.Arrive(1, &aiUnits[1], &aszWatched));
	TestIRImportsExport(&cImports, "Early");

	//Exported before unit 2 arrived: it is stale at once, not parked (nothing resumes it).
	AssertInt(IRA_Stale, cImports.Arrive(2, &aiUnits[2], &aszEarly));
	AssertSize(2, cImports.NumStale());
	cImports.EndTurn(1);
	AssertSize(1, sResumes.uiNum);
	AssertInt(IRA_Turn, cImports.Arrive(2, &aiUnits[2], &aszEarly));
	cImports.EndTurn(2);

	aszEarly.Kill();
	aszWatched.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parked unit resumed in its turn isn't resumed again (stale) when a
// name it watched is exported after.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsResumedOnce(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	int						aiUnits[2];
	CArrayChars				aszWatched;

	TestIRImportsBegin(&cImports, &sResumes);
	aszWatched.Init();
	aszWatched.Add("Late");

	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL));
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], &aszWatched));
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);
	AssertFalse(sResumes.abStale[0]);

	//Unit 1, in its turn, exports what it watched: it isn't parked any more.
	TestIRImportsExport(&cImports, "Late");
	AssertSize(1, sResumes.uiNum);
	AssertSize(0, cImports.NumStale());

	//In its turn it finds it missed it (it is generated again).
	AssertTrue(cImports.Missed(&aszWatched));
	AssertSize(1, cImports.NumMissed());
	cImports.EndTurn(1);

	aszWatched.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Missed: a name looked for and not found that has been exported since;
// with SetForceMisses each turn misses once.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsMissed(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	int						iUnit;
	CArrayChars				aszNotFound;

	TestIRImportsBegin(&cImports, &sResumes);
	aszNotFound.Init();
	aszNotFound.Add("NotYet");

	AssertInt(IRA_Turn, cImports.Arrive(0, &iUnit, &aszNotFound));
	AssertFalse(cImports.Missed(&aszNotFound));
	TestIRImportsExport(&cImports, "NotYet");
	cImports.EndTurn(0);

	AssertInt(IRA_Turn, cImports.Arrive(1, &iUnit, NULL));
	AssertTrue(cImports.Missed(&aszNotFound));
	cImports.EndTurn(1);

	cImports.SetForceMisses(true);
	AssertInt(IRA_Turn, cImports.Arrive(2, &iUnit, NULL));
	aszNotFound.ReInit();
	AssertTrue(cImports.Missed(&aszNotFound));
	AssertFalse(cImports.Missed(&aszNotFound));
	cImports.EndTurn(2);
	AssertSize(2, cImports.NumMissed());

	aszNotFound.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What two turns export is recorded, each with a hash of what was exported
// before it, and replayed into other imports gives the same: the functions,
// what is known of their symbols (one is learned in the second turn) and
// what the turns record.  The same functions before a turn give the same
// hash, others don't.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsReplay(void)
{
	CIRImports				cFirst;
	CIRImports				cSecond;
	STestIRImportsResumes	sResumes;
	SIRImportsTurn*			psTurn;
	size					ui;

	TestIRImportsBegin(&cFirst, &sResumes);
	cFirst.Record();
	TestIRImportsExportCaller(&cFirst, "First", false);
	cFirst.EndTurn(0);
	TestIRImportsExportCaller(&cFirst, "Second", true);
	cFirst.EndTurn(1);
	cFirst.EndTurn(2);
	AssertFalse(strstr(cFirst.GetTurn(0)->szFunctions.Text(), "nowrites") != NULL);
	AssertTrue(strstr(cFirst.GetTurn(1)->szFunctions.Text(), "nowrites @Callee\n") != NULL);
	AssertString("", cFirst.GetTurn(2)->szFunctions.Text());
	AssertFalse(cFirst.GetTurn(0)->ulliBefore == cFirst.GetTurn(1)->ulliBefore);

	TestIRImportsBegin(&cSecond, &sResumes);
	cSecond.Record();
	for (ui = 0; ui < 3; ui++)
	{
		psTurn = cFirst.GetTurn(ui);
		AssertTrue(cSecond.IsAsBefore(psTurn->ulliBefore));
		AssertFalse(cSecond.IsAsBefore(psTurn->ulliBefore + 1));
		AssertTrue(cSecond.Replay(psTurn->szFunctions.Text()));
		cSecond.EndTurn(ui);
		AssertString(psTurn->szFunctions.Text(), cSecond.GetTurn(ui)->szFunctions.Text());
		AssertTrue(psTurn->ulliBefore == cSecond.GetTurn(ui)->ulliBefore);
	}
	AssertNotNull(cSecond.Find("First"));
	AssertNotNull(cSecond.Find("Second"));
	AssertSize(2, cSecond.NumFunctions());
	AssertTrue(cSecond.GetModule()->IsNoWrites((uint32)cSecond.GetModule()->FindSymbol("Callee")));

	//Started again there is nothing, and what the turns recorded can be replayed into it.
	cSecond.StopRecording();
	cSecond.Restart();
	AssertNull(cSecond.Find("First"));
	AssertTrue(cSecond.Replay(cSecond.GetTurn(0)->szFunctions.Text()));
	cSecond.EndTurn(0);
	AssertNotNull(cSecond.Find("First"));
	AssertNull(cSecond.Find("Second"));
	AssertFalse(cSecond.Replay("function void @Broken("));

	cSecond.Kill();
	cFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Units that arrive to replay their functions wait for their turns; when one
// finds other functions exported before it (StopReplaying) those waiting
// are resumed, stale, and those that arrive later are stale at once, even in
// their turn.  A unit waiting to be compiled goes on waiting.  Replaying a
// function resumes a unit that looked for it.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsStopReplaying(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	CArrayChars				aszNotFound;
	int						aiUnits[5];

	TestIRImportsBegin(&cImports, &sResumes);
	aszNotFound.Init("Wanted", NULL);
	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL, true));
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], NULL, true));
	AssertInt(IRA_Parked, cImports.Arrive(2, &aiUnits[2], &aszNotFound));
	AssertInt(IRA_Parked, cImports.Arrive(3, &aiUnits[3], NULL));
	AssertTrue(cImports.Replay("function void @Wanted()\n{\nentry:\n\tret\n}\n"));
	AssertInt(1, (int)sResumes.uiNum);
	AssertTrue(sResumes.apvUnits[0] == &aiUnits[2]);
	AssertTrue(sResumes.abStale[0]);

	cImports.StopReplaying();
	AssertInt(2, (int)sResumes.uiNum);
	AssertTrue(sResumes.apvUnits[1] == &aiUnits[1]);
	AssertTrue(sResumes.abStale[1]);
	AssertInt(IRA_Stale, cImports.Arrive(4, &aiUnits[4], NULL, true));
	AssertInt(IRA_Stale, cImports.Arrive(0, &aiUnits[0], NULL, true));
	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL));

	cImports.EndTurn(0);
	cImports.EndTurn(1);
	cImports.EndTurn(2);
	AssertInt(3, (int)sResumes.uiNum);
	AssertTrue(sResumes.apvUnits[2] == &aiUnits[3]);
	AssertFalse(sResumes.abStale[2]);
	aszNotFound.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsTurns(void)
{
	BeginTests();

	TestIRImportsArriveInOrder();
	TestIRImportsArriveStale();
	TestIRImportsResumedOnce();
	TestIRImportsMissed();
	TestIRImportsReplay();
	TestIRImportsStopReplaying();

	TestStatistics();
}
