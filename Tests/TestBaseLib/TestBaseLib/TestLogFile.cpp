#include <string.h>
#include "BaseLib/DataMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogFile.h"
#include "BaseLib/StdRandom.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileOpen(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	SLogConfig		sLogConfig;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	AssertNotNull(pcLogFile);

	cFile.Init(pcLogFile);

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFile.Open(EFM_ReadWrite_Create));
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(pcLogFile->Begin());

	AssertTrue(cFile.Open(EFM_ReadWrite_Create));

	AssertTrue(cFile.Close());

	pcLogFile->End();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileRead(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	bool			bResult;
	size			iLength;
	char			sz[200];
	filePos			iRead;
	SLogConfig		sLogConfig;

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_Write_Create);
	cFile.WriteString("The suspense is killing me!");
	cFile.Close();

	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	sLogConfig = gcLogger.SetSilent();;
	bResult = cFile.Open(EFM_Read);
	AssertFalse(bResult);
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(pcLogFile->Begin());
	AssertTrue(cFile.Open(EFM_Read));

	bResult = cFile.ReadStringLength(&iLength);
	AssertTrue(bResult);
	AssertSize(28, iLength);
	AssertTrue(cFile.ReadStringChars(sz, iLength));
	AssertString("The suspense is killing me!", sz);

	memset(sz, 0, 200);
	bResult = cFile.Seek(20);
	AssertTrue(bResult);
	AssertTrue(cFile.ReadStringChars(sz, 8));
	AssertString("killing ", sz);
	AssertLong(28, cFile.GetFilePos());

	memset(sz, 0, 200);
	AssertTrue(cFile.ReadStringChars(sz, 4));
	AssertString("me!", sz);
	AssertLong(32, cFile.GetFilePos());

	iRead = cFile.Read(sz, 1, 1);
	AssertLong(0, iRead);
	AssertLong(32, cFile.GetFilePos());

	bResult = cFile.Close();
	AssertTrue(bResult);

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileWriteMemory(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	bool			bResult;
	size			iLength;
	char			sz[200];

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();
	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);

	bResult = cFile.WriteString("The suspense is killing me!");
	AssertTrue(bResult);
	AssertNull((char*)pcMemoryFile->GetBufferPointer());
	
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(32, pcLogFile->GetWriteSize(0));

	bResult = cFile.Seek(8);
	AssertTrue(bResult);

	bResult = cFile.WriteData("camisole", 8);
	AssertTrue(bResult);
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(32, pcLogFile->GetWriteSize(0));
	
	AssertNull((char*)pcMemoryFile->GetBufferPointer());
	cFile.Seek(0);
	bResult = cFile.ReadStringLength(&iLength);
	AssertTrue(bResult);
	AssertSize(28, iLength);
	AssertTrue(cFile.ReadStringChars(sz, iLength));
	AssertString("The camisole is killing me!", sz);

	bResult = pcLogFile->Commit();
	AssertTrue(bResult);
	AssertString("The camisole is killing me!", (char*)RemapSinglePointer(pcMemoryFile->GetBufferPointer(), sizeof(int32)));

	bResult = cFile.Close();  //This should go before Commit
	AssertTrue(bResult);

	pcLogFile->Commit();
	pcLogFile->End();
	pcLogFile->Begin();
	
	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);

	bResult = cFile.Seek(4);
	AssertTrue(bResult);
	AssertTrue(cFile.WriteData("Dog", 3));

	bResult = cFile.Seek(20);
	AssertTrue(bResult);
	AssertTrue(cFile.WriteData("plurgle", 7));

	AssertSize(2, pcLogFile->GetNumWrites());
	AssertLong(3, pcLogFile->GetWriteSize(0));
	AssertLong(7, pcLogFile->GetWriteSize(1));

	AssertString("The camisole is killing me!", (char*)RemapSinglePointer(pcMemoryFile->GetBufferPointer(), sizeof(int32)));
	cFile.Seek(0);
	bResult = cFile.ReadStringLength(&iLength);
	AssertTrue(bResult);
	AssertSize(28, iLength);
	bResult = cFile.ReadStringChars(sz, iLength);
	AssertTrue(bResult);
	AssertString("Dog camisole is plurgle me!", sz);

	bResult = pcLogFile->Commit();
	AssertTrue(bResult);
	AssertString("Dog camisole is plurgle me!", (char*)RemapSinglePointer(pcMemoryFile->GetBufferPointer(), sizeof(int32)));

	bResult = cFile.Close();
	AssertTrue(bResult);

	pcLogFile->Commit();
	pcLogFile->End();
	pcLogFile->Begin();

	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);

	cFile.Seek(4);
	cFile.WriteData("X", 1);
	cFile.Seek(6);
	AssertTrue(cFile.WriteData("Z", 1));
	cFile.Seek(28);
	cFile.WriteData("A", 1);
	cFile.Seek(30);
	AssertTrue(cFile.WriteData("C", 1));
	AssertSize(4, pcLogFile->GetNumWrites());

	cFile.Seek(5);
	cFile.WriteData("Y", 1);
	AssertSize(3, pcLogFile->GetNumWrites());
	
	cFile.Seek(29);
	cFile.WriteData("B", 1);
	AssertSize(2, pcLogFile->GetNumWrites());

	cFile.Seek(0);
	bResult = cFile.ReadStringLength(&iLength);
	AssertTrue(bResult);
	AssertTrue(cFile.ReadStringChars(sz, iLength));
	AssertString("XYZ camisole is plurgle ABC", sz);

	bResult = pcLogFile->Commit();
	AssertTrue(bResult);
	AssertString("XYZ camisole is plurgle ABC", (char*)RemapSinglePointer(pcMemoryFile->GetBufferPointer(), sizeof(int32)));

	bResult = cFile.Close();
	AssertTrue(bResult);

	pcLogFile->Commit();
	pcLogFile->End();

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLogFileContents(CFileBasic* pcFile, const char* szExpected, size uiLength)
{
	char	sz[64];

	AssertTrue(uiLength < 64);
	AssertTrue(pcFile->Seek(0));
	AssertSize(1, pcFile->Read(sz, uiLength, 1));
	sz[uiLength] = '\0';
	AssertString(szExpected, sz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileExtendLastWrite(void)
{
	CLogFile*				pcLogFile;
	CMemoryFile*			pcMemoryFile;
	CFileBasic				cFile;
	CLogFileCommandWrite*	psWrite;
	CLogFileCommandWrite*	psMoved;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));

	//Appending just after the last write grows it.
	AssertTrue(cFile.WriteData("abcd", 4));
	AssertTrue(cFile.WriteData("efgh", 4));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(8, pcLogFile->GetWriteSize(0));
	AssertLogFileContents(&cFile, "abcdefgh", 8);

	//The first growth doubled the allocation so the next append fits without moving.
	psWrite = pcLogFile->GetWriteData(0);
	AssertTrue(cFile.Seek(8));
	AssertTrue(cFile.WriteData("ij", 2));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(10, pcLogFile->GetWriteSize(0));
	AssertPointer(psWrite, pcLogFile->GetWriteData(0));
	AssertLogFileContents(&cFile, "abcdefghij", 10);

	//Writing inside the last write overwrites it in place.
	AssertTrue(cFile.Seek(2));
	AssertTrue(cFile.WriteData("XY", 2));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(10, pcLogFile->GetWriteSize(0));
	AssertPointer(psWrite, pcLogFile->GetWriteData(0));
	AssertLogFileContents(&cFile, "abXYefghij", 10);

	//Writing from inside the last write to past its end grows it.
	AssertTrue(cFile.Seek(8));
	AssertTrue(cFile.WriteData("IJKL", 4));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(12, pcLogFile->GetWriteSize(0));
	AssertLogFileContents(&cFile, "abXYefghIJKL", 12);

	//Writing before the start of the last write is amalgamated.
	psWrite = pcLogFile->GetWriteData(0);
	AssertTrue(cFile.Seek(20));
	AssertTrue(cFile.WriteData("uvw", 3));
	AssertSize(2, pcLogFile->GetNumWrites());
	AssertTrue(cFile.Seek(18));
	AssertTrue(cFile.WriteData("st", 2));
	AssertSize(2, pcLogFile->GetNumWrites());
	AssertPointer(psWrite, pcLogFile->GetWriteData(0));
	AssertLong(18, pcLogFile->GetWriteData(1)->iPosition);
	AssertSize(5, pcLogFile->GetWriteSize(1));

	//Appending to a write that is not the last command is amalgamated and moves that write to the end.
	AssertTrue(cFile.Seek(12));
	AssertTrue(cFile.WriteData("mn", 2));
	AssertSize(2, pcLogFile->GetNumWrites());
	AssertLong(18, pcLogFile->GetWriteData(0)->iPosition);
	AssertLong(0, pcLogFile->GetWriteData(1)->iPosition);
	AssertSize(14, pcLogFile->GetWriteSize(1));

	//Bridging the two writes amalgamates all three into one.
	AssertTrue(cFile.Seek(14));
	AssertTrue(cFile.WriteData("opqr", 4));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(23, pcLogFile->GetWriteSize(0));
	AssertLogFileContents(&cFile, "abXYefghIJKLmnopqrstuvw", 23);

	AssertTrue(pcLogFile->Commit());
	AssertTrue(cFile.Close());
	AssertTrue(pcLogFile->Commit());
	pcLogFile->End();
	AssertLong(23, pcMemoryFile->Size());
	AssertMemory("abXYefghIJKLmnopqrstuvw", pcMemoryFile->GetBufferPointer(), 23);

	//A write after another command (here an open) is not the last command, so it is not grown.
	pcLogFile->Begin();
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cFile.WriteData("ABCD", 4));
	AssertTrue(cFile.Close());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	psWrite = pcLogFile->GetWriteData(0);
	AssertTrue(cFile.Seek(4));
	AssertTrue(cFile.WriteData("EF", 2));
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertSize(6, pcLogFile->GetWriteSize(0));
	psMoved = pcLogFile->GetWriteData(0);
	AssertFalse(psWrite == psMoved);
	AssertTrue(pcLogFile->Commit());
	AssertTrue(cFile.Close());
	AssertTrue(pcLogFile->Commit());
	pcLogFile->End();
	AssertLong(23, pcMemoryFile->Size());
	AssertMemory("ABCDEFghIJKLmnopqrstuvw", pcMemoryFile->GetBufferPointer(), 23);

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileExtendLastWriteLarge(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	size			i;
	size			j;
	uint8			auiChunk[1000];
	uint8*			puiData;
	bool			bMatch;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));

	//Grow one write from a free list sized allocation to a large one, well past the largest free list element.
	for (i = 0; i < 300; i++)
	{
		for (j = 0; j < 1000; j++)
		{
			auiChunk[j] = (uint8)(i + j * 7);
		}
		AssertSize(1, cFile.Write(auiChunk, 1000, 1));
		AssertSize(1, pcLogFile->GetNumWrites());
		AssertLSize((lsize)(i + 1) * 1000, pcLogFile->GetWriteSize(0));
	}

	AssertTrue(pcLogFile->Commit());
	AssertTrue(cFile.Close());
	AssertTrue(pcLogFile->Commit());
	pcLogFile->End();

	AssertLong(300000, pcMemoryFile->Size());
	puiData = (uint8*)pcMemoryFile->GetBufferPointer();
	bMatch = true;
	for (i = 0; i < 300; i++)
	{
		for (j = 0; j < 1000; j++)
		{
			if (puiData[(lsize)i * 1000 + j] != (uint8)(i + j * 7))
			{
				bMatch = false;
			}
		}
	}
	AssertTrue(bMatch);

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileWriteDiskSingle(void)
{
	CLogFile*		pcLogFile;
	CDiskFile*		pcDiskFile;
	CFileBasic		cFile;
	bool			bResult;
	CFileUtil		cFileUtil;
	char			szDirectory[] = "Output" _FS_ "LogFile4";
	char			szFileName[] = "Output" _FS_ "LogFile4" _FS_ "File.txt";
	CTextFile		cTextFile;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	pcDiskFile = DiskFile(szFileName);

	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);

	AssertTrue(pcLogFile->Begin());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));

	bResult = cFile.WriteString("The suspense is killing me!");
	AssertTrue(bResult);

	bResult = cFile.Close();  
	AssertTrue(bResult);
	AssertSize(3, pcLogFile->GetNumCommands());

	AssertTrue(pcLogFile->Commit());
	AssertTrue(cFileUtil.Exists(szFileName));

	AssertTrue(pcLogFile->End());

	cTextFile.Init();
	cTextFile.Read(DiskFile(szFileName));
	AssertString("The suspense is killing me!", cTextFile.Text(sizeof(int32)));
	cTextFile.Kill();

	cFile.Kill();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileWriteDisk(void)
{
	CLogFile*		pcLogFile;
	CDiskFile*		pcDiskFile;
	CFileBasic		cFile;
	bool			bResult;
	size			iLength;
	char			sz[200];
	CFileUtil		cFileUtil;
	char			szDirectory[] = "Output" _FS_ "LogFile3";
	char			szFileName[] = "Output" _FS_ "LogFile3" _FS_ "File.txt";
	CTextFile		cTextFile;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	pcDiskFile = DiskFile(szFileName);

	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);

	AssertTrue(pcLogFile->Begin());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));

	bResult = cFile.WriteString("The suspense is killing me!");
	AssertTrue(bResult);
	AssertFalse(cFileUtil.Exists(szFileName));

	AssertSize(1, pcLogFile->GetNumWrites());
	AssertLong(32, pcLogFile->GetWriteSize(0));

	bResult = cFile.Seek(8);
	AssertTrue(bResult);

	bResult = cFile.WriteData("camisole", 8);
	AssertTrue(bResult);
	AssertSize(1, pcLogFile->GetNumWrites());
	AssertLong(32, pcLogFile->GetWriteSize(0));

	AssertFalse(cFileUtil.Exists(szFileName));
	cFile.Seek(0);
	bResult = cFile.ReadStringLength(&iLength);
	AssertTrue(bResult);
	AssertSize(28, iLength);
	AssertTrue(cFile.ReadStringChars(sz, iLength));
	AssertString("The camisole is killing me!", sz);

	bResult = cFile.Close();  //This should go before Commit
	AssertTrue(bResult);
	AssertSize(3, pcLogFile->GetNumCommands());

	AssertTrue(pcLogFile->Commit());
	AssertTrue(cFileUtil.Exists(szFileName));
	AssertTrue(pcLogFile->End());

	cTextFile.Init();
	cTextFile.Read(DiskFile(szFileName));
	AssertString("The camisole is killing me!", cTextFile.Text(sizeof(int32)));
	cTextFile.Kill();

	cFile.Kill();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileFindHoles(void)
{
	CLogFile*				pcLogFile;
	CFileBasic				cFile;
	bool					bResult;
	int32					iInt1;
	int32					iInt2;
	int32					iInt3;
	size					uiNumWrites;
	size					i;
	CMemoryFile*			pcMemoryFile;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();

	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);
	
	iInt1 = 872349342;
	iInt2 = 763421934;
	iInt3 = 158723346;

	bResult = pcLogFile->TestFindHoles(0, 1, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(0, uiNumWrites);

	cFile.Write(&iInt1, 4, 1);
	bResult = pcLogFile->TestFindHoles(0, 4, &uiNumWrites);
	AssertFalse(bResult);

	cFile.Write(&iInt2, 4, 1);
	bResult = pcLogFile->TestFindHoles(0, 8, &uiNumWrites);
	AssertFalse(bResult);

	for (i = 0; i < 8; i++)
	{
		bResult = pcLogFile->TestFindHoles(0, i, &uiNumWrites);
		AssertFalse(bResult);
	}
	for (i = 0; i < 8; i++)
	{
		bResult = pcLogFile->TestFindHoles(i, 8 -i, &uiNumWrites);
		AssertFalse(bResult);
	}
	bResult = pcLogFile->TestFindHoles(7, 2, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(1, uiNumWrites);

	cFile.Seek(4, EFSO_CURRENT);
	cFile.Write(&iInt3, 4, 1);
	bResult = pcLogFile->TestFindHoles(0, 16, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(2, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(12, 4, &uiNumWrites);
	AssertFalse(bResult);

	bResult = pcLogFile->TestFindHoles(11, 5, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(1, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(0, 8, &uiNumWrites);
	AssertFalse(bResult);

	bResult = pcLogFile->TestFindHoles(0, 9, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(1, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(7, 2, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(1, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(8, 1, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(0, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(8, 4, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(0, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(8, 5, &uiNumWrites);
	AssertTrue(bResult);
	AssertSize(1, uiNumWrites);

	bResult = pcLogFile->TestFindHoles(0, 0, &uiNumWrites);
	AssertFalse(bResult);
	bResult = pcLogFile->TestFindHoles(7, 0, &uiNumWrites);
	AssertFalse(bResult);
	bResult = pcLogFile->TestFindHoles(8, 0, &uiNumWrites);
	AssertFalse(bResult);

	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileCommandsSimple(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	bool			bResult;
	int32			iInt;
	size			iWritten;
	int32			iResult;
	size			iRead;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();

	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);
	AssertTrue(cFile.IsOpen());

	iInt = 872349342;
	iWritten = cFile.Write(&iInt, sizeof(int32), 1);
	AssertSize(1, iWritten);
	AssertSize(0, pcMemoryFile->GetBufferSize());

	bResult = cFile.Close();
	AssertTrue(bResult);
	AssertSize(3, pcLogFile->GetNumCommands());

	bResult = cFile.Open(EFM_ReadWrite_Create);
	AssertTrue(bResult);
	AssertTrue(cFile.IsOpen());
	AssertLong(sizeof(int32), cFile.GetFileLength());
	iRead = cFile.Read(&iResult, sizeof(int32), 1);
	AssertSize(1, iRead);
	AssertSize(iInt, iResult);
	bResult = cFile.Close();
	AssertTrue(bResult);
	AssertSize(5, pcLogFile->GetNumCommands());

	bResult = pcLogFile->Commit();
	AssertTrue(bResult);
	AssertFalse(pcMemoryFile->IsOpen());
	AssertSize(sizeof(int32), pcMemoryFile->GetBufferSize());
	AssertInt(iInt, *((int32*)pcMemoryFile->GetBufferPointer()));

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileCommandsComplex(void)
{
	CLogFile* pcLogFile;
	CMemoryFile* pcMemoryFile;
	CFileBasic		cFile;
	bool			bResult;
	size			iWritten;
	char			szABC[] = { "ABCDEFGHIJK" };
	char			sz123[] = { "123" };
	char			sz4[] = { "4" };
	char			szExclamation[] = { "!?" };
	char			szQWE[] = { "_QWE_" };
	char			szResult[12];

	pcMemoryFile = MemoryFile();
	pcMemoryFile->Open(EFM_ReadWrite_Create);
	pcMemoryFile->Write(szABC, 1, 12);
	pcMemoryFile->Close();

	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);

	pcLogFile->Begin();

	cFile.Open(EFM_ReadWrite_Create);
	AssertLong(12, cFile.GetFileLength());

	iWritten = cFile.Write(sz123, 1, 3);
	AssertSize(3, iWritten);
	iWritten = cFile.Write(sz4, 1, 1);
	AssertSize(1, iWritten);
	cFile.Close();

	cFile.Open(EFM_ReadWrite_Create);
	cFile.Write(szExclamation, 1, 2);
	cFile.Seek(3, EFSO_CURRENT);
	cFile.Write(szQWE, 5, 1);
	cFile.Close();

	cFile.Open(EFM_Read);
	AssertLong(12, cFile.GetFileLength());
	memset(szResult, 0, 12);
	cFile.Read(szResult, 12, 1);
	AssertString("!?34E_QWE_K", szResult);
	cFile.Close();

	bResult = pcLogFile->Commit();
	AssertTrue(bResult);
	AssertFalse(pcMemoryFile->IsOpen());
	AssertSize(12, pcMemoryFile->GetBufferSize());
	AssertString("!?34E_QWE_K", (char*)pcMemoryFile->GetBufferPointer());

	cFile.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileDelete(void)
{
	CLogFile*		pcLogFile;
	CDiskFile*		pcDiskFile;
	CFileBasic		cFile;
	CFileUtil		cFileUtil;
	char			szSource[] = {"The Name of the Wise Man"};
	size			iSourcelen;
	char			szResult[50];
	char			szWrite[] = {"Cat Catt ct... "};
	size			iWriteLen;
	char			szA[] = {"A"};
	char			szDirectory[] = "Output" _FS_ "LogFile";
	char			szFileName[] = "Output" _FS_ "LogFile" _FS_ "File.txt";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	pcDiskFile = DiskFile(szFileName);
	pcDiskFile->Open(EFM_ReadWrite_Create);
	iSourcelen = strlen(szSource);
	pcDiskFile->Write(szSource, iSourcelen + 1, 1);
	pcDiskFile->Close();
	AssertTrue(cFileUtil.Exists(szFileName));

	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);
	pcLogFile->Begin();

	AssertTrue(cFile.Open(EFM_Read));
	AssertLong(iSourcelen + 1, cFile.Size());
	cFile.ReadData(szResult, iSourcelen + 1);
	AssertString(szSource, szResult);
	cFile.Close();

	cFile.Open(EFM_ReadWrite_Create);
	iWriteLen = strlen(szWrite);
	cFile.WriteData(szWrite, iWriteLen);
	AssertLong(iSourcelen + 1, cFile.Size());
	
	pcLogFile->Close();
	AssertSize(5, pcLogFile->GetNumCommands());
	AssertLong(25, cFile.Size());

	cFile.Delete();
	AssertTrue(cFileUtil.Exists(szFileName));
	AssertSize(1, pcLogFile->GetNumCommands());
	AssertLong(0, cFile.Size());

	cFile.Open(EFM_ReadWrite_Create);
	cFile.Write(szA, 2, 1);
	AssertLong(2, cFile.Size());
	cFile.Close();

	pcLogFile->Commit();
	cFile.Kill();

	AssertTrue(cFileUtil.Exists(szFileName));
	AssertLong(2, cFileUtil.Size(szFileName));

	pcDiskFile = DiskFile(szFileName);
	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);
	pcLogFile->Begin();

	AssertTrue(cFile.Open(EFM_Read));
	cFile.ReadData(szResult, 2);
	AssertString("A", szResult);
	cFile.Close();

	cFile.Delete();
	pcLogFile->Commit();
	cFile.Kill();

	AssertFalse(cFileUtil.Exists(szFileName));
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileMultipleReadsAfterOpens(void)
{
	CLogFile*		pcLogFile;
	CDiskFile*		pcDiskFile;
	CFileBasic		cFile;
	CFileUtil		cFileUtil;
	char			szSource[] = {"The Name of the Wise Man"};
	size			iSourcelen;
	char			szResult[50];
	char			szWrite[] = {"Cat Catt ct... "};
	size			iWriteLen;
	char			szA[] = {"A"};
	char			szDirectory[] = "Output" _FS_ "LogFile2";
	char			szFileName[] = "Output" _FS_ "LogFile2" _FS_ "OpenClose.txt";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	pcDiskFile = DiskFile(szFileName);
	pcDiskFile->Open(EFM_ReadWrite_Create);
	iSourcelen = strlen(szSource);
	pcDiskFile->Write(szSource, iSourcelen + 1, 1);
	pcDiskFile->Close();
	AssertTrue(cFileUtil.Exists(szFileName));

	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);
	pcLogFile->Begin();

	AssertTrue(cFile.Open(EFM_Read));
	AssertLong(iSourcelen + 1, cFile.Size());
	cFile.ReadData(szResult, iSourcelen + 1);
	AssertString(szSource, szResult);
	cFile.Close();

	cFile.Open(EFM_ReadWrite_Create);
	iWriteLen = strlen(szWrite);
	cFile.WriteData(szWrite, iWriteLen);
	AssertLong(iSourcelen + 1, cFile.Size());
	pcLogFile->Close();

	cFile.Delete();
	AssertTrue(cFileUtil.Exists(szFileName));
	AssertLong(0, cFile.Size());

	cFile.Open(EFM_ReadWrite_Create);
	cFile.Write(szA, 2, 1);
	AssertLong(2, cFile.Size());

	cFile.Close();

	pcLogFile->Commit();
	cFile.Kill();

	AssertTrue(cFileUtil.Exists(szFileName));
	AssertLong(2, cFileUtil.Size(szFileName));

	pcDiskFile = DiskFile(szFileName);
	pcLogFile = LogFile(pcDiskFile);
	cFile.Init(pcLogFile);
	pcLogFile->Begin();

	AssertTrue(cFile.Open(EFM_Read));
	cFile.ReadData(szResult, 2);
	AssertString("A", szResult);

	cFile.Seek(0);
	cFile.ReadData(szResult, 2);
	AssertString("A", szResult);

	cFile.Close();

	cFile.Delete();
	pcLogFile->Commit();
	cFile.Kill();

	AssertFalse(cFileUtil.Exists(szFileName));

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileTruncateMemory(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	char			sz[32];

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_Write_Create);
	cFile.WriteData("0123456789ABCDEF", 16);
	cFile.Close();

	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);
	AssertTrue(pcLogFile->Begin());

	//A file that is not open for writing cannot be truncated.
	AssertFalse(cFile.Truncate(4));
	AssertTrue(cFile.Open(EFM_Read));
	AssertFalse(cFile.Truncate(4));
	AssertTrue(cFile.Close());

	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertFalse(cFile.Truncate(-1));

	//Shrinking hides the end of the backing file.
	AssertTrue(cFile.Truncate(10));
	AssertLong(10, cFile.GetFileLength());
	memset(sz, 0, 32);
	AssertTrue(cFile.Seek(0));
	AssertTrue(cFile.ReadData(sz, 10));
	AssertString("0123456789", sz);
	AssertFalse(cFile.ReadData(sz, 1));

	//Writing past the end leaves a gap of zeros, not the old backing file.
	AssertTrue(cFile.Seek(12));
	AssertTrue(cFile.WriteData("XY", 2));
	AssertLong(14, cFile.GetFileLength());
	memset(sz, 'z', 32);
	AssertTrue(cFile.Seek(10));
	AssertTrue(cFile.ReadData(sz, 4));
	AssertMemory("\0\0XY", sz, 4);

	//Shrinking cuts writes back and removes those past the end.
	AssertTrue(cFile.Seek(2));
	AssertTrue(cFile.WriteData("ab", 2));
	AssertTrue(cFile.Truncate(3));
	AssertLong(3, cFile.GetFileLength());
	memset(sz, 0, 32);
	AssertTrue(cFile.Seek(0));
	AssertTrue(cFile.ReadData(sz, 3));
	AssertString("01a", sz);

	//Growing fills with zeros.
	AssertTrue(cFile.Truncate(6));
	AssertLong(6, cFile.GetFileLength());
	memset(sz, 'z', 32);
	AssertTrue(cFile.Seek(0));
	AssertTrue(cFile.ReadData(sz, 6));
	AssertMemory("01a\0\0\0", sz, 6);

	//Truncating to the same size changes nothing.
	AssertTrue(cFile.Truncate(6));
	AssertLong(6, cFile.GetFileLength());
	AssertTrue(cFile.Close());

	//Nothing reaches the backing file until the commit.
	AssertSize(16, pcMemoryFile->GetBufferSize());
	AssertTrue(pcLogFile->Commit());
	AssertSize(6, pcMemoryFile->GetBufferSize());
	AssertMemory("01a\0\0\0", pcMemoryFile->GetBufferPointer(), 6);
	AssertTrue(pcLogFile->End());

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Replacing through a log file empties the backing file when it is
// committed, not before.
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileReplace(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;

	pcMemoryFile = MemoryFile();
	cFile.Init(pcMemoryFile);
	cFile.Open(EFM_Write_Create);
	cFile.WriteData("0123456789", 10);
	cFile.Close();

	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);
	AssertTrue(pcLogFile->Begin());
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertLong(0, cFile.GetFileLength());
	AssertTrue(cFile.WriteData("ab", 2));
	AssertLong(2, cFile.GetFileLength());
	AssertTrue(cFile.Close());

	AssertSize(10, pcMemoryFile->GetBufferSize());
	AssertTrue(pcLogFile->Commit());
	AssertSize(2, pcMemoryFile->GetBufferSize());
	AssertMemory("ab", pcMemoryFile->GetBufferPointer(), 2);
	AssertTrue(pcLogFile->End());

	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileTruncateDisk(void)
{
	CLogFile*		pcLogFile;
	CFileBasic		cFile;
	CFileUtil		cFileUtil;
	char			szDirectory[] = "Output" _FS_ "LogFile8";
	char			szFileName[] = "Output" _FS_ "LogFile8" _FS_ "File.txt";
	char			sz[32];

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	cFile.Init(DiskFile(szFileName));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.WriteData("The suspense is killing me!", 27));
	AssertTrue(cFile.Close());
	cFile.Kill();

	pcLogFile = LogFile(DiskFile(szFileName));
	cFile.Init(pcLogFile);
	AssertTrue(pcLogFile->Begin());
	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertTrue(cFile.Truncate(12));
	AssertTrue(cFile.Seek(12));
	AssertTrue(cFile.WriteData(" over", 5));
	AssertTrue(cFile.Close());

	AssertLong(27, cFileUtil.Size(szFileName));
	AssertTrue(pcLogFile->Commit());
	AssertTrue(pcLogFile->End());
	cFile.Kill();

	AssertLong(17, cFileUtil.Size(szFileName));
	memset(sz, 0, 32);
	cFile.Init(DiskFile(szFileName));
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(cFile.ReadData(sz, 17));
	AssertTrue(cFile.Close());
	cFile.Kill();
	AssertString("The suspense over", sz);

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFilePrint(void)
{
	CLogFile*		pcLogFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cFile;
	CChars			sz;
	CChars			szExpected;

	pcMemoryFile = MemoryFile();
	pcLogFile = LogFile(pcMemoryFile);
	cFile.Init(pcLogFile);
	AssertTrue(pcLogFile->Begin());

	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(cFile.WriteData("Hello", 5));
	AssertTrue(cFile.Truncate(3));
	AssertTrue(cFile.Close());

	//Every kind of command is printed as itself.
	szExpected.Init("Log File [Without Name] Commands: 4\n   Open (");
	szExpected.Append((int)EFM_ReadWrite_Create);
	szExpected.Append(")\n   Write (0, 3) Hel\n   Truncate (3)\n   Close\n");
	sz.Init();
	pcLogFile->Print(&sz);
	AssertString(szExpected.Text(), sz.Text());
	sz.Kill();
	szExpected.Kill();

	pcLogFile->End();
	cFile.Kill();
}


//A file in memory whose reads can be told to fail.
class CTestLogFileMemory : public CMemoryFile
{
public:
	bool	mbFailReads;

	void Init(void* pvInitialMem, lsize iInitialLength)
	{
		CMemoryFile::Init(pvInitialMem, iInitialLength);
		mbBasicFileMustFree = false;
		mbFailReads = false;
	}

	lsize Read(void* pvBuffer, lsize iSize, lsize iCount) override
	{
		if (mbFailReads)
		{
			return 0;
		}
		return CMemoryFile::Read(pvBuffer, iSize, iCount);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A read of bytes the backing file has and can't give reads nothing, with writes
// logged or without.
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileReadFails(void)
{
	char				ac[10];
	char				sz[16];
	CTestLogFileMemory	cMemory;
	CLogFile			cLogFile;

	memcpy(ac, "0123456789", 10);
	cMemory.Init(ac, 10);
	cLogFile.Init(&cMemory);
	AssertTrue(cLogFile.Begin());
	AssertTrue(cLogFile.Open(EFM_ReadWrite));

	cMemory.mbFailReads = true;
	AssertLSize(0, cLogFile.Read(sz, 1, 10));
	AssertTrue(cLogFile.Seek(2, EFSO_SET));
	AssertLSize(2, cLogFile.Write("AB", 1, 2));
	AssertTrue(cLogFile.Seek(12, EFSO_SET));
	AssertLSize(2, cLogFile.Write("CD", 1, 2));

	AssertTrue(cLogFile.Seek(0, EFSO_SET));
	AssertLSize(0, cLogFile.Read(sz, 1, 10));	//Under a write.
	AssertLSize(0, cLogFile.Read(sz, 1, 2));	//Away from them.
	AssertLong(0, cLogFile.Tell());

	//These don't need the backing file.
	AssertTrue(cLogFile.Seek(2, EFSO_SET));
	AssertLSize(2, cLogFile.Read(sz, 1, 2));
	AssertTrue(memcmp(sz, "AB", 2) == 0);
	AssertTrue(cLogFile.Seek(10, EFSO_SET));
	AssertLSize(4, cLogFile.Read(sz, 1, 4));
	AssertTrue(memcmp(sz, "\0\0CD", 4) == 0);

	cMemory.mbFailReads = false;
	AssertTrue(cLogFile.Seek(0, EFSO_SET));
	AssertLSize(14, cLogFile.Read(sz, 1, 16));
	AssertTrue(memcmp(sz, "01AB456789\0\0CD", 14) == 0);

	cLogFile.Abort();
	cLogFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a log reads as, one byte at a time and as a whole.
//
//////////////////////////////////////////////////////////////////////////
void AssertLogReads(const char* szExpected, CLogFile* pcLogFile)
{
	char	szData[32];
	lsize	uiLength;
	lsize	i;

	uiLength = strlen(szExpected);
	memset(szData, 0, 32);
	AssertLong((filePos)uiLength, pcLogFile->Size());
	AssertTrue(pcLogFile->Seek(0, EFSO_SET));
	AssertLSize(1, pcLogFile->Read(szData, uiLength, 1));
	AssertString(szExpected, szData);
	for (i = 0; i < uiLength; i++)
	{
		AssertTrue(pcLogFile->Seek((filePos)i, EFSO_SET));
		AssertLSize(1, pcLogFile->Read(szData, 1, 1));
		AssertChar(szExpected[i], szData[0]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The log reads the same before its commands are written to the backing file, with
// only some of them written, and after, and they can be written again.
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileWriteTo(void)
{
	CMemoryFile		cBacking;
	CMemoryFile		cBackup;
	CLogFile		cLogFile;
	char			szData[32];
	int				i;

	cBacking.Init();
	AssertTrue(cBacking.Open(EFM_ReadWrite_Create));
	AssertLSize(1, cBacking.Write("The quick brown fox", 19, 1));
	AssertTrue(cBacking.Close());
	cBackup.Init();
	AssertTrue(cBackup.Open(EFM_ReadWrite_Create));
	AssertLSize(1, cBackup.Write("The quick brown fox", 19, 1));

	cLogFile.Init(&cBacking);
	AssertTrue(cLogFile.Begin());
	AssertFalse(cLogFile.HasChanges());
	AssertTrue(cLogFile.Open(EFM_Read));
	AssertFalse(cLogFile.HasChanges());
	AssertTrue(cLogFile.Close());
	AssertTrue(cLogFile.Open(EFM_ReadWrite));
	AssertFalse(cLogFile.HasChanges());
	AssertTrue(cLogFile.Truncate(10));
	AssertTrue(cLogFile.HasChanges());
	AssertTrue(cLogFile.Seek(4, EFSO_SET));
	AssertLSize(1, cLogFile.Write("slow", 4, 1));
	AssertTrue(cLogFile.Seek(10, EFSO_SET));
	AssertLSize(1, cLogFile.Write("red hen", 7, 1));
	AssertLogReads("The slowk red hen", &cLogFile);

	//As far as another thread may have got.
	AssertTrue(cBacking.Open(EFM_ReadWrite));
	AssertTrue(cBacking.Truncate(10));
	AssertLogReads("The slowk red hen", &cLogFile);
	AssertTrue(cBacking.Seek(4, EFSO_SET));
	AssertLSize(1, cBacking.Write("sl", 2, 1));
	AssertLogReads("The slowk red hen", &cLogFile);

	for (i = 0; i < 2; i++)
	{
		AssertTrue(cBacking.Open(EFM_ReadWrite));
		AssertTrue(cLogFile.WriteTo(&cBacking));
		AssertTrue(cBacking.Open(EFM_ReadWrite));
		AssertLong(17, cBacking.Size());
		AssertLogReads("The slowk red hen", &cLogFile);
	}

	AssertTrue(cLogFile.WriteTo(&cBackup));
	AssertTrue(cBackup.Open(EFM_ReadWrite));
	memset(szData, 0, 32);
	AssertLong(17, cBackup.Size());
	AssertTrue(cBackup.Seek(0, EFSO_SET));
	AssertLSize(1, cBackup.Read(szData, 17, 1));
	AssertString("The slowk red hen", szData);

	cLogFile.Abort();
	cLogFile.Kill();
	cBacking.Close();
	cBacking.Kill();
	cBackup.Close();
	cBackup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A hole reads as zeros when the write that made it was cut off again, before the
// end of the backing file and past it.
//
//////////////////////////////////////////////////////////////////////////
void TestLogFileTruncateHole(void)
{
	CMemoryFile		cBacking;
	CLogFile		cLogFile;
	char			szData[16];

	cBacking.Init();
	AssertTrue(cBacking.Open(EFM_ReadWrite_Create));
	AssertLSize(1, cBacking.Write("0123456789", 10, 1));
	AssertTrue(cBacking.Close());

	cLogFile.Init(&cBacking);
	AssertTrue(cLogFile.Begin());
	AssertTrue(cLogFile.Open(EFM_ReadWrite));
	AssertTrue(cLogFile.Seek(50, EFSO_SET));
	AssertLSize(1, cLogFile.Write("Far", 3, 1));
	AssertTrue(cLogFile.Truncate(14));
	AssertSize(0, cLogFile.GetNumWrites());

	AssertTrue(cLogFile.Seek(6, EFSO_SET));
	memset(szData, 'x', 16);
	AssertLSize(1, cLogFile.Read(szData, 8, 1));
	AssertLong(14, cLogFile.Tell());
	AssertTrue(memcmp(szData, "6789\0\0\0\0xxxxxxxx", 16) == 0);

	AssertTrue(cLogFile.Seek(11, EFSO_SET));
	memset(szData, 'x', 16);
	AssertLSize(1, cLogFile.Read(szData, 3, 1));
	AssertTrue(memcmp(szData, "\0\0\0x", 4) == 0);

	AssertTrue(cLogFile.Seek(12, EFSO_SET));
	AssertLSize(0, cLogFile.Read(szData, 3, 1));

	cLogFile.Abort();
	cLogFile.Kill();
	cBacking.Kill();
}


#define LOG_MODEL_SIZE		3000	//The longest the random files get.
#define LOG_MODEL_MAX_WRITE	300
#ifdef __LIBC65__
#define LOG_MODEL_ROUNDS	6
#else
#define LOG_MODEL_ROUNDS	200
#endif // __LIBC65__
#define LOG_MODEL_STEPS		120


//What a file should hold, as plain bytes: 0 past its length, so that a gap reads as a disk file's does.
struct STestLogModel
{
	uint8	auiData[LOG_MODEL_SIZE];
	int32	iLength;
};


//////////////////////////////////////////////////////////////////////////
//
// One operation at random on the log and on the model.
//
//////////////////////////////////////////////////////////////////////////
static void TestLogFileModelStep(CLogFile* pcLogFile, STestLogModel* psModel, CRandom* pcRandom)
{
	uint8	auiData[LOG_MODEL_SIZE];
	int32	iWhat;
	int32	iPosition;
	int32	iSize;
	int32	i;

	iWhat = pcRandom->Next(0, 99);
	if (iWhat < 60)
	{
		//Mostly short writes near multiples of 16, so that many touch, overlap or lie inside others.
		iPosition = pcRandom->Next(0, (LOG_MODEL_SIZE - LOG_MODEL_MAX_WRITE) / 16 - 1) * 16 + pcRandom->Next(0, 3) / 3;
		iSize = (pcRandom->Next(0, 9) == 0) ? pcRandom->Next(1, LOG_MODEL_MAX_WRITE) : pcRandom->Next(1, 32);
		for (i = 0; i < iSize; i++)
		{
			auiData[i] = (uint8)pcRandom->Next(1, 255);
		}
		AssertTrue(pcLogFile->Seek(iPosition, EFSO_SET));
		AssertLSize(1, pcLogFile->Write(auiData, iSize, 1));
		memcpy(&psModel->auiData[iPosition], auiData, iSize);
		if (iPosition + iSize > psModel->iLength)
		{
			psModel->iLength = iPosition + iSize;
		}
	}
	else if (iWhat < 90)
	{
		if (psModel->iLength > 0)
		{
			iPosition = pcRandom->Next(0, psModel->iLength - 1);
			iSize = pcRandom->Next(1, psModel->iLength - iPosition);
			AssertTrue(pcLogFile->Seek(iPosition, EFSO_SET));
			AssertLSize(1, pcLogFile->Read(auiData, iSize, 1));
			AssertMemory(&psModel->auiData[iPosition], auiData, iSize);
		}
	}
	else if (iWhat < 95)
	{
		iSize = pcRandom->Next(psModel->iLength / 2, LOG_MODEL_SIZE - 1);
		AssertTrue(pcLogFile->Truncate(iSize));
		if (iSize < psModel->iLength)
		{
			memset(&psModel->auiData[iSize], 0, psModel->iLength - iSize);
		}
		psModel->iLength = iSize;
	}
	else
	{
		AssertTrue(pcLogFile->Close());
		if (iWhat == 99)
		{
			AssertTrue(pcLogFile->Open(EFM_Read));
			AssertTrue(pcLogFile->Close());
		}
		AssertTrue(pcLogFile->Open(EFM_ReadWrite));
	}
	AssertLong(psModel->iLength, pcLogFile->Size());
	AssertTrue(pcLogFile->IsValid());
}


//////////////////////////////////////////////////////////////////////////
//
// Writes, reads, truncations and reopens at random read as they do on plain
// memory, and the backing file has the same bytes once they are committed.
//
//////////////////////////////////////////////////////////////////////////
static void TestLogFileModel(uint32 uiSeed)
{
	CLogFile*		pcLogFile;
	CDiskFile*		pcDiskFile;
	CFileUtil		cFileUtil;
	STestLogModel	sModel;
	CRandom			cRandom;
	uint8			auiData[LOG_MODEL_SIZE];
	int32			i;
	int32			iBracket;

	cRandom.Init(uiSeed);
	memset(&sModel, 0, sizeof(sModel));
	cFileUtil.Delete("Output" _FS_ "LogFileModel.dat");
	pcDiskFile = DiskFile("Output" _FS_ "LogFileModel.dat");  //A memory file can't be written past its end.
	pcLogFile = LogFile(pcDiskFile);
	pcLogFile->SetSync(false);

	//Each bracket after the first is over what the one before it left.
	for (iBracket = 0; iBracket < 3; iBracket++)
	{
		AssertTrue(pcLogFile->Begin());
		AssertTrue(pcLogFile->Open(EFM_ReadWrite_Create));
		for (i = 0; i < LOG_MODEL_STEPS; i++)
		{
			TestLogFileModelStep(pcLogFile, &sModel, &cRandom);
		}
		AssertTrue(pcLogFile->Close());
		AssertTrue(pcLogFile->Commit());
		AssertTrue(pcLogFile->End());

		AssertTrue(pcDiskFile->Open(EFM_Read));
		AssertLong(sModel.iLength, pcDiskFile->Size());
		AssertLSize(1, pcDiskFile->Read(auiData, sModel.iLength, 1));
		AssertMemory(sModel.auiData, auiData, sModel.iLength);
		AssertTrue(pcDiskFile->Close());
	}

	pcLogFile->Kill();
	SafeFree(pcLogFile);
	cRandom.Kill();
	AssertTrue(cFileUtil.Delete("Output" _FS_ "LogFileModel.dat"));
}


//A log file whose commands' memory can be told to run out.
class CTestLogFileNoMemory : public CLogFile
{
public:
	CTestFailingAllocator	mcAlloc;

	void Init(CAbstractFile* pcBackingFile)
	{
		CLogFile::Init(pcBackingFile);
		mcAlloc.Init();
		mllcCommands.Kill();
		mllcCommands.Init(&mcAlloc);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A write or a longer length there is no memory for leaves the log as it was,
// whether it touches no write, grows the last or merges some.
//
//////////////////////////////////////////////////////////////////////////
static void TestLogFileNoMemory(void)
{
	CTestLogFileNoMemory	cLogFile;
	CMemoryFile				cMemory;
	STestLogModel			sModel;
	CRandom					cRandom;
	uint8					auiData[LOG_MODEL_SIZE];
	int32					iPosition;
	int32					iSize;
	int32					i;
	int32					j;
	int32					iRefused;
	bool					bTruncate;
	bool					bResult;

	cRandom.Init(77);
	memset(&sModel, 0, sizeof(sModel));
	cMemory.Init();
	cMemory.mbBasicFileMustFree = false;
	cLogFile.Init(&cMemory);
	AssertTrue(cLogFile.Begin());
	AssertTrue(cLogFile.Open(EFM_ReadWrite_Create));

	iRefused = 0;
	for (i = 0; i < 300; i++)
	{
		bTruncate = (i % 20) == 19;
		iPosition = cRandom.Next(0, 80) * 16;
		iSize = cRandom.Next(1, 40);
		if (bTruncate)
		{
			iPosition = 0;
			iSize = sModel.iLength + iSize;
		}
		memset(auiData, 1 + (i % 200), iSize);

		cLogFile.mcAlloc.FailAfter(0);
		AssertTrue(cLogFile.Seek(iPosition, EFSO_SET));
		bResult = bTruncate ? cLogFile.Truncate(iSize) : (cLogFile.Write(auiData, iSize, 1) == 1);
		cLogFile.mcAlloc.FailNever();
		AssertTrue(cLogFile.IsValid());
		if (!bResult)
		{
			iRefused++;
			AssertLong(sModel.iLength, cLogFile.Size());
			for (j = 0; j < sModel.iLength; j += 100)
			{
				AssertTrue(cLogFile.Seek(j, EFSO_SET));
				AssertLSize(1, cLogFile.Read(&auiData[LOG_MODEL_SIZE - 1], 1, 1));
				AssertInt(sModel.auiData[j], auiData[LOG_MODEL_SIZE - 1]);
			}
			AssertTrue(cLogFile.Seek(iPosition, EFSO_SET));
			bResult = bTruncate ? cLogFile.Truncate(iSize) : (cLogFile.Write(auiData, iSize, 1) == 1);
			AssertTrue(bResult);
		}

		if (!bTruncate)
		{
			memcpy(&sModel.auiData[iPosition], auiData, iSize);
		}
		if (iPosition + iSize > sModel.iLength)
		{
			sModel.iLength = iPosition + iSize;
		}
		AssertTrue(cLogFile.IsValid());
		AssertTrue(cLogFile.Seek(0, EFSO_SET));
		AssertLSize(1, cLogFile.Read(auiData, sModel.iLength, 1));
		AssertMemory(sModel.auiData, auiData, sModel.iLength);
	}
	AssertTrue(iRefused > 100);

	cLogFile.Abort();
	cLogFile.Kill();
	AssertInt(0, cLogFile.mcAlloc.miAllocations);
	cMemory.Kill();
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogFile(void)
{
	uint32	i;

	TypeConverterInit();
	DataMemoryInit();
	BeginTests();

	TestLogFileOpen();
	TestLogFileRead();
	TestLogFileWriteMemory();
	TestLogFileExtendLastWrite();
	TestLogFileExtendLastWriteLarge();
	TestLogFileWriteDiskSingle();
	TestLogFileWriteDisk();
	TestLogFileFindHoles();
	TestLogFileCommandsSimple();
	TestLogFileCommandsComplex();
	TestLogFileDelete();
	TestLogFileMultipleReadsAfterOpens();
	TestLogFileTruncateMemory();
	TestLogFileTruncateDisk();
	TestLogFileReplace();
	TestLogFilePrint();
	TestLogFileReadFails();
	TestLogFileTruncateHole();
	TestLogFileWriteTo();
	TestLogFileNoMemory();
	for (i = 0; i < LOG_MODEL_ROUNDS; i++)
	{
		TestLogFileModel(1000 + i);
	}

	TestStatistics();
	DataMemoryKill();
	TypeConverterKill();
}

