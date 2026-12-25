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
#include "FileBasic.h"
#include "FileUtil.h"
#include "PointerRemapper.h"
#include "IntegerHelper.h"
#include <stddef.h>
#include <string.h>
#include "DiskFile.h"
#include "ConstructorCall.h"
#include "LogFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::Init(CAbstractFile* pcBackingFile)
{
	CAbstractFile::Init();

	if (pcBackingFile == NULL)
	{
		gcLogger.Error2(__METHOD__, " Log file must have a backing file.", NULL);
	}

	mpcBackingFile = pcBackingFile;

	miPosition = 0;
	miLength = 0;
	miBackingFileLength = 0;
	mbBackingFileExists = false;

	meFileMode = EFM_Unknown;
	mbOpenedBackingFile = false;
	mbBegun = false;
	mbSync = true;

	mllcCommands.Init();
	mcWrites.Init(offsetof(SLogFileWrite, iPosition), CompareLong);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::Kill(void)
{
	mcWrites.Kill();
	mllcCommands.Kill();

	if ((mpcBackingFile != NULL) && mpcBackingFile->mbBasicFileMustFree)
	{
		SafeKill(mpcBackingFile);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Begin(void)
{
	bool	bExists;

	if (mllcCommands.GetHead() != NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cannot begin when log file already has outstanding commands.", NULL);
	}

	bExists = true;
	if (!mpcBackingFile->IsOpen())
	{
		bExists = mpcBackingFile->Open(EFM_Read);
		mbBackingFileExists = bExists;
		if (bExists)
		{
			mbOpenedBackingFile = true;
		}
	}

	miBackingFileLength = 0;
	if (bExists)
	{
		miBackingFileLength = mpcBackingFile->Size();
		mpcBackingFile->Seek(0, EFSO_SET);
	}
	miLength = miBackingFileLength;
	miPosition = 0;
	mbBegun = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Commit(void)
{
	if (mbOpenedBackingFile)
	{
		mpcBackingFile->Close();
		mbOpenedBackingFile = false;
	}

	return Commit(mpcBackingFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::End(void)
{
	if (!mbBegun)
	{
		return FailBegun(__METHOD__, "end", mpcBackingFile);
	}

	miPosition = 0;
	miLength = 0;
	miBackingFileLength = 0;
	mbBegun = false;

	meFileMode = EFM_Unknown;

	ClearCommands();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::Abort(void)
{
	//Throws the commands away without writing anything.
	if (mbOpenedBackingFile)
	{
		mpcBackingFile->Close();
		mbOpenedBackingFile = false;
	}
	if (mbBegun)
	{
		End();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::CommandErrorString(CChars* pszDest, char* szMethod, const char* szCouldNot, const char* szOnFile, CLogFileCommand* psCommand, CAbstractFile* pcFile)
{
	pszDest->Init(szMethod);
	pszDest->Append(szCouldNot);
	pszDest->Append(psCommand->GetType());
	pszDest->Append(szOnFile);
	GetSafeFilename(pszDest, pcFile);
	pszDest->Append("].");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::ExecuteCommandErrorString(CChars* pszDest, char* szMethod, CLogFileCommand* psCommand, CAbstractFile* pcFile)
{
	CommandErrorString(pszDest, szMethod, " Could not execute command [", "] on file [", psCommand, pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::AddCommandErrorString(CChars* pszDest, char* szMethod, CLogFileCommand* psCommand, CAbstractFile* pcFile)
{
	CommandErrorString(pszDest, szMethod, " Could not Add command [", "] if not begun on file [", psCommand, pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::GetSafeFilename(CChars* pszDest, CAbstractFile* pcFile)
{
	const char*	pszFilename;

	pszFilename = pcFile->GetFilename();
	if (pszFilename)
	{
		pszDest->Append(pszFilename);
	}
	else
	{
		pszDest->Append("Without Name");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::FailBegun(char* szMethod, const char* szTask, CAbstractFile* pcFile)
{
	CChars	szError;

	szError.Init(szMethod);
	szError.Append(" Cannot ");
	szError.Append(szTask);
	szError.Append(" if not begun on file [");
	GetSafeFilename(&szError, pcFile);
	szError.Append("].");

	gcLogger.Error(szError.Text());
	szError.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::FailFlush(char* szMethod, CAbstractFile* pcFile)
{
	CChars	szError;

	szError.Init(szMethod);
	szError.Append(" Could not flush file [");
	GetSafeFilename(&szError, pcFile);
	szError.Append("] to disk.");

	gcLogger.Error(szError.Text());
	szError.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Commit(CAbstractFile* pcFile)
{
	if (!WriteTo(pcFile))
	{
		return false;
	}
	miBackingFileLength = miLength;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Closes the backing file if Begin opened it, so that another handle can write
// to it.  If reads are to go on meanwhile it is opened again in a mode that
// lets another handle write.  A backing file no read can reach stays closed.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::ReleaseBackingFile(bool bKeepReading)
{
	if (!mbOpenedBackingFile)
	{
		return true;
	}

	mpcBackingFile->Close();
	mbOpenedBackingFile = false;
	if (bKeepReading && (miBackingFileLength > 0))
	{
		//Windows lets a file that is open for reading only be written by nobody else.
		mbOpenedBackingFile = mpcBackingFile->Open(EFM_ReadWrite);
		return mbOpenedBackingFile;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether carrying out the commands could change a file.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::HasChanges(void)
{
	CLogFileCommand*	psCommand;

	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		if (psCommand->IsOpen())
		{
			if (IsFileModeCreate(((CLogFileCommandOpen*)psCommand)->eMode))
			{
				return true;
			}
		}
		else if (psCommand->eCommand != LFC_Close)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Carries the commands out on a file and changes nothing in the log, so that it
// can be read meanwhile, on another thread too: every byte written here is one
// that a read takes from the log and not from the backing file.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::WriteTo(CAbstractFile* pcFile)
{
	CLogFileCommand*			psCommand;
	CLogFileCommandWrite*		psWrite;
	CLogFileCommandOpen*		psOpen;
	CLogFileCommandClose*		psClose;
	CLogFileCommandDelete*		psDelete;
	CLogFileCommandTruncate*	psTruncate;
	bool						bResult;
	CChars						szError;
	bool						bWritten;
	bool						bDirectoryChanged;
	bool						bOnlyRead;
	CFileUtil					cFileUtil;

	if (!mbBegun)
	{
		return FailBegun(__METHOD__, "commit", pcFile);
	}

	//Written data must be on disk before the file is closed, and created or deleted files must have their directory entries on disk.
	//Unless syncing is turned off, then the operating system writes them when it chooses.
	bWritten = false;
	bDirectoryChanged = false;
	bOnlyRead = false;
	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		switch (psCommand->eCommand)
		{
		case LFC_Write:
			psWrite = (CLogFileCommandWrite*)psCommand;
			bResult = psWrite->Write(pcFile);
			bWritten = true;
			break;
		case LFC_Open:
			psOpen = (CLogFileCommandOpen*)psCommand;
			bOnlyRead = psOpen->eMode == EFM_Read;
			if (bOnlyRead)
			{
				//Nothing is written until the next open, so there is nothing to open it for.
				bResult = true;
				break;
			}
			bResult = psOpen->Open(pcFile);
			bDirectoryChanged |= IsFileModeCreate(psOpen->eMode);
			break;
		case LFC_Close:
			if (bWritten && mbSync)
			{
				if (!pcFile->Flush())
				{
					return FailFlush(__METHOD__, pcFile);
				}
				bWritten = false;
			}
			psClose = (CLogFileCommandClose*)psCommand;
			bResult = bOnlyRead || psClose->Close(pcFile);
			bOnlyRead = false;
			break;
		case LFC_Delete:
			psDelete = (CLogFileCommandDelete*)psCommand;
			bResult = psDelete->Delete(pcFile);
			bDirectoryChanged = true;
			break;
		case LFC_Truncate:
			psTruncate = (CLogFileCommandTruncate*)psCommand;
			bResult = psTruncate->Truncate(pcFile);
			bWritten = true;
			break;
		default:
			bResult = false;
			break;
		}

		if (!bResult)
		{
			ExecuteCommandErrorString(&szError, __METHOD__, psCommand, pcFile);
			gcLogger.Error(szError.Text());
			szError.Kill();
			return false;
		}
	}

	if (bWritten && mbSync)
	{
		if (!pcFile->Flush())
		{
			return FailFlush(__METHOD__, pcFile);
		}
	}

	if (bDirectoryChanged && mbSync && pcFile->GetFilename())
	{
		if (!cFileUtil.SyncParentDirectory(pcFile->GetFilename()))
		{
			return gcLogger.Error2(__METHOD__, " Could not sync the directory of file [", pcFile->GetFilename(), "].", NULL);
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Open(EFileMode eFileMode)
{
	if ((mbBackingFileExists) || IsFileModeCreate(eFileMode))
	{
		if (IsFileModeReplace(eFileMode))
		{
			//Logged as a create and a truncate, so the backing file is emptied when it is committed.
			return Open(EFM_Write_Create) && Truncate(0);
		}

		mbBackingFileExists = true;
		if (!AddOpenCommand(eFileMode))
		{
			meFileMode = EFM_Unknown;
			return false;
		}

		meFileMode = eFileMode;
		miPosition = 0;
		return true;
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
CLogFileCommandOpen* CLogFile::AddOpenCommand(EFileMode eFileMode)
{
	CLogFileCommandOpen*	psCommand;
	CChars					szError;
	CLogFileCommandOpen		sCommand;

	sCommand.Init(eFileMode);
	if (!mbBegun)
	{
		AddCommandErrorString(&szError, __METHOD__, &sCommand, mpcBackingFile);
		gcLogger.Error(szError.Text());
		szError.Kill();
		return NULL;
	}


	psCommand = (CLogFileCommandOpen*)mllcCommands.Add(sizeof(CLogFileCommandOpen));
	if (!psCommand)
	{
		return NULL;
	}

	psCommand->Init(eFileMode);
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Close(void)
{
	if (!AddCloseCommand())
	{
		return false;
	}

	meFileMode = EFM_Unknown;
	miPosition = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandClose* CLogFile::AddCloseCommand(void)
{
	CLogFileCommandClose*	psCommand;

	psCommand = (CLogFileCommandClose*)mllcCommands.Add(sizeof(CLogFileCommandClose));
	if (!psCommand)
	{
		return NULL;
	}

	psCommand->Init();
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandDelete* CLogFile::AddDeleteCommand(void)
{
	CLogFileCommandDelete*	psCommand;

	psCommand = (CLogFileCommandDelete*)mllcCommands.Add(sizeof(CLogFileCommandDelete));
	if (!psCommand)
	{
		return NULL;
	}

	psCommand->Init();
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandTruncate* CLogFile::AddTruncateCommand(filePos iSize)
{
	CLogFileCommandTruncate*	psCommand;

	psCommand = (CLogFileCommandTruncate*)mllcCommands.Add(sizeof(CLogFileCommandTruncate));
	if (!psCommand)
	{
		return NULL;
	}

	psCommand->Init(iSize);
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::Write(const void* pvSource, lsize iSize, lsize iCount)
{
	SLogFileWrite*			psTouching;
	CLogFileCommandWrite*	psWrite;
	lsize					iByteLength;

	if (!IsFileModeWritable(meFileMode))
	{
		return 0;
	}

	iByteLength = iSize * iCount;
	if (iByteLength == 0)
	{
		//Nothing to write, and a write command of none couldn't be written at the end.
		return iCount;
	}

	//Writes it only touches are merged with it too.
	psTouching = FindFirstWrite(miPosition - 1, miPosition + (filePos)iByteLength + 1);
	if (psTouching == NULL)
	{
		psWrite = AddWriteCommand(miPosition, iByteLength);
		if (!psWrite)
		{
			return 0;
		}
		memcpy(psWrite->GetData(), pvSource, iByteLength);
	}
	else if (!OverwriteInPlace(psTouching, pvSource, miPosition, iByteLength))
	{
		if (!AmalgamateTouchingWrites(psTouching, pvSource, miPosition, iByteLength))
		{
			return 0;
		}
	}

	miPosition += iByteLength;
	UpdateLength();
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Logs a write that touches no other.  The caller fills in its bytes.
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandWrite* CLogFile::AddWriteCommand(filePos iPosition, lsize iByteLength)
{
	CLogFileCommandWrite*	psCommand;
	SLogFileWrite			sWrite;

	psCommand = LogWriteCommand(iPosition, iByteLength);
	if (!psCommand)
	{
		return NULL;
	}

	sWrite.iPosition = iPosition;
	sWrite.psWrite = psCommand;
	if (!mcWrites.Add(&sWrite))
	{
		mllcCommands.Remove(psCommand);
		return NULL;
	}
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a write command to the list alone: the caller sees that it can be found.
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandWrite* CLogFile::LogWriteCommand(filePos iPosition, lsize iByteLength)
{
	CLogFileCommandWrite*	psCommand;

	psCommand = (CLogFileCommandWrite*)mllcCommands.Add(sizeof(CLogFileCommandWrite) + iByteLength);
	if (!psCommand)
	{
		return NULL;
	}

	psCommand->Init(iPosition, iByteLength);
	return psCommand;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the bytes into the first write they touch, if they start in it or just
// after it, and end in it or it is the last command and touches no other: then
// it grows.  Amalgamating would copy everything written so far on every append.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::OverwriteInPlace(SLogFileWrite* psTouching, const void* pvSource, filePos iPosition, lsize iLength)
{
	CLogFileCommandWrite*	psWrite;
	CLogFileCommandWrite*	psGrown;
	filePos					iEnd;
	lsize					uiNeeded;
	lsize					uiAllocated;

	psWrite = psTouching->psWrite;
	iEnd = iPosition + (filePos)iLength;
	if (iPosition < psWrite->iPosition)
	{
		return false;
	}

	if (iEnd > psWrite->GetEnd())
	{
		//Grown where it is, a write before a Truncate would be cut by it.
		if ((psWrite != mllcCommands.GetTail()) || FindNextWrite(psTouching, iEnd + 1))
		{
			return false;
		}

		uiNeeded = sizeof(CLogFileCommandWrite) + (lsize)(iEnd - psWrite->iPosition);
		uiAllocated = mllcCommands.GetDataSize(psWrite);
		if (uiNeeded > uiAllocated)
		{
			//Double so a run of appends is copied a logarithmic number of times.
			if (uiNeeded < uiAllocated * 2)
			{
				uiNeeded = uiAllocated * 2;
			}
			psGrown = (CLogFileCommandWrite*)mllcCommands.Add(uiNeeded);
			if (!psGrown)
			{
				return false;
			}
			memcpy(psGrown, psWrite, sizeof(CLogFileCommandWrite) + psWrite->iSize);
			mllcCommands.Remove(psWrite);
			psTouching->psWrite = psGrown;
			psWrite = psGrown;
		}
		psWrite->iSize = (lsize)(iEnd - psWrite->iPosition);
	}

	memcpy(RemapSinglePointer(psWrite->GetData(), (ptrdiff)(iPosition - psWrite->iPosition)), pvSource, iLength);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes one write, last in the list, of the bytes and every write they touch.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::AmalgamateTouchingWrites(SLogFileWrite* psTouching, const void* pvSource, filePos iPosition, lsize iLength)
{
	filePos					iStart;
	filePos					iEnd;
	filePos					iTouchingEnd;
	SLogFileWrite*			psOther;
	SLogFileWrite*			psNext;
	CLogFileCommandWrite*	psCommand;
	void*					pvData;

	//The first starts before the others and the last ends after them.
	iTouchingEnd = iPosition + (filePos)iLength + 1;
	iStart = (psTouching->iPosition < iPosition) ? psTouching->iPosition : iPosition;
	iEnd = iPosition + (filePos)iLength;
	for (psOther = psTouching; psOther; psOther = FindNextWrite(psOther, iTouchingEnd))
	{
		if (psOther->psWrite->GetEnd() > iEnd)
		{
			iEnd = psOther->psWrite->GetEnd();
		}
	}

	psCommand = LogWriteCommand(iStart, (lsize)(iEnd - iStart));
	if (!psCommand)
	{
		return false;
	}

	//They go into the new command, the new bytes over them.
	pvData = psCommand->GetData();
	psOther = psTouching;
	while (psOther)
	{
		psNext = FindNextWrite(psOther, iTouchingEnd);
		memcpy(RemapSinglePointer(pvData, (ptrdiff)(psOther->iPosition - iStart)), psOther->psWrite->GetData(), psOther->psWrite->iSize);
		mllcCommands.Remove(psOther->psWrite);
		if (psOther != psTouching)
		{
			mcWrites.RemoveElement(psOther);
		}
		psOther = psNext;
	}
	memcpy(RemapSinglePointer(pvData, (ptrdiff)(iPosition - iStart)), pvSource, iLength);

	//The first becomes the new one: nothing is logged between its start and the new start.
	psTouching->iPosition = iStart;
	psTouching->psWrite = psCommand;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::Read(void* pvDest, lsize iSize, lsize iCount)
{
	lsize	uiBytesRead;
	lsize	uiByteSize;

	uiByteSize = iSize * iCount;

	if (IsFileModeReadable(meFileMode))
	{
		if (mcWrites.IsEmpty())
		{
			//The bytes there are before the end are read, though the count is 0 if they aren't all there.
			uiBytesRead = ReadFromBackingFile(pvDest, iSize, iCount);
			if (uiBytesRead != NumBackingFileBytes(uiByteSize))
			{
				return 0;
			}
			if ((uiByteSize != 0) && ((miPosition + (filePos)uiByteSize) > miLength))
			{
				return 0;
			}

			//A truncation can leave a hole past the end of the backing file with no write in it.
			memset(RemapSinglePointer(pvDest, (ptrdiff)uiBytesRead), 0, uiByteSize - uiBytesRead);
			miPosition += uiByteSize;
			return iCount;
		}

		uiBytesRead = ReadTouchingWrites(pvDest, iSize, iCount);
		if (uiBytesRead != iCount)
		{
			return uiBytesRead;
		}

		if (miPosition >= miLength)
		{
			return 0;
		}
		else if ((miPosition + (filePos)uiByteSize) > miLength)
		{
			uiBytesRead = (lsize)(miLength - miPosition) / iSize;
			miPosition += uiBytesRead * iSize;
		}
		else
		{
			uiBytesRead = iCount;
			miPosition += uiByteSize;
		}

		return uiBytesRead;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::ReadTouchingWrites(void* pvDest, lsize iSize, lsize iCount)
{
	SLogFileWrite*	psTouching;
	filePos			iEnd;
	lsize			iByteSize;

	iByteSize = iSize * iCount;
	iEnd = miPosition + (filePos)iByteSize;
	psTouching = FindFirstWrite(miPosition, iEnd);
	if (HasHoles(psTouching, miPosition, iEnd))
	{
		//Holes past the end of the backing file read as zeros, as they do in a disk file.  Read limits what it returns to the file's length.
		memset(pvDest, 0, iByteSize);
		if (ReadFromBackingFile(pvDest, iSize, iCount) != NumBackingFileBytes(iByteSize))
		{
			return 0;
		}
	}

	CopyWritesToRead(psTouching, iEnd, pvDest);
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::CopyWritesToRead(SLogFileWrite* psTouching, filePos iEnd, void* pvDest)
{
	CLogFileCommandWrite*	psWrite;
	filePos					iCopyStart;
	filePos					iCopyEnd;
	void*					pvSource;

	for (; psTouching; psTouching = FindNextWrite(psTouching, iEnd))
	{
		psWrite = psTouching->psWrite;
		iCopyStart = (psWrite->iPosition > miPosition) ? psWrite->iPosition : miPosition;
		iCopyEnd = (psWrite->GetEnd() < iEnd) ? psWrite->GetEnd() : iEnd;

		pvSource = RemapSinglePointer(psWrite->GetData(), (ptrdiff)(iCopyStart - psWrite->iPosition));
		memcpy(RemapSinglePointer(pvDest, (ptrdiff)(iCopyStart - miPosition)), pvSource, (lsize)(iCopyEnd - iCopyStart));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::NumBackingFileBytes(lsize iByteSize) const
{
	filePos		iRemaining;

	iRemaining = miBackingFileLength - miPosition;
	if (iRemaining <= 0)
	{
		return 0;
	}
	if ((filePos)iByteSize > iRemaining)
	{
		return (lsize)iRemaining;
	}
	return iByteSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::ReadFromBackingFile(void* pvDest, lsize iSize, lsize iCount)
{
	lsize		iByteSize;
	lsize		iRead;

	iByteSize = NumBackingFileBytes(iSize * iCount);
	if (iByteSize == 0)
	{
		return 0;
	}

	mpcBackingFile->Seek(miPosition, EFSO_SET);
	iRead = mpcBackingFile->Read(pvDest, iByteSize, 1);
	if (iRead != 1)
	{
		return 0;
	}
	return iByteSize;  //Not the count.
}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::TestFindHoles(filePos iPosition, lsize iLength, size* puiNumWrites)
{
	SLogFileWrite*	psFirst;
	SLogFileWrite*	psTouching;
	filePos			iEnd;

	iEnd = iPosition + (filePos)iLength;
	psFirst = FindFirstWrite(iPosition, iEnd);
	*puiNumWrites = 0;
	for (psTouching = psFirst; psTouching; psTouching = FindNextWrite(psTouching, iEnd))
	{
		(*puiNumWrites)++;
	}
	return HasHoles(psFirst, iPosition, iEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the writes found by position are the ones in the list, and none overlaps
// another or passes the end of the file.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::IsValid(void)
{
	CLogFileCommand*		psCommand;
	CLogFileCommandWrite*	psWrite;
	SLogFileWrite*			psLogged;
	filePos					iEnd;

	if (!mcWrites.IsValid() || (mcWrites.NumElements() != GetNumWrites()))
	{
		return false;
	}

	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		if (psCommand->IsWrite())
		{
			psWrite = (CLogFileCommandWrite*)psCommand;
			psLogged = mcWrites.Get(&psWrite->iPosition);
			if (!psLogged || (psLogged->psWrite != psWrite))
			{
				return false;
			}
		}
	}

	iEnd = 0;
	for (psLogged = mcWrites.GetFirst(); psLogged; psLogged = mcWrites.GetNext(psLogged))
	{
		if ((psLogged->iPosition < iEnd) || (psLogged->psWrite->iSize == 0))
		{
			return false;
		}
		iEnd = psLogged->psWrite->GetEnd();
	}
	return iEnd <= miLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::IsBegun(void) const
{
	return mbBegun;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::SetSync(bool bSync)
{
	mbSync = bSync;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a byte from iStart to before iEnd is in none of the writes, of which
// psTouching is the first in that range, NULL if there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::HasHoles(SLogFileWrite* psTouching, filePos iStart, filePos iEnd)
{
	filePos		iCovered;

	iCovered = iStart;
	for (; psTouching; psTouching = FindNextWrite(psTouching, iEnd))
	{
		if (psTouching->iPosition > iCovered)
		{
			return true;
		}
		iCovered = psTouching->psWrite->GetEnd();
	}
	return iCovered < iEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The first write with a byte from iStart to before iEnd, NULL if there is none.
// It changes nothing: a thread may read while another writes the commands to a file.
//
//////////////////////////////////////////////////////////////////////////
SLogFileWrite* CLogFile::FindFirstWrite(filePos iStart, filePos iEnd)
{
	SLogFileWrite*	psWrite;

	//Writes don't overlap, so only the last to start at or before iStart can reach it from there.
	psWrite = mcWrites.GetOnOrBefore(&iStart);
	if (psWrite && (psWrite->psWrite->GetEnd() > iStart))
	{
		return psWrite;
	}

	psWrite = psWrite ? mcWrites.GetNext(psWrite) : mcWrites.GetFirst();
	return (psWrite && (psWrite->iPosition < iEnd)) ? psWrite : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The write after psTouching, NULL if it starts at iEnd or later.
//
//////////////////////////////////////////////////////////////////////////
SLogFileWrite* CLogFile::FindNextWrite(SLogFileWrite* psTouching, filePos iEnd)
{
	psTouching = mcWrites.GetNext(psTouching);
	return (psTouching && (psTouching->iPosition < iEnd)) ? psTouching : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::ClearCommands(void)
{
	mcWrites.RemoveAll();
	mllcCommands.Kill();
	mllcCommands.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::UpdateLength(void)
{
	if (miPosition > miLength)
	{
		miLength = miPosition;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CLogFile::Tell(void)
{
	return miPosition;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CLogFile::Size(void)
{
	return miLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Truncate(filePos iSize)
{
	CLogFileCommandWrite*	psWrite;
	SLogFileWrite*			psLast;
	lsize					uiGrowth;

	if (!IsFileModeWritable(meFileMode) || (iSize < 0))
	{
		return false;
	}

	if (iSize > miLength)
	{
		//Growing fills with zeros, as a disk file does.
		uiGrowth = (lsize)(iSize - miLength);
		psWrite = AddWriteCommand(miLength, uiGrowth);
		if (!psWrite)
		{
			return false;
		}
		memset(psWrite->GetData(), 0, uiGrowth);
		miLength = iSize;
	}
	else if (iSize < miLength)
	{
		//Writes past the new end are cut back or removed, and the backing file is no longer read past it.
		psLast = mcWrites.GetLast();
		while (psLast && (psLast->iPosition >= iSize))
		{
			mllcCommands.Remove(psLast->psWrite);
			mcWrites.RemoveElement(psLast);
			psLast = mcWrites.GetLast();
		}
		if (psLast && (psLast->psWrite->GetEnd() > iSize))
		{
			psLast->psWrite->iSize = (lsize)(iSize - psLast->iPosition);
		}

		if (miBackingFileLength > iSize)
		{
			miBackingFileLength = iSize;
		}

		if (!AddTruncateCommand(iSize))
		{
			return false;
		}
		miLength = iSize;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Seek(filePos iOffset, EFileSeekOrigin eOrigin)
{
	if (eOrigin == EFSO_SET)
	{
		miPosition = iOffset;
	}
	else if (eOrigin == EFSO_CURRENT)
	{
		miPosition += iOffset;
	}
	else if (eOrigin == EFSO_END)
	{
		miPosition = miLength + iOffset;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::IsOpen(void)
{
	return meFileMode != EFM_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Flush(void)
{
	return mpcBackingFile->Flush();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CLogFile::Delete(void)
{
	if (IsOpen())
	{
		return false;
	}

	ClearCommands();
	mbBackingFileExists = false;
	miBackingFileLength = 0;
	miLength = 0;
	return AddDeleteCommand() != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLogFile::GetFilename(void) const
{
	return mpcBackingFile->GetFilename();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLogFile::GetNumWrites(void)
{
	CLogFileCommand*	psCommand;
	size				iNumWrites;

	iNumWrites = 0;
	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		if (psCommand->IsWrite())
		{
			iNumWrites++;
		}
	}
	return iNumWrites;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogFileCommandWrite* CLogFile::GetWriteData(size iWrite)
{
	CLogFileCommand*	psCommand;
	size				iNumWrites;

	iNumWrites = 0;
	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		if (psCommand->IsWrite())
		{
			if (iNumWrites == iWrite)
			{
				return (CLogFileCommandWrite*)psCommand;
			}
			iNumWrites++;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CLogFile::GetWriteSize(size iIndex)
{
	CLogFileCommand*		psCommand;
	size					iNumWrites;
	CLogFileCommandWrite*	psWrite;

	iNumWrites = 0;
	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		if (psCommand->IsWrite())
		{
			if (iNumWrites == iIndex)
			{
				psWrite = (CLogFileCommandWrite*)psCommand;
				return psWrite->iSize;
			}
			iNumWrites++;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CLogFile::GetNumCommands(void)
{
	return mllcCommands.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::Print(CChars* psz)
{
	CLogFileCommand*			psCommand;
	CLogFileCommandWrite*		psWrite;
	CLogFileCommandOpen*		psOpen;
	CLogFileCommandTruncate*	psTruncate;
	size						uiShown;

	psz->Append("Log File [");
	GetSafeFilename(psz, mpcBackingFile);
	psz->Append("] Commands: ");
	psz->Append(mllcCommands.NumElements());
	psz->AppendNewLine();

	for (psCommand = (CLogFileCommand*)mllcCommands.GetHead(); psCommand; psCommand = (CLogFileCommand*)mllcCommands.GetNext(psCommand))
	{
		psz->Append("   ");
		psz->Append(psCommand->GetType());
		switch (psCommand->eCommand)
		{
		case LFC_Write:
			psWrite = (CLogFileCommandWrite*)psCommand;
			psz->Append(" (");
			psz->Append(psWrite->iPosition);
			psz->Append(", ");
			psz->Append(psWrite->iSize);
			psz->Append(") ");
			uiShown = (psWrite->iSize > 80) ? 80 : psWrite->iSize;
			psz->AppendData((char*)psWrite->GetData(), uiShown);
			break;
		case LFC_Open:
			psOpen = (CLogFileCommandOpen*)psCommand;
			psz->Append(" (");
			psz->Append((int)psOpen->eMode);
			psz->Append(")");
			break;
		case LFC_Truncate:
			psTruncate = (CLogFileCommandTruncate*)psCommand;
			psz->Append(" (");
			psz->Append(psTruncate->iSize);
			psz->Append(")");
			break;
		default:
			break;
		}
		psz->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CLogFile::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.AppendNewLine();
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each class of file over another is made so, with a type of its own.
CLogFile* LogFile(CAbstractFile* pcFile)
{
	CLogFile*	pcLogFile;
	CFileBasic	cFile;

	if (pcFile == NULL)
	{
		return NULL;
	}

	pcLogFile = NewMalloc<CLogFile>();
	if (pcLogFile == NULL)
	{
		//pcFile was given to it to free.
		cFile.Init(pcFile);
		cFile.Kill();
		return NULL;
	}
	pcLogFile->Init(pcFile);
	pcLogFile->mbBasicFileMustFree = true;
	return pcLogFile;
}

