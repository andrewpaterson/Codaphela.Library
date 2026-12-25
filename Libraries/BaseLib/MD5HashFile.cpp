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
f
** ------------------------------------------------------------------------ **/
#include "Logger.h"
#include "ConstructorCall.h"
#include "Chars.h"
#include "FileBasic.h"
#include "MD5HashFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::Init(CAbstractFile*	pcFile)
{
	CAbstractFile::Init();
	mbHashing = false;
	MD5Init(&msMD5Context);
	mpcFile = pcFile;
	mbResetMD5OnSeek = true;
	mbResetMD5OnOperationChange = true;
	meLastOp = LMD5OP_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::Kill(void)
{
	if (mpcFile->mbBasicFileMustFree)
	{
		SafeKill(mpcFile);
	}
	mpcFile = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Open(EFileMode eFileMode)
{
	bool	bResult;

	bResult = mpcFile->Open(eFileMode);
	if (bResult)
	{
		StartHashing();
	}
	else
	{
		mbHashing = false;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Close()
{
	bool	iResult;

	StopHashing();
	iResult = mpcFile->Close();
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::StopHashing(void)
{
	if (IsOpen())
	{
		if (mbHashing)
		{
			MD5Final(&msMD5Context);
			mbHashing = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::StartHashing(void)
{
	if (IsOpen())
	{
		MD5Init(&msMD5Context);
		mbHashing = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::IsOpen(void)
{
	return mpcFile->IsOpen();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMD5HashFile::Read(void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize		iSuccessfulCount;
	lsize		iSuccessfulBytes;

	if (mbResetMD5OnOperationChange)
	{
		if (meLastOp != LMD5OP_Read)
		{
			StartHashing();
		}
	}
	meLastOp = LMD5OP_Read;

	iSuccessfulCount = mpcFile->Read(pvBuffer, iSize, iCount);
	if (iSuccessfulCount > 0)
	{
		iSuccessfulBytes = iSuccessfulCount * iSize;
		HashBytes((uint8*)pvBuffer, iSuccessfulBytes);
	}
	return iSuccessfulCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMD5HashFile::Write(const void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize		iSuccessfulCount;
	lsize		iSuccessfulBytes;

	if (mbResetMD5OnOperationChange)
	{
		if (meLastOp != LMD5OP_Write)
		{
			StartHashing();
		}
	}
	meLastOp = LMD5OP_Write;

	iSuccessfulCount = mpcFile->Write(pvBuffer, iSize, iCount);
	if (iSuccessfulCount != 0)
	{
		iSuccessfulBytes = iSuccessfulCount * iSize;
		HashBytes((uint8*)pvBuffer, iSuccessfulBytes);
	}
	return iSuccessfulCount;
}


//////////////////////////////////////////////////////////////////////////
//
// MD5Update counts its bytes in 32 bits, and a Read or a Write can be of more.
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::HashBytes(uint8* puiBytes, lsize uiBytes)
{
	uint32	uiPiece;

	while (uiBytes > 0)
	{
		uiPiece = (uiBytes > MD5_HASH_PIECE) ? MD5_HASH_PIECE : (uint32)uiBytes;
		MD5Update(&msMD5Context, puiBytes, uiPiece);
		puiBytes = (uint8*)RemapSinglePointer(puiBytes, uiPiece);
		uiBytes -= uiPiece;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Seek(filePos iOffset, EFileSeekOrigin eSeekOrigin)
{
	if (mbResetMD5OnSeek)
	{
		StartHashing();
	}
	return mpcFile->Seek(iOffset, eSeekOrigin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CMD5HashFile::Tell(void)
{
	return mpcFile->Tell();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CMD5HashFile::Size(void)
{
	return mpcFile->Size();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Truncate(filePos iSize)
{
	return gcLogger.Error2(__METHOD__, " Cannot truncate Hash Files.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Flush(void)
{
	return mpcFile->Flush();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMD5HashFile::Delete(void)
{
	if (IsOpen())
	{
		return false;
	}

	return mpcFile->Delete();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMD5HashFile::GetFilename(void) const
{
	if (mpcFile)
	{
		return mpcFile->GetFilename();
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::ResetHash(void)
{
	StartHashing();
	meLastOp = LMD5OP_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::CopyContextToDest(SMD5Context* psDestContext)
{
	memcpy(psDestContext, &msMD5Context, sizeof(SMD5Context));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::CopyContextFromSource(SMD5Context* psSourceContext)
{
	memcpy(&msMD5Context, psSourceContext, sizeof(SMD5Context));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::CopyDigestToDest(void* pvDest)
{
	memcpy(pvDest, msMD5Context.digest, 16);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMD5HashFile::Dump(void)
{
	CChars	sz;

	sz.Init();
	sz.AppendHexLoHi(msMD5Context.digest, 16);
	sz.AppendNewLine();
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each class of file over another is made so, with a type of its own.
CMD5HashFile* MD5HashFile(CAbstractFile* pcFile)
{
	CMD5HashFile*	pcHashFile;
	CFileBasic		cFile;

	if (pcFile == NULL)
	{
		return NULL;
	}

	pcHashFile = NewMalloc<CMD5HashFile>();
	if (pcHashFile == NULL)
	{
		//pcFile was given to it to free.
		cFile.Init(pcFile);
		cFile.Kill();
		return NULL;
	}
	pcHashFile->Init(pcFile);
	pcHashFile->mbBasicFileMustFree = true;
	return pcHashFile;
}

