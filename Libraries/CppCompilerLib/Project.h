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
#ifndef __PROJECT_H__
#define __PROJECT_H__
#include "BaseLib/TextParser.h"
#include "BaseLib/Chars.h"
#include "Library.h"
#include "CPPPreprocessor.h"
#include "CppTokeniser.h"
#include "SourceFile.h"
#include "TranslationUnit.h"
#include "HeaderFileMap.h"

struct SProcessIter
{
	char*				szConfiguration;
	CLibrary*			pcLibrary;
	SCFileIter			sIter;
	CTranslationUnit*	pcFile;
};


class CProject
{
protected:
	CListLibraries			mcLibraries;
	bool					mbDumpLogs;
	bool					mbWritePostFile;	//Each unit's preprocessed text is written to Post\<unit> (WritePost).
	CArrayHeaderNameMap		mcHeaderNames;
	CHeaderFileMap			mcIncludeFiles;
	CPPHeaderCache*			mpcHeaderCache;		//Headers' output kept for all units (SetHeaderCache), NULL for none.
	bool					mbSkipFailedDirectives;	//A failed directive is skipped, not the unit's end (SetSkipFailedDirectives).
	bool					mbFullPathErrors;		//Errors name files by their full paths (SetFullPathErrors).

public:
	void				Init(bool bDumpLogs = false, bool bWritePostFile = false);
	void				Kill(void);
	CLibrary*			AddLibrary(char* szName, char* szBaseDir, bool bIncludeSubDirectories);
	bool				AddIncludeDirectory(char* szBaseDir, bool bIncludeSubDirectories, bool bSystem);
	CLibrary*			GetLibrary(char* szLibrary);
	bool				Process(char* szConfiguration, CChars* pszErrors = NULL, CChars* pszWarnings = NULL);
	bool				ProcessUnit(CTranslationUnit* pcFile, char* szConfiguration, CChars* pszErrors = NULL, CChars* pszWarnings = NULL, CHeaderFile* pcOverridden = NULL, CHeaderFile* pcOverride = NULL);
	void				SetHeaderCache(CPPHeaderCache* pcHeaderCache);
	void				SetSkipFailedDirectives(bool bSkip);
	void				SetFullPathErrors(bool bFullPaths);
	CHeaderFile*		GetIncludeFile(char* szAbsoluteFileName);
	void				CreatePost(void);
	void				WritePost(CTranslationUnit* pcTU);
	CTranslationUnit*	Start(SProcessIter* psIter, char* szConfiguration);
	CTranslationUnit*	Iterate(SProcessIter* psIter);
	void				DumpProcessedCPPFileName(CSourceFile* pcFile);

	bool				AddHeaderFiles(char* szDirectoryName, bool bIncludeSubDirectories, bool bSystem);

protected:
	CTranslationUnit*	StartLibrary(SProcessIter* psIter);
};


#endif // !__PROJECT_H__

