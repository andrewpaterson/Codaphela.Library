#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Logger.h"
#include "CodabaseFormat.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//The stores the tests read: what WriteCodabaseFormat wrote in a 64 bit build and in a 32 bit one, before every build
//wrote the same files.
#define CODABASE_FORMAT_INPUT_64	"Input" _FS_ "Codabase64"
#define CODABASE_FORMAT_INPUT_OLD	"Input" _FS_ "Codabase64Old"
#define CODABASE_FORMAT_INPUT_32	"Input" _FS_ "Codabase32"
#define CODABASE_FORMAT_OUTPUT		"Output" _FS_ "CodabaseFormat"

//An entry of a list file, and where its fields are in it.
#define FORMAT_ENTRY_SIZE			24
#define FORMAT_ENTRY_INDEX			0
#define FORMAT_ENTRY_FIRST_EMPTY	4
#define FORMAT_ENTRY_DATA_SIZE		8
#define FORMAT_ENTRY_DATA_SIZE_HIGH	12
#define FORMAT_ENTRY_NUMBER			16
#define FORMAT_ENTRY_NUM_EMPTIES	20
#define FORMAT_MAX_LIST				(16 * FORMAT_ENTRY_SIZE)


//////////////////////////////////////////////////////////////////////////
//
// The files under szDirectory, sorted, but its lock file, which holds
// nothing and is there once a Codabase has started on it.
//
//////////////////////////////////////////////////////////////////////////
static void FindFormatFiles(const char* szDirectory, CArrayChars* paszFiles)
{
	CFileUtil	cFileUtil;
	size		i;

	paszFiles->Init();
	cFileUtil.FindAllFiles(szDirectory, paszFiles, true);
	paszFiles->BubbleSort();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		if (paszFiles->Get(i)->EndsWith(CODABASE_LOCK_FILE))
		{
			paszFiles->Remove(i);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That the two directories have files of the same names and bytes.
//
//////////////////////////////////////////////////////////////////////////
static void AssertFormatStoresSame(const char* szExpected, const char* szActual)
{
	CArrayChars		aszExpected;
	CArrayChars		aszActual;
	size			i;
	const char*		szExpectedFile;
	const char*		szActualFile;

	FindFormatFiles(szExpected, &aszExpected);
	FindFormatFiles(szActual, &aszActual);
	AssertTrue(aszExpected.NumElements() > 0);
	AssertSize(aszExpected.NumElements(), aszActual.NumElements());
	if (aszExpected.NumElements() == aszActual.NumElements())
	{
		for (i = 0; i < aszExpected.NumElements(); i++)
		{
			szExpectedFile = strstr(aszExpected.GetText(i), szExpected) + StrLen(szExpected);
			szActualFile = strstr(aszActual.GetText(i), szActual) + StrLen(szActual);
			AssertString(szExpectedFile, szActualFile);
			AssertFile(aszExpected.GetText(i), aszActual.GetText(i));
		}
	}
	aszActual.Kill();
	aszExpected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CopyFormatStore(const char* szSource, const char* szDest)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(szDest);
	AssertTrue(cFileUtil.CopyDir(szSource, szDest));
}


//////////////////////////////////////////////////////////////////////////
//
// Every build writes the files the 64 bit one always did.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatWritten(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Written";

	cFileUtil.RemoveDir(szDirectory);
	AssertInt(0, WriteCodabaseFormat(szDirectory));
	AssertFormatStoresSame(CODABASE_FORMAT_INPUT_64, szDirectory);
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Every build reads them, and reading leaves them as they were.  It does
// those of a store from before emptied records were used again.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatRead(const char* szInput)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcCodabase;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Read";

	CopyFormatStore(szInput, szDirectory);
	pcCodabase = OpenCodabaseFormat(szDirectory, false, IWT_No);
	AssertNotNull(pcCodabase);
	if (pcCodabase != NULL)
	{
		AssertInt(0, CheckCodabaseFormat(pcCodabase));
		SafeKill(pcCodabase);
	}
	AssertFormatStoresSame(szInput, szDirectory);
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A 64 bit build's store takes changes, and holds them when it is opened
// again.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatChanged(const char* szInput, bool bSmallCaches, EIndexWriteThrough eWriteThrough)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcCodabase;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Changed";

	CopyFormatStore(szInput, szDirectory);
	AssertInt(0, ChangeCodabaseFormat(szDirectory, bSmallCaches, eWriteThrough));
	pcCodabase = OpenCodabaseFormat(szDirectory, bSmallCaches, eWriteThrough);
	AssertNotNull(pcCodabase);
	if (pcCodabase != NULL)
	{
		AssertInt(0, CheckCodabaseFormatChanged(pcCodabase));
		SafeKill(pcCodabase);
	}
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a whole list file, or writes one over it.
//
//////////////////////////////////////////////////////////////////////////
static size ReadFormatList(const char* szFilename, uint8* puiList)
{
	CFileBasic	cFile;
	size		uiSize;

	memset(puiList, 0, FORMAT_MAX_LIST);
	cFile.Init(DiskFile(szFilename));
	AssertTrue(cFile.Open(EFM_Read));
	uiSize = (size)cFile.Size();
	AssertTrue(uiSize <= FORMAT_MAX_LIST);
	AssertTrue(cFile.ReadData(puiList, uiSize));
	cFile.Close();
	cFile.Kill();
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void WriteFormatList(const char* szFilename, const uint8* puiList, size uiSize)
{
	CFileBasic	cFile;

	cFile.Init(DiskFile(szFilename));
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertTrue(cFile.WriteData((void*)puiList, uiSize));
	cFile.Close();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// That the store in szDirectory doesn't start, which is logged as an
// error, and that its files are left as they were.
//
//////////////////////////////////////////////////////////////////////////
static void AssertFormatRefused(const char* szDirectory)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcCodabase;
	CMemoryFile	cLog;
	SLogConfig	sLogConfig;
	CChars		szLog;
	char		szBefore[] = CODABASE_FORMAT_OUTPUT _FS_ "Before";

	CopyFormatStore(szDirectory, szBefore);

	cLog.Init();
	sLogConfig = gcLogger.SetSilent();
	gcLogger.AddOutput(&cLog);
	pcCodabase = OpenCodabaseFormat(szDirectory, false, IWT_No);
	gcLogger.RemoveOutput(&cLog);
	gcLogger.SetConfig(&sLogConfig);

	AssertNull(pcCodabase);
	szLog.Init();
	if (cLog.GetBufferSize() > 0)
	{
		szLog.Append((char*)cLog.GetBufferPointer(), (size)cLog.GetBufferSize());
	}
	AssertTrue(szLog.Contains("ERROR"));
	AssertTrue(szLog.Contains("CCodabase::Start"));
	szLog.Kill();
	cLog.Kill();
	if (pcCodabase != NULL)
	{
		SafeKill(pcCodabase);
	}

	AssertFormatStoresSame(szBefore, szDirectory);
	AssertTrue(cFileUtil.RemoveDir(szBefore));
}


//////////////////////////////////////////////////////////////////////////
//
// A store a 32 bit build wrote before is refused: its lists' entries were
// 12 bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatOld32(void)
{
	CFileUtil	cFileUtil;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Old32";

	CopyFormatStore(CODABASE_FORMAT_INPUT_32, szDirectory);
	AssertFormatRefused(szDirectory);
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// The 64 bit build's store with uiSize bytes for one of its list files, in
// the primary directory and the backup, is refused.
//
//////////////////////////////////////////////////////////////////////////
static void AssertFormatListRefused(const char* szList, const uint8* puiList, size uiSize)
{
	CFileUtil	cFileUtil;
	CChars		szFilename;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Refused";
	size		uiSeparator;

	CopyFormatStore(CODABASE_FORMAT_INPUT_64, szDirectory);
	szFilename.Init(szDirectory);
	szFilename.Append(_FS_ "Primary" _FS_);
	szFilename.Append(szList);
	WriteFormatList(szFilename.Text(), puiList, uiSize);
	szFilename.Kill();

	szFilename.Init(szList);
	uiSeparator = szFilename.FindFromEnd(_FS_);
	szFilename.Insert(uiSeparator + 1, "_");
	szFilename.Insert(0, CODABASE_FORMAT_OUTPUT _FS_ "Refused" _FS_ "Backup" _FS_);
	WriteFormatList(szFilename.Text(), puiList, uiSize);
	szFilename.Kill();

	AssertFormatRefused(szDirectory);
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SetFormatField(uint8* puiList, size uiEntry, size uiField, uint32 uiValue)
{
	memcpy(&puiList[uiEntry * FORMAT_ENTRY_SIZE + uiField], &uiValue, sizeof(uint32));
}


//////////////////////////////////////////////////////////////////////////
//
// A list that isn't a whole number of entries, one of rubbish, and one
// with a single value that can't be right, are each refused.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatListRefused(const char* szList)
{
	CChars	szFilename;
	uint8	auiGood[FORMAT_MAX_LIST];
	uint8	auiBad[FORMAT_MAX_LIST];
	size	uiSize;
	size	i;

	szFilename.Init(CODABASE_FORMAT_INPUT_64 _FS_ "Primary" _FS_);
	szFilename.Append(szList);
	uiSize = ReadFormatList(szFilename.Text(), auiGood);
	szFilename.Kill();
	AssertTrue(uiSize >= 2 * FORMAT_ENTRY_SIZE);
	AssertSize(0, uiSize % FORMAT_ENTRY_SIZE);

	AssertFormatListRefused(szList, auiGood, uiSize - 5);
	AssertFormatListRefused(szList, auiGood, uiSize - FORMAT_ENTRY_SIZE / 2);
	for (i = 0; i < uiSize; i++)
	{
		auiBad[i] = (uint8)(i * 37 + 11);
	}
	AssertFormatListRefused(szList, auiBad, uiSize);

	//Its place isn't where it is.
	memcpy(auiBad, auiGood, uiSize);
	SetFormatField(auiBad, 1, FORMAT_ENTRY_INDEX, 7);
	AssertFormatListRefused(szList, auiBad, uiSize);

	//Records of no size.
	memcpy(auiBad, auiGood, uiSize);
	SetFormatField(auiBad, 0, FORMAT_ENTRY_DATA_SIZE, 0);
	AssertFormatListRefused(szList, auiBad, uiSize);

	//A size of more than 32 bits, which mustn't be read as its low half.
	memcpy(auiBad, auiGood, uiSize);
	SetFormatField(auiBad, 0, FORMAT_ENTRY_DATA_SIZE_HIGH, 1);
	AssertFormatListRefused(szList, auiBad, uiSize);

	//The second file of its size, with no first.
	memcpy(auiBad, auiGood, uiSize);
	SetFormatField(auiBad, 0, FORMAT_ENTRY_NUMBER, 1);
	AssertFormatListRefused(szList, auiBad, uiSize);

	//The same file twice.
	memcpy(auiBad, auiGood, uiSize);
	memcpy(&auiBad[FORMAT_ENTRY_SIZE], auiBad, FORMAT_ENTRY_SIZE);
	SetFormatField(auiBad, 1, FORMAT_ENTRY_INDEX, 1);
	AssertFormatListRefused(szList, auiBad, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Emptied records that can't be right, as an old store's list may have where
// they are now, are left alone: the store opens and takes changes.
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormatEmpties(uint32 uiFirstEmpty, uint32 uiNumEmpties)
{
	CFileUtil	cFileUtil;
	CCodabase*	pcCodabase;
	SLogConfig	sLogConfig;
	uint8		auiList[FORMAT_MAX_LIST];
	size		uiSize;
	size		i;
	char		szDirectory[] = CODABASE_FORMAT_OUTPUT _FS_ "Empties";
	char		szPrimary[] = CODABASE_FORMAT_OUTPUT _FS_ "Empties" _FS_ "Primary" _FS_ "Index" _FS_ "Files.IDX";
	char		szBackup[] = CODABASE_FORMAT_OUTPUT _FS_ "Empties" _FS_ "Backup" _FS_ "Index" _FS_ "_Files.IDX";

	CopyFormatStore(CODABASE_FORMAT_INPUT_OLD, szDirectory);
	uiSize = ReadFormatList(szPrimary, auiList);
	for (i = 0; i < uiSize / FORMAT_ENTRY_SIZE; i++)
	{
		SetFormatField(auiList, i, FORMAT_ENTRY_FIRST_EMPTY, uiFirstEmpty);
		SetFormatField(auiList, i, FORMAT_ENTRY_NUM_EMPTIES, uiNumEmpties);
	}
	WriteFormatList(szPrimary, auiList, uiSize);
	WriteFormatList(szBackup, auiList, uiSize);

	sLogConfig = gcLogger.SetSilent();
	pcCodabase = OpenCodabaseFormat(szDirectory, false, IWT_No);
	AssertNotNull(pcCodabase);
	if (pcCodabase != NULL)
	{
		AssertInt(0, CheckCodabaseFormat(pcCodabase));
		SafeKill(pcCodabase);
	}
	AssertInt(0, ChangeCodabaseFormat(szDirectory, false, IWT_No));
	gcLogger.SetConfig(&sLogConfig);

	pcCodabase = OpenCodabaseFormat(szDirectory, false, IWT_No);
	AssertNotNull(pcCodabase);
	if (pcCodabase != NULL)
	{
		AssertInt(0, CheckCodabaseFormatChanged(pcCodabase));
		SafeKill(pcCodabase);
	}
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodabaseFormat(void)
{
	MemoryInit();
	DataMemoryInit();
	BeginTests();

	TestCodabaseFormatWritten();
	TestCodabaseFormatRead(CODABASE_FORMAT_INPUT_64);
	TestCodabaseFormatRead(CODABASE_FORMAT_INPUT_OLD);
	TestCodabaseFormatChanged(CODABASE_FORMAT_INPUT_64, false, IWT_No);
	TestCodabaseFormatChanged(CODABASE_FORMAT_INPUT_64, true, IWT_No);
	TestCodabaseFormatChanged(CODABASE_FORMAT_INPUT_64, true, IWT_Yes);
	TestCodabaseFormatChanged(CODABASE_FORMAT_INPUT_OLD, false, IWT_No);
	TestCodabaseFormatChanged(CODABASE_FORMAT_INPUT_OLD, true, IWT_No);
	TestCodabaseFormatOld32();
	TestCodabaseFormatListRefused("Index" _FS_ "Files.IDX");
	TestCodabaseFormatListRefused("Index" _FS_ "Index.IDX");
	TestCodabaseFormatListRefused("Names" _FS_ "Index.IDX");
	TestCodabaseFormatEmpties(0xBAADF00D, 0xDEADBEEF);
	TestCodabaseFormatEmpties(1, 1);
	TestCodabaseFormatEmpties(0, 1);
	TestCodabaseFormatEmpties(1, 0);

	TestStatistics();
	DataMemoryKill();
	MemoryKill();
}

