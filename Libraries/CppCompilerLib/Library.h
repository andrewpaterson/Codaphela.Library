/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2022 Andrew Paterson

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
#ifndef __LIBRARY_H__
#define __LIBRARY_H__
#include "BaseLib/LinkedListTemplate.h"
#include "Config.h"
#include "TranslationUnits.h"
#include "HeaderFiles.h"


struct SCFileIter
{
	CTranslationUnit*	pcLast;
	bool				bValid;
};


class CLibrary
{
protected:
	CTranslationUnits	mcTranslationUnits;
	CHeaderFiles		mcHeaderNameMap;
	CChars				mszName;
	CChars				mszBaseDirectory;
	CListConfigs		mcConfigs;

public:
	void				Init(char* szName, char* szBaseDir, bool bIncludeSubDirectories, CHeaderFileMap* pcHeaderFileMap);
	void				Kill(void);
	CTranslationUnit*	AddTranslationUnit(char* szRelativeNameFile, bool bLogIncludes = false);
	CHeaderFile*		AddHeaderFile(char* szRelativeNameFile);
	CConfig*			AddConfiguration(char* szConfig);
	CConfig*			GetConfig(char* szConfiguration);
	CTranslationUnit*	GetFirstTranslationUnit(SCFileIter* psIter);
	CTranslationUnit*	GetNextTranslationUnit(SCFileIter* psIter);
	const char*			GetBaseDir(void) const;
	const char*			GetName(void) const;
	bool				IsNamed(char* szName);
	CHeaderFiles*		GetHeaderFiles(void);
};


typedef CLinkedListTemplate<CLibrary>	CListLibraries;


#endif // !__LIBRARY_H__

