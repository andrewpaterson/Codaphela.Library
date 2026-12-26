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
#include "FileUtil.h"
#include "FileSystem.h"
#include "FileSystemIterator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileSystem::Init(const char* szDirectory)
{
	CFileUtil	cFileUtil;

	mcNames.Init();
	return cFileUtil.InitPath(&mszDirectory, szDirectory) && cFileUtil.FullPath(&mszDirectory) && ReadDirectory();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileSystem::Kill(void)
{
	mszDirectory.Kill();
	mcNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileSystem::ReadDirectory(void)
{
	CFileUtil			cFileUtil;
	CArrayChars			aszFilenames;
	size				i;
	CChars*				pszFilename;
	CSystemFileNode*	pcNode;
	CChars				szName;
	size				uiNumElements;
	bool				bResult;

	aszFilenames.Init();
	bResult = cFileUtil.FindAllFiles(mszDirectory.Text(), &aszFilenames, true, false) || !cFileUtil.IsDirectory(mszDirectory.Text());

	uiNumElements = aszFilenames.NumElements();
	for (i = 0; bResult && (i < uiNumElements); i++)
	{
		pszFilename = aszFilenames.Get(i);
		bResult = cFileUtil.MakeNameFromDirectory(&szName, pszFilename, &mszDirectory);
		if (bResult)
		{
			pcNode = mcNames.AddFile(szName.Text());
			bResult = (pcNode != NULL) && pcNode->IsFile() && pcNode->File()->SetFullName(pszFilename->Text());
		}
		szName.Kill();
	}
	aszFilenames.Kill();

	if (!bResult)
	{
		//A part of the files would pass for them all.
		mcNames.Kill();
		mcNames.Init();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFileSystem::GetFilename(const char* szFilename)
{
	CSystemFileNode*	pcNode;

	pcNode = mcNames.GetNode(szFilename);
	if (pcNode && pcNode->IsFile())
	{
		return pcNode->File()->GetFullName();
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileNodeSystemFile* CFileSystem::GetFileNode(const char* szName, CChars* pszRemainingName)
{
	return mcNames.GetNearestFile(szName, pszRemainingName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileSystem::GetFiles(CArraySystemFilePtr* pcSystemFiles)
{
	CFileSystemIterator		cIter;
	CSystemFileNode*		pcFile;

	pcFile = StartIteration(&cIter);
	while (pcFile)
	{
		pcSystemFiles->Add(pcFile);
		pcFile = Iterate(&cIter);
	}
	StopIteration(&cIter);

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileSystem::GetFiles(CArraySystemFilePtr* pcSystemFiles, const char* szExtension)
{
	CFileSystemIterator		cIter;
	CSystemFileNode*		pcNode;
	CFileUtil				cFileUtil;

	pcNode = StartIteration(&cIter);
	while (pcNode)
	{
		//As CFiles tells a pack file from the others.
		if (cFileUtil.IsExtension(pcNode->GetName(), szExtension))
		{
			pcSystemFiles->Add(pcNode);
		}

		pcNode = Iterate(&cIter);
	}
	StopIteration(&cIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChars* CFileSystem::GetFullDirectoryName(void)
{
	return &mszDirectory;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSystemFileNode* CFileSystem::StartIteration(CFileSystemIterator* psIter)
{
	CSystemFileNode*	pcSystemFileNode;

	pcSystemFileNode = mcNames.GetRoot();
	psIter->Init();
	psIter->Push(pcSystemFileNode);
	return Iterate(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a pack file's nodes and iterator are other classes.
CSystemFileNode* CFileSystem::Iterate(CFileSystemIterator* psIter)
{
	SFileSystemIteratorPosition*	psCurrent;
	CSystemFileNode*				pcChild;

	psCurrent = psIter->Peek();
	if (!psCurrent)
	{
		return NULL;
	}

	//Given a position before the first (Push's), this is the first.
	pcChild = (CSystemFileNode*)psCurrent->pcNode->Directory()->maNodeFiles.Iterate(&psCurrent->sChild);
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
void CFileSystem::StopIteration(CFileSystemIterator* psIter)
{
	psIter->Kill();
}

