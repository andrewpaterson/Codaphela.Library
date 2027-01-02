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
	CIRImportsUse			cUse;

	TestIRImportsBegin(&cImports, &sResumes);
	cUse.Init();
	cUse.maszNotFound.Add("Late");

	AssertInt(IRA_Turn, cImports.Arrive(0, &aiUnits[0], NULL));
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], &cUse.maszNotFound));
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);
	AssertFalse(sResumes.abStale[0]);

	//Unit 1, in its turn, exports what it watched: it isn't parked any more.
	TestIRImportsExport(&cImports, "Late");
	AssertSize(1, sResumes.uiNum);
	AssertSize(0, cImports.NumStale());

	//In its turn it finds it missed it (it is generated again).
	AssertTrue(cImports.Missed(&cUse));
	AssertSize(1, cImports.NumMissed());
	cImports.EndTurn(1);

	cUse.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Missed: a name looked for and not found that has been exported since, or
// a mark of a symbol learned since it was taken; with SetForceMisses each
// turn misses once.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsMissed(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	int						iUnit;
	CIRImportsUse			cUse;

	TestIRImportsBegin(&cImports, &sResumes);
	cUse.Init();
	cUse.maszNotFound.Add("NotYet");

	AssertInt(IRA_Turn, cImports.Arrive(0, &iUnit, &cUse.maszNotFound));
	AssertFalse(cImports.Missed(&cUse));
	TestIRImportsExport(&cImports, "NotYet");
	cImports.EndTurn(0);

	AssertInt(IRA_Turn, cImports.Arrive(1, &iUnit, NULL));
	AssertTrue(cImports.Missed(&cUse));
	cImports.EndTurn(1);

	cImports.SetForceMisses(true);
	AssertInt(IRA_Turn, cImports.Arrive(2, &iUnit, NULL));
	cUse.maszNotFound.ReInit();
	AssertTrue(cImports.Missed(&cUse));
	AssertFalse(cImports.Missed(&cUse));
	cImports.EndTurn(2);
	AssertSize(2, cImports.NumMissed());
	cImports.SetForceMisses(false);

	//Callee, known for nothing when it was taken, writes nothing as far as the next unit knows.
	AssertInt(IRA_Turn, cImports.Arrive(3, &iUnit, NULL));
	TestIRImportsExportCaller(&cImports, "First", false);
	*cUse.mmMarks.Put("Callee") = 0;
	AssertFalse(cImports.Missed(&cUse));
	TestIRImportsExportCaller(&cImports, "Second", true);
	AssertTrue(cImports.Missed(&cUse));

	cUse.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What two turns export is recorded, and replayed into other imports gives
