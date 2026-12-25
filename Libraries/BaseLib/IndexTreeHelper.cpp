#include "FileUtil.h"
#include "IndexTreeHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeHelper::Init(const char* szWorkingDirectory, const char* szPrimary, const char* szBackup, bool bRemoveWorkingDirectory)
{
	CFileUtil					cFileUtil;
	bool						bPrimary;
	bool						bBackup;
	bool						bResult;

	if (bRemoveWorkingDirectory)
	{
		cFileUtil.RemoveDir(szWorkingDirectory);
	}

	bResult = cFileUtil.InitPath(&mszDirectory, szWorkingDirectory);
	bPrimary = !StrEmpty(szPrimary);
	if (bPrimary)
	{
		bResult = cFileUtil.AppendToPath(&mszDirectory, szPrimary) && bResult;
	}

	bBackup = !StrEmpty(szBackup);
	if (bPrimary && bBackup)
	{
		bResult = cFileUtil.InitPathIn(&mszRewriteDirectory, szWorkingDirectory, szBackup) && bResult;
	}
	else
	{
		mszRewriteDirectory.Init();
	}

	return cFileUtil.InitPath(&mszWorkingDirectory, szWorkingDirectory) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeHelper::Kill(bool bRemoveWorkingDirectory)
{
	CFileUtil					cFileUtil;

	if (bRemoveWorkingDirectory)
	{
		cFileUtil.RemoveDir(mszWorkingDirectory.Text());
	}

	mszWorkingDirectory.Kill();
	mszDirectory.Kill();
	mszRewriteDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIndexTreeHelper::GetPrimaryDirectory(void) const
{
	return mszDirectory.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIndexTreeHelper::GetBackupDirectory(void) const
{
	if (mszRewriteDirectory.Length() > 0)
	{
		return mszRewriteDirectory.Text();
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeHelper::RemoveWorkingDirectory(void)
{
	CFileUtil	cFileUtil;

	return cFileUtil.RemoveDir(mszWorkingDirectory.Text());
}

