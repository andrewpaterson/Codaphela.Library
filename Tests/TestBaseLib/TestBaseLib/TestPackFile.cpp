#include "BaseLib/PackFile.h"
#include "BaseLib/PackFiles.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "TestLib/Assert.h"
#include "TestPackFile.h"
#ifdef REBUILD_TEST_PACK_FILES
#include "BaseLib/PackFilePacker.h"
#endif // REBUILD_TEST_PACK_FILES


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileReadWriteSingleFile(void)
{
	CMemoryFile*	pcMemoryFile;
	CPackFiles		cPackFiles;
	CPackFile*		pcPackFile;
	CFileBasic		cBasic;
	bool			bResult;
	char			c;

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;

	bResult = cPackFiles.Init(pcMemoryFile, PFM_Write);
	AssertTrue(bResult);

	pcPackFile = cPackFiles.WriteOpen("Directory/File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);

	bResult = cBasic.WriteChar('A');
	AssertTrue(bResult);

	bResult = cBasic.Close();
	AssertTrue(bResult);

	cPackFiles.Kill();
	cBasic.Kill();

	cPackFiles.Init(pcMemoryFile, PFM_Read);

	pcPackFile = cPackFiles.ReadOpen("Directory/File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);

	bResult = cBasic.ReadChar(&c);
	AssertTrue(bResult);
	AssertChar('A', c);

	bResult = cBasic.Close();
	AssertTrue(bResult);

	cPackFiles.Kill();
	cBasic.Kill();

	pcMemoryFile->Kill();
	free(pcMemoryFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileReadWriteMultipleFiles(void)
{
	CMemoryFile*	pcMemoryFile;
	CPackFiles		cPackFiles;
	CPackFile*		pcPackFile;
	CPackFile*		pcPackFile1;
	CPackFile*		pcPackFile2;
	CFileBasic		cBasic;
	CFileBasic		cBasic1;
	CFileBasic		cBasic2;
	bool			bResult;
	size			iLen;
	char			sz[20];
	int32			iNumber;

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;

	bResult = cPackFiles.Init(pcMemoryFile, PFM_Write);
	AssertTrue(bResult);

	pcPackFile = cPackFiles.WriteOpen("Directory/File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);

	bResult = cBasic.WriteString("Yeeeaahh!");
	AssertTrue(bResult);

	bResult = cBasic.WriteInt32(1032);
	AssertTrue(bResult);

	bResult = cBasic.WriteInt32(-8);
	AssertTrue(bResult);

	bResult = cBasic.Close();
	AssertTrue(bResult);
	cBasic.Kill();

	pcPackFile = cPackFiles.WriteOpen("Directory/Sub/File2.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);

	bResult = cBasic.WriteString("Aaaahh");
	AssertTrue(bResult);

	bResult = cBasic.WriteInt32(743);
	AssertTrue(bResult);

	bResult = cBasic.WriteInt32(380);
	AssertTrue(bResult);

	bResult = cBasic.Close();
	AssertTrue(bResult);
	cBasic.Kill();

	cPackFiles.Kill();

	cPackFiles.Init(pcMemoryFile, PFM_Read);

	pcPackFile1 = cPackFiles.ReadOpen("Directory/File2.txt");
	AssertNull(pcPackFile1);

	pcPackFile1 = cPackFiles.ReadOpen("Directory/File1.txt");
	AssertNotNull(pcPackFile1);
	cBasic1.Init(pcPackFile1);

	bResult = cBasic1.ReadStringLength(&iLen);
	AssertTrue(bResult);
	AssertSize(10, iLen);

	bResult = cBasic1.ReadStringChars(sz, iLen);
	AssertTrue(bResult);
	AssertString("Yeeeaahh!", sz);

	pcPackFile2 = cPackFiles.ReadOpen("Directory/Sub/File2.txt");
	AssertNotNull(pcPackFile2);
	cBasic2.Init(pcPackFile2);

	bResult = cBasic2.ReadStringLength(&iLen);
	AssertTrue(bResult);
	AssertSize(7, iLen);

	bResult = cBasic2.ReadStringChars(sz, iLen);
	AssertTrue(bResult);
	AssertString("Aaaahh", sz);

	bResult = cBasic1.ReadInt32(&iNumber);
	AssertTrue(bResult);
	AssertInt((int32)1032, iNumber);

	bResult = cBasic2.ReadInt32(&iNumber);
	AssertTrue(bResult);
	AssertInt((int32)743, iNumber);

	cBasic2.Close();

	bResult = cBasic1.ReadInt32(&iNumber);
	AssertTrue(bResult);
	AssertInt((int32)-8, iNumber);

	bResult = cBasic2.ReadInt32(&iNumber);
	AssertFalse(bResult);

	cBasic1.Close();
	cBasic1.Kill();
	cBasic2.Kill();
	cPackFiles.Kill();

	pcMemoryFile->Kill();
	free(pcMemoryFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileAdd(void)
{
	CFileUtil				cFileUtil;
	CChars					szDir;
	CDiskFile*				pcDiskFile;
	bool					bResult;
	CFileNodePackFileNode*	pcNode;
	CPackFiles				cPak;
	CPackFileNode*			pcFile;

	szDir.Init("PackFile" FILE_SEPARATOR "Test.PAK");

	cFileUtil.RemoveDir("PackFile");
	cFileUtil.MakeDir("PackFile");

	pcDiskFile = DiskFile(szDir.Text());

	bResult = cPak.Init(pcDiskFile, PFM_Write);
	AssertTrue(bResult);

	bResult = cPak.AddDirectory("Finder");
	AssertTrue(bResult);

	pcNode = cPak.GetNode("Ants.rar");
	AssertTrue(pcNode->IsFile());
	pcFile = pcNode->File();
	AssertLong(72, pcFile->Size());
	AssertLong(1009, pcFile->FilePos());

	pcNode = cPak.GetNode("Ants.txt");
	AssertTrue(pcNode->IsFile());
	pcFile = pcNode->File();
	AssertLong(0, pcFile->Size());
	AssertLong(0, pcFile->FilePos());

	cPak.Kill();

	cFileUtil.RemoveDir("PackFile");
	cFileUtil.MakeDir("PackFile");

	pcDiskFile = DiskFile(szDir.Text());
	cPak.Init(pcDiskFile, PFM_Write);

	bResult = cPak.AddDirectory("InFile/Giana", "Giana");
	AssertTrue(bResult);

	pcNode = cPak.GetNode("Giana/Brothers.PAK");
	AssertNotNull(pcNode);
	AssertTrue(pcNode->IsFile());

	pcNode = cPak.GetNode("Giana/Sisters.PAK");
	AssertNotNull(pcNode);
	AssertTrue(pcNode->IsFile());

	pcNode = cPak.GetNode("Giana");
	AssertNotNull(pcNode);
	AssertTrue(pcNode->IsDirectory());

	pcNode = cPak.GetNode("Giana/Sisters");
	AssertNotNull(pcNode);
	AssertTrue(pcNode->IsDirectory());

	cPak.Kill();
	szDir.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileIterate(void)
{
	CPackFiles			cPak;
	CDiskFile*			pcDiskFile;
	CPackFileIterator	cIter;
	CChars				sz;

	pcDiskFile = DiskFile("Input/Test.PAK");
	AssertNotNull(pcDiskFile);
	cPak.Init(pcDiskFile, PFM_Read);

	sz.Init(); AssertStringCase("Giana/Sisters/Document.txt", cPak.StartIteration(&cIter)->GetFullName(&sz), false);  sz.Kill();
	sz.Init(); AssertStringCase("Giana/Brothers.PAK", cPak.Iterate(&cIter)->GetFullName(&sz), false);  sz.Kill();
	sz.Init(); AssertStringCase("Giana/Sisters.PAK", cPak.Iterate(&cIter)->GetFullName(&sz), false);  sz.Kill();
	AssertNull(cPak.Iterate(&cIter));
	cPak.StopIteration(&cIter);

	cPak.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileGetFiles(void)
{
#ifdef REBUILD_TEST_PACK_FILES
	PackDirectory("Input/Test.PAK", "InFile/Giana", "Giana");
#endif // REBUILD_TEST_PACK_FILES

	CPackFiles				cPak;
	CDiskFile*				pcDiskFile;
	CChars					sz;
	CArrayPackFileNodePtrs	cArrayFiles;

	pcDiskFile = DiskFile("Input/Test.PAK");
	AssertNotNull(pcDiskFile);
	cPak.Init(pcDiskFile, PFM_Read);
	cArrayFiles.Init();

	cPak.GetFiles(&cArrayFiles);

	AssertSize(3, cArrayFiles.NumElements());

	sz.Init(); AssertStringCase("Giana/Sisters/Document.txt", (*cArrayFiles.Get(0))->GetFullName(&sz), false);  sz.Kill();
	sz.Init(); AssertStringCase("Giana/Brothers.PAK", (*cArrayFiles.Get(1))->GetFullName(&sz), false);  sz.Kill();
	sz.Init(); AssertStringCase("Giana/Sisters.PAK", (*cArrayFiles.Get(2))->GetFullName(&sz), false);  sz.Kill();

	cArrayFiles.Kill();
	cPak.Kill();
}


//A file in memory whose writes can be told to fail, and that says whether it was still open when it was killed.
class CTestPackFileMemory : public CMemoryFile
{
public:
	bool	mbFailWrites;
	bool	mbFailFlushes;
	bool	mbOpenAtKill;
	int		miWritesLeft;	//How many more writes work; -1 for all of them.

	void Init(void* pvInitialMem, lsize iInitialLength)
	{
		CMemoryFile::Init(pvInitialMem, iInitialLength);
		InitTest();
	}

	void Init(void)
	{
		CMemoryFile::Init();
		InitTest();
	}

	void InitTest(void)
	{
		mbBasicFileMustFree = false;
		mbFailWrites = false;
		mbFailFlushes = false;
		mbOpenAtKill = false;
		miWritesLeft = -1;
	}

	void Kill(void) override
	{
		mbOpenAtKill = IsOpen();
		CMemoryFile::Kill();
	}

	lsize Write(const void* pvBuffer, lsize iSize, lsize iCount) override
	{
		if ((mbFailWrites) || (miWritesLeft == 0))
		{
			return 0;
		}
		if (miWritesLeft > 0)
		{
			miWritesLeft--;
		}
		return CMemoryFile::Write(pvBuffer, iSize, iCount);
	}

	bool Flush(void) override
	{
		return !mbFailFlushes;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A pack whose Init fails has closed its file and holds nothing: Kill
// after it does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileInitFails(void)
{
	CTestPackFileMemory	cFile;
	CPackFiles			cPackFiles;
	char				szJunk[] = "This isn't a pack file, and is longer than a pack file's header is.";
	SLogConfig			sLogConfig;

	sLogConfig = gcLogger.SetSilent();

	cFile.Init(szJunk, sizeof(szJunk));
	AssertFalse(cPackFiles.Init(&cFile, PFM_Read));
	AssertFalse(cFile.IsOpen());
	AssertFalse(cPackFiles.IsReadMode());
	AssertFalse(cPackFiles.Close());
	cPackFiles.Kill();
	cFile.Kill();

	//Opened for writing, the file has bytes already, which aren't a header.  Nothing is written to it.
	cFile.Init(szJunk, sizeof(szJunk));
	AssertFalse(cPackFiles.Init(&cFile, PFM_Write));
	AssertFalse(cFile.IsOpen());
	AssertFalse(cPackFiles.IsWriteMode());
	AssertNull(cPackFiles.WriteOpen("File.txt"));
	cPackFiles.Kill();
	AssertString("This isn't a pack file, and is longer than a pack file's header is.", szJunk);
	cFile.Kill();

	//The header can't be written.
	cFile.Init();
	cFile.mbFailWrites = true;
	AssertFalse(cPackFiles.Init(&cFile, PFM_Write));
	AssertFalse(cFile.IsOpen());
	cPackFiles.Kill();
	cFile.Kill();

	gcLogger.SetConfig(&sLogConfig);
}


//////////////////////////////////////////////////////////////////////////
//
// Close says whether the names were written; Kill after it writes nothing
// more.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileClose(void)
{
	CTestPackFileMemory	cFile;
	CPackFiles			cPackFiles;
	CPackFile*			pcPackFile;
	CFileBasic			cBasic;
	lsize				uiSize;
	char				c;

	cFile.Init();
	AssertTrue(cPackFiles.Init(&cFile, PFM_Write));
	pcPackFile = cPackFiles.WriteOpen("File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);
	AssertTrue(cBasic.WriteChar('A'));
	AssertTrue(cBasic.Close());
	cBasic.Kill();
	AssertTrue(cPackFiles.Close());
	AssertFalse(cFile.IsOpen());
	AssertFalse(cPackFiles.IsWriteMode());
	AssertNull(cPackFiles.WriteOpen("File2.txt"));
	uiSize = cFile.GetBufferSize();
	AssertFalse(cPackFiles.Close());
	cPackFiles.Kill();
	AssertLSize(uiSize, cFile.GetBufferSize());

	AssertTrue(cPackFiles.Init(&cFile, PFM_Read));
	pcPackFile = cPackFiles.ReadOpen("File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);
	AssertTrue(cBasic.ReadChar(&c));
	AssertChar('A', c);
	AssertTrue(cBasic.Close());
	cBasic.Kill();
	AssertTrue(cPackFiles.Close());
	cPackFiles.Kill();
	cFile.Kill();

	//The names can't be written: Close says so, and still closes the file.
	cFile.Init();
	AssertTrue(cPackFiles.Init(&cFile, PFM_Write));
	pcPackFile = cPackFiles.WriteOpen("File1.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);
	AssertTrue(cBasic.WriteChar('A'));
	AssertTrue(cBasic.Close());
	cBasic.Kill();
	cFile.mbFailWrites = true;
	AssertFalse(cPackFiles.Close());
	AssertFalse(cFile.IsOpen());
	cPackFiles.Kill();
	cFile.Kill();
	AssertFalse(cFile.mbOpenAtKill);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void WritePackFileString(CPackFiles* pcPackFiles, const char* szName, const char* szText)
{
	CFileBasic	cBasic;
	CPackFile*	pcPackFile;

	pcPackFile = pcPackFiles->WriteOpen(szName);
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);
	AssertTrue(cBasic.WriteString(szText));
	AssertTrue(cBasic.Close());
	cBasic.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertPackFileString(CPackFiles* pcPackFiles, const char* szName, const char* szExpected)
{
	CFileBasic	cBasic;
	CPackFile*	pcPackFile;
	char		sz[64];

	pcPackFile = pcPackFiles->ReadOpen(szName);
	AssertNotNull(pcPackFile);
	if (pcPackFile != NULL)
	{
		cBasic.Init(pcPackFile);
		AssertTrue(cBasic.ReadString(sz, 64));
		AssertString(szExpected, sz);
		cBasic.Close();
		cBasic.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pack opened again for writing keeps the files it has, however many times it is
// added to, and one that nothing is added to is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileAddToExisting(void)
{
	CFileUtil	cFileUtil;
	CPackFiles	cPack;
	char		szPack[] = "PackFile" _FS_ "Existing.PAK";

	cFileUtil.RemoveDir("PackFile");
	cFileUtil.MakeDir("PackFile");

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	WritePackFileString(&cPack, "Directory/One.txt", "The first of them");
	WritePackFileString(&cPack, "Two.txt", "Second");
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	WritePackFileString(&cPack, "Directory/Three.txt", "A third, added to the pack");
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	WritePackFileString(&cPack, "Four.txt", "The last");
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Read));
	AssertPackFileString(&cPack, "Directory/One.txt", "The first of them");
	AssertPackFileString(&cPack, "Two.txt", "Second");
	AssertPackFileString(&cPack, "Directory/Three.txt", "A third, added to the pack");
	AssertPackFileString(&cPack, "Four.txt", "The last");
	AssertTrue(cPack.Close());
	cPack.Kill();
	cFileUtil.RemoveDir("PackFile");
}


//////////////////////////////////////////////////////////////////////////
//
// A file closed can be read again, and one still open keeps its place when another closes.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileReadAgain(void)
{
	CMemoryFile*	pcMemoryFile;
	CPackFiles		cPackFiles;
	CPackFile*		pcFirst;
	CPackFile*		pcSecond;
	char			sz[10];
	int				i;

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;
	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Write));
	pcFirst = cPackFiles.WriteOpen("First.txt");
	AssertLSize(6, pcFirst->Write("abcdef", 1, 6));
	AssertTrue(pcFirst->Close());
	pcFirst->Kill();
	free(pcFirst);
	pcSecond = cPackFiles.WriteOpen("Second.txt");
	AssertLSize(6, pcSecond->Write("uvwxyz", 1, 6));
	AssertTrue(pcSecond->Close());
	pcSecond->Kill();
	free(pcSecond);
	cPackFiles.Kill();

	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Read));
	for (i = 0; i < 2; i++)
	{
		pcFirst = cPackFiles.ReadOpen("First.txt");
		AssertNotNull(pcFirst);
		AssertNull(cPackFiles.ReadOpen("First.txt"));
		AssertLSize(2, pcFirst->Read(sz, 1, 2));
		AssertMemory("ab", sz, 2);

		pcSecond = cPackFiles.ReadOpen("Second.txt");
		AssertLSize(3, pcSecond->Read(sz, 1, 3));
		AssertMemory("uvw", sz, 3);
		AssertLSize(2, pcFirst->Read(sz, 1, 2));
		AssertMemory("cd", sz, 2);

		AssertTrue(pcSecond->Close());
		pcSecond->Kill();
		free(pcSecond);
		AssertLSize(2, pcFirst->Read(sz, 1, 2));
		AssertMemory("ef", sz, 2);

		//Its end is a place in it, as a disk file's is.
		AssertTrue(pcFirst->Seek(-2, EFSO_END));
		AssertLSize(1, pcFirst->Read(sz, 1, 1));
		AssertChar('e', sz[0]);
		AssertTrue(pcFirst->Seek(0, EFSO_END));
		AssertLong(6, pcFirst->Tell());
		AssertLSize(0, pcFirst->Read(sz, 1, 1));
		AssertTrue(pcFirst->Close());
		pcFirst->Kill();
		free(pcFirst);
	}

	//One that isn't opened through the pack is read from its start to its end, and no further.
	pcSecond = PackFile(&cPackFiles, cPackFiles.GetNode("First.txt")->File());
	AssertTrue(pcSecond->Open(EFM_Read));
	AssertLSize(6, pcSecond->Read(sz, 1, 10));
	AssertMemory("abcdef", sz, 6);
	AssertLong(6, pcSecond->Tell());
	AssertTrue(pcSecond->Close());
	pcSecond->Kill();
	free(pcSecond);
	cPackFiles.Kill();

	pcMemoryFile->Kill();
	free(pcMemoryFile);
}


//////////////////////////////////////////////////////////////////////////
//
// A pack made by someone else can hold a path that leaves the folder it is
// unpacked to.  Such a file isn't written, and the others are.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileUnpackOutside(void)
{
	CMemoryFile*	pcMemoryFile;
	CPackFiles		cPackFiles;
	CPackFile*		pcPackFile;
	CFileUtil		cFileUtil;
	const char*		aszNames[5] = { "../Escaped.txt", "Sub/../../Escaped.txt", "..\\Escaped.txt", "Good.txt", "Sub/..Good.txt" };
	SLogConfig		sLogConfig;
	size			i;

	cFileUtil.RemoveDir("Output" _FS_ "PackOutside");
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "PackOutside" _FS_ "In", false));

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;
	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Write));
	for (i = 0; i < 5; i++)
	{
		pcPackFile = cPackFiles.WriteOpen(aszNames[i]);
		AssertNotNull(pcPackFile);
		AssertLSize(3, pcPackFile->Write("abc", 1, 3));
		AssertTrue(pcPackFile->Close());
		pcPackFile->Kill();
		free(pcPackFile);
	}
	cPackFiles.Kill();

	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Read));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cPackFiles.Unpack("Output" _FS_ "PackOutside" _FS_ "In"));
	gcLogger.SetConfig(&sLogConfig);
	cPackFiles.Kill();

	AssertFalse(cFileUtil.Exists("Output" _FS_ "PackOutside" _FS_ "Escaped.txt"));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "PackOutside" _FS_ "In" _FS_ "Escaped.txt"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "PackOutside" _FS_ "In" _FS_ "Good.txt"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "PackOutside" _FS_ "In" _FS_ "Sub" _FS_ "..Good.txt"));

	pcMemoryFile->Kill();
	free(pcMemoryFile);
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "PackOutside"));
}


//////////////////////////////////////////////////////////////////////////
//
// A pack of no files can be added to.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileAddToEmpty(void)
{
	CFileUtil	cFileUtil;
	CPackFiles	cPack;
	char		szPack[] = "PackFile" _FS_ "Empty.PAK";

	cFileUtil.RemoveDir("PackFile");
	cFileUtil.MakeDir("PackFile");

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Write));
	WritePackFileString(&cPack, "One.txt", "The first of them");
	AssertTrue(cPack.Close());
	cPack.Kill();

	AssertTrue(cPack.Init(DiskFile(szPack), PFM_Read));
	AssertPackFileString(&cPack, "One.txt", "The first of them");
	AssertTrue(cPack.Close());
	cPack.Kill();
	cFileUtil.RemoveDir("PackFile");
}


