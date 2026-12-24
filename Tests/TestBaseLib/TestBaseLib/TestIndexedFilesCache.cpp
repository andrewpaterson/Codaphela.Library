#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/IndexTreeHelper.h"
#include "BaseLib/IndexedMap.h"
#include "BaseLib/IndexedDataEvictedList.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"
#include "TestLib/AssertStatistics.h"


//320 bytes in a 32 bit build.  The objects the tests expect to be evicted depend on the descriptor size, so the cache
//grows with it.
#define TEST_INDEXED_FILES_CACHE_SIZE	(248 + 3 * sizeof(SIndexedCacheDescriptor))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingFlush(EIndexWriteThrough eWriteThrough, bool bClearCache)
{
	CDurableFileController					cController;
	CIndexTreeHelper						cHelper;
	CIndexedMap								cDescriptors;
	char									szMoreover[] = "Although moreover mistaken kindness me feelings do be marianne.  Cordial village and settled she ability law herself.";
	char									szMudpuppy[] = "Although mudpuppy mistaken kindness me feelings do be marianne.  Cordial village and settled she ability law herself.";
	char									szForsaken[] = "Although mudpuppy forsaken kindness me feelings do be marianne.  Cordial village and settled she ability law herself.";
	char									sz[200];
	size										iLenMoreover;
	OIndex									oi;
	CIndexedDataDescriptor					cDescriptor;
	lsize							uiSize;

	cHelper.Init("Output" _FS_ "TestEvicting1", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);

	AssertTrue(cController.Begin());
	iLenMoreover = strlen(szMoreover) + 1;
	oi = 45;
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Add(oi, szMoreover, iLenMoreover));
	AssertTrue(cDescriptors.TestGetDescriptor(oi, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertLSize(iLenMoreover, uiSize);
	AssertString(szMoreover, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Flush(bClearCache));
	AssertLSize(bClearCache ? 0 : 1, cDescriptors.NumDataCached());

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());
	cDescriptors.Kill();


	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cController.Begin());

	AssertTrue(cDescriptors.TestGetDescriptor(oi, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertLSize(iLenMoreover, uiSize);
	AssertString(szMoreover, sz);

	AssertTrue(cController.End());

	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();


	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cController.Begin());

	AssertTrue(cDescriptors.Set(oi, szMudpuppy));
	AssertTrue(cDescriptors.TestGetDescriptor(oi, &cDescriptor));
	AssertTrue(cDescriptor.IsCached());
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertString(szMudpuppy, sz);
	AssertTrue(cDescriptors.TestGetDescriptor(oi, &cDescriptor));
	AssertTrue(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Flush(bClearCache));
	AssertLSize(bClearCache ? 0 : 1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertString(szMudpuppy, sz);

	AssertTrue(cController.End());

	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();


	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cController.Begin());

	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertTrue(cDescriptors.TestGetDescriptor(oi, &cDescriptor));
	AssertTrue(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Set(oi, szForsaken));
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Flush(bClearCache));
	AssertLSize(bClearCache ? 0 : 1, cDescriptors.NumDataCached());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertString(szForsaken, sz);

	AssertTrue(cController.End());

	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();

	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A record that can't be written (the controller's bracket isn't open)
