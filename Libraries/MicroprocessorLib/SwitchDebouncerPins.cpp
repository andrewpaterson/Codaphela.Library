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
#include "SwitchDebouncerPins.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: the ports are of this chip's own kinds and names, as an RC element's are of its.
void CSwitchDebouncerPins::Init(CVoltageConfigurationSource* pcVoltageConfiguration)
{
	PreInit();
	CPins::Init();
	mpcIn = NewMalloc<CLogicPort>();
	mpcIn->Init(PT_Input, this, SWITCH_DEBOUNCER_PIN_IN, pcVoltageConfiguration);
	mpcIn->SetPullUp(SWITCH_DEBOUNCER_PULL_UP);
	mpcOut = NewMalloc<CLogicPort>();
	mpcOut->Init(PT_Output, this, SWITCH_DEBOUNCER_PIN_OUT, pcVoltageConfiguration);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a Class function declares its own class's fields, of whatever types they are.
void CSwitchDebouncerPins::Class(void)
{
	CPins::Class();
	U_Pointer(mpcIn);
	U_Pointer(mpcOut);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CSwitchDebouncerPins::GetIn(void) const { return mpcIn; }
CLogicPort* CSwitchDebouncerPins::GetOut(void) const { return mpcOut; }

