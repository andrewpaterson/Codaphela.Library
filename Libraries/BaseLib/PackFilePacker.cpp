#include "PackFiles.h"
#include "DiskFile.h"
#include "FileUtil.h"
#include "IntegerHelper.h"
#include "Logger.h"
#include "PackFilePacker.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFilePacker::Pack(const char* szDestPakFile, const char* szSourceDirectory, char* szPackDirectory)
{
	CPackFiles	cPackFiles;
	CDiskFile*	pcDiskFile;
	CChars		szPackFilename;
	CFileUtil	cFileUtil;
	bool		bResult;

	szPackFilename.Init(szDestPakFile);
	cFileUtil.FullPath(&szPackFilename);

	cFileUtil.Delete(szPackFilename.Text());

	pcDiskFile = DiskFile(szPackFilename.Text());

	szPackFilename.Kill();

	bResult = cPackFiles.Init(pcDiskFile, PFM_Write);
	if (bResult)
	{
		bResult = cPackFiles.AddDirectory(szSourceDirectory, szPackDirectory);
		bResult &= cPackFiles.Close();
		cPackFiles.Kill();
	}

	bResult = FixBool(bResult);
	if (!bResult)
	{
		gcLogger.Error("Failed to pack.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFilePacker::Unpack(const char* szSourcePakFile, const char* szDestDirectory, bool bRemoveDestDir)
{
	CPackFiles	cPackFiles;
	CDiskFile*	pcDiskFile;
	CFileUtil	cFileUtil;
	bool		bResult;
	bool		bExists;
	CChars		szPackFilename;

	szPackFilename.Init(szSourcePakFile);
	cFileUtil.FullPath(&szPackFilename);
	bExists = cFileUtil.Exists(szPackFilename.Text());
	pcDiskFile = bExists ? DiskFile(szPackFilename.Text()) : NULL;
	szPackFilename.Kill();

	if (bExists)
	{
		bResult = cPackFiles.Init(pcDiskFile, PFM_Read);
		if (bResult)
		{
			if (bRemoveDestDir)
			{
				cFileUtil.RemoveDir(szDestDirectory);
			}

			bResult = cPackFiles.Unpack(szDestDirectory);
			cPackFiles.Kill();
		}

		if (!bResult)
		{
			gcLogger.Error2(__METHOD__, " Failed to unpack [", szSourcePakFile, "] into [", StringToString(szDestDirectory), "].", NULL);
			return false;
		}
		return true;
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Pak file [", StringToString(szSourcePakFile), "]does not exist.", NULL);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackFilePacker::List(CPackFiles* pcPackFiles, CChars* pszDest)
{
	CArrayPackFileNodePtrs	acFileNodes;
	CFileNodePackFileNode*	pcFileNode;
	uint32					i;
	CChars					szName;
	CChars					szSize;
	CPackFileNode*			pcPackFileNode;
	filePos					iSize;
	size					uiNumElements;

	acFileNodes.Init();
	pcPackFiles->GetFiles(&acFileNodes);

	uiNumElements = acFileNodes.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcFileNode = *acFileNodes.Get(i);
		pcPackFileNode = pcFileNode->File();

		iSize = pcPackFileNode->Size() / 1024;
		if (iSize == 0)
		{
			iSize = 1;
		}

		szName.Init();

		pcFileNode->GetFullName(&szName);
		szSize.Init();
		szSize.Append(iSize);
		szSize.RightAlign(' ', 10);
		szSize.Append("KB  ");
		szName.Insert(0, &szSize);
		szSize.Kill();

		szName.AppendNewLine();

		pszDest->Append(szName);
		szName.Kill();
	}

	acFileNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFilePacker::List(char* szSourcePakFile, CChars* pszDest)
{
	CPackFiles	cPackFiles;
	CDiskFile*	pcDiskFile;
	CChars		szPackFilename;
	CFileUtil	cFileUtil;
	bool		bExists;

	szPackFilename.Init(szSourcePakFile);
	cFileUtil.FullPath(&szPackFilename);
	bExists = cFileUtil.Exists(szPackFilename.Text());
	pcDiskFile = bExists ? DiskFile(szPackFilename.Text()) : NULL;
	szPackFilename.Kill();

	if (bExists)
	{
		if (!cPackFiles.Init(pcDiskFile, PFM_Read))
		{
			return gcLogger.Error2(__METHOD__, " [", StringToString(szSourcePakFile), "] isn't a pack file.", NULL);
		}
		List(&cPackFiles, pszDest);
		cPackFiles.Kill();
		return true;
	}
	else
	{
		gcLogger.Error("File does not exist.");
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PackDirectory(char* szDestPakFile, char* szSourceDirectory, char* szPackDirectory)
{
	CPackFilePacker	cPacker;

	return cPacker.Pack(szDestPakFile, szSourceDirectory, szPackDirectory);
}