// isn't lost: Set or Flush fails, its old bytes stay in its file and the
// new ones in the cache, to be written by the next Flush.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingWriteFails(EIndexWriteThrough eWriteThrough, char* szNew)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						szOld[] = "Their old bytes are kept";
	char						sz[200];
	OIndex						oi;
	CIndexedDataDescriptor		cDescriptor;
	lsize						uiSize;
	lsize						uiOldSize;
	SLogConfig					sLogConfig;

	oi = 45;
	uiOldSize = strlen(szOld) + 1;
	cHelper.Init("Output" _FS_ "TestEvictingFails", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Add(oi, szOld, uiOldSize));
	AssertTrue(cDescriptors.Flush(false));
	AssertTrue(cController.End());

	sLogConfig = gcLogger.SetSilent();
	if (eWriteThrough == IWT_Yes)
	{
		AssertFalse(cDescriptors.Set(oi, szNew, strlen(szNew) + 1));
	}
	else
	{
		AssertTrue(cDescriptors.Set(oi, szNew, strlen(szNew) + 1));
	}
	AssertFalse(cDescriptors.Flush(true));
	gcLogger.SetConfig(&sLogConfig);

	AssertFalse(cDescriptors.CanKill());
	AssertTrue(cDescriptors.TestGetDescriptor(oi, &cDescriptor));
	AssertTrue(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(uiOldSize, cDescriptor.GetFileDataSize());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertString(szNew, sz);

	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());
	cDescriptors.Kill();

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertLSize(strlen(szNew) + 1, uiSize);
	AssertString(szNew, sz);
	AssertTrue(cController.End());
	cDescriptors.Kill();

	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// With no cache, a record that can't be written keeps its old bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingWriteFailsUncached(char* szNew)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						szOld[] = "Their old bytes are kept";
	char						sz[200];
	OIndex						oi;
	lsize						uiSize;
	SLogConfig					sLogConfig;

	oi = 45;
	cHelper.Init("Output" _FS_ "TestEvictingFails", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 0, IWT_Yes);
	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Add(oi, szOld, strlen(szOld) + 1));
	AssertTrue(cController.End());

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cDescriptors.Set(oi, szNew, strlen(szNew) + 1));
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Get(oi, &uiSize, sz, 200));
	AssertLSize(strlen(szOld) + 1, uiSize);
	AssertString(szOld, sz);
	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	cDescriptors.Kill();

	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingWriteFails(void)
{
	char	szAsMany[] = "These bytes are as many.";
	char	szMore[] = "There are more of these bytes than of those.";

	TestIndexedFilesEvictingWriteFails(IWT_Yes, szAsMany);
	TestIndexedFilesEvictingWriteFails(IWT_No, szAsMany);
	TestIndexedFilesEvictingWriteFails(IWT_Yes, szMore);
	TestIndexedFilesEvictingWriteFails(IWT_No, szMore);
	TestIndexedFilesEvictingWriteFailsUncached(szAsMany);
	TestIndexedFilesEvictingWriteFailsUncached(szMore);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingEviction(EIndexWriteThrough eWriteThrough)
{
	CDurableFileController					cController;
	CIndexTreeHelper						cHelper;
	CIndexedMap								cDescriptors;
	CIndexedDataEvictedList					cKeyDataEvictedList;
	char									szMoreover[] = "Although moreover mistaken kindness me feelings do be marianne.  Cordial village and settled she ability law herself.";
	char									szIndulged[] = "Concerns greatest margaret him absolute entrance nay.  Door neat week do find past he.Be no surprise he honoured indulged.";
	char									szSeparate[] = "To they four in love.  Settling you has separate supplied bed.  Concluded resembled suspected his resources curiosity joy.";
	char									sz[200];
	size										iLenMoreover;
	size										iLenIndulged;
	size										iLenSeparate;
	OIndex									oiMoreover;
	OIndex									oiIndulged;
	OIndex									oiSeparate;
	CIndexedDataDescriptor					cDescriptor;
	lsize							uiSize;

	cHelper.Init("Output" _FS_ "TestEvicting2", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cKeyDataEvictedList.Init();
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough, &cKeyDataEvictedList);

	AssertTrue(cController.Begin());
	iLenMoreover = strlen(szMoreover) + 1;
	iLenIndulged = strlen(szIndulged) + 1;
	iLenSeparate = strlen(szSeparate) + 1;
	oiMoreover = 45;
	oiIndulged = 346;
	oiSeparate = 12;
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Add(oiMoreover, szMoreover, iLenMoreover));
	AssertTrue(cDescriptors.TestGetDescriptor(oiMoreover, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Get(oiMoreover, &uiSize, sz, 200));
	AssertLSize(iLenMoreover, uiSize);
	AssertString(szMoreover, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Add(oiIndulged, szIndulged, iLenIndulged));
	AssertTrue(cDescriptors.TestGetDescriptor(oiIndulged, NULL));
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Add(oiSeparate, szSeparate, iLenSeparate));
	AssertTrue(cDescriptors.TestGetDescriptor(oiSeparate, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(2, cKeyDataEvictedList.NumElements());	//Two were evicted because eviction wrapped back to the start of the cache
														//and the first element size szMoreover is smaller than szSeparate size
														//which means that the second element szIndulged needed to be evicted too
														//to ensure there was enough contiguous space in the cache.
	AssertString(szMoreover, (char*)cKeyDataEvictedList.GetData(0));
	AssertString(szIndulged, (char*)cKeyDataEvictedList.GetData(1));

	AssertTrue(cDescriptors.TestGetDescriptor(oiMoreover, NULL));
	AssertTrue(cDescriptors.TestGetDescriptor(oiIndulged, NULL));
	AssertTrue(cDescriptors.TestGetDescriptor(oiSeparate, NULL));
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiMoreover));
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiIndulged));
	AssertLSize(iLenSeparate + sizeof(SIndexedCacheDescriptor), cDescriptors.TestGetCachedObjectSize(oiSeparate));
	cKeyDataEvictedList.Clear();

	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cKeyDataEvictedList.Kill();

	cKeyDataEvictedList.Init();
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough, &cKeyDataEvictedList);
	AssertInt(3, (int)cDescriptors.NumElements());

	AssertTrue(cController.Begin());

	AssertTrue(cDescriptors.TestGetDescriptor(oiMoreover, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiMoreover));

	AssertTrue(cDescriptors.TestGetDescriptor(oiIndulged, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiIndulged));
	AssertTrue(cDescriptors.TestGetDescriptor(oiSeparate, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiSeparate));

	AssertLSize(0, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertLSize(iLenIndulged, uiSize);
	AssertString(szIndulged, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());
	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	AssertFalse(cDescriptors.IsDirty(oiSeparate));
	AssertFalse(cDescriptors.IsDirty(oiMoreover));

	AssertTrue(cDescriptors.Get(oiSeparate, &uiSize, sz, 200));
	AssertLSize(iLenSeparate, uiSize);
	AssertString(szSeparate, sz);
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	AssertFalse(cDescriptors.IsDirty(oiSeparate));
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	cKeyDataEvictedList.Clear();

	AssertTrue(cDescriptors.Get(oiMoreover, &uiSize, sz, 200));
	AssertLSize(iLenMoreover, uiSize);
	AssertString(szMoreover, sz);
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(1, cKeyDataEvictedList.NumElements());
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	AssertFalse(cDescriptors.IsDirty(oiSeparate));
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	AssertString(szIndulged, (char*)cKeyDataEvictedList.GetData(0));
	cKeyDataEvictedList.Clear();

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cKeyDataEvictedList.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cKeyDataEvictedList.Init();
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough, &cKeyDataEvictedList);
	AssertTrue(cController.Begin());
	AssertInt(3, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.TestGetDescriptor(oiMoreover, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiMoreover));

	AssertTrue(cDescriptors.TestGetDescriptor(oiIndulged, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiIndulged));
	AssertTrue(cDescriptors.TestGetDescriptor(oiSeparate, &cDescriptor));
	AssertFalse(cDescriptor.IsCached());
	AssertTrue(cDescriptor.HasFile());
	AssertLSize(0, cDescriptors.TestGetCachedObjectSize(oiSeparate));

	AssertLSize(0, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertLSize(iLenIndulged, uiSize);
	AssertString(szIndulged, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());
	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertString(szIndulged, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Get(oiSeparate, &uiSize, sz, 200));
	AssertLSize(iLenSeparate, uiSize);
	AssertString(szSeparate, sz);
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Get(oiMoreover, &uiSize, sz, 200));
	AssertLSize(iLenMoreover, uiSize);
	AssertString(szMoreover, sz);
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(1, cKeyDataEvictedList.NumElements());
	AssertFalse(cDescriptors.IsDirty(oiMoreover));
	AssertFalse(cDescriptors.IsDirty(oiSeparate));
	AssertFalse(cDescriptors.IsDirty(oiIndulged));
	AssertTrue(cDescriptors.TestGetDescriptor(oiMoreover, &cDescriptor));
	AssertNotNull(cDescriptor.GetCache());
	AssertString(szMoreover, (char*)cDescriptor.GetCache());
	AssertTrue(cDescriptors.TestGetDescriptor(oiSeparate, &cDescriptor));
	AssertNotNull(cDescriptor.GetCache());
	AssertString(szSeparate, (char*)cDescriptor.GetCache());
	AssertTrue(cDescriptors.TestGetDescriptor(oiIndulged, &cDescriptor));
	AssertNull(cDescriptor.GetCache());
	AssertString(szIndulged, (char*)cKeyDataEvictedList.GetData(0));
	cKeyDataEvictedList.Clear();

	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertLSize(iLenIndulged, uiSize);
	AssertString(szIndulged, sz);
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(1, cKeyDataEvictedList.NumElements());
	AssertString(szSeparate, (char*)cKeyDataEvictedList.GetData(0));
	cKeyDataEvictedList.Clear();

	AssertTrue(cDescriptors.Get(oiIndulged, &uiSize, sz, 200));
	AssertLSize(2, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cDescriptors.Get(oiSeparate, &uiSize, sz, 200));
	AssertLSize(iLenSeparate, uiSize);
	AssertString(szSeparate, sz);
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(2, cKeyDataEvictedList.NumElements());
	AssertString(szMoreover, (char*)cKeyDataEvictedList.GetData(0));
	AssertString(szIndulged, (char*)cKeyDataEvictedList.GetData(1));
	cKeyDataEvictedList.Clear();

	AssertTrue(cDescriptors.Get(oiSeparate, &uiSize, sz, 200));
	AssertLSize(1, cDescriptors.NumDataCached());
	AssertSize(0, cKeyDataEvictedList.NumElements());

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cKeyDataEvictedList.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataNoCacheNoFile(void)
{
	CDurableFileController					cController;
	CIndexTreeHelper						cHelper;
	CIndexedMap								cDescriptors;
	char									sz[200];
	char									sz6[] = "6Six6\0";
	EIndexWriteThrough						eWriteThrough;
	CIndexedDataDescriptor					cResult;

#ifdef BUILD_64
	AssertSize(40, sizeof(CIndexedDataDescriptor));
#elif defined(__W65C816__)
	AssertSize(24, sizeof(CIndexedDataDescriptor));
#else
	AssertSize(32, sizeof(CIndexedDataDescriptor));
#endif // BUILD_64
	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting3", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());
	Pass();

	AssertTrue(cDescriptors.Put(1LL, sz6, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, &cResult));
	AssertLSize(6, cResult.GetCacheDataSize());
	AssertLSize(0, cResult.GetFileDataSize());
	AssertNotNull(cResult.GetCache());
	AssertFalse(cResult.HasFile());
	AssertLSize(1, cDescriptors.NumDataCached());
	Pass();

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, &cResult));
	AssertLSize(0, cResult.GetCacheDataSize());
	AssertLSize(6, cResult.GetFileDataSize());
	AssertLSize(0, cDescriptors.NumDataCached());
	Pass();

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	Pass(); cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());
	Pass();

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz6, sz);
	Pass();

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	Pass();

	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataCacheSameSizeNoFile(void)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						sz[200];
	char						sz6a[] = "6Six6\0";
	char						sz6b[] = "xisix\0";
	EIndexWriteThrough			eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting4", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6a, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6b, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz6b, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataCacheDiffSizeNoFile(void)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						sz[200];
	char						sz6[] = "6Six6\0";
	char						sz5[] = "5ive\0";
	EIndexWriteThrough			eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting5", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz5, 5));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz5, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataNoCacheFileSameSize(void)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						sz[200];
	char						sz6a[] = "6Six6\0";
	char						sz6b[] = "xisix\0";
	EIndexWriteThrough			eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting6", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6a, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz6b, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz6b, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataNoCacheFileDiffSize(void)
{
	CDurableFileController		cController;
	CIndexTreeHelper			cHelper;
	CIndexedMap					cDescriptors;
	char						sz[200];
	char						sz6[] = "6Six6\0";
	char						sz5[] = "5ive\0";
	EIndexWriteThrough			eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting7", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz5, 5));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz5, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataCacheSameSizeFile(void)
{
	CDurableFileController					cController;
	CIndexTreeHelper						cHelper;
	CIndexedMap								cDescriptors;
	char									sz[200];
	char									sz6a[] = "6Six6\0";
	char									sz6b[] = "xisix\0";
	char									sz5[] = "5ive\0";
	EIndexWriteThrough						eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting8", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6a, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz6b, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz5, 5));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz5, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictingSetDataCacheDiffSizeFile(void)
{
	CDurableFileController					cController;
	CIndexTreeHelper						cHelper;
	CIndexedMap		cDescriptors;
	char									sz[200];
	char									sz6[] = "6Six6\0";
	char									sz5[] = "5ive\0";
	char									sz4[] = "4or\0";
	EIndexWriteThrough   eWriteThrough;

	eWriteThrough = IWT_No;
	cHelper.Init("Output" _FS_ "TestEvicting8", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);

	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);

	AssertTrue(cController.Begin());
	AssertLSize(0, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Put(1LL, sz6, 6));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertSize(0, cDescriptors.NumFiles());
	AssertTrue(cDescriptors.Flush(true));

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz5, 5));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Put(1LL, sz4, 4));
	AssertTrue(cDescriptors.TestGetDescriptor(1LL, NULL));
	AssertLSize(1, cDescriptors.NumDataCached());

	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();

	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", TEST_INDEXED_FILES_CACHE_SIZE, eWriteThrough);
	AssertTrue(cController.Begin());
	AssertInt(1, (int)cDescriptors.NumElements());

	AssertTrue(cDescriptors.Get(1LL, sz));
	AssertString(sz4, sz);

	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());	
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Records that can't be written stay in the cache as it fills, and nothing else
// takes their place: a Set there is no room for fails, and a Get reads its record
// from its file.  All of it can be written later.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvictionFails(void)
{
	CDurableFileController	cController;
	CIndexTreeHelper		cHelper;
	CIndexedMap				cDescriptors;
	char					sz[200];
	char					szRecord[100];
	OIndex					oi;
	lsize					uiSize;
	int						iSet;
	int						iKept;
	SLogConfig				sLogConfig;
	bool					abSet[20];

	cHelper.Init("Output" _FS_ "TestEvictionFails", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cDescriptors.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, IWT_No);

	AssertTrue(cController.Begin());
	for (oi = 0; oi < 20; oi++)
	{
		memset(szRecord, 'a' + (char)oi, 99);
		szRecord[99] = 0;
		AssertTrue(cDescriptors.Add(oi + 1, szRecord, 100));
	}
	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());

	iSet = 0;
	iKept = 0;
	sLogConfig = gcLogger.SetSilent();
	for (oi = 0; oi < 20; oi++)
	{
		memset(szRecord, 'A' + (char)oi, 99);
		abSet[oi] = cDescriptors.Set(oi + 1, szRecord, 100);
		if (abSet[oi])
		{
			iSet++;
		}
	}
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue((iSet > 0) && (iSet < 20));

	AssertTrue(cController.Begin());
	AssertTrue(cDescriptors.Flush(false));
	for (oi = 0; oi < 20; oi++)
	{
		memset(szRecord, (abSet[oi] ? 'A' : 'a') + (char)oi, 99);
		if (cDescriptors.Get(oi + 1, &uiSize, sz, 200) && (uiSize == 100) && (memcmp(szRecord, sz, 100) == 0))
		{
			iKept++;
		}
	}
	AssertInt(20, iKept);
	AssertTrue(cDescriptors.Flush(true));
	AssertTrue(cController.End());
	AssertTrue(cDescriptors.CanKill());
	cDescriptors.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// The descriptors' file has the same bytes on every build, Input's, which a
