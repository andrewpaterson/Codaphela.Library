/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConstructorCall.h"
#include "ContactSwitchPins.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitchPins::Init(size uiContacts)
{
	PreInit();

	CPins::Init();
	mapcA.Init();
	mapcB.Init();
	AddPins(&mapcA, uiContacts, "A");
	AddPins(&mapcB, uiContacts, "B");

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitchPins::AddPins(CArrayPortPtr* papcPorts, size uiContacts, const char* szSide)
{
	CPort*	pcPort;
	CChars	szName;
	size	i;

	for (i = 0; i < uiContacts; i++)
	{
		szName.Init();
		CalculateGroupPortName(&szName, i, uiContacts, szSide, 0, 1);
		pcPort = NewMalloc<CPort>();
		pcPort->Init(PT_Bidirectional, szName.Text(), this);
		szName.Kill();
		papcPorts->Add(pcPort);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CContactSwitchPins::Class(void)
{
	CPins::Class();

	U_Unknown(CArrayPortPtr, mapcA);
	U_Unknown(CArrayPortPtr, mapcB);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CContactSwitchPins::Free(void)
{
	mapcA.Kill();
	mapcB.Kill();
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CContactSwitchPins::NumContacts(void) const { return mapcA.NumElements(); }
CPort* CContactSwitchPins::GetA(size uiContact) { return mapcA.GetPtr(uiContact); }
CPort* CContactSwitchPins::GetB(size uiContact) { return mapcB.GetPtr(uiContact); }