//////////////////////////////////////////////////////////////////////////
//
// Adding to a pack can stop at any write and the files it had can still be read.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileAddingStops(void)
{
	CTestPackFileMemory	cFirst;
	CTestPackFileMemory	cMemory;
	CPackFiles			cPack;
	CPackFile*			pcPackFile;
	CFileBasic			cBasic;
	int					i;
	bool				bAdded;

	cFirst.Init();
	AssertTrue(cPack.Init(&cFirst, PFM_Write));
	WritePackFileString(&cPack, "One.txt", "The first of them");
	AssertTrue(cPack.Close());
	cPack.Kill();

	bAdded = false;
	for (i = 0; (i < 100) && !bAdded; i++)
	{
		cMemory.Init(cFirst.GetBufferPointer(), cFirst.GetBufferSize());
		cMemory.miWritesLeft = i;
		if (cPack.Init(&cMemory, PFM_Write))
		{
			pcPackFile = cPack.WriteOpen("Two.txt");
			AssertNotNull(pcPackFile);
			cBasic.Init(pcPackFile);
			cBasic.WriteString("Second");
			cBasic.Close();
			cBasic.Kill();
			bAdded = cPack.Close();
		}
		cPack.Kill();

		cMemory.miWritesLeft = -1;
		AssertTrue(cPack.Init(&cMemory, PFM_Read));
		AssertPackFileString(&cPack, "One.txt", "The first of them");
		if (bAdded)
		{
			AssertPackFileString(&cPack, "Two.txt", "Second");
		}
		AssertTrue(cPack.Close());
		cPack.Kill();
		cMemory.CMemoryFile::Kill();
	}
	AssertTrue(bAdded);
	AssertTrue(i > 4);
	cFirst.CMemoryFile::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A flush that fails as a pack is written is reported.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileFlushFails(void)
{
	CTestPackFileMemory	cMemory;
	CPackFiles			cPack;
	CPackFile*			pcPackFile;
	CFileBasic			cBasic;

	cMemory.Init();
	AssertTrue(cPack.Init(&cMemory, PFM_Write));
	pcPackFile = cPack.WriteOpen("One.txt");
	AssertNotNull(pcPackFile);
	cBasic.Init(pcPackFile);
	AssertTrue(cBasic.WriteString("The first of them"));
	cMemory.mbFailFlushes = true;
	AssertFalse(cBasic.Flush());
	AssertFalse(cBasic.Close());
	cBasic.Kill();
	AssertFalse(cPack.Close());
	cPack.Kill();
	cMemory.CMemoryFile::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pack file made without the helper isn't to be freed.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileInit(void)
{
	CPackFile	cFile;

	cFile.mbBasicFileMustFree = true;
	cFile.Init(NULL, NULL);
	AssertFalse(cFile.mbBasicFileMustFree);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pack unpacks its folders within folders, into a folder that isn't there.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileUnpackDirectories(void)
{
	CMemoryFile*	pcMemoryFile;
	CPackFiles		cPackFiles;
	CFileUtil		cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "PackDirectories");

	pcMemoryFile = MemoryFile();
	pcMemoryFile->mbBasicFileMustFree = false;
	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Write));
	WritePackFileString(&cPackFiles, "Sub/Deep/X.txt", "x");
	WritePackFileString(&cPackFiles, "Sub/Y.txt", "y");
	WritePackFileString(&cPackFiles, "Z.txt", "z");
	cPackFiles.Kill();

	AssertTrue(cPackFiles.Init(pcMemoryFile, PFM_Read));
	AssertTrue(cPackFiles.Unpack("Output" _FS_ "PackDirectories" _FS_ "In"));
	AssertTrue(cPackFiles.Unpack("Output" _FS_ "PackDirectories" _FS_ "In"));
	cPackFiles.Kill();

	AssertLong(6, cFileUtil.Size("Output" _FS_ "PackDirectories" _FS_ "In" _FS_ "Sub" _FS_ "Deep" _FS_ "X.txt"));
	AssertLong(6, cFileUtil.Size("Output" _FS_ "PackDirectories" _FS_ "In" _FS_ "Sub" _FS_ "Y.txt"));
	AssertLong(6, cFileUtil.Size("Output" _FS_ "PackDirectories" _FS_ "In" _FS_ "Z.txt"));

	pcMemoryFile->Kill();
	free(pcMemoryFile);
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "PackDirectories"));
}


