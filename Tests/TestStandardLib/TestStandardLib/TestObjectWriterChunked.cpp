#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "BaseLib/TransientSequence.h"
#include "StandardLib/ObjectSchema.h"
#include "StandardLib/ObjectFileGeneral.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ChunkFileObjectWriter.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"
#include "TestLib/AssertStatistics.h"
#include "ChunkFileObjectWriterTestClasses.h"


#define TEST_CHUNK_FILE_INPUT	"Input" _FS_ "ChunkFile.DRG"  //Written by a 64-bit build: its schema says int 4, size 8 and pointer 8.


//////////////////////////////////////////////////////////////////////////
//
// Where the 64-bit build's sizes are in the schema of the file in
// pcInput, the first three uint32s 4, 8 and 8 after the schema's magic;
// -1 if they aren't there.
//
//////////////////////////////////////////////////////////////////////////
static int64 TestObjectWriterChunkedFindSizes(CNaiveFile* pcInput)
{
	char*	pc;
	lsize	uiSize;
	lsize	i;
	int32	iMagic;
	uint32	auiSizes[3];
	bool	bSchema;

	pc = (char*)pcInput->Get();
	uiSize = (lsize)pcInput->Size();
	iMagic = OBJECT_SCHEMA;
	auiSizes[0] = 4;
	auiSizes[1] = 8;
	auiSizes[2] = 8;
	bSchema = false;
	for (i = 0; i + sizeof(auiSizes) <= uiSize; i++)
	{
		if (!bSchema)
		{
			bSchema = memcmp(&pc[i], &iMagic, sizeof(iMagic)) == 0;
		}
		else if (memcmp(&pc[i], auiSizes, sizeof(auiSizes)) == 0)
		{
			return (int64)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileObjectWriterSerialised(void)
{	
	MemoryInit();
	TypesInit();
	DataIOInit();

	CScratchPadAllocator	cScratchPad;
	CUnknowns				cUnknowns;
	CLifeInit<CMallocator>	cLifeAlloc;
	CFileUtil				cFileUtil;

	cScratchPad.Init();
	cLifeAlloc.Init(&cScratchPad, false, false);
	cUnknowns.Init(cLifeAlloc, "TestChunkFileObjectWriterSerialised", &gcConstructors);

	ObjectsInit(&cUnknowns, NULL, &gcTransientSequence);
	{
		CChunkFileObjectWriter		cWriter;
		CExternalObjectSerialiser	cGraphSerialiser;

		Ptr<CTestWithArray>			pcObject1;
		Ptr<CTestInteger>			pcObject2;
		Ptr<CTestInteger>			pcObject3;
		Ptr<CTestInteger>			pcObject4;
		CChunkFile					cChunkFile;
		CChunkFileFileSystem		cChunkFileFileSystem;
		int32						iLength;
		char						szTest[4];
		Ptr<CTestInteger>			pcGet;
		CObjectSchema				cSchema;

		AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "ChunkFileObjectWriter"));
		AssertTrue(cFileUtil.TouchDir("Output" _FS_ "ChunkFileObjectWriter" _FS_ "Test"));

		pcObject1 = OPNMalloc<CTestWithArray>("Base/Level 1/Warning", "Talking Clock", 17);

		pcObject2 = OPMalloc<CTestInteger>(2, 9, 937);
		pcObject1->Add(pcObject2);

		pcObject3 = OPMalloc<CTestInteger>(3, 7321, 7);
		pcObject1->Add(pcObject3);

		pcObject4 = OPMalloc<CTestInteger>(0xab, 0xbc, 0xcd);
		pcObject1->Add(pcObject4);

		cWriter.Init("Output" _FS_ "ChunkFileObjectWriter" _FS_ "Test", "Base" _FS_ "Level 1", "ChunkFile");

		AssertSize(3, pcObject1->mcArray->NumElements());
		AssertLong(3, pcObject1->mcArray->Get(0).GetIndex());
		AssertLong(4, pcObject1->mcArray->Get(1).GetIndex());
		AssertLong(5, pcObject1->mcArray->Get(2).GetIndex());

		cGraphSerialiser.Init(&cWriter);
		AssertTrue(cGraphSerialiser.Write(&pcObject1));
		cGraphSerialiser.Kill();

		cWriter.Kill();

		CNaiveFile			cInputFile;
		CNaiveFile			cOutputFile;
		SChunkFileHeader* psInputHeader;
		SChunkFileHeader* psOutputHeader;
		int64				iSizes;
		char*				pcSizes;
		uint32				auiSizes[3];

		//The file holds its schema, which holds the build's sizes: every build's file is the 64-bit build's but for them.
		AssertTrue(cInputFile.Init()->Read(TEST_CHUNK_FILE_INPUT));
		AssertTrue(cOutputFile.Init()->Read("Output" _FS_ "ChunkFileObjectWriter" _FS_ "Test" _FS_ "Base" _FS_ "Level 1" _FS_ "ChunkFile.DRG"));

		AssertLong(2305LL, cInputFile.Size());
		AssertLong(2305LL, cOutputFile.Size());
		psInputHeader = (SChunkFileHeader*)cInputFile.Get();
		psOutputHeader = (SChunkFileHeader*)cOutputFile.Get();
		AssertInt(CHUNK_HEADER_MAGIC, psInputHeader->muiMagic);
		AssertInt(CHUNK_HEADER_MAGIC, psOutputHeader->muiMagic);

		iSizes = TestObjectWriterChunkedFindSizes(&cInputFile);
		AssertTrue(iSizes > 0);
		pcSizes = &((char*)cOutputFile.Get())[iSizes];
		memcpy(auiSizes, pcSizes, sizeof(auiSizes));
		AssertInt((uint32)sizeof(int), auiSizes[0]);
		AssertInt((uint32)sizeof(size), auiSizes[1]);
		AssertInt((uint32)sizeof(void*), auiSizes[2]);
		memcpy(pcSizes, &((char*)cInputFile.Get())[iSizes], sizeof(auiSizes));
		AssertMemory(cInputFile.Get(), cOutputFile.Get(), (size)cInputFile.Size());

		cOutputFile.Kill();
		cInputFile.Kill();

		cChunkFile.Init(DiskFile("Output" _FS_ "ChunkFileObjectWriter" _FS_ "Test" _FS_ "Base" _FS_ "Level 1" _FS_ "ChunkFile.DRG"));
		cChunkFileFileSystem.Init(&cChunkFile);
		AssertTrue(cChunkFileFileSystem.ReadOpen());

		//CTestWithArray pcObject1
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Warning"));
		AssertTrue(cChunkFileFileSystem.ReadInt32(&iLength));
		AssertInt((int32)126, iLength);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("DAT", szTest);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("NAM", szTest);
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		//CArrayObject
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unnamed/0000000000000002"));
		AssertTrue(cChunkFileFileSystem.ReadInt32(&iLength));
		AssertInt((int32)108, iLength);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("DAT", szTest);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("IDX", szTest);
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		//CTestInteger pcObject2
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unnamed/0000000000000003"));
		AssertTrue(cChunkFileFileSystem.ReadInt32(&iLength));
		AssertInt((int32)52, iLength);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("DAT", szTest);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("IDX", szTest);
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		//CTestInteger pcObject3
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unnamed/0000000000000004"));
		AssertTrue(cChunkFileFileSystem.ReadInt32(&iLength));
		AssertInt((int32)52, iLength);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("DAT", szTest);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("IDX", szTest);
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		//CTestInteger pcObject4
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unnamed/0000000000000005"));
		AssertTrue(cChunkFileFileSystem.ReadInt32(&iLength));
		AssertInt((int32)52, iLength);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("DAT", szTest);
		AssertTrue(cChunkFileFileSystem.ReadData(szTest, 4));
		AssertString("IDX", szTest);
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		//The file's schema: the classes of the objects written.
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin(OBJECT_SCHEMA_CHUNK));
		cSchema.Init();
		AssertTrue(cSchema.Read(&cChunkFileFileSystem));
		AssertTrue(cSchema.HasThisBuildsSizes());
		AssertNotNull(cSchema.GetClass("CTestWithArray"));
		AssertNotNull(cSchema.GetClass("CArrayObject"));
		AssertNotNull(cSchema.GetClass("CTestInteger"));
		cSchema.Kill();
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());

		AssertTrue(cChunkFileFileSystem.ReadClose());
		cChunkFileFileSystem.Kill();
		cChunkFile.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
	cUnknowns.Kill();

	cScratchPad.Kill();

	DataIOKill();
	TypesKill();
	MemoryKill();

	cFileUtil.RemoveDir("Output" _FS_ "ChunkFileObjectWriter");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileObjectWriter(void)
{
	BeginTests();

	TestChunkFileObjectWriterSerialised();

	TestStatistics();
}

