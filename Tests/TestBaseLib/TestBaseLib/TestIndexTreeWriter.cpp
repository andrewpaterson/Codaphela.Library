#include "BaseLib/IndexTreeMemory.h"
#include "BaseLib/IndexTreeMemoryAccess.h"
#include "BaseLib/MapStringString.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"
#include "BaseLib/IndexTreeWriter.h"
#include "BaseLib/DataMemory.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeWriterWrite(void)
{
	char*					pvData;
	char*					pvKey;
	size						iDataSize;
	bool					bExists;
	size						iKeyLength;
	CIndexTreeMemory		cIndexTree;
	CIndexTreeMemoryAccess	cAccess;
	CMapStringString		cMap;
	SMapIterator			sMapIter;
	CIndexTreeWriter		cWriter;
	CFileUtil				cFileUtil;
	char					szDirectory[] = "Output" _FS_ "IndexTreeMemoryWriter";

	cMap.Init();
	cMap.Put("AA", "nutritious");
	cMap.Put("AAA", "follow");
	cMap.Put("AB", "lighten");
	cMap.Put("BAAB", "ear");
	cMap.Put("BB", "spotted");
	cMap.Put("AAAAAAAAA", "hanging");
	cMap.Put("ABBA", "mate");
	cMap.Put("ABA", "blot");
	cMap.Put("BCD", "smash");
	cMap.Put("BBC", "cycle");
	cMap.Put("BBB", "waggish");
	cMap.Put("BBA", "debt");
	
	AssertSize(12, cMap.NumElements());

	cIndexTree.Init();
	cAccess.Init(&cIndexTree);

	bExists = cMap.StartIteration(&sMapIter, (void**)&pvKey, NULL, (void**)&pvData, NULL);
	while (bExists)
	{
		iKeyLength = strlen((char*)pvKey);
		iDataSize = strlen((char*)pvData);
		cAccess.PutKeyData((uint8*)pvKey, iKeyLength, pvData, iDataSize);

		bExists = cMap.Iterate(&sMapIter, (void**)&pvKey, NULL, (void**)&pvData, NULL);
	}

	AssertSize(12, cIndexTree.NumElements());
	Pass();
	AssertTrue(cIndexTree.ValidateIndexTree());

	cFileUtil.RemoveDir(szDirectory);

	AssertTrue(cWriter.Write(&cIndexTree, szDirectory));

	cAccess.Kill();
	cIndexTree.Kill();
	cMap.Kill();

	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A directory whose index is damaged isn't written to, and one whose files
// can't be written is left marked as begun, for a controller to recover.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeWriterWriteFails(void)
{
	CIndexTreeMemory		cIndexTree;
	CIndexTreeMemoryAccess	cAccess;
	CIndexTreeWriter		cWriter;
	CFileUtil				cFileUtil;
	CFileBasic				cFile;
	SLogConfig				sLogConfig;
	char					szDirectory[] = "Output" _FS_ "IndexTreeWriterFails";
	char					szIndex[] = "Output" _FS_ "IndexTreeWriterFails" _FS_ "Index.IDX";
	char					szRoot[] = "Output" _FS_ "IndexTreeWriterFails" _FS_ "Root.IDX";
	char					szData[] = "nutritious";

	cIndexTree.Init();
	cAccess.Init(&cIndexTree);
	AssertTrue(cAccess.PutKeyData((uint8*)"AA", 2, szData, 10));
	AssertTrue(cAccess.PutKeyData((uint8*)"AAA", 3, szData, 6));

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.MakeDir(szDirectory));

	//The list of index files isn't a whole number of descriptors long.
	cFile.Init(DiskFile(szIndex));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.WriteData("bad", 3));
	AssertTrue(cFile.Close());
	cFile.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cWriter.Write(&cIndexTree, szDirectory));
	gcLogger.SetConfig(&sLogConfig);

	//Nothing was written, and nothing holds the file any more.
	AssertFalse(cFileUtil.Exists(szRoot));
	AssertTrue(cFileUtil.Delete(szIndex));
	AssertTrue(cWriter.Write(&cIndexTree, szDirectory));
	AssertTrue(cFileUtil.RemoveDir(szDirectory));

	//There is a folder where the root's file is to go.  The second write finds the first unfinished.
	AssertTrue(cFileUtil.MakeDir(szDirectory));
	AssertTrue(cFileUtil.MakeDir(szRoot));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cWriter.Write(&cIndexTree, szDirectory));
	AssertFalse(cWriter.Write(&cIndexTree, szDirectory));
	gcLogger.SetConfig(&sLogConfig);

	cAccess.Kill();
	cIndexTree.Kill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexTreeWriter(void)
{
	TypeConverterInit();
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestIndexTreeWriterWrite();
	TestIndexTreeWriterWriteFails();

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
	TypeConverterKill();
}

