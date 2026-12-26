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
#include "W65C816ChipPins.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816ChipPins::Init(CVoltageConfigurationSource* pcVoltageConfiguration)
{
	PreInit();

	CPins::Init();
	AddLogicPorts(&mcAddress, 16, PT_Output, "Address", pcVoltageConfiguration);
	AddLogicPorts(&mcData, 8, PT_Bidirectional, "Data", pcVoltageConfiguration);

	mpcVPB = AddLogicPort(PT_Output, "VPB", pcVoltageConfiguration);
	mpcRDY = AddLogicPort(PT_Bidirectional, "RDY", pcVoltageConfiguration);
	mpcABORTB = AddLogicPort(PT_Input, "ABORTB", pcVoltageConfiguration);
	mpcIRQB = AddLogicPort(PT_Input, "IRQB", pcVoltageConfiguration);
	mpcNMIB = AddLogicPort(PT_Input, "NMIB", pcVoltageConfiguration);
	mpcMLB = AddLogicPort(PT_Output, "MLB", pcVoltageConfiguration);
	mpcVPA = AddLogicPort(PT_Output, "VPA", pcVoltageConfiguration);
	mpcVDA = AddLogicPort(PT_Output, "VDA", pcVoltageConfiguration);
	mpcRESB = AddLogicPort(PT_Input, "RESB", pcVoltageConfiguration);
	mpcMX = AddLogicPort(PT_Output, "MX", pcVoltageConfiguration);
	mpcPHI2 = AddLogicPort(PT_Input, "PHI2", pcVoltageConfiguration);
	mpcBE = AddLogicPort(PT_Input, "BE", pcVoltageConfiguration);
	mpcE = AddLogicPort(PT_Output, "E", pcVoltageConfiguration);
	mpcRWB = AddLogicPort(PT_Output, "RWB", pcVoltageConfiguration);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C816ChipPins::Class(void)
{
	CPins::Class();

	U_Unknown(CLogicPortBus, mcAddress);
	U_Unknown(CLogicPortBus, mcData);
	U_Pointer(mpcVPB);
	U_Pointer(mpcRDY);
	U_Pointer(mpcABORTB);
	U_Pointer(mpcIRQB);
	U_Pointer(mpcNMIB);
	U_Pointer(mpcMLB);
	U_Pointer(mpcVPA);
	U_Pointer(mpcVDA);
	U_Pointer(mpcRESB);
	U_Pointer(mpcMX);
	U_Pointer(mpcPHI2);
	U_Pointer(mpcBE);
	U_Pointer(mpcE);
	U_Pointer(mpcRWB);
}


//////////////////////////////////////////////////////////////////////////
//
// The ports are freed by CPortHolder.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816ChipPins::Free(void)
{
	mcAddress.Kill();
	mcData.Kill();
	CPins::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Each output's own delay: the data pins', and the address's for the rest.
//
//////////////////////////////////////////////////////////////////////////
void CW65C816ChipPins::SetOutputDelays(int64 iAddress, int64 iData)
{
	mcAddress.SetOutputDelay(iAddress);
	mcData.SetOutputDelay(iData);
	mpcVPB->SetOutputDelay(iAddress);
	mpcRDY->SetOutputDelay(iAddress);
	mpcMLB->SetOutputDelay(iAddress);
	mpcVPA->SetOutputDelay(iAddress);
	mpcVDA->SetOutputDelay(iAddress);
	mpcMX->SetOutputDelay(iAddress);
	mpcE->SetOutputDelay(iAddress);
	mpcRWB->SetOutputDelay(iAddress);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLogicPortBus* CW65C816ChipPins::GetAddress(void) { return &mcAddress; }
CLogicPortBus* CW65C816ChipPins::GetData(void) { return &mcData; }
CLogicPort* CW65C816ChipPins::GetVPB(void) const { return mpcVPB; }
CLogicPort* CW65C816ChipPins::GetRDY(void) const { return mpcRDY; }
CLogicPort* CW65C816ChipPins::GetABORTB(void) const { return mpcABORTB; }
CLogicPort* CW65C816ChipPins::GetIRQB(void) const { return mpcIRQB; }
CLogicPort* CW65C816ChipPins::GetNMIB(void) const { return mpcNMIB; }
CLogicPort* CW65C816ChipPins::GetMLB(void) const { return mpcMLB; }
CLogicPort* CW65C816ChipPins::GetVPA(void) const { return mpcVPA; }
CLogicPort* CW65C816ChipPins::GetVDA(void) const { return mpcVDA; }
CLogicPort* CW65C816ChipPins::GetRESB(void) const { return mpcRESB; }
CLogicPort* CW65C816ChipPins::GetMX(void) const { return mpcMX; }
CLogicPort* CW65C816ChipPins::GetPHI2(void) const { return mpcPHI2; }
CLogicPort* CW65C816ChipPins::GetBE(void) const { return mpcBE; }
CLogicPort* CW65C816ChipPins::GetE(void) const { return mpcE; }
CLogicPort* CW65C816ChipPins::GetRWB(void) const { return mpcRWB; }

