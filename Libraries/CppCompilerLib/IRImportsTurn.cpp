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
#include "IRImportsTurn.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRImportsUse::Init(void)
{
	maszNotFound.Init();
	mmFound.Init();
	mmMarks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRImportsUse::Kill(void)
{
	mmMarks.Kill();
	mmFound.Kill();
	maszNotFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIRImportsTurn::Init(void)
{
	cFound.Init();
	cNotFound.Init();
	cMarks.Init();
	asExported.Init();
	cPresent.Init();
	cKnown.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIRImportsTurn::Kill(void)
{
	size	ui;

	cKnown.Kill();
	cPresent.Kill();
	for (ui = 0; ui < asExported.NumElements(); ui++)
	{
		asExported.Get(ui)->szText.Kill();
		asExported.Get(ui)->szName.Kill();
	}
	asExported.Kill();
	cMarks.Kill();
	cNotFound.Kill();
	cFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIRImportsTurn::ReInit(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// What the unit took, once its turn has found it took what it would have in
// it (CIRImports::Missed).
//
//////////////////////////////////////////////////////////////////////////
void SIRImportsTurn::Took(CIRImportsUse* pcUse)
{
	size	ui;

	for (ui = 0; ui < pcUse->mmFound.NumElements(); ui++)
	{
		cFound.Add(pcUse->mmFound.GetKey(ui), *pcUse->mmFound.GetValue(ui));
	}
	for (ui = 0; ui < pcUse->maszNotFound.NumElements(); ui++)
	{
		cNotFound.Add(pcUse->maszNotFound.GetText(ui));
	}
	for (ui = 0; ui < pcUse->mmMarks.NumElements(); ui++)
	{
		cMarks.Add(pcUse->mmMarks.GetKey(ui), *pcUse->mmMarks.GetValue(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit gives the units after it what it does in psOther: the
// same functions, in the same order, and the same marks.
//
//////////////////////////////////////////////////////////////////////////
bool SIRImportsTurn::GivesAs(SIRImportsTurn* psOther)
{
	size	ui;

	if ((asExported.NumElements() != psOther->asExported.NumElements()) || !cKnown.Equals(&psOther->cKnown))
	{
		return false;
	}
	for (ui = 0; ui < asExported.NumElements(); ui++)
	{
		if (!asExported.Get(ui)->szName.Equals(psOther->asExported.Get(ui)->szName) || (asExported.Get(ui)->ulliHash != psOther->asExported.Get(ui)->ulliHash))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SIRImportsTurn::Write(CFileWriter* pcFile)
{
	SIRImportsFunction*	psFunction;
	size				ui;
	bool				bResult;

	bResult = cFound.Write(pcFile) && cNotFound.Write(pcFile) && cMarks.Write(pcFile) && cPresent.Write(pcFile) && cKnown.Write(pcFile);
	bResult = bResult && pcFile->WriteInt32((uint32)asExported.NumElements());
	for (ui = 0; bResult && (ui < asExported.NumElements()); ui++)
	{
		psFunction = asExported.Get(ui);
		bResult = psFunction->szName.WriteString(pcFile) && psFunction->szText.WriteString(pcFile) && pcFile->WriteInt64(psFunction->ulliHash);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// In place of what it has.
//
//////////////////////////////////////////////////////////////////////////
bool SIRImportsTurn::Read(CFileReader* pcFile)
{
	SIRImportsFunction*	psFunction;
	uint32				uiFunctions;
	uint32				ui;
	bool				bResult;

	ReInit();
	bResult = cFound.Read(pcFile) && cNotFound.Read(pcFile) && cMarks.Read(pcFile) && cPresent.Read(pcFile) && cKnown.Read(pcFile);
	bResult = bResult && pcFile->ReadInt32(&uiFunctions);
	for (ui = 0; bResult && (ui < uiFunctions); ui++)
	{
		//A text is read into one that isn't initialised.
		psFunction = asExported.Add();
		bResult = psFunction->szName.ReadString(pcFile);
		if (!bResult)
		{
			psFunction->szName.Init();
			psFunction->szText.Init();
			break;
		}
		bResult = psFunction->szText.ReadString(pcFile);
		if (!bResult)
		{
			psFunction->szText.Init();
			break;
		}
		bResult = pcFile->ReadInt64(&psFunction->ulliHash);
	}
	return bResult;
}
