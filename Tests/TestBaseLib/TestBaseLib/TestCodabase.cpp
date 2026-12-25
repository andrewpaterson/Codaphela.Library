#ifdef LINUX_GNU
#include <sys/stat.h>
#endif // LINUX_GNU
#include "BaseLib/DataMemory.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/CharsHelper.h"
#include "BaseLib/LogFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/IndexTreeEvictionStrategyFactory.h"
#include "BaseLib/ValueIndexedDataConfig.h"
#include "BaseLib/ValueNamedIndexesConfig.h"
#include "TestLib/Words.h"
#include "TestLib/CodabaseCrash.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFactoryCreate(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseFactory1");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseFactory1", DS_No);

	AssertTrue(cFileUtil.Exists("Output" _FS_ "CodabaseFactory1" _FS_ "Primary" _FS_ "Index"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "CodabaseFactory1" _FS_ "Primary" _FS_ "Names"));
	AssertTrue(pcDatabase->ValidateConfigInitialised());
	Pass();

	pcDatabase->Kill();
	AssertTrue(pcDatabase->ValidateConfigKilled()); 
	Pass();
	
	SafeFree(pcDatabase);
	Pass();

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseFactory1"));
}


//////////////////////////////////////////////////////////////////////////
//
// Between Init and Start there is no store: reads fail and counts are 0.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseNotStarted(void)
{
	CCodabase								cDatabase;
	CFileUtil								cFileUtil;
	CLifeInit<CIndexedDataConfig>			cIndexConfig;
	CLifeInit<CNamedIndexesConfig>			cNamedConfig;
	CLifeInit<CIndexTreeEvictionStrategy>	cIndexStrategy;
	CLifeInit<CIndexTreeEvictionStrategy>	cNamedStrategy;
	SIndexTreeFileIterator					sIterator;
	SLogConfig								sLogConfig;
	CChars									szName;
	char									szData[16];
	lsize									uiSize;
	OIndex									oi;

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseNotStarted");
	cIndexStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cIndexConfig = CValueIndexedDataConfig::Create("Index", 64 KB, 64 KB, cIndexStrategy, NULL, NULL);
	cNamedStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 64 KB, cNamedStrategy, NULL);
	cDatabase.Init("Output" _FS_ "CodabaseNotStarted", DS_No, cIndexConfig, cNamedConfig);

	sLogConfig = gcLogger.SetSilent();
	szName.Init();
	AssertFalse(cDatabase.Get(1LL, szData));
	AssertFalse(cDatabase.Get("Name", &uiSize, szData, 16));
	AssertFalse(cDatabase.GetName(1LL, &szName));
	AssertLong(INVALID_O_INDEX, cDatabase.GetIndex("Name"));
	AssertFalse(cDatabase.Contains(1LL));
	AssertFalse(cDatabase.Contains("Name"));
	AssertLong(INVALID_O_INDEX, cDatabase.StartIndexIteration(&sIterator, szData, &uiSize, 16));
	oi = 1LL;
	AssertFalse(cDatabase.StartNameIteration(&sIterator, szData, &oi));
	AssertLong(INVALID_O_INDEX, oi);
	oi = 1LL;
	AssertFalse(cDatabase.NameIterate(&sIterator, szData, &oi));
	AssertLong(INVALID_O_INDEX, oi);
	AssertFalse(cDatabase.Flush());
	AssertFalse(cDatabase.Flush(true));
	AssertFalse(cDatabase.ValidateIdentifiers());
	AssertFalse(cDatabase.ValidateConfigInitialised());
	AssertLong(0LL, cDatabase.NumIndices());
	AssertLong(0LL, cDatabase.NumIndicesCached());
	AssertLong(0LL, cDatabase.NumDataCached());
	AssertLong(0LL, cDatabase.NumNames());
	AssertLong(0LL, cDatabase.NumNamesCached());
	cDatabase.Dump();
	szName.Kill();
	gcLogger.SetConfig(&sLogConfig);

	//And once it is started it reads.
	AssertTrue(cDatabase.Start());
	AssertFalse(cDatabase.Contains(1LL));
	AssertTrue(cDatabase.Flush());
	cDatabase.Kill();

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseNotStarted"));
}


