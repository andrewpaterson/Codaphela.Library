#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Codabase.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectHeader.h"
#include "StandardLib/ObjectReaderSimpleDisk.h"
#include "StandardLib/ExternalObjectDeserialiser.h"
#include "StandardLib/MultiFileObjectWriter.h"
#include "StandardLib/ExternalObjectSerialiser.h"
#include "StandardLib/ObjectFileGeneral.h"
#include "TestLib/Assert.h"
#include "ChunkFileObjectWriterTestClasses.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer SetupObjectReaderSimpleFile(void)
{
	Ptr<CTestNamedString>	cNS1;
	Ptr<CTestNamedString>	cNS2;

	cNS2 = OPNMalloc<CTestNamedString>("Dog", Null(), Null(), "NS2");
	cNS1 = OPNMalloc<CTestNamedString>("Waggy", Null(), cNS2, "NS1");


	return cNS1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void WriteObjectReaderSimpleFile(void)
{
	ObjectsInit();
	{
		gcObjects.AddConstructor<CTestNamedString>();

		CPointer				cBase;
		CMultiFileObjectWriter		cWriter;
		CExternalObjectSerialiser	cGraphSerialiser;

		cBase = SetupObjectReaderSimpleFile();

		cWriter.Init("Output" _FS_ "ObjectReaderSimple" _FS_ "Test" _FS_, "");
		cGraphSerialiser.Init(&cWriter);
		AssertTrue(cGraphSerialiser.Write(cBase.BaseObject()));
		cGraphSerialiser.Kill();
		cWriter.Kill();
	}
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectReaderSimpleDeserialised(void)
{
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "ObjectReaderSimple";

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.TouchDir(szDirectory));

	WriteObjectReaderSimpleFile();

	CCodabase*						pcDatabase;
	CSequence*						pcSequence;

	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_Yes, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	{
		CObjectReaderSimpleDisk			cReader;
		CExternalObjectDeserialiser		cDeserialiser;
		CPointer						cBase;

		Ptr<CTestNamedString>			cNS1;
		Ptr<CTestNamedString>			cNS2;
		CPointer						cTemp;

		gcObjects.AddConstructor<CTestNamedString>();

		AssertLong(0, pcDatabase->NumIndices());
		AssertLong(0, gcObjects.NumMemoryIndexes());

		cReader.Init("Output" _FS_ "ObjectReaderSimple" _FS_ "Test" _FS_);
		cDeserialiser.Init(&cReader, false, &gcObjects);
		cBase = cDeserialiser.Read("Waggy");

		AssertTrue(cBase.IsNotNull());
		AssertString("CTestNamedString", cBase->ClassName());
		AssertString("Waggy", cBase.GetName());
		AssertString("NS1", ((CTestNamedString*)&cBase)->mszEmbedded.Text());

		AssertLong(0LL, pcDatabase->NumIndices());
		AssertLong(2LL, gcObjects.NumMemoryIndexes());

		cNS1 = gcObjects.Get("Waggy");
		AssertTrue(cNS1.IsNotNull());
		AssertString("NS1", cNS1->mszEmbedded.Text());

		cNS2 = gcObjects.Get("Dog");
		AssertTrue(cNS2.IsNotNull());
		AssertString("NS2", cNS2->mszEmbedded.Text());

		AssertPointer(&cNS1, &cBase);

		AssertPointer(&cNS2, &cNS1->mpAnother);
		AssertPointer(NULL, &cNS2->mpAnother);

		cDeserialiser.Kill();
		cReader.Kill();

		ObjectsFlush();
		pcDatabase->Close();
		SafeKill(pcDatabase);
		SafeKill(pcSequence);
	}
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectReaderSimpleHeaderInit(void)
{
	CObjectIdentifier	cIdentifier;
	CPointerHeader		cHeader;
	CObjectHeader	cObjectHeader;
	CChars			sz;
	const char*		szClassName;

	//Init leaves nothing unset, whatever was there before.
	memset(&cIdentifier, 0xcd, sizeof(CObjectIdentifier));
	cIdentifier.Init();
	AssertInt(OBJECT_POINTER_NULL, cIdentifier.miType);
	AssertLong(INVALID_O_INDEX, cIdentifier.moi);
	AssertString("", cIdentifier.mszObjectName.Text());
	cIdentifier.Kill();

	memset(&cHeader, 0xcd, sizeof(CPointerHeader));
	cHeader.Init();
	AssertInt(OBJECT_POINTER_NULL, cHeader.miType);
	AssertLong(INVALID_O_INDEX, cHeader.moi);
	AssertString("", cHeader.mszObjectName.Text());
	AssertShort((uint16)0, cHeader.muiNumEmbedded);
	AssertShort((uint16)0, cHeader.muiEmbeddedIndex);
	cHeader.Kill();

	memset(&cObjectHeader, 0xcd, sizeof(CObjectHeader));
	cObjectHeader.Init();
	AssertInt(OBJECT_POINTER_NULL, cObjectHeader.miType);
	AssertLong(INVALID_O_INDEX, cObjectHeader.moi);
	AssertString("", cObjectHeader.mszObjectName.Text());

	cObjectHeader.mszClassName.Init("CThing");
	cObjectHeader.miType = OBJECT_POINTER_ID;
	cObjectHeader.moi = 5;
	sz.Init();
	AssertString("CThing:5", cObjectHeader.GetIdentifier(&sz));
	sz.Kill();
	szClassName = cObjectHeader.ClassName();
	AssertString("CThing", szClassName);

	cObjectHeader.miType = OBJECT_POINTER_NAMED;
	cObjectHeader.mszObjectName.Append("Door");
	sz.Init();
	AssertString("CThing:5:\"Door\"", cObjectHeader.GetIdentifier(&sz));
	sz.Kill();
	cObjectHeader.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectReaderSimple(void)
{
	BeginTests();
	MemoryInit();
	TypesInit();
	DataIOInit();

	TestObjectReaderSimpleDeserialised();
	TestObjectReaderSimpleHeaderInit();

	DataIOKill();
	TypesKill();
	MemoryKill();
	TestStatistics();
}

