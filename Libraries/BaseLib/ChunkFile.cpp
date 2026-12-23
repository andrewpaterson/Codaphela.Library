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
#include "ChunkFile.h"
#include "MD5HashFile.h"
#include "Logger.h"
#include "ChunkFileGeneral.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CChunkFile::_Init(void)
{
	mpcHashFile = NULL;
	mcChunkStack.Init();
	mmsziNames._Init();
	muiIndicesRead = 0;
	memset(&msHeader, 0, sizeof(SChunkFileHeader));
	miLastName = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CChunkFile::Init(CAbstractFile* pcFile)
{
	_Init();
	CFileBasic::Init(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//																		//
// Writes an MD5 hash of each chunk and of the chunk names into their	//
// headers (GetMD5Hash).  Reading doesn't check them.					//
//																		//
//////////////////////////////////////////////////////////////////////////
void CChunkFile::InitHashed(CAbstractFile* pcFile)
{
	_Init();
	mpcHashFile = MD5HashFile(pcFile);
	CFileBasic::Init(mpcHashFile);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CChunkFile::Kill(void)
{
	CFileBasic::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteOpen(void)
{
	return WriteOpen(0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteOpen(chunkName iUserID)
{
	mcChunkStack.Init();
	mmsziNames.Init();
	msHeader.WriteInit(iUserID);
	miLastName = CFN_Error;
	muiIndicesRead = 0;

	if (!CFileBasic::Open(EFM_Write_Replace))
	{
		KillChunkStack();
		return gcLogger.Error2(__METHOD__, " Could not create chunk file [", GetFilename(), "].", NULL);
	}

	if (!WriteBasic(&msHeader, sizeof(SChunkFileHeader)))
	{
		CFileBasic::Close();
		KillChunkStack();
		return gcLogger.Error2(__METHOD__, " Could not write chunk file [", GetFilename(), "] header.", NULL);
	}

	if (!WriteChunkBegin())
	{
		CFileBasic::Close();
		KillChunkStack();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteBasic(const void* pvSource, lsize uiSize)
{
	lsize		iFilePos;

	iFilePos = CFileBasic::Write(pvSource, uiSize, 1);
	return iFilePos == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the file's own chunk can still be open.  The file is closed and the
// chunks freed whether or not it could be finished.
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteClose(void)
{
	bool	bResult;

	bResult = true;
	if (mcChunkStack.NumElements() != 1)
	{
		bResult = gcLogger.Error2(__METHOD__, " Chunk file [", GetFilename(), "] has a chunk that was begun and not ended.", NULL);
	}

	if (bResult)
	{
		bResult = WriteChunkEnd(CFN_Chunk);
	}
	if (bResult)
	{
		if (mpcHashFile)
		{
			mpcHashFile->ResetHash();
		}
		bResult = WriteChunkNames();
	}
	if (bResult)
	{
		if (mpcHashFile)
		{
			mpcHashFile->StopHashing();
			mpcHashFile->CopyDigestToDest(msHeader.macMD5Hash);
		}
		CFileBasic::Seek(0);
		bResult = CFileBasic::WriteData(&msHeader, sizeof(SChunkFileHeader));
		CFileBasic::Seek(0, EFSO_END);
	}

	if (!CFileBasic::Close())
	{
		bResult = false;
	}
	KillChunkStack();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadOpen(void)
{

	mcChunkStack.Init();
	mmsziNames.Init();
	msHeader.miChunkNamesPos = -1;
	miLastName = CFN_Error;
	muiIndicesRead = 0;

	ReturnOnFalse(CFileBasic::Open(EFM_Read));
	ReturnOnFalse(CFileBasic::Read(&msHeader, sizeof(SChunkFileHeader), 1));
	if (msHeader.muiMagic != CHUNK_HEADER_MAGIC)
	{
		return false;
	}

	ReturnOnFalse(ReadChunkNames());

	CFileBasic::Seek(sizeof(SChunkFileHeader));
	return __PrivateReadChunkBegin();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadClose(void)
{
	bool	bResult;

	bResult = CFileBasic::Close();
	KillChunkStack();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
// Frees the chunks still on the stack (each has its index) and the names.
//																		//
//////////////////////////////////////////////////////////////////////////
void CChunkFile::KillChunkStack(void)
{
	size	i;
	size	uiNumElements;

	uiNumElements = mcChunkStack.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		mcChunkStack.Get(i)->cChunkIndex.Kill();
	}
	mcChunkStack.Kill();
	mmsziNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteChunkBegin(void)
{
	filePos					iFilePos;
	CChunkStackElement*		psElement;

	iFilePos = CFileBasic::GetFilePos();
	psElement = mcChunkStack.Tail();

	//This will only be NULL when WriteChunkBegin is called by WriteOpen.
	if (psElement)
	{
		psElement->bContainsChunks = true;
		if (mpcHashFile)
		{
			mpcHashFile->CopyContextToDest(&psElement->sMD5Context); //Save the files current MD5 hash to the chunk which contains the new chunk
		}
	}

	psElement = mcChunkStack.Push();
	if (psElement == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Could not write chunk file [", GetFilename(), "] chunk: its stack could not grow.", NULL);
	}
	psElement->Init(iFilePos);
	if (!WriteBasic(&psElement->sHeader, sizeof(CChunkHeader)))  //This write is ignored from a hashing point of view.
	{
		return gcLogger.Error2(__METHOD__, " Could not write chunk file [", GetFilename(), "] chunk header.", NULL);
	}

	if (mpcHashFile)
	{
		mpcHashFile->StartHashing(); //Reset the files current MD5 hash for the new chunk.
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteChunkEnd(const char* szChunkName)
{
	chunkName*	piName;
	chunkName	iName;

	piName = (chunkName*)mmsziNames.CMapStringTemplate::Get(szChunkName);
	if (!piName)
	{
		miLastName++;
		mmsziNames.Put(szChunkName, miLastName);
		iName = miLastName;
	}
	else
	{
		iName = *piName;
	}

	return WriteChunkEnd(iName);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteChunkEnd(chunkName iChunkName)
{
	filePos					iFilePos;
	CChunkStackElement*		psElement;
	CChunkStackElement*		psParent;
	SChunkIndex*			psIndexParent;
	size					uiNumElements;

	iFilePos = CFileBasic::GetFilePos();
	psElement = mcChunkStack.Tail();
	uiNumElements = mcChunkStack.NumElements();
	if (uiNumElements > 1)
	{
		psParent = mcChunkStack.SafeGet(uiNumElements - 2);
	}
	else
	{
		psParent = NULL;
	}

	//How can there ever not be an element?
	if (psElement)
	{
		psElement->sHeader.miChunkSize = iFilePos - psElement->iChunkHeaderPos - sizeof(CChunkHeader);
		psElement->sHeader.miName = iChunkName;

		if (mpcHashFile)
		{
			mpcHashFile->StopHashing();
			mpcHashFile->CopyDigestToDest(psElement->sHeader.macMD5Hash);
		}
		if (psElement->bContainsChunks)
		{
			psElement->sHeader.miChunkIndexPos = iFilePos;
		}

		if (psParent)
		{
			psIndexParent = psParent->cChunkIndex.mcChunkIndices.Add();
			if (psIndexParent == NULL)
			{
				return false;
			}
			psIndexParent->Init(psElement->iChunkHeaderPos + sizeof(CChunkHeader), iChunkName, psElement->sHeader.miChunkSize);
		}

		CFileBasic::Seek(psElement->iChunkHeaderPos, EFSO_SET);
		ReturnOnFalse(WriteBasic(&psElement->sHeader, sizeof(CChunkHeader)));

		CFileBasic::Seek(0, EFSO_END);

		if (psElement->bContainsChunks)
		{
			ReturnOnFalse(psElement->cChunkIndex.mcChunkIndices.Write(this));
		}
		psElement->cChunkIndex.Kill();
		mcChunkStack.Pop();

		psElement = mcChunkStack.Tail();
		if (psElement)
		{
			if (mpcHashFile)
			{
				mpcHashFile->StartHashing();
				mpcHashFile->CopyContextFromSource(&psElement->sMD5Context);
			}
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::WriteChunkNames(void)
{
	msHeader.miChunkNamesPos = CFileBasic::GetFilePos();

	return mmsziNames.Write(this);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::SeekStart(void)
{
	CFileBasic::Seek(sizeof(SChunkFileHeader));
	return __PrivateReadChunkBegin();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::__PrivateReadChunkBegin(void)
{
	CChunkStackElement*		psElement;
	bool					bResult;

	psElement = mcChunkStack.Push();
	psElement->iChunkHeaderPos = CFileBasic::GetFilePos();
	ReturnOnFalse(CFileBasic::Read(&psElement->sHeader, sizeof(CChunkHeader), 1));

	psElement->cChunkIndex.ReadInit();

	if (psElement->sHeader.muiMagic != CHUNK_HEADER_MAGIC)
	{
		return false;
	}

	if (psElement->sHeader.miChunkIndexPos != -1)
	{
		psElement->bContainsChunks = true;
	}
	else
	{
		psElement->bContainsChunks = false;
	}
	if (psElement->bContainsChunks)
	{
		bResult = __PrivateReadChunkIndex(psElement->sHeader.miChunkIndexPos, &psElement->cChunkIndex);
		if (!bResult)
		{
			return false;
		}
		bResult = CFileBasic::Seek(psElement->iChunkHeaderPos + sizeof(CChunkHeader), EFSO_SET);
		if (!bResult)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::__PrivateReadChunkIndex(filePos iIndexPos, CChunkIndex* pcIndex)
{
	muiIndicesRead++;
	CFileBasic::Seek(iIndexPos, EFSO_SET);
	return pcIndex->mcChunkIndices.Read(this);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CChunkFile::FindFirstChunkWithID(chunkName iName)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			return psElement->cChunkIndex.FindFirstChunkWithName(iName);
		}
	}
	return CHUNK_FILE_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CChunkFile::FindFirstChunkWithName(const char* szName)
{
	chunkName*	piName;

	piName = (chunkName*)mmsziNames.CMapStringTemplate::Get(szName);
	if (piName)
	{
		return FindFirstChunkWithID(*piName);
	}
	else
	{
		return CHUNK_FILE_NOT_FOUND;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CChunkFile::FindNextChunkWithName(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			return psElement->cChunkIndex.FindNextChunkWithName();
		}
	}
	return CHUNK_FILE_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CChunkFile::GetNumChunksWithID(chunkName iName)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			return psElement->cChunkIndex.GetNumChunksWithName(iName);
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CChunkFile::GetNumChunks(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			return psElement->cChunkIndex.mcChunkIndices.NumElements();
		}
	}
	return CFN_Error;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
chunkName CChunkFile::GetTailChunkNameIndex(lsize iChunkNum)
{
	SChunkIndex*			psIndex;
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			psIndex = psElement->cChunkIndex.mcChunkIndices.SafeGet(iChunkNum);
			if (psIndex)
			{
				return psIndex->miName;
			}
		}
	}
	return CFN_Error;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkBegin(const char* szName)
{
	lsize					iChunkNum;
	CChunkStackElement*		psElement;
	SChunkIndex*			psIndex;

	iChunkNum = FindFirstChunkWithName(szName);
	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		psIndex = psElement->cChunkIndex.mcChunkIndices.SafeGet(iChunkNum);
		if (psIndex)
		{
			CFileBasic::Seek(psIndex->miChunkDataPos - sizeof(CChunkHeader), EFSO_SET);
			return __PrivateReadChunkBegin();
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkBegin(lsize iChunkIndex)
{
	CChunkStackElement*		psElement;
	SChunkIndex*			psIndex;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		psIndex = psElement->cChunkIndex.mcChunkIndices.SafeGet(iChunkIndex);
		if (psIndex)
		{
			CFileBasic::Seek(psIndex->miChunkDataPos - sizeof(CChunkHeader), EFSO_SET);
			return __PrivateReadChunkBegin();
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkEnd(void)
{
	CChunkStackElement*		psElement;
	filePos					iSeekPos;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		if (psElement->bContainsChunks)
		{
			iSeekPos = psElement->sHeader.miChunkIndexPos;
			iSeekPos += psElement->cChunkIndex.mcChunkIndices.ByteSize() + sizeof(uint32)*2 + sizeof(uint32)*3 + sizeof(uint32);  //Howw is this caclulated?  Sizes are four bytes in files.
		}
		else
		{
			iSeekPos = psElement->iChunkHeaderPos;
			iSeekPos += psElement->sHeader.miChunkSize;
		}
		CFileBasic::Seek(iSeekPos, EFSO_SET);
		psElement->cChunkIndex.Kill();
		mcChunkStack.Pop();
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkEnd(size iNumChunksToEnd)
{
	size		i;
	bool		bResult;

	bResult = true;
	for (i = 0; i < iNumChunksToEnd; i++)
	{
		bResult &= ReadChunkEnd();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkNames(void)
{
	chunkName*		piVal;
	chunkName		iMax;
	bool			bResult;
	SMapIterator	sIter;

	CFileBasic::Seek(msHeader.miChunkNamesPos);

	mmsziNames.Kill();
	bResult = mmsziNames.Read(this);
	if (!bResult)
	{
		return false;
	}

	iMax = CFN_Error;
	bResult = mmsziNames.StartIteration(&sIter, NULL, NULL, (void**)&piVal, NULL);
	while (bResult)
	{
		if (*piVal > iMax)
		{
			iMax = *piVal;
		}
		bResult = mmsziNames.Iterate(&sIter, NULL, NULL, (void**)&piVal, NULL);
	}
	miLastName = iMax;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
chunkName CChunkFile::GetUserID(void)
{
	return msHeader.miUserID;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CChunkFile::GetMD5Hash(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		return psElement->sHeader.macMD5Hash;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ContainsChunks(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		return psElement->bContainsChunks;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CChunkFile::StackDepth(void)
{
	return mcChunkStack.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CChunkFile::NumIndicesRead(void) const
{
	return muiIndicesRead;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
filePos CChunkFile::ChunkSize(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		return psElement->sHeader.miChunkSize;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
filePos CChunkFile::ChunkStart(void)
{
	CChunkStackElement*		psElement;

	psElement = mcChunkStack.Tail();
	if (psElement)
	{
		return psElement->iChunkHeaderPos + sizeof(CChunkHeader);
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CChunkFile::GetTailChunkNameForIndex(lsize iIndex)
{
	chunkName	iName;

	iName = GetTailChunkNameIndex(iIndex);
	if (iName == CFN_Error)
	{
		return NULL;
	}

	return mmsziNames.GetWithValue(iName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChunkFile::ReadChunkEndAll(void)
{
	size		i;
	size		uiNumElements;

	if (mcChunkStack.NumElements() > 0)
	{
		uiNumElements = mcChunkStack.NumElements();
		for (i = 1; i < uiNumElements; i++)
		{
			mcChunkStack.Get(i)->cChunkIndex.Kill();
		}
		mcChunkStack.SetUsedElements(1);
		return true;
	}
	else
	{
		return false;
	}
}

