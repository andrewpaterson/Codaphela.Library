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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/FileUtil.h"
#include "VisualStudioProject.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVisualStudioProject::Init(void)
{
	mszDirectory.Init();
	maszSources.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVisualStudioProject::Kill(void)
{
	maszSources.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the project's sources that szPlatform builds, which are in the
// project's directory.  Returns false if the file can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CVisualStudioProject::Read(const char* szProjectFile, const char* szPlatform)
{
	CTextFile	cFile;
	CFileUtil	cFileUtil;
	CChars		szSource;
	const char*	szText;
	const char*	szStart;
	const char*	szEnd;
	const char*	szTag;

	mszDirectory.Kill();
	mszDirectory.Init(szProjectFile);
	cFileUtil.FullPath(&mszDirectory);
	cFileUtil.RemoveLastFromPath(&mszDirectory);

	cFile.Init();
	if (!cFile.Read((char*)szProjectFile))
	{
		cFile.Kill();
		return false;
	}

	szTag = "<ClCompile Include=\"";
	szText = cFile.Text();
	for (szStart = strstr(szText, szTag); szStart; szStart = strstr(szEnd, szTag))
	{
		szStart += strlen(szTag);
		szEnd = strchr(szStart, '"');
		if (!szEnd)
		{
			break;
		}
		if (IsExcluded(szEnd, strstr(szEnd, "</ClCompile>"), szPlatform))
		{
			continue;
		}
		szSource.Init();
		szSource.Append((char*)szStart, (int)(szEnd - szStart));
		szSource.Replace('\\', FILE_SEPARATOR[0]);
		MatchCase(&szSource);
		maszSources.Add(szSource.Text());
		szSource.Kill();
	}
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ClCompile item from szItem (after its Include) is excluded
// from szPlatform's build: an ExcludedFromBuild of true with no Condition
// or one naming szPlatform ('Win32'), before szItemEnd (its
// </ClCompile>).  A self-closed item has no settings.
//
//////////////////////////////////////////////////////////////////////////
bool CVisualStudioProject::IsExcluded(const char* szItem, const char* szItemEnd, const char* szPlatform)
{
	const char*	szClose;
	const char*	szExcluded;
	const char*	szValue;
	const char*	szCondition;
	CChars		szQuoted;
	bool		bExcluded;

	szClose = strchr(szItem, '>');
	if (!szClose || (szClose[-1] == '/'))
	{
		return false;
	}
	szQuoted.Init("'")->Append(szPlatform)->Append("'");
	bExcluded = false;
	for (szExcluded = strstr(szClose, "<ExcludedFromBuild"); !bExcluded && szExcluded && (!szItemEnd || (szExcluded < szItemEnd)); szExcluded = strstr(szExcluded + 1, "<ExcludedFromBuild"))
	{
		szValue = strchr(szExcluded, '>');
		if (!szValue || (strncmp(szValue + 1, "true", 4) != 0))
		{
			continue;
		}
		szCondition = strstr(szExcluded, "Condition=");
		if (!szCondition || (szCondition > szValue))
		{
			bExcluded = true;
		}
		else
		{
			szCondition = strstr(szCondition, szQuoted.Text());
			bExcluded = szCondition && (szCondition < szValue);
		}
	}
	szQuoted.Kill();
	return bExcluded;
}


//////////////////////////////////////////////////////////////////////////
//
// pszSource (relative to the project's directory) named as its directories
// and file are, a part at a time: each is the entry of the directory it is
// in that is it ignoring case.  A part nothing matches (a file that isn't
// there) is left as it was written.
//
//////////////////////////////////////////////////////////////////////////
void CVisualStudioProject::MatchCase(CChars* pszSource)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszParts;
	CArrayChars	aszEntries;
	CChars		szDirectory;
	CChars		szMatched;
	CChars		szName;
	char*		szPart;
	size		i;
	size		j;

	aszParts.Init();
	pszSource->Split(&aszParts, FILE_SEPARATOR[0]);
	szDirectory.Init(mszDirectory);
	szMatched.Init();
	for (i = 0; i < aszParts.NumElements(); i++)
	{
		szPart = aszParts.GetText(i);
		szName.Init(szPart);
		if ((StringCompare(szPart, ".") != 0) && (StringCompare(szPart, "..") != 0))
		{
			aszEntries.Init();
			cFileUtil.FindAllDirectories(szDirectory.Text(), &aszEntries, true);
			cFileUtil.FindAllFiles(szDirectory.Text(), &aszEntries, false, true);
			for (j = 0; j < aszEntries.NumElements(); j++)
			{
				szName.Kill();
				szName.Init(aszEntries.GetText(j));
				cFileUtil.RemovePath(&szName);
				if (szName.EqualsIgnoreCase(szPart))
				{
					break;
				}
			}
			if (j == aszEntries.NumElements())
			{
				szName.Kill();
				szName.Init(szPart);
			}
			aszEntries.Kill();
		}
		if (i > 0)
		{
			szMatched.Append(FILE_SEPARATOR[0]);
		}
		szMatched.Append(szName);
		cFileUtil.AppendToPath(&szDirectory, szName.Text());
		szName.Kill();
	}
	pszSource->Kill();
	pszSource->Init(szMatched);
	szMatched.Kill();
	szDirectory.Kill();
	aszParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CVisualStudioProject::GetDirectory(void) const
{
	return mszDirectory.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVisualStudioProject::NumSources(void) const
{
	return maszSources.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CVisualStudioProject::GetSource(size uiIndex)
{
	return maszSources.GetText(uiIndex);
}

