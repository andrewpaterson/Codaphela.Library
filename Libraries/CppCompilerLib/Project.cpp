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
#include "BaseLib/FileUtil.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "Project.h"


//////////////////////////////////////////////////////////////////////////
//
// bWritePostFile: each unit's preprocessed text is written to Post\<unit> as it is processed (for looking at,
// nothing reads it back).
//
//////////////////////////////////////////////////////////////////////////
void CProject::Init(bool bDumpLogs, bool bWritePostFile)
{
	mcLibraries.Init();

	mbDumpLogs = bDumpLogs;
	mbWritePostFile = bWritePostFile;
	mcIncludeFiles.Init();
	mcHeaderNames.Init();
	mpcHeaderCache = NULL;
	mbSkipFailedDirectives = false;
	mbFullPathErrors = false;
}


//////////////////////////////////////////////////////////////////////////
//
// With bSkip a unit's directive that fails (an #include that can't be
// found) is skipped and the rest of the unit preprocessed, as a code model
// wants (CCPPPreprocessor::SetSkipFailedDirectives).  The unit still fails.
//
//////////////////////////////////////////////////////////////////////////
void CProject::SetSkipFailedDirectives(bool bSkip)
{
	mbSkipFailedDirectives = bSkip;
}


//////////////////////////////////////////////////////////////////////////
//
// The units' preprocessor errors name files by their full paths, for a
// code model that opens them (CCPPPreprocessor::SetFullPathErrors).
//
//////////////////////////////////////////////////////////////////////////
void CProject::SetFullPathErrors(bool bFullPaths)
{
	mbFullPathErrors = bFullPaths;
}


//////////////////////////////////////////////////////////////////////////
//
// The units' preprocessors keep headers' output in pcHeaderCache, and a
// unit that includes a header with the macros another unit did gets it
// from there (CCPPPreprocessor::SetHeaderCache).  The output is the same.
// NULL preprocesses every header in every unit.
//
//////////////////////////////////////////////////////////////////////////
void CProject::SetHeaderCache(CPPHeaderCache* pcHeaderCache)
{
	mpcHeaderCache = pcHeaderCache;
}


