#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/LayeredConnection.h"
#include "StandardLib/Objects.h"
#include "StandardLib/String.h"
#include "StandardLib/Root.h"
#include "StandardLib/ObjectSchema.h"
#include "BaseLib/Logger.h"
#include "TestLib/Assert.h"
#include "ChunkFileObjectWriterTestClasses.h"


#define LAYERED_OBJECTS_DIRECTORY	"Output" _FS_ "LayeredObjects"
#define LAYERED_LEVEL				LAYERED_OBJECTS_DIRECTORY _FS_ "Level"
#define LAYERED_LEVEL_SEQUENCE		LAYERED_OBJECTS_DIRECTORY _FS_ "LevelSequence"
#define LAYERED_WRITABLE			LAYERED_OBJECTS_DIRECTORY _FS_ "Writable"
#define LAYERED_GAME_SEQUENCE		LAYERED_OBJECTS_DIRECTORY _FS_ "GameSequence"
#define LAYERED_ASSETS				LAYERED_OBJECTS_DIRECTORY _FS_ "Assets"
#define LAYERED_ASSETS_SEQUENCE		LAYERED_OBJECTS_DIRECTORY _FS_ "AssetsSequence"


//////////////////////////////////////////////////////////////////////////
//
// The artist's level: a Door and a Tree held by the root.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsWriteLevel(void)
{
	CCodabase*		pcLevel;
	CSequence*		pcSequence;
	Ptr<CRoot>		pRoot;
	Ptr<CString>	pDoor;
	Ptr<CString>	pTree;

	pcSequence = CSequenceFactory::Create(LAYERED_LEVEL_SEQUENCE, DS_No);
	pcLevel = CCodabaseFactory::CreateSmall(LAYERED_LEVEL, IWT_No, DS_No);
	AssertTrue(pcLevel->Open());
	ObjectsInit(pcLevel, pcSequence);

	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	pTree = OPNMalloc<CString>("Tree", "oak");
	pRoot->Add(pDoor);
	pRoot->Add(pTree);
	pDoor = NULL;
	pTree = NULL;
	pRoot = NULL;

	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcLevel->Close());
	SafeKill(pcLevel);
	SafeKill(pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// The game over the level: its writable Codabase and its sequence, opened
// and wound into CObjects.
//
//////////////////////////////////////////////////////////////////////////
struct STestLayeredGame
{
	CCodabase*			pcLevel;
	CSequence*			pcLevelSequence;
	CCodabase*			pcWritable;
	CSequence*			pcGameSequence;
	CLayeredConnection	cLayered;

	void Init(void)
	{
		pcLevelSequence = CSequenceFactory::Create(LAYERED_LEVEL_SEQUENCE, DS_No);
		pcLevel = CCodabaseFactory::CreateSmall(LAYERED_LEVEL, IWT_No, DS_No);
		pcWritable = CCodabaseFactory::CreateSmall(LAYERED_WRITABLE, IWT_No, DS_No);
		pcGameSequence = CSequenceFactory::Create(LAYERED_GAME_SEQUENCE, DS_No);
		AssertTrue(pcWritable->Open());
		cLayered.Init(pcWritable, pcGameSequence);
		AssertTrue(cLayered.AddReadOnly(pcLevel, pcLevelSequence));
		ObjectsInit(&cLayered, cLayered.GetSequence());
	}

	void Kill(void)
	{
		AssertTrue(ObjectsFlush());
		ObjectsKill(false);
		cLayered.Kill();
		AssertTrue(pcWritable->Close());
		SafeKill(pcWritable);
		SafeKill(pcGameSequence);
		SafeKill(pcLevel);
		SafeKill(pcLevelSequence);
	}

	//The process dying: nothing more is flushed or committed.
	void Crash(void)
	{
		ObjectsKill(false);
		cLayered.Kill();
		SafeKill(pcWritable);
		SafeKill(pcGameSequence);
		SafeKill(pcLevel);
		SafeKill(pcLevelSequence);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Objects read from the level, changed and added to by the game, are
// flushed into the writable layer only, and read back from the layers
// after a restart.  The level is unchanged.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsGame(void)
{
	CFileUtil			cFileUtil;
	STestLayeredGame	sGame;
	Ptr<CString>		pDoor;
	Ptr<CString>		pTree;
	Ptr<CString>		pRabbit;
	Ptr<CRoot>			pRoot;
	OIndex				oiDoor;
	OIndex				oiTree;
	OIndex				oiRabbit;
	OIndex				oiLevelNext;
	CCodabase*			pcLevel;
	CSequence*			pcLevelSequence;

	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
	TestLayeredObjectsWriteLevel();

	sGame.Init();
	oiLevelNext = sGame.pcLevelSequence->PeekNext();
	AssertLong(0, sGame.pcWritable->NumIndices());

	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	AssertString("closed", pDoor->Text());
	oiDoor = pDoor->GetIndex();
	pTree = gcObjects.Get<CString>("Tree");
	AssertString("oak", pTree->Text());
	oiTree = pTree->GetIndex();

	pDoor->Set("opened");
	pRabbit = OPNMalloc<CString>("Rabbit", "hop");
	oiRabbit = pRabbit->GetIndex();
	AssertTrue(oiRabbit >= oiLevelNext);
	pRoot = ORoot();
	pRoot->Add(pRabbit);

	pDoor = NULL;
	pTree = NULL;
	pRabbit = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());

	//Only the changed and new objects are in the writable layer.  The level is unchanged.
	AssertTrue(sGame.pcWritable->Contains(oiDoor));
	AssertTrue(sGame.pcWritable->Contains(oiRabbit));
	AssertFalse(sGame.pcWritable->Contains(oiTree));
	AssertFalse(sGame.pcLevel->Contains(oiRabbit));
	AssertLong(oiDoor, sGame.pcWritable->GetIndex("Door"));
	sGame.Kill();

	//The game again: the changes come back from the writable layer, the rest from the level.
	sGame.Init();
	pDoor = gcObjects.Get<CString>("Door");
	AssertString("opened", pDoor->Text());
	AssertLong(oiDoor, pDoor->GetIndex());
	pRabbit = gcObjects.Get<CString>("Rabbit");
	AssertTrue(pRabbit.IsNotNull());
	AssertString("hop", pRabbit->Text());
	AssertLong(oiRabbit, pRabbit->GetIndex());
	pTree = gcObjects.Get<CString>("Tree");
	AssertString("oak", pTree->Text());
	pRoot = ORoot();
	AssertLong(3, pRoot->NumObjects());
	pDoor = NULL;
	pTree = NULL;
	pRabbit = NULL;
	pRoot = NULL;
	sGame.Kill();

	//The level by itself is as the artist left it.
	pcLevelSequence = CSequenceFactory::Create(LAYERED_LEVEL_SEQUENCE, DS_No);
	pcLevel = CCodabaseFactory::CreateSmall(LAYERED_LEVEL, IWT_No, DS_No);
	AssertTrue(pcLevel->Open());
	ObjectsInit(pcLevel, pcLevelSequence);
	pDoor = gcObjects.Get<CString>("Door");
	AssertString("closed", pDoor->Text());
	pRabbit = gcObjects.Get<CString>("Rabbit");
	AssertTrue(pRabbit.IsNull());
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pDoor = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcLevel->Close());
	SafeKill(pcLevel);
	SafeKill(pcLevelSequence);

	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A level whose root holds a Door, a Holder of the Door, a Window and a
// WindowHolder of the Window.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsWriteDestroyLevel(void)
{
	CCodabase*				pcLevel;
	CSequence*				pcSequence;
	Ptr<CRoot>				pRoot;
	Ptr<CString>			pDoor;
	Ptr<CString>			pWindow;
	Ptr<CTestNamedString>	pHolder;
	Ptr<CTestNamedString>	pWindowHolder;

	pcSequence = CSequenceFactory::Create(LAYERED_LEVEL_SEQUENCE, DS_No);
	pcLevel = CCodabaseFactory::CreateSmall(LAYERED_LEVEL, IWT_No, DS_No);
	AssertTrue(pcLevel->Open());
	ObjectsInit(pcLevel, pcSequence);
	gcObjects.AddConstructor<CTestNamedString>();

	pRoot = ORoot();
	pDoor = OPNMalloc<CString>("Door", "closed");
	pWindow = OPNMalloc<CString>("Window", "open");
	pHolder = OPNMalloc<CTestNamedString>("Holder", pDoor, Null(), "holder");
	pWindowHolder = OPNMalloc<CTestNamedString>("WindowHolder", pWindow, Null(), "window holder");
	pRoot->Add(pDoor);
	pRoot->Add(pHolder);
	pRoot->Add(pWindow);
	pRoot->Add(pWindowHolder);
	pDoor = NULL;
	pWindow = NULL;
	pHolder = NULL;
	pWindowHolder = NULL;
	pRoot = NULL;

	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcLevel->Close());
	SafeKill(pcLevel);
	SafeKill(pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// Destroying a level object through the layered connection leaves a
// tombstone in the writable layer; the level is unchanged.  Its holders
// are copied up without it, so they load with a NULL pointer afterwards.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsDestroy(void)
{
	CFileUtil				cFileUtil;
	STestLayeredGame		sGame;
	Ptr<CString>			pDoor;
	Ptr<CString>			pWindow;
	Ptr<CTestNamedString>	pHolder;
	Ptr<CTestNamedString>	pWindowHolder;
	Ptr<CRoot>				pRoot;
	OIndex					oiDoor;
	OIndex					oiHolder;
	OIndex					oiWindow;

	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
	TestLayeredObjectsWriteDestroyLevel();

	//Door is loaded by name alone (none of its holders is in memory) and destroyed.
	sGame.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNotNull());
	oiDoor = pDoor->GetIndex();
	oiHolder = sGame.pcLevel->GetIndex("Holder");
	AssertTrue(pDoor->Destroy());
	pDoor = NULL;

	//The tombstone: the layers no longer have Door; the level, read-only, still does.
	AssertTrue(sGame.pcWritable->Contains(TOMBSTONE_O_INDEX(oiDoor)));
	AssertFalse(sGame.cLayered.Contains(oiDoor));
	AssertFalse(sGame.cLayered.Contains("Door"));
	AssertTrue(sGame.pcLevel->Contains(oiDoor));
	AssertTrue(sGame.pcLevel->Contains("Door"));
	AssertFalse(sGame.pcWritable->Contains(oiDoor));

	//Its holders were copied up into the writable layer without it.
	AssertTrue(sGame.pcWritable->Contains(oiHolder));
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	AssertTrue(pHolder->mszString.IsNull());
	pRoot = ORoot();
	AssertLong(3, pRoot->NumObjects());
	pHolder = NULL;
	pRoot = NULL;
	sGame.Kill();

	//Loaded again, the pointers to it are NULL and it cannot be got.
	sGame.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(3, pRoot->NumObjects());
	pHolder = gcObjects.Get<CTestNamedString>("Holder");
	AssertTrue(pHolder.IsNotNull());
	AssertTrue(pHolder->mszString.IsNull());
	pDoor = gcObjects.Get<CString>("Door");
	AssertTrue(pDoor.IsNull());
	pDoor = gcObjects.Get<CString>(oiDoor);
	AssertTrue(pDoor.IsNull());

	//Window, reached through its holder's pointer, is destroyed with the holder in memory.
	pWindowHolder = gcObjects.Get<CTestNamedString>("WindowHolder");
	pWindow = pWindowHolder->mszString;
	AssertString("open", pWindow->Text());
	oiWindow = pWindow->GetIndex();
	AssertTrue(pWindow->Destroy());
	pWindow = NULL;
	AssertTrue(pWindowHolder->mszString.IsNull());
	AssertTrue(sGame.pcWritable->Contains(TOMBSTONE_O_INDEX(oiWindow)));
	AssertTrue(sGame.pcLevel->Contains(oiWindow));
	AssertLong(2, pRoot->NumObjects());
	pHolder = NULL;
	pWindowHolder = NULL;
	pRoot = NULL;
	sGame.Kill();

	sGame.Init();
	gcObjects.AddConstructor<CTestNamedString>();
	pRoot = ORoot();
	AssertLong(2, pRoot->NumObjects());
	pWindowHolder = gcObjects.Get<CTestNamedString>("WindowHolder");
	AssertTrue(pWindowHolder->mszString.IsNull());
	AssertTrue(gcObjects.Get<CString>("Window").IsNull());
	pWindowHolder = NULL;
	pRoot = NULL;
	sGame.Kill();

	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// Door destroyed and saved, and the commit stopped after each of its
// steps: started again, the game has Door with its holder pointing at it,
// or neither.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsDestroyCrash(void)
{
	CFileUtil				cFileUtil;
	STestLayeredGame		sGame;
	Ptr<CString>			pDoor;
	Ptr<CTestNamedString>	pHolder;
	SLogConfig				sLogConfig;
	size					uiSteps;
	size					uiKept;
	bool					bCommitted;

	uiKept = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
		TestLayeredObjectsWriteDestroyLevel();
		sGame.Init();
		gcObjects.AddConstructor<CTestNamedString>();
		pDoor = gcObjects.Get<CString>("Door");
		AssertTrue(pDoor->Destroy());
		pDoor = NULL;
		AssertTrue(ObjectsFlush());
		sLogConfig = gcLogger.SetSilent();
		sGame.pcWritable->StopCommitAfter(uiSteps);
		bCommitted = gcObjects.CommitSoFar();
		sGame.Crash();

		sGame.Init();
		gcLogger.SetConfig(&sLogConfig);
		gcObjects.AddConstructor<CTestNamedString>();
		pDoor = gcObjects.Get<CString>("Door");
		pHolder = gcObjects.Get<CTestNamedString>("Holder");
		AssertTrue(pHolder.IsNotNull());
		AssertBool(pDoor.IsNull(), pHolder->mszString.IsNull());
		if (pDoor.IsNotNull())
		{
			AssertFalse(bCommitted);
			AssertLong(pDoor->GetIndex(), pHolder->mszString->GetIndex());
			uiKept++;
		}
		pDoor = NULL;
		pHolder = NULL;
		sGame.Kill();
	}
	AssertSize((uiSteps - 1) / 2, uiKept);
	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
// A store of a Count and a Sign written on its own, its classes numbered
// in the order given, its indices from uiFirstIndex on so they don't
// meet another layer's, and its classes at major version uiMajor.
//
//////////////////////////////////////////////////////////////////////////
static void TestLayeredObjectsWriteApart(const char* szDirectory, const char* szSequence, OIndex oiFirst, bool bIntegerFirst, uint32 uiMajor)
{
	CCodabase*				pcStore;
	CSequence*				pcSequence;
	Ptr<CTestInteger>		pCount;
	Ptr<CTestNamedString>	pSign;
	Ptr<CRoot>				pRoot;

	pcSequence = CSequenceFactory::Create(szSequence, DS_No);
	while (pcSequence->PeekNext() < oiFirst)
	{
		pcSequence->GetNext();
	}
	pcStore = CCodabaseFactory::CreateSmall(szDirectory, IWT_No, DS_No);
	AssertTrue(pcStore->Open());
	ObjectsInit(pcStore, pcSequence);
	gcObjects.SetSchemaIdentity("", uiMajor, 0);
	gcObjects.AddConstructor<CTestInteger>();
	gcObjects.AddConstructor<CTestNamedString>();

	pRoot = ORoot();
	if (bIntegerFirst)
	{
		pCount = OPNMalloc<CTestInteger>("Count", 7, 8, 9);
		pSign = OPNMalloc<CTestNamedString>("Holder", Null(), Null(), "level");
	}
	else
	{
		pSign = OPNMalloc<CTestNamedString>("Sign", Null(), Null(), "assets");
		pCount = OPNMalloc<CTestInteger>("Score", 70, 80, 90);
	}
	pRoot->Add(pCount);
	pRoot->Add(pSign);
	pCount = NULL;
	pSign = NULL;
	pRoot = NULL;
	AssertTrue(ObjectsFlush());
	ObjectsKill(false);
	AssertTrue(pcStore->Close());
	SafeKill(pcStore);
	SafeKill(pcSequence);
}


//////////////////////////////////////////////////////////////////////////
//
// A level and an asset store made apart, so their classes are numbered
// otherwise, stacked under a game: each record is read by the numbers of
// the layer holding it, and a record copied up is written with the
// game's.  An asset store of another major version refuses the stack.
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjectsNumberedApart(void)
{
	CFileUtil				cFileUtil;
	STestLayeredGame		sGame;
	CCodabase*				pcAssets;
	CSequence*				pcAssetsSequence;
	Ptr<CTestInteger>		pCount;
	Ptr<CTestInteger>		pScore;
	Ptr<CTestNamedString>	pSign;
	OIndex					oiScore;
	SLogConfig				sLogConfig;
	int						iMajor;

	for (iMajor = 0; iMajor <= 1; iMajor++)
	{
		cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
		TestLayeredObjectsWriteApart(LAYERED_LEVEL, LAYERED_LEVEL_SEQUENCE, 0, true, 0);
		TestLayeredObjectsWriteApart(LAYERED_ASSETS, LAYERED_ASSETS_SEQUENCE, 100, false, (uint32)iMajor);

		pcAssetsSequence = CSequenceFactory::Create(LAYERED_ASSETS_SEQUENCE, DS_No);
		pcAssets = CCodabaseFactory::CreateSmall(LAYERED_ASSETS, IWT_No, DS_No);
		sGame.pcLevelSequence = CSequenceFactory::Create(LAYERED_LEVEL_SEQUENCE, DS_No);
		sGame.pcLevel = CCodabaseFactory::CreateSmall(LAYERED_LEVEL, IWT_No, DS_No);
		sGame.pcWritable = CCodabaseFactory::CreateSmall(LAYERED_WRITABLE, IWT_No, DS_No);
		sGame.pcGameSequence = CSequenceFactory::Create(LAYERED_GAME_SEQUENCE, DS_No);
		AssertTrue(sGame.pcWritable->Open());
		sGame.cLayered.Init(sGame.pcWritable, sGame.pcGameSequence);
		AssertTrue(sGame.cLayered.AddReadOnly(sGame.pcLevel, sGame.pcLevelSequence));
		AssertTrue(sGame.cLayered.AddReadOnly(pcAssets, pcAssetsSequence));
		ObjectsInit(&sGame.cLayered, sGame.cLayered.GetSequence());
		gcObjects.AddConstructor<CTestInteger>();
		gcObjects.AddConstructor<CTestNamedString>();

		AssertSize(3, sGame.cLayered.NumLayers());
		AssertTrue(sGame.cLayered.GetLayer(2) == pcAssets);
		AssertNull(sGame.cLayered.GetLayer(3));
		AssertSize(2, sGame.cLayered.LayerOf(pcAssets->GetIndex("Sign")));

		if (iMajor == 0)
		{
			//The level's numbers are the stack's; the asset store's aren't.
			AssertInt(gcObjects.GetSchema()->GetClassType("CTestInteger"), gcObjects.GetSchemaOfRecord(sGame.pcLevel->GetIndex("Count"))->GetClassType("CTestInteger"));
			AssertFalse(gcObjects.GetSchema()->GetClassType("CTestInteger") == gcObjects.GetSchemaOfRecord(pcAssets->GetIndex("Score"))->GetClassType("CTestInteger"));

			pCount = gcObjects.Get<CTestInteger>("Count");
			AssertTrue(pCount.IsNotNull());
			AssertInt(7, pCount->mx);
			pSign = gcObjects.Get<CTestNamedString>("Sign");
			AssertTrue(pSign.IsNotNull());
			AssertString("assets", pSign->mszEmbedded.Text());
			pScore = gcObjects.Get<CTestInteger>("Score");
			AssertTrue(pScore.IsNotNull());
			AssertInt(70, pScore->mx);
			AssertInt(80, pScore->my);
			oiScore = pScore->GetIndex();

			//Changed, the asset store's Score is copied up with the game's numbers.
			pScore->mx = 71;
			pScore->SetDirty(true);
			pCount = NULL;
			pSign = NULL;
			pScore = NULL;
			AssertTrue(ObjectsFlush());
			AssertTrue(sGame.pcWritable->Contains(oiScore));
			AssertSize(0, sGame.cLayered.LayerOf(oiScore));
			ObjectsKill(false);
			ObjectsInit(&sGame.cLayered, sGame.cLayered.GetSequence());
			gcObjects.AddConstructor<CTestInteger>();
			gcObjects.AddConstructor<CTestNamedString>();
			pScore = gcObjects.Get<CTestInteger>("Score");
			AssertInt(71, pScore->mx);
			AssertInt(80, pScore->my);
			pSign = gcObjects.Get<CTestNamedString>("Sign");
			AssertString("assets", pSign->mszEmbedded.Text());
			AssertInt(SC_Passed, gcObjects.GetSchemaCheck());
			pScore = NULL;
			pSign = NULL;
		}
		else
		{
			sLogConfig = gcLogger.SetSilent();
			pCount = gcObjects.Get<CTestInteger>("Count");
			gcLogger.SetConfig(&sLogConfig);
			AssertTrue(pCount.IsNull());
			AssertInt(SC_Refused, gcObjects.GetSchemaCheck());
		}

		sGame.Kill();
		SafeKill(pcAssets);
		SafeKill(pcAssetsSequence);
	}
	cFileUtil.RemoveDir(LAYERED_OBJECTS_DIRECTORY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLayeredObjects(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestLayeredObjectsGame();
	TestLayeredObjectsDestroy();
	TestLayeredObjectsDestroyCrash();
	TestLayeredObjectsNumberedApart();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

