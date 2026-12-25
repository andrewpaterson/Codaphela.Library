#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/DataMemory.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/LayeredConnection.h"
#include "BaseLib/WriteTransaction.h"
#include "TestLib/Assert.h"


#define LAYERED_DIRECTORY	"Output" _FS_ "LayeredConnection"
#define LEVEL_DIRECTORY		LAYERED_DIRECTORY _FS_ "Level"
#define LEVEL_SEQUENCE		LAYERED_DIRECTORY _FS_ "LevelSequence"
#define WRITABLE_DIRECTORY	LAYERED_DIRECTORY _FS_ "Writable"
#define SECOND_DIRECTORY	LAYERED_DIRECTORY _FS_ "Second"
#define THIRD_DIRECTORY		LAYERED_DIRECTORY _FS_ "Third"
#define GAME_SEQUENCE		LAYERED_DIRECTORY _FS_ "GameSequence"


//////////////////////////////////////////////////////////////////////////
//
// The level: a Door, an unnamed Rock and a Tree, numbered 1 to 3 by the
// level's own sequence.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionWriteLevel(void)
{
	CCodabase*	pcLevel;
	CSequence*	pcSequence;

	pcSequence = CSequenceFactory::Create(LEVEL_SEQUENCE, DS_No);
	pcLevel = CCodabaseFactory::Create(LEVEL_DIRECTORY, DS_No);
	AssertTrue(pcLevel->Open());
	AssertTrue(pcLevel->Add(pcSequence->GetNext(), "Door", (void*)"closed", 7));
	AssertTrue(pcLevel->Add(pcSequence->GetNext(), (void*)"rock", 5));
	AssertTrue(pcLevel->Add(pcSequence->GetNext(), "Tree", (void*)"oak", 4));
	AssertTrue(pcLevel->Close());
	SafeKill(pcLevel);
	SafeKill(pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLayeredString(const char* szExpected, CDataReader* pcReader, OIndex oi)
{
	char	szData[64];

	szData[0] = '\0';
	AssertTrue(pcReader->Get(oi, NULL, szData, 64));
	AssertString(szExpected, szData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 TestLayeredConnectionNumIndices(CDataReader* pcReader)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	int64					iCount;

	iCount = 0;
	oi = pcReader->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		iCount++;
		oi = pcReader->IndexIterate(&sIter, NULL, NULL, 0);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The names the connection resolves, sorted, separated by commas.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionNames(CDataReader* pcReader, CChars* pszNames)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	char					szName[MAX_KEY_SIZE + 1];
	CArrayChars				aszNames;
	bool					bExists;
	size					i;

	aszNames.Init();
	bExists = pcReader->StartNameIteration(&sIter, szName, &oi);
	while (bExists)
	{
		AssertLong(oi, pcReader->GetIndex(szName));
		aszNames.Add(szName);
		bExists = pcReader->NameIterate(&sIter, szName, &oi);
	}
	aszNames.QuickSort(false);
	pszNames->Init();
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		if (i != 0)
		{
			pszNames->Append(',');
		}
		pszNames->Append(aszNames.Get(i));
	}
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLayeredNames(const char* szExpected, CDataReader* pcReader)
{
	CChars	szNames;

	TestLayeredConnectionNames(pcReader, &szNames);
	AssertString(szExpected, szNames.Text());
	szNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads fall through to the level, writes go to the writable layer, a
// changed level object keeps its OIndex and name, removed objects stay
// removed, and renamed objects lose their old names.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionReadsAndWrites(void)
{
	CFileUtil			cFileUtil;
	CCodabase*			pcLevel;
	CSequence*			pcLevelSequence;
	CCodabase*			pcWritable;
	CSequence*			pcGameSequence;
	CLayeredConnection	cLayered;
	SLogConfig			sLogConfig;
	OIndex				oiRabbit;
	lsize				uiSize;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	pcLevelSequence = CSequenceFactory::Create(LEVEL_SEQUENCE, DS_No);
	pcLevel = CCodabaseFactory::Create(LEVEL_DIRECTORY, DS_No);
	pcWritable = CCodabaseFactory::Create(WRITABLE_DIRECTORY, DS_No);
	pcGameSequence = CSequenceFactory::Create(GAME_SEQUENCE, DS_No);
	AssertTrue(pcWritable->Open());

	cLayered.Init(pcWritable, pcGameSequence);
	AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
	AssertSize(2, cLayered.NumLayers());
	AssertLong(4LL, pcGameSequence->PeekNext());

	//A world nothing was removed from has no marker, so it isn't searched for tombstones.
	AssertFalse(pcWritable->Contains(TOMBSTONES_MARKER_O_INDEX));

	//Reads fall through to the level.
	AssertLayeredString("closed", &cLayered, 1);
	AssertLayeredString("rock", &cLayered, 2);
	AssertLong(1LL, cLayered.GetIndex("Door"));
	AssertLong(3LL, cLayered.GetIndex("Tree"));
	AssertTrue(cLayered.Contains(2));
	AssertFalse(cLayered.Contains(4));
	AssertLong(3, TestLayeredConnectionNumIndices(&cLayered));
	AssertLayeredNames("Door,Tree", &cLayered);

	//A changed level object is copied up with its name and keeps its OIndex.  The level is unchanged.
	AssertTrue(cLayered.Put(1, (void*)"opened", 7));
	AssertLayeredString("opened", &cLayered, 1);
	AssertLayeredString("opened", pcWritable, 1);
	AssertLayeredString("closed", pcLevel, 1);
	AssertLong(1LL, cLayered.GetIndex("Door"));
	AssertLong(1LL, pcWritable->GetIndex("Door"));

	//Set without a size keeps the level object's size.
	AssertTrue(cLayered.Set("Tree", (void*)"elm"));
	AssertLayeredString("elm", &cLayered, 3);
	AssertTrue(cLayered.Get(3, &uiSize, NULL, 0));
	AssertLSize(4, uiSize);

	//So does a size of 0.
	AssertTrue(cLayered.Set(2, (void*)"lava", 0));
	AssertLayeredString("lava", &cLayered, 2);
	AssertLayeredString("rock", pcLevel, 2);
	AssertTrue(cLayered.Put(2, (void*)"rock", 0));
	AssertLayeredString("rock", &cLayered, 2);
	AssertTrue(cLayered.Get(2, &uiSize, NULL, 0));
	AssertLSize(5, uiSize);

	//New objects number above the level.
	oiRabbit = pcGameSequence->GetNext();
	AssertLong(4LL, oiRabbit);
	AssertTrue(cLayered.Add(oiRabbit, "Rabbit", (void*)"hop", 4));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cLayered.Add(2, (void*)"pebble", 7));
	AssertFalse(cLayered.Add(pcGameSequence->GetNext(), "Door", (void*)"another", 8));
	gcLogger.SetConfig(&sLogConfig);
	AssertLong(4, TestLayeredConnectionNumIndices(&cLayered));
	AssertLayeredNames("Door,Rabbit,Tree", &cLayered);

	//Removing a level object leaves a tombstone.  The level still holds it.
	AssertTrue(cLayered.Remove(2));
	AssertFalse(cLayered.Contains(2));
	AssertFalse(cLayered.Get(2, NULL, NULL, 0));
	AssertTrue(pcWritable->Contains(TOMBSTONE_O_INDEX(2)));
	AssertTrue(pcLevel->Contains(2));
	AssertFalse(cLayered.Remove(2));

	//Removing a copied-up object by name removes it from both layers, and its name with it.
	AssertTrue(cLayered.Remove("Door"));
	AssertFalse(cLayered.Contains(1));
	AssertFalse(pcWritable->Contains(1));
	AssertFalse(cLayered.Contains("Door"));
	AssertLong(INVALID_O_INDEX, cLayered.GetIndex("Door"));

	//Removing an object only the writable layer holds leaves no tombstone.
	AssertTrue(cLayered.Remove(oiRabbit));
	AssertFalse(cLayered.Contains(oiRabbit));
	AssertFalse(pcWritable->Contains(TOMBSTONE_O_INDEX(oiRabbit)));

	//An object keeps its name: Put with another name is refused, as it is by a Codabase.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cLayered.Put(3, "Birch", (void*)"birch", 6));
	AssertFalse(cLayered.Put(2, "Tree", (void*)"birch", 6));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cLayered.Put(3, "Tree", (void*)"birch", 6));
	AssertLayeredString("birch", &cLayered, 3);
	AssertLayeredNames("Tree", &cLayered);

	//Writing a removed object brings it back.
	AssertTrue(cLayered.Put(2, (void*)"boulder", 8));
	AssertTrue(cLayered.Contains(2));
	AssertFalse(pcWritable->Contains(TOMBSTONE_O_INDEX(2)));
	AssertLayeredString("boulder", &cLayered, 2);

	//Written back without its name, the level's name for it no longer finds it.
	AssertTrue(cLayered.Put(1, (void*)"gone", 5));
	AssertTrue(cLayered.Contains(1));
	AssertLong(INVALID_O_INDEX, cLayered.GetIndex("Door"));
	AssertLong(1LL, pcLevel->GetIndex("Door"));
	AssertLayeredNames("Tree", &cLayered);
	AssertLong(3, TestLayeredConnectionNumIndices(&cLayered));
	AssertTrue(cLayered.Remove(1));

	AssertTrue(cLayered.Remove(2));
	//noinspection DuplicatedCode: a test closes what it opened where a reader of its steps looks for it.
	cLayered.Kill();
	AssertTrue(pcWritable->Close());
	SafeKill(pcWritable);
	SafeKill(pcGameSequence);

	//The layers are as they were left when they are opened again.
	pcWritable = CCodabaseFactory::Create(WRITABLE_DIRECTORY, DS_No);
	pcGameSequence = CSequenceFactory::Create(GAME_SEQUENCE, DS_No);
	AssertTrue(pcWritable->Open());
	cLayered.Init(pcWritable, pcGameSequence);
	AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
	AssertLong(6LL, pcGameSequence->PeekNext());
	AssertFalse(cLayered.Contains(1));
	AssertFalse(cLayered.Contains(2));
	AssertLayeredString("birch", &cLayered, 3);
	AssertLong(3LL, cLayered.GetIndex("Tree"));
	AssertLayeredNames("Tree", &cLayered);
	AssertLong(1, TestLayeredConnectionNumIndices(&cLayered));
	AssertLong(3, TestLayeredConnectionNumIndices(pcLevel));

	//noinspection DuplicatedCode: a test closes what it opened where a reader of its steps looks for it.
	cLayered.Kill();
	AssertTrue(pcWritable->Close());
	SafeKill(pcWritable);
	SafeKill(pcGameSequence);
	SafeKill(pcLevel);
	SafeKill(pcLevelSequence);

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A Codabase with its sequence in the same directory.
//
//////////////////////////////////////////////////////////////////////////
struct STestLayer
{
	CCodabase*	pcCodabase;
	CSequence*	pcSequence;

	void Init(const char* szDirectory, bool bOpen)
	{
		CChars	szSequence;

		szSequence.Init(szDirectory);
		szSequence.Append("Sequence");
		pcSequence = CSequenceFactory::Create(szSequence.Text(), DS_No);
		szSequence.Kill();
		pcCodabase = CCodabaseFactory::CreateSmall(szDirectory, DS_No);
		if (bOpen)
		{
			AssertTrue(pcCodabase->Open());
		}
	}

	void Kill(bool bClose)
	{
		if (bClose)
		{
			AssertTrue(pcCodabase->Close());
		}
		SafeKill(pcCodabase);
		SafeKill(pcSequence);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// How many of the store's own records are below 0: its tombstones, and
// the marker if it has any.
//
//////////////////////////////////////////////////////////////////////////
int64 TestLayeredConnectionNumBelowZero(CDataReader* pcReader)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	int64					iCount;

	iCount = 0;
	oi = pcReader->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		iCount += (oi < 0) ? 1 : 0;
		oi = pcReader->IndexIterate(&sIter, NULL, NULL, 0);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A world with removals read under a second, and both under a third.
// Every layer's removals count, an object added again above one is found,
// and no tombstone is ever given out.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionThreeDeep(void)
{
	CFileUtil			cFileUtil;
	STestLayer			sLevel;
	STestLayer			sFirst;
	STestLayer			sSecond;
	STestLayer			sThird;
	CLayeredConnection	cLayered;
	SLogConfig			sLogConfig;
	uint8				uiByte;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	//The level has records at the two highest indices, as a store's schema and merges are.
	sLevel.Init(LEVEL_DIRECTORY, true);
	AssertTrue(sLevel.pcCodabase->Add(MAX_O_INDEX, "@Schema", (void*)"schema", 7));
	AssertTrue(sLevel.pcCodabase->Add(MAX_O_INDEX - 1, "@Merges", (void*)"merges", 7));
	sLevel.Kill(true);

	//The first world has removals only.  Nothing of the level's but what was removed is hidden.
	sLevel.Init(LEVEL_DIRECTORY, false);
	sFirst.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sFirst.pcCodabase, sFirst.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertLong(5, TestLayeredConnectionNumIndices(&cLayered));
	AssertTrue(cLayered.Remove("Door"));
	AssertTrue(cLayered.Remove(2));
	AssertTrue(sFirst.pcCodabase->Contains(TOMBSTONES_MARKER_O_INDEX));
	AssertLong(3, TestLayeredConnectionNumBelowZero(sFirst.pcCodabase));
	AssertLong(3, TestLayeredConnectionNumIndices(&cLayered));
	AssertSize(1, cLayered.LayerOf(MAX_O_INDEX));
	AssertSize(1, cLayered.LayerOf(MAX_O_INDEX - 1));
	AssertLayeredNames("@Merges,@Schema,Tree", &cLayered);
	AssertTrue(cLayered.CommitSoFar());
	cLayered.Kill();
	sFirst.Kill(true);

	//The second world, over it.
	sFirst.Init(WRITABLE_DIRECTORY, false);
	sSecond.Init(SECOND_DIRECTORY, true);
	cLayered.Init(sSecond.pcCodabase, sSecond.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sFirst.pcCodabase, sFirst.pcSequence));
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertFalse(cLayered.Contains(1));
	AssertFalse(cLayered.Contains(2));
	AssertLong(INVALID_O_INDEX, cLayered.GetIndex("Door"));
	AssertLong(3, TestLayeredConnectionNumIndices(&cLayered));
	AssertLayeredNames("@Merges,@Schema,Tree", &cLayered);

	//What was removed below isn't there to remove again.  Added again and removed, it needs no tombstone of this world's.
	AssertFalse(cLayered.Remove(1));
	AssertTrue(cLayered.Add(2, "Pebble", (void*)"pebble", 7));
	AssertSize(0, cLayered.LayerOf(2));
	AssertTrue(cLayered.Remove(2));
	AssertFalse(cLayered.Contains(2));
	AssertLong(0, TestLayeredConnectionNumBelowZero(sSecond.pcCodabase));

	AssertTrue(cLayered.Add(2, "Boulder", (void*)"boulder", 8));
	AssertTrue(cLayered.Put(1, "Door", (void*)"new door", 9));
	AssertTrue(cLayered.Remove("Tree"));
	AssertLong(2, TestLayeredConnectionNumBelowZero(sSecond.pcCodabase));
	AssertLong(4, TestLayeredConnectionNumIndices(&cLayered));
	AssertLayeredNames("@Merges,@Schema,Boulder,Door", &cLayered);
	cLayered.Kill();
	sSecond.Kill(true);

	//The third, over both.
	sSecond.Init(SECOND_DIRECTORY, false);
	sThird.Init(THIRD_DIRECTORY, true);
	cLayered.Init(sThird.pcCodabase, sThird.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sSecond.pcCodabase, sSecond.pcSequence));
	AssertTrue(cLayered.AddReadOnly(sFirst.pcCodabase, sFirst.pcSequence));
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertSize(4, cLayered.NumLayers());
	AssertLayeredString("new door", &cLayered, 1);
	AssertLayeredString("boulder", &cLayered, 2);
	AssertFalse(cLayered.Contains(3));
	AssertSize(3, cLayered.LayerOf(MAX_O_INDEX));
	AssertLong(4, TestLayeredConnectionNumIndices(&cLayered));
	AssertLayeredNames("@Merges,@Schema,Boulder,Door", &cLayered);

	//Removed again here, with a tombstone now, and written back.
	AssertTrue(cLayered.Remove("Boulder"));
	AssertFalse(cLayered.Contains(2));
	AssertLong(2, TestLayeredConnectionNumBelowZero(sThird.pcCodabase));
	AssertLong(3, TestLayeredConnectionNumIndices(&cLayered));
	AssertTrue(cLayered.Put(2, (void*)"gravel", 7));
	AssertLayeredString("gravel", &cLayered, 2);
	AssertLong(1, TestLayeredConnectionNumBelowZero(sThird.pcCodabase));

	//A tombstone can't be reached through the stack, nor one made.
	uiByte = 1;
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cLayered.Contains(TOMBSTONE_O_INDEX(3)));
	AssertFalse(cLayered.Get(TOMBSTONE_O_INDEX(3), &uiByte));
	AssertFalse(cLayered.Remove(TOMBSTONE_O_INDEX(3)));
	AssertFalse(cLayered.Set(TOMBSTONE_O_INDEX(3), &uiByte, 1));
	AssertFalse(cLayered.Put(TOMBSTONE_O_INDEX(1), &uiByte, 1));
	AssertFalse(cLayered.Put(TOMBSTONE_O_INDEX(1), "One", &uiByte, 1));
	AssertFalse(cLayered.Add(TOMBSTONE_O_INDEX(1), &uiByte, 1));
	AssertFalse(cLayered.Add(TOMBSTONE_O_INDEX(1), "One", &uiByte, 1));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cLayered.Contains(1));

	cLayered.Kill();
	sThird.Kill(true);
	sSecond.Kill(false);
	sFirst.Kill(false);
	sLevel.Kill(false);
	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A commit with a write and two removals, stopped after each of its
// steps: started again, the stack has all of them or none.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionCrash(void)
{
	CFileUtil			cFileUtil;
	STestLayer			sLevel;
	STestLayer			sGame;
	CLayeredConnection	cLayered;
	SLogConfig			sLogConfig;
	size				uiSteps;
	size				uiBefore;
	bool				bCommitted;

	uiBefore = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		cFileUtil.RemoveDir(LAYERED_DIRECTORY);
		TestLayeredConnectionWriteLevel();
		sLevel.Init(LEVEL_DIRECTORY, false);
		sGame.Init(WRITABLE_DIRECTORY, true);
		cLayered.Init(sGame.pcCodabase, sGame.pcSequence);
		AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
		AssertTrue(cLayered.Put(1, (void*)"opened", 7));
		AssertTrue(cLayered.CommitSoFar());

		AssertTrue(cLayered.Put(3, (void*)"felled", 7));
		AssertTrue(cLayered.Remove(1));
		AssertTrue(cLayered.Remove(2));
		sLogConfig = gcLogger.SetSilent();
		sGame.pcCodabase->StopCommitAfter(uiSteps);
		bCommitted = cLayered.CommitSoFar();
		AssertBool(!bCommitted, sGame.pcCodabase->IsFailed());
		cLayered.Kill();
		sGame.Kill(false);

		sGame.Init(WRITABLE_DIRECTORY, true);
		gcLogger.SetConfig(&sLogConfig);
		cLayered.Init(sGame.pcCodabase, sGame.pcSequence);
		AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
		if (cLayered.Contains(1))
		{
			//None of them.  Once a stop leaves the commit made, every later one does.
			AssertSize(uiSteps, uiBefore);
			uiBefore++;
			AssertLayeredString("opened", &cLayered, 1);
			AssertLayeredString("rock", &cLayered, 2);
			AssertLayeredString("oak", &cLayered, 3);
			AssertLong(0, TestLayeredConnectionNumBelowZero(sGame.pcCodabase));
		}
		else
		{
			AssertFalse(cLayered.Contains(2));
			AssertLayeredString("felled", &cLayered, 3);
			AssertLong(1, TestLayeredConnectionNumIndices(&cLayered));
		}
		cLayered.Kill();
		sGame.Kill(true);
		sLevel.Kill(false);
	}

	//The start mark, the files, the rewrite mark, the files again and the two marks removed: half of it is before.
	AssertTrue(uiBefore > 2);
	AssertSize((uiSteps - 1) / 2, uiBefore);
	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A removal in a session that is dropped takes its tombstone and the layer's
// marker with it.  The next removal writes both again.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionDropped(void)
{
	CFileUtil			cFileUtil;
	STestLayer			sLevel;
	STestLayer			sWorld;
	CLayeredConnection	cLayered;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	sLevel.Init(LEVEL_DIRECTORY, false);
	sWorld.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sWorld.pcCodabase, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertTrue(cLayered.HasRecord(1));
	cLayered.SetWorldState(WS_Partial);
	AssertTrue(cLayered.Remove(1));
	AssertFalse(cLayered.HasRecord(1));
	cLayered.SetWorldState(WS_Discarded);
	AssertTrue(sWorld.pcCodabase->Close());
	AssertTrue(cLayered.HasRecord(1));
	AssertTrue(cLayered.Contains(1));

	AssertTrue(sWorld.pcCodabase->Open());
	AssertTrue(cLayered.Remove(1));
	AssertTrue(sWorld.pcCodabase->Contains(TOMBSTONES_MARKER_O_INDEX));
	AssertTrue(cLayered.CommitSoFar());
	cLayered.Kill();
	sWorld.Kill(true);

	sWorld.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sWorld.pcCodabase, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertFalse(cLayered.Contains(1));
	AssertFalse(cLayered.HasRecord(1));
	AssertTrue(cLayered.HasRecord(2));
	AssertFalse(cLayered.HasRecord(-3));
	cLayered.Kill();
	sWorld.Kill(true);
	sLevel.Kill(false);

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A record that was removed stays so when writing it again fails.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionWriteFails(void)
{
	CFileUtil			cFileUtil;
	STestLayer			sLevel;
	STestLayer			sWorld;
	CLayeredConnection	cLayered;
	SLogConfig			sLogConfig;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	sLevel.Init(LEVEL_DIRECTORY, false);
	sWorld.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sWorld.pcCodabase, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertTrue(cLayered.Remove(3));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cLayered.Add(3, NULL, 0));
	AssertFalse(cLayered.Add(3, "Tree", NULL, 0));
	AssertFalse(cLayered.Put(3, (void*)NULL, 0));
	AssertFalse(cLayered.Put(3, "Tree", (void*)NULL, 0));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(cLayered.Contains(3));
	AssertFalse(cLayered.Contains("Tree"));

	AssertTrue(cLayered.Add(3, "Tree", (void*)"elm", 4));
	AssertLayeredString("elm", &cLayered, 3);
	AssertFalse(sWorld.pcCodabase->Contains(TOMBSTONE_O_INDEX(3)));
	AssertTrue(cLayered.Remove(3));
	AssertFalse(cLayered.Contains(3));
	AssertTrue(cLayered.CommitSoFar());
	cLayered.Kill();
	sWorld.Kill(true);
	sLevel.Kill(false);

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// While a started commit is being written the layered connection reads what
// it hands on, and what is changed after it, over the level.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionStartCommit(void)
{
	CFileUtil			cFileUtil;
	STestLayer			sLevel;
	STestLayer			sWorld;
	CLayeredConnection	cLayered;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	sLevel.Init(LEVEL_DIRECTORY, false);
	sWorld.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sWorld.pcCodabase, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertInt(CP_None, cLayered.CommitProgress());

	sWorld.pcCodabase->HoldStartedCommits(true);
	AssertTrue(cLayered.Remove(1));
	AssertTrue(cLayered.Put(2, (void*)"pebble", 7));
	AssertTrue(cLayered.StartCommit());
#ifndef __LIBC65__
	AssertInt(CP_UnderWay, cLayered.CommitProgress());
#endif // __LIBC65__
	AssertFalse(cLayered.Contains(1));
	AssertFalse(cLayered.Contains("Door"));
	AssertLayeredString("pebble", &cLayered, 2);
	AssertLayeredString("oak", &cLayered, 3);
	AssertLayeredNames("Tree", &cLayered);
	AssertLong(2, TestLayeredConnectionNumIndices(&cLayered));

	AssertTrue(cLayered.Add(1, "Door", (void*)"open", 5));
	AssertTrue(cLayered.Remove(3));
	AssertLayeredString("open", &cLayered, 1);
	AssertFalse(cLayered.Contains(3));
	AssertLayeredNames("Door", &cLayered);
	AssertLong(2, TestLayeredConnectionNumIndices(&cLayered));

	sWorld.pcCodabase->HoldStartedCommits(false);
	AssertTrue(cLayered.CommitSoFar());
	AssertInt(CP_None, cLayered.CommitProgress());
	AssertTrue(cLayered.Remove(2));
	AssertTrue(cLayered.StartCommit());
	cLayered.Kill();
	sWorld.Kill(true);

	sWorld.Init(WRITABLE_DIRECTORY, true);
	cLayered.Init(sWorld.pcCodabase, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertLayeredString("open", &cLayered, 1);
	AssertLayeredNames("Door", &cLayered);
	AssertLong(1, TestLayeredConnectionNumIndices(&cLayered));
	cLayered.Kill();
	sWorld.Kill(true);
	sLevel.Kill(false);

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// An iteration that comes to a record of the writable layer it isn't given
// the lock of ends there, and doesn't go on to the layers below.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnectionIterationRefused(void)
{
	CFileUtil				cFileUtil;
	STestLayer				sLevel;
	STestLayer				sWorld;
	CLayeredConnection		cLayered;
	CWriteTransaction*		pcTransaction;
	CWriteTransaction*		pcHolder;
	SLogConfig				sLogConfig;
	SIndexTreeFileIterator	sIter;

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
	TestLayeredConnectionWriteLevel();

	sLevel.Init(LEVEL_DIRECTORY, false);
	sWorld.Init(WRITABLE_DIRECTORY, false);

	//The stored indices are given for a layer alone, and not for a stack.
	cLayered.Init(sLevel.pcCodabase, sLevel.pcSequence);
	sIter.Init();
	AssertTrue(cLayered.NextStoredIndex(&sIter) != INVALID_O_INDEX);
	AssertFalse(sIter.bPassedOver);
	sIter.Kill();
	AssertTrue(cLayered.AddReadOnly(sWorld.pcCodabase, sWorld.pcSequence));
	sIter.Init();
	AssertLong(INVALID_O_INDEX, cLayered.NextStoredIndex(&sIter));
	AssertTrue(sIter.bPassedOver);
	sIter.Kill();
	cLayered.Kill();

	pcTransaction = sWorld.pcCodabase->BeginWriteTransaction();
	pcHolder = sWorld.pcCodabase->BeginWriteTransaction();
	cLayered.Init(pcTransaction, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	AssertTrue(pcHolder->Add(10, (void*)"sword", 6));
	AssertTrue(pcHolder->Commit());
	AssertLong(4, TestLayeredConnectionNumIndices(&cLayered));
	AssertFalse(cLayered.HasIterationFailed());
	SafeKill(pcHolder);

	//The older transaction, begun again so that it has no locks, would wait for one of its own thread.
	cLayered.Kill();
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	pcTransaction = sWorld.pcCodabase->BeginWriteTransaction();
	pcHolder = sWorld.pcCodabase->BeginWriteTransaction();
	AssertTrue(pcHolder->Lock(10, LM_Exclusive));
	cLayered.Init(pcTransaction, sWorld.pcSequence);
	AssertTrue(cLayered.AddReadOnly(sLevel.pcCodabase, sLevel.pcSequence));
	sLogConfig = gcLogger.SetSilent();
	AssertLong(0, TestLayeredConnectionNumIndices(&cLayered));
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cLayered.HasIterationFailed());
	pcHolder->Abort();
	SafeKill(pcHolder);
	AssertLong(4, TestLayeredConnectionNumIndices(&cLayered));
	AssertFalse(cLayered.HasIterationFailed());

	cLayered.Kill();
	pcTransaction->Abort();
	SafeKill(pcTransaction);
	sWorld.Kill(false);
	sLevel.Kill(false);

	cFileUtil.RemoveDir(LAYERED_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredConnection(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestLayeredConnectionReadsAndWrites();
	TestLayeredConnectionThreeDeep();
	TestLayeredConnectionDropped();
	TestLayeredConnectionWriteFails();
	TestLayeredConnectionStartCommit();
	TestLayeredConnectionIterationRefused();
	TestLayeredConnectionCrash();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