// the same: the functions, what is known of their symbols (one is learned
// in the second turn) and their hashes.  A function another unit has
// exported already is left out; what isn't a function gives an error.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsReplay(void)
{
	CIRImports				cFirst;
	CIRImports				cSecond;
	STestIRImportsResumes	sResumes;
	SIRImportsTurn			asTurns[2];
	SIRImportsFunction*		psFunction;
	uint64					ulliMarks;
	size					uiPosition;
	int						i;

	asTurns[0].Init();
	asTurns[1].Init();
	TestIRImportsBegin(&cFirst, &sResumes);
	cFirst.Record(&asTurns[0], NULL);
	TestIRImportsExportCaller(&cFirst, "First", false);
	cFirst.EndTurn(0);
	cFirst.Record(&asTurns[1], NULL);
	TestIRImportsExportCaller(&cFirst, "Second", true);
	cFirst.EndTurn(1);
	TestIRImportsExport(&cFirst, "NotRecorded");
	cFirst.EndTurn(2);
	AssertSize(1, asTurns[0].asExported.NumElements());
	AssertSize(0, asTurns[0].cKnown.NumNames());
	AssertSize(1, asTurns[1].asExported.NumElements());
	AssertString("Second", asTurns[1].asExported.Get(0)->szName.Text());
	uiPosition = 0;
	AssertString("Callee", asTurns[1].cKnown.Next(&uiPosition, &ulliMarks));
	AssertInt(IRSA_NoWrites, (int)ulliMarks);
	AssertNull((void*)asTurns[1].cKnown.Next(&uiPosition, &ulliMarks));

	TestIRImportsBegin(&cSecond, &sResumes);
	for (i = 0; i < 2; i++)
	{
		AssertTrue(cSecond.IsAsFound(&asTurns[i]));
		AssertTrue(cSecond.Replay(&asTurns[i]));
		cSecond.EndTurn((size)i);
	}
	AssertSize(2, cSecond.NumFunctions());
	AssertTrue(cSecond.GetModule()->IsNoWrites((uint32)cSecond.GetModule()->FindSymbol("Callee")));
	AssertTrue(cFirst.GetFunctionHash(cFirst.Find("First")) == cSecond.GetFunctionHash(cSecond.Find("First")));
	AssertTrue(cSecond.GetFunctionHash(cSecond.Find("Second")) == asTurns[1].asExported.Get(0)->ulliHash);
	AssertFalse(cSecond.GetFunctionHash(cSecond.Find("First")) == cSecond.GetFunctionHash(cSecond.Find("Second")));

	//Replayed again nothing is exported, as it is all there.
	AssertTrue(cSecond.Replay(&asTurns[1]));
	AssertSize(2, cSecond.NumFunctions());

	//Started again there is nothing, and a turn can be replayed into it.
	cSecond.Restart();
	AssertNull(cSecond.Find("First"));
	AssertTrue(cSecond.Replay(&asTurns[0]));
	AssertNotNull(cSecond.Find("First"));
	AssertNull(cSecond.Find("Second"));
	psFunction = asTurns[1].asExported.Get(0);
	psFunction->szText.Set("function void @Second(");
	AssertFalse(cSecond.Replay(&asTurns[1]));

	cSecond.Kill();
	cFirst.Kill();
	asTurns[1].Kill();
	asTurns[0].Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IsAsFound: a unit that would take from the imports what it did when it was
// recorded.  In its turn everything must be there; before it, what isn't yet
// may still come.  Something else there, in place of a function it found or
// where it found none, or a mark more, is another compile either way.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsIsAsFound(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	SIRImportsTurn			sTurn;
	CIRImportsUse			cUse;

	TestIRImportsBegin(&cImports, &sResumes);
	TestIRImportsExportCaller(&cImports, "Found", false);
	cUse.Init();
	*cUse.mmFound.Put("Found") = cImports.GetFunctionHash(cImports.Find("Found"));
	*cUse.mmMarks.Put("Callee") = 0;
	cUse.maszNotFound.Add("NotFound");
	sTurn.Init();
	sTurn.Took(&cUse);
	AssertTrue(cImports.IsAsFound(&sTurn));

	//Nothing there yet.
	cImports.Restart();
	AssertFalse(cImports.IsAsFound(&sTurn));
	AssertTrue(cImports.IsAsFound(&sTurn, false));

	//Another function of the name.
	TestIRImportsExport(&cImports, "Found");
	AssertFalse(cImports.IsAsFound(&sTurn));
	AssertFalse(cImports.IsAsFound(&sTurn, false));

	//The function it found, and then the one it didn't.
	cImports.Restart();
	TestIRImportsExportCaller(&cImports, "Found", false);
	AssertTrue(cImports.IsAsFound(&sTurn));
	TestIRImportsExport(&cImports, "NotFound");
	AssertFalse(cImports.IsAsFound(&sTurn));
	AssertFalse(cImports.IsAsFound(&sTurn, false));

	//More known of a symbol it took.
	cImports.Restart();
	TestIRImportsExportCaller(&cImports, "Found", false);
	TestIRImportsExportCaller(&cImports, "Other", true);
	AssertFalse(cImports.IsAsFound(&sTurn));
	AssertFalse(cImports.IsAsFound(&sTurn, false));

	//One it would have exported, but that was there already.
	cImports.Restart();
	TestIRImportsExportCaller(&cImports, "Found", false);
	sTurn.cPresent.Add("Present");
	AssertFalse(cImports.IsAsFound(&sTurn));
	AssertTrue(cImports.IsAsFound(&sTurn, false));
	TestIRImportsExport(&cImports, "Present");
	AssertTrue(cImports.IsAsFound(&sTurn));

	sTurn.Kill();
	cUse.Kill();
	cImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Units that arrive to replay wait for their turns; when a unit before them
// gives something else than it did (Record's psBefore) those that took it are
// resumed, stale, and one that arrives later is stale at once.  Those that
// took something else, and units waiting to be compiled, go on waiting.
//
//////////////////////////////////////////////////////////////////////////
void TestIRImportsResumeChanged(void)
{
	CIRImports				cImports;
	STestIRImportsResumes	sResumes;
	SIRImportsTurn			sBefore;
	SIRImportsTurn			sSame;
	SIRImportsTurn			sNow;
	SIRImportsTurn			sTookLost;
	SIRImportsTurn			sTookKept;
	CArrayChars				aszNotFound;
	int						aiUnits[6];

	sBefore.Init();
	sSame.Init();
	sNow.Init();
	sTookLost.Init();
	sTookKept.Init();
	TestIRImportsBegin(&cImports, &sResumes);
	cImports.Record(&sBefore, NULL);
	TestIRImportsExport(&cImports, "Lost");
	TestIRImportsExport(&cImports, "Kept");
	sTookLost.cFound.Add("Lost", sBefore.asExported.Get(0)->ulliHash);
	sTookKept.cFound.Add("Kept", sBefore.asExported.Get(1)->ulliHash);
	cImports.EndTurn(0);

	//The same again: those that wait do so until their turns.
	cImports.Restart();
	AssertInt(IRA_Parked, cImports.Arrive(1, &aiUnits[1], NULL, &sTookLost));
	cImports.Record(&sSame, &sBefore);
	TestIRImportsExport(&cImports, "Lost");
	TestIRImportsExport(&cImports, "Kept");
	AssertTrue(sSame.GivesAs(&sBefore));
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);
	AssertFalse(sResumes.abStale[0]);
	cImports.EndTurn(1);

	//Lost isn't exported any more.
	sResumes.uiNum = 0;
	cImports.Restart();
	aszNotFound.Init("Elsewhere", NULL);
	AssertInt(IRA_Parked, cImports.Arrive(2, &aiUnits[2], NULL, &sTookLost));
	AssertInt(IRA_Parked, cImports.Arrive(3, &aiUnits[3], NULL, &sTookKept));
	AssertInt(IRA_Parked, cImports.Arrive(4, &aiUnits[4], &aszNotFound));
	cImports.Record(&sNow, &sBefore);
	TestIRImportsExport(&cImports, "Kept");
	AssertFalse(sNow.GivesAs(&sBefore));
	AssertSize(0, sResumes.uiNum);
	cImports.EndTurn(0);
	AssertSize(1, sResumes.uiNum);
	AssertTrue(sResumes.apvUnits[0] == &aiUnits[2]);
	AssertTrue(sResumes.abStale[0]);
	AssertInt(IRA_Stale, cImports.Arrive(5, &aiUnits[5], NULL, &sTookLost));
	AssertInt(IRA_Parked, cImports.Arrive(5, &aiUnits[5], NULL, &sTookKept));

	//A unit in its turn is told so: it looks for itself.
	AssertInt(IRA_Turn, cImports.Arrive(1, &aiUnits[1], NULL, &sTookLost));
	cImports.EndTurn(1);
	cImports.EndTurn(2);
	AssertSize(2, sResumes.uiNum);
	AssertTrue(sResumes.apvUnits[1] == &aiUnits[3]);
	AssertFalse(sResumes.abStale[1]);

	aszNotFound.Kill();
	cImports.Kill();
	sTookKept.Kill();
	sTookLost.Kill();
	sNow.Kill();
	sSame.Kill();
	sBefore.Kill();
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
	TestIRImportsIsAsFound();
	TestIRImportsResumeChanged();

	TestStatistics();
}
