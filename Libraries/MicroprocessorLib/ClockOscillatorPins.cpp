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
#include "ClockOscillatorPins.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillatorPins::Init(CVoltageConfigurationSource* pcVoltageConfiguration, bool bInverseOut, bool bEnable)
{
	PreInit();

	CPins::Init();
	mpcOutput = NewMalloc<CLogicPort>();
	mpcOutput->Init(PT_Output, this, "Output", pcVoltageConfiguration);
	mpcOutputInverse = NULL;
	if (bInverseOut)
	{
		mpcOutputInverse = NewMalloc<CLogicPort>();
		mpcOutputInverse->Init(PT_Output, this, "Output2", pcVoltageConfiguration);
	}
	mpcEnable = NULL;
	if (bEnable)
	{
		mpcEnable = NewMalloc<CLogicPort>();
		mpcEnable->Init(PT_Input, this, "Enable", pcVoltageConfiguration);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillatorPins::Class(void)
{
	CPins::Class();

	U_Pointer(mpcOutput);
	U_Pointer(mpcOutputInverse);
	U_Pointer(mpcEnable);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports are freed by CPortHolder.
//
//////////////////////////////////////////////////////////////////////////
void CClockOscillatorPins::Free(void)
{
	mpcOutput = NULL;
	mpcOutputInverse = NULL;
	mpcEnable = NULL;
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CClockOscillatorPins::GetOutput(void) const { return mpcOutput; }
CLogicPort* CClockOscillatorPins::GetOutputInverse(void) const { return mpcOutputInverse; }
CLogicPort* CClockOscillatorPins::GetEnable(void) const { return mpcEnable; }

