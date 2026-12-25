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
#include "DataTypes.h"
#include "PointerRemapper.h"
#include "GlobalMemory.h"
#include "FilePathBuilder.h"
#include "IndexedFiles.h"


//The largest record: its descriptor keeps its size in 32 bits (SIndexedFileDataDescriptor::uiDataSize).
#define MAX_INDEXED_FILE_DATA_SIZE	MAX_UINT32


//A data file's entry in the list file.  Every build writes the same bytes, so the fields are of fixed width and what a
//64 bit build pads them with is named.
struct SIndexedFileDescriptor
{
	uint32	uiFileIndex;
	uint32	uiFirstEmpty;	//The index of the first emptied data that can be used again, and 1 more; 0 if there is none.
	uint64	uiDataSize;
	uint32	uiFileNum;
	uint32	uiNumEmpties;	//How many datas are emptied.  A store from before they were used again has 0 for both.
};

static_assert(sizeof(SIndexedFileDescriptor) == 24, "SIndexedFileDescriptor is written to the list files: every build's must be the same.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, const char* szDataExtension, const char* szDescriptorName, const char* szDescriptorRewrite)
{
	CFilePathBuilder	cPathName;
	CFilePathBuilder	cPathRewrite;
	const char*			szPathName;
	const char*			szPathRewrite;
	CFileUtil			cFileUtil;
	bool				bResult;

	mpcDurableFileControl = pcDurableFileControl;
	bResult = cFileUtil.InitPath(&mszDataExtension, szDataExtension);
	bResult = cFileUtil.InitPath(&mszSubDirectory, szSubDirectory) && bResult;
	mcFiles.Init();

	szPathName = cPathName.Build(NullToEmpty(szSubDirectory), szDescriptorName, NULL);
	szPathRewrite = cPathRewrite.Build(NullToEmpty(szSubDirectory), szDescriptorRewrite, NULL);
	//Without the backup's name the file would take its own for it.
	bResult = mcFileDescriptors.Init(mpcDurableFileControl, (szPathRewrite != NULL) ? szPathName : NULL, szPathRewrite) && bResult;
	cPathName.Kill();
	cPathRewrite.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::Kill(void)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	size			uiNumElements;

	if (mpcDurableFileControl->IsBegun())
	{
		return gcLogger.Error2(__METHOD__, " DurableFileController.End must called before Kill.", NULL);
	}

	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		pcIndexedFile->Kill();
	}
	mcFiles.Kill();

	mcFileDescriptors.Kill();
	mszSubDirectory.Kill();
	mszDataExtension.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::ReadIndexedFileDescriptors(void)
{
	filePos						iFileSize;
	bool						bResult;
	size						i;
	int64						iNumFiles;
	SIndexedFileDescriptor*		pasFileDescriptors;
	CIndexedFile*				pcIndexedFile;
	char						szDataFilename[MAX_DIRECTORY_LENGTH];
	char						szDataRewriteName[MAX_DIRECTORY_LENGTH];
	lsize						iRead;
	size						uiRemainder;
	lsize						uiFileSize;
	size						uiNumFiles;
	lsize						uiDataSize;

	if (!mpcDurableFileControl->IsBegun())
	{
		gcLogger.Error2(__METHOD__, " Cannot read descriptors if the Durable Controller is not begun.", NULL);
		return false;
	}

	if (mcFiles.NumElements() != 0)
	{
		//Don't read.  Should probably throw an error.
		return false;
	}

	iFileSize = mcFileDescriptors.Size();
	if (iFileSize < 0)
	{
		return gcLogger.Error2(__METHOD__, " Could not read the size of list file [", mcFileDescriptors.GetFilename(), "].", NULL);
	}
	if (iFileSize == 0)
	{
		bResult = mcFileDescriptors.Create();
		return bResult;
	}

	iNumFiles = iFileSize / (sizeof(SIndexedFileDescriptor));
	uiRemainder = iFileSize % (sizeof(SIndexedFileDescriptor));
	if (uiRemainder != 0)
	{
		return gcLogger.Error2(__METHOD__, " List file [", mcFileDescriptors.GetFilename(), "] size [", LongToString(iFileSize), "] is not a whole number of entries of [", SizeToString(sizeof(SIndexedFileDescriptor)), "] bytes.", NULL);
	}

#ifndef BUILD_64
	if ((iFileSize > MAX_LSIZE) || (iNumFiles > MAX_SIZE))
	{
		return gcLogger.Error2(__METHOD__, " List file [", mcFileDescriptors.GetFilename(), "] size [", LongToString(iFileSize), "] is too big.", NULL);
	}
#endif // BUILD_64
	uiFileSize = (lsize)iFileSize;
	uiNumFiles = (size)iNumFiles;

	pasFileDescriptors = (SIndexedFileDescriptor*)malloc(uiFileSize);
	if (pasFileDescriptors == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Could not allocate [", LongToString(iFileSize), "] bytes for list file [", mcFileDescriptors.GetFilename(), "].", NULL);
	}

	iRead = mcFileDescriptors.Read(pasFileDescriptors, sizeof(SIndexedFileDescriptor), uiNumFiles);

	if (iRead != uiNumFiles)
	{
		SafeFree(pasFileDescriptors);
		return gcLogger.Error2(__METHOD__, " Could not read list file [", mcFileDescriptors.GetFilename(), "].", NULL);
	}

	if (!ValidateIndexedFileDescriptors(pasFileDescriptors, uiNumFiles))
	{
		SafeFree(pasFileDescriptors);
		return false;
	}

	bResult = true;
	for (i = 0; bResult && (i < uiNumFiles); i++)
	{
		uiDataSize = (lsize)pasFileDescriptors[i].uiDataSize;
		bResult = DataFilename(szDataFilename, szDataRewriteName, uiDataSize, pasFileDescriptors[i].uiFileNum);
		if (bResult)
		{
			pcIndexedFile = mcFiles.Add();
			if (pcIndexedFile == NULL)
			{
				bResult = gcLogger.Error2(__METHOD__, " There is no memory for data file [", szDataFilename, "].", NULL);
				break;
			}
			bResult = pcIndexedFile->Init(mpcDurableFileControl, i, szDataFilename, szDataRewriteName, uiDataSize, pasFileDescriptors[i].uiFileNum);
			if (!bResult)
			{
				gcLogger.Error2(__METHOD__, " Data file [", szDataFilename, "] can't be used, or is not a whole number of records of [", LongToString((uint64)uiDataSize), "] bytes.", NULL);
			}
			else if (!pcIndexedFile->SetEmpties(pasFileDescriptors[i].uiFirstEmpty - 1, pasFileDescriptors[i].uiNumEmpties))
			{
				//Its records are where they were: it only grows from now on.
				gcLogger.Error2(__METHOD__, " Data file [", szDataFilename, "] can't have the emptied records that its list entry says.  They won't be used again.", NULL);
			}
		}
	}
	SafeFree(pasFileDescriptors);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the entries read from the list file are what
// WriteIndexedFileDescriptors writes: each in its place, of a size a
// record can have, and numbered by the files of its size before it.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::ValidateIndexedFileDescriptors(const SIndexedFileDescriptor* pasFileDescriptors, size uiNumFiles)
{
	size							i;
	size							j;
	const SIndexedFileDescriptor*	psFileDescriptor;
	uint32							uiFileNum;

	for (i = 0; i < uiNumFiles; i++)
	{
		psFileDescriptor = &pasFileDescriptors[i];
		if (psFileDescriptor->uiFileIndex != i)
		{
			return gcLogger.Error2(__METHOD__, " List file [", mcFileDescriptors.GetFilename(), "] entry [", SizeToString(i), "] has index [", IntToString(psFileDescriptor->uiFileIndex), "].", NULL);
		}
		if ((psFileDescriptor->uiDataSize == 0) || (psFileDescriptor->uiDataSize > MAX_INDEXED_FILE_DATA_SIZE))
		{
			return gcLogger.Error2(__METHOD__, " List file [", mcFileDescriptors.GetFilename(), "] entry [", SizeToString(i), "] has data size [", LongToString(psFileDescriptor->uiDataSize), "].", NULL);
		}

		uiFileNum = 0;
		for (j = 0; j < i; j++)
		{
			if (pasFileDescriptors[j].uiDataSize == psFileDescriptor->uiDataSize)
			{
				uiFileNum++;
			}
		}
		if (psFileDescriptor->uiFileNum != uiFileNum)
		{
			return gcLogger.Error2(__METHOD__, " List file [", mcFileDescriptors.GetFilename(), "] entry [", SizeToString(i), "] has file number [", IntToString(psFileDescriptor->uiFileNum), "] which should be [", IntToString(uiFileNum), "].", NULL);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::WriteIndexedFileDescriptors(void)
{
	size						i;
	CIndexedFile*				pcIndexedFile;
	SIndexedFileDescriptor*		psFileDescriptor;
	void*						pvFileDescriptors;
	bool						bResult;
	size						iResult;
	size						uiNumElements;

	uiNumElements = mcFiles.NumElements();
	pvFileDescriptors = malloc((lsize)uiNumElements * sizeof(SIndexedFileDescriptor));
	if ((pvFileDescriptors == NULL) && (uiNumElements != 0))
	{
		return gcLogger.Error2(__METHOD__, " Could not allocate [", SizeToString(uiNumElements), "] descriptors for list file [", mcFileDescriptors.GetFilename(), "].", NULL);
	}

	bResult = true;
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		psFileDescriptor = (SIndexedFileDescriptor*)RemapSinglePointer(pvFileDescriptors, (lsize)sizeof(SIndexedFileDescriptor) * i);
		FillDescriptor(psFileDescriptor, pcIndexedFile);
	}
	iResult = mcFileDescriptors.Write(0, pvFileDescriptors, sizeof(SIndexedFileDescriptor), mcFiles.NumElements());
	bResult &= (iResult != 0);

	SafeFree(pvFileDescriptors);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFiles::FillDescriptor(SIndexedFileDescriptor* psFileDescriptor, CIndexedFile* pcIndexedFile)
{
	psFileDescriptor->uiFileIndex = (uint32)pcIndexedFile->GetFileIndex();
	psFileDescriptor->uiFirstEmpty = pcIndexedFile->GetFirstEmpty() + 1;
	psFileDescriptor->uiDataSize = pcIndexedFile->GetDataSize();
	psFileDescriptor->uiFileNum = pcIndexedFile->GetFileNumber();
	psFileDescriptor->uiNumEmpties = (uint32)pcIndexedFile->NumEmpties();
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the file's entry in the list file, if its emptied datas have changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::WriteEmpties(CIndexedFile* pcIndexedFile)
{
	SIndexedFileDescriptor	sFileDescriptor;

	if (!pcIndexedFile->TakeEmptiesChanged())
	{
		return true;
	}
	FillDescriptor(&sFileDescriptor, pcIndexedFile);
	return mcFileDescriptors.Write((filePos)sizeof(SIndexedFileDescriptor) * pcIndexedFile->GetFileIndex(), &sFileDescriptor, sizeof(SIndexedFileDescriptor), 1) == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the names where they are wanted, with no other memory: a file whose
// place is given to another must be able to have its own name back.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::DataFilename(char* szFile1, char* szFile2, lsize uiDataSize, uint32 uiFileNum)
{
	char	szSize[24];
	char	szFileNum[12];
	lsize	uiLength;

	LongToString(szSize, 24, (uint64)uiDataSize);
	IntToString(szFileNum, 12, uiFileNum);

	//The rewrite name is the longer (by its '_').  The 3 are that '_', the one between the numbers and the '.'.
	uiLength = (lsize)mszSubDirectory.Length() + StrLen(szSize) + StrLen(szFileNum) + mszDataExtension.Length() + 3;
	if (!mszSubDirectory.Empty() && !mszSubDirectory.EndsWith(FILE_SEPARATOR))
	{
		uiLength++;
	}
	if (uiLength >= MAX_DIRECTORY_LENGTH)
	{
		return gcLogger.Error2(__METHOD__, " The name of the file for records of [", LongToString((uint64)uiDataSize), "] bytes is too long.", NULL);
	}

	DataFilename(szFile1, "", szSize, szFileNum);
	DataFilename(szFile2, "_", szSize, szFileNum);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFiles::DataFilename(char* szFile, const char* szBefore, const char* szSize, const char* szFileNum)
{
	StrCpySafe(szFile, mszSubDirectory.Text(), MAX_DIRECTORY_LENGTH);
	if (!mszSubDirectory.Empty() && !mszSubDirectory.EndsWith(FILE_SEPARATOR))
	{
		StrCatSafe(szFile, FILE_SEPARATOR, MAX_DIRECTORY_LENGTH);
	}
	StrCatSafe(szFile, szBefore, MAX_DIRECTORY_LENGTH);
	StrCatSafe(szFile, szSize, MAX_DIRECTORY_LENGTH);
	StrCatSafe(szFile, "_", MAX_DIRECTORY_LENGTH);
	StrCatSafe(szFile, szFileNum, MAX_DIRECTORY_LENGTH);
	StrCatSafe(szFile, ".", MAX_DIRECTORY_LENGTH);
	StrCatSafe(szFile, mszDataExtension.Text(), MAX_DIRECTORY_LENGTH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedFile* CIndexedFiles::GetOrCreateFile(lsize uiDataSize)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	size			iNumFilesWithSize;
	char			szFilename[MAX_DIRECTORY_LENGTH];
	char			szRewriteName[MAX_DIRECTORY_LENGTH];
	bool			bResult;
	size			uiNumFiles;

	if (!mpcDurableFileControl->IsBegun())
	{
		//A file made now would be in the list here but not in the one on disk: what is written to it later would be lost.
		gcLogger.Error2(__METHOD__, " Cannot get a file to write to if the Durable Controller is not begun.", NULL);
		return NULL;
	}
#ifdef BUILD_64
	if (uiDataSize > MAX_INDEXED_FILE_DATA_SIZE)
	{
		//A descriptor keeps the size in 32 bits, and a list with a larger one isn't read again.
		gcLogger.Error2(__METHOD__, " Cannot make a file for records of [", LongToString((uint64)uiDataSize), "] bytes.", NULL);
		return NULL;
	}
#endif // BUILD_64

	iNumFilesWithSize = 0;
	uiNumFiles = mcFiles.NumElements();
	for (i = 0; i < uiNumFiles; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		if (pcIndexedFile->GetDataSize() == uiDataSize)
		{
			if (!pcIndexedFile->IsFull())
			{
				return pcIndexedFile;
			}
			else
			{
				iNumFilesWithSize++;
			}
		}
	}

	if (iNumFilesWithSize == 0)
	{
		pcIndexedFile = ReplaceEmptyFile(uiDataSize);
		if (pcIndexedFile)
		{
			return pcIndexedFile;
		}
	}

	if (!DataFilename(szFilename, szRewriteName, uiDataSize, (uint32)iNumFilesWithSize))
	{
		return NULL;
	}

	pcIndexedFile = mcFiles.Add();

	if (!pcIndexedFile)
	{
		return NULL;
	}

	bResult = pcIndexedFile->Init(mpcDurableFileControl, mcFiles.NumElements() - 1, szFilename, szRewriteName, uiDataSize, (uint32)iNumFilesWithSize);
	if (bResult)
	{
		bResult = WriteIndexedFileDescriptors();
	}
	if (!bResult)
	{
		//Left in the list here, it would be handed out next time, and what was written to it lost.
		pcIndexedFile->Kill();
		mcFiles.RemoveTail();
		return NULL;
	}

	return pcIndexedFile;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives the place of a file with nothing in it to a new file for records of
// uiDataSize bytes, of which there is none: NULL if there is no such place.
// A size with several files keeps them all, as their numbers go by the order
// they are in.
//
//////////////////////////////////////////////////////////////////////////
CIndexedFile* CIndexedFiles::ReplaceEmptyFile(lsize uiDataSize)
{
	size			i;
	size			uiNumFiles;
	CIndexedFile*	pcIndexedFile;
	char			szFilename[MAX_DIRECTORY_LENGTH];
	char			szRewriteName[MAX_DIRECTORY_LENGTH];
	lsize			uiOldDataSize;

	uiNumFiles = mcFiles.NumElements();
	for (i = 0; i < uiNumFiles; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		if (pcIndexedFile->CanBeReplaced() && (NumFiles(pcIndexedFile->GetDataSize()) == 1))
		{
			uiOldDataSize = pcIndexedFile->GetDataSize();
			if (!DataFilename(szFilename, szRewriteName, uiDataSize, 0))
			{
				return NULL;
			}
			pcIndexedFile->Kill();
			if (!pcIndexedFile->Init(mpcDurableFileControl, i, szFilename, szRewriteName, uiDataSize, 0) || !WriteIndexedFileDescriptors())
			{
				//The list on disk still has the old one.  It had a name, so its name isn't too long.
				pcIndexedFile->Kill();
				DataFilename(szFilename, szRewriteName, uiOldDataSize, 0);
				pcIndexedFile->Init(mpcDurableFileControl, i, szFilename, szRewriteName, uiOldDataSize, 0);
				return NULL;
			}
			return pcIndexedFile;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedFile* CIndexedFiles::GetFile(lsize uiDataSize, uint32 uiFileNum)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	size			uiNumElements;

	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		if (pcIndexedFile->GetDataSize() == uiDataSize)
		{
			if (pcIndexedFile->GetFileNumber() == uiFileNum)
			{
				return pcIndexedFile;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedFile* CIndexedFiles::GetFile(uint32 uiFileIndex)
{
	CIndexedFile*	pcIndexedFile;

	pcIndexedFile = mcFiles.Get(uiFileIndex);
	if (!pcIndexedFile)
	{
		return NULL;
	}

	if (!pcIndexedFile->IsFileIndex(uiFileIndex))
	{
		return NULL;
	}

	return pcIndexedFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFiles::GetFiles(CArrayIndexedFilePtr* papc)
{
	//This method is used for testing only.

	size			i;
	CIndexedFile*	pcIndexedFile;
	size			uiNumElements;

	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		papc->Add(pcIndexedFile);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedFiles::GetFileDataSize(uint32 uiFileIndex)
{
	CIndexedFile*	pcFile;

	pcFile = GetFile(uiFileIndex);
	if (pcFile)
	{
		return pcFile->GetDataSize();
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedFiles::NumDatas(void)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	int64			iTotal;
	size			uiNumElements;

	iTotal = 0;
	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		iTotal += pcIndexedFile->NumDatas();
	}
	return iTotal;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedFiles::NumDatas(lsize uiDataSize)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	int64			iTotal;
	size			uiNumElements;

	iTotal = 0;
	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		if (pcIndexedFile->GetDataSize() == uiDataSize)
		{
			iTotal += pcIndexedFile->NumDatas();
		}
	}
	return iTotal;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedFiles::NumFiles(lsize uiDataSize)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	size			iTotal;
	size			uiNumElements;

	iTotal = 0;
	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		if (pcIndexedFile->GetDataSize() == uiDataSize)
		{
			iTotal ++;
		}
	}
	return iTotal;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedFiles::NumFiles(void) const
{
	return mcFiles.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileDataIndex CIndexedFiles::WriteNew(const void* pvData, lsize uiDataSize)
{
	CIndexedFile*	pcIndexedFile;
	int64			iDataIndex;
	CFileDataIndex	cDataIndex;

	if (uiDataSize != 0)
	{
		pcIndexedFile = GetOrCreateFile(uiDataSize);
		if (!pcIndexedFile)
		{
			cDataIndex.Init();
			return cDataIndex;
		}

		iDataIndex = pcIndexedFile->Write(pvData);
		if ((iDataIndex == INDEXED_FILE_WRITE_ERROR) || (iDataIndex > MAX_UINT32) || !WriteEmpties(pcIndexedFile))
		{
			cDataIndex.Init();
			return cDataIndex;
		}

		cDataIndex.Init((uint32)pcIndexedFile->GetFileIndex(), (uint32)iDataIndex);
		return cDataIndex;
	}
	else
	{
		cDataIndex.Init();
		return cDataIndex;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::WriteExisting(CFileDataIndex* pcDataIndex, const void* pvData, lsize uiDataSize)
{
	CIndexedFile*	pcIndexedFile;
	bool			bResult;

	pcIndexedFile = GetFile(pcDataIndex->muiFile);
	if (pcIndexedFile)
	{
		if (uiDataSize != pcIndexedFile->GetDataSize())
		{
			return gcLogger.Error2(__METHOD__, " Cannot write an existing index file data sized [", LongToString((uint64)pcIndexedFile->GetDataSize()), "] with a different size [", LongToString((uint64)uiDataSize), "].", NULL);
		}
		bResult = pcIndexedFile->Write(pcDataIndex->muiIndex, pvData);
		return bResult;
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
bool CIndexedFiles::Read(CFileDataIndex* pcDataIndex, void* pvData)
{
	CIndexedFile*	pcIndexedFile;

	pcIndexedFile = GetFile(pcDataIndex->muiFile);
	if (!pcIndexedFile)
	{
		return false;
	}

	return pcIndexedFile->Read(pcDataIndex->muiIndex, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::ReadPart(CFileDataIndex* pcDataIndex, void* pvData, lsize uiMaxSize)
{
	CIndexedFile*	pcIndexedFile;

	pcIndexedFile = GetFile(pcDataIndex->muiFile);
	if (!pcIndexedFile)
	{
		return false;
	}

	return pcIndexedFile->ReadPart(pcDataIndex->muiIndex, pvData, uiMaxSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::Delete(CFileDataIndex* pcDataIndex)
{
	CIndexedFile*	pcIndexedFile;
	bool			bResult;

	pcIndexedFile = GetFile(pcDataIndex->muiFile);
	if (!pcIndexedFile)
	{
		return false;
	}

	bResult = pcIndexedFile->Delete(pcDataIndex->muiIndex);
	bResult &= WriteEmpties(pcIndexedFile);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFiles::IsDurable(void) const
{
	return mpcDurableFileControl->IsDurable();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFiles::Dump(void)
{
	size			i;
	CIndexedFile*	pcIndexedFile;
	size			uiNumElements;

	uiNumElements = mcFiles.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcIndexedFile = mcFiles.Get(i);
		pcIndexedFile->Dump();
	}
}

