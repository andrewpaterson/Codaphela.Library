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
#include "TranslationUnits.h"
#include "BaseLib/FileUtil.h"
#include "Library.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTranslationUnits::Init(CLibrary* pcLibrary)
{
	mcFiles.Init();
	mpcLibrary = pcLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTranslationUnits::Kill(void)
{
	CTranslationUnit*	pcFile;

	pcFile = mcFiles.GetHead();
	while (pcFile)
	{
		pcFile->KillBlockSets();
		pcFile->Kill();
		pcFile = mcFiles.GetNext(pcFile);
	}

	mcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CTranslationUnits::AddFile(char* szRelativeFileName, bool bLogIncludes)
{
	CChars				szTemp;
	CTranslationUnit*	pcTranslationUnit;

	pcTranslationUnit = mcFiles.InsertAfterTail();
	New<CTranslationUnit>(pcTranslationUnit);

	szTemp.Init(mpcLibrary->GetBaseDir());
	szTemp.Append(FILE_SEPARATOR);
	szTemp.Append(szRelativeFileName);
	pcTranslationUnit->Init(szTemp.Text(), mpcLibrary, bLogIncludes);
	szTemp.Kill();

	return pcTranslationUnit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CTranslationUnits::GetFirst(void)
{
	return mcFiles.GetHead();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CTranslationUnits::GetNext(CTranslationUnit* pcCurrent)
{
	return mcFiles.GetNext(pcCurrent);
}

