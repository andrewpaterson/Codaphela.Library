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
#ifndef __INDEXED_FILES_H__
#define __INDEXED_FILES_H__
#include "ChunkFile.h"
#include "Chars.h"
#include "IndexedFile.h"
#include "IndexedDataDescriptor.h"


struct SIndexedFileDescriptor;


//The files of fixed-size slots that a store's records or tree nodes are kept in.
class CIndexedFiles
{
protected:
	CDurableFileController*		mpcDurableFileControl;

	CListIndexedFile			mcFiles;  //These are the data on disk.  Generally one file per data size.

	CChars						mszDataExtension;
	CChars						mszSubDirectory;

	CDurableFile				mcFileDescriptors;

public:
	bool			Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, const char* szDataExtension, const char* szDescriptorName, const char* szDescriptorRewrite);
	bool			Kill(void);

	bool			ReadIndexedFileDescriptors(void);
	bool			WriteIndexedFileDescriptors(void);
	bool			DataFilename(char* szFile1, char* szFile2, lsize uiDataSize, uint32 uiFileNum);
	void			DataFilename(char* szFile, const char* szBefore, const char* szSize, const char* szFileNum);

	CIndexedFile*	GetOrCreateFile(lsize uiDataSize);
	CIndexedFile*	GetFile(lsize uiDataSize, uint32 uiFileNum);
	CIndexedFile*	GetFile(uint32 uiFileIndex);
	void			GetFiles(CArrayIndexedFilePtr* pac);
	lsize			GetFileDataSize(uint32 uiFileIndex);

	int64			NumDatas(void);
	int64			NumDatas(lsize iDataSize);
	size			NumFiles(lsize iDataSize);
	size			NumFiles(void) const;

	bool			Read(CFileDataIndex* pcDataIndex, void* pvData);
	bool			ReadPart(CFileDataIndex* pcDataIndex, void* pvData, lsize uiMaxSize);
	bool			Delete(CFileDataIndex* pcDataIndex);
	CFileDataIndex	WriteNew(const void* pvData, lsize iDataSize);
	bool			WriteExisting(CFileDataIndex* pcDataIndex, const void* pvData, lsize iDataSize);

	bool			IsDurable(void) const;

	void			Dump(void);

protected:
	CIndexedFile*	ReplaceEmptyFile(lsize uiDataSize);
	bool			WriteEmpties(CIndexedFile* pcIndexedFile);
	void			FillDescriptor(SIndexedFileDescriptor* psFileDescriptor, CIndexedFile* pcIndexedFile);
	bool			ValidateIndexedFileDescriptors(const SIndexedFileDescriptor* pasFileDescriptors, size uiNumFiles);
};


#endif // __INDEXED_FILES_H__

