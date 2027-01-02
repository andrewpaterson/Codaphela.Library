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
#include "CPPScope.h"
#include "CPPVariable.h"
#include "CPP65Type.h"


//A variable the compiler has given storage.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPVariable::Init(CCPPSymbol* pcSymbol, SCPP65Type* psType, ECPPStorage eStorage, int iOffset, bool bCLinkage)
{
	mpcSymbol = pcSymbol;
	mpsType = psType;
	meStorage = eStorage;
	miOffset = iOffset;
	mpcClass = NULL;
	mpcInClassInitialiser = NULL;
	mpcOutsideInitialiser = NULL;
	mpcDefinition = NULL;
	mpcDefinitionBindings = NULL;
	mbDefined = false;
	mbSpecialised = false;
	mbUsed = false;
	mbMemberChecked = false;
	mbNeedsData = false;
	mbInternal = pcSymbol && pcSymbol->mpcScope && pcSymbol->mpcScope->IsInUnnamedNamespace();
	mbCLinkage = bCLinkage;
	mbRestrict = false;
	mbGuarded = false;
	mbThreadLocal = false;
	mbExitNode = false;
	mpcSharedIn = NULL;
	mpcLocalBindings = NULL;
	mpcAnonymous = NULL;
	mpcAnonymousObject = NULL;
	mpcTemplate = NULL;
	mpcBindings = NULL;
	mszArguments.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPVariable::Kill(void)
{
	mszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its label is written where it is referred to: a global is then used, and
// so defined; a static local is its function's own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPVariable::Refer(void)
{
	if (meStorage != CPPVS_Static)
	{
		mbUsed = true;
	}
}

