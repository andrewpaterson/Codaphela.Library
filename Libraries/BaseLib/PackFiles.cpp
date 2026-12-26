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
#include <stdio.h>
#include "FileUtil.h"
#include "ErrorTypes.h"
#include "FileHeader.h"
#include "ArrayChars.h"
#include "DiskFile.h"
#include "Logger.h"
#include "FileCopier.h"
#include "PackFile.h"
#include "PackFiles.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::Init(CAbstractFile* pcFile, EPackFileMode eMode)
{
	bool	bResult;

	mcFile.Init(pcFile);
	meMode = eMode;
	mpsLastAccessed = NULL;
	miPosition = 0;
	miNodes = 0;
	miNextNodesPtr = 0;
	mcNames.Init();
	maReads.Init();
	if (eMode == PFM_Write)
	{
		bResult = BeginWrite();
	}
	else if (eMode == PFM_Read)
	{
		bResult = BeginRead();
	}
	else
	{
		bResult = false;
	}

	if (!bResult)
	{
		//Nothing is written to a file that couldn't be begun.
		if (mcFile.IsOpen())
		{
			mcFile.Close();
		}
		Release();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackFiles::Kill(void)
{
	Close();
	if (meMode != PFM_None)
	{
		Release();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finishes the pack, writing its names if it is being written, and closes
// its file.  False if they can't be written, the file can't be closed or
// the pack isn't open.  Kill does it if this isn't called, but can't say
// that it failed.
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::Close(void)
{
	bool	bResult;

	if (meMode == PFM_Read)
	{
		bResult = EndRead();
	}
	else if (meMode == PFM_Write)
	{
		bResult = EndWrite();
	}
	else
	{
		return false;
	}
	meMode = PFM_Closed;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees all it holds, its file closed.
//
//////////////////////////////////////////////////////////////////////////
void CPackFiles::Release(void)
{
	maReads.Kill();
	mcFile.Kill();
	mcNames.Kill();
	meMode = PFM_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::IsWriteMode(void) const
{
	return meMode == PFM_Write;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::IsReadMode(void) const
{
	return meMode == PFM_Read;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::ChangeReadFiles(CPackFileNode* psPackFile)
{
	filePos	iReadPos;

	if (mpsLastAccessed)
	{
		maReads.SetReadPos(mpsLastAccessed, miPosition);
	}
	iReadPos = maReads.GetReadPos(psPackFile);
	if (iReadPos == 0)
	{
		//Not opened with ReadOpen: it is read from its start.
		iReadPos = psPackFile->FilePos();
	}
	if (!mcFile.Seek(iReadPos, EFSO_SET))
	{
		mpsLastAccessed = NULL;
		return false;
	}

	mpsLastAccessed = psPackFile;
	miPosition = iReadPos;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CPackFiles::PrivateRead(CPackFileNode* psPackFile, void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize		iRemaining;
	lsize		iSizeToRead;
	filePos		iFilePos;

	iFilePos = psPackFile->FilePos() + psPackFile->Size() - miPosition;
	if (iFilePos < 0)
	{
		return 0;
	}

	iRemaining = (lsize)iFilePos;
	iSizeToRead = iSize * iCount;

	if (iSizeToRead <= iRemaining)
	{
		miPosition += iSizeToRead;
		return mcFile.Read(pvBuffer, iSize, iCount);
	}
	else if (iRemaining <= 0)
	{
		return 0;
	}
	else
	{
		iCount = iRemaining / iSize;
		iSizeToRead = iSize * iCount;
		miPosition += iSizeToRead;
		return mcFile.Read(pvBuffer, iSize, iCount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CPackFiles::Read(CPackFileNode* psPackFile, void* pvBuffer, lsize iSize, lsize iCount)
{
	if (meMode == PFM_Read)
	{
		if (mpsLastAccessed == psPackFile)
		{
			return PrivateRead(psPackFile, pvBuffer, iSize, iCount);
		}
		else
		{
			if (!ChangeReadFiles(psPackFile))
			{
				return 0;
			}
			return PrivateRead(psPackFile, pvBuffer, iSize, iCount);
		}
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
bool CPackFiles::PrivateSeek(CPackFileNode* psPackFile, filePos iOffset, EFileSeekOrigin eSeekOrigin)
{
	filePos		iAbsoluteOffset;

	if (eSeekOrigin == EFSO_SET)
	{
		iAbsoluteOffset = psPackFile->FilePos() + iOffset;
	}
	else if (eSeekOrigin == EFSO_CURRENT)
	{
		iAbsoluteOffset = miPosition + iOffset;
	}
	else if (eSeekOrigin == EFSO_END)
	{
		iAbsoluteOffset = psPackFile->FilePos() + psPackFile->Size() + iOffset;
	}
	else
	{
		return false;
	}

	if (iAbsoluteOffset < psPackFile->FilePos())
	{
		iAbsoluteOffset = psPackFile->FilePos();
	}
	else if (iAbsoluteOffset > psPackFile->FilePos() + psPackFile->Size())
	{
		return false;
	}

	mcFile.Seek(iAbsoluteOffset, EFSO_SET);
	miPosition = iAbsoluteOffset;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::Seek(CPackFileNode* psPackFile, filePos iOffset, EFileSeekOrigin eSeekOrigin)
{
	//Can only seek in read mode.
	if (meMode == PFM_Read)
	{
		if (mpsLastAccessed == psPackFile)
		{
			return PrivateSeek(psPackFile, iOffset, eSeekOrigin);
		}
		else
		{
			if (!ChangeReadFiles(psPackFile))
			{
				return false;
			}
			return PrivateSeek(psPackFile, iOffset, eSeekOrigin);
		}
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
lsize CPackFiles::Write(CPackFileNode* psPackFile, const void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize	iWritten;

	if (meMode == PFM_Write)
	{
		if (mpsLastAccessed == psPackFile)
		{
			if (!psPackFile->IsInitialised())
			{
				psPackFile->SetFilePos(miPosition);
			}

			iWritten = mcFile.Write(pvBuffer, iSize, iCount);
			psPackFile->IncreaseSize((filePos)iWritten * iSize);
			miPosition += iWritten * iSize;
			return iWritten;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CPackFiles::Tell(CPackFileNode* psPackFile)
{
	if (mpsLastAccessed != psPackFile)
	{
		if ((meMode != PFM_Read) || !ChangeReadFiles(psPackFile))
		{
			return -1;
		}
	}

	//A file being written has no place in the pack until its first byte.
	if (!psPackFile->IsInitialised())
	{
		return 0;
	}
	return miPosition - psPackFile->FilePos();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::Flush(void)
{
	if (meMode == PFM_Write)
	{
		return mcFile.Flush();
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
CPackFile* CPackFiles::WriteOpen(const char* szFilename)
{
	CFileNodePackFileNode*	pcFileNode;
	CPackFile*				pcFile;
	bool					bResult;
	bool					bAdded;

	if (mpsLastAccessed != NULL)
	{
		//Can only write to one file at a time;
		return NULL;
	}

	if (meMode == PFM_Write)
	{
		pcFileNode = mcNames.AddFile(szFilename, &bAdded);
		if (bAdded)
		{
			pcFile = PackFile(this, pcFileNode->File());
			bResult = (pcFile != NULL) && pcFile->Open(EFM_Write_Create);
			if (!bResult)
			{
				SafeKill(pcFile);
				return NULL;
			}
			mpsLastAccessed = pcFileNode->File();
			return pcFile;
		}
		//Can't write to an existing file.
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPackFile* CPackFiles::ReadOpen(const char* szFilename)
{
	CFileNodePackFileNode*	pcFileNode;
	CPackFile*				pcFile;
	bool					bResult;
	filePos					iPosition;

	if (meMode == PFM_Read)
	{
		pcFileNode = GetNode(szFilename);
		if ((pcFileNode == NULL) || (!pcFileNode->IsFile()))
		{
			return NULL;
		}

		iPosition = maReads.GetReadPos(pcFileNode->File());
		if (iPosition != 0)
		{
			return NULL;
		}
		maReads.BeginReadPos(pcFileNode->File());

		pcFile = PackFile(this, pcFileNode->File());
		bResult = (pcFile != NULL) && pcFile->Open(EFM_Read);
		if (bResult && (mpsLastAccessed != NULL))
		{
			bResult = ChangeReadFiles(pcFileNode->File());
		}
		if (!bResult)
		{
			maReads.EndReadPos(pcFileNode->File());
			SafeKill(pcFile);
			return NULL;
		}

		return pcFile;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::Close(CPackFile* pcPackFile)
{
	if (meMode == PFM_Write)
	{
		mpsLastAccessed = NULL;
		return mcFile.Flush();
	}

	//Another file being read keeps its place, and this one can be opened again.
	maReads.EndReadPos(pcPackFile->mpsPackFileNode);
	if (mpsLastAccessed == pcPackFile->mpsPackFileNode)
	{
		mpsLastAccessed = NULL;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::AddFile(CAbstractFile* pcFile, char* szFilename)
{
	CPackFile*		pcPackFile;
	CFileCopier		cCopier;
	CFileBasic		cFile;
	bool			bResult;

	pcPackFile = WriteOpen(szFilename);
	if (!pcPackFile)
	{
		//The pack takes the file over whether or not it is copied.
		cFile.Init(pcFile);
		cFile.Kill();
		return false;
	}

	pcPackFile->mbBasicFileMustFree = false;
	bResult = cCopier.Copy(pcFile, pcPackFile);
	pcPackFile->Close();
	pcPackFile->Kill();
	free(pcPackFile);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::AddDirectory(const char* szDirectory, const char* szPackDirectory)
{
	CFileUtil		cFileUtil;
	CArrayChars		aszFilenames;
	size			i;
	CChars*			pszFilename;
	CDiskFile		cDiskFile;
	CChars			szName;
	CChars			szNameDirectory;
	bool			bResult;
	bool			bAnyFiles;
	size			uiNumElements;
	size			uiLength;

	aszFilenames.Init();
	bAnyFiles = cFileUtil.FindAllFiles(szDirectory, &aszFilenames, true, false);

	if (!bAnyFiles)
	{
		aszFilenames.Kill();
		return false;
	}

	if (!cFileUtil.InitPath(&szNameDirectory, szDirectory))
	{
		aszFilenames.Kill();
		return false;
	}
	uiNumElements = aszFilenames.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pszFilename = aszFilenames.Get(i);
		cDiskFile.Init(pszFilename->Text());
		bResult = cFileUtil.MakeNameFromDirectory(&szName, pszFilename, &szNameDirectory);
		if (bResult && szPackDirectory)
		{
			uiLength = StrLen(szPackDirectory) + 1 + szName.Length();
			szName.Insert(0, '/');
			szName.Insert(0, szPackDirectory);
			bResult = szName.Length() == uiLength;
		}

		bResult = bResult && AddFile(&cDiskFile, szName.Text());
		szName.Kill();
		cDiskFile.Kill();

		if (!bResult)
		{
			szNameDirectory.Kill();
			aszFilenames.Kill();
			return false;
		}
	}

	szNameDirectory.Kill();
	aszFilenames.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileNodePackFileNode* CPackFiles::GetNode(const char* szFullName)
{
	return mcNames.GetNode(szFullName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileNodePackFileNode* CPackFiles::AddFile(const char* szFullName)
{
	return mcNames.AddFile(szFullName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::BeginRead(void)
{
	ReturnOnFalse(mcFile.Open(EFM_Read));

	ReturnOnFalse(ReadHeader());
	ReturnOnFalse(ReadNodes());

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::BeginWrite(void)
{
	ReturnOnFalse(mcFile.Open(EFM_ReadWrite_Create));

	if (mcFile.Size() > 0)
	{
		ReturnOnFalse(ReadHeader());
		ReturnOnFalse(ReadNodes());
		return BeginAdding();
	}
	else
	{
		return WriteHeader();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pack that exists: files are added after the last list of names.  The place
// for where the next list is follows that list, 0 until there is one.
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::BeginAdding(void)
{
	mcFile.Seek(miNextNodesPtr, EFSO_SET);
	ReturnOnFalse(mcFile.WriteInt64((int64)0));
	miPosition = mcFile.GetFilePos();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::EndRead(void) { return mcFile.Close(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::EndWrite(void)
{
	bool	bResult;

	bResult = WriteNodes();
	bResult &= mcFile.Close();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::WriteHeader(void)
{
	CFileHeader	cFileHeader;

	ReturnOnFalse(cFileHeader.Save(&mcFile, PACK_FILE_WRITER, PACK_FILE_VERSION));
	ReturnOnFalse(mcFile.Write(&miNodes, sizeof(filePos), 1));

	miPosition = mcFile.GetFilePos();
	miNextNodesPtr = miPosition - sizeof(filePos);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::ReadHeader(void)
{
	CFileHeader	cFileHeader;

	ReturnOnFalse(cFileHeader.Load(&mcFile, PACK_FILE_WRITER, PACK_FILE_VERSION));
	ReturnOnFalse(mcFile.ReadInt64(&miNodes));

	miPosition = mcFile.GetFilePos();
	miNextNodesPtr = miPosition - sizeof(filePos);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::ReadNodes(void)
{
	filePos		iPosition;
	uint32		i;
	uint32		uiNumFiles;
	bool		bResult;

	iPosition = miPosition;
	if (miNodes != 0)
	{
		for (;;)
		{
			if (miNodes != iPosition)
			{
				mcFile.Seek(miNodes, EFSO_SET);
			}
			ReturnOnFalse(mcFile.ReadInt32(&uiNumFiles));

			for (i = 0; i < uiNumFiles; i++)
			{
				ReturnOnFalse(ReadNode());
			}

			miNextNodesPtr = mcFile.GetFilePos();
			bResult = mcFile.ReadInt64(&miNodes);
			if (!bResult || (miNodes == 0))
			{
				break;
			}
		}
		mcFile.Seek(iPosition);
		miPosition = iPosition;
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
bool CPackFiles::ReadNode(void)
{
	CChars					sz;
	CFileNodePackFileNode*	pcNode;


	if (!sz.ReadString(&mcFile))
	{
		sz.Kill();
		return false;
	}

	pcNode = AddFile(sz.Text());
	sz.Kill();

	if (!((pcNode) && (pcNode->IsFile())))
	{
		return false;
	}

	ReturnOnFalse(pcNode->File()->Load(&mcFile));

	miPosition = mcFile.GetFilePos();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::WriteNodes(void)
{
	filePos		iPosition;
	uint32		iNumFiles;

	if (miNextNodesPtr == 0)
	{
		return false;
	}

	iNumFiles = GetNumUnwrittenNames();
	if ((iNumFiles == 0) && (mcNames.GetRoot()->Directory()->maNodeFiles.NumElements() != 0))
	{
		return true;	//Opened to be added to, and nothing was.
	}

	iPosition = mcFile.Size();

	mcFile.Seek(iPosition, EFSO_SET);
	ReturnOnFalse(mcFile.WriteInt32(iNumFiles));
	ReturnOnFalse(WriteUnwrittenNames());
	ReturnOnFalse(mcFile.Flush());

	//Last: until it is there, the pack is as it was before anything was added.
	mcFile.Seek(miNextNodesPtr, EFSO_SET);
	return mcFile.WriteInt64(iPosition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPackFiles::GetNumUnwrittenNames(void)
{
	return RecurseGetNumUnwrittenNames(mcNames.GetRoot());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPackFiles::RecurseGetNumUnwrittenNames(CFileNodePackFileNode* pcNode)
{
	CFileNodePackFileNode*	pcChild;
	CFreeList*				pcDirectory;
	SFreeListIterator		sIter;
	uint32					iNumUnwritten;

	if (pcNode->IsDirectory())
	{
		iNumUnwritten = 0;
		pcDirectory = &pcNode->Directory()->maNodeFiles;
		for (pcChild = (CFileNodePackFileNode*)pcDirectory->StartIteration(&sIter); pcChild != NULL; pcChild = (CFileNodePackFileNode*)pcDirectory->Iterate(&sIter))
		{
			iNumUnwritten += RecurseGetNumUnwrittenNames(pcChild);
		}
		return iNumUnwritten;
	}
	else if (pcNode->IsFile())
	{
		if (!pcNode->File()->IsNameWritten())
		{
			return 1;
		}
		else
		{
			return 0;
		}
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
bool CPackFiles::WriteUnwrittenNames(void)
{
	CChars	szPath;
	bool	bResult;

	szPath.Init();
	bResult = RecurseWriteUnwrittenNames(mcNames.GetRoot(), &szPath);
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::RecurseWriteUnwrittenNames(CFileNodePackFileNode* pcNode, CChars* pszPath)
{
	CFileNodePackFileNode*	pcChild;
	CFreeList*				pcDirectory;
	SFreeListIterator		sIter;
	bool					bResult;
	size					iPathLength;
	CChars					szPath;

	if (pcNode->IsDirectory())
	{
		iPathLength = pszPath->Length();
		pcDirectory = &pcNode->Directory()->maNodeFiles;
		for (pcChild = (CFileNodePackFileNode*)pcDirectory->StartIteration(&sIter); pcChild != NULL; pcChild = (CFileNodePackFileNode*)pcDirectory->Iterate(&sIter))
		{
			pszPath->Append("/");
			pszPath->Append(pcChild->GetName());
			bResult = (pszPath->Length() == iPathLength + 1 + StrLen(pcChild->GetName())) && RecurseWriteUnwrittenNames(pcChild, pszPath);
			pszPath->SetLength(iPathLength);

			if (!bResult)
			{
				return false;
			}
		}
		return true;
	}
	else if (pcNode->IsFile())
	{
		if (!pcNode->File()->IsNameWritten())
		{
			szPath.Init(pszPath->Text(1));
			bResult = (szPath.Length() == pszPath->Length() - 1) && szPath.WriteString(&mcFile);
			szPath.Kill();
			if (!bResult)
			{
				return false;
			}
			return pcNode->File()->Save(&mcFile);
		}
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
bool CPackFiles::Unpack(const char* szDestination)
{
	FixParents();
	return RecurseUnpack(mcNames.GetRoot(), szDestination);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPackFiles::RecurseUnpack(CFileNodePackFileNode* pcNode, const char* szDestination)
{
	CChars					szName;
	CChars					szFilename;
	CFileNodePackFileNode*	pcChild;
	CFreeList*				pcDirectory;
	SFreeListIterator		sIter;
	CPackFileNode*			pcFile;
	bool					bResult;
	CPackFile*				pcPackFile;
	CFileCopier				cCopier;
	CDiskFile				cDiskFile;
	CFileUtil				cFileUtil;

	if (pcNode->IsDirectory())
	{
		bResult = true;
		pcDirectory = &pcNode->Directory()->maNodeFiles;
		for (pcChild = (CFileNodePackFileNode*)pcDirectory->StartIteration(&sIter); pcChild != NULL; pcChild = (CFileNodePackFileNode*)pcDirectory->Iterate(&sIter))
		{
			bResult &= RecurseUnpack(pcChild, szDestination);
		}
		return bResult;
	}
	else if (pcNode->IsFile())
	{
		//The path came from the pack: one that goes up (..) would write any file at all.
		szName.Init();
		if (pcNode->GetFullName(&szName) == NULL)
		{
			szName.Kill();
			return false;
		}
		if (!cFileUtil.IsPathBelow(szName.Text()))
		{
			gcLogger.Error2(__METHOD__, " File [", szName.Text(), "] is outside the folder unpacked to.", NULL);
			szName.Kill();
			return false;
		}

		//The name checked is the name used: made again it could differ, if there was no memory for the whole of the first.
		szFilename.Init(szDestination);
		szFilename.Append('/');
		szFilename.Append(&szName);
		bResult = szFilename.Length() == StrLen(szDestination) + 1 + szName.Length();
		szName.Kill();
		if (!bResult)
		{
			szFilename.Kill();
			return false;
		}
		szFilename.Replace('/', FILE_SEPARATOR[0]);

		pcFile = pcNode->File();
		pcPackFile = PackFile(this, pcFile);

		if (!pcPackFile)
		{
			szFilename.Kill();
			return false;
		}

		cDiskFile.Init(szFilename.Text());

		cFileUtil.RemoveLastFromPath(&szFilename);
		cFileUtil.TouchDir(szFilename.Text(), false);
		bResult = cCopier.Copy(pcPackFile, &cDiskFile);

		cDiskFile.Kill();

		szFilename.Kill();
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackFiles::FixParents(void)
{
	mcNames.FixParents();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackFiles::GetFiles(CArrayPackFileNodePtrs* pcPackFiles)
{
	CPackFileIterator		cIter;
	CFileNodePackFileNode*	pcFile;

	pcFile = StartIteration(&cIter);
	while (pcFile)
	{
		pcPackFiles->Add(pcFile);
		pcFile = Iterate(&cIter);
	}
	StopIteration(&cIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileNodePackFileNode* CPackFiles::StartIteration(CPackFileIterator* psIter)
{
	CFileNodePackFileNode*	pcFileNodePackFileNode;

	pcFileNodePackFileNode = mcNames.GetRoot();
	psIter->Init();
	psIter->Push(pcFileNodePackFileNode);
	return Iterate(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a file system's nodes and iterator are other classes.
CFileNodePackFileNode* CPackFiles::Iterate(CPackFileIterator* psIter)
{
	SPackFileIteratorPosition*	psCurrent;
	CFileNodePackFileNode*		pcChild;

	psCurrent = psIter->Peek();
	if (!psCurrent)
	{
		return NULL;
	}

	//Given a position before the first (Push's), this is the first.
	pcChild = (CFileNodePackFileNode*)psCurrent->pcNode->Directory()->maNodeFiles.Iterate(&psCurrent->sChild);
	if (pcChild)
	{
		if (pcChild->IsDirectory())
		{
			psIter->Push(pcChild);
			return Iterate(psIter);
		}
		else
		{
			psIter->SetCurrent(pcChild);
			return psIter->Current();
		}
	}
	else
	{
		psIter->Pop();
		return Iterate(psIter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPackFiles::StopIteration(CPackFileIterator* psIter)
{
	psIter->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPackFiles::GetFilename(void) const
{
	return mcFile.GetFilename();
}

