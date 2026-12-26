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
#include "65C64ChipPins.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void C65C64ChipPins::Init(CVoltageConfigurationSource* pcVoltageConfiguration)
{
	size	i;
	CChars	szName;

	PreInit();

	CPins::Init();
	AddLogicPorts(&mcAddress, 32, PT_Output, "Address", pcVoltageConfiguration);
	AddLogicPorts(&mcData, 16, PT_Bidirectional, "Data", pcVoltageConfiguration);

	mpcPHI2 = AddLogicPort(PT_Input, "PHI2", pcVoltageConfiguration);
	mpcRESB = AddLogicPort(PT_Input, "RESB", pcVoltageConfiguration);
	mpcRWB = AddLogicPort(PT_Output, "RWB", pcVoltageConfiguration);
	mpcLowerByte = AddLogicPort(PT_Output, "Lower Byte", pcVoltageConfiguration);
	mpcUpperByte = AddLogicPort(PT_Output, "Upper Byte", pcVoltageConfiguration);
	mpcOPV = AddLogicPort(PT_Output, "OPV", pcVoltageConfiguration);
	mpcVPA = AddLogicPort(PT_Output, "VPA", pcVoltageConfiguration);
	mpcVDA = AddLogicPort(PT_Output, "VDA", pcVoltageConfiguration);
	mpcVPB = AddLogicPort(PT_Output, "VPB", pcVoltageConfiguration);
	for (i = 0; i < NUM_65C64_EDGE_INTERRUPTS; i++)
	{
		szName.Init("EIRQB ");
		szName.Append(i);
		mapcEIRQB[i] = AddLogicPort(PT_Input, szName.Text(), pcVoltageConfiguration);
		szName.Kill();
	}
	mpcLIRQB = AddLogicPort(PT_Input, "LIRQB", pcVoltageConfiguration);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void C65C64ChipPins::Class(void)
{
	CPins::Class();

	U_Unknown(CLogicPortBus, mcAddress);
	U_Unknown(CLogicPortBus, mcData);
	U_Pointer(mpcPHI2);
	U_Pointer(mpcRESB);
	U_Pointer(mpcRWB);
	U_Pointer(mpcLowerByte);
	U_Pointer(mpcUpperByte);
	U_Pointer(mpcOPV);
	U_Pointer(mpcVPA);
	U_Pointer(mpcVDA);
	U_Pointer(mpcVPB);
	U_Unknown(CLogicPort*[NUM_65C64_EDGE_INTERRUPTS], mapcEIRQB);
	U_Pointer(mpcLIRQB);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports are freed by CPortHolder.
//
//////////////////////////////////////////////////////////////////////////
void C65C64ChipPins::Free(void)
{
	mcAddress.Kill();
	mcData.Kill();
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
CLogicPort* C65C64ChipPins::GetEIRQB(size uiInterrupt)
{
	if (uiInterrupt < NUM_65C64_EDGE_INTERRUPTS)
	{
		return mapcEIRQB[uiInterrupt];
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPortBus* C65C64ChipPins::GetAddress(void) { return &mcAddress; }
CLogicPortBus* C65C64ChipPins::GetData(void) { return &mcData; }
CLogicPort* C65C64ChipPins::GetPHI2(void) const { return mpcPHI2; }
CLogicPort* C65C64ChipPins::GetRESB(void) const { return mpcRESB; }
CLogicPort* C65C64ChipPins::GetRWB(void) const { return mpcRWB; }
CLogicPort* C65C64ChipPins::GetLowerByte(void) const { return mpcLowerByte; }
CLogicPort* C65C64ChipPins::GetUpperByte(void) const { return mpcUpperByte; }
CLogicPort* C65C64ChipPins::GetOPV(void) const { return mpcOPV; }
CLogicPort* C65C64ChipPins::GetVPA(void) const { return mpcVPA; }
CLogicPort* C65C64ChipPins::GetVDA(void) const { return mpcVDA; }
CLogicPort* C65C64ChipPins::GetVPB(void) const { return mpcVPB; }
CLogicPort* C65C64ChipPins::GetLIRQB(void) const { return mpcLIRQB; }