// 64 bit build wrote, and holds what the last of a bracket's Flushes wrote.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedMapFormat(void)
{
	CDurableFileController	cController;
	CIndexTreeHelper		cHelper;
	CIndexedMap				cMap;
	char					szFirst[] = "The first record";
	char					szSecond[] = "A second one, longer";
	char					szThird[] = "The third";
	char					sz[200];
	CChars					szFile;
	lsize					uiSize;

	cHelper.Init("Output" _FS_ "IndexedMapFormat", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cMap.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, IWT_No);
	AssertTrue(cController.Begin());
	AssertTrue(cMap.Add(45, szFirst, sizeof(szFirst)));
	AssertTrue(cMap.Add(0x4902385234347LL, szSecond, sizeof(szSecond)));
	AssertTrue(cMap.Flush(false));
	AssertTrue(cMap.Add(46, szThird, sizeof(szThird)));
	AssertTrue(cMap.Flush(false));
	AssertTrue(cController.End());
	AssertTrue(cMap.CanKill());
	cMap.Kill();

	szFile.Init(cHelper.GetPrimaryDirectory());
	szFile.Append(_FS_ "Descriptors.IDX");
	AssertFile("Input" _FS_ "IndexedMap" _FS_ "Descriptors.IDX", szFile.Text());
	szFile.Kill();

	cMap.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, IWT_No);
	AssertInt(3, (int)cMap.NumIndices());
	AssertTrue(cController.Begin());
	AssertTrue(cMap.Get(45, &uiSize, sz, 200));
	AssertString(szFirst, sz);
	AssertTrue(cMap.Get(46, &uiSize, sz, 200));
	AssertString(szThird, sz);
	AssertTrue(cMap.Get(0x4902385234347LL, &uiSize, sz, 200));
	AssertString(szSecond, sz);
	AssertTrue(cController.End());
	cMap.Kill();
	cController.Kill();
	cHelper.RemoveWorkingDirectory();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A descriptors' file that is cut short fails Init, which is logged as an
