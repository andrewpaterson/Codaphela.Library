#include "BaseLib/FileUtil.h"
#include "BaseLib/FileCompare.h"
#include "BaseLib/Memory32.h"
#include "AssertFile.h"
#include "AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFilePath(const char* szExpected, const char* szActual, int iLine, const char* szFile)
{
	CChars			szWorking;
	CChars			szExpectedWorking;
	CFileUtil		cFileUtil;
	bool			bResult;

	szWorking.Init();
	cFileUtil.CurrentDirectory(&szWorking);
	szExpectedWorking.Init(szExpected);
	cFileUtil.PrependToPath(&szExpectedWorking, szWorking.Text());
	bResult = PrivateAssertString(szExpectedWorking.Text(), szActual, false, NULL, iLine, szFile);
	szExpectedWorking.Kill();
	szWorking.Kill();

	return bResult;
}




//////////////////////////////////////////////////////////////////////////
//
// CFileCompare::Compare is content when neither file exists, which is no
// check at all for a test that names the file it expects.
//
//////////////////////////////////////////////////////////////////////////
static bool PrivateAssertExpectedFileExists(const char* szExpectedFilename, const char* szPrefix, size iLine, const char* szFile)
{
	CFileUtil	cFileUtil;
	CChars		szExpected;
	CChars		szActual;

	if (cFileUtil.Exists(szExpectedFilename))
	{
		return true;
	}

	szExpected.Init(szExpectedFilename);
	szExpected.Append(" exists");
	szActual.Init(szExpectedFilename);
	szActual.Append(" does not exist");
	Failed(szExpected.Text(), szActual.Text(), szPrefix, iLine, szFile, false);
	szActual.Kill();
	szExpected.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A file compare's result: passed, or failed with the differences
// CFileCompare wrote, which are then killed.
//
//////////////////////////////////////////////////////////////////////////
static bool ReportCompare(bool bSame, CChars* pszExpected, CChars* pszActual, const char* szPrefix, size iLine, const char* szFile)
{
	bool	bResult;

	bResult = bSame ? Pass() : Failed((const char*)pszExpected->Text(), (const char*)pszActual->Text(), szPrefix, iLine, szFile, false);
	pszActual->Kill();
	pszExpected->Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFile(const char* szExpectedFilename, const char* szActualFilename, const char* szPrefix, size iLine, const char* szFile)
{
	CFileCompare	cCompare;
	bool			bResult;
	CChars			szExpected;
	CChars			szActual;

	if (!PrivateAssertExpectedFileExists(szExpectedFilename, szPrefix, iLine, szFile))
	{
		return false;
	}

	szExpected.Init();
	szActual.Init();
	bResult = cCompare.Compare(szExpectedFilename, szActualFilename, &szExpected, &szActual);
	return ReportCompare(bResult, &szExpected, &szActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFile(CChars szExpectedFilename, CChars szActualFilename, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertFile(szExpectedFilename.Text(), szActualFilename.Text(), szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFileMemory(const char* szExpectedFilename, void* pvMemory, lsize iLength, const char* szPrefix, size iLine, const char* szFile)
{
	CFileCompare	cCompare;
	bool			bResult;
	CChars			szExpected;
	CChars			szActual;

	if (!PrivateAssertExpectedFileExists(szExpectedFilename, szPrefix, iLine, szFile))
	{
		return false;
	}

	szExpected.Init();
	szActual.Init();
	bResult = cCompare.Compare(szExpectedFilename, pvMemory, iLength, &szExpected, &szActual);
	return ReportCompare(bResult, &szExpected, &szActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFileString(const char* szExpectedFilename, const char* szString, const char* szPrefix, size iLine, const char* szFile)
{
	lsize iLength;

	iLength = strlen32(szString);
	return PrivateAssertFileMemory(szExpectedFilename, (void*)szString, iLength, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertDirectory(char* szExpectedDirectoryName, char* szActualDirectoryName, char* szPrefix, size iLine, char* szFile)
{
	CArrayChars				aszExpectedFiles;
	CArrayChars				aszActualFiles;
	CFileUtil				cFileUtil;
	size					i;
	size					iNumElements;
	CChars*					pszExpectedFilename;
	CChars*					pszActualFilename;
	CChars					szExpectedFilename;
	CChars					szActualFilename;
	bool					bValid;

	aszExpectedFiles.Init();
	cFileUtil.FindAllFiles(szExpectedDirectoryName, &aszExpectedFiles, false, false);

	aszActualFiles.Init();
	cFileUtil.FindAllFiles(szActualDirectoryName, &aszActualFiles, false, false);
	AssertSize(aszExpectedFiles.NumElements(), aszActualFiles.NumElements());

	aszExpectedFiles.BubbleSort();
	aszActualFiles.BubbleSort();

	iNumElements = aszExpectedFiles.NumElements();
	for (i = 0; i < iNumElements; i++)
	{
		pszExpectedFilename = aszExpectedFiles.Get(i);
		pszActualFilename = aszActualFiles.Get(i);

		szExpectedFilename.Init();
		cFileUtil.GetFileName(&szExpectedFilename, pszExpectedFilename->Text());

		szActualFilename.Init();
		cFileUtil.GetFileName(&szActualFilename, pszActualFilename->Text());

		bValid = PrivateAssertString(szExpectedFilename.Text(), szActualFilename.Text(), true, szPrefix, iLine, szFile);
		if (!bValid)
		{
			return false;
		}
		bValid = PrivateAssertFile(pszExpectedFilename->Text(), pszActualFilename->Text(), szPrefix, iLine, szFile);
		if (!bValid)
		{
			return false;
		}

		szExpectedFilename.Kill();
		szActualFilename.Kill();
	}

	aszExpectedFiles.Kill();
	aszActualFiles.Kill();

	return true;
}

