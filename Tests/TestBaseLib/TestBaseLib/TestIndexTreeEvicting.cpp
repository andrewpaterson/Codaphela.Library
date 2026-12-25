#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/Logger.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/AccessDataOrderer.h"
#include "BaseLib/IndexTreeEvicting.h"
#include "BaseLib/IndexTreeEvictedList.h"
#include "BaseLib/IndexedDataEvictedList.h"
#include "BaseLib/IndexTreeHelper.h"
#include "BaseLib/IndexTreeEvictingAccess.h"
#include "BaseLib/IndexTreeEvictionStrategyRandom.h"
#include "BaseLib/IndexTreeEvictionStrategyDataOrderer.h"
#include "BaseLib/IndexTreeEvictionStrategyFactory.h"
#include "BaseLib/IndexTreeFileDefaultDataCallback.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"
#include "TestIndexTreeEvicting.h"


#define SMALL_CACHE_KEYS	60
#define SMALL_CACHE_STEPS	150


void AssertTree(const char* szExpected, CIndexTreeEvicting* pcTree);


//////////////////////////////////////////////////////////////////////////
//
// Initialises the tree with a strategy of its own and, for one that goes by
// the data's order, the strategy's orderer.
//
//////////////////////////////////////////////////////////////////////////
bool InitEvicting(CTestIndexTreeEvicting* pcIndexTree, CDurableFileController* pcController, const char* szSubDirectory, lsize uiCutoff, EIndexTreeEvctionStrategySystemType eStrategy)
{
	CLifeInit<CIndexTreeEvictionStrategy>	cStrategy;
	CLifeInit<CIndexTreeDataOrderer>		cDataOrderer;

	cStrategy = CIndexTreeEvictionStrategyFactory::Create(eStrategy);
	cDataOrderer.Init(cStrategy.GetLife()->GetDataOrderer(), false, false);
	return pcIndexTree->Init(pcController, szSubDirectory, uiCutoff, NULL, cStrategy, NULL, IKR_No, cDataOrderer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingAdd(EIndexKeyReverse eKeyReverse)
{
	CIndexTreeEvicting			cIndexTree;
	CIndexTreeEvictingAccess	cAccess;
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	int							iData;
	CChars						sz;

	cHelper.Init("Output" _FS_"IndexTreeEvicting0", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8 KB, NULL, LifeNull<CIndexTreeEvictionStrategy>(), NULL, eKeyReverse);
	cAccess.Init(&cIndexTree);

	iData = 78;
	cAccess.PutLongData(1LL, &iData, sizeof(int));
	sz.Init();
	cIndexTree.Print(&sz, true, false);
	if (eKeyReverse == IKR_Yes)
	{
		AssertStringApproximate(
			"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
			"+Memory:   root -> o . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  (DIRTY_PATH)\n"
			"-  File:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  (DIRTY_PATH)\n"
			"Key: ------------- [0x01 00 00 00 00 00 00 00] -------------\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   1(X) (DIRTY_NODE, DIRTY_PATH, HAS_DATA, NODES_EMPTY)\n"
			, sz.Text());
	}
	else if (eKeyReverse == IKR_No)
	{
		AssertStringApproximate(
			"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
			"+Memory:   root -> . o . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  (DIRTY_PATH)\n"
			"-  File:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  (DIRTY_PATH)\n"
			"Key: ------------- [0x01 00 00 00 00 00 00 00] -------------\n"
			" Memory:   1    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0    -> o  (DIRTY_PATH)\n"
			" Memory:   0(X) (DIRTY_NODE, DIRTY_PATH, HAS_DATA, NODES_EMPTY)\n"
			, sz.Text());
	}
	sz.Kill();

	AssertTrue(cAccess.Flush());
	sz.Init();
	cIndexTree.Print(&sz, true, false);
	if (eKeyReverse == IKR_Yes)
	{
		AssertStringApproximate(
			"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
			"   Both:   root -> 2:6 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  ()\n"
			"Key: ------------- [0x01 00 00 00 00 00 00 00] -------------\n"
			"   Both:   0    -> 2:5  ()\n"
			"   Both:   0    -> 2:4  ()\n"
			"   Both:   0    -> 2:3  ()\n"
			"   Both:   0    -> 2:2  ()\n"
			"   Both:   0    -> 2:1  ()\n"
			"   Both:   0    -> 2:0  ()\n"
			"   Both:   0    -> 1:0  ()\n"
			"   Both:   1(X) (HAS_DATA, NODES_EMPTY)\n"
			, sz.Text());
	}
	else if (eKeyReverse == IKR_No)
	{
		AssertStringApproximate(
			"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
			"   Both:   root -> . 2:6 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .  ()\n"
			"Key: ------------- [0x01 00 00 00 00 00 00 00] -------------\n"
			"   Both:   1    -> 2:5  ()\n"
			"   Both:   0    -> 2:4  ()\n"
			"   Both:   0    -> 2:3  ()\n"
			"   Both:   0    -> 2:2  ()\n"
			"   Both:   0    -> 2:1  ()\n"
			"   Both:   0    -> 2:0  ()\n"
			"   Both:   0    -> 1:0  ()\n"
			"   Both:   0(X) (HAS_DATA, NODES_EMPTY)\n"
			, sz.Text());
	}
	sz.Kill();

	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingEvictRandom(EIndexKeyReverse eKeyReverse)
{
	CTestIndexTreeEvicting				cIndexTree;
	CIndexTreeHelper					cHelper;
	CDurableFileController				cController;
	CIndexTreeEvictingAccess			cAccess;
	CIndexTreeEvictionStrategyRandom	cStrategy;
	CIndexTreeEvictedList				cIndexTreeEvictedList;   // CIndexTreeEvictionCallback
	lsize								sSize;
	CIndexTreeFileDefaultDataCallback	cWriterCallback;

	cHelper.Init("Output" _FS_"IndexTreeEvicting0a", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cIndexTreeEvictedList.Init();
	cController.Begin();
	cStrategy.Init(15);
	cIndexTree.Init(&cController, "Sub", 8 KB, &cIndexTreeEvictedList, LifeLocal<CIndexTreeEvictionStrategy>(&cStrategy), &cWriterCallback, eKeyReverse);
	cAccess.Init(&cIndexTree);


	sSize = cIndexTree.GetRoot()->CalculateNodeSize();
	AssertLong(2062LL, sSize);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(4136LL, sSize);
#elif defined(__W65C816__)
	AssertLong(3098LL, sSize);
#else
	AssertLong(3100LL, sSize);
#endif // BUILD_64

	cAccess.PutLongInt(1LL, 57);
	sSize = cIndexTree.GetRoot()->CalculateNodeSize();
	AssertLong(2062LL, sSize);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(4596LL, sSize);
#elif defined(__W65C816__)
	AssertLong(3404LL, sSize);
#else
	AssertLong(3424LL, sSize);
#endif // BUILD_64

	cAccess.Flush();
	sSize = cIndexTree.GetRoot()->CalculateNodeSize();
	AssertLSize(2062LL, sSize);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertSize(4596LL, sSize);
#elif defined(__W65C816__)
	AssertLSize(3404LL, sSize);
#else
	AssertLSize(3424LL, sSize);
#endif // BUILD_64

	cAccess.DeleteLong(1LL);
	cAccess.Flush();
	sSize = cIndexTree.GetRoot()->CalculateNodeSize();
	AssertLSize(2062LL, sSize);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertSize(4136LL, sSize);
#elif defined(__W65C816__)
	AssertLSize(3098LL, sSize);
#else
	AssertLSize(3100LL, sSize);
#endif // BUILD_64


	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cIndexTreeEvictedList.Kill();
	cController.Kill();
	cStrategy.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingPut(void)
{
	CTestIndexTreeEvicting				cIndexTree;
	CIndexTreeEvictedList				cEvictedNodes;
	CIndexTreeHelper					cHelper;
	CDurableFileController				cController;
	CIndexTreeEvictingAccess			cAccess;
	CMemoryAllocator					cAllocator;
	CGeneralMemory*						pcMemory;
	int									x;
	int32								y;
	CIndexTreeEvictionStrategyRandom	cStrategy;
	size								uiCacheSize;
	
	cAllocator.Init();
	pcMemory = cAllocator.GetMemory();
	cHelper.Init("Output" _FS_"IndexTreeEvicting1", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cController.Begin();
	cEvictedNodes.Init();
	cStrategy.Init(15);
	//Room for one key.  The nodes are bigger in a 64 bit build.
#ifdef BUILD_64
	uiCacheSize = 5000;
#else
	uiCacheSize = 3656;
#endif // BUILD_64
	cIndexTree.Init(&cController, "Here", uiCacheSize, &cEvictedNodes, LifeLocal<CIndexTreeEvictionStrategy>(&cStrategy), NULL, LifeLocal<CMallocator>(&cAllocator), IKR_No);
	cAccess.Init(&cIndexTree);

#ifdef BUILD_64
	AssertLong(4128, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3094, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3096, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	x = 1234;
	cAccess.PutStringInt("Tomato", x);
#ifdef BUILD_64
	AssertLong(4428LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3300LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3316LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	AssertLSize(1, cIndexTree.NumMemoryElements());
	AssertLSize(7, cIndexTree.NumMemoryNodes());
	AssertSize(7, strlen("Tomato") + 1);  //6 nodes for Tomato + the root node.
	AssertSize(0, cEvictedNodes.NumElements());
	cEvictedNodes.Clear();

	y = 567890;
	cAccess.PutStringInt("Plantation", y);

#ifdef BUILD_64
	AssertLong(4620LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3436LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3460LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	AssertSize(1, cEvictedNodes.NumElements());
	AssertString("Tomato", (char*)cEvictedNodes.GetKey(0));
	AssertInt(x, *((int*)cEvictedNodes.GetData(0)));
	AssertLSize(1, cIndexTree.NumMemoryElements());
	AssertLSize(11, cIndexTree.NumMemoryNodes());
	AssertSize(11, strlen("Plantation") + 1);  //10 nodes for Plantation + the root node.
	cEvictedNodes.Clear();

	AssertInt((int32)1234, cAccess.GetStringInt("Tomato"));

#ifdef BUILD_64
	AssertLong(4444LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3312LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3328LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	AssertSize(1, cEvictedNodes.NumElements());
	AssertString("Plantation", (char*)cEvictedNodes.GetKey(0));
	AssertInt(y, *((int32*)cEvictedNodes.GetData(0)));
	AssertLSize(1, cIndexTree.NumMemoryElements());
	AssertLSize(7, cIndexTree.NumMemoryNodes());

	cController.End();

	cAccess.Kill();
	cIndexTree.Kill();
	cEvictedNodes.Kill();
	cStrategy.Kill();
	cController.Kill();
	cHelper.Kill(true);

	cAllocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingEvictWithChildren(void)
{
	CIndexTreeEvictingAccess	cAccess;
	CIndexTreeHelper			cHelper;
	char						szAlbatros[] = "albatros";
	char						szAlba[] = "alba";
	char						szAlbaquerque[] = "albaquerque";
	CGeneralMemory*				pcMemory;
	CMemoryAllocator			cAllocator;
	CDurableFileController		cController;
	CIndexTreeEvicting			cIndexTree;
	SLogConfig					sLogConfig;

	cAllocator.Init();
	pcMemory = cAllocator.GetMemory();
	cHelper.Init("Output" _FS_"IndexTreeEvicting2", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8192, NULL, LifeNull<CIndexTreeEvictionStrategy>(), NULL, LifeLocal<CMallocator>(&cAllocator), IKR_No);
	cAccess.Init(&cIndexTree);

	AssertTrue(cAccess.PutStringString(szAlbatros, szAlbatros));
	AssertTrue(cAccess.PutStringString(szAlba, szAlba));
	AssertTrue(cAccess.PutStringString(szAlbaquerque, szAlbaquerque));
#ifdef BUILD_64
	AssertLong(4962LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3672LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3710LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cAccess.EvictString(szAlba));
	gcLogger.SetConfig(&sLogConfig);
#ifdef BUILD_64
	AssertLong(4962LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3672LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3710LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	AssertTrue(cAccess.EvictString(szAlbatros));
#ifdef BUILD_64
	AssertLong(4753LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3529LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3557LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cAccess.EvictString(szAlba));
	gcLogger.SetConfig(&sLogConfig);
#ifdef BUILD_64
	AssertLong(4753LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3529LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3557LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	AssertTrue(cAccess.EvictString(szAlbaquerque));
#ifdef BUILD_64
	AssertLong(4397LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3281LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3293LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	AssertTrue(cAccess.EvictString(szAlba));
#ifdef BUILD_64
	AssertLong(4128LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3094LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3096LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64

	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	AssertLong(0, pcMemory->GetTotalAllocatedMemory());
	cHelper.Kill(true);

	cController.Kill();
	cAllocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingFlushWithChildren(void)
{
	CIndexTreeEvictingAccess	cAccess;
	CIndexTreeHelper			cHelper;
	char						szAlbatros[] = "albatros";
	char						szAlba[] = "alba";
	char						szAlbaquerque[] = "albaquerque";
	CGeneralMemory*				pcMemory;
	CMemoryAllocator			cAllocator;
	CDurableFileController		cController;
	CIndexTreeEvicting			cIndexTree;
	char						szBatmobile[] = "batmobile";
	char						szBatcave[] = "batcave";
	char						szBathroom[] = "bathroom";
	CChars						szResult;

	cAllocator.Init();
	pcMemory = cAllocator.GetMemory();
	cHelper.Init("Output" _FS_"IndexTreeEvicting3", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8192, NULL, LifeNull<CIndexTreeEvictionStrategy>(), NULL, LifeLocal<CMallocator>(&cAllocator), IKR_No);
	cAccess.Init(&cIndexTree);
#ifdef BUILD_64
	AssertLong(4128LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3094LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3096LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	AssertTrue(cAccess.PutStringString(szAlbatros, szAlbatros));
	AssertTrue(cAccess.PutStringString(szAlba, szAlba));
	AssertTrue(cAccess.PutStringString(szAlbaquerque, szAlbaquerque));
#ifdef BUILD_64
	AssertLong(4962LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3672LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3710LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n" 
		"+Memory:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . o . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n" 
		"-  File:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n" 
		"Key: ------------- [alba] -------------\n"
		" Memory:   a    -> o \n"
		" Memory:   l    -> o \n"
		" Memory:   b    -> o \n"
		" Memory:   a(X) -> o . . o\n"
		"Key: ------------- [albaquerque] -------------\n"
		" Memory:   a    -> o \n" 
		" Memory:   l    -> o \n" 
		" Memory:   b    -> o \n" 
		" Memory:   a(X) -> o . . o \n" 
		" Memory:   q    -> o \n" 
		" Memory:   u    -> o \n" 
		" Memory:   e    -> o \n" 
		" Memory:   r    -> o \n" 
		" Memory:   q    -> o \n" 
		" Memory:   u    -> o \n" 
		" Memory:   e(X)\n" 
		"Key: ------------- [albatros] -------------\n" 
		" Memory:   a    -> o \n" 
		" Memory:   l    -> o \n" 
		" Memory:   b    -> o \n" 
		" Memory:   a(X) -> o . . o \n" 
		" Memory:   t    -> o \n" 
		" Memory:   r    -> o \n" 
		" Memory:   o    -> o \n" 
		" Memory:   s(X)", 
		&cIndexTree);
	AssertFalse(cIndexTree.IsFlushed());

	AssertTrue(cAccess.FlushString(szAlba));
	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . o \n"
		"-  File:   a(X) -> . . . . \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . o \n"
		"-  File:   a(X) -> . . . . \n"
		" Memory:   q    -> o \n"
		" Memory:   u    -> o \n"
		" Memory:   e    -> o \n"
		" Memory:   r    -> o \n"
		" Memory:   q    -> o \n"
		" Memory:   u    -> o \n"
		" Memory:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . o \n"
		"-  File:   a(X) -> . . . . \n"
		" Memory:   t    -> o \n"
		" Memory:   r    -> o \n"
		" Memory:   o    -> o \n"
		" Memory:   s(X)",
		&cIndexTree);
	AssertFalse(cIndexTree.IsFlushed());

	AssertTrue(cAccess.FlushString(szAlbatros));
	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . 2:5 \n"
		"-  File:   a(X) -> . . . 2:5 \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . 2:5 \n"
		"-  File:   a(X) -> . . . 2:5 \n"
		" Memory:   q    -> o \n"
		" Memory:   u    -> o \n"
		" Memory:   e    -> o \n"
		" Memory:   r    -> o \n"
		" Memory:   q    -> o \n"
		" Memory:   u    -> o \n"
		" Memory:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"+Memory:   a(X) -> o . . 2:5 \n"
		"-  File:   a(X) -> . . . 2:5 \n"
		"   Both:   t    -> 2:4 \n"
		"   Both:   r    -> 2:3 \n"
		"   Both:   o    -> 3:0 \n"
		"   Both:   s(X)",
		&cIndexTree);
	AssertFalse(cIndexTree.IsFlushed());

	AssertTrue(cAccess.FlushString(szAlbaquerque));
	AssertTree(
	"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   q    -> 2:10 \n"
		"   Both:   u    -> 2:9 \n"
		"   Both:   e    -> 2:8 \n"
		"   Both:   r    -> 2:7 \n"
		"   Both:   q    -> 2:6 \n"
		"   Both:   u    -> 4:0 \n"
		"   Both:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   t    -> 2:4 \n"
		"   Both:   r    -> 2:3 \n"
		"   Both:   o    -> 3:0 \n"
		"   Both:   s(X)",
		&cIndexTree);
	AssertTrue(cIndexTree.IsFlushed());
#ifdef BUILD_64
	AssertLong(4962LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3672LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3710LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64

	szResult = cAccess.GetStringString(szAlbatros);
	AssertString(szAlbatros, szResult.Text());	szResult.Kill();
	szResult = cAccess.GetStringString(szAlba);
	AssertString(szAlba, szResult.Text());	szResult.Kill();
	szResult = cAccess.GetStringString(szAlbaquerque);
	AssertString(szAlbaquerque, szResult.Text());	szResult.Kill();
	Pass();

	AssertTrue(cAccess.PutStringString(szAlbatros, szBatcave));
	AssertTrue(cAccess.PutStringString(szAlba, szBathroom));
#ifdef BUILD_64
	AssertLong(4965LL, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3675LL, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3713LL, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64
	Pass();

	szResult = cAccess.GetStringString(szAlbatros);
	AssertString(szBatcave, szResult.Text());	szResult.Kill();
	szResult = cAccess.GetStringString(szAlba);
	AssertString(szBathroom, szResult.Text());	szResult.Kill();
	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   q    -> 2:10 \n"
		"   Both:   u    -> 2:9 \n"
		"   Both:   e    -> 2:8 \n"
		"   Both:   r    -> 2:7 \n"
		"   Both:   q    -> 2:6 \n"
		"   Both:   u    -> 4:0 \n"
		"   Both:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 1:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   t    -> 2:4 \n"
		"   Both:   r    -> 2:3 \n"
		"   Both:   o    -> 3:0 \n"
		"   Both:   s(X)",
		&cIndexTree);

	AssertTrue(cAccess.FlushString(szAlba));
	AssertTrue(cAccess.FlushString(szAlbatros));
	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   q    -> 2:10 \n"
		"   Both:   u    -> 2:9 \n"
		"   Both:   e    -> 2:8 \n"
		"   Both:   r    -> 2:7 \n"
		"   Both:   q    -> 2:6 \n"
		"   Both:   u    -> 4:0 \n"
		"   Both:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   t    -> 2:4 \n"
		"   Both:   r    -> 2:3 \n"
		"   Both:   o    -> 2:12 \n"
		"   Both:   s(X)",
		&cIndexTree);

	AssertTrue(cAccess.PutStringString(szAlbaquerque, szBatmobile));
	AssertTrue(cAccess.FlushString(szAlbaquerque));
	AssertTrue(cIndexTree.IsFlushed());
	AssertTree(
		"= [IndexTreeEvicting]  =============================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================================\n"
		"   Both:   root -> . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . 2:2 . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . \n"
		"Key: ------------- [alba] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"Key: ------------- [albaquerque] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   q    -> 2:10 \n"
		"   Both:   u    -> 2:9 \n"
		"   Both:   e    -> 2:8 \n"
		"   Both:   r    -> 2:7 \n"
		"   Both:   q    -> 2:6 \n"
		"   Both:   u    -> 6:0 \n"
		"   Both:   e(X)\n"
		"Key: ------------- [albatros] -------------\n"
		"   Both:   a    -> 2:1 \n"
		"   Both:   l    -> 2:0 \n"
		"   Both:   b    -> 5:0 \n"
		"   Both:   a(X) -> 2:11 . . 2:5 \n"
		"   Both:   t    -> 2:4 \n"
		"   Both:   r    -> 2:3 \n"
		"   Both:   o    -> 2:12 \n"
		"   Both:   s(X)\n",
		&cIndexTree);

	cController.End();
	cIndexTree.Kill();
	cAccess.Kill();
	AssertLong(0, pcMemory->GetTotalAllocatedMemory());

	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8192, NULL, LifeNull<CIndexTreeEvictionStrategy>(), NULL, LifeLocal<CMallocator>(&cAllocator), IKR_No);
	cAccess.Init(&cIndexTree);
#ifdef BUILD_64
	AssertLong(4160, pcMemory->GetTotalAllocatedMemory());
#elif defined(__W65C816__)
	AssertLong(3116, pcMemory->GetTotalAllocatedMemory());
#else
	AssertLong(3120, pcMemory->GetTotalAllocatedMemory());
#endif // BUILD_64

	szResult = cAccess.GetStringString(szAlbatros);
	AssertString(szBatcave, szResult.Text());	szResult.Kill();
	szResult = cAccess.GetStringString(szAlba);
	AssertString(szBathroom, szResult.Text());	szResult.Kill();
	szResult = cAccess.GetStringString(szAlbaquerque);
	AssertString(szBatmobile, szResult.Text());	szResult.Kill();

	cController.End();
	cIndexTree.Kill();
	cAccess.Kill();
	AssertLong(0, pcMemory->GetTotalAllocatedMemory());
	cHelper.Kill(true);

	cController.Kill();
	cAllocator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingEvictLastAccessed(void)
{
	CTestIndexTreeEvicting					cIndexTree;
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CIndexTreeEvictingAccess				cAccess;
	CIndexTreeEvictionStrategyDataOrderer	cStrategy;
	CIndexTreeEvictedList					cIndexTreeEvictedList;
	CAccessDataOrderer						cOrderer;
	char									szData[1024];
	int										i;
	lsize									sSize;
	char*									szEvictedKey;
	size									uiCacheSize;

	for (i = 0; i < 1023; i++)
	{
		szData[i] = (char)('A' + i % 26);
	}
	szData[1023] = '\0';

	cHelper.Init("Output" _FS_"IndexTreeEvicting4", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cIndexTreeEvictedList.Init();
	cController.Begin();
	cOrderer.Init();
	cStrategy.Init(LifeLocal<CIndexTreeDataOrderer>(&cOrderer));
	//Room for three keys.  The nodes are bigger in a 64 bit build.
#ifdef BUILD_64
	uiCacheSize = 9 KB;
#else
	uiCacheSize = 8 KB;
#endif // BUILD_64
	cIndexTree.Init(&cController, "Sub", uiCacheSize, &cIndexTreeEvictedList, LifeLocal<CIndexTreeEvictionStrategy>(&cStrategy), NULL, IKR_No, LifeLocal<CIndexTreeDataOrderer>(&cOrderer));
	cAccess.Init(&cIndexTree);

	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(4136LL, sSize);
#elif defined(__W65C816__)
	AssertLong(3098LL, sSize);
#else
	AssertLong(3100LL, sSize);
#endif // BUILD_64
	AssertSize(0, cIndexTreeEvictedList.NumElements());

	cAccess.PutStringString("A0000001", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(5616LL, sSize);
#elif defined(__W65C816__)
	AssertLong(4424LL, sSize);
#else
	AssertLong(4444LL, sSize);
#endif // BUILD_64
	AssertSize(0, cIndexTreeEvictedList.NumElements());

	cAccess.PutStringString("B0000002", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(7096LL, sSize);
#elif defined(__W65C816__)
	AssertLong(5750LL, sSize);
#else
	AssertLong(5788LL, sSize);
#endif // BUILD_64
	AssertSize(0, cIndexTreeEvictedList.NumElements());

	cAccess.PutStringString("C0000003", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(8576LL, sSize);
#elif defined(__W65C816__)
	AssertLong(7076LL, sSize);
#else
	AssertLong(7132LL, sSize);
#endif // BUILD_64
	AssertSize(0, cIndexTreeEvictedList.NumElements());

	cAccess.PutStringString("D0000004", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(8576LL, sSize);
#elif defined(__W65C816__)
	AssertLong(7076LL, sSize);
#else
	AssertLong(7132LL, sSize);
#endif // BUILD_64
	AssertSize(1, cIndexTreeEvictedList.NumElements());
	szEvictedKey = (char*)cIndexTreeEvictedList.GetKey(0);
	AssertString("A0000001", szEvictedKey);
	cIndexTreeEvictedList.Clear();

	cAccess.PutStringString("E0000005", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(8576LL, sSize);
#elif defined(__W65C816__)
	AssertLong(7076LL, sSize);
#else
	AssertLong(7132LL, sSize);
#endif // BUILD_64
	AssertSize(1, cIndexTreeEvictedList.NumElements());
	szEvictedKey = (char*)cIndexTreeEvictedList.GetKey(0);
	AssertString("B0000002", szEvictedKey);
	cIndexTreeEvictedList.Clear();

	cAccess.PutStringString("G0000006", szData);
	sSize = cIndexTree.GetSystemMemorySize();
#ifdef BUILD_64
	AssertLong(8576LL, sSize);
#elif defined(__W65C816__)
	AssertLong(7076LL, sSize);
#else
	AssertLong(7132LL, sSize);
#endif // BUILD_64
	AssertSize(1, cIndexTreeEvictedList.NumElements());
	szEvictedKey = (char*)cIndexTreeEvictedList.GetKey(0);
	AssertString("C0000003", szEvictedKey);

	cAccess.Flush();
	cAccess.ValidateIndex();

	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cIndexTreeEvictedList.Kill();
	cController.Kill();
	cStrategy.Kill();
	cOrderer.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingEmpty(void)
{
	CIndexTreeEvictingAccess 				cAccess;
	CIndexTreeEvicting						cIndexTree;
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CIndexTreeEvictionStrategyDataOrderer	cEvictionStrategy;
	CAccessDataOrderer						cDataOrderer;

	cHelper.Init("Output" _FS_ "IndexTreeEvicting5", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDataOrderer.Init();
	cEvictionStrategy.Init(LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));

	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8 KB, NULL, LifeLocal<CIndexTreeEvictionStrategy>(&cEvictionStrategy), NULL, IKR_No, LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));
	cAccess.Init(&cIndexTree);

	cAccess.Flush();
	cAccess.ValidateIndex();

	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cController.Kill();
	cEvictionStrategy.Kill();
	cDataOrderer.Kill();

	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Discard kills a tree that is not flushed: what was flushed is in the files, what was not is lost.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingDiscard(void)
{
	CIndexTreeEvictingAccess 				cAccess;
	CIndexTreeEvicting						cIndexTree;
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CIndexTreeEvictionStrategyDataOrderer	cEvictionStrategy;
	CAccessDataOrderer						cDataOrderer;
	char									szData[32];

	cHelper.Init("Output" _FS_ "IndexTreeEvicting6", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDataOrderer.Init();
	cEvictionStrategy.Init(LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));
	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8 KB, NULL, LifeLocal<CIndexTreeEvictionStrategy>(&cEvictionStrategy), NULL, IKR_No, LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));
	cAccess.Init(&cIndexTree);

	AssertTrue(cAccess.PutStringString("Flushed", "Kept"));
	AssertTrue(cAccess.Flush());
	AssertTrue(cAccess.PutStringString("Unflushed", "Lost"));
	AssertFalse(cIndexTree.IsFlushed());

	cController.End();
	cAccess.Kill();
	cIndexTree.Discard();
	cEvictionStrategy.Kill();
	cDataOrderer.Kill();

	cDataOrderer.Init();
	cEvictionStrategy.Init(LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));
	cController.Begin();
	cIndexTree.Init(&cController, NULL, 8 KB, NULL, LifeLocal<CIndexTreeEvictionStrategy>(&cEvictionStrategy), NULL, IKR_No, LifeLocal<CIndexTreeDataOrderer>(&cDataOrderer));
	cAccess.Init(&cIndexTree);

	AssertString("Kept", cAccess.GetStringString("Flushed", szData));
	AssertFalse(cAccess.HasString("Unflushed"));
	AssertTrue(cIndexTree.IsFlushed());

	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cController.Kill();
	cEvictionStrategy.Kill();
	cDataOrderer.Kill();

	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertTree(const char* szExpected, CIndexTreeEvicting* pcTree)
{
	CChars	sz;

	sz.Init();
	pcTree->Print(&sz, false, false);
	AssertStringApproximate(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Keys put and then removed again and again stay within the cache: a written
// back tree keeps a removed key in memory until its removal is written, and
// writes the removals when nothing else can be evicted.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingEvictRemoved(void)
{
	CTestIndexTreeEvicting					cIndexTree;
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CIndexTreeEvictionStrategyDataOrderer	cStrategy;
	CAccessDataOrderer						cOrderer;
	char									szData[1024];
	char									szRead[1024];
	char									szKey[8];
	int										i;
	int										iRound;
	size									uiCacheSize;
	size									uiSize;

	for (i = 0; i < 1024; i++)
	{
		szData[i] = (char)('A' + i % 26);
	}

	cHelper.Init("Output" _FS_"IndexTreeEvicting5", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cController.Begin();
	cOrderer.Init();
	cStrategy.Init(LifeLocal<CIndexTreeDataOrderer>(&cOrderer));
	//Room for the tree's nodes and a few keys, but not the 20 put each round.
	uiCacheSize = 16 KB;
	cIndexTree.Init(&cController, "Sub", uiCacheSize, NULL, LifeLocal<CIndexTreeEvictionStrategy>(&cStrategy), NULL, IKR_No, LifeLocal<CIndexTreeDataOrderer>(&cOrderer));

	for (iRound = 0; iRound < 5; iRound++)
	{
		for (i = 0; i < 20; i++)
		{
			snprintf(szKey, sizeof(szKey), "Key%02d", i);
			szData[0] = (char)('a' + iRound);
			AssertTrue(cIndexTree.Put((uint8*)szKey, 5, szData, 1024));
			AssertTrue(cIndexTree.GetSystemMemorySize() <= uiCacheSize);
		}
		for (i = 0; i < 20; i++)
		{
			snprintf(szKey, sizeof(szKey), "Key%02d", i);
			AssertTrue(cIndexTree.Get((uint8*)szKey, 5, szRead, &uiSize, 1024));
			AssertSize(1024, uiSize);
			AssertChar((char)('a' + iRound), szRead[0]);
			AssertTrue(cIndexTree.Remove((uint8*)szKey, 5));
			AssertTrue(cIndexTree.GetSystemMemorySize() <= uiCacheSize);
		}
		AssertFalse(cIndexTree.Get((uint8*)"Key00", 5, szRead, &uiSize, 1024));
	}

	AssertTrue(cIndexTree.Flush());
	AssertTrue(cIndexTree.IsFlushed());
	cController.End();
	cIndexTree.Kill();
	cStrategy.Kill();
	cOrderer.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The key of a number: one to three letters, so that some keys start as
// others do.
//
//////////////////////////////////////////////////////////////////////////
static size SmallCacheKey(size uiKey, char* szKey)
{
	size	uiLength;

	uiLength = 0;
	do
	{
		szKey[uiLength] = (char)('a' + (uiKey % 4));
		uiLength++;
		uiKey /= 4;
	}
	while (uiKey != 0);
	szKey[uiLength] = 0;
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// Keys are put, got and removed at random in a tree whose cache holds uiRoom
// bytes more than the root's children take, which are always in memory, and
// some fewer.  The tree has what was put, however much it evicts.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingSmallCache(EIndexTreeEvctionStrategySystemType eStrategy, int iRoom)
{
	CIndexTreeHelper		cHelper;
	CDurableFileController	cController;
	CTestIndexTreeEvicting	cIndexTree;
	CRandom					cRandom;
	SLogConfig				sLogConfig;
	int32					aiValues[SMALL_CACHE_KEYS];
	char					szKey[8];
	size					uiKeySize;
	size					uiKey;
	int						i;
	int						iPass;
	int						iWrong;
	int32					iValue;
	int64					iNumElements;
	lsize					uiCutoff;

	memset(aiValues, 0, sizeof(aiValues));
	uiCutoff = (lsize)((int32)256 * (int32)sizeof(CIndexTreeChildNode) + iRoom);
	cHelper.Init("Output" _FS_ "IndexTreeEvictingSmall", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cRandom.Init(1709);

	//A cache too small for the root logs an error at every key.
	sLogConfig = gcLogger.SetSilent();
	iWrong = 0;
	for (iPass = 0; iPass < 3; iPass++)
	{
		cController.Begin();
		AssertTrue(InitEvicting(&cIndexTree, &cController, "Small", uiCutoff, eStrategy));
		for (i = 0; i < SMALL_CACHE_STEPS; i++)
		{
			uiKey = (size)cRandom.Next(0, SMALL_CACHE_KEYS - 1);
			uiKeySize = SmallCacheKey(uiKey, szKey);
			switch (cRandom.Next(0, 3))
			{
				case 0:
				case 1:
					iValue = (int32)iPass * SMALL_CACHE_STEPS + i + 1;
					iWrong += !cIndexTree.Put((uint8*)szKey, uiKeySize, &iValue, sizeof(int32));
					aiValues[uiKey] = iValue;
					break;

				case 2:
					iWrong += (cIndexTree.Remove((uint8*)szKey, uiKeySize) != (aiValues[uiKey] != 0));
					aiValues[uiKey] = 0;
					break;

				default:
					iValue = 0;
					iWrong += (cIndexTree.Get((uint8*)szKey, uiKeySize, &iValue, NULL, sizeof(int32)) != (aiValues[uiKey] != 0));
					iWrong += (iValue != aiValues[uiKey]);
					break;
			}
		}

		iNumElements = 0;
		for (uiKey = 0; uiKey < SMALL_CACHE_KEYS; uiKey++)
		{
			iNumElements += (aiValues[uiKey] != 0);
		}
		AssertLong(iNumElements, cIndexTree.NumElements());
		AssertTrue(cIndexTree.Flush());
		AssertTrue(cIndexTree.IsFlushed());
		AssertTrue(cIndexTree.ValidateIndexTree());
		AssertTrue(cController.End());
		cIndexTree.Kill();
	}
	AssertInt(0, iWrong);
	gcLogger.SetConfig(&sLogConfig);

	cRandom.Kill();
	cController.Kill();
	cHelper.RemoveWorkingDirectory();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingSmallCaches(void)
{
	TestIndexTreeEvictingSmallCache(ITESST_Access, -100);
	TestIndexTreeEvictingSmallCache(ITESST_Access, 600);
	TestIndexTreeEvictingSmallCache(ITESST_Random, -100);
	TestIndexTreeEvictingSmallCache(ITESST_Random, 600);
	TestIndexTreeEvictingSmallCache(ITESST_Modification, 600);
	TestIndexTreeEvictingSmallCache(ITESST_Creation, 600);
}


//////////////////////////////////////////////////////////////////////////
//
// Look-ups of keys that aren't there leave no nodes in memory, and those another way leaves are freed when
// there is nothing else to evict.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingLookUpsMissing(void)
{
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CTestIndexTreeEvicting					cIndexTree;
	CIndexTreeEvictingAccess				cAccess;
	CChars									szKey;
	lsize									uiNodes;
	lsize									uiCutoff;
	int										i;

	cHelper.Init("Output" _FS_"IndexTreeEvictingMissing", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	uiCutoff = (lsize)((int32)256 * (int32)sizeof(CIndexTreeChildNode) + 1500);

	cController.Begin();
	AssertTrue(InitEvicting(&cIndexTree, &cController, NULL, uiCutoff, ITESST_Access));
	cAccess.Init(&cIndexTree);
	for (i = 0; i < 100; i++)
	{
		szKey.Init();
		//noinspection HelperBypassed: that is another test's element
		szKey.Append((char)('A' + i % 26));
		szKey.Append((char)('a' + i / 26));
		szKey.Append("Key");
		AssertTrue(cAccess.PutStringInt(szKey.Text(), i));
		szKey.Kill();
	}
	AssertTrue(cIndexTree.Flush());
	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();

	cController.Begin();
	AssertTrue(InitEvicting(&cIndexTree, &cController, NULL, uiCutoff, ITESST_Access));
	cAccess.Init(&cIndexTree);
	AssertInt(0, cAccess.GetStringInt("AaKey"));
	uiNodes = cIndexTree.NumMemoryNodes();
	AssertLSize(6, uiNodes);
	for (i = 0; i < 26; i++)
	{
		szKey.Init();
		szKey.Append((char)('A' + i));
		szKey.Append("bKeen");
		AssertFalse(cIndexTree.Get((uint8*)szKey.Text(), szKey.Length(), NULL, NULL, 0));
		AssertFalse(cIndexTree.HasKey((uint8*)szKey.Text(), 4));
		AssertFalse(cIndexTree.Remove((uint8*)szKey.Text(), 3));
		AssertSize(0, cIndexTree.GetDataSize((uint8*)szKey.Text(), szKey.Length()));
		szKey.Kill();
		AssertLSize(uiNodes, cIndexTree.NumMemoryNodes());
	}
	AssertInt(0, cAccess.GetStringInt("AaKey"));

	//These stay, until the next key can't find room.
	for (i = 0; i < 26; i++)
	{
		szKey.Init();
		szKey.Append((char)('A' + i));
		szKey.Append("bKeen");
		AssertFalse(cIndexTree.GetWithoutEviction((uint8*)szKey.Text(), szKey.Length(), NULL, NULL, 0));
		szKey.Kill();
	}
	AssertTrue(cIndexTree.GetSystemMemorySize() > uiCutoff);
	AssertInt(1, cAccess.GetStringInt("BaKey"));
	AssertTrue(cIndexTree.GetSystemMemorySize() <= uiCutoff);
	AssertInt(27, cAccess.GetStringInt("BbKey"));
	AssertLSize(2, cIndexTree.NumMemoryElements());

	AssertTrue(cIndexTree.Flush());
	AssertTrue(cIndexTree.ValidateIndexTree());
	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A key that starts all the others doesn't stop them being evicted.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingPrefix(void)
{
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CTestIndexTreeEvicting					cIndexTree;
	CIndexTreeEvictingAccess				cAccess;
	CChars									szKey;
	lsize									uiCutoff;
	int										i;
	int										iOver;

	cHelper.Init("Output" _FS_"IndexTreeEvictingPrefix", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	uiCutoff = (lsize)((int32)256 * (int32)sizeof(CIndexTreeChildNode) + 4000);

	cController.Begin();
	AssertTrue(InitEvicting(&cIndexTree, &cController, NULL, uiCutoff, ITESST_Access));
	cAccess.Init(&cIndexTree);
	AssertTrue(cAccess.PutStringInt("Key", 1000));
	iOver = 0;
	for (i = 0; i < 100; i++)
	{
		szKey.Init("Key");
		//noinspection HelperBypassed: that is another test's element
		szKey.Append((char)('A' + i % 26));
		szKey.Append((char)('a' + i / 26));
		AssertTrue(cAccess.PutStringInt(szKey.Text(), i));
		szKey.Kill();
		iOver += (cIndexTree.GetSystemMemorySize() > uiCutoff);
	}
	AssertInt(0, iOver);
	AssertTrue(cIndexTree.NumMemoryElements() < 60);
	AssertInt(1000, cAccess.GetStringInt("Key"));
	AssertInt(0, cAccess.GetStringInt("KeyAa"));
	AssertInt(99, cAccess.GetStringInt("KeyVd"));
	AssertLong(101, cIndexTree.NumElements());

	AssertTrue(cIndexTree.Flush());
	AssertTrue(cIndexTree.ValidateIndexTree());
	cController.End();
	cAccess.Kill();
	cIndexTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A tree that refuses to be killed can be used, flushed and killed again (AddressSanitizer says if its orderer has gone).
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvictingKillRefused(void)
{
	CIndexTreeHelper						cHelper;
	CDurableFileController					cController;
	CTestIndexTreeEvicting					cIndexTree;
	CIndexTreeEvictingAccess				cAccess;
	SLogConfig								sLogConfig;

	cHelper.Init("Output" _FS_"IndexTreeEvictingRefused", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cController.Begin();
	AssertTrue(InitEvicting(&cIndexTree, &cController, NULL, 64 KB, ITESST_Access));
	cAccess.Init(&cIndexTree);
	AssertTrue(cAccess.PutStringInt("Kept", 73));
	sLogConfig = gcLogger.SetSilent();
	cIndexTree.Kill();
	//noinspection KillPaths: the Kill was refused.
	cIndexTree.Discard();
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(73, cAccess.GetStringInt("Kept"));
	AssertTrue(cAccess.PutStringInt("Other", 74));
	AssertTrue(cIndexTree.Remove((uint8*)"Kept", 4));
	AssertTrue(cIndexTree.Flush());
	cController.End();
	cAccess.Kill();
	//noinspection KillPaths: the first Kill was refused.
	cIndexTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeEvicting(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestIndexTreeEvictingEmpty();
	TestIndexTreeEvictingDiscard();
	TestIndexTreeEvictingAdd(IKR_Yes);
	TestIndexTreeEvictingAdd(IKR_No);
	TestIndexTreeEvictingPut();
	TestIndexTreeEvictingEvictWithChildren();
	TestIndexTreeEvictingFlushWithChildren();
	TestIndexTreeEvictingEvictRandom(IKR_Yes);
	TestIndexTreeEvictingEvictRandom(IKR_No);
	TestIndexTreeEvictingEvictLastAccessed();
	TestIndexTreeEvictingEvictRemoved();
	TestIndexTreeEvictingSmallCaches();
	TestIndexTreeEvictingLookUpsMissing();
	TestIndexTreeEvictingPrefix();
	TestIndexTreeEvictingKillRefused();
	
	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

