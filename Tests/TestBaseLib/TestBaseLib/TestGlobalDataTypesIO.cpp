#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec4.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGlobalDataTypesIOPrimitives(void)
{
	int8			x;
	int16			y;
	uint32			z;
	float64			f;
	SDataIO*		psIOByte;
	SDataIO*		psIOShort;
	SDataIO*		psIOInt;
	SDataIO*		psIODouble;
	CMemoryFile		cMemoryFile;
	CFileBasic		cFile;

	DataIOInit();
	
	x = 0x6c;
	y = 0x39e7;
	z = 0xf07d8a2;
	f = 3.14159265358979323846;

	psIOByte = gcDataTypesIO.GetIO("Byte");
	AssertNotNull(psIOByte);
	psIOShort = gcDataTypesIO.GetIO("Short");
	psIOInt = gcDataTypesIO.GetIO("Int");
	psIODouble = gcDataTypesIO.GetIO("Double");

	cMemoryFile.Init();
	cFile.Init(&cMemoryFile);
	cFile.Open(EFM_Write_Create);
	AssertTrue((((SDataTypeIO*)&x)->*psIOByte->fWriter)(&cFile));
	AssertTrue((((SDataTypeIO*)&y)->*psIOShort->fWriter)(&cFile));
	AssertTrue((((SDataTypeIO*)&z)->*psIOInt->fWriter)(&cFile));
	AssertTrue((((SDataTypeIO*)&f)->*psIODouble->fWriter)(&cFile));
	cFile.Close();

	x = 0;
	y = 0;
	z = 0;
	f = 0;

	cFile.Open(EFM_Read);
	AssertTrue((((SDataTypeIO*)&x)->*psIOByte->fReader)(&cFile));
	AssertTrue((((SDataTypeIO*)&y)->*psIOShort->fReader)(&cFile));
	AssertTrue((((SDataTypeIO*)&z)->*psIOInt->fReader)(&cFile));
	AssertTrue((((SDataTypeIO*)&f)->*psIODouble->fReader)(&cFile));
	cFile.Close();
	cFile.Kill();
	cMemoryFile.Kill();

	AssertInt(0x6c, x);
	AssertInt(0x39e7, y);
	AssertInt(0xf07d8a2, z);
	AssertDouble(3.14159265358979323846, f, 19);

	DataIOKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Int2 and Int4 (PT_M2int32 and PT_M4int32) are int32s: 8 and 16 bytes
// written and read back, an int being 16 bits on the W65C816.
//
//////////////////////////////////////////////////////////////////////////
void TestGlobalDataTypesIOIntVectors(void)
{
	SInt32Vec2		sInt2;
	SInt32Vec4		sInt4;
	SDataIO*		psIOInt2;
	SDataIO*		psIOInt4;
	CMemoryFile		cMemoryFile;
	CFileBasic		cFile;

	DataIOInit();

	sInt2.x = 0x12345678;
	sInt2.y = -0x0abcdef0;
	sInt4.x = 0x01020304;
	sInt4.y = -2;
	sInt4.z = 0x7fffffff;
	sInt4.w = 0x40000000;

	psIOInt2 = gcDataTypesIO.GetIO("Int2");
	AssertNotNull(psIOInt2);
	psIOInt4 = gcDataTypesIO.GetIO("Int4");
	AssertNotNull(psIOInt4);

	cMemoryFile.Init();
	cFile.Init(&cMemoryFile);
	cFile.Open(EFM_Write_Create);
	AssertTrue((((SDataTypeIO*)&sInt2)->*psIOInt2->fWriter)(&cFile));
	AssertLSize(8, cMemoryFile.GetBufferSize());
	AssertTrue((((SDataTypeIO*)&sInt4)->*psIOInt4->fWriter)(&cFile));
	AssertLSize(24, cMemoryFile.GetBufferSize());
	cFile.Close();

	sInt2.x = 0;
	sInt2.y = 0;
	sInt4.x = 0;
	sInt4.y = 0;
	sInt4.z = 0;
	sInt4.w = 0;

	cFile.Open(EFM_Read);
	AssertTrue((((SDataTypeIO*)&sInt2)->*psIOInt2->fReader)(&cFile));
	AssertTrue((((SDataTypeIO*)&sInt4)->*psIOInt4->fReader)(&cFile));
	cFile.Close();
	cFile.Kill();
	cMemoryFile.Kill();

	AssertInt(0x12345678, sInt2.x);
	AssertInt(-0x0abcdef0, sInt2.y);
	AssertInt(0x01020304, sInt4.x);
	AssertInt(-2, sInt4.y);
	AssertInt(0x7fffffff, sInt4.z);
	AssertInt(0x40000000, sInt4.w);

	DataIOKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTypeNamesNumber(void)
{
	AssertInt(PT_String, gcTypeNames.GetTypeFromCPPName("CChars"));
	AssertInt(PT_String, gcTypeNames.GetTypeFromPrettyName("Chars"));
	AssertInt(PT_Number, gcTypeNames.GetTypeFromCPPName("CNumber"));
	AssertInt(PT_Number, gcTypeNames.GetTypeFromPrettyName("Number"));
	AssertInt(PT_M4x4float32, gcTypeNames.GetTypeFromCPPName("SFloat4x4"));
	AssertInt(PT_M4x4float64, gcTypeNames.GetTypeFromCPPName("SDouble4x4"));
}


//////////////////////////////////////////////////////////////////////////
//
// A second DataIOInit, or DataIOKill, is an error and changes nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestGlobalDataTypesIOInitTwice(void)
{
	SLogConfig	sLogConfig;
	SDataIO*	psIO;

	DataIOInit();
	gcDataTypesIO.Add("Kept", (DataIO_FileWriter)NULL, (DataIO_FileReader)NULL);
	psIO = gcDataTypesIO.GetIO("Kept");
	AssertNotNull(psIO);

	sLogConfig = gcLogger.SetSilent();
	DataIOInit();
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(gbDataTypesIO);
	AssertPointer(psIO, gcDataTypesIO.GetIO("Kept"));
	AssertNotNull(gcDataTypesIO.GetIO("Byte"));

	DataIOKill();
	AssertFalse(gbDataTypesIO);
	sLogConfig = gcLogger.SetSilent();
	DataIOKill();
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(gbDataTypesIO);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGlobalDataTypesIO(void)
{
	BeginTests();
	TypesInit();

	TestGlobalDataTypesIOPrimitives();
	TestGlobalDataTypesIOIntVectors();
	TestGlobalDataTypesIOInitTwice();
	TestTypeNamesNumber();

	TypesKill();
	TestStatistics();
}

