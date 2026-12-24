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
#include "BaseLib/Logger.h"
#include "GroupPins.h"
#include "ChipInputs.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SChipInputTake::Init(CLogicPort* pcTheClock, bool bTheRising)
{
	pcClock = pcTheClock;
	bRising = bTheRising;
	uiConditions = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The pin must be at the level as well.
//
//////////////////////////////////////////////////////////////////////////
void SChipInputTake::OnlyWhile(CLogicPort* pcPort, bool bHigh)
{
	if (uiConditions == CHIP_INPUT_CONDITIONS)
	{
		gcLogger.Error2(__METHOD__, " An input has too many conditions.", NULL);
		return;
	}
	apcConditions[uiConditions] = pcPort;
	abHigh[uiConditions] = bHigh;
	uiConditions++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::Init(void)
{
	mapcControls.Init();
	masTaken.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::Kill(void)
{
	masTaken.Kill();
	mapcControls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The port once, however many groups share it.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddControl(CLogicPort* pcPort)
{
	if (mapcControls.Find(pcPort) == ARRAY_ELEMENT_NOT_FOUND)
	{
		mapcControls.Add(pcPort);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pin of the roles from one to another.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddControls(CGroupPins* pcPins, size uiFirstRole, size uiLastRole)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;

	for (uiRole = uiFirstRole; uiRole <= uiLastRole; uiRole++)
	{
		for (uiGroup = 0; uiGroup < pcPins->GetGroupCount(); uiGroup++)
		{
			for (uiBit = 0; uiBit < pcPins->GetBitCount(uiRole); uiBit++)
			{
				AddControl(pcPins->GetPin(uiRole, uiGroup, uiBit));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CLogicPort* pcPort, SChipInputTake* psTake)
{
	SChipInput*		psInput;

	psInput = masTaken.Add();
	psInput->pcPort = pcPort;
	psInput->sTake = *psTake;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake)
{
	size	i;

	for (i = 0; i < papcPorts->NumElements(); i++)
	{
		AddTaken(papcPorts->GetPtr(i), psTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group's bits of the role.
//
//////////////////////////////////////////////////////////////////////////
void CChipInputs::AddTaken(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake)
{
	size	i;

	for (i = 0; i < pcPins->GetBitCount(uiRole); i++)
	{
		AddTaken(pcPins->GetPin(uiRole, uiGroup, i), psTake);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CChipInputs::NumControls(void) const { return mapcControls.NumElements(); }
CLogicPort* CChipInputs::GetControl(size uiIndex) { return mapcControls.GetPtr(uiIndex); }
size CChipInputs::NumTaken(void) const { return masTaken.NumElements(); }
SChipInput* CChipInputs::GetTaken(size uiIndex) { return masTaken.Get(uiIndex); }

