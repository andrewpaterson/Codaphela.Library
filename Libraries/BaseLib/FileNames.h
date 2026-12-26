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
#ifndef __FILE_NAMES_H__
#define __FILE_NAMES_H__
#include "ArrayChars.h"
#include "FileNode.h"


//A tree of file and directory names, each file holding an object of type M.
//Design page: Docs/libraries/baselib/pack-files.md
template <class M>
class CFilenames
{
protected:
	CFileNode<M>	mcRoot;
	bool			mbParentsValid;

public:
	void			Init(void);
	void			Kill(void);

	CFileNode<M>*	GetRoot(void);

	CFileNode<M>*	GetNode(const char* szFullName);
	CFileNode<M>*	AddFile(const char* szFullName, bool* pbAdded = NULL);

	M*				GetNearestFile(const char* szFullName, CChars* pszRemaining);
	void			FixParents(void);

protected:
	static bool		SplitNames(CArrayChars* pasNames, const char* szFullName);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CFilenames<M>::Init(void)
{
	mcRoot.InitDirectory("", NULL);
	mbParentsValid = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CFilenames<M>::Kill(void)
{
	mcRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
CFileNode<M>* CFilenames<M>::GetRoot(void)
{
	return &mcRoot;
}


//////////////////////////////////////////////////////////////////////////
//
// The names of a path.  False if there isn't memory for them all: those
// there are could be the path of another file.
//
//////////////////////////////////////////////////////////////////////////
template <class M>
bool CFilenames<M>::SplitNames(CArrayChars* pasNames, const char* szFullName)
{
	CChars	szFake;

	pasNames->Init();
	szFake.Fake(szFullName);
	szFake.Split(pasNames, '/');
	return pasNames->NumElements() == szFake.Occurrences('/') + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
CFileNode<M>* CFilenames<M>::GetNode(const char* szFullName)
{
	CArrayChars		asNames;
	size			i;
	CFileNode<M>*	pcCurrent;
	size			uiNumElements;

	if (!SplitNames(&asNames, szFullName))
	{
		asNames.Kill();
		return NULL;
	}

	pcCurrent = &mcRoot;
	uiNumElements = asNames.NumElements();
	for (i = 0; (i < uiNumElements) && (pcCurrent != NULL); i++)
	{
		pcCurrent = pcCurrent->IsDirectory() ? pcCurrent->Directory()->Get(asNames.GetText(i)) : NULL;
	}
	asNames.Kill();
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
CFileNode<M>* CFilenames<M>::AddFile(const char* szFullName, bool* pbAdded)
{
	CArrayChars		asNames;
	size			i;
	char*			szName;
	CFileNode<M>*	pcCurrent;
	CFileNode<M>*	pcChild;
	size			uiNumElements;
	bool			bAdded;

	mbParentsValid = false;
	bAdded = false;
	pcCurrent = NULL;
	if (SplitNames(&asNames, szFullName))
	{
		pcCurrent = &mcRoot;
	}

	uiNumElements = asNames.NumElements();
	for (i = 0; (i < uiNumElements) && (pcCurrent != NULL); i++)
	{
		if (!pcCurrent->IsDirectory())
		{
			//A file with this name already exists.
			pcCurrent = NULL;
			break;
		}

		szName = asNames.GetText(i);
		pcChild = pcCurrent->Directory()->Get(szName);
		if (pcChild == NULL)
		{
			if (i != uiNumElements - 1)
			{
				pcChild = pcCurrent->Directory()->AddDirectory(szName, pcCurrent);
			}
			else
			{
				pcChild = pcCurrent->Directory()->AddFile(szName, pcCurrent);
				bAdded = pcChild != NULL;
			}
		}
		pcCurrent = pcChild;
	}
	asNames.Kill();

	if (pbAdded)
	{
		*pbAdded = bAdded;
	}
	return pcCurrent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
M* CFilenames<M>::GetNearestFile(const char* szFullName, CChars* pszRemaining)
{
	CChars			szFake;
	CArrayChars		asNames;
	size			i;
	CFileNode<M>*	pcCurrent;
	size			iRemain;
	size			uiLength;
	size			uiNumElements;

	if (!SplitNames(&asNames, szFullName))
	{
		asNames.Kill();
		return NULL;
	}

	pcCurrent = &mcRoot;
	iRemain = 0;
	uiNumElements = asNames.NumElements();
	for (i = 0; (i < uiNumElements) && (pcCurrent != NULL) && pcCurrent->IsDirectory(); i++)
	{
		pcCurrent = pcCurrent->Directory()->Get(asNames.GetText(i));
		iRemain += asNames.Get(i)->Length() + 1;
	}
	asNames.Kill();

	if ((pcCurrent == NULL) || !pcCurrent->IsFile())
	{
		return NULL;
	}
	if (i < uiNumElements)
	{
		szFake.Fake(szFullName);
		uiLength = pszRemaining->Length() + szFake.Length() - iRemain;
		pszRemaining->AppendSubString(szFullName, iRemain, szFake.Length());
		if (pszRemaining->Length() != uiLength)
		{
			//With nothing remaining it would be the file the path names.
			return NULL;
		}
	}
	return pcCurrent->File();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template <class M>
void CFilenames<M>::FixParents(void)
{
	if (!mbParentsValid)
	{
		mcRoot.Directory()->FixParents(&mcRoot);
		mbParentsValid = true;
	}
}


#endif // __FILE_NAMES_H__

