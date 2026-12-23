/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/SystemAllocator.h"
#include "InputDeviceState.h"
#include "InputDevice.h"
#include "InputDeviceValue.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDeviceState::Init(void)
{
	macSourceStates.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDeviceState::Kill(void)
{
	macSourceStates.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDeviceState::Rest(CInputDevice* pcDevice)
{
	size				i;
	CInputSourceDesc*	pcSourceDesc;
	SInputSourceState*	psSourceState;
	SSetIterator		sIter;
	bool				bExists;

	mpcDevice = pcDevice;
	macSourceStates.Kill();
	macSourceStates.Init();
	macSourceStates.Resize(pcDevice->GetDesc()->NumInputs());
	bExists = pcDevice->GetDesc()->StartInputsIteration(&sIter, &pcSourceDesc);
	i = 0;
	while (bExists)
	{
		psSourceState = macSourceStates.Get(i);
		psSourceState->pcDesc = pcSourceDesc;
		if (psSourceState->pcDesc->HasRestValue())
		{
			psSourceState->iFlags = SOURCE_STATE_RESTING | SOURCE_STATE_VALID;
			psSourceState->fValue = pcSourceDesc->GetRestValue();
		}
		else
		{
			psSourceState->iFlags = 0;
			psSourceState->fValue = 0.0f;
		}

		if (pcSourceDesc->GetStateIndex() != i)
		{
			return gcLogger.Error2(__METHOD__, " Input [", SizeToString(i), "] has state index [", SizeToString(pcSourceDesc->GetStateIndex()), "]: the inputs from it on have no rest value.", NULL);
		}

		bExists = pcDevice->GetDesc()->IterateInputs(&sIter, &pcSourceDesc);
		i++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDeviceState::GetValue(CInputSourceDesc* pcSourceDesc, float* pfValue)
{
	SInputSourceState*	psSourceState;

	if (pcSourceDesc->GetStateIndex() < macSourceStates.NumElements())
	{
		psSourceState = macSourceStates.Get(pcSourceDesc->GetStateIndex());
		if (psSourceState->pcDesc == pcSourceDesc)
		{
			if (psSourceState->iFlags & SOURCE_STATE_VALID)
			{
				*pfValue = psSourceState->fValue;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDeviceState::SetValue(CInputSourceDesc* pcSourceDesc, float fValue)
{
	SInputSourceState*	psSourceState;

	if (pcSourceDesc->GetStateIndex() < macSourceStates.NumElements())
	{
		psSourceState = macSourceStates.Get(pcSourceDesc->GetStateIndex());
		if (psSourceState->pcDesc == pcSourceDesc)
		{
			return SetValue(psSourceState, fValue);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CInputDeviceState::SetValue(SInputSourceState* psSourceState, float fValue)
{
	if (psSourceState->fValue != fValue)
	{
		psSourceState->fValue = fValue;
		psSourceState->iFlags |= SOURCE_STATE_VALID;
		psSourceState->iFlags |= SOURCE_STATE_EMITTED_EVENT;  //This is a small cheat.  Keep an eye on it.
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDeviceState::ClearFlags(void)
{
	size				i;
	SInputSourceState*	psState;
	size				uiNumElements;

	uiNumElements = macSourceStates.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psState = macSourceStates.Get(i);
		psState->iFlags &= SOURCE_STATE_VALID;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDeviceState::ReleaseAll(CInputDeviceValues* pcEvents, uint32 uiSequence)
{
	SInputSourceState*	psState;
	CInputSourceDesc*	pcSourceDesc;
	float				fRest;
	size				uiNumElements;
	size				i;

	uiNumElements = macSourceStates.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psState = macSourceStates.Get(i);
		pcSourceDesc = psState->pcDesc;
		fRest = pcSourceDesc->GetRestValue();
		if (SetValue(psState, fRest))
		{
			pcEvents->Add(mpcDevice, pcSourceDesc, fRest, uiSequence, true, 0);
		}
		psState->iFlags |= SOURCE_STATE_RESTING;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInputDeviceState::UpdateRestEvents(CInputDeviceValues* pcEvents, uint32 uiSequence)
{
	size				i;
	SInputSourceState*	psState;
	CInputSourceDesc*	pcSourceDesc;
	bool				bNewValue;
	float				fValue;
	size				uiNumElements;

	uiNumElements = macSourceStates.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psState = macSourceStates.Get(i);
		pcSourceDesc = psState->pcDesc;
		if (!(psState->iFlags & SOURCE_STATE_EMITTED_EVENT))
		{
			if (psState->pcDesc->GetEmitRestEvent())
			{
				fValue = pcSourceDesc->GetRestValue();
				bNewValue = SetValue(psState, fValue);
				if (bNewValue)
				{
					pcEvents->Add(mpcDevice, pcSourceDesc, fValue, uiSequence, true, 0);
				}
			}
		}

		if (psState->fValue == pcSourceDesc->GetRestValue())
		{
			psState->iFlags |= SOURCE_STATE_RESTING;
		}
	}
}

