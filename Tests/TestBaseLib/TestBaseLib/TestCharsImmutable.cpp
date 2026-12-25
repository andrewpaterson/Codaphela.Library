#include "BaseLib/CharsImmutable.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableReadAndWrite(void)
{
	CCharsImmutable		szImm;
	CMemoryFile*		pcMemoryFile;
	CFileBasic			cFile;
	CChars				szChars;
	size				i;
	CChars				szSub;

	MemoryInit();

	szChars.Init("0123456789ABCDEFGHIJK");

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_ReadWrite_Create);

	for (i = 0; i < szChars.Length(); i++)
	{
		szSub.Init(szChars, 0, i);
		szImm.Init(szChars.Text(), i);

		AssertString(szSub.Text(), szImm.Text());
		szImm.WriteString(&cFile);

		szImm.Kill();
		szSub.Kill();
	}

	cFile.Close();

	cFile.Open(EFM_Read);

	for (i = 0; i < szChars.Length(); i++)
	{
		szSub.Init(szChars, 0, i);

		szImm.ReadString(&cFile);
		AssertString(szSub.Text(), szImm.Text());

		szImm.Kill();
		szSub.Kill();
	}

	cFile.Close();
	
	cFile.Kill();
	szChars.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableSizeof(void)
{
	if (sizeof(int) == 4)
	{
#ifdef BUILD_64
		AssertSize(32, sizeof(CCharsImmutable));
#else
		AssertSize(16, sizeof(CCharsImmutable));
#endif // BUILD_64
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableSet(void)
{
	CCharsImmutable		szImm;
	const char*			szLong = "A text of more characters than the object itself has room to hold";
	const char*			szLonger = "Another text of more characters than the object itself has room to hold, longer";

	szImm.Init("Short");
	szImm.Set(szLong);
	AssertString(szLong, szImm.Text());
	szImm.Set(szLonger);
	AssertString(szLonger, szImm.Text());
	szImm.Set("Brief");
	AssertString("Brief", szImm.Text());
	szImm.Set(szLong);
	AssertString(szLong, szImm.Text());
	szImm.Kill();

	szImm.Init();
	szImm.Set(szLong);
	AssertString(szLong, szImm.Text());
	szImm.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text doesn't start or go on with one longer than what is left of it.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableStartsWith(void)
{
	CCharsImmutable		sz;

	sz.Init("Hello");
	AssertTrue(sz.StartsWith("Hel"));
	AssertTrue(sz.StartsWith("Hello"));
	AssertFalse(sz.StartsWith("Hello World"));
	AssertTrue(sz.StartsWithIgnoreCase("hELLO"));
	AssertFalse(sz.StartsWithIgnoreCase("hello world"));
	AssertTrue(sz.SubStringEquals(3, "lo"));
	AssertFalse(sz.SubStringEquals(3, "lo!"));
	AssertFalse(sz.SubStringEqualsIgnoreCase(3, "LO!"));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A short text InitLength allocated is written as any other short text is.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableInitLengthReadWrite(void)
{
	CCharsImmutable		sz;
	CCharsImmutable		szIn;
	CFileBasic			cFile;

	sz.InitLength(4);
	strcpy(sz.Text(), "Four");
	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(sz.WriteString(&cFile));
	cFile.Seek(0);
	AssertTrue(szIn.ReadString(&cFile));
	AssertString("Four", szIn.Text());
	cFile.Close();
	cFile.Kill();
	szIn.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As CChars answers for them.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableEmptyWithin(void)
{
	CCharsImmutable	sz;

	sz.Init("Hello");
	AssertTrue(sz.Contains(""));
	AssertTrue(sz.ContainsIgnoreCase(""));
	AssertTrue(sz.EndsWith(""));
	AssertTrue(sz.EndsWithIgnoreCase(""));
	AssertFalse(sz.EndsWith((const char*)NULL));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An index past the end starts at the last character.
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutableFindFromEnd(void)
{
	CCharsImmutable	sz;

	sz.Init("abcabc");
	AssertSize(3, sz.FindFromEnd(5, 'a'));
	AssertSize(0, sz.FindFromEnd(2, 'a'));
	AssertSize(5, sz.FindFromEnd(100, 'c'));
	AssertSize(5, sz.FindFromEnd(6, 'c'));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, sz.FindFromEnd(6, '\0'));
	sz.Kill();

	sz.Init();
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, sz.FindFromEnd(0, '\0'));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCharsImmutable(void)
{
	BeginTests();

	TestCharsImmutableReadAndWrite();
	TestCharsImmutableSizeof();
	TestCharsImmutableSet();
	TestCharsImmutableStartsWith();
	TestCharsImmutableInitLengthReadWrite();
	TestCharsImmutableEmptyWithin();
	TestCharsImmutableFindFromEnd();

	TestStatistics();
}

