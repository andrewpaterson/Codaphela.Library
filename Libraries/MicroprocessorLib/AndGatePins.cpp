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
#include "AndGatePins.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each gate's pins are a class of their own, which share only CPins.
void CAndGatePins::Init(size uiInputCount, CVoltageConfigurationSource* pcVoltageConfiguration)
{
	size		i;
	CLogicPort*	pcPort;
	CChars		szName;

	PreInit();

	CPins::Init();
	mpcOutput = NewMalloc<CLogicPort>();
	mpcOutput->Init(PT_Output, this, "Output", pcVoltageConfiguration);

	mapcInputs.Init();
	for (i = 0; i < uiInputCount; i++)
	{
		szName.Init();
		CalculatePortName(&szName, "Input", i, uiInputCount);
		pcPort = NewMalloc<CLogicPort>();
		pcPort->Init(PT_Input, this, szName.Text(), pcVoltageConfiguration);
		mapcInputs.Add(pcPort);
		szName.Kill();
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each gate's pins are a class of their own, which share only CPins.
void CAndGatePins::Class(void)
{
	CPins::Class();

	U_Unknown(CArrayLogicPortPtr, mapcInputs);
	U_Pointer(mpcOutput);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports are freed by CPortHolder.
//
//////////////////////////////////////////////////////////////////////////
void CAndGatePins::Free(void)
{
	mapcInputs.Kill();
	mpcOutput = NULL;
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* CAndGatePins::GetOutput(void) const { return mpcOutput; }
CArrayLogicPortPtr* CAndGatePins::GetInputs(void) { return &mapcInputs; }
CLogicPort* CAndGatePins::GetInput(size uiIndex) { return mapcInputs.SafeGetPtr(uiIndex); }

