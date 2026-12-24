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
#ifndef __INDEXED_FILE_H__
#define __INDEXED_FILE_H__
#include "FileBasic.h"
#include "ArrayTemplatePtr.h"
#include "ListTemplate.h"
#include "DurableFile.h"
#include "DurableFileController.h"


class CArrayBit;


#define INDEXED_FILE_WRITE_ERROR	((filePos)-1)
#define INDEXED_FILE_NOT_FOUND		((uint32)-1)
#define INDEX_FILE_EMPTY_CHAR		0x55


//One file of records all the same size, each in its own numbered slot.
class CIndexedFile
{
private:
	size			muiFileIndex;  //This is the index of the file in the CIndexedFiles.mcFiles array.

	CDurableFile	mcFile;

	lsize			muiDataSize;
	filePos			miNumDatas;
	filePos			miNumEmpties;  //Of miNumDatas, those a Delete emptied and no write has used again.
	uint32			muiFirstEmpty;  //The first of the emptied datas that can be used again, each of which has the next's index
									//in its first bytes (INDEXED_FILE_NOT_FOUND after the last).
	bool			mbEmptiesChanged;  //Since they were last given to SetEmpties or taken by TakeEmptiesChanged.
	uint32			muiFileNumber;  //There may be more than one file of the same size.

public:
	bool			Init(CDurableFileController* pcDurableFileControl, size uiFileIndex, const char* szFilename, const char* szRewriteName, lsize uiDataSize, uint32 uiFileNum);
	void			Kill(void);
	filePos			CalculateNumDatas(void);
	bool			IsFull(void) const;
	bool			SetEmpties(uint32 uiFirstEmpty, uint32 uiNumEmpties);
	bool			TakeEmptiesChanged(void);
	bool			CanBeReplaced(void);

	filePos			Write(const void* pvData);
	bool			Write(filePos iIndex, const void* pvData);
	bool			Write(filePos iIndex, const void* pvData, lsize iCount);

	bool			Read(filePos iIndex, void* pvData);
	bool			Read(filePos iIndex, void* pvData, lsize iCount);
	bool			ReadPart(filePos iIndex, void* pvData, lsize uiMaxSize);

	bool			Delete(filePos iIndex);
	bool			Delete(filePos iIndex, lsize iCount);

	size			GetFileIndex(void) const;
	bool			IsFileIndex(size uiFileIndex);

	CFileBasic*		DumpGetPrimaryFile(void);
	const char*		GetFilename(void) const;
	uint32			GetFileNumber(void) const;
	const char*		GetRewriteName(void) const;
	lsize			GetDataSize(void) const;
	filePos			NumDatas(void) const;
	filePos			NumEmpties(void) const;
	uint32			GetFirstEmpty(void) const;
	filePos			GetUsedDataIndices(CArrayBit* pab);

	filePos			GetFileSize(void);
	void			Dump(void);

protected:
	filePos			Write(const void* pvData, lsize iCount);
	bool			KeepsEmpties(void) const;
	uint32			TakeEmpty(void);
	bool			ReadFirstEmpty(uint32* puiNext);
	void			ForgetEmpties(void);
	bool			ClearEmpties(CArrayBit* pab);
	bool			AreAllEmpties(void);
	bool			DeleteFile(void);
};


typedef CListTemplate<CIndexedFile> CListIndexedFile;
typedef CArrayTemplatePtr<CIndexedFile> CArrayIndexedFilePtr;


#endif // __INDEXED_FILE_H__