//////////////////////////////////////////////////////////////////////////
//
// A Codabase whose first bracket can't be written isn't started.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseStartFails(void)
{
#ifdef LINUX_GNU
	CCodabase								cDatabase;
	CCodabase*								pcDatabase;
	CFileUtil								cFileUtil;
	CLifeInit<CIndexedDataConfig>			cIndexConfig;
	CLifeInit<CNamedIndexesConfig>			cNamedConfig;
	CLifeInit<CIndexTreeEvictionStrategy>	cIndexStrategy;
	CLifeInit<CIndexTreeEvictionStrategy>	cNamedStrategy;
	SLogConfig								sLogConfig;
	char									szData[] = "Data";

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseStartFails");
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "CodabaseStartFails" _FS_ "Primary"));
	cIndexStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cIndexConfig = CValueIndexedDataConfig::Create("Index", 64 KB, 64 KB, cIndexStrategy, NULL, NULL);
	cNamedStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 64 KB, cNamedStrategy, NULL);
	cDatabase.Init("Output" _FS_ "CodabaseStartFails", DS_No, cIndexConfig, cNamedConfig);

	//The bracket can't make its start mark.
	chmod("Output" _FS_ "CodabaseStartFails" _FS_ "Primary", 0555);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cDatabase.Start());
	AssertFalse(cDatabase.Open());
	AssertFalse(cDatabase.Contains(1LL));
	AssertFalse(cDatabase.Start());
	gcLogger.SetConfig(&sLogConfig);
	chmod("Output" _FS_ "CodabaseStartFails" _FS_ "Primary", 0755);
	cDatabase.Kill();

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseStartFails", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(1LL, szData, 5));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseStartFails"));
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseOperations(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;

	OIndex		oiKey1 = 0x4902385234347LL;
	char		szData1[] = "Village did removed enjoyed explain nor ham saw calling talking. Securing as informed declared or margaret. Joy horrible moreover man feelings own shy. Request norland neither mistake for yet. Between the for morning assured country believe. On even feet time have an no at. Relation so in confined smallest children unpacked delicate. Why sir end believe uncivil respect. Always get adieus nature day course for common. My little garret repair to desire he esteem.";

	OIndex		oiKey2 = 0x4902383278911LL;
	char		szData2[] = "Folly words widow one downs few age every seven. If miss part by fact he park just shew. Discovered had get considered projection who favourable. Necessary up knowledge it tolerably. Unwilling departure education is be dashwoods or an. Use off agreeable law unwilling sir deficient curiosity instantly. Easy mind life fact with see has bore ten. Parish any chatty can elinor direct for former. Up as meant widow equal an share least.";

	OIndex		oiKey3 = 0x4902394579823LL;
	char		szName3[] = "Advanced";
	char		szData3[] = "One advanced diverted domestic sex repeated bringing you old.Possible procured her trifling laughter thoughts property she met way.Companions shy had solicitude favourable own.Which could saw guest man now heard but.Lasted my coming uneasy marked so should.Gravity letters it amongst herself dearest an windows by.Wooded ladies she basket season age her uneasy saw.Discourse unwilling am no described dejection incommode no listening of.Before nature his parish boy.";

	OIndex		oiKey4 = 0x4902393749238LL;
	char		szName4[] = "Article";
	char		szData4[] = "Article nor prepare chicken you him now. Shy merits say advice ten before lovers innate add. She cordially behaviour can attempted estimable. Trees delay fancy noise manor do as an small. Felicity now law securing breeding likewise extended and. Roused either who favour why ham.";

	char		szResult[2 KB];

	cFileUtil.RemoveDir("Output" _FS_ "Codabase1");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase1", DS_No);
	AssertNotNull(pcDatabase);
	Pass();
	pcDatabase->Open();

	AssertTrue(pcDatabase->Add(oiKey1, szData1, strlen(szData1) + 1));
	AssertTrue(pcDatabase->Add(oiKey2, szData2, strlen(szData2) + 1));

	AssertLong(2, pcDatabase->NumIndicesCached());
	AssertLong(0, pcDatabase->NumNamesCached());
	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(0, pcDatabase->NumNames());
	Pass();

	pcDatabase->Close();
	SafeKill(pcDatabase);
	Pass();


	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase1", DS_No);
	AssertNotNull(pcDatabase);
	Pass();
	pcDatabase->Open();

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(oiKey1, szResult));
	AssertString(szData1, szResult);

	AssertTrue(pcDatabase->Add(oiKey3, szName3, szData3, strlen(szData3) + 1));

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(oiKey2, szResult));
	AssertString(szData2, szResult);

	AssertTrue(pcDatabase->Add(oiKey4, szName4, szData4, strlen(szData4) + 1));

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(oiKey3, szResult));
	AssertString(szData3, szResult);

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(oiKey4, szResult));
	AssertString(szData4, szResult);

	AssertLong(4, pcDatabase->NumIndicesCached());
	AssertLong(2, pcDatabase->NumNamesCached());
	AssertLong(4, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());

	pcDatabase->Close();
	SafeKill(pcDatabase);
	Pass();


	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase1", DS_No);
	AssertNotNull(pcDatabase);
	Pass();
	pcDatabase->Open();

	AssertLong(0, pcDatabase->NumIndicesCached());
	AssertLong(0, pcDatabase->NumNamesCached());
	AssertLong(4, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());
	AssertLong(4, pcDatabase->NumIndicesCached());
	AssertLong(2, pcDatabase->NumNamesCached());

	pcDatabase->Close();
	SafeKill(pcDatabase);
	Pass();


	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Codabase1"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseSetPutRemove(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;
	char		szResult[2 KB];
	char		szName[MAX_KEY_SIZE];
	lsize		uiDataSize;
	size		uiNameLength;
	char		szOne[] = "One";
	char		szTwo[] = "Two";
	char		szUno[] = "Uno";
	char		szEins[] = "Eins";
	char		szVier[] = "Vier";
	char		szZwei[] = "Zwei";
	char		szFour[] = "Four";
	char		szFunf[] = "Funf";
	char		szBad[] = "Bad";

	cFileUtil.RemoveDir("Output" _FS_ "Codabase2");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase2", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	AssertTrue(pcDatabase->Add(1LL, "Alpha", szOne, strlen(szOne) + 1));
	AssertTrue(pcDatabase->Add(2LL, szTwo, strlen(szTwo) + 1));
	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(1, pcDatabase->NumNames());

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Add(1LL, "Beta", szBad, strlen(szBad) + 1));
	AssertFalse(pcDatabase->Add(3LL, "Alpha", szBad, strlen(szBad) + 1));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcDatabase->Contains("Beta"));
	AssertFalse(pcDatabase->Contains(3LL));
	AssertLong(1LL, pcDatabase->GetIndex("Alpha"));
	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(1, pcDatabase->NumNames());

	AssertTrue(pcDatabase->Set(1LL, szUno, strlen(szUno) + 1));
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get("Alpha", szResult));
	AssertString(szUno, szResult);
	AssertTrue(pcDatabase->GetName(1LL, szName, &uiNameLength, MAX_KEY_SIZE));
	AssertString("Alpha", szName);

	AssertTrue(pcDatabase->Set("Alpha", szEins, strlen(szEins) + 1));
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(1LL, &uiDataSize, szResult, 2 KB));
	AssertLSize(5, uiDataSize);
	AssertString(szEins, szResult);

	AssertTrue(pcDatabase->Set(1LL, szVier));
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(1LL, &uiDataSize, szResult, 2 KB));
	AssertLSize(5, uiDataSize);
	AssertString(szVier, szResult);

	AssertTrue(pcDatabase->Put(2LL, szZwei, strlen(szZwei) + 1));
	AssertTrue(pcDatabase->Put(4LL, "Delta", szVier, strlen(szVier) + 1));
	AssertTrue(pcDatabase->Put(4LL, "Delta", szFour, strlen(szFour) + 1));
	AssertTrue(pcDatabase->Put(5LL, szFunf, strlen(szFunf) + 1));
	AssertLong(4, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(pcDatabase->Put(6LL, "Alpha", szBad, strlen(szBad) + 1));
	AssertFalse(pcDatabase->Put(1LL, "Delta", szBad, strlen(szBad) + 1));
	AssertFalse(pcDatabase->Put(2LL, "Gamma", szBad, strlen(szBad) + 1));
	AssertFalse(pcDatabase->Put(2LL, (char*)NULL, szBad, strlen(szBad) + 1));
	AssertFalse(pcDatabase->Put(2LL, "", szBad, strlen(szBad) + 1));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(pcDatabase->Contains(6LL));
	AssertFalse(pcDatabase->Contains("Gamma"));
	AssertLong(4, pcDatabase->NumIndices());
	AssertLong(2, pcDatabase->NumNames());

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(2LL, szResult));
	AssertString(szZwei, szResult);
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get("Delta", szResult));
	AssertString(szFour, szResult);
	AssertLong(4LL, pcDatabase->GetIndex("Delta"));

	AssertTrue(pcDatabase->Remove(5LL));
	AssertTrue(pcDatabase->Remove("Delta"));
	AssertFalse(pcDatabase->Contains(5LL));
	AssertFalse(pcDatabase->Contains(4LL));
	AssertFalse(pcDatabase->Contains("Delta"));
	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(1, pcDatabase->NumNames());

	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	Pass();


	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase2", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	AssertLong(2, pcDatabase->NumIndices());
	AssertLong(1, pcDatabase->NumNames());
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get("Alpha", szResult));
	AssertString(szVier, szResult);
	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get(2LL, szResult));
	AssertString(szZwei, szResult);
	AssertFalse(pcDatabase->Contains(4LL));
	AssertFalse(pcDatabase->Contains(5LL));
	AssertFalse(pcDatabase->Contains("Delta"));
	AssertFalse(pcDatabase->Contains("Beta"));

	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	Pass();

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Codabase2"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseIterate(void)
{
	CCodabase*				pcDatabase;
	CFileUtil				cFileUtil;
	SIndexTreeFileIterator	sIter;
	char					szResult[2 KB];
	char					szKey[MAX_KEY_SIZE];
	lsize					iDataSize;
	OIndex					oi;
	bool					bResult;
	int						iCount;
	char					szRutherford[] = "Rutherford";
	char					szBohr[] = "Bohr";
	char					szPlanck[] = "Planck";

	cFileUtil.RemoveDir("Output" _FS_ "Codabase3");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase3", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	AssertTrue(pcDatabase->Add(0x0102LL, "Ernest", szRutherford, strlen(szRutherford) + 1));
	AssertTrue(pcDatabase->Add(0x0203LL, "Niels", szBohr, strlen(szBohr) + 1));
	AssertTrue(pcDatabase->Add(0x0304LL, szPlanck, strlen(szPlanck) + 1));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "Codabase3", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	iCount = 0;
	memset(szResult, 0, 2 KB);
	oi = pcDatabase->StartIndexIteration(&sIter, szResult, &iDataSize, 2 KB);
	while (oi != INVALID_O_INDEX)
	{
		if (oi == 0x0102LL)
		{
			AssertString(szRutherford, szResult);
			AssertLSize(strlen(szRutherford) + 1, iDataSize);
		}
		else if (oi == 0x0203LL)
		{
			AssertString(szBohr, szResult);
			AssertLSize(strlen(szBohr) + 1, iDataSize);
		}
		else if (oi == 0x0304LL)
		{
			AssertString(szPlanck, szResult);
			AssertLSize(strlen(szPlanck) + 1, iDataSize);
		}
		else
		{
			Fail();
		}
		iCount++;
		memset(szResult, 0, 2 KB);
		oi = pcDatabase->IndexIterate(&sIter, szResult, &iDataSize, 2 KB);
	}
	AssertInt(3, iCount);

	iCount = 0;
	memset(szKey, 0, MAX_KEY_SIZE);
	bResult = pcDatabase->StartNameIteration(&sIter, szKey, &oi);
	while (bResult)
	{
		AssertLong(pcDatabase->GetIndex(szKey), oi);
		iCount++;
		memset(szKey, 0, MAX_KEY_SIZE);
		bResult = pcDatabase->NameIterate(&sIter, szKey, &oi);
	}
	AssertInt(2, iCount);

	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	Pass();

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Codabase3"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseCrashRecovery(bool bRewriteMark)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;
	char		szResult[2 KB];
	char		szOne[] = "Version One";
	char		szTwo[] = "Version Two Is Longer";
	char		szNew[] = "Added in version two";

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseCrash");
	cFileUtil.RemoveDir("Output" _FS_ "CodabaseCrashSaved");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseCrash", DS_Yes);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Add(1LL, "Alpha", szOne, strlen(szOne) + 1));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "CodabaseCrashSaved" _FS_ "Backup"));
	AssertTrue(cFileUtil.CopyDir("Output" _FS_ "CodabaseCrash" _FS_ "Backup", "Output" _FS_ "CodabaseCrashSaved" _FS_ "Backup"));

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseCrash", DS_Yes);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());
	AssertTrue(pcDatabase->Set(1LL, szTwo, strlen(szTwo) + 1));
	AssertTrue(pcDatabase->Add(2LL, szNew, strlen(szNew) + 1));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	//Put the backup back to version one as if the process died during the commit, with the primary already at version two.
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseCrash" _FS_ "Backup"));
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "CodabaseCrash" _FS_ "Backup"));
	AssertTrue(cFileUtil.CopyDir("Output" _FS_ "CodabaseCrashSaved" _FS_ "Backup", "Output" _FS_ "CodabaseCrash" _FS_ "Backup"));
	WriteCodabaseCrashMarks("Output" _FS_ "CodabaseCrash", bRewriteMark);

	sLogConfig = gcLogger.SetSilent();
	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseCrash", DS_Yes);
	gcLogger.SetConfig(&sLogConfig);
	AssertNotNull(pcDatabase);
	AssertFalse(cFileUtil.Exists("Output" _FS_ "CodabaseCrash" _FS_ "Primary" _FS_ "Mark1.Write"));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "CodabaseCrash" _FS_ "Backup" _FS_ "Mark2.Rewrite"));
	AssertTrue(pcDatabase->Open());

	memset(szResult, 0, 2 KB);
	AssertTrue(pcDatabase->Get("Alpha", szResult));
	if (bRewriteMark)
	{
		//The rewrite mark means the primary was complete, so version two is kept.
		AssertString(szTwo, szResult);
		AssertTrue(pcDatabase->Contains(2LL));
		AssertLong(2, pcDatabase->NumIndices());
	}
	else
	{
		//Without the rewrite mark the primary may be incomplete, so version one comes back.
		AssertString(szOne, szResult);
		AssertFalse(pcDatabase->Contains(2LL));
		AssertLong(1, pcDatabase->NumIndices());
	}
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseCrash"));
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseCrashSaved"));
}


