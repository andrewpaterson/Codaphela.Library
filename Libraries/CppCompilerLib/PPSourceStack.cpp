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
#include "PPSourceStack.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPPSource::Init(EPPSourceType eType)
{
	this->eType = eType;
	acTokens.Init();
	iToken = 0;
	pcFile = NULL;
	pcIncludingFile = NULL;
	iBlockSet = 0;
	iLine = 0;
	iConditionalDepth = 0;
	bHeaderDirectory = false;
	iCurrentLine = 0;
	iLineOffset = 0;
	szLineFile.Init();
	uiDirectory = 0;
	uiDirectories = 0;
	bRecorded = false;
	lliDefineID = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPPSource::Kill(void)
{
	szLineFile.Kill();
	acTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::Init(void)
{
	macSources.Init();
	macPushedBack.Init();
	maiDisabledDefines.Init();
	mpcCurrentFile = NULL;
	miIncludeDepth = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::Kill(void)
{
	size	i;

	for (i = 0; i < macSources.NumElements(); i++)
	{
		macSources.Get(i)->Kill();
	}
	macSources.Kill();
	macPushedBack.Kill();
	maiDisabledDefines.Kill();
	mpcCurrentFile = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pcFile is read from now, until it is popped.  The caller fills in the
// rest of its source.
//
//////////////////////////////////////////////////////////////////////////
SPPSource* CPPSourceStack::PushFile(CSourceFile* pcFile)
{
	SPPSource*	psSource;

	psSource = macSources.Push();
	psSource->Init(PPST_File);
	psSource->pcFile = pcFile;
	psSource->pcIncludingFile = mpcCurrentFile;
	mpcCurrentFile = pcFile;
	miIncludeDepth++;
	return psSource;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::PushTokens(EPPSourceType eType, CArrayPreprocessedTokens* pacTokens, int64 lliDefineID)
{
	SPPSource*	psSource;

	//The source takes the tokens.  pacTokens is left empty.
	psSource = macSources.Push();
	psSource->Init(eType);
	psSource->acTokens.Kill();
	memcpy(&psSource->acTokens, pacTokens, sizeof(CArrayPreprocessedTokens));
	pacTokens->Init();

	if (eType == PPST_Macro)
	{
		psSource->lliDefineID = lliDefineID;
		maiDisabledDefines.Add(&lliDefineID);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost source goes: a file's includer is read again, a macro may
// be expanded again.
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::Pop(void)
{
	SPPSource*	psSource;

	psSource = macSources.Tail();
	if (psSource->eType == PPST_File)
	{
		mpcCurrentFile = psSource->pcIncludingFile;
		miIncludeDepth--;
	}
	else if (psSource->eType == PPST_Macro)
	{
		maiDisabledDefines.Pop();
	}
	psSource->Kill();
	macSources.Pop();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPPSource* CPPSourceStack::Tail(void)
{
	return macSources.Tail();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPPSource* CPPSourceStack::Get(size uiSource)
{
	return macSources.Get(uiSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPPSourceStack::NumSources(void) const
{
	return macSources.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost file's source, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
SPPSource* CPPSourceStack::GetCurrentFileSource(void)
{
	size		i;
	SPPSource*	psSource;

	for (i = macSources.NumElements(); i > 0; i--)
	{
		psSource = macSources.Get(i - 1);
		if (psSource->eType == PPST_File)
		{
			return psSource;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSourceFile* CPPSourceStack::GetCurrentFile(void) const
{
	return mpcCurrentFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The file directives are taken to be in, for a #define or #undef done
// again from a kept header (CCPPPreprocessor::ReplayEvent).
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::SetCurrentFile(CSourceFile* pcFile)
{
	mpcCurrentFile = pcFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPPSourceStack::GetIncludeDepth(void) const
{
	return miIncludeDepth;
}


//////////////////////////////////////////////////////////////////////////
//
// The macro is being expanded.
//
//////////////////////////////////////////////////////////////////////////
bool CPPSourceStack::IsDisabled(int64 lliDefineID)
{
	size	i;

	for (i = maiDisabledDefines.NumElements(); i > 0; i--)
	{
		if (*maiDisabledDefines.Get(i - 1) == lliDefineID)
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
size CPPSourceStack::NumDisabled(void) const
{
	return maiDisabledDefines.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::PushBack(SPreprocessedToken* psToken)
{
	macPushedBack.Push(psToken);
}


//////////////////////////////////////////////////////////////////////////
//
// The last token put back, false if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CPPSourceStack::TakePushedBack(SPreprocessedToken* psToken)
{
	if (macPushedBack.NumElements() == 0)
	{
		return false;
	}
	macPushedBack.Pop(psToken);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPPSourceStack::NumPushedBack(void) const
{
	return macPushedBack.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::ClearPushedBack(void)
{
	macPushedBack.Kill();
	macPushedBack.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens put back are taken into pacAside (uninitialised), and none
// are put back: a macro's argument is expanded on its own.  [cpp.subst]
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::SetAsidePushedBack(CArrayPreprocessedTokens* pacAside)
{
	memcpy(pacAside, &macPushedBack, sizeof(CArrayPreprocessedTokens));
	macPushedBack.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens SetAsidePushedBack took are put back again (pacAside is
// left uninitialised).
//
//////////////////////////////////////////////////////////////////////////
void CPPSourceStack::PutBackAside(CArrayPreprocessedTokens* pacAside)
{
	macPushedBack.Kill();
	memcpy(&macPushedBack, pacAside, sizeof(CArrayPreprocessedTokens));
}
