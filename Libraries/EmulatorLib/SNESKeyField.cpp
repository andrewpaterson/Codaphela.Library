/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "WindowLib/ComponentInput.h"
#include "SNESKeyField.h"


//////////////////////////////////////////////////////////////////////////
//
// szKey to start with, NULL or "" for none.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeyField::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szKey)
{
	PreInit();

	CTextField::Init(pWindow, pTheme, szKey ? szKey : "");
	AddInputAction(IAF_AnyKeyDown, NULL, this, &CSNESKeyField::KeyDownAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeyField::Class(void)
{
	CTextField::Class();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeyField::Free(void)
{
	CTextField::Free();
}


bool CSNESKeyField::Save(CObjectWriter* pcFile) { return false; }
bool CSNESKeyField::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// The key is the field's text.
//
//////////////////////////////////////////////////////////////////////////
void CSNESKeyField::KeyDownAction(SComponentInputEvent* psEvent)
{
	if (!psEvent->szName || (StringCompare(psEvent->szName, "Escape") == 0))
	{
		psEvent->bPass = true;
		return;
	}
	if (StringCompare(psEvent->szName, "Backspace") == 0)
	{
		SetText("");
		return;
	}
	SetText(psEvent->szName);
}