// error, and is left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedMapUnreadable(void)
{
	CDurableFileController	cController;
	CIndexTreeHelper		cHelper;
	CIndexedMap				cMap;
	CFileUtil				cFileUtil;
	CFileBasic				cFile;
	CChars					szFile;
	SLogConfig				sLogConfig;
	char					acData[100];

	cHelper.Init("Output" _FS_ "IndexedMapUnreadable", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	AssertTrue(cFileUtil.TouchDir(cHelper.GetPrimaryDirectory()));
	szFile.Init(cHelper.GetPrimaryDirectory());
	szFile.Append(_FS_ "Descriptors.IDX");

	cFile.Init(DiskFile("Input" _FS_ "IndexedMap" _FS_ "Descriptors.IDX"));
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(cFile.ReadData(acData, 100));
	cFile.Close();
	cFile.Kill();
	cFile.Init(DiskFile(szFile.Text()));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.WriteData(acData, 100));
	cFile.Close();
	cFile.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cMap.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX", 1024, IWT_No));
	gcLogger.SetConfig(&sLogConfig);
	AssertInt(0, (int)cMap.NumIndices());
	AssertTrue(cMap.CanKill());
	cMap.Kill();
	cController.Kill();

	AssertFileMemory(szFile.Text(), acData, 100);
	szFile.Kill();
	cHelper.RemoveWorkingDirectory();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesEvicting(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestIndexedFilesEvictingSetDataNoCacheNoFile();
	TestIndexedFilesEvictingSetDataCacheSameSizeNoFile();
	TestIndexedFilesEvictingSetDataCacheDiffSizeNoFile();
	TestIndexedFilesEvictingSetDataNoCacheFileSameSize();
	TestIndexedFilesEvictingSetDataNoCacheFileDiffSize();
	TestIndexedFilesEvictingSetDataCacheSameSizeFile();
	TestIndexedFilesEvictingSetDataCacheDiffSizeFile();

	TestIndexedFilesEvictingFlush(IWT_No, true);
	TestIndexedFilesEvictingFlush(IWT_Yes, true);
	TestIndexedFilesEvictingFlush(IWT_No, false);
	TestIndexedFilesEvictingFlush(IWT_Yes, false);
	TestIndexedFilesEvictingWriteFails();
	TestIndexedFilesEvictingEviction(IWT_No);
	TestIndexedFilesEvictingEviction(IWT_Yes);
	TestIndexedFilesEvictionFails();
	TestIndexedMapFormat();
	TestIndexedMapUnreadable();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

