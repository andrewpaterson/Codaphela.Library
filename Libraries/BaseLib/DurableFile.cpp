/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "Logger.h"
#include "LogString.h"
#include "FileBasic.h"
#include "FileUtil.h"
#include "DiskFile.h"
#include "DurableFile.h"
#include "DurableFileController.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Init(CDurableFileController* pcController, const char* szFilename, const char* szRewriteName)
{
	CChars		szPath;
	CFileUtil	cFileUtil;
	bool		bPaths;

	mpcController = pcController;
	InitBasic();

	if (StrEmpty(szFilename))
	{
		InitError();
		return gcLogger.Error2(__METHOD__, " Primary DurableFile file name may not be [NULL].", NULL);
	}

	if (pcController == NULL)
	{
		InitError();
		return gcLogger.Error2(__METHOD__, " DurableFileController may not be [NULL].", NULL);
	}

	bPaths = cFileUtil.InitPathIn(&szPath, pcController->GetDirectory(), szFilename);

	mszFilename.Init(szPath);
	mcPrimaryDiskFile.Init(szPath);
	mcLogFile.Init(&mcPrimaryDiskFile);
	mcPrimaryFile.Init(&mcLogFile);

	szPath.Kill();

	if (IsDurable())
	{
		bPaths = cFileUtil.InitPathIn(&szPath, pcController->GetRewriteDirectory(), StrEmpty(szRewriteName) ? szFilename : szRewriteName) && bPaths;
		mszRewriteName.Init(szPath);
		mcRewriteDiskFile.Init(szPath);
		mcRewriteFile.Init(&mcRewriteDiskFile);

		szPath.Kill();
	}
	else
	{
		mszRewriteName.Init();
		mcRewriteDiskFile.Init(NULL);
		mcRewriteFile.Init(&mcRewriteDiskFile);
	}

	//AddFile();

	if (!bPaths || mszFilename.Empty() || StrEmpty(mcPrimaryDiskFile.GetFilename()) || (IsDurable() && (mszRewriteName.Empty() || StrEmpty(mcRewriteDiskFile.GetFilename()))))
	{
		//A path without its end is another file's, or a folder's.
		Kill();
		InitError();
		return gcLogger.Error2(__METHOD__, " There is no memory for the paths of DurableFile [", szFilename, "].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFile::InitBasic(void)
{
	meOpenMode = EFM_Unknown;
	mbLogFileBegun = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFile::InitError(void)
{
	mszFilename.Init();
	mcPrimaryDiskFile.Init(NULL);
	mcLogFile.Init(&mcPrimaryDiskFile);
	mcPrimaryFile.Init(&mcLogFile);

	mszRewriteName.Init();
	mcRewriteDiskFile.Init(NULL);
	mcRewriteFile.Init(&mcRewriteDiskFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Kill(void)
{
	bool	bAnyOpen;

	bAnyOpen = mcPrimaryFile.IsOpen();
	mcPrimaryFile.Kill();
	mcLogFile.Kill();  //It asks its disk file whether that is its to free.
	mcPrimaryDiskFile.Kill();
	mszFilename.Kill();

	if (IsDurable())
	{
		bAnyOpen |= mcRewriteFile.IsOpen();
	}

	mcRewriteFile.Kill();
	mcRewriteDiskFile.Kill();
	mszRewriteName.Kill();

	return !bAnyOpen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::AddFile(void)
{
	return (mpcController == NULL) || mpcController->AddFile(this);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the bracket has changed the file: one that was only read has nothing
// to be written.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::HasChanges(void)
{
	return mcLogFile.HasChanges();
}


//////////////////////////////////////////////////////////////////////////
//
// Called before WritePrimary.  With bKeepReading the file can be read until Abort,
// while the two copies are written too.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::PrepareToWrite(bool bKeepReading)
{
	mcLogFile.SetSync(IsSync());
	if (!mcLogFile.ReleaseBackingFile(bKeepReading))
	{
		return gcLogger.Error2(__METHOD__, " Could not open durable file [", mszFilename.Text(), "] to read while it is written.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the bracket's changes to the primary through a handle of its own, as the
// log's may be in use.  Nothing in this object is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::WritePrimary(void)
{
	CDiskFile	cFile;
	bool		bResult;

	cFile.Init(mszFilename.Text());
	bResult = WriteLog(&cFile);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The same to the backup.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::WriteBackup(void)
{
	return !IsDurable() || WriteLog(&mcRewriteDiskFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::WriteLog(CDiskFile* pcFile)
{
	bool	bResult;

	bResult = mcLogFile.WriteTo(pcFile);
	if (pcFile->IsOpen())
	{
		bResult &= pcFile->Close();
	}
	if (!bResult)
	{
		return gcLogger.Error2(__METHOD__, " Writing durable file [", pcFile->GetFilename(), "] failed.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFile::Abort(void)
{
	//Before the files are written this undoes everything since Begin.  Once they are, they have what the log had.
	mcLogFile.Abort();
	InitBasic();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Seek(EFileSeekOrigin eOrigin, filePos iDistance, bool bSeekForWrite)
{
	bool	bResult;

	if (!IsBegun())
	{
		return false;
	}

	bResult = OpenPrimaryFile(bSeekForWrite);
	if (!bResult)
	{
		return false;
	}

	return mcPrimaryFile.Seek(iDistance, eOrigin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::OpenPrimaryFile(bool bOpenForWrite)
{
	if (bOpenForWrite && IsEnding())
	{
		return gcLogger.Error2(__METHOD__, " Cannot change CDurableFile [", mszFilename.Text(), "] while the bracket is being written.", NULL);
	}

	if (!AddFile())
	{
		return false;
	}

	if (!bOpenForWrite)
	{
		return OpenPrimaryForRead();
	}
	else
	{
		return OpenPrimaryForWrite();
	}
}

//////////////////////////////////////////////////////////////////////////
//
// Begins the log over the primary, once in a bracket.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::BeginLog(void)
{
	if (!mbLogFileBegun)
	{
		mbLogFileBegun = mcLogFile.Begin();
		if (mbLogFileBegun && !mcPrimaryDiskFile.IsOpen() && IsUnopenable())
		{
			//The log takes a file it can't open for an empty one: what is written would go over what is there.
			mcLogFile.Abort();
			mbLogFileBegun = false;
		}
	}
	return mbLogFileBegun;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a primary that didn't open is there all the same, so that it isn't
// taken for one that was never written.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsUnopenable(void)
{
	CFileUtil	cFileUtil;

	if (mszFilename.Empty() || cFileUtil.Exists(mszFilename.Text()))
	{
		gcLogger.Error2(__METHOD__, " Durable file [", mszFilename.Text(), "] is there but can't be opened.", NULL);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::OpenPrimaryForWrite(void)
{
	bool		bResult;
	filePos		iPosition;

	if (!BeginLog())
	{
		return false;
	}

	if (meOpenMode == EFM_Unknown)
	{
		bResult = mcPrimaryFile.Open(EFM_ReadWrite_Create);
		mbLogFileBegun = bResult;

		if (!bResult)
		{
			meOpenMode = EFM_Unknown;
			return gcLogger.Error2(__METHOD__, " Could not open durable file [", mszFilename.Text(), "] to write.", NULL);
		}
		else
		{
			meOpenMode = EFM_ReadWrite;
			return true;
		}
	}
	else if (meOpenMode == EFM_Read)
	{
		iPosition = 0;
		if (mcPrimaryFile.IsOpen())
		{
			iPosition = mcPrimaryFile.GetFilePos();
			mcPrimaryFile.Close();
		}

		bResult = mcPrimaryFile.Open(EFM_ReadWrite);
		if (!bResult)
		{
			meOpenMode = EFM_Unknown;
			return gcLogger.Error2(__METHOD__, " Could not open durable file [", mszFilename.Text(), "] to write.", NULL);
		}
		else
		{
			//Opening it moved it to the start.
			meOpenMode = EFM_ReadWrite;
			return mcPrimaryFile.Seek(iPosition, EFSO_SET);
		}
	}
	else if (meOpenMode == EFM_ReadWrite)
	{
		meOpenMode = EFM_ReadWrite;
		return true;
	}
	else
	{
		//File is in a borked mode.  This should never happen.
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::OpenPrimaryForRead(void)
{
	bool	bResult;

	if (!BeginLog())
	{
		meOpenMode = EFM_Unknown;
		return false;
	}

	if (meOpenMode == EFM_Unknown)
	{
		bResult = mcPrimaryFile.Open(EFM_Read);
		if (bResult)
		{
			meOpenMode = EFM_Read;
			return true;
		}
		else
		{
			meOpenMode = EFM_Unknown;
			return false;
		}
	}
	else if (meOpenMode == EFM_Read)
	{
		meOpenMode = EFM_Read;
		return true;
	}
	else if (meOpenMode == EFM_ReadWrite)
	{
		meOpenMode = EFM_ReadWrite;
		return true;
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " File is in a borked mode.  This should never happen.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Write(filePos iDistance, const void* pvSource, lsize iSize, lsize iCount)
{
	return Write(EFSO_SET, iDistance, pvSource, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Write(EFileSeekOrigin eOrigin, filePos iDistance, const void* pvSource, lsize iSize, lsize iCount)
{
	bool bResult;

	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot write to a CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return 0;
	}

	bResult = Seek(eOrigin, iDistance, true);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Cannot write to a CDurableFile [", mszFilename.Text(), "] that cannot Seek.", NULL);
		return 0;
	}

	return Write(pvSource, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Write(const void* pvSource, lsize iSize, lsize iCount)
{
	bool bResult;

	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot write to a CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return 0;
	}

	bResult = OpenPrimaryFile(true);
	if (!bResult)
	{
		return false;
	}

	return mcPrimaryFile.Write(pvSource, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Read(filePos iDistance, void* pvDest, lsize iSize, lsize iCount)
{
	return Read(EFSO_SET, iDistance, pvDest, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Read(EFileSeekOrigin eOrigin, filePos iDistance, void* pvDest, lsize iSize, lsize iCount)
{
	bool	bResult;

	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot read from CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return 0;
	}

	bResult = Seek(eOrigin, iDistance, false);
	if (!bResult)
	{
		if (meOpenMode == EFM_Unknown)
		{
			return 0;
		}
		gcLogger.Error2(__METHOD__, " Cannot read from a CDurableFile [", mszFilename.Text(), "] that cannot Seek.", NULL);
		return 0;
	}

	return Read(pvDest, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDurableFile::Read(void* pvDest, lsize iSize, lsize iCount)
{
	bool bResult;

	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot read from CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return 0;
	}

	bResult = OpenPrimaryFile(false);
	if (!bResult)
	{
		return false;
	}

	return mcPrimaryFile.Read(pvDest, iSize, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Create(void)
{
	return OpenPrimaryFile(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Exists(void)
{
	return OpenPrimaryForRead();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CDurableFile::Tell(void)
{
	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot tell from CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return -1;
	}

	return mcPrimaryFile.GetFilePos();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CDurableFile::Size(void)
{
	filePos ulliSize;

	if (!IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot size from CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
		return -1;
	}

	if (!mbLogFileBegun)
	{
		if (!mcPrimaryDiskFile.IsOpen())
		{
			if (!mcPrimaryDiskFile.Open(EFM_Read))
			{
				return IsUnopenable() ? -1 : 0;
			}
			else
			{
				ulliSize = mcPrimaryDiskFile.Size();
				mcPrimaryDiskFile.Close();
				return ulliSize;
			}
		}
		return mcPrimaryDiskFile.Size();
	}
	else
	{
		return mcPrimaryFile.Size();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Truncate(lsize iSize)
{
	if (!IsBegun())
	{
		return gcLogger.Error2(__METHOD__, " Cannot truncate CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
	}

	if (!OpenPrimaryFile(true))
	{
		return false;
	}
	return mcPrimaryFile.Truncate(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsSync(void) const
{
	if (mpcController != NULL)
	{
		return mpcController->IsSync();
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsDurable(void) const
{
	if (mpcController != NULL)
	{
		return mpcController->IsDurable();
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsBegun(void) const
{
	if (mpcController != NULL)
	{
		return mpcController->IsBegun();
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the bracket's changes are being written, so there can be no more of them.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsEnding(void) const
{
	return (mpcController != NULL) && mpcController->IsEnding();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::TestGetOpenedSinceBegin(void)
{
	return mbLogFileBegun;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::IsOpen(void)
{
	return mcPrimaryDiskFile.IsOpen();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDurableFile::GetNumWrites(void)
{
	return mcLogFile.GetNumWrites();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDurableFile::GetWriteData(size iWrite)
{
	return mcLogFile.GetWriteData(iWrite)->GetData();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::CheckIdentical(bool bThorough, bool bLogError)
{
	CFileUtil	cFileUtil;
	bool		bResult;

	if (IsBegun())
	{
		return false;
	}

	bResult = cFileUtil.Compare(mszFilename.Text(), mszRewriteName.Text());
	if (bLogError && !bResult)
	{
		return gcLogger.Error2(__METHOD__, " File mismatch [", mszFilename.Text(), "] and [", mszRewriteName.Text(), "].", NULL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::Delete(void)
{
	CFileUtil	cFileUtil;
	bool		bResult;

	if (IsBegun())
	{
		return false;
	}

	if (IsDurable())
	{
		bResult = cFileUtil.Delete(mszFilename.Text());
		bResult &= cFileUtil.Delete(mszRewriteName.Text());
		return bResult;
	}
	else
	{
		return cFileUtil.Delete(mszFilename.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file is empty from now on, and both its copies are deleted when the
// bracket ends.  A write after this makes it again.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFile::DeleteAtCommit(void)
{
	if (!IsBegun())
	{
		return gcLogger.Error2(__METHOD__, " Cannot delete CDurableFile [", mszFilename.Text(), "] that is not Begun.", NULL);
	}
	if (IsEnding())
	{
		return gcLogger.Error2(__METHOD__, " Cannot delete CDurableFile [", mszFilename.Text(), "] while the bracket is being written.", NULL);
	}

	if (!AddFile() || !BeginLog())
	{
		return false;
	}
	if (mcPrimaryFile.IsOpen())
	{
		mcPrimaryFile.Close();
	}
	meOpenMode = EFM_Unknown;
	return mcPrimaryFile.Delete();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFile::Dump(void)
{
	mcLogFile.Dump();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileBasic*	CDurableFile::DumpGetPrimaryFile(void)
{
	return &mcPrimaryFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDurableFile::GetFilename(void) const
{
	return mszFilename.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDurableFile::GetRewriteName(void) const
{
	return mszRewriteName.Text();
}

