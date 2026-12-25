#include "BaseLib/DataMemory.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/Define.h"
#include "BaseLib/StdRandom.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LifeCycle.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/DurableFileController.h"
#include "BaseLib/NamedIndexedData.h"
#include "BaseLib/ValueIndexedDataConfig.h"
#include "BaseLib/ValueNamedIndexesConfig.h"
#include "BaseLib/IndexTreeEvictionCounter.h"
#include "BaseLib/IndexedDataEvictionCounter.h"
#include "BaseLib/IndexTreeEvictionStrategyRandom.h"
#include "TestLib/Assert.h"
#include "TestLib/Words.h"
#include "TestLib/AssertStatistics.h"
#include "NamedIndexedDataObject.h"


//The index nodes are bigger in a 64 bit build so the index cache needs more room before it can evict anything.
#ifdef BUILD_64
#define EVICTION_TEST_INDEX_CACHE_SIZE	(12 KB)
#else
#define EVICTION_TEST_INDEX_CACHE_SIZE	(8 KB)
#endif // BUILD_64


//More bytes than a program can be given.  malloc takes no more than a pointer can count, and lsize is wider than that
//in a 32 bit program.
#ifdef BUILD_64
static volatile lsize	guiTooMuchMemory = MAX_LSIZE / 2;  //Volatile, so that a compiler can't warn of the size.
#else
static volatile lsize	guiTooMuchMemory = 0xF0000000;
#endif // BUILD_64


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataInit(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	
	cFileUtil.RemoveDir("Output" _FS_ "Database1");

	cController.Init("Output" _FS_ "Database1" _FS_ "R", "Output" _FS_ "Database1" _FS_ "W");
	cController.SetSync(DS_No);

	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);

	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
	
	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cController.Kill();

	cDatabase.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "Database1");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataAddString(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cObject2;
	CTestNamedIndexedDataObject			cResult;
	bool								bResult;

	cFileUtil.RemoveDir("Output" _FS_ "Database2");

	/// Add Name and Index
	cController.Init("Output" _FS_ "Database2" _FS_ "R", "Output" _FS_ "Database2" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	cObject1.Init("Rutherford", 1871, 1937);
	cDatabase.Add(0x0102LL, "Ernest", &cObject1, cObject1.Size());
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	cObject2.Init("Bohr", 1885, 1962);
	cDatabase.Add(0x0203LL, "Niels", &cObject2, cObject2.Size());
	cDatabase.Flush();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();



	//Get by Name
	cController.Init("Output" _FS_ "Database2" _FS_ "R", "Output" _FS_ "Database2" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	bResult = cDatabase.Get("Ernest", &cResult);
	AssertTrue(bResult);
	AssertString("Rutherford", cResult.mszString);
	AssertLong(1871, cResult.miNumberX);
	AssertLong(1937, cResult.miNumberY);

	bResult = cDatabase.Get("Niels", &cResult);
	AssertTrue(bResult);
	AssertString("Bohr", cResult.mszString);
	AssertLong(1885, cResult.miNumberX);
	AssertLong(1962, cResult.miNumberY);
	cController.End();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cController.Kill();
	cDatabase.Kill();


	//Get by Index
	cController.Init("Output" _FS_ "Database2" _FS_ "R", "Output" _FS_ "Database2" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	bResult = cDatabase.Get(0x0203LL, &cResult);
	AssertTrue(bResult);
	AssertString("Bohr", cResult.mszString);
	AssertLong(1885, cResult.miNumberX);
	AssertLong(1962, cResult.miNumberY);

	bResult = cDatabase.Get(0x0102, &cResult);
	AssertTrue(bResult);
	AssertString("Rutherford", cResult.mszString);
	AssertLong(1871, cResult.miNumberX);
	AssertLong(1937, cResult.miNumberY);
	cController.End();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cController.Kill();
	cDatabase.Kill();


	//Size by Index
	cController.Init("Output" _FS_ "Database2" _FS_ "R", "Output" _FS_ "Database2" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	AssertLSize(sizeof(CTestNamedIndexedDataObject), cDatabase.Size(0x0203));
	AssertLSize(sizeof(CTestNamedIndexedDataObject), cDatabase.Size(0x0102));
	AssertLong(2, cDatabase.NumIndices());
	AssertLong(2, cDatabase.NumNames());
	cController.End();


	cIndexEvictionStrategy.Kill();
	cNamedEvictionStrategy.Kill();
	cDatabase.Kill();
	cController.Kill();


	cFileUtil.RemoveDir("Output" _FS_ "Database2");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataAddChars(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cResult;
	bool								bResult;
	CChars								szName;
	lsize								uiDataSize;

	cFileUtil.RemoveDir("Output" _FS_ "Database2a");

	/// Add Name and Index
	cController.Init("Output" _FS_ "Database2a" _FS_ "R", "Output" _FS_ "Database2a" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	szName.Init("Ernest");
	cObject1.Init("Rutherford", 1871, 1937);
	cDatabase.Add(1LL, &szName, &cObject1, cObject1.Size());
	szName.Kill();
	cDatabase.Flush();
	cController.End();
	cIndexEvictionStrategy.Kill();
	cNamedEvictionStrategy.Kill();
	cController.Kill();
	cDatabase.Kill();


	//Get by Name
	cController.Init("Output" _FS_ "Database2a" _FS_ "R", "Output" _FS_ "Database2a" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	szName.Init("Ernest");
	bResult = cDatabase.Get(&szName, &uiDataSize, &cResult, cResult.Size());
	szName.Kill();
	AssertLSize(sizeof(CTestNamedIndexedDataObject), uiDataSize);
	AssertTrue(bResult);
	AssertString("Rutherford", cResult.mszString);
	AssertLong(1871, cResult.miNumberX);
	AssertLong(1937, cResult.miNumberY);
	AssertLong(1, cDatabase.NumIndices());
	AssertLong(1, cDatabase.NumNames());
	cController.End();


	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database2a");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataAddBad(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	SLogConfig							sLogConfig;
	CChars								szName;

	cFileUtil.RemoveDir("Output" _FS_ "Database2b");

	cController.Init("Output" _FS_ "Database2b" _FS_ "R", "Output" _FS_ "Database2b" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	cObject1.Init("Wild Butterfly", 1871, 1937);
	szName.Init("Hello");
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cDatabase.Add(1LL, (char*)NULL, &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(1LL, (CChars*)NULL, &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(INVALID_O_INDEX, "Hello", &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(INVALID_O_INDEX, &szName, &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(NULL_O_INDEX, &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(INVALID_O_INDEX, &cObject1, cObject1.Size()));
	AssertFalse(cDatabase.Add(1LL, "Hello", NULL, 0));
	AssertFalse(cDatabase.Add(1LL, &szName, NULL, 0));
	AssertFalse(cDatabase.Add(1LL, NULL, 0));
	gcLogger.SetConfig(&sLogConfig);
	szName.Kill();
	AssertLong(0, cDatabase.NumIndices());
	AssertLong(0, cDatabase.NumNames());
	cController.End();


	cDatabase.Kill();
	cController.Kill();
	cIndexEvictionStrategy.Kill();
	cNamedEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database2b");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataAddIndex(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cResult;

	cFileUtil.RemoveDir("Output" _FS_ "Database2c");

	/// Add Index
	cController.Init("Output" _FS_ "Database2c" _FS_ "R", "Output" _FS_ "Database2c" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	cObject1.Init("Rutherford", 1871, 1937);
	cDatabase.Add(0x56788435450563LL, &cObject1, cObject1.Size());
	cDatabase.Flush();
	cController.End();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cController.Kill();
	cDatabase.Kill();


	//Get by Index
	cController.Init("Output" _FS_ "Database2c" _FS_ "R", "Output" _FS_ "Database2c" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	AssertFalse(cDatabase.Get("Ernest", &cResult));
	AssertTrue(cDatabase.Get(0x56788435450563LL, &cResult));
	AssertString("Rutherford", cResult.mszString);
	AssertLong(1871, cResult.miNumberX);
	AssertLong(1937, cResult.miNumberY);
	AssertLong(1, cDatabase.NumIndices());
	AssertLong(0, cDatabase.NumNames());
	cController.End();


	cIndexEvictionStrategy.Kill();
	cNamedEvictionStrategy.Kill();
	cDatabase.Kill();
	cController.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database2c");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataGetName(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	size								pai[512];
	CChars								szName;

	cFileUtil.RemoveDir("Output" _FS_ "Database3");

	cController.Init("Output" _FS_ "Database3" _FS_ "R", "Output" _FS_ "Database3" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	memset(pai, 0x04, sizeof(pai));
	cDatabase.Add(0x89072fc3, "graphics/world/city1.3ds", pai, sizeof(pai));

	szName.Init();
	AssertTrue(cDatabase.GetName(0x89072fc3, &szName));
	AssertString("graphics/world/city1.3ds", szName.Text());
	szName.Kill();
	szName.Init();
	AssertFalse(cDatabase.GetName(0x89072fc4, &szName));
	szName.Kill();

	cDatabase.Flush();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database3");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataGetLargerThanCache(void)
{
	//A record bigger than the whole data cache is read straight from its file.  Reads asked for fewer bytes than
	//the record holds must get only those bytes, not the whole record written past the end of the buffer.
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	uint8								auiRecord[12 KB];
	uint8								auiGuarded[100 + 64];
	CChars								szName;
	lsize								uiDataSize;
	size								i;
	bool								bGuardIntact;
	OIndex								oi;

	cFileUtil.RemoveDir("Output" _FS_ "Database10");

	cController.Init("Output" _FS_ "Database10" _FS_ "R", "Output" _FS_ "Database10" _FS_ "W");
	cController.SetSync(DS_No);
	cNamedEvictionStrategy.Init(32);
	cIndexEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	oi = 0x5c3a91;
	for (i = 0; i < sizeof(auiRecord); i++)
	{
		auiRecord[i] = (uint8)(i * 7 + 3);
	}

	cController.Begin();
	AssertTrue(cDatabase.Add(oi, "large/record.bin", auiRecord, sizeof(auiRecord)));
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	AssertLong(sizeof(auiRecord), cDatabase.Size(oi));

	memset(auiGuarded, 0xA5, sizeof(auiGuarded));
	uiDataSize = 0;
	AssertTrue(cDatabase.Get(oi, &uiDataSize, auiGuarded, 100));
	AssertLong(sizeof(auiRecord), uiDataSize);
	AssertMemory(auiRecord, auiGuarded, 100);
	bGuardIntact = true;
	for (i = 100; i < sizeof(auiGuarded); i++)
	{
		bGuardIntact &= auiGuarded[i] == 0xA5;
	}
	AssertTrue(bGuardIntact);

	memset(auiGuarded, 0xA5, sizeof(auiGuarded));
	szName.Init();
	AssertTrue(cDatabase.GetWithName(oi, &szName, &uiDataSize, auiGuarded, 100));
	AssertString("large/record.bin", szName.Text());
	szName.Kill();
	AssertMemory(auiRecord, auiGuarded, 100);
	bGuardIntact = true;
	for (i = 100; i < sizeof(auiGuarded); i++)
	{
		bGuardIntact &= auiGuarded[i] == 0xA5;
	}
	AssertTrue(bGuardIntact);

	szName.Init();
	AssertTrue(cDatabase.GetName(oi, &szName));
	AssertString("large/record.bin", szName.Text());
	szName.Kill();

	cDatabase.Flush();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database10");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataSetIndex(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cResult;

	cFileUtil.RemoveDir("Output" _FS_ "Database4");

	cController.Init("Output" _FS_ "Database4" _FS_ "R", "Output" _FS_ "Database4" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	cObject1.Init("Those an equal point no years do.", 456754674567, 192345324532);
	cDatabase.Add(0xf97f3227894f783eLL, "Depend warmth fat but her but played", &cObject1, cObject1.Size());
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	AssertTrue(cDatabase.Set(0xf97f3227894f783eLL, &cObject1));
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	AssertTrue(cDatabase.Get("Depend warmth fat but her but played", &cResult));
	AssertString("Those an equal point no years do.", cResult.mszString);
	AssertLong(456754674567, cResult.miNumberX);
	AssertLong(192345324532, cResult.miNumberY);
	AssertTrue(cDatabase.Get(0xf97f3227894f783eLL, &cResult));
	AssertString("Those an equal point no years do.", cResult.mszString);
	AssertLong(456754674567, cResult.miNumberX);
	AssertLong(192345324532, cResult.miNumberY);
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database4");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataSet(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cObject2;
	CTestNamedIndexedDataObject			cObject3;
	CTestNamedIndexedDataObject			cResult;
	CChars								sz;

	cFileUtil.RemoveDir("Output" _FS_ "Database4a");

	cController.Init("Output" _FS_ "Database4a" _FS_ "R", "Output" _FS_ "Database4a" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	cObject1.Init("Those an equal point no years do.", 456754674567, 192345324532);
	cDatabase.Add(0xf97f3227894f783eLL, "Depend warmth fat but her but played", &cObject1, cObject1.Size());
	cObject2.Init("Shy and subjects wondered trifling.", 7682493597, 328476355);
	cDatabase.Add(0xd678f6989c68234aLL, "Prudent cordial comfort do no on colonel as assured chicken", &cObject2, cObject2.Size());
	cObject3.Init("Terminated uncommonly at at estimating.", 87632234423, 3948765293847);
	cDatabase.Add(0xf9786d986987bcd1LL, "Ten behaviour met moonlight extremity acuteness direction", &cObject3, cObject2.Size());
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	AssertTrue(cDatabase.Get(0xf97f3227894f783eLL, &cResult));
	AssertTrue(cDatabase.Get(0xd678f6989c68234aLL, &cResult));
	AssertTrue(cDatabase.Get(0xf9786d986987bcd1LL, &cResult));
	AssertFalse(cDatabase.Get(0xf97f3227894f783fLL, &cResult));
	AssertFalse(cDatabase.Get(0xe678f6989c68234aLL, &cResult));
	AssertFalse(cDatabase.Get(0xf9786d996987bcd1LL, &cResult));
	AssertString("Terminated uncommonly at at estimating.", cResult.mszString);
	AssertLong(87632234423, cResult.miNumberX);
	AssertLong(3948765293847, cResult.miNumberY);

	cObject1.Init("Certainty listening no no behaviour.", 192345324532, 456754674567);
	AssertTrue(cDatabase.Set("Ten behaviour met moonlight extremity acuteness direction", &cObject1));
	cObject2.Init("Because add why not esteems amiable him.", 867575634, 75684567698873423);
	sz.Init("Prudent cordial comfort do no on colonel as assured chicken");
	AssertTrue(cDatabase.Set(&sz, &cObject2));
	cObject3.Init("Answer living law things either sir bed length.", 4657587587534, 327649823);
	AssertTrue(cDatabase.Set(0xf97f3227894f783eLL, &cObject3));
	cDatabase.Flush();
	cController.End();

	cController.Begin();
	AssertTrue(cDatabase.Get(0xf97f3227894f783eLL, &cResult));
	AssertString("Answer living law things either sir bed length.", cResult.mszString);
	AssertLong(4657587587534, cResult.miNumberX);
	AssertLong(327649823, cResult.miNumberY);
	AssertTrue(cDatabase.Get(&sz, &cResult));
	AssertString("Because add why not esteems amiable him.", cResult.mszString);
	AssertLong(867575634, cResult.miNumberX);
	AssertLong(75684567698873423, cResult.miNumberY);
	AssertTrue(cDatabase.Get("Prudent cordial comfort do no on colonel as assured chicken", &cResult));
	AssertString("Because add why not esteems amiable him.", cResult.mszString);
	AssertLong(867575634, cResult.miNumberX);
	AssertLong(75684567698873423, cResult.miNumberY);
	sz.Kill();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database4a");
}


struct STestNamedStrings
{
	CNamedIndexedData					cDatabase;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;

	void Init(void)
	{
		CFileUtil						cFileUtil;
		CLifeInit<CIndexedDataConfig>	cIndexConfig;
		CLifeInit<CNamedIndexesConfig>	cNamedConfig;

		cFileUtil.RemoveDir("Output" _FS_ "Database4b");
		cController.Init("Output" _FS_ "Database4b" _FS_ "R", "Output" _FS_ "Database4b" _FS_ "W");
		cController.SetSync(DS_No);
		cIndexEvictionStrategy.Init(32);
		cNamedEvictionStrategy.Init(32);
		cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
		cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
		AssertTrue(cController.Begin());
		AssertTrue(cDatabase.Init(&cController, cIndexConfig, cNamedConfig));
	}

	//What was put is read back from the files.
	void Commit(void)
	{
		AssertTrue(cDatabase.Flush());
		AssertTrue(cController.End());
		AssertTrue(cController.Begin());
	}

	void Kill(void)
	{
		CFileUtil	cFileUtil;

		Commit();
		AssertTrue(cController.End());
		cDatabase.Kill();
		cController.Kill();
		cNamedEvictionStrategy.Kill();
		cIndexEvictionStrategy.Kill();
		cFileUtil.RemoveDir("Output" _FS_ "Database4b");
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertNamedString(const char* szExpected, OIndex oi, CNamedIndexedData* pcDatabase)
{
	char	szData[32];
	lsize	uiSize;

	memset(szData, 0, 32);
	AssertTrue(pcDatabase->Get(oi, &uiSize, szData, 32));
	AssertLSize(strlen(szExpected) + 1, uiSize);
	AssertString(szExpected, szData);
}


//////////////////////////////////////////////////////////////////////////
//
// A Set that is refused leaves the records as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataSetBad(void)
{
	STestNamedStrings	sNamed;
	SLogConfig			sLogConfig;
	CChars				szName;

	sNamed.Init();
	AssertTrue(sNamed.cDatabase.Add(1LL, "First", (void*)"One", 4));
	AssertTrue(sNamed.cDatabase.Add(2LL, (void*)"Two", 4));

	szName.Init("Third");
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(sNamed.cDatabase.Set(3LL, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set(INVALID_O_INDEX, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set("Third", (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set(&szName, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set("", (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set((char*)NULL, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Set((CChars*)NULL, (void*)"Bad", 4));
	gcLogger.SetConfig(&sLogConfig);
	szName.Kill();

	sNamed.Commit();
	AssertNamedString("One", 1LL, &sNamed.cDatabase);
	AssertNamedString("Two", 2LL, &sNamed.cDatabase);
	AssertFalse(sNamed.cDatabase.Contains(3LL));
	AssertLong(2, sNamed.cDatabase.NumIndices());
	AssertLong(1, sNamed.cDatabase.NumNames());
	sNamed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a record or changes it, and with a name only if the two belong together.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataPut(void)
{
	STestNamedStrings	sNamed;
	SLogConfig			sLogConfig;
	CChars				szName;

	sNamed.Init();
	szName.Init("Second");
	AssertTrue(sNamed.cDatabase.Put(1LL, "First", (void*)"One", 4));
	AssertTrue(sNamed.cDatabase.Put(2LL, &szName, (void*)"Two", 4));
	AssertTrue(sNamed.cDatabase.Put(3LL, (void*)"Three", 6));
	AssertTrue(sNamed.cDatabase.Put(4LL, (char*)NULL, (void*)"Four", 5));
	sNamed.Commit();
	AssertNamedString("One", 1LL, &sNamed.cDatabase);
	AssertNamedString("Two", 2LL, &sNamed.cDatabase);
	AssertNamedString("Three", 3LL, &sNamed.cDatabase);
	AssertNamedString("Four", 4LL, &sNamed.cDatabase);
	AssertLong(4, sNamed.cDatabase.NumIndices());
	AssertLong(2, sNamed.cDatabase.NumNames());

	AssertTrue(sNamed.cDatabase.Put(1LL, "First", (void*)"One is longer", 14));
	AssertTrue(sNamed.cDatabase.Put(2LL, (void*)"2", 2));
	AssertTrue(sNamed.cDatabase.Put(3LL, (void*)"Third", 6));

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(sNamed.cDatabase.Put(1LL, &szName, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Put(5LL, "First", (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Put(3LL, "Third", (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Put(3LL, (char*)NULL, (void*)"Bad", 4));
	AssertFalse(sNamed.cDatabase.Put(5LL, "", (void*)"Bad", 4));
	gcLogger.SetConfig(&sLogConfig);
	szName.Kill();

	sNamed.Commit();
	AssertNamedString("One is longer", 1LL, &sNamed.cDatabase);
	AssertNamedString("2", 2LL, &sNamed.cDatabase);
	AssertNamedString("Third", 3LL, &sNamed.cDatabase);
	AssertLong(1, sNamed.cDatabase.GetIndex("First"));
	AssertLong(2, sNamed.cDatabase.GetIndex("Second"));
	AssertFalse(sNamed.cDatabase.Contains(5LL));
	AssertLong(4, sNamed.cDatabase.NumIndices());
	AssertLong(2, sNamed.cDatabase.NumNames());
	sNamed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataRemove(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cObject2;
	CTestNamedIndexedDataObject			cObject3;
	bool								bResult;

	cFileUtil.RemoveDir("Output" _FS_ "Database7");

	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database7" _FS_ "R", "Output" _FS_ "Database7" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cObject1.Init("Rutherford", 1871, 1937);
	cDatabase.Add(0x0102LL, "Ernest", &cObject1, cObject1.Size());
	cObject2.Init("Bohr", 1885, 1962);
	cDatabase.Add(0x0203LL, "Niels", &cObject2, cObject2.Size());
	cObject3.Init("Planck", 1858, 1947);
	cDatabase.Add(0x0304LL, &cObject3, cObject3.Size());
	AssertLong(3, cDatabase.NumIndices());
	AssertLong(2, cDatabase.NumNames());
	AssertTrue(cDatabase.Contains(0x0102LL));
	AssertTrue(cDatabase.Contains("Ernest"));
	AssertTrue(cDatabase.Contains(0x0203LL));
	AssertTrue(cDatabase.Contains("Niels"));
	AssertTrue(cDatabase.Contains(0x0304LL));
	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();


	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database7" _FS_ "R", "Output" _FS_ "Database7" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	AssertTrue(cDatabase.Contains(0x0102LL));
	AssertTrue(cDatabase.Contains("Ernest"));
	AssertTrue(cDatabase.Contains(0x0203LL));
	AssertTrue(cDatabase.Contains("Niels"));
	AssertTrue(cDatabase.Contains(0x0304LL));
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();


	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database7" _FS_ "R", "Output" _FS_ "Database7" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	bResult = cDatabase.Remove(0x0102LL);
	AssertTrue(bResult);
	AssertFalse(cDatabase.Contains(0x0102LL));
	AssertFalse(cDatabase.Contains("Ernest"));
	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();


	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database7" _FS_ "R", "Output" _FS_ "Database7" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cController.End();

	cController.Begin();
	AssertFalse(cDatabase.Contains(0x0102LL));
	AssertFalse(cDatabase.Contains("Ernest"));
	bResult = cDatabase.Remove("Niels");
	AssertTrue(bResult);
	AssertFalse(cDatabase.Contains(0x0203LL));
	AssertFalse(cDatabase.Contains("Niels"));
	AssertTrue(cDatabase.Contains(0x0304LL));
	bResult = cDatabase.Remove(0x0304LL);
	AssertTrue(bResult);
	AssertFalse(cDatabase.Contains(0x0304LL));
	cDatabase.Flush();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();


	cFileUtil.RemoveDir("Output" _FS_ "Database7");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataIterate(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject1;
	CTestNamedIndexedDataObject			cObject2;
	CTestNamedIndexedDataObject			cObject3;
	CTestNamedIndexedDataObject			cObject4;
	CTestNamedIndexedDataObject			cObject5;
	SIndexTreeFileIterator				sIter;
	CTestNamedIndexedDataObject			cResult;
	lsize								iDataSize;
	OIndex								oi;
	char								szKey[MAX_KEY_SIZE + 1];
	bool								bResult;

	cFileUtil.RemoveDir("Output" _FS_ "Database8");

	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database8" _FS_ "R", "Output" _FS_ "Database8" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	cObject1.Init("Rutherford", 1871, 1937);
	cDatabase.Add(0x0102LL, "Ernest", &cObject1, cObject1.Size());
	cObject2.Init("Bohr", 1885, 1962);
	cDatabase.Add(0x0203LL, "Niels", &cObject2, cObject2.Size());
	cObject3.Init("Planck", 1858, 1947);
	cDatabase.Add(0x0304LL, &cObject3, cObject3.Size());
	cObject4.Init("Einstein", 1879, 1955);
	cDatabase.Add(0x405LL, "Albert", &cObject4, cObject4.Size());
	cObject5.Init("Newton", 1643, 1727);
	cDatabase.Add(0x506LL, "Isaac", &cObject5, cObject5.Size());
	AssertLong(5, cDatabase.NumIndices());
	AssertLong(4, cDatabase.NumNames());

	oi = cDatabase.StartIndexIteration(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(0x0102LL, oi);
	AssertLSize(sizeof(CTestNamedIndexedDataObject), iDataSize);
	AssertMemory(&cObject1, &cResult, iDataSize);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(0x0203LL, oi);
	AssertLSize(sizeof(CTestNamedIndexedDataObject), iDataSize);
	AssertMemory(&cObject2, &cResult, iDataSize);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(0x0304LL, oi);
	AssertLSize(sizeof(CTestNamedIndexedDataObject), iDataSize);
	AssertMemory(&cObject3, &cResult, iDataSize);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(0x0405LL, oi);
	AssertLSize(sizeof(CTestNamedIndexedDataObject), iDataSize);
	AssertMemory(&cObject4, &cResult, iDataSize);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(0x0506LL, oi);
	AssertLSize(sizeof(CTestNamedIndexedDataObject), iDataSize);
	AssertMemory(&cObject5, &cResult, iDataSize);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	AssertLong(INVALID_O_INDEX, oi);


	bResult = cDatabase.StartNameIteration(&sIter, szKey, &oi);
	AssertTrue(bResult);
	AssertLong(0x0405LL, oi);
	AssertString("Albert", szKey);

	bResult = cDatabase.NameIterate(&sIter, szKey, &oi);
	AssertTrue(bResult);
	AssertLong(0x0102LL, oi);
	AssertString("Ernest", szKey);

	bResult = cDatabase.NameIterate(&sIter, szKey, &oi);
	AssertTrue(bResult);
	AssertLong(0x0506LL, oi);
	AssertString("Isaac", szKey);

	bResult = cDatabase.NameIterate(&sIter, szKey, &oi);
	AssertTrue(bResult);
	AssertLong(0x0203LL, oi);
	AssertString("Niels", szKey);

	bResult = cDatabase.NameIterate(&sIter, szKey, &oi);
	AssertFalse(bResult);


	oi = cDatabase.StartIndexIteration(&sIter, &cResult, &iDataSize, 0);
	AssertLong(0x0102LL, oi);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, 0);
	AssertLong(0x0203LL, oi);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, 0);
	AssertLong(0x0304LL, oi);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, 0);
	AssertLong(0x0405LL, oi);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, 0);
	AssertLong(0x0506LL, oi);

	oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, 0);
	sIter.Kill();
	AssertLong(INVALID_O_INDEX, oi);


	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database8");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataIterateDuringTreeChange(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject;
	SIndexTreeFileIterator				sIter;
	CTestNamedIndexedDataObject			cResult;
	lsize								iDataSize;
	OIndex								oi;
	char								szKey[MAX_KEY_SIZE + 1];
	bool								bResult;
	CArrayChars							aszWords;
	CRandom								cRandom;
	CChars								sz;
	size								iNumWords;
	size								iIndex;
	size								iWord;
	CArrayChars							aszNames;
	size								iIter;
	size								iExpectedOi;
	CIndexTreeEvictionCounter			cIndexEvictionCounter;
	CIndexedDataEvictionCounter			cDataEvictionCounter;
	CIndexTreeEvictionCounter			cNameEvictionCounter;
	bool								bFailed;

	aszWords.Init();
	GetCommonWords(&aszWords);
	iNumWords = aszWords.NumElements();
	cRandom.Init(8976);

	cFileUtil.RemoveDir("Output" _FS_ "Database9");

	aszNames.Init();
	cIndexEvictionCounter.Init();
	cDataEvictionCounter.Init();
	cNameEvictionCounter.Init();

	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database9" _FS_ "R", "Output" _FS_ "Database9" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, EVICTION_TEST_INDEX_CACHE_SIZE, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy), &cIndexEvictionCounter, &cDataEvictionCounter);
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy), &cNameEvictionCounter);
	
	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);

#ifdef BUILD_64
	AssertLong(4136, cDatabase.GetIndiciesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLong(3098, cDatabase.GetIndiciesSystemMemorySize());
#else
	AssertLong(3100, cDatabase.GetIndiciesSystemMemorySize());
#endif // BUILD_64
	AssertLong(0, cDatabase.GetDataSystemMemorySize());
#ifdef BUILD_64
	AssertLong(4136, cDatabase.GetNamesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLong(3098, cDatabase.GetNamesSystemMemorySize());
#else
	AssertLong(3100, cDatabase.GetNamesSystemMemorySize());
#endif // BUILD_64

	for (oi = 1; oi < 1024; oi++)
	{
		sz.Init();
		for (iWord = 0; iWord < 3; iWord++)
		{
			if (iWord != 0)
			{
				sz.Append(" ");
			}
			iIndex = cRandom.Next(0, (int32)(iNumWords - 1));
			sz.Append(aszWords.Get(iIndex));
		}
		cObject.Init(sz.Text(), oi-1, oi * 7);
		cDatabase.Add(oi * 7, sz.Text(), &cObject, cObject.Size());
		aszNames.Add(sz.Text());
		sz.Kill();
	}

#ifdef BUILD_64
	AssertLong(10648, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5711, cDatabase.GetDataSystemMemorySize());
	AssertLong(13968, cDatabase.GetNamesSystemMemorySize());
	AssertLong(17, cDatabase.NumIndicesCached());
	AssertLong(17, cDatabase.NumDataCached());
	AssertLong(6, cDatabase.NumNamesCached());
	AssertLong(1006, cIndexEvictionCounter.EvictionCount());
	AssertLong(1006, cDataEvictionCounter.EvictionCount());
	AssertLong(1017, cNameEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(8188, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(7334, cDatabase.GetDataSystemMemorySize());
	AssertLong(16080, cDatabase.GetNamesSystemMemorySize());
	AssertLong(26, cDatabase.NumIndicesCached());
	AssertLong(23, cDatabase.NumDataCached());
	AssertLong(12, cDatabase.NumNamesCached());
	AssertLong(997, cIndexEvictionCounter.EvictionCount());
	AssertLong(1000, cDataEvictionCounter.EvictionCount());
	AssertLong(1011, cNameEvictionCounter.EvictionCount());
#else
	AssertLong(8156, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5756, cDatabase.GetDataSystemMemorySize());
	AssertLong(16308, cDatabase.GetNamesSystemMemorySize());
	AssertLong(21, cDatabase.NumIndicesCached());
	AssertLong(18, cDatabase.NumDataCached());
	AssertLong(10, cDatabase.NumNamesCached());
	AssertLong(1002, cIndexEvictionCounter.EvictionCount());
	AssertLong(1005, cDataEvictionCounter.EvictionCount());
	AssertLong(1013, cNameEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1023, cDatabase.NumIndices());  //This causes evictions.
	AssertLong(1023, cDatabase.NumNames());

	cIndexEvictionCounter.Reset();
	cDataEvictionCounter.Reset();
	cNameEvictionCounter.Reset();
	Pass();

	bFailed = false;
	iIter = 0;
	oi = cDatabase.StartIndexIteration(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	while (oi != INVALID_O_INDEX)
	{
		iExpectedOi = (iIter + 1) * 7;
		if ((OIndex)iExpectedOi != oi) bFailed = true;
		if (sizeof(CTestNamedIndexedDataObject) != iDataSize) bFailed = true;
		if ((int64)iIter != cResult.miNumberX) bFailed = true;
		if ((int64)iExpectedOi != cResult.miNumberY)  bFailed = true;
		if (!aszNames.Get(iIter)->Equals(cResult.mszString)) bFailed = true;
		AssertFalse(bFailed);

		iIter++;
		oi = cDatabase.IndexIterate(&sIter, &cResult, &iDataSize, sizeof(CTestNamedIndexedDataObject));
	}
	Pass();

#ifdef BUILD_64
	AssertLong(12240, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5699, cDatabase.GetDataSystemMemorySize());
	AssertLong(15696, cDatabase.GetNamesSystemMemorySize());
	AssertLong(28, cDatabase.NumIndicesCached());
	AssertLong(17, cDatabase.NumDataCached());
	AssertLong(8, cDatabase.NumNamesCached());
#elif defined(__W65C816__)
	AssertLong(8140, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5110, cDatabase.GetDataSystemMemorySize());
	AssertLong(15438, cDatabase.GetNamesSystemMemorySize());
	AssertLong(21, cDatabase.NumIndicesCached());
	AssertLong(16, cDatabase.NumDataCached());
	AssertLong(15, cDatabase.NumNamesCached());
#else
	AssertLong(8156, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(4478, cDatabase.GetDataSystemMemorySize());
	AssertLong(15668, cDatabase.GetNamesSystemMemorySize());
	AssertLong(18, cDatabase.NumIndicesCached());
	AssertLong(14, cDatabase.NumDataCached());
	AssertLong(15, cDatabase.NumNamesCached());
#endif // BUILD_64
	AssertLong(1023, cIndexEvictionCounter.EvictionCount());
#ifdef BUILD_64
	AssertLong(1006, cDataEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(1007, cDataEvictionCounter.EvictionCount());
#else
	AssertLong(1009, cDataEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(0, cNameEvictionCounter.EvictionCount());
	AssertLong(1023, cDatabase.NumIndices());	//This causes evictions.
	AssertLong(1023, cDatabase.NumNames());
	AssertLong(0, cDatabase.NumDataCached());
	cIndexEvictionCounter.Reset();
	cDataEvictionCounter.Reset();
	cNameEvictionCounter.Reset();
	
	aszNames.QuickSort();

	iIter = 0;
	bResult = cDatabase.StartNameIteration(&sIter, szKey, &oi);
	while (bResult)
	{
		AssertString(aszNames.Get(iIter)->Text(), szKey);

		iIter++;
		bResult = cDatabase.NameIterate(&sIter, szKey, &oi);
	}

#ifdef BUILD_64
	AssertLong(28, cDatabase.NumIndicesCached());
#elif defined(__W65C816__)
	AssertLong(21, cDatabase.NumIndicesCached());
#else
	AssertLong(18, cDatabase.NumIndicesCached());
#endif // BUILD_64
	AssertLong(0, cDatabase.NumDataCached());
#ifdef BUILD_64
	AssertLong(9, cDatabase.NumNamesCached());
#elif defined(__W65C816__)
	AssertLong(14, cDatabase.NumNamesCached());
#else
	AssertLong(16, cDatabase.NumNamesCached());
#endif // BUILD_64
	AssertLong(0, cIndexEvictionCounter.EvictionCount());
	AssertLong(0, cDataEvictionCounter.EvictionCount());
#ifdef BUILD_64
	AssertLong(1023, cNameEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(1023, cNameEvictionCounter.EvictionCount());
#else
	AssertLong(1022, cNameEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1023, cDatabase.NumIndices());
	AssertLong(1023, cDatabase.NumNames());


	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database8");

	cRandom.Kill();
	aszWords.Kill();
	aszNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataGetDoesNotExceedCache(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject;
	CTestNamedIndexedDataObject			cResult;
	OIndex								oi;
	CArrayChars							aszWords;
	CRandom								cRandom;
	CChars								sz;
	size								iNumWords;
	size								iIndex;
	size								iWord;
	CArrayChars							aszNames;
	CIndexTreeEvictionCounter			cIndexEvictionCounter;
	CIndexedDataEvictionCounter			cDataEvictionCounter;
	CIndexTreeEvictionCounter			cNameEvictionCounter;
	size								i;
	lsize								uiDataSize;
	char*								szName;

	aszWords.Init();
	GetCommonWords(&aszWords);
	iNumWords = aszWords.NumElements();
	cRandom.Init(8976);

	cFileUtil.RemoveDir("Output" _FS_ "Database9");

	aszNames.Init();
	cIndexEvictionCounter.Init();
	cDataEvictionCounter.Init();
	cNameEvictionCounter.Init();

	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cController.Init("Output" _FS_ "Database9" _FS_ "R", "Output" _FS_ "Database9" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, EVICTION_TEST_INDEX_CACHE_SIZE, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy), &cIndexEvictionCounter, &cDataEvictionCounter);
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy), &cNameEvictionCounter);

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);

#ifdef BUILD_64
	AssertLong(4136, cDatabase.GetIndiciesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLong(3098, cDatabase.GetIndiciesSystemMemorySize());
#else
	AssertLong(3100, cDatabase.GetIndiciesSystemMemorySize());
#endif // BUILD_64
	AssertLong(0, cDatabase.GetDataSystemMemorySize());
#ifdef BUILD_64
	AssertLong(4136, cDatabase.GetNamesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLong(3098, cDatabase.GetNamesSystemMemorySize());
#else
	AssertLong(3100, cDatabase.GetNamesSystemMemorySize());
#endif // BUILD_64

	for (oi = 1; oi < 1024; oi++)
	{
		sz.Init();
		for (iWord = 0; iWord < 3; iWord++)
		{
			if (iWord != 0)
			{
				sz.Append(" ");
			}
			iIndex = cRandom.Next(0, (int32)(iNumWords - 1));
			sz.Append(aszWords.Get(iIndex));
		}

		szName = sz.Text();
		uiDataSize = cObject.Size();
		cObject.Init(szName, oi - 1, oi * 7);
		cDatabase.Add(oi * 7, szName, &cObject, uiDataSize);
		aszNames.Add(szName);
		sz.Kill();

		cDatabase.ValidateCache();
	}

#ifdef BUILD_64
	AssertLong(10648, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5711, cDatabase.GetDataSystemMemorySize());
	AssertLong(13968, cDatabase.GetNamesSystemMemorySize());
	AssertLong(17, cDatabase.NumIndicesCached());
	AssertLong(17, cDatabase.NumDataCached());
	AssertLong(6, cDatabase.NumNamesCached());
	AssertLong(1006, cIndexEvictionCounter.EvictionCount());
	AssertLong(1006, cDataEvictionCounter.EvictionCount());
	AssertLong(1017, cNameEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(8188, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(7334, cDatabase.GetDataSystemMemorySize());
	AssertLong(16080, cDatabase.GetNamesSystemMemorySize());
	AssertLong(26, cDatabase.NumIndicesCached());
	AssertLong(23, cDatabase.NumDataCached());
	AssertLong(12, cDatabase.NumNamesCached());
	AssertLong(997, cIndexEvictionCounter.EvictionCount());
	AssertLong(1000, cDataEvictionCounter.EvictionCount());
	AssertLong(1011, cNameEvictionCounter.EvictionCount());
#else
	AssertLong(8156, cDatabase.GetIndiciesSystemMemorySize());
	AssertLong(5756, cDatabase.GetDataSystemMemorySize());
	AssertLong(16308, cDatabase.GetNamesSystemMemorySize());
	AssertLong(21, cDatabase.NumIndicesCached());
	AssertLong(18, cDatabase.NumDataCached());
	AssertLong(10, cDatabase.NumNamesCached());
	AssertLong(1002, cIndexEvictionCounter.EvictionCount());
	AssertLong(1005, cDataEvictionCounter.EvictionCount());
	AssertLong(1013, cNameEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1023, cDatabase.NumIndices());  //This causes evictions.
	AssertLong(1023, cDatabase.NumNames());

	cIndexEvictionCounter.Reset();
	cDataEvictionCounter.Reset();
	cNameEvictionCounter.Reset();
	aszNames.Shuffle(&cRandom);
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		cDatabase.Get(aszNames.Get(i), &uiDataSize, &cResult, sizeof(CTestNamedIndexedDataObject));
	}

#ifdef BUILD_64
	AssertSize(9000, cDatabase.GetIndiciesSystemMemorySize());
	AssertSize(330, cDatabase.GetDataSystemMemorySize());
	AssertSize(15920, cDatabase.GetNamesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLSize(6700, cDatabase.GetIndiciesSystemMemorySize());
	AssertLSize(314, cDatabase.GetDataSystemMemorySize());
	AssertLSize(16184, cDatabase.GetNamesSystemMemorySize());
#else
	AssertLSize(6728, cDatabase.GetIndiciesSystemMemorySize());
	AssertLSize(314, cDatabase.GetDataSystemMemorySize());
	AssertLSize(16252, cDatabase.GetNamesSystemMemorySize());
#endif // BUILD_64
	AssertLong(1, cDatabase.NumIndicesCached());
	AssertLong(1, cDatabase.NumDataCached());
#ifdef BUILD_64
	AssertLong(5, cDatabase.NumNamesCached());
	AssertLong(1050, cIndexEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(8, cDatabase.NumNamesCached());
	AssertLong(1043, cIndexEvictionCounter.EvictionCount());
#else
	AssertLong(9, cDatabase.NumNamesCached());
	AssertLong(1040, cIndexEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1022, cDataEvictionCounter.EvictionCount());
#ifdef BUILD_64
	AssertLong(1026, cNameEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(1029, cNameEvictionCounter.EvictionCount());
#else
	AssertLong(1028, cNameEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1023, cDatabase.NumIndices());
	AssertLong(1023, cDatabase.NumNames());

	cIndexEvictionCounter.Reset();
	cDataEvictionCounter.Reset();
	cNameEvictionCounter.Reset();
	aszNames.Shuffle(&cRandom);
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		cDatabase.Get(aszNames.Get(i), &uiDataSize, &cResult, sizeof(CTestNamedIndexedDataObject));
	}

#ifdef BUILD_64
	AssertSize(9112, cDatabase.GetIndiciesSystemMemorySize());
	AssertSize(339, cDatabase.GetDataSystemMemorySize());
	AssertSize(16048, cDatabase.GetNamesSystemMemorySize());
#elif defined(__W65C816__)
	AssertLSize(6784, cDatabase.GetIndiciesSystemMemorySize());
	AssertLSize(323, cDatabase.GetDataSystemMemorySize());
	AssertLSize(15714, cDatabase.GetNamesSystemMemorySize());
#else
	AssertLSize(6812, cDatabase.GetIndiciesSystemMemorySize());
	AssertLSize(323, cDatabase.GetDataSystemMemorySize());
	AssertLSize(15708, cDatabase.GetNamesSystemMemorySize());
#endif // BUILD_64
	AssertLong(1, cDatabase.NumIndicesCached());
	AssertLong(1, cDatabase.NumDataCached());
#ifdef BUILD_64
	AssertLong(6, cDatabase.NumNamesCached());
	AssertLong(1050, cIndexEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(9, cDatabase.NumNamesCached());
	AssertLong(1043, cIndexEvictionCounter.EvictionCount());
#else
	AssertLong(9, cDatabase.NumNamesCached());
	AssertLong(1040, cIndexEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1022, cDataEvictionCounter.EvictionCount());
#ifdef BUILD_64
	AssertLong(1026, cNameEvictionCounter.EvictionCount());
#elif defined(__W65C816__)
	AssertLong(1027, cNameEvictionCounter.EvictionCount());
#else
	AssertLong(1029, cNameEvictionCounter.EvictionCount());
#endif // BUILD_64
	AssertLong(1023, cDatabase.NumIndices());
	AssertLong(1023, cDatabase.NumNames());

	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Database8");

	aszNames.Kill();
	aszWords.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// ValidateIdentifiers over names and indexes, one record larger than the
// 2 KB its checks read records into on the stack (they allocate it and
// free it again).
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataValidateIdentifiers(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	CTestNamedIndexedDataObject			cObject;
	char								acLarge[3 KB];

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseValidate");

	cController.Init("Output" _FS_ "DatabaseValidate" _FS_ "R", "Output" _FS_ "DatabaseValidate" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);

	cObject.Init("Rutherford", 1871, 1937);
	AssertTrue(cDatabase.Add(0x0102LL, "Ernest", &cObject, cObject.Size()));
	memset(acLarge, 'x', 3 KB);
	AssertTrue(cDatabase.Add(0x0203LL, "Niels", acLarge, 3 KB));
	cDatabase.Flush();

	AssertTrue(cDatabase.ValidateIdentifiers());
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseValidate");
}


//////////////////////////////////////////////////////////////////////////
//
// The name of record oi, both ways GetName gives it, is szExpected.
//
//////////////////////////////////////////////////////////////////////////
static void AssertNamedIndexedDataName(const char* szExpected, CNamedIndexedData* pcDatabase, OIndex oi)
{
	CChars	szName;
	CChars	szCopied;
	size	uiNameLength;

	szName.Init();
	AssertTrue(pcDatabase->GetName(oi, &szName));
	AssertString(szExpected, szName.Text());
	szName.Kill();

	szCopied.InitLength(MAX_KEY_SIZE);
	uiNameLength = 0;
	AssertTrue(pcDatabase->GetName(oi, szCopied.Text(), &uiNameLength, MAX_KEY_SIZE + 1));
	AssertString(szExpected, szCopied.Text());
	AssertSize(strlen(szExpected), uiNameLength);
	szCopied.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Names about as long as the 2 KB a record is first read into on the
// stack, and longer, up to the longest: each is given whole, kept by a
// Set and found by a Remove, with the record's data smaller and larger
// than 2 KB.  2043 is the longest that fits with the header's length and
// the name's zero.  The 65C816's longest is shorter than all but one.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataLongNames(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	size								auiLengths[] = {200, 2042, 2043, 2044, 2045, 3000, MAX_KEY_SIZE};
	CChars								szName;
	CChars								szShorter;
	CChars								szData;
	CChars								szResult;
	lsize								uiDataSize;
	OIndex								oi;
	size								i;
	size								j;

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseLongNames");

	cController.Init("Output" _FS_ "DatabaseLongNames" _FS_ "R", "Output" _FS_ "DatabaseLongNames" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 32 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);

	szData.InitLength(3 KB);
	memset(szData.Text(), 'd', 3 KB);
	for (i = 0; i < sizeof(auiLengths) / sizeof(size); i++)
	{
		if (auiLengths[i] > MAX_KEY_SIZE)
		{
			continue;
		}

		oi = 0x0100LL + i;
		szName.InitLength(auiLengths[i]);
		for (j = 0; j < auiLengths[i]; j++)
		{
			szName.Text()[j] = (char)('a' + (i + j) % 26);
		}

		AssertTrue(cDatabase.Add(oi, &szName, szData.Text(), 10));
		AssertNamedIndexedDataName(szName.Text(), &cDatabase, oi);

		//Set by index takes the name from the record: the same size, then larger than the 2 KB, then small again by name.
		AssertTrue(cDatabase.Set(oi, szData.Text()));
		AssertLong(10, cDatabase.Size(oi));
		AssertNamedIndexedDataName(szName.Text(), &cDatabase, oi);
		AssertTrue(cDatabase.Set(oi, szData.Text(), 3 KB));
		AssertNamedIndexedDataName(szName.Text(), &cDatabase, oi);
		AssertTrue(cDatabase.ValidateIdentifiers());

		szResult.InitLength(3 KB);
		AssertTrue(cDatabase.Get(oi, &uiDataSize, szResult.Text(), 3 KB));
		AssertLong(3 KB, uiDataSize);
		AssertString(szData.Text(), szResult.Text());
		szResult.Kill();

		AssertTrue(cDatabase.Set(&szName, szData.Text(), 20));
		AssertLong(20, cDatabase.Size(oi));
		AssertNamedIndexedDataName(szName.Text(), &cDatabase, oi);
		AssertTrue(cDatabase.ValidateIdentifiers());

		//A name cut to the room there is.
		szShorter.InitLength(9);
		AssertTrue(cDatabase.GetName(oi, szShorter.Text(), &j, 10));
		AssertTrue(memcmp(szName.Text(), szShorter.Text(), 9) == 0);
		AssertInt(0, szShorter.Text()[9]);
		AssertSize(auiLengths[i], j);
		szShorter.Kill();

		AssertTrue(cDatabase.Remove(oi));
		AssertFalse(cDatabase.Contains(oi));
		AssertFalse(cDatabase.Contains(&szName));
		szName.Kill();
	}
	szData.Kill();
	AssertLong(0, cDatabase.NumIndices());
	AssertLong(0, cDatabase.NumNames());

	cDatabase.Flush();
	cController.End();

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseLongNames");
}


//////////////////////////////////////////////////////////////////////////
//
// A record whose bytes are gone from its file ends a walk early, and the check of
// the names says so.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataUnreadable(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	SLogConfig							sLogConfig;
	char								acData[100];
	char								szDataFile[] = "Output" _FS_ "DatabaseUnreadable" _FS_ "R" _FS_ "IndexData" _FS_ "104_0.DAT";	//4 bytes of header and 100 of data.

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseUnreadable");
	cController.Init("Output" _FS_ "DatabaseUnreadable" _FS_ "R", "Output" _FS_ "DatabaseUnreadable" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);

	memset(acData, 'x', 100);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
	AssertTrue(cController.Begin());
	AssertTrue(cDatabase.Init(&cController, cIndexConfig, cNamedConfig));
	AssertTrue(cDatabase.Add(1, "One", acData, 10));
	AssertTrue(cDatabase.Add(2, acData, 100));
	AssertTrue(cDatabase.Add(3, "Three", acData, 10));
	AssertTrue(cDatabase.Flush());
	AssertTrue(cDatabase.ValidateIdentifiers());
	AssertTrue(cController.End());
	cDatabase.Kill();

	AssertTrue(cFileUtil.Exists(szDataFile));
	AssertTrue(cFileUtil.Delete(szDataFile));
	AssertTrue(cFileUtil.Touch(szDataFile));

	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
	AssertTrue(cController.Begin());
	AssertTrue(cDatabase.Init(&cController, cIndexConfig, cNamedConfig));
	AssertLong(3, cDatabase.NumIndices());
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cDatabase.ValidateIdentifiers());
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(cController.End());

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "DatabaseUnreadable");
}


//////////////////////////////////////////////////////////////////////////
//
// A flush writes what the one before it could not.
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataWriteFails(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	SLogConfig							sLogConfig;
	char								szOld[] = "Old bytes";
	char								szNew[] = "New bytes";
	char								szData[16];
	lsize								uiDataSize;
	char*								szLarge;
	bool								bLarge;
	bool								bFlush;

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseWriteFails");
	cController.Init("Output" _FS_ "DatabaseWriteFails" _FS_ "R", "Output" _FS_ "DatabaseWriteFails" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);

	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
	AssertTrue(cController.Begin());
	AssertTrue(cDatabase.Init(&cController, cIndexConfig, cNamedConfig));
	AssertTrue(cDatabase.Add(5, "Five", szOld, 10));
	AssertTrue(cDatabase.Flush());
	AssertTrue(cController.End());

	//Nothing can be written outside a bracket: a record too large for the cache fails as it is set, and is left as it
	//was; one that fits fails as it is flushed.
	szLarge = (char*)calloc(20 KB, 1);
	sLogConfig = gcLogger.SetSilent();
	bLarge = cDatabase.Set(5, szLarge, 20 KB);
	gcLogger.SetConfig(&sLogConfig);
	free(szLarge);
	AssertFalse(bLarge);
	AssertTrue(cDatabase.Get(5, &uiDataSize, szData, 16));
	AssertString(szOld, szData);
	AssertTrue(cDatabase.Set(5, szNew, 10));
	sLogConfig = gcLogger.SetSilent();
	bFlush = cDatabase.Flush();
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bFlush);

	AssertTrue(cController.Begin());
	AssertTrue(cDatabase.Flush());
	AssertTrue(cController.End());
	cDatabase.Kill();

	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 16 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));
	AssertTrue(cController.Begin());
	AssertTrue(cDatabase.Init(&cController, cIndexConfig, cNamedConfig));
	AssertTrue(cDatabase.Get(5, &uiDataSize, szData, 16));
	AssertString(szNew, szData);
	AssertTrue(cController.End());

	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "DatabaseWriteFails");
}


//////////////////////////////////////////////////////////////////////////
//
// A walk gives all of the data asked for with the longest name (AddressSanitizer says if it reads past its buffer).
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataIterateLongestName(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	SIndexTreeFileIterator				sIter;
	CChars								szName;
	CChars								szData;
	CChars								szResult;
	size								uiLength;
	lsize								uiDataSize;
	size								i;

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseLongestName");

	cController.Init("Output" _FS_ "DatabaseLongestName" _FS_ "R", "Output" _FS_ "DatabaseLongestName" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 32 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 32 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);

	uiLength = 6 KB;
	szName.InitLength(MAX_KEY_SIZE);
	memset(szName.Text(), 'n', MAX_KEY_SIZE);
	szData.InitLength(uiLength);
	for (i = 0; i < uiLength; i++)
	{
		szData.Text()[i] = (char)('a' + i % 26);
	}
	AssertTrue(cDatabase.Add(0x100LL, &szName, szData.Text(), uiLength));
	szName.Text()[0] = 'm';
	AssertTrue(cDatabase.Add(0x101LL, &szName, szData.Text(), uiLength));

	szResult.InitLength(uiLength);
	AssertLong(0x100LL, cDatabase.StartIndexIteration(&sIter, szResult.Text(), &uiDataSize, uiLength));
	AssertLSize(uiLength, uiDataSize);
	AssertString(szData.Text(), szResult.Text());
	memset(szResult.Text(), ' ', uiLength);
	AssertLong(0x101LL, cDatabase.IndexIterate(&sIter, szResult.Text(), &uiDataSize, uiLength));
	AssertLSize(uiLength, uiDataSize);
	AssertString(szData.Text(), szResult.Text());
	AssertLong(INVALID_O_INDEX, cDatabase.IndexIterate(&sIter, szResult.Text(), &uiDataSize, uiLength));
	szResult.Kill();
	szData.Kill();
	szName.Kill();

	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cController.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "DatabaseLongestName");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedDataOutOfMemory(void)
{
	CNamedIndexedData					cDatabase;
	CLifeInit<CIndexedDataConfig>		cIndexConfig;
	CLifeInit<CNamedIndexesConfig>		cNamedConfig;
	CDurableFileController				cController;
	CIndexTreeEvictionStrategyRandom	cIndexEvictionStrategy;
	CIndexTreeEvictionStrategyRandom	cNamedEvictionStrategy;
	CFileUtil							cFileUtil;
	SIndexTreeFileIterator				sIter;
	SLogConfig							sLogConfig;
	char								szData[8];
	lsize								uiSize;
	lsize								uiMaxDebugSize;

	cFileUtil.RemoveDir("Output" _FS_ "DatabaseNoMemory");
	cController.Init("Output" _FS_ "DatabaseNoMemory" _FS_ "R", "Output" _FS_ "DatabaseNoMemory" _FS_ "W");
	cController.SetSync(DS_No);
	cIndexEvictionStrategy.Init(32);
	cNamedEvictionStrategy.Init(32);
	cIndexConfig = CValueIndexedDataConfig::Create("IndexData", 8 KB, 8 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cIndexEvictionStrategy));
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 16 KB, LifeLocal<CIndexTreeEvictionStrategy>(&cNamedEvictionStrategy));

	cController.Begin();
	cDatabase.Init(&cController, cIndexConfig, cNamedConfig);
	strcpy(szData, "1234567");

	//No memory for the record: none is added, nor its name.
	uiMaxDebugSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);
	AssertFalse(cDatabase.Add(1LL, szData, guiTooMuchMemory));
	AssertFalse(cDatabase.Add(1LL, "One", szData, guiTooMuchMemory));
	AssertFalse(cDatabase.Contains(1LL));
	AssertFalse(cDatabase.Contains("One"));

	//Nor for a new one: the record keeps what it had.
	AssertTrue(cDatabase.Add(1LL, "One", szData, 8));
	AssertFalse(cDatabase.Set(1LL, szData, guiTooMuchMemory));
	memset(szData, 0, 8);
	AssertTrue(cDatabase.Get(1LL, &uiSize, szData, 8));
	AssertLong(8, (int64)uiSize);
	AssertString("1234567", szData);

	//Nor to read one: a walk doesn't start, and one started ends.
	sLogConfig = gcLogger.SetSilent();
	AssertLong((int64)INVALID_O_INDEX, (int64)cDatabase.StartIndexIteration(&sIter, szData, &uiSize, guiTooMuchMemory));
	AssertFalse(sIter.IsLive() && (sIter.iKeyLength != 0));
	sIter.Kill();
	AssertLong(1LL, (int64)cDatabase.StartIndexIteration(&sIter, szData, &uiSize, 8));
	AssertLong((int64)INVALID_O_INDEX, (int64)cDatabase.IndexIterate(&sIter, szData, &uiSize, guiTooMuchMemory));
	AssertFalse(sIter.IsLive());
	gcLogger.SetConfig(&sLogConfig);
	InitAllocatorDebug(uiMaxDebugSize);

	cDatabase.Flush();
	cController.End();
	cDatabase.Kill();
	cNamedEvictionStrategy.Kill();
	cIndexEvictionStrategy.Kill();
	cController.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "DatabaseNoMemory");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamedIndexedData(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestNamedIndexedDataInit();
	TestNamedIndexedDataAddString();
	TestNamedIndexedDataAddChars();
	TestNamedIndexedDataAddIndex();
	TestNamedIndexedDataAddBad();
	TestNamedIndexedDataGetName();
	TestNamedIndexedDataGetLargerThanCache();
	TestNamedIndexedDataSetIndex();
	TestNamedIndexedDataSet();
	TestNamedIndexedDataSetBad();
	TestNamedIndexedDataPut();
	TestNamedIndexedDataRemove();
	TestNamedIndexedDataIterate();
	TestNamedIndexedDataGetDoesNotExceedCache();
	TestNamedIndexedDataIterateDuringTreeChange();
	TestNamedIndexedDataValidateIdentifiers();
	TestNamedIndexedDataLongNames();
	TestNamedIndexedDataUnreadable();
	TestNamedIndexedDataWriteFails();
	TestNamedIndexedDataIterateLongestName();
	TestNamedIndexedDataOutOfMemory();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