//////////////////////////////////////////////////////////////////////////
//
// A directory one Codabase has is refused to another until it is killed,
// and refusing it changes nothing.  One that was refused can be started
// again.  The W65C816 is left out: only the HCP65's kernal refuses it
// there (HCP65's CodabaseTest), not the simulator's file device.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseInUse(void)
{
#ifndef __W65C816__
	CCodabase*								pcFirst;
	CCodabase*								pcSecond;
	CCodabase								cWaiting;
	CLifeInit<CIndexedDataConfig>			cIndexConfig;
	CLifeInit<CNamedIndexesConfig>			cNamedConfig;
	CLifeInit<CIndexTreeEvictionStrategy>	cIndexStrategy;
	CLifeInit<CIndexTreeEvictionStrategy>	cNamedStrategy;
	CFileUtil								cFileUtil;
	SLogConfig								sLogConfig;
	char									szResult[16];

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseInUse");
	pcFirst = CCodabaseFactory::Create("Output" _FS_ "CodabaseInUse", DS_No);
	AssertNotNull(pcFirst);
	AssertTrue(pcFirst->Open());
	AssertTrue(pcFirst->Add(1LL, "Alpha", (void*)"One", 4));

	cIndexStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cIndexConfig = CValueIndexedDataConfig::Create("Index", 64 KB, 64 KB, cIndexStrategy, NULL, NULL);
	cNamedStrategy = CIndexTreeEvictionStrategyFactory::Create(ITESST_Access);
	cNamedConfig = CValueNamedIndexesConfig::Create("Names", 64 KB, cNamedStrategy, NULL);
	cWaiting.Init("Output" _FS_ "CodabaseInUse", DS_No, cIndexConfig, cNamedConfig);

	sLogConfig = gcLogger.SetSilent();
	pcSecond = CCodabaseFactory::Create("Output" _FS_ "CodabaseInUse", DS_No);
	AssertNull(pcSecond);
	AssertFalse(cWaiting.Start());
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(pcFirst->Close());
	AssertTrue(pcFirst->Open());
	AssertTrue(pcFirst->Add(2LL, "Beta", (void*)"Two", 4));
	AssertTrue(pcFirst->Close());
	SafeKill(pcFirst);

	AssertTrue(cWaiting.Start());
	AssertLong(2, cWaiting.NumIndices());
	memset(szResult, 0, sizeof(szResult));
	AssertTrue(cWaiting.Get("Beta", szResult));
	AssertString("Two", szResult);
	cWaiting.Kill();

	pcFirst = CCodabaseFactory::Create("Output" _FS_ "CodabaseInUse", DS_No);
	AssertNotNull(pcFirst);
	SafeKill(pcFirst);
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseInUse"));
#endif // __W65C816__
}


