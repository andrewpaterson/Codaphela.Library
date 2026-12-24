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
#include "LongTime.h"
#include "Timeline.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "W65C22Chip.h"


//The interrupts' bits, in both the flags and the enables.
#define W65C22_INT_CA2				0x01
#define W65C22_INT_CA1				0x02
#define W65C22_INT_SHIFT			0x04
#define W65C22_INT_CB2				0x08
#define W65C22_INT_CB1				0x10
#define W65C22_INT_T2				0x20
#define W65C22_INT_T1				0x40
#define W65C22_INT_ALL				0x7f
#define W65C22_INT_ANY				0x80

//The auxiliary control register's.
#define W65C22_LATCH_A				0x01
#define W65C22_LATCH_B				0x02
#define W65C22_T2_PULSES			0x20
#define W65C22_T1_CONTINUOUS		0x40
#define W65C22_T1_OUTPUT			0x80

//The shift register's modes.  Those of 4 and up shift out.
#define W65C22_SHIFT_OFF			0
#define W65C22_SHIFT_IN_PHI2		2
#define W65C22_SHIFT_IN_CB1			3
#define W65C22_SHIFT_OUT_FREE		4
#define W65C22_SHIFT_OUT_PHI2		6
#define W65C22_SHIFT_OUT_CB1		7

//The peripheral control register's bits for CA1 and CB1, and the modes of CA2 and CB2.
#define W65C22_CA1_RISING			0x01
#define W65C22_CB1_RISING			0x10
#define W65C22_C2_INDEPENDENT		0x1
#define W65C22_C2_RISING			0x2
#define W65C22_C2_OUTPUT			0x4
#define W65C22_C2_HANDSHAKE			0x4
#define W65C22_C2_PULSE				0x5
#define W65C22_C2_HIGH				0x7

#define W65C22_PULSE_BIT			6  //PB6,
#define W65C22_TIMER_BIT			7  //and PB7.


//A W65C22S's times at a supply or above, in nanoseconds.  Its outputs' are the most they take, and are all from PHI2.
struct SW65C22Times
{
	float32	fSupply;
	float32	fDataDelay;
	float32	fPortDelay;
	float32	fPulse;
	float32	fSelectSetup;
	float32	fDataSetup;
};


#define W65C22_HOLD		10.0  //At every supply, of what it takes in and of the data it drives.


