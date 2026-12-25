#include "BaseLib/MD5HashFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMD5FileWrite(void)
{
	CFileBasic		cFile;
	CMD5HashFile	cHashFile;
	char			szFox[] = "The quick brown fox jumps over the lazy dog";
	uint8			ucFoxMD5[] = {0x9e, 0x10, 0x7d, 0x9d, 0x37, 0x2b, 0xb6, 0x82, 0x6b, 0xd8, 0x1d, 0x35, 0x42, 0xa4, 0x19, 0xd6};
	int32			i;
	char			szDest[128];
	int32				iFoxLen;
	filePos			iRead;
	char			szLorem[] = "Lorem ipsum dolor sit amet, consectetur adipisicing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.";
	uint8			ucLoremMD5[] = {0xfa, 0x5c, 0x89, 0xf3, 0xc8, 0x8b, 0x81, 0xbf, 0xd5, 0xe8, 0x21, 0xb0, 0x31, 0x65, 0x69, 0xaf};
	int32			iLoremLen;

	iFoxLen = (int32)strlen(szFox);
	iLoremLen = (int32)strlen(szLorem);

	cHashFile.Init(MemoryFile());
	cFile.Init(&cHashFile);
	cFile.Open(EFM_Write_Create);
	cFile.Write(szFox, 1, iFoxLen);
	cFile.Close();
	AssertMD5(ucFoxMD5, cHashFile.msMD5Context.digest);
	cFile.Kill();
	cHashFile.Kill();

	cHashFile.Init(MemoryFile());
	cFile.Init(&cHashFile);
	cFile.Open(EFM_Write_Create);
	for (i = 0; i < iFoxLen; i++)
	{
		cFile.Write(&szFox[i], 1, 1);
	}
	cFile.Close();
	AssertMD5(ucFoxMD5, cHashFile.msMD5Context.digest);

	cFile.Open(EFM_Read);
	iRead = cFile.Read(szDest, 1, iFoxLen+1);
	AssertLong(iFoxLen, iRead);
	AssertMD5(ucFoxMD5, cHashFile.msMD5Context.digest);

	cFile.Seek(0);

	iRead = cFile.Read(szDest, iFoxLen, 1);
	AssertLong(1, iRead);
	AssertMD5(ucFoxMD5, cHashFile.msMD5Context.digest);
	cFile.Close();
	cFile.Kill();
	cHashFile.Kill();

	cHashFile.Init(MemoryFile());
	cFile.Init(&cHashFile);
	cFile.Open(EFM_Write_Create);
	cFile.Write(szLorem, 1, iLoremLen);
	cFile.Close();
	AssertMD5(ucLoremMD5, cHashFile.msMD5Context.digest);
	cFile.Kill();
	cHashFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A write and a read of more bytes than are hashed at once have the digest of the same bytes written a few at a time.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: its asserts are in the builds whose size counts the bytes.
void TestMD5FilePieces(void)
{
#ifndef SIZE_16
	CFileBasic		cFile;
	CMD5HashFile	cHashFile;
	uint8*			puiBytes;
	uint8			auiMD5[16];
	size			uiSize;
	size			uiDone;
	size			uiPart;
	size			i;

	uiSize = (size)MD5_HASH_PIECE * 2 + 12345;
	puiBytes = (uint8*)malloc(uiSize);
	for (i = 0; i < uiSize; i++)
	{
		puiBytes[i] = (uint8)(i * 7 + (i >> 9));
	}

	cHashFile.Init(MemoryFile());
	cFile.Init(&cHashFile);
	AssertTrue(cFile.Open(EFM_Write_Create));
	for (uiDone = 0; uiDone < uiSize; uiDone += uiPart)
	{
		uiPart = ((uiSize - uiDone) > 1000) ? 1000 : (uiSize - uiDone);
		AssertLong((int64)uiPart, (int64)cFile.Write(&puiBytes[uiDone], 1, uiPart));
	}
	AssertTrue(cFile.Close());
	cHashFile.CopyDigestToDest(auiMD5);
	cFile.Kill();
	cHashFile.Kill();

	cHashFile.Init(MemoryFile());
	cFile.Init(&cHashFile);
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(1, (int64)cFile.Write(puiBytes, uiSize, 1));
	AssertTrue(cFile.Close());
	AssertMD5(auiMD5, cHashFile.msMD5Context.digest);

	AssertTrue(cFile.Open(EFM_Read));
	memset(puiBytes, 0, uiSize);
	AssertLong(1, (int64)cFile.Read(puiBytes, uiSize, 1));
	AssertTrue(cFile.Close());
	AssertMD5(auiMD5, cHashFile.msMD5Context.digest);
	cFile.Kill();
	cHashFile.Kill();
	free(puiBytes);
#endif // !SIZE_16
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMD5File(void)
{
	BeginTests();

	TestMD5FileWrite();
	TestMD5FilePieces();

	TestStatistics();
}

