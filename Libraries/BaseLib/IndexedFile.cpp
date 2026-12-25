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
#include "DataTypes.h"
#include "StackMemory.h"
#include "MapHelper.h"
#include "Logger.h"
#include "LogString.h"
#include "PointerRemapper.h"
#include "IndexedFile.h"
#include "ArrayBit.h"


//How much of an emptied data ReadFirstEmpty looks at.
#define INDEXED_FILE_EMPTY_CHECK_SIZE	64


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Init(CDurableFileController* pcDurableFileControl, size uiFileIndex, const char* szFilename, const char* szRewriteName, lsize uiDataSize, uint32 uiFileNum)
{
	muiFileIndex = uiFileIndex;
	muiDataSize = uiDataSize;
	muiFileNumber = uiFileNum;
	miNumEmpties = 0;
	muiFirstEmpty = INDEXED_FILE_NOT_FOUND;
	mbEmptiesChanged = false;

	if (!mcFile.Init(pcDurableFileControl, szFilename, szRewriteName))
	{
		miNumDatas = 0;
		return false;
	}
	miNumDatas = CalculateNumDatas();
	return miNumDatas >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFile::Kill(void)
{
	mcFile.Kill();
	miNumDatas = 0;
	miNumEmpties = 0;
	muiFirstEmpty = INDEXED_FILE_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CIndexedFile::CalculateNumDatas(void)
{
	filePos		iFileLength;

	iFileLength = mcFile.Size();
	if (iFileLength == -1)
	{
		return -1;
	}

	if (iFileLength % muiDataSize != 0)
	{
		//Log this error properly.
		return -1;
	}

	return (iFileLength / muiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::IsFull(void) const
{
	if (muiFirstEmpty != INDEXED_FILE_NOT_FOUND)
	{
		return false;
	}
	return miNumDatas >= 0xffffff;  //16 million.
}


//////////////////////////////////////////////////////////////////////////
//
// The emptied datas as the list file has them.  False, and none is used again,
// if the file can't have them, or the first of them isn't one: a store from
// before they were used again may have anything there.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::SetEmpties(uint32 uiFirstEmpty, uint32 uiNumEmpties)
{
	uint32	uiNext;

	muiFirstEmpty = uiFirstEmpty;
	miNumEmpties = uiNumEmpties;
	mbEmptiesChanged = false;
	if ((uiFirstEmpty == INDEXED_FILE_NOT_FOUND) && (uiNumEmpties == 0))
	{
		return true;
	}
	if ((miNumEmpties < miNumDatas) && ReadFirstEmpty(&uiNext))
	{
		return true;
	}
	ForgetEmpties();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::TakeEmptiesChanged(void)
{
	bool	bChanged;

	bChanged = mbEmptiesChanged;
	mbEmptiesChanged = false;
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file has nothing in it and nothing waiting to be written, so
// that its place in the list can be given to a file of another size.  One
// emptied in this bracket waits for the next: its deletion is in its log.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::CanBeReplaced(void)
{
	return (miNumDatas == 0) && !mcFile.TestGetOpenedSinceBegin();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the datas have room for the index of the next emptied one.  Those of
// a file without are left empty when they are deleted, and never used again.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::KeepsEmpties(void) const
{
	return muiDataSize >= sizeof(uint32);
}


//////////////////////////////////////////////////////////////////////////
//
// The emptied datas are left empty and never used again.
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFile::ForgetEmpties(void)
{
	muiFirstEmpty = INDEXED_FILE_NOT_FOUND;
	miNumEmpties = 0;
	mbEmptiesChanged = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the first emptied data, for a write to use: INDEXED_FILE_NOT_FOUND if
// there is none.  One that doesn't look emptied means that the list is damaged,
// and could name a data in use.  Then the list is dropped and the file grows.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIndexedFile::TakeEmpty(void)
{
	uint32	uiEmpty;
	uint32	uiNext;

	uiEmpty = muiFirstEmpty;
	if (uiEmpty == INDEXED_FILE_NOT_FOUND)
	{
		return INDEXED_FILE_NOT_FOUND;
	}
	if (!ReadFirstEmpty(&uiNext))
	{
		gcLogger.Error2(__METHOD__, " Data [", SizeToString((size)uiEmpty), "] of file [", GetFilename(), "] should be empty and isn't.  The file's emptied datas won't be used again.", NULL);
		ForgetEmpties();
		return INDEXED_FILE_NOT_FOUND;
	}

	muiFirstEmpty = uiNext;
	miNumEmpties--;
	mbEmptiesChanged = true;
	return uiEmpty;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads which data is the next emptied one after the first.  False if the
// first doesn't look like an emptied data, or doesn't agree with their count.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::ReadFirstEmpty(uint32* puiNext)
{
	uint8	auiData[INDEXED_FILE_EMPTY_CHECK_SIZE];
	size	uiSize;
	size	i;

	uiSize = (size)MinDataSize(muiDataSize, INDEXED_FILE_EMPTY_CHECK_SIZE);
	if (!KeepsEmpties() || !ReadPart(muiFirstEmpty, auiData, uiSize))
	{
		return false;
	}
	for (i = sizeof(uint32); i < uiSize; i++)
	{
		if (auiData[i] != INDEX_FILE_EMPTY_CHAR)
		{
			return false;
		}
	}

	memcpy(puiNext, auiData, sizeof(uint32));
	if (*puiNext == INDEXED_FILE_NOT_FOUND)
	{
		return miNumEmpties == 1;
	}
	return (miNumEmpties > 1) && (*puiNext < miNumDatas);
}


//////////////////////////////////////////////////////////////////////////
//
// Clears the bit of each emptied data that can be used again.  False if one's
// is clear already, as one deleted twice is in the list twice.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::ClearEmpties(CArrayBit* pab)
{
	uint32	uiEmpty;
	filePos	i;

	uiEmpty = muiFirstEmpty;
	for (i = 0; i < miNumEmpties; i++)
	{
		if ((uiEmpty >= miNumDatas) || !pab->Get(uiEmpty))
		{
			return false;
		}
		pab->Set(uiEmpty, false);
		if (!ReadPart(uiEmpty, &uiEmpty, sizeof(uint32)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every data is an emptied one, by going through them: their count
// alone would be wrong if one was deleted twice.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::AreAllEmpties(void)
{
	CArrayBit	ab;
	filePos		i;
	bool		bAll;

	ab.Init();
	for (i = 0; i < miNumDatas; i++)
	{
		ab.Add(true);
	}
	bAll = ClearEmpties(&ab) && (ab.CountSet() == 0);
	ab.Kill();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing in it is in use: the file is deleted when the bracket ends, unless
// something is written to it first.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::DeleteFile(void)
{
	ForgetEmpties();
	miNumDatas = 0;
	return mcFile.DeleteAtCommit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CIndexedFile::Write(const void* pvData)
{
	uint32	uiEmpty;

	uiEmpty = TakeEmpty();
	if (uiEmpty == INDEXED_FILE_NOT_FOUND)
	{
		return Write(pvData, 1);
	}
	if (!Write(uiEmpty, pvData, 1))
	{
		return INDEXED_FILE_WRITE_ERROR;
	}
	return uiEmpty;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Write(filePos iIndex, const void* pvData)
{
	return Write(iIndex, pvData, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CIndexedFile::Write(const void* pvData, lsize uiCount)
{
	filePos		iFilePos;
	lsize		uiWritten;
	filePos		iDataIndex;

	if (uiCount == 0)
	{
		return 0;
	}

	iFilePos = mcFile.Size();
	if ((iFilePos < 0) || ((iFilePos % muiDataSize) != 0))
	{
		return INDEXED_FILE_WRITE_ERROR;
	}

	uiWritten = mcFile.Write(EFSO_END, 0, pvData, muiDataSize, uiCount);
	if (uiWritten != uiCount)
	{
		return INDEXED_FILE_WRITE_ERROR;
	}

	miNumDatas += uiCount;

	iDataIndex = iFilePos / muiDataSize;
	if (iDataIndex < MAX_UINT32)
	{
		return iDataIndex;
	}
	return INDEXED_FILE_WRITE_ERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Write(filePos iIndex, const void* pvData, lsize uiCount)
{
	lsize		uiWritten;
	filePos		iFileLengh;
	filePos		iPosition;

	if (uiCount == 0)
	{
		return false;
	}

	iPosition = iIndex * muiDataSize;
	uiWritten = mcFile.Write(EFSO_SET, iPosition, pvData, muiDataSize, uiCount);
	if (uiWritten != uiCount)
	{
		return false;
	}

	if (iIndex + (filePos)uiCount > miNumDatas)
	{
		iFileLengh = mcFile.Size();
		miNumDatas = iFileLengh / muiDataSize;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Read(filePos iIndex, void* pvData)
{
	return Read(iIndex, pvData, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Read(filePos iIndex, void* pvData, lsize uiCount)
{
	lsize		iRead;
	filePos		iPosition;

	if (uiCount == 0)
	{
		return false;
	}
	if (iIndex + (filePos)uiCount > miNumDatas)
	{
		return false;
	}

	iPosition = iIndex * muiDataSize;
	iRead = mcFile.Read(EFSO_SET, iPosition, pvData, muiDataSize, uiCount);
	return iRead == uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::ReadPart(filePos iIndex, void* pvData, lsize uiMaxSize)
{
	lsize		iRead;
	filePos		iPosition;
	lsize		uiSize;

	if (iIndex + 1 > miNumDatas)
	{
		return false;
	}

	uiSize = MinDataSize(muiDataSize, uiMaxSize);
	if (uiSize == 0)
	{
		return true;
	}

	iPosition = iIndex * muiDataSize;
	iRead = mcFile.Read(EFSO_SET, iPosition, pvData, uiSize, 1);
	return iRead == 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Delete(filePos iIndex)
{
	return Delete(iIndex, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFile::Delete(filePos iIndex, lsize uiCount)
{
	lsize				uiWritten;
	filePos				iPosition;
	void*				pvData;
	CStackMemory<2 KB>	cTemp;
	lsize				uiChunkCount;
	lsize				uiChunk;
	lsize				i;

	if (uiCount == 0)
	{
		return false;
	}

	if (iIndex + (filePos)uiCount > miNumDatas)
	{
		if (miNumDatas <= iIndex)
		{
			return true;
		}
		uiCount = (lsize)(miNumDatas - iIndex);
	}

	//The datas are blanked a stack buffer's worth (at least one data) at a time.
	uiChunkCount = (lsize)(2 KB) / muiDataSize;
	if (uiChunkCount == 0)
	{
		uiChunkCount = 1;
	}
	if (uiChunkCount > uiCount)
	{
		uiChunkCount = uiCount;
	}

	pvData = cTemp.Init(uiChunkCount * muiDataSize);
	if (pvData == NULL)
	{
		cTemp.Kill();
		return false;
	}
	memset(pvData, INDEX_FILE_EMPTY_CHAR, uiChunkCount * muiDataSize);
	iPosition = iIndex * muiDataSize;
	while (uiCount > 0)
	{
		uiChunk = (uiCount < uiChunkCount) ? uiCount : uiChunkCount;
		if (KeepsEmpties())
		{
			for (i = 0; i < uiChunk; i++)
			{
				memcpy(RemapSinglePointer(pvData, (ptrdiff)(i * muiDataSize)), &muiFirstEmpty, sizeof(uint32));
				muiFirstEmpty = (uint32)(iIndex + i);
			}
			miNumEmpties += uiChunk;
			mbEmptiesChanged = true;
		}
		uiWritten = mcFile.Write(EFSO_SET, iPosition, pvData, muiDataSize, uiChunk);
		if (uiWritten != uiChunk)
		{
			ForgetEmpties();
			cTemp.Kill();
			return false;
		}
		iIndex += uiChunk;
		iPosition += (filePos)uiChunk * muiDataSize;
		uiCount -= uiChunk;
	}
	cTemp.Kill();

	if (miNumEmpties < miNumDatas)
	{
		return true;
	}
	if (AreAllEmpties())
	{
		return DeleteFile();
	}
	ForgetEmpties();
	return gcLogger.Error2(__METHOD__, " A data of file [", GetFilename(), "] was deleted twice.  The file's emptied datas won't be used again.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileBasic*	CIndexedFile::DumpGetPrimaryFile(void)
{
	return mcFile.DumpGetPrimaryFile();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFile::Dump(void)
{
	CChars			sz;
	uint64			i;
	filePos			iPos;
	char			pvData[80];
	size			uiReadSize;
	CFileBasic*		pcFile;
	filePos			iNumDatas;

	pcFile = mcFile.DumpGetPrimaryFile();
	iNumDatas = pcFile->Size() / muiDataSize;

	sz.Init();
	sz.Append("File Descriptor (");
	sz.Append(muiFileIndex);
	sz.Append(")\n------------------\n");
	sz.Append("Primary Name: ");
	sz.Append(mcFile.GetFilename());
	sz.AppendNewLine();
	sz.Append("Rewrite Name: ");
	sz.Append(mcFile.GetRewriteName());
	sz.AppendNewLine();
	sz.Append("Durable: ");
	sz.AppendBool(mcFile.IsDurable());
	sz.AppendNewLine();
	sz.Append("Datas (A:");
	sz.Append(miNumDatas);
	sz.Append(", D:");
	sz.Append(iNumDatas);
	sz.Append(", E:");
	sz.Append(miNumEmpties);
	sz.Append(")\n\n");
	sz.Append("Data\n----\n");

	uiReadSize = 80;
	if (muiDataSize < uiReadSize)
	{
		uiReadSize = (size)muiDataSize;
	}

	iPos = mcFile.Tell();
	for (i = 0; i < (uint64)iNumDatas; i++)
	{
		if (!pcFile->Seek(i * muiDataSize, EFSO_SET) || !pcFile->ReadData(pvData, uiReadSize))
		{
			sz.Append("Could not be read.\n");
			break;
		}
		sz.AppendData(pvData, uiReadSize);
		sz.AppendNewLine();
	}
	sz.AppendNewLine();

	pcFile->Seek(iPos, EFSO_SET);
	sz.Dump();
	sz.Kill();

	mcFile.Dump();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CIndexedFile::GetUsedDataIndices(CArrayBit* pab)
{
	CStackMemory<2 KB>	cCompare;
	CStackMemory<2 KB>	cData;
	void*				pvCompare;
	uint64				i;
	void*				pv;
	bool				bUsed;
	filePos				iUsed;

	pvCompare = cCompare.Init(muiDataSize);
	pv = cData.Init(muiDataSize);
	if ((pvCompare == NULL) || (pv == NULL))
	{
		cData.Kill();
		cCompare.Kill();
		return -1;
	}
	memset(pvCompare, INDEX_FILE_EMPTY_CHAR, muiDataSize);

	iUsed = 0;
	for (i = 0; i < (uint64)miNumDatas; i++)
	{
		if (!Read(i, pv))
		{
			cData.Kill();
			cCompare.Kill();
			return -1;
		}

		bUsed = memcmp(pv, pvCompare, muiDataSize) != 0;
		pab->Add(bUsed);

		if (bUsed)
		{
			iUsed++;
		}
	}
	cData.Kill();
	cCompare.Kill();

	//Those that can be used again have an index in them.
	if (!ClearEmpties(pab))
	{
		return -1;
	}
	return iUsed - miNumEmpties;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedFile::GetFileIndex(void) const { return muiFileIndex; }
uint32 CIndexedFile::GetFileNumber(void) const { return muiFileNumber; }
bool CIndexedFile::IsFileIndex(size uiFileIndex) { return muiFileIndex == uiFileIndex; }
const char* CIndexedFile::GetFilename(void) const { return mcFile.GetFilename(); }
const char* CIndexedFile::GetRewriteName(void) const { return mcFile.GetRewriteName(); }
lsize CIndexedFile::GetDataSize(void) const { return muiDataSize; }
filePos	CIndexedFile::NumDatas(void) const { return miNumDatas; }
filePos	CIndexedFile::NumEmpties(void) const { return miNumEmpties; }
uint32 CIndexedFile::GetFirstEmpty(void) const { return muiFirstEmpty; }
filePos	CIndexedFile::GetFileSize(void) { return mcFile.Size(); };