#define CODABASE_THREADS		4
#define CODABASE_THREAD_ITEMS	200


struct SCodabaseThreadData
{
	CCodabase*	pcDatabase;
	int			iThread;
	int			iFailures;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CodabaseThreadData(char* szDest, int iThread, int iItem, bool bUpdated)
{
	snprintf(szDest, 64, "%s from thread %d item %d", bUpdated ? "Updated" : "Added", iThread, iItem);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CodabaseThreadName(char* szDest, int iThread, int iItem)
{
	snprintf(szDest, 64, "Thread%dItem%d", iThread, iItem);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CodabaseThread(void* pvData)
{
	SCodabaseThreadData*	psData;
	int						i;
	OIndex					oi;
	char					szData[64];
	char					szName[64];
	char					szResult[64];
	bool					bResult;

	//Assert is not thread safe, so failures are counted and checked after the threads end.
	psData = (SCodabaseThreadData*)pvData;
	for (i = 0; i < CODABASE_THREAD_ITEMS; i++)
	{
		oi = (OIndex)psData->iThread * 1000 + i + 1;
		CodabaseThreadData(szData, psData->iThread, i, false);
		if ((i % 2) == 0)
		{
			CodabaseThreadName(szName, psData->iThread, i);
			bResult = psData->pcDatabase->Add(oi, szName, szData, strlen(szData) + 1);
		}
		else
		{
			bResult = psData->pcDatabase->Add(oi, szData, strlen(szData) + 1);
		}

		memset(szResult, 0, 64);
		bResult = bResult && psData->pcDatabase->Get(oi, szResult);
		bResult = bResult && (strcmp(szData, szResult) == 0);

		CodabaseThreadData(szData, psData->iThread, i, true);
		bResult = bResult && psData->pcDatabase->Put(oi, szData, strlen(szData) + 1);
		bResult = bResult && psData->pcDatabase->Contains(oi);
		if (!bResult)
		{
			psData->iFailures++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCodabaseThreadItems(CCodabase* pcDatabase)
{
	int		iThread;
	int		i;
	char	szData[64];
	char	szName[64];
	char	szResult[64];
	int		iWrong;

	iWrong = 0;
	for (iThread = 0; iThread < CODABASE_THREADS; iThread++)
	{
		for (i = 0; i < CODABASE_THREAD_ITEMS; i++)
		{
			CodabaseThreadData(szData, iThread, i, true);
			memset(szResult, 0, 64);
			if ((i % 2) == 0)
			{
				CodabaseThreadName(szName, iThread, i);
				pcDatabase->Get(szName, szResult);
			}
			else
			{
				pcDatabase->Get((OIndex)iThread * 1000 + i + 1, szResult);
			}
			if (strcmp(szData, szResult) != 0)
			{
				iWrong++;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertLong(CODABASE_THREADS * CODABASE_THREAD_ITEMS, pcDatabase->NumIndices());
	AssertLong(CODABASE_THREADS * CODABASE_THREAD_ITEMS / 2, pcDatabase->NumNames());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseThreads(void)
{
	CCodabase*			pcDatabase;
	CFileUtil			cFileUtil;
	CNativeThread		acThreads[CODABASE_THREADS];
	SCodabaseThreadData	asData[CODABASE_THREADS];
	int					i;

	cFileUtil.RemoveDir("Output" _FS_ "CodabaseThreads");

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseThreads", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	//Several threads add, read and change their own objects at the same time.
	for (i = 0; i < CODABASE_THREADS; i++)
	{
		asData[i].pcDatabase = pcDatabase;
		asData[i].iThread = i;
		asData[i].iFailures = 0;
		acThreads[i].Init();
		AssertTrue(acThreads[i].Start(CodabaseThread, &asData[i]));
	}
	for (i = 0; i < CODABASE_THREADS; i++)
	{
		acThreads[i].Join();
		acThreads[i].Kill();
		AssertInt(0, asData[i].iFailures);
	}

	AssertCodabaseThreadItems(pcDatabase);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::Create("Output" _FS_ "CodabaseThreads", DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());
	AssertCodabaseThreadItems(pcDatabase);
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "CodabaseThreads"));
}


//////////////////////////////////////////////////////////////////////////
//
// The size of record oi after change uiChange of it: one in 40 is big
// beside the small Codabase's cache of data, and the rest are small.
//
//////////////////////////////////////////////////////////////////////////
size TestCodabaseMixedSize(OIndex oi, size uiChange)
{
	if ((oi % 40) == (OIndex)uiChange)
	{
		return (size)(20000 + oi);
	}
	return (size)(16 + (oi * 7 + uiChange * 13) % 90);
}


//////////////////////////////////////////////////////////////////////////
//
// Big records among many small ones, more of them than the cache of data
// holds, changed and committed over and over: each reads back whole, and
// from the files once the Codabase is opened again.  Left out on the 65s,
// for its time: TestMemoryCache has the cache's own tests there.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseMixedSizes(void)
{
	CCodabase*		pcDatabase;
	CFileUtil		cFileUtil;
	uint8*			puiData;
	lsize			uiDataSize;
	OIndex			oi;
	OIndex			oiLast;
	size			uiChange;
	size			uiSize;
	size			uiWrong;
	size			i;
	const char*		szDirectory = "Output" _FS_ "CodabaseMixed";

	cFileUtil.RemoveDir(szDirectory);
	pcDatabase = CCodabaseFactory::CreateSmall(szDirectory, DS_No);
	AssertNotNull(pcDatabase);
	AssertTrue(pcDatabase->Open());

	puiData = (uint8*)malloc(32 KB);
	oiLast = 2000;
	uiWrong = 0;
	for (uiChange = 0; uiChange < 4; uiChange++)
	{
		for (oi = FIRST_O_INDEX; oi <= oiLast; oi++)
		{
			uiSize = TestCodabaseMixedSize(oi, uiChange);
			memset(puiData, (int)((oi + uiChange) & 0xff), uiSize);
			if (!pcDatabase->Put(oi, puiData, uiSize))
			{
				uiWrong++;
			}
			if ((oi % 500) == 0)
			{
				AssertTrue(pcDatabase->CommitSoFar());
			}
		}
	}
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);

	pcDatabase = CCodabaseFactory::CreateSmall(szDirectory, DS_No);
	AssertNotNull(pcDatabase);
	uiChange = 3;
	for (oi = FIRST_O_INDEX; oi <= oiLast; oi++)
	{
		uiSize = TestCodabaseMixedSize(oi, uiChange);
		uiDataSize = 0;
		if (!pcDatabase->Get(oi, &uiDataSize, puiData, 32 KB) || (uiDataSize != uiSize))
		{
			uiWrong++;
			continue;
		}
		for (i = 0; i < uiSize; i++)
		{
			if (puiData[i] != (uint8)((oi + uiChange) & 0xff))
			{
				uiWrong++;
				break;
			}
		}
	}
	AssertSize(0, uiWrong);
	AssertLong(oiLast, pcDatabase->NumIndices());
	SafeKill(pcDatabase);
	free(puiData);
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A store whose records change size from one commit to the next.  uiRound says
// what each holds: its size, or 0 if it isn't there.  The first is longer
// every time, and so never the size of a file there was.
//
//////////////////////////////////////////////////////////////////////////
#define CODABASE_RESIZED_DIRECTORY	"Output" _FS_ "CodabaseResized"
#define CODABASE_RESIZED_RECORDS	24
#define CODABASE_RESIZED_LARGEST	512


size TestCodabaseResizedSize(size uiRecord, size uiRound)
{
	size	uiMixed;

	if (uiRecord == 0)
	{
		return 100 + uiRound;
	}
	uiMixed = (uiRecord * 7 + (uiRound / (1 + uiRecord % 3)) * 13) % 41;
	return (uiMixed < 5) ? 0 : uiMixed * 2;
}


//////////////////////////////////////////////////////////////////////////
//
// Changes the store from what it holds in the round before to uiRound.
//
//////////////////////////////////////////////////////////////////////////
bool TestCodabaseResizedCommit(CCodabase* pcDatabase, size uiRound)
{
	uint8	auiData[CODABASE_RESIZED_LARGEST];
	size	uiBefore;
	size	uiSize;
	size	i;

	for (i = 0; i < CODABASE_RESIZED_RECORDS; i++)
	{
		uiBefore = (uiRound == 0) ? 0 : TestCodabaseResizedSize(i, uiRound - 1);
		uiSize = TestCodabaseResizedSize(i, uiRound);
		if (uiSize == 0)
		{
			if (uiBefore != 0)
			{
				AssertTrue(pcDatabase->Remove(FIRST_O_INDEX + i));
			}
		}
		else if (uiSize != uiBefore)
		{
			memset(auiData, (int)(uiSize + i), uiSize);
			AssertTrue(pcDatabase->Put(FIRST_O_INDEX + i, auiData, uiSize));
		}
	}
	return pcDatabase->CommitSoFar();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the store holds what it does in uiRound, and no more.
//
//////////////////////////////////////////////////////////////////////////
bool TestCodabaseResizedIs(CCodabase* pcDatabase, size uiRound)
{
	uint8	auiData[CODABASE_RESIZED_LARGEST];
	lsize	uiDataSize;
	size	uiSize;
	size	i;
	size	j;

	for (i = 0; i < CODABASE_RESIZED_RECORDS; i++)
	{
		uiSize = TestCodabaseResizedSize(i, uiRound);
		if (pcDatabase->Contains(FIRST_O_INDEX + i) != (uiSize != 0))
		{
			return false;
		}
		if (uiSize == 0)
		{
			continue;
		}
		if (!pcDatabase->Get(FIRST_O_INDEX + i, &uiDataSize, auiData, CODABASE_RESIZED_LARGEST) || (uiDataSize != uiSize))
		{
			return false;
		}
		for (j = 0; j < uiSize; j++)
		{
			if (auiData[j] != (uint8)(uiSize + i))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The store's files and their bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseResizedFiles(size* puiFiles, filePos* piBytes)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	size		i;

	aszFiles.Init();
	cFileUtil.FindAllFiles(CODABASE_RESIZED_DIRECTORY, &aszFiles, true);
	*puiFiles = aszFiles.NumElements();
	*piBytes = 0;
	for (i = 0; i < *puiFiles; i++)
	{
		*piBytes += cFileUtil.Size(aszFiles.GetText(i));
	}
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files level off, however many commits there are: emptied records are
// used again, and files with nothing in them deleted.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseLevelsOff(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;
	size		uiRound;
	size		uiFiles;
	size		uiMostFiles;
	size		uiMostFilesBefore;
	filePos		iBytes;
	filePos		iMostBytes;
	filePos		iMostBytesBefore;

	cFileUtil.RemoveDir(CODABASE_RESIZED_DIRECTORY);
	pcDatabase = CCodabaseFactory::CreateSmall(CODABASE_RESIZED_DIRECTORY, DS_No);
	AssertTrue(pcDatabase->Open());
	uiMostFiles = 0;
	uiMostFilesBefore = 0;
	iMostBytes = 0;
	iMostBytesBefore = 0;
	for (uiRound = 0; uiRound < 300; uiRound++)
	{
		AssertTrue(TestCodabaseResizedCommit(pcDatabase, uiRound));
		if (uiRound == 100)
		{
			AssertTrue(TestCodabaseResizedIs(pcDatabase, uiRound));
			AssertTrue(pcDatabase->Close());
			SafeKill(pcDatabase);
			uiMostFilesBefore = uiMostFiles;
			iMostBytesBefore = iMostBytes;
			pcDatabase = CCodabaseFactory::CreateSmall(CODABASE_RESIZED_DIRECTORY, DS_No);
			AssertTrue(pcDatabase->Open());
		}
		TestCodabaseResizedFiles(&uiFiles, &iBytes);
		uiMostFiles = (uiFiles > uiMostFiles) ? uiFiles : uiMostFiles;
		iMostBytes = (iBytes > iMostBytes) ? iBytes : iMostBytes;
	}
	AssertTrue(TestCodabaseResizedIs(pcDatabase, 299));
	AssertTrue(pcDatabase->Close());
	SafeKill(pcDatabase);
	AssertTrue(uiMostFiles <= uiMostFilesBefore + 4);
	AssertTrue(iMostBytes <= iMostBytesBefore + iMostBytesBefore / 4);

	pcDatabase = CCodabaseFactory::CreateSmall(CODABASE_RESIZED_DIRECTORY, DS_No);
	AssertTrue(TestCodabaseResizedIs(pcDatabase, 299));
	SafeKill(pcDatabase);
	AssertTrue(cFileUtil.RemoveDir(CODABASE_RESIZED_DIRECTORY));
}


//////////////////////////////////////////////////////////////////////////
//
// A commit that uses emptied records again and deletes files, stopped at every
// step: the store holds one round or the other, whole, and goes on from it.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseResizedCrash(void)
{
	CCodabase*	pcDatabase;
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;
	size		uiSteps;
	size		uiRound;
	size		uiHeld;
	size		uiBefore;
	size		uiAfter;
	bool		bCommitted;

	uiBefore = 0;
	uiAfter = 0;
	bCommitted = false;
	for (uiSteps = 0; !bCommitted; uiSteps++)
	{
		cFileUtil.RemoveDir(CODABASE_RESIZED_DIRECTORY);
		pcDatabase = CCodabaseFactory::CreateSmall(CODABASE_RESIZED_DIRECTORY, DS_No);
		AssertTrue(pcDatabase->Open());
		for (uiRound = 0; uiRound < 6; uiRound++)
		{
			AssertTrue(TestCodabaseResizedCommit(pcDatabase, uiRound));
		}
		sLogConfig = gcLogger.SetSilent();
		pcDatabase->StopCommitAfter(uiSteps);
		bCommitted = TestCodabaseResizedCommit(pcDatabase, 6);
		SafeKill(pcDatabase);

		pcDatabase = CCodabaseFactory::CreateSmall(CODABASE_RESIZED_DIRECTORY, DS_No);
		gcLogger.SetConfig(&sLogConfig);
		AssertNotNull(pcDatabase);
		uiHeld = TestCodabaseResizedIs(pcDatabase, 6) ? 6 : 5;
		AssertTrue(TestCodabaseResizedIs(pcDatabase, uiHeld));
		if (uiHeld == 6)
		{
			uiAfter++;
		}
		else
		{
			AssertFalse(bCommitted);
			uiBefore++;
		}
		AssertTrue(pcDatabase->Open());
		for (uiRound = uiHeld + 1; uiRound < 10; uiRound++)
		{
			AssertTrue(TestCodabaseResizedCommit(pcDatabase, uiRound));
			AssertTrue(TestCodabaseResizedIs(pcDatabase, uiRound));
		}
		AssertTrue(pcDatabase->Close());
		SafeKill(pcDatabase);
	}
	AssertTrue(uiBefore > 1);
	AssertTrue(uiAfter > 1);
	AssertTrue(cFileUtil.RemoveDir(CODABASE_RESIZED_DIRECTORY));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabase(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	WordsInit();
	BeginTests();

	TestCodabaseFactoryCreate();
	TestCodabaseNotStarted();
	TestCodabaseStartFails();
	TestCodabaseOperations();
	TestCodabaseSetPutRemove();
	TestCodabaseIterate();
	TestCodabaseCrashRecovery(false);
	TestCodabaseCrashRecovery(true);
#ifndef __LIBC65__
	TestCodabaseMixedSizes();
	TestCodabaseLevelsOff();
	TestCodabaseResizedCrash();
#endif // __LIBC65__
	TestCodabaseInUse();
	TestCodabaseThreads();

	TestStatistics();
	WordsKill();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

