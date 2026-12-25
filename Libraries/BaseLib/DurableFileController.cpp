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
#include "Logger.h"
#include "LogString.h"
#include "DurableFile.h"
#include "DurableFileController.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Init(const char* szDirectory)
{
	return Init(szDirectory, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Init(const char* szDirectory, const char* szRewriteDirectory, const char* szMarkWrite, const char* szMarkRewrite)
{
	CChars		szStart;
	CChars		szRewrite;
	CFileUtil	cFileUtil;
	bool		bPaths;

	//Init only fails on bad arguments.  Whether a crashed commit needs recovering is found by Check and fixed by Recover.
	mbDurable = !StrEmpty(szRewriteDirectory);
	mbSync = true;
	bPaths = cFileUtil.InitPath(&mszDirectory, szDirectory);
	if (mbDurable)
	{
		bPaths = cFileUtil.InitPath(&mszRewriteDirectory, szRewriteDirectory) && bPaths;
	}
	else
	{
		mszRewriteDirectory.Init();
	}

	if (!szMarkWrite)
	{
		szMarkWrite = "Mark1.Write";
	}
	if (!szMarkRewrite)
	{
		szMarkRewrite = "Mark2.Rewrite";
	}
	bPaths = cFileUtil.InitPathIn(&szStart, szDirectory, szMarkWrite) && bPaths;
	bPaths = cFileUtil.InitPathIn(&szRewrite, mbDurable ? szRewriteDirectory : szDirectory, szMarkRewrite) && bPaths;
	//Without a path that is whole the set has no marks, and never begins.
	bPaths = mcDurableSet.Init(bPaths ? szStart.Text() : NULL, bPaths ? szRewrite.Text() : NULL) && bPaths;
	szRewrite.Kill();
	szStart.Kill();

	if (StrEmpty(szDirectory))
	{
		return gcLogger.Error2(__METHOD__, " Controller directory must be supplied.", NULL);
	}
	if (mbDurable && (StringInsensitiveCompare(szDirectory, szRewriteDirectory) == 0))
	{
		return gcLogger.Error2(__METHOD__, " Controller directory and rewrite directory must be different.", NULL);
	}
	if (!bPaths)
	{
		return gcLogger.Error2(__METHOD__, " There is no memory for the paths of the files in [", szDirectory, "].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFileController::Kill(void)
{
	mcDurableSet.Kill();

	mszRewriteDirectory.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Begin(void)
{
	bool			bResult;

	bResult = mcDurableSet.Begin();
	if (!bResult)
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::AddFiles(CDurableFile* pcFile, va_list vaMarker)
{
	bool	bResult;

	bResult = true;
	while (pcFile != NULL)
	{
		bResult = pcFile->AddFile() && bResult;
		pcFile = va_arg(vaMarker, CDurableFile*);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Begin(CDurableFile* pcFirst, ...)
{
	va_list		vaMarker;
	bool		bResult;

	va_start(vaMarker, pcFirst);
	bResult = AddFiles(pcFirst, vaMarker);
	va_end(vaMarker);

	return bResult && Begin();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::End(void)
{
	return mcDurableSet.End();
}


//////////////////////////////////////////////////////////////////////////
//
// End in three parts, for a caller that lets other threads read the files during
// WriteFiles.  See CDurableSet.
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::StartEnd(bool bKeepReading)
{
	return mcDurableSet.StartEnd(bKeepReading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::WriteFiles(void)
{
	return mcDurableSet.WriteFiles();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFileController::FinishEnd(void)
{
	mcDurableSet.FinishEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFileController::Abort(void)
{
	mcDurableSet.Abort();
}


//////////////////////////////////////////////////////////////////////////
//
// See CDurableSet::StopEndAfter.
//
//////////////////////////////////////////////////////////////////////////
void CDurableFileController::StopEndAfter(size uiSteps)
{
	mcDurableSet.StopEndAfter(uiSteps);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Recover(void)
{
	return mcDurableSet.Recover();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Recover(CDurableFile* pcFirst, ...)
{
	va_list		vaMarker;
	bool		bResult;

	va_start(vaMarker, pcFirst);
	bResult = AddFiles(pcFirst, vaMarker);
	va_end(vaMarker);

	return bResult && Recover();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::Check(bool bThorough, bool bLogError)
{
	return mcDurableSet.Check(bThorough, bLogError);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::AddFile(CDurableFile* pcFile)
{
	return mcDurableSet.Add(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDurableFileController::NumFiles(void)
{
	return mcDurableSet.Num();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CDurableFile* CDurableFileController::GetFile(size iIndex)
{
	return mcDurableSet.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::IsBegun(void) const { return mcDurableSet.HasBegun(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::IsEnding(void) const { return mcDurableSet.IsEnding(); }

const char* CDurableFileController::GetDirectory(void) const { return mszDirectory.Text(); }

const char* CDurableFileController::GetRewriteDirectory(void) const { return mszRewriteDirectory.Text(); }

bool CDurableFileController::IsDurable(void) const { return mbDurable; }

CDurableSet* CDurableFileController::GetDurableSet(void) { return &mcDurableSet; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDurableFileController::SetSync(EDurableSync eSync)
{
	mbSync = (eSync != DS_No);
	mcDurableSet.SetSync(mbSync);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDurableFileController::IsSync(void) const
{
	return mbSync;
}