//A file in memory that counts how many times it is killed.
class CTestPackFileKilled : public CMemoryFile
{
protected:
	int*	mpiKills;

public:
	void Init(int* piKills, bool bMustFree)
	{
		CMemoryFile::Init();
		mbBasicFileMustFree = bMustFree;
		mpiKills = piKills;
	}

	void Kill(void) override
	{
		(*mpiKills)++;
		CMemoryFile::Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// AddFile kills the file it is given, and frees it if it is marked for that, when it refuses the path too.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileAddFileRefused(void)
{
	CMemoryFile				cMemory;
	CPackFiles				cPackFiles;
	CTestPackFileKilled*	pcFile;
	char					szName[] = "File.txt";
	int						iKills;

	iKills = 0;
	cMemory.Init();
	AssertTrue(cPackFiles.Init(&cMemory, PFM_Write));
	pcFile = NewMalloc<CTestPackFileKilled>();
	pcFile->Init(&iKills, true);
	AssertTrue(cPackFiles.AddFile(pcFile, szName));
	AssertInt(1, iKills);

	pcFile = NewMalloc<CTestPackFileKilled>();
	pcFile->Init(&iKills, true);
	AssertFalse(cPackFiles.AddFile(pcFile, szName));
	AssertInt(2, iKills);

	//One that isn't to be freed is left to its owner.
	pcFile = NewMalloc<CTestPackFileKilled>();
	pcFile->Init(&iKills, false);
	AssertFalse(cPackFiles.AddFile(pcFile, szName));
	AssertInt(2, iKills);
	SafeKill(pcFile);
	cPackFiles.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file being written is at its start until its first byte.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileTellBeforeWrite(void)
{
	CPackFiles	cPackFiles;
	CPackFile*	pcFile;
	CFileBasic	cBasic;
	int			i;

	AssertTrue(cPackFiles.Init(MemoryFile(), PFM_Write));
	for (i = 0; i < 2; i++)
	{
		pcFile = cPackFiles.WriteOpen((i == 0) ? "First.txt" : "Second.txt");
		AssertNotNull(pcFile);
		cBasic.Init(pcFile);
		AssertLong(0, pcFile->Tell());
		AssertTrue(cBasic.WriteInt(5));
		AssertLong(4, pcFile->Tell());
		AssertTrue(cBasic.Close());
		cBasic.Kill();
	}
	cPackFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adding a path says whether the node it gives is a new one, so that a
// file which is there already isn't written over.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFileNamesAdded(void)
{
	CFilenamesPackFileNode	cNames;
	CFileNodePackFileNode*	pcFile;
	bool					bAdded;

	cNames.Init();
	pcFile = cNames.AddFile("Directory/File", &bAdded);
	AssertNotNull(pcFile);
	AssertTrue(bAdded);
	AssertTrue(pcFile->IsFile());

	AssertPointer(pcFile, cNames.AddFile("Directory/File", &bAdded));
	AssertFalse(bAdded);
	AssertPointer(pcFile, cNames.AddFile("Directory/File"));
	AssertPointer(pcFile, cNames.GetNode("Directory/File"));

	AssertPointer(pcFile->GetParent(), cNames.AddFile("Directory", &bAdded));
	AssertFalse(bAdded);

	AssertNull(cNames.AddFile("Directory/File/Below", &bAdded));
	AssertFalse(bAdded);
	AssertNull(cNames.GetNode("Directory/File/Below"));
	AssertNull(cNames.GetNode("Other/File"));
	cNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFile(void)
{
	BeginTests();
	MemoryInit();

	TestPackFileReadWriteSingleFile();
	TestPackFileReadWriteMultipleFiles();

	TestPackFileAdd();
	TestPackFileGetFiles();
	TestPackFileIterate();
	TestPackFileInitFails();
	TestPackFileClose();
	TestPackFileAddToExisting();
	TestPackFileAddToEmpty();
	TestPackFileAddingStops();
	TestPackFileFlushFails();
	TestPackFileReadAgain();
	TestPackFileUnpackOutside();
	TestPackFileInit();
	TestPackFileUnpackDirectories();
	TestPackFileAddFileRefused();
	TestPackFileTellBeforeWrite();
	TestPackFileNamesAdded();

	MemoryKill();
	TestStatistics();
}

