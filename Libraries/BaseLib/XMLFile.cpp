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
#include "TextFile.h"
#include "FileUtil.h"
#include "XMLFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLFile::Init(void)
{
	mcMarkup.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMLFile::Kill(void)
{
	mcMarkup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CXMLFile::Read(const char* szFilename, const char* szDirectory, bool bAnyFolder)
{
	bool			bResult;
	CMarkupDoc*		pcDoc;
	CChars			mszDirectory;

	mszDirectory.Init(szDirectory);

	pcDoc = mcMarkup.mpcDoc;
	bResult = Read(szFilename, pcDoc, &mszDirectory, NULL, bAnyFolder);
	if (!bResult)
	{
		mszDirectory.Kill();
		return false;
	}

	bResult = pcDoc->FixReferences();
	if (!bResult)
	{
		mszDirectory.Kill();
		return false;
	}
	mszDirectory.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The root tag of the file at szPath, or NULL if there is no such file, it can't be read or its root isn't a szRoot.
// No file isn't an error: a program's settings aren't there until they are first written.
//
//////////////////////////////////////////////////////////////////////////
CMarkupTag* CXMLFile::ReadIfThere(const char* szPath, const char* szRoot)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;
	CMarkupTag*	pcRoot;
	bool		bResult;

	if (!cFileUtil.Exists(szPath))
	{
		return NULL;
	}

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szPath, &szName, &szDirectory);
	if (szDirectory.Empty())
	{
		szDirectory.Set(".");
	}
	bResult = Read(szName.Text(), szDirectory.Text());
	szDirectory.Kill();
	szName.Kill();

	pcRoot = (bResult && mcMarkup.mpcDoc) ? mcMarkup.mpcDoc->GetRootTag() : NULL;
	return (pcRoot && pcRoot->Is(szRoot)) ? pcRoot : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CXMLFile::Read(const char* szFilename, CMarkupDoc* pcDoc, CChars* pszDirectory, SReading* psIncluder, bool bAnyFolder)
{
	CXMLParser	cXMLParser;
	CTextFile	cTextFile;
	bool		bResult;
	ETristate	tResult;
	CFileUtil	cFileUtil;
	CChars		szPath;
	SReading	sReading;

	//An included file's name comes from the file that includes it, which may be anyone's.
	if ((psIncluder != NULL) && !bAnyFolder && !cFileUtil.IsPathBelow(szFilename))
	{
		gcLogger.Error2(__METHOD__, " XML file [", psIncluder->szPath, "] includes [", szFilename, "], which is outside its folder.", NULL);
		return false;
	}

	if ((psIncluder != NULL) && cFileUtil.IsAbsolutePath(szFilename))
	{
		szPath.Init(szFilename);
		cFileUtil.FullPath(&szPath);
	}
	else
	{
		szPath.Init(pszDirectory);
		cFileUtil.FullPath(&szPath);
		cFileUtil.AppendToPath(&szPath, szFilename);
		cFileUtil.CollapsePath(&szPath);
	}

	if ((psIncluder != NULL) && psIncluder->IsReading(szPath.Text()))
	{
		gcLogger.Error2(__METHOD__, " XML file [", psIncluder->szPath, "] includes [", szPath.Text(), "], which is being read.", NULL);
		szPath.Kill();
		return false;
	}
	sReading.szPath = szPath.Text();
	sReading.szFilename = szFilename;
	sReading.psIncluder = psIncluder;

	cTextFile.Init();
	bResult = cTextFile.Read(szPath.Text());
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Could not read XML file [", szPath.Text(), "].", NULL);
		cTextFile.Kill();
		szPath.Kill();
		return false;
	}

	cTextFile.PassifyNewlines();
	cXMLParser.Init(cTextFile.Text(), szFilename, pcDoc, &gcLogger);
	tResult = cXMLParser.Parse();
	if (tResult != TRITRUE)
	{
		cXMLParser.Kill();
		cTextFile.Kill();
		szPath.Kill();
		return false;
	}

	bResult = Entities(&cXMLParser, pszDirectory, &sReading, bAnyFolder);
	if (!bResult)
	{
		cXMLParser.Kill();
		cTextFile.Kill();
		szPath.Kill();
		return false;
	}

	cXMLParser.Kill();
	cTextFile.Kill();
	szPath.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szPath is this file or one that includes it.
//
//////////////////////////////////////////////////////////////////////////
bool CXMLFile::SReading::IsReading(const char* szPath) const
{
	const SReading*	psReading;

	for (psReading = this; psReading; psReading = psReading->psIncluder)
	{
		//noinspection HelperBypassed: IsSamePath is LogicimLib's, which BaseLib doesn't use.
		if (StringCompare(psReading->szPath, szPath) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CXMLFile::Entities(CXMLParser* pcXMLParser, CChars* pszDirectory, SReading* psReading, bool bAnyFolder)
{
	size				i;
	CXMLEntity*			pcEntity;
	CMarkup*			pcMarkup;
	CMarkupSubText*		pcSubText;
	CMarkupSubDoc*		pcSubDoc;
	CMarkupDoc*			pcDoc;
	bool				bResult;
	CMarkupDoc*			pcParentDoc;
	size				uiNumEntities;
	CChars				szFilename;
	CFileUtil			cFileUtil;

	pcParentDoc = pcXMLParser->mpcDoc;
	pcMarkup = pcXMLParser->mpcDoc->mpcMarkup;
	uiNumEntities = pcXMLParser->macEntities.NumElements();
	for (i = 0; i <	uiNumEntities; i++)
	{
		pcEntity = pcXMLParser->macEntities.Get(i);
		if ((pcEntity->meType == XET_External) || (pcEntity->meType == XET_ExternalFile))
		{
			pcDoc = pcMarkup->AllocateDoc();
			pcDoc->Init(pcMarkup);
			pcSubDoc = pcMarkup->AllocateSubDoc();
			pcSubDoc->Init(pcEntity->mszName.Text(), pcDoc);
			pcParentDoc->AddSubstitute(pcSubDoc);

			//Its name is from the folder of the file that declares it.  XML writes a path with '/' on every system.
			szFilename.Init();
			if (!cFileUtil.IsAbsolutePath(pcEntity->mszValue.Text()))
			{
				szFilename.Set(psReading->szFilename);
				cFileUtil.FixSeparators(&szFilename);
				cFileUtil.RemoveLastFromPath(&szFilename);
			}
			cFileUtil.AppendToPath(&szFilename, pcEntity->mszValue.Text());
			cFileUtil.FixSeparators(&szFilename);
			bResult = Read(szFilename.Text(), pcDoc, pszDirectory, psReading, bAnyFolder);
			szFilename.Kill();
			if (!bResult)
			{
				return false;
			}
		}
		else if (pcEntity->meType == XET_Internal)
		{
			pcSubText = pcMarkup->AllocateSubText();
			pcSubText->Init(pcEntity->mszName.Text(), pcEntity->mszValue.Text());
			pcParentDoc->AddSubstitute(pcSubText);
		}
	}
	return true;
}