static const SW65C22Times gasW65C22Times[] =
{
	{ 4.75f,	20.0f,	30.0f,	35.0f,	10.0f,	10.0f },
	{ 2.97f,	25.0f,	50.0f,	50.0f,	10.0f,	10.0f },
	{ 2.85f,	35.0f,	60.0f,	62.0f,	10.0f,	10.0f },
	{ 2.37f,	80.0f,	120.0f,	125.0f,	20.0f,	20.0f },
	{ 0.0f,		180.0f,	240.0f,	250.0f,	40.0f,	40.0f },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SW65C22Times* GetW65C22Times(float32 fSupply)
{
	size	i;

	for (i = 0; (i < sizeof(gasW65C22Times) / sizeof(SW65C22Times) - 1) && (fSupply < gasW65C22Times[i].fSupply); i++) {}
	return &gasW65C22Times[i];
}


//////////////////////////////////////////////////////////////////////////
//
// As RESB leaves it.  The timers count on, but don't set their flags until
// they're written.
//
//////////////////////////////////////////////////////////////////////////
void SW65C22State::Reset(void)
{
	uiORA = 0;
	uiORB = 0;
	uiDDRA = 0;
	uiDDRB = 0;
	uiLatchedA = 0;
	uiLatchedB = 0;
	uiAuxiliary = 0;
	uiPeripheral = 0;
	uiFlags = 0;
	uiEnables = 0;
	bT1Load = false;
	bT1Armed = false;
	bT1Due = false;
	bT1Output = true;
	bT2Armed = false;
	bT2Due = false;
	uiShiftBits = 0;
	bShifting = false;
	uiShiftCycles = 0;
	bShiftClock = true;
	bCA2High = true;
	bCB2High = true;
	bCA2Pulse = false;
	bCB2Pulse = false;
	bReading = false;
	bWriting = false;
	uiRegister = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	PreInit();

	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::Class(void)
{
	CIntegratedCircuit::Class();
	U_Unknown(SW65C22State, msState);
	U_Unknown(CClockEdge[VIL_Count], macLines);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see EW65C22Role), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CW65C22Chip::GetRoles(SGroupPinRole* asRoles)
{
	const char*	aszNames[VIR_Count] = { "PHI2", "RESB", "CS1", "CS2B", "RWB", "RS", "CA1", "CA2", "CB1", "CB2", "PA", "PB", "D", "IRQB" };
	size		i;

	for (i = 0; i < VIR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], ((i >= VIR_PortA) && (i <= VIR_Data)) ? 8 : 1, (i >= VIR_ControlA2) ? PT_Bidirectional : PT_Input, false);
	}
	asRoles[VIR_Register].uiBits = 4;
	asRoles[VIR_Interrupt].eType = PT_Output;
	return VIR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
// The timers, the shift register and what the pins hold are what power up
// makes them; its other registers are clear, as if it has been reset.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ResetState(void)
{
	size	i;

	msState.Reset();
	msState.uiHeldA = (uint8)PowerUpBits(8);
	msState.uiHeldB = (uint8)PowerUpBits(8);
	msState.uiT1Latch = (uint16)PowerUpBits(16);
	msState.uiT1Counter = (uint16)PowerUpBits(16);
	msState.uiT2LatchLow = (uint8)PowerUpBits(8);
	msState.uiT2Counter = (uint16)PowerUpBits(16);
	msState.uiShift = (uint8)PowerUpBits(8);
	msState.bShiftData = true;
	msState.bPulseLevel = false;
	for (i = 0; i < VIL_Count; i++)
	{
		macLines[i].Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::SimulationStarted(CTimeline* pcTimeline)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CW65C22Chip::GetCA2Mode(void) const { return (uint8)((msState.uiPeripheral >> 1) & 7); }
uint8 CW65C22Chip::GetCB2Mode(void) const { return (uint8)((msState.uiPeripheral >> 5) & 7); }
uint8 CW65C22Chip::GetShiftMode(void) const { return (uint8)((msState.uiAuxiliary >> 2) & 7); }
bool CW65C22Chip::IsT1Output(void) const { return (msState.uiAuxiliary & W65C22_T1_OUTPUT) != 0; }
bool CW65C22Chip::IsInterrupting(void) const { return (msState.uiFlags & msState.uiEnables) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// Whether its own clock is on CB1.
//
//////////////////////////////////////////////////////////////////////////
bool CW65C22Chip::IsShiftClockOut(void) const
{
	return (GetShiftMode() != W65C22_SHIFT_OFF) && (GetShiftMode() != W65C22_SHIFT_IN_CB1) && (GetShiftMode() != W65C22_SHIFT_OUT_CB1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CW65C22Chip::IsInReset(CTimeline* pcTimeline) { return GetGroupPins()->IsLow(pcTimeline, VIR_Reset, 0); }


//////////////////////////////////////////////////////////////////////////
//
// A pin that nothing drives is as it last was.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ReadPorts(CTimeline* pcTimeline)
{
	msState.uiHeldA = (uint8)GetGroupPins()->ReadHeldBits(pcTimeline, VIR_PortA, 0, msState.uiHeldA);
	msState.uiHeldB = (uint8)GetGroupPins()->ReadHeldBits(pcTimeline, VIR_PortB, 0, msState.uiHeldB);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line has changed level.  The first level it's ever at is no
// change.
//
//////////////////////////////////////////////////////////////////////////
bool CW65C22Chip::TakeLine(CTimeline* pcTimeline, CLogicPort* pcPort, EW65C22Line eLine, bool* pbHigh)
{
	if (!macLines[eLine].Changes(pcPort->Read(pcTimeline)))
	{
		return false;
	}
	*pbHigh = macLines[eLine].IsHigh();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	CGroupPins*		pcPins;
	bool			bHigh;
	bool			bPortA;
	uint8			uiMode;

	pcPins = GetGroupPins();
	if (pcPort == pcPins->GetPin(VIR_Reset, 0))
	{
		if (IsInReset(pcTimeline))
		{
			msState.Reset();
			WriteOutputs(pcTimeline);
		}
	}
	else if (pcPort == pcPins->GetPin(VIR_Clock, 0))
	{
		if (TakeLine(pcTimeline, pcPort, VIL_Clock, &bHigh) && !IsInReset(pcTimeline))
		{
			if (bHigh)
			{
				BeginCycle(pcTimeline);
			}
			else
			{
				EndCycle(pcTimeline);
			}
		}
	}
	else if (pcPort == pcPins->GetPin(VIR_ControlA1, 0))
	{
		if (TakeLine(pcTimeline, pcPort, VIL_ControlA1, &bHigh) && !IsInReset(pcTimeline))
		{
			ReadPorts(pcTimeline);
			ControlA1Changed(bHigh);
			DriveOutputs(pcTimeline);
		}
	}
	else if (pcPort == pcPins->GetPin(VIR_ControlB1, 0))
	{
		if (TakeLine(pcTimeline, pcPort, VIL_ControlB1, &bHigh) && !IsInReset(pcTimeline) && !IsShiftClockOut())
		{
			ReadPorts(pcTimeline);
			ControlB1Changed(bHigh);
			if (bHigh && (GetShiftMode() == W65C22_SHIFT_IN_CB1))
			{
				ShiftIn(pcTimeline);
			}
			DriveOutputs(pcTimeline);
		}
	}
	else if ((pcPort == pcPins->GetPin(VIR_ControlA2, 0)) || (pcPort == pcPins->GetPin(VIR_ControlB2, 0)))
	{
		bPortA = (pcPort == pcPins->GetPin(VIR_ControlA2, 0));
		uiMode = bPortA ? GetCA2Mode() : GetCB2Mode();
		if (TakeLine(pcTimeline, pcPort, bPortA ? VIL_ControlA2 : VIL_ControlB2, &bHigh) && !IsInReset(pcTimeline) &&
			((uiMode & W65C22_C2_OUTPUT) == 0) && (bHigh == ((uiMode & W65C22_C2_RISING) != 0)) && (bPortA || (GetShiftMode() == W65C22_SHIFT_OFF)))
		{
			msState.uiFlags |= bPortA ? W65C22_INT_CA2 : W65C22_INT_CB2;
			DriveOutputs(pcTimeline);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// CA1's active edge sets its flag, latches port A and ends CA2's handshake.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ControlA1Changed(bool bHigh)
{
	if (bHigh != ((msState.uiPeripheral & W65C22_CA1_RISING) != 0))
	{
		return;
	}
	msState.uiFlags |= W65C22_INT_CA1;
	msState.uiLatchedA = msState.uiHeldA;
	if (GetCA2Mode() == W65C22_C2_HANDSHAKE)
	{
		msState.bCA2High = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// CB1's does as CA1's, and both its edges clock the shift register when that's
// from outside.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ControlB1Changed(bool bHigh)
{
	if (bHigh == ((msState.uiPeripheral & W65C22_CB1_RISING) != 0))
	{
		msState.uiFlags |= W65C22_INT_CB1;
		msState.uiLatchedB = msState.uiHeldB;
		if (GetCB2Mode() == W65C22_C2_HANDSHAKE)
		{
			msState.bCB2High = true;
		}
	}
	if ((GetShiftMode() == W65C22_SHIFT_OUT_CB1) && !bHigh)
	{
		ShiftOut();
	}
	if (((GetShiftMode() == W65C22_SHIFT_OUT_CB1) || (GetShiftMode() == W65C22_SHIFT_IN_CB1)) && bHigh)
	{
		ShiftedBit();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// PHI2 rises: the time outs of the cycle show, and it's selected or not.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::BeginCycle(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;
	bool			bKnown;

	pcPins = GetGroupPins();
	if (msState.bT1Due)
	{
		msState.uiFlags |= W65C22_INT_T1;
		msState.bT1Output = ((msState.uiAuxiliary & W65C22_T1_CONTINUOUS) == 0) || !msState.bT1Output;
		msState.bT1Due = false;
	}
	if (msState.bT2Due)
	{
		msState.uiFlags |= W65C22_INT_T2;
		msState.bT2Due = false;
	}

	ReadPorts(pcTimeline);
	msState.uiRegister = (uint8)pcPins->ReadBits(pcTimeline, VIR_Register, 0, &bKnown);
	bKnown &= pcPins->IsHigh(pcTimeline, VIR_Select, 0) && pcPins->IsLow(pcTimeline, VIR_SelectInverse, 0);
	msState.bReading = bKnown && pcPins->IsHigh(pcTimeline, VIR_ReadWrite, 0);
	msState.bWriting = bKnown && pcPins->IsLow(pcTimeline, VIR_ReadWrite, 0);
	if (msState.bReading)
	{
		pcPins->SetOutputDelay(VIR_Data, GetW65C22Times(GetVCC(pcTimeline->GetTime()))->fDataDelay);
		pcPins->WriteBits(pcTimeline, VIR_Data, 0, ReadRegister(msState.uiRegister));
	}
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// PHI2 falls: the cycle's read or write ends, and the timers and the shift
// register count.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::EndCycle(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;

	pcPins = GetGroupPins();
	ReadPorts(pcTimeline);
	msState.bCA2High |= msState.bCA2Pulse;
	msState.bCB2High |= msState.bCB2Pulse;
	msState.bCA2Pulse = false;
	msState.bCB2Pulse = false;
	CountT1();
	CountT2();
	CountShift(pcTimeline);

	if (msState.bReading)
	{
		EndRead(msState.uiRegister);
		pcPins->SetOutputDelay(VIR_Data, W65C22_HOLD);
		pcPins->WriteImpedance(pcTimeline, VIR_Data, 0);
	}
	else if (msState.bWriting)
	{
		WriteRegister(msState.uiRegister, (uint8)pcPins->ReadHeldBits(pcTimeline, VIR_Data, 0, 0));
	}
	msState.bReading = false;
	msState.bWriting = false;
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Timed out it reads $FFFF for a cycle, and continuous it then loads its
// latch.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::CountT1(void)
{
	bool	bContinuous;

	if (msState.bT1Load)
	{
		msState.uiT1Counter = msState.uiT1Latch;
		msState.bT1Load = false;
		return;
	}
	msState.uiT1Counter--;
	if (msState.uiT1Counter != 0xffff)
	{
		return;
	}
	bContinuous = (msState.uiAuxiliary & W65C22_T1_CONTINUOUS) != 0;
	msState.bT1Due = msState.bT1Armed;
	msState.bT1Load = bContinuous;
	msState.bT1Armed = msState.bT1Armed && bContinuous;
}


//////////////////////////////////////////////////////////////////////////
//
// Each cycle, timing out as T1 does, or each cycle that finds PB6 fallen,
// reaching zero.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::CountT2(void)
{
	bool	bPulse;
	bool	bPulses;
	bool	bLevel;

	bLevel = ((msState.uiHeldB >> W65C22_PULSE_BIT) & 1) != 0;
	bPulse = msState.bPulseLevel && !bLevel;
	msState.bPulseLevel = bLevel;
	bPulses = (msState.uiAuxiliary & W65C22_T2_PULSES) != 0;
	if (bPulses && !bPulse)
	{
		return;
	}
	msState.uiT2Counter--;
	if (msState.uiT2Counter == (bPulses ? 0 : 0xffff))
	{
		msState.bT2Due = msState.bT2Armed;
		msState.bT2Armed = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Port A reads its pins, outputs too, and port B what its outputs were set to.
// An input that is latched is as it was while the flag of what latched it is
// set.
//
//////////////////////////////////////////////////////////////////////////
uint8 CW65C22Chip::ReadRegister(uint8 uiRegister)
{
	uint8	uiInputs;
	uint8	uiValue;

	switch (uiRegister)
	{
	case VIG_ORB:
		uiInputs = (((msState.uiAuxiliary & W65C22_LATCH_B) != 0) && ((msState.uiFlags & W65C22_INT_CB1) != 0)) ? msState.uiLatchedB : msState.uiHeldB;
		uiValue = (uint8)((msState.uiORB & msState.uiDDRB) | (uiInputs & ~msState.uiDDRB));
		return IsT1Output() ? (uint8)((uiValue & 0x7f) | (msState.bT1Output ? 0x80 : 0)) : uiValue;

	case VIG_ORA:
	case VIG_ORANoHandshake:
		return (((msState.uiAuxiliary & W65C22_LATCH_A) != 0) && ((msState.uiFlags & W65C22_INT_CA1) != 0)) ? msState.uiLatchedA : msState.uiHeldA;

	case VIG_DDRB:				return msState.uiDDRB;
	case VIG_DDRA:				return msState.uiDDRA;
	case VIG_T1CounterLow:		return (uint8)msState.uiT1Counter;
	case VIG_T1CounterHigh:		return (uint8)(msState.uiT1Counter >> 8);
	case VIG_T1LatchLow:		return (uint8)msState.uiT1Latch;
	case VIG_T1LatchHigh:		return (uint8)(msState.uiT1Latch >> 8);
	case VIG_T2CounterLow:		return (uint8)msState.uiT2Counter;
	case VIG_T2CounterHigh:		return (uint8)(msState.uiT2Counter >> 8);
	case VIG_Shift:				return msState.uiShift;
	case VIG_AuxiliaryControl:	return msState.uiAuxiliary;
	case VIG_PeripheralControl:	return msState.uiPeripheral;
	case VIG_InterruptFlags:	return (uint8)(msState.uiFlags | (IsInterrupting() ? W65C22_INT_ANY : 0));
	default:					return (uint8)(msState.uiEnables | W65C22_INT_ANY);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The flags a read clears, and what it starts.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::EndRead(uint8 uiRegister)
{
	switch (uiRegister)
	{
	case VIG_ORB:			AccessPortB(false);						break;
	case VIG_ORA:			AccessPortA();							break;
	case VIG_T1CounterLow:	msState.uiFlags &= ~W65C22_INT_T1;		break;
	case VIG_T2CounterLow:	msState.uiFlags &= ~W65C22_INT_T2;		break;
	case VIG_Shift:			StartShift();							break;
	default:				break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::WriteRegister(uint8 uiRegister, uint8 uiValue)
{
	switch (uiRegister)
	{
	case VIG_ORB:
		msState.uiORB = uiValue;
		AccessPortB(true);
		break;

	case VIG_ORA:
		msState.uiORA = uiValue;
		AccessPortA();
		break;

	case VIG_DDRB:	msState.uiDDRB = uiValue;	break;
	case VIG_DDRA:	msState.uiDDRA = uiValue;	break;

	case VIG_T1CounterLow:
	case VIG_T1LatchLow:
		msState.uiT1Latch = (uint16)((msState.uiT1Latch & 0xff00) | uiValue);
		break;

	case VIG_T1CounterHigh:
		msState.uiT1Latch = (uint16)((msState.uiT1Latch & 0x00ff) | (uiValue << 8));
		msState.uiT1Counter = msState.uiT1Latch;
		msState.bT1Load = false;
		msState.bT1Armed = true;
		msState.bT1Due = false;
		msState.bT1Output = false;
		msState.uiFlags &= ~W65C22_INT_T1;
		break;

	case VIG_T1LatchHigh:
		msState.uiT1Latch = (uint16)((msState.uiT1Latch & 0x00ff) | (uiValue << 8));
		msState.uiFlags &= ~W65C22_INT_T1;
		break;

	case VIG_T2CounterLow:
		msState.uiT2LatchLow = uiValue;
		break;

	case VIG_T2CounterHigh:
		msState.uiT2Counter = (uint16)((uiValue << 8) | msState.uiT2LatchLow);
		msState.bT2Armed = true;
		msState.bT2Due = false;
		msState.uiFlags &= ~W65C22_INT_T2;
		break;

	case VIG_Shift:
		msState.uiShift = uiValue;
		StartShift();
		break;

	case VIG_AuxiliaryControl:		WriteAuxiliary(uiValue);			break;
	case VIG_PeripheralControl:		msState.uiPeripheral = uiValue;		break;
	case VIG_InterruptFlags:		msState.uiFlags &= ~uiValue;		break;

	case VIG_InterruptEnables:
		if ((uiValue & W65C22_INT_ANY) != 0)
		{
			msState.uiEnables |= uiValue & W65C22_INT_ALL;
		}
		else
		{
			msState.uiEnables &= ~uiValue;
		}
		break;

	default:  //VIG_ORANoHandshake.
		msState.uiORA = uiValue;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new mode stops the shift register's clock.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::WriteAuxiliary(uint8 uiValue)
{
	uint8	uiMode;

	uiMode = GetShiftMode();
	msState.uiAuxiliary = uiValue;
	if (GetShiftMode() == uiMode)
	{
		return;
	}
	msState.bShifting = false;
	msState.bShiftClock = true;
	msState.uiShiftBits = 0;
	if (GetShiftMode() == W65C22_SHIFT_OFF)
	{
		msState.uiFlags &= ~W65C22_INT_SHIFT;
	}
	else if (GetShiftMode() == W65C22_SHIFT_OUT_FREE)
	{
		StartShift();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Port A read or written: CA1's flag is cleared, and CA2's unless it's an
// independent input.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::AccessPortA(void)
{
	uint8	uiMode;

	uiMode = GetCA2Mode();
	msState.uiFlags &= ~W65C22_INT_CA1;
	if (((uiMode & W65C22_C2_OUTPUT) != 0) || ((uiMode & W65C22_C2_INDEPENDENT) == 0))
	{
		msState.uiFlags &= ~W65C22_INT_CA2;
	}
	if ((uiMode == W65C22_C2_HANDSHAKE) || (uiMode == W65C22_C2_PULSE))
	{
		msState.bCA2High = false;
		msState.bCA2Pulse = (uiMode == W65C22_C2_PULSE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Port B has no handshake for a read.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::AccessPortB(bool bWrite)
{
	uint8	uiMode;

	uiMode = GetCB2Mode();
	msState.uiFlags &= ~W65C22_INT_CB1;
	if (((uiMode & W65C22_C2_OUTPUT) != 0) || ((uiMode & W65C22_C2_INDEPENDENT) == 0))
	{
		msState.uiFlags &= ~W65C22_INT_CB2;
	}
	if (bWrite && ((uiMode == W65C22_C2_HANDSHAKE) || (uiMode == W65C22_C2_PULSE)))
	{
		msState.bCB2High = false;
		msState.bCB2Pulse = (uiMode == W65C22_C2_PULSE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Eight more bits, from CB1 high.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::StartShift(void)
{
	msState.uiFlags &= ~W65C22_INT_SHIFT;
	msState.uiShiftBits = 0;
	if (IsShiftClockOut())
	{
		msState.bShifting = true;
		msState.bShiftClock = true;
		msState.uiShiftCycles = GetShiftCycles();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From one of its clock's edges to the next.
//
//////////////////////////////////////////////////////////////////////////
uint16 CW65C22Chip::GetShiftCycles(void) const
{
	return ((GetShiftMode() == W65C22_SHIFT_IN_PHI2) || (GetShiftMode() == W65C22_SHIFT_OUT_PHI2)) ? 1 : (uint16)(msState.uiT2LatchLow + 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A bit goes out as its clock falls and comes in as it rises.  Free running,
// it never stops.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::CountShift(CTimeline* pcTimeline)
{
	if (!msState.bShifting)
	{
		return;
	}
	msState.uiShiftCycles--;
	if (msState.uiShiftCycles != 0)
	{
		return;
	}
	msState.uiShiftCycles = GetShiftCycles();
	msState.bShiftClock = !msState.bShiftClock;
	if (!msState.bShiftClock)
	{
		if (GetShiftMode() >= W65C22_SHIFT_OUT_FREE)
		{
			ShiftOut();
		}
		return;
	}
	if (GetShiftMode() < W65C22_SHIFT_OUT_FREE)
	{
		ShiftIn(pcTimeline);
	}
	if (GetShiftMode() != W65C22_SHIFT_OUT_FREE)
	{
		ShiftedBit();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its highest bit, which comes round into its lowest.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ShiftOut(void)
{
	msState.bShiftData = (msState.uiShift & 0x80) != 0;
	msState.uiShift = (uint8)((msState.uiShift << 1) | (msState.uiShift >> 7));
}


//////////////////////////////////////////////////////////////////////////
//
// CB2 into its lowest bit.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ShiftIn(CTimeline* pcTimeline)
{
	uint32	uiBit;

	uiBit = GetGroupPins()->ReadHeldBits(pcTimeline, VIR_ControlB2, 0, macLines[VIL_ControlB2].IsHigh() ? 1 : 0);
	msState.uiShift = (uint8)((msState.uiShift << 1) | uiBit);
}


//////////////////////////////////////////////////////////////////////////
//
// The eighth sets its flag, and stops its own clock.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::ShiftedBit(void)
{
	msState.uiShiftBits++;
	if (msState.uiShiftBits == 8)
	{
		msState.uiShiftBits = 0;
		msState.uiFlags |= W65C22_INT_SHIFT;
		msState.bShifting = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::SetPortDelays(CTimeline* pcTimeline)
{
	float64	fDelay;

	fDelay = GetW65C22Times(GetVCC(pcTimeline->GetTime()))->fPortDelay;
	GetGroupPins()->SetOutputDelay(VIR_PortA, fDelay);
	GetGroupPins()->SetOutputDelay(VIR_PortB, fDelay);
	GetGroupPins()->SetOutputDelay(VIR_ControlA2, fDelay);
	GetGroupPins()->SetOutputDelay(VIR_ControlB1, fDelay);
	GetGroupPins()->SetOutputDelay(VIR_ControlB2, fDelay);
	GetGroupPins()->SetOutputDelay(VIR_Interrupt, fDelay);
}


//////////////////////////////////////////////////////////////////////////
//
// Only if it isn't being driven so already.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::Drive(CTimeline* pcTimeline, CLogicPort* pcPort, bool bDrive, bool bHigh)
{
	EPortWritten	eWritten;

	eWritten = pcPort->GetWritten();
	if (bDrive)
	{
		if (eWritten != (bHigh ? PW_High : PW_Low))
		{
			pcPort->WriteBool(pcTimeline, bHigh);
		}
	}
	else if ((eWritten == PW_High) || (eWritten == PW_Low))
	{
		pcPort->WriteImpedance(pcTimeline);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything but its data, what has changed of it.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::DriveOutputs(CTimeline* pcTimeline)
{
	CGroupPins*		pcPins;
	bool			bT1;
	size			i;

	pcPins = GetGroupPins();
	for (i = 0; i < 8; i++)
	{
		Drive(pcTimeline, pcPins->GetPin(VIR_PortA, 0, i), ((msState.uiDDRA >> i) & 1) != 0, ((msState.uiORA >> i) & 1) != 0);
		bT1 = (i == W65C22_TIMER_BIT) && IsT1Output();
		Drive(pcTimeline, pcPins->GetPin(VIR_PortB, 0, i), bT1 || (((msState.uiDDRB >> i) & 1) != 0), bT1 ? msState.bT1Output : (((msState.uiORB >> i) & 1) != 0));
	}

	Drive(pcTimeline, pcPins->GetPin(VIR_ControlA2, 0), (GetCA2Mode() & W65C22_C2_OUTPUT) != 0, (GetCA2Mode() == W65C22_C2_HIGH) || ((GetCA2Mode() <= W65C22_C2_PULSE) && msState.bCA2High));
	Drive(pcTimeline, pcPins->GetPin(VIR_ControlB1, 0), IsShiftClockOut(), msState.bShiftClock);
	if (GetShiftMode() == W65C22_SHIFT_OFF)
	{
		Drive(pcTimeline, pcPins->GetPin(VIR_ControlB2, 0), (GetCB2Mode() & W65C22_C2_OUTPUT) != 0, (GetCB2Mode() == W65C22_C2_HIGH) || ((GetCB2Mode() <= W65C22_C2_PULSE) && msState.bCB2High));
	}
	else
	{
		Drive(pcTimeline, pcPins->GetPin(VIR_ControlB2, 0), GetShiftMode() >= W65C22_SHIFT_OUT_FREE, msState.bShiftData);
	}
	Drive(pcTimeline, pcPins->GetPin(VIR_Interrupt, 0), true, !IsInterrupting());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::WriteOutputs(CTimeline* pcTimeline)
{
	SetPortDelays(pcTimeline);
	GetGroupPins()->WriteImpedance(pcTimeline, VIR_Data, 0);
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Its ports and control lines may change at any time.
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, VIR_Clock, VIR_Reset);
	sTake.Init(pcPins->GetPin(VIR_Clock, 0), true);
	pcInputs->AddTaken(pcPins, VIR_Select, 0, &sTake);
	pcInputs->AddTaken(pcPins, VIR_SelectInverse, 0, &sTake);
	sTake.OnlyWhile(pcPins->GetPin(VIR_Select, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(VIR_SelectInverse, 0), false);
	pcInputs->AddTaken(pcPins, VIR_ReadWrite, 0, &sTake);
	pcInputs->AddTaken(pcPins, VIR_Register, 0, &sTake);
	sTake.bRising = false;
	sTake.OnlyWhile(pcPins->GetPin(VIR_ReadWrite, 0), false);
	pcInputs->AddTaken(pcPins, VIR_Data, 0, &sTake);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*				pcPins;
	SChipInputTake			sTake;
	const SW65C22Times*		psOwn;

	pcPins = GetGroupPins();
	psOwn = GetW65C22Times(GetVCC(GetTimeline()->GetTime()));
	sTake.Init(pcPins->GetPin(VIR_Clock, 0), true);
	pcInputs->AddClock(sTake.pcClock, psOwn->fPulse, psOwn->fPulse);
	pcInputs->AddTimes(pcPins, VIR_Select, 0, &sTake, psOwn->fSelectSetup, W65C22_HOLD);
	pcInputs->AddTimes(pcPins, VIR_SelectInverse, 0, &sTake, psOwn->fSelectSetup, W65C22_HOLD);
	sTake.OnlyWhile(pcPins->GetPin(VIR_Select, 0), true);
	sTake.OnlyWhile(pcPins->GetPin(VIR_SelectInverse, 0), false);
	pcInputs->AddTimes(pcPins, VIR_ReadWrite, 0, &sTake, psOwn->fSelectSetup, W65C22_HOLD);
	pcInputs->AddTimes(pcPins, VIR_Register, 0, &sTake, psOwn->fSelectSetup, W65C22_HOLD);
	sTake.bRising = false;
	sTake.OnlyWhile(pcPins->GetPin(VIR_ReadWrite, 0), false);
	pcInputs->AddTimes(pcPins, VIR_Data, 0, &sTake, psOwn->fDataSetup, W65C22_HOLD);
}


#define W65C22_FIELD(Member, Name, Type)	STATE_XML_FIELD(SW65C22State, Member, Name, Type)

static const SStateXMLField gasW65C22StateFields[] =
{
	W65C22_FIELD(uiORA, "ora", SXFT_Unsigned),
	W65C22_FIELD(uiORB, "orb", SXFT_Unsigned),
	W65C22_FIELD(uiDDRA, "ddra", SXFT_Unsigned),
	W65C22_FIELD(uiDDRB, "ddrb", SXFT_Unsigned),
	W65C22_FIELD(uiLatchedA, "latchedA", SXFT_Unsigned),
	W65C22_FIELD(uiLatchedB, "latchedB", SXFT_Unsigned),
	W65C22_FIELD(uiHeldA, "heldA", SXFT_Unsigned),
	W65C22_FIELD(uiHeldB, "heldB", SXFT_Unsigned),
	W65C22_FIELD(uiAuxiliary, "acr", SXFT_Unsigned),
	W65C22_FIELD(uiPeripheral, "pcr", SXFT_Unsigned),
	W65C22_FIELD(uiFlags, "ifr", SXFT_Unsigned),
	W65C22_FIELD(uiEnables, "ier", SXFT_Unsigned),
	W65C22_FIELD(uiT1Latch, "t1Latch", SXFT_Unsigned),
	W65C22_FIELD(uiT1Counter, "t1Counter", SXFT_Unsigned),
	W65C22_FIELD(bT1Load, "t1Load", SXFT_Bool),
	W65C22_FIELD(bT1Armed, "t1Armed", SXFT_Bool),
	W65C22_FIELD(bT1Due, "t1Due", SXFT_Bool),
	W65C22_FIELD(bT1Output, "t1Output", SXFT_Bool),
	W65C22_FIELD(uiT2LatchLow, "t2LatchLow", SXFT_Unsigned),
	W65C22_FIELD(uiT2Counter, "t2Counter", SXFT_Unsigned),
	W65C22_FIELD(bT2Armed, "t2Armed", SXFT_Bool),
	W65C22_FIELD(bT2Due, "t2Due", SXFT_Bool),
	W65C22_FIELD(bPulseLevel, "pulseLevel", SXFT_Bool),
	W65C22_FIELD(uiShift, "sr", SXFT_Unsigned),
	W65C22_FIELD(uiShiftBits, "shiftBits", SXFT_Unsigned),
	W65C22_FIELD(bShifting, "shifting", SXFT_Bool),
	W65C22_FIELD(uiShiftCycles, "shiftCycles", SXFT_Unsigned),
	W65C22_FIELD(bShiftClock, "shiftClock", SXFT_Bool),
	W65C22_FIELD(bShiftData, "shiftData", SXFT_Bool),
	W65C22_FIELD(bCA2High, "ca2High", SXFT_Bool),
	W65C22_FIELD(bCB2High, "cb2High", SXFT_Bool),
	W65C22_FIELD(bCA2Pulse, "ca2Pulse", SXFT_Bool),
	W65C22_FIELD(bCB2Pulse, "cb2Pulse", SXFT_Bool),
	W65C22_FIELD(bReading, "reading", SXFT_Bool),
	W65C22_FIELD(bWriting, "writing", SXFT_Bool),
	W65C22_FIELD(uiRegister, "register", SXFT_Unsigned),
};


static const char* gaszW65C22Lines[VIL_Count] = { "ca1", "ca2", "cb1", "cb2", "phi2" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CW65C22Chip::SaveXML(CXMLWriter* pcWriter)
{
	size	i;

	SaveStateXMLFields(pcWriter, gasW65C22StateFields, sizeof(gasW65C22StateFields) / sizeof(SStateXMLField), &msState);
	for (i = 0; i < VIL_Count; i++)
	{
		macLines[i].SaveXML(pcWriter, gaszW65C22Lines[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CW65C22Chip::LoadXML(CMarkupTag* pcTag)
{
	size	i;

	for (i = 0; i < VIL_Count; i++)
	{
		if (!macLines[i].LoadXML(pcTag, gaszW65C22Lines[i]))
		{
			return false;
		}
	}
	return LoadStateXMLFields(pcTag, gasW65C22StateFields, sizeof(gasW65C22StateFields) / sizeof(SStateXMLField), &msState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CW65C22Chip::GetType(void) { return W65C22_TYPE; }
const char* CW65C22Chip::GetStateXMLName(void) const { return "W65C22State"; }
CGroupPins* CW65C22Chip::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
SW65C22State* CW65C22Chip::GetState(void) { return &msState; }