//////////////////////////////////////////////////////////////////////////
//
// The header found at szAbsoluteFileName so far, NULL if no unit has
// included it: an editor can give it text it hasn't saved.
//
//////////////////////////////////////////////////////////////////////////
CHeaderFile* CProject::GetIncludeFile(char* szAbsoluteFileName)
{
	return mcIncludeFiles.GetFile(szAbsoluteFileName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProject::Kill(void)
{
	CLibrary*		pcLibrary;
	CHeaderFiles*	pcHeaderNameMap;
	size			i;

	for (i = 0; i < mcHeaderNames.NumElements(); i++)
	{
		pcHeaderNameMap = mcHeaderNames.Get(i);
		pcHeaderNameMap->Kill();
	}

	mcHeaderNames.Kill();

	pcLibrary = mcLibraries.GetHead();
	while (pcLibrary)
	{
		pcLibrary->Kill();
		pcLibrary = mcLibraries.GetNext(pcLibrary);
	}
	mcLibraries.Kill();

	mcIncludeFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLibrary* CProject::AddLibrary(char* szName, char* szBaseDir, bool bIncludeSubDirectories)
{
	CLibrary*	pcLibrary;

	pcLibrary = mcLibraries.InsertAfterTail();
	pcLibrary->Init(szName, szBaseDir, bIncludeSubDirectories, &mcIncludeFiles);

	return pcLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
// False if szBaseDir doesn't exist (gcUserError says so); it is still
// added, with no files.
//
//////////////////////////////////////////////////////////////////////////
bool CProject::AddIncludeDirectory(char* szBaseDir, bool bIncludeSubDirectories, bool bSystem)
{
	return AddHeaderFiles(szBaseDir, bIncludeSubDirectories, bSystem);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CLibrary* CProject::GetLibrary(char* szLibrary)
{
	CLibrary*	pcLibrary;

	pcLibrary = mcLibraries.GetHead();
	while (pcLibrary)
	{
		if (pcLibrary->IsNamed(szLibrary))
		{
			return pcLibrary;
		}
		pcLibrary = mcLibraries.GetNext(pcLibrary);
	}
	return NULL;
}


/////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CProject::Start(SProcessIter* psIter, char* szConfiguration)
{
	psIter->szConfiguration = szConfiguration;
	psIter->pcLibrary = mcLibraries.GetHead();
	return StartLibrary(psIter);
}


/////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CProject::Iterate(SProcessIter* psIter)
{
	if (!psIter->pcLibrary)
	{
		return NULL;
	}

	if (psIter->pcLibrary->GetConfig(psIter->szConfiguration))
	{
		psIter->pcFile = psIter->pcLibrary->GetNextTranslationUnit(&psIter->sIter);
		if (psIter->pcFile)
		{
			return psIter->pcFile;
		}
	}
	psIter->pcLibrary = mcLibraries.GetNext(psIter->pcLibrary);
	return StartLibrary(psIter);
}


/////////////////////////////////////////////////////////////////////////
//
// Returns the first translation unit of psIter->pcLibrary or of the
// libraries after it, skipping libraries without the configuration and
// libraries with no translation units.  psIter->pcLibrary is left on the
// library the unit is from, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CTranslationUnit* CProject::StartLibrary(SProcessIter* psIter)
{
	while (psIter->pcLibrary)
	{
		if (psIter->pcLibrary->GetConfig(psIter->szConfiguration))
		{
			psIter->pcFile = psIter->pcLibrary->GetFirstTranslationUnit(&psIter->sIter);
			if (psIter->pcFile)
			{
				return psIter->pcFile;
			}
		}
		psIter->pcLibrary = mcLibraries.GetNext(psIter->pcLibrary);
	}
	return NULL;
}


/////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CProject::Process(char* szConfiguration, CChars* pszErrors, CChars* pszWarnings)
{
	CTranslationUnit*	pcFile;
	SProcessIter		sPreIter;
	bool				bTotalResult;

	CreatePost();

	bTotalResult = true;
	pcFile = Start(&sPreIter, szConfiguration);
	while (pcFile)
	{
		bTotalResult &= ProcessUnit(pcFile, szConfiguration, pszErrors, pszWarnings);
		pcFile = Iterate(&sPreIter);
	}

	return bTotalResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Preprocesses one translation unit (its tokens replace any it had).  A
// unit can be preprocessed just before it is compiled, and its tokens
// cleared (GetTokens()->Clear()) once it is: CreatePost first.  Units can
// be preprocessed at the same time, on other threads (the headers they
// share are tokenised once, locked: CCPPPreprocessor::TokeniseFile).
// With pasOverrides, each one's pcOverride (another file of its
// pcOverridden's name, the caller's) is preprocessed where pcOverridden
// is included (CCPPPreprocessor::AddFileOverride).
//
//////////////////////////////////////////////////////////////////////////
bool CProject::ProcessUnit(CTranslationUnit* pcFile, char* szConfiguration, CChars* pszErrors, CChars* pszWarnings, CArrayHeaderOverrides* pasOverrides)
{
	CConfig*			pcConfig;
	bool				bResult;
	CCPPPreprocessor	cPreprocessor;

	//Its name is said only with the logs: a program indexing many units (hcp65index -analyse) prints its own output.
	if (mbDumpLogs)
	{
		DumpProcessedCPPFileName(pcFile);
	}

	pcConfig = pcFile->GetLibrary()->GetConfig(szConfiguration);

	cPreprocessor.Init(pcConfig);
	cPreprocessor.AddIncludeDirectories(&mcHeaderNames);
	cPreprocessor.AddIncludeDirectory(pcFile->GetLibrary()->GetHeaderFiles());
	cPreprocessor.LogDumping(mbDumpLogs);
	cPreprocessor.SetHeaderCache(mpcHeaderCache);
	cPreprocessor.AddFileOverrides(pasOverrides);
	cPreprocessor.SetSkipFailedDirectives(mbSkipFailedDirectives);
	cPreprocessor.SetFullPathErrors(mbFullPathErrors);

	bResult = cPreprocessor.PreprocessTranslationUnit(pcFile);
	if (pszErrors)
	{
		pszErrors->Append(cPreprocessor.GetErrors()->Text());
	}
	if (pszWarnings)
	{
		pszWarnings->Append(cPreprocessor.GetWarnings()->Text());
	}

	if (mbWritePostFile)
	{
		WritePost(pcFile);
	}

	cPreprocessor.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CProject::DumpProcessedCPPFileName(CSourceFile* pcFile)
{
	CChars			sz;

	sz.Init("Process (");
	sz.Append(pcFile->ShortName());
	sz.Append(")\n");
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty Post directory (in the current directory) for the units' Post files, when they are written
// (bWritePostFile).
//
//////////////////////////////////////////////////////////////////////////
void CProject::CreatePost(void)
{
	CFileUtil	cFileUtil;
	CChars		szPath;

	if (!mbWritePostFile)
	{
		return;
	}
	szPath.Init("Post");
	cFileUtil.FullPath(&szPath);
	cFileUtil.RemoveDir(szPath.Text());
	cFileUtil.MakeDir(szPath.Text());
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's preprocessed text to Post\<unit> (in the current directory), replacing the file's contents.
//
//////////////////////////////////////////////////////////////////////////
void CProject::WritePost(CTranslationUnit* pcTU)
{
	CFileUtil		cFileUtil;
	CFileBasic		cDestFile;
	CChars			sz;
	CChars			szPath;

	szPath.Init("Post");
	cFileUtil.FullPath(&szPath);
	cFileUtil.AppendToPath(&szPath, pcTU->ShortName());

	cDestFile.Init(DiskFile(szPath.Text()));
	cDestFile.Open(EFM_ReadWrite_Create);
	sz.Init();

	pcTU->Print(&sz);
	cDestFile.Write(sz.Text(), sz.Length(), 1);

	//Opening doesn't empty a file that was there: what was longer is cut off.
	cDestFile.Truncate(sz.Length());

	sz.Kill();
	szPath.Kill();
	cDestFile.Close();
	cDestFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The headers' output the cache keeps for this project's units is
// forgotten, and the headers it found are unloaded (their text, tokens
// and lines; a header given contents keeps them).  No other project's
// unit can replay them: a cached header is keyed by this project's own
// header files.  Their next unit preprocesses and loads them again.  Not
// while one of this project's units is being preprocessed.
//
//////////////////////////////////////////////////////////////////////////
void CProject::ForgetCachedHeaders(void)
{
	CArrayPPHeaderFiles	apcFiles;
	SMapIterator		sIter;
	CHeaderFile*		pcHeader;
	CSourceFile*		pcFile;
	size				i;

	apcFiles.Init();
	mcIncludeFiles.Lock();
	pcHeader = mcIncludeFiles.StartIteration(&sIter);
	while (pcHeader)
	{
		pcFile = pcHeader;
		apcFiles.Add(&pcFile);
		pcHeader = mcIncludeFiles.Iterate(&sIter);
	}
	mcIncludeFiles.Unlock();

	if (mpcHeaderCache)
	{
		mpcHeaderCache->Forget(&apcFiles);
	}
	for (i = 0; i < apcFiles.NumElements(); i++)
	{
		(*apcFiles.Get(i))->Unload();
	}
	apcFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CProject::AddHeaderFiles(char* szDirectoryName, bool bIncludeSubDirectories, bool bSystem)
{
	CHeaderFiles* pcHeaderNameMap;

	pcHeaderNameMap = mcHeaderNames.Add();
	return pcHeaderNameMap->Init(szDirectoryName, &mcIncludeFiles, bIncludeSubDirectories, bSystem);
}

