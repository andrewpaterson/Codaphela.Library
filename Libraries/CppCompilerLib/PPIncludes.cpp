/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include "BaseLib/FNVHash.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "NameSet.h"
#include "PPIncludes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::Init(void)
{
	mcHeaderNames.Init();
	mcHeadersStack.Init();
	mcPragmaOnce.Init();
	muiIncludeDirectories = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::Kill(void)
{
	mcHeadersStack.Kill();
	mcPragmaOnce.Kill();
	mcHeaderNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An include directory, searched after those added before it.
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::AddDirectory(CHeaderFiles* pcHeaderNameMap)
{
	mcHeaderNames.Add(pcHeaderNameMap);
}


//////////////////////////////////////////////////////////////////////////
//
// A header found in pcHeaderNameMap is being read: #include_next in it
// looks in the directories after that one (Find).
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::EnterDirectory(CHeaderFiles* pcHeaderNameMap)
{
	CHeaderNameMapDirectory*	pcDirectory;

	pcDirectory = mcHeadersStack.Add();
	pcDirectory->Init(pcHeaderNameMap);
}


//////////////////////////////////////////////////////////////////////////
//
// The header EnterDirectory was told of has ended.
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::LeaveDirectory(void)
{
	CHeaderNameMapDirectory*	pcDirectory;

	pcDirectory = mcHeadersStack.Tail();
	pcDirectory->Kill();
	mcHeadersStack.Pop();
}


//////////////////////////////////////////////////////////////////////////
//
// The header had #pragma once in it, and is not read again.
//
//////////////////////////////////////////////////////////////////////////
bool CPPIncludes::IsOnce(CSourceFile* pcFile)
{
	return mcPragmaOnce.HasKey(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::SetOnce(CSourceFile* pcFile)
{
	mcPragmaOnce.Put(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The include directories, hashed (never 0): what finding a header in
// them depends on, for the header cache.
//
//////////////////////////////////////////////////////////////////////////
uint64 CPPIncludes::DirectoriesKey(void)
{
	size		i;
	uint64		uiHash;

	if (muiIncludeDirectories == 0)
	{
		uiHash = FNV_HASH64_START;
		for (i = 0; i < mcHeaderNames.NumElements(); i++)
		{
			uiHash = FNVMix64(uiHash, (uint64)(size)*mcHeaderNames.Get(i));
		}
		muiIncludeDirectories = (uiHash == 0) ? 1 : uiHash;
	}
	return muiIncludeDirectories;
}


//////////////////////////////////////////////////////////////////////////
//
// pcFile's directory hashed after uiIncluding (the directories of the files
// including it).
//
//////////////////////////////////////////////////////////////////////////
uint64 CPPIncludes::DirectoriesHash(CSourceFile* pcFile, uint64 uiIncluding)
{
	CChars	szPath;
	uint64	uiHash;

	pcFile->Path(&szPath);
	szPath.Replace('\\', '/');
	uiHash = CNameSet::Hash(szPath.Text(), szPath.Length());
	szPath.Kill();
	return FNVMix64(uiIncluding, uiHash);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
static bool IsPathPrefix(char* szPath, const char* szBase, size iBaseLength)
{
	size	i;
	char	c1;
	char	c2;

	//Either separator matches; case is ignored only where file names ignore it (CPP_HEADER_NAMES_CASE_SENSITIVE).
	for (i = 0; i < iBaseLength; i++)
	{
		c1 = szPath[i];
		c2 = szBase[i];
		if (c1 == '\\')
		{
			c1 = '/';
		}
		if (c2 == '\\')
		{
			c2 = '/';
		}
		if (!CPP_HEADER_NAMES_CASE_SENSITIVE)
		{
			c1 = ToLower(c1);
			c2 = ToLower(c2);
		}
		if (c1 != c2)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A relative include path ("/" separated) with its "." parts and its
// "dir/.." pairs taken out: "Sub/../Engine.h" is "Engine.h".  False if it
// goes above where it starts ("../Engine.h"), when it is left as it was.
//
//////////////////////////////////////////////////////////////////////////
bool CollapseIncludePath(CChars* pszPath)
{
	CArrayChars	aszParts;
	CArrayChars	aszKept;
	CChars*		pszPart;
	size		i;
	bool		bInside;

	aszParts.Init();
	aszParts.Split(pszPath->Text(), '/');
	aszKept.Init();
	bInside = true;
	for (i = 0; (i < aszParts.NumElements()) && bInside; i++)
	{
		pszPart = aszParts.Get(i);
		if (pszPart->Empty() || pszPart->Equals("."))
		{
			continue;
		}
		if (pszPart->Equals(".."))
		{
			if (aszKept.NumElements() == 0)
			{
				bInside = false;
			}
			else
			{
				aszKept.RemoveTail();
			}
			continue;
		}
		aszKept.Add(pszPart->Text());
	}
	if (bInside)
	{
		pszPath->Clear();
		for (i = 0; i < aszKept.NumElements(); i++)
		{
			if (i > 0)
			{
				pszPath->Append('/');
			}
			pszPath->Append(aszKept.GetText(i));
		}
	}
	aszKept.Kill();
	aszParts.Kill();
	return bInside;
}


//////////////////////////////////////////////////////////////////////////
//
// The header #include names (pcInclude, between its quotes or <>), and the
// include directory it was found in: NULL for both if it isn't found.
// pcSources gives the files including the one with the #include.
//
//////////////////////////////////////////////////////////////////////////
void CPPIncludes::Find(CExternalString* pcInclude, bool bSystemFile, bool bNext, CPPSourceStack* pcSources, CHeaderFile** ppcCFile, CHeaderFiles** ppcHeaderNameMap)
{
	CChars						szInclude;
	CChars						szPath;
	CChars						szRelative;
	size						i;
	size						j;
	size						iFirst;
	size						iBaseLength;
	CHeaderFiles*				pcHeaderNameMap;
	CHeaderFile*				pcHeaderFile;
	CHeaderNameMapDirectory*	pcCurrentDirectory;
	SPPSource*					psSource;
	const char*					szBase;
	bool						bCovered;
	bool						bLeaves;
	CFileUtil					cFileUtil;

	*ppcCFile = NULL;
	*ppcHeaderNameMap = NULL;

	szInclude.Init(pcInclude->msz, 0, pcInclude->miLen);

	//A full path ("D:\Output\File.h", "/home/Output/File.h") is that file, wherever it is: not joined to the including
	//file's directory (which made "\D:\Output\File.h" on Windows) or looked for in the include directories.
	if (cFileUtil.IsAbsolutePath(szInclude.Text()) && (mcHeaderNames.NumElements() > 0))
	{
		szInclude.Replace('/', FILE_SEPARATOR[0]);
		cFileUtil.CollapsePath(&szInclude);
		pcHeaderFile = (*mcHeaderNames.Get(0))->FindOutside(szInclude.Text());
		if (pcHeaderFile)
		{
			*ppcCFile = pcHeaderFile;
			*ppcHeaderNameMap = *mcHeaderNames.Get(0);
		}
		szInclude.Kill();
		return;
	}
	szInclude.Replace('\\', '/');

	//A quoted include is looked for in the directory of the file that includes it, then in the directories of the files
	//that included that (as MSVC does), then in the include directories.  [cpp.include] 3
	if (!bSystemFile && !bNext)
	{
		for (i = pcSources->NumSources(); i > 0; i--)
		{
			psSource = pcSources->Get(i - 1);
			if (psSource->eType != PPST_File)
			{
				continue;
			}

			psSource->pcFile->Path(&szPath);
			szPath.Replace('\\', '/');
			bCovered = false;
			bLeaves = false;
			for (j = 0; j < mcHeaderNames.NumElements(); j++)
			{
				pcHeaderNameMap = *mcHeaderNames.Get(j);
				szBase = pcHeaderNameMap->GetBaseDirectory();
				iBaseLength = pcHeaderNameMap->GetBaseDirectoryLength();
				if ((szPath.Length() >= iBaseLength) && IsPathPrefix(szPath.Text(), szBase, iBaseLength) && ((szPath.Length() == iBaseLength) || (szPath.GetChar(iBaseLength) == '/') || (szPath.GetChar(iBaseLength) == '\\')))
				{
					bCovered = true;
					szRelative.Init();
					if (szPath.Length() > iBaseLength)
					{
						szRelative.Append(szPath.Text(iBaseLength + 1));
						szRelative.Append('/');
					}
					szRelative.Append(szInclude);

					//"../Engine.h" from Sub/User.cpp is Engine.h in the same include directory.
					if (CollapseIncludePath(&szRelative))
					{
						pcHeaderFile = pcHeaderNameMap->GetFile(szRelative.Text());
					}
					else
					{
						bLeaves = true;
						pcHeaderFile = NULL;
					}
					szRelative.Kill();
					if (pcHeaderFile)
					{
						*ppcCFile = pcHeaderFile;
						*ppcHeaderNameMap = pcHeaderNameMap;
						szPath.Kill();
						szInclude.Kill();
						return;
					}
				}
			}

			//Going up out of every include directory ("../Engine.h" from Tool/Tool.cpp), or from a file in none of them,
			//it is looked for on the disk from the file's directory, as MSVC looks for it.
			if ((bLeaves || !bCovered) && (mcHeaderNames.NumElements() > 0))
			{
				szRelative.Init(szPath);
				szRelative.Append('/');
				szRelative.Append(szInclude);
				szRelative.Replace('/', FILE_SEPARATOR[0]);
				cFileUtil.CollapsePath(&szRelative);
				pcHeaderFile = (*mcHeaderNames.Get(0))->FindOutside(szRelative.Text());
				szRelative.Kill();
				if (pcHeaderFile)
				{
					*ppcCFile = pcHeaderFile;
					*ppcHeaderNameMap = *mcHeaderNames.Get(0);
					szPath.Kill();
					szInclude.Kill();
					return;
				}
			}
			szPath.Kill();
		}
	}

	//#include_next only searches the include directories after the one the current file was found in.
	iFirst = 0;
	if (bNext)
	{
		pcCurrentDirectory = mcHeadersStack.Tail();
		if (pcCurrentDirectory)
		{
			for (i = 0; i < mcHeaderNames.NumElements(); i++)
			{
				if (*mcHeaderNames.Get(i) == pcCurrentDirectory->mpcHeaderNameMap)
				{
					iFirst = i + 1;
					break;
				}
			}
		}
	}

	//"./Engine.h" and "Sub/../Engine.h" are Engine.h in an include directory too.
	CollapseIncludePath(&szInclude);
	for (i = iFirst; i < mcHeaderNames.NumElements(); i++)
	{
		pcHeaderNameMap = *mcHeaderNames.Get(i);
		pcHeaderFile = pcHeaderNameMap->GetFile(szInclude.Text());
		if (pcHeaderFile)
		{
			*ppcCFile = pcHeaderFile;
			*ppcHeaderNameMap = pcHeaderNameMap;
			break;
		}
	}
	szInclude.Kill();
}
