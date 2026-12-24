/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "HeaderFiles.h"
#include "HeaderFileMap.h"
#include "BaseLib/ErrorHandler.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHeaderFiles::Init(char* szBaseDirectory, CHeaderFileMap* pcFileMap, bool bIncludeSubDirectories, bool bSystem)
{
	CFileUtil	cFileUtil;
	CChars		sz;

	//Initialised even for a directory that doesn't exist: it is searched and killed like any other, and has no files.
	//The directory is a full path, as the files found in it are (AddFiles) and the files including them are.
	mszBaseDirectory.Init(szBaseDirectory);
	cFileUtil.FullPath(&mszBaseDirectory);
	//Include names are not case sensitive on Windows (CPP_HEADER_NAMES_CASE_SENSITIVE).
	mcFileNames.Init(CPP_HEADER_NAMES_CASE_SENSITIVE, false);
	mpcFileMap = pcFileMap;
	mbSystem = bSystem;
	mbSubDirectories = bIncludeSubDirectories;

	if (!cFileUtil.Exists(szBaseDirectory))
	{
		sz.Init("Directory [");
		sz.Append(szBaseDirectory);
		sz.Append("] does not exist.");
		gcUserError.Set(sz.Text());
		sz.Kill();
		return false;
	}

	AddFiles(bIncludeSubDirectories);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeaderFiles::Kill(void)
{
	mcFileNames.Kill();
	mszBaseDirectory.Kill();
	mpcFileMap = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A header's name: a file with no extension (as C++'s own, <new>) or with
// a header's (CPP_HEADER_EXTENSIONS).
//
//////////////////////////////////////////////////////////////////////////
static bool IsHeaderName(const char* szName)
{
	static const char*	aszExtensions[] = { CPP_HEADER_EXTENSIONS, NULL };
	CFileUtil			cFileUtil;
	size				i;

	if (FindPathExtension(szName) == NULL)
	{
		return true;
	}
	for (i = 0; aszExtensions[i]; i++)
	{
		if (cFileUtil.IsExtension((char*)szName, (char*)aszExtensions[i]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The directory's headers (IsHeaderName).
//
//////////////////////////////////////////////////////////////////////////
void CHeaderFiles::AddFiles(bool bIncludeSubDirectories)
{
	CArrayChars			aszFileNames;
	CFileUtil			cFileUtil;
	char*				szFile;
	const char*			szName;
	size				iBaseDirLen;
	size				j;

	iBaseDirLen = mszBaseDirectory.Length();
	aszFileNames.Init();
	cFileUtil.FindAllFiles(mszBaseDirectory.Text(), &aszFileNames, bIncludeSubDirectories, false);

	//The map is every directory's, and a directory can be added while units are compiled (the indexer adds a unit's own
	//directory when it first meets it): its headers go in under the map's lock, as GetFile's do.
	mpcFileMap->Lock();
	for (j = 0; j < aszFileNames.NumElements(); j++)
	{
		szFile = aszFileNames.Get(j)->Text();
		szName = &szFile[iBaseDirLen + 1];
		if (IsHeaderName(szName))
		{
			AddFile((char*)szName);
		}
	}
	mpcFileMap->Unlock();
	aszFileNames.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CHeaderFiles::AddFile(char* szRelativeFileName)
{
	CHeaderFile*	pcHeader;
	CChars			szShortName;
	CChars			szFullName;

	szFullName.Init(mszBaseDirectory);
	szFullName.Append(FILE_SEPARATOR);
	szFullName.Append(szRelativeFileName);
	//A header found by its path ("Sub/Deep.h") is kept under the name the disk gives it (Sub\Deep.h on Windows).
	szFullName.Replace('/', FILE_SEPARATOR[0]);
	pcHeader = mpcFileMap->AddFile(szFullName.Text(), mbSystem);
	szFullName.Kill();

	szShortName.Init(szRelativeFileName);
	szShortName.Replace('\\', '/');
	if (!mcFileNames.HasKey(szShortName.Text()))
	{
		mcFileNames.Put(szShortName.Text(), &pcHeader);
	}
	szShortName.Kill();

	return pcHeader;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CHeaderFiles::GetFile(char* szRelativeFileName)
{
	CHeaderFile**	ppcHeaderFile;

	if (mbSubDirectories)
	{
		//Every header it can have was listed when it was made, and isn't changed after.  Another file an #include names
		//("Libc65/softfloat.cpp") is looked for on the disk.
		ppcHeaderFile = mcFileNames.Get(szRelativeFileName);
		if (ppcHeaderFile)
		{
			return *ppcHeaderFile;
		}
		return IsHeaderName(szRelativeFileName) ? NULL : FindNonHeader(szRelativeFileName);
	}
	return FindInSubDirectory(szRelativeFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// szRelativeFileName in a directory added without its sub directories.  A
// header in it was listed when it was made; one in a sub directory
// ("BaseLib/Chars.h"), or a file that isn't a header ("Libc65/
// softfloat.cpp", an #include can name any file), is the file if it is
// there, remembered either way so the disk is looked at once for each
// name.  Units compiled
// at the same time ask, so the project's header map's lock is held.  A
// name that leaves the directory ("../x.h", "/x.h") isn't looked for.
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CHeaderFiles::FindInSubDirectory(char* szRelativeFileName)
{
	CHeaderFile**	ppcHeaderFile;
	CHeaderFile*	pcHeaderFile;
	CFileUtil		cFileUtil;
	CChars			szFullName;

	if ((szRelativeFileName[0] == '/') || (strstr(szRelativeFileName, "..") != NULL) || (strchr(szRelativeFileName, ':') != NULL))
	{
		return NULL;
	}

	mpcFileMap->Lock();
	ppcHeaderFile = mcFileNames.Get(szRelativeFileName);
	if (ppcHeaderFile)
	{
		pcHeaderFile = *ppcHeaderFile;
	}
	else
	{
		pcHeaderFile = NULL;
		if ((strchr(szRelativeFileName, '/') != NULL) || !IsHeaderName(szRelativeFileName))
		{
			szFullName.Init(mszBaseDirectory);
			cFileUtil.AppendToPath(&szFullName, szRelativeFileName);
			if (cFileUtil.Exists(szFullName.Text()) && !cFileUtil.IsDirectory(szFullName.Text()))
			{
				pcHeaderFile = AddFile(szRelativeFileName);
			}
			szFullName.Kill();
		}
		if (!pcHeaderFile)
		{
			mcFileNames.Put(szRelativeFileName, &pcHeaderFile);
		}
	}
	mpcFileMap->Unlock();
	return pcHeaderFile;
}


//////////////////////////////////////////////////////////////////////////
//
// A file that isn't a header (IsHeaderName) by its name in a directory
// added with its sub directories, which only listed its headers: the
// file if it is there (FindOutside), else NULL.  Not remembered: the
// directory's names aren't changed after it is made, and such includes
// are rare.
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CHeaderFiles::FindNonHeader(char* szRelativeFileName)
{
	CHeaderFile*	pcHeaderFile;
	CFileUtil		cFileUtil;
	CChars			szFullName;

	if ((szRelativeFileName[0] == '/') || (strstr(szRelativeFileName, "..") != NULL) || (strchr(szRelativeFileName, ':') != NULL))
	{
		return NULL;
	}
	szFullName.Init(mszBaseDirectory);
	cFileUtil.AppendToPath(&szFullName, szRelativeFileName);
	pcHeaderFile = FindOutside(szFullName.Text());
	szFullName.Kill();
	return pcHeaderFile;
}


//////////////////////////////////////////////////////////////////////////
//
// A header by its full path, wherever it is (a quoted #include going up
// out of every include directory, found as MSVC finds it from the
// including file's directory): the file map's header for it, the same as
// a directory's if one has it, added if the file is there.  NULL if it
// isn't.  It is kept under the name the disk gives it, as AddFile's are:
// one spelt with both separators would be a second file.
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CHeaderFiles::FindOutside(char* szAbsoluteFileName)
{
	CHeaderFile*	pcHeaderFile;
	CFileUtil		cFileUtil;
	CChars			szFullName;

	if (!cFileUtil.Exists(szAbsoluteFileName) || cFileUtil.IsDirectory(szAbsoluteFileName))
	{
		return NULL;
	}
	szFullName.Init(szAbsoluteFileName);
	szFullName.Replace('/', FILE_SEPARATOR[0]);
	mpcFileMap->Lock();
	pcHeaderFile = mpcFileMap->AddFile(szFullName.Text(), mbSystem);
	mpcFileMap->Unlock();
	szFullName.Kill();
	return pcHeaderFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHeaderFiles::HasSubDirectories(void) const
{
	return mbSubDirectories;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CHeaderFiles::GetBaseDirectoryLength(void) const
{
	return mszBaseDirectory.Length();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHeaderFiles::GetBaseDirectory(void) const
{
	return mszBaseDirectory.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeaderFiles::Dump(void)
{
	CHeaderFile*	pcHeader;
	CChars			sz;
	SMapIterator	sIter;
	bool			bResult;
	char*			szName;

	sz.Init();
	bResult = mcFileNames.StartIteration(&sIter, (void**)&szName, NULL, (void**)&pcHeader, NULL);
	while (bResult)
	{
		sz.Append(szName);
		sz.AppendNewLine();
		bResult = mcFileNames.Iterate(&sIter, (void**)&szName, NULL, (void**)&pcHeader, NULL);
	}
	sz.Dump();
	sz.Kill();
}

