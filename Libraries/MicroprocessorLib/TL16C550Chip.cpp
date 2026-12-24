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
#include "Timeline.h"
#include "StateXMLFields.h"
#include "ChipInputs.h"
#include "PartTimes.h"
#include "TL16C550Chip.h"


//A TL16C550D's times, in nanoseconds: the most for what it does, the least for what it needs.
#define TL16C550_DATA_DELAY				45.0
#define TL16C550_DATA_OFF				20.0
#define TL16C550_CLOCK_DELAY			45.0
#define TL16C550_OUTPUT_DELAY			50.0
#define TL16C550_STROBE					9.0
#define TL16C550_STROBE_SETUP			8.0
#define TL16C550_PULSE					40.0
#define TL16C550_RESET_PULSE			1000.0
#define TL16C550_CLOCK_PULSE			20.0
#define TL16C550_DATA_SETUP				15.0
#define TL16C550_DATA_HOLD				5.0
#define TL16C550_SELECT_SETUP			7.0
#define TL16C550_WRITE_HOLD				10.0
#define TL16C550_READ_SELECT_HOLD		10.0
#define TL16C550_READ_ADDRESS_HOLD		20.0

//The interrupts' enables,
#define TL16C550_ENABLE_RECEIVED		0x01
#define TL16C550_ENABLE_TRANSMIT		0x02
#define TL16C550_ENABLE_LINE			0x04
#define TL16C550_ENABLE_MODEM			0x08

//and the identities they're read as.
#define TL16C550_INTERRUPT_MODEM		0x00
#define TL16C550_INTERRUPT_NONE			0x01
#define TL16C550_INTERRUPT_TRANSMIT		0x02
#define TL16C550_INTERRUPT_RECEIVED		0x04
#define TL16C550_INTERRUPT_LINE			0x06
#define TL16C550_INTERRUPT_TIMEOUT		0x0c
#define TL16C550_INTERRUPT_FIFOS		0xc0

//The control registers' bits,
#define TL16C550_FIFO_ENABLE			0x01
#define TL16C550_FIFO_CLEAR_RECEIVE		0x02
#define TL16C550_FIFO_CLEAR_SEND		0x04
#define TL16C550_FIFO_MODE_1			0x08
#define TL16C550_FIFO_KEPT				0xc9
#define TL16C550_LINE_LENGTH			0x03
#define TL16C550_LINE_STOP				0x04
#define TL16C550_LINE_PARITY			0x08
#define TL16C550_LINE_EVEN				0x10
#define TL16C550_LINE_STICK				0x20
#define TL16C550_LINE_BREAK				0x40
#define TL16C550_LINE_DIVISOR			0x80
#define TL16C550_MODEM_DTR				0x01
#define TL16C550_MODEM_RTS				0x02
#define TL16C550_MODEM_OUT1				0x04
#define TL16C550_MODEM_OUT2				0x08
#define TL16C550_MODEM_LOOP				0x10
#define TL16C550_MODEM_AUTO				0x20
#define TL16C550_MODEM_KEPT				0x3f

//and the statuses'.
#define TL16C550_STATUS_READY			0x01
#define TL16C550_STATUS_OVERRUN			0x02
#define TL16C550_STATUS_PARITY			0x04
#define TL16C550_STATUS_FRAMING			0x08
#define TL16C550_STATUS_BREAK			0x10
#define TL16C550_STATUS_BUFFER_EMPTY	0x20
#define TL16C550_STATUS_SENT			0x40
#define TL16C550_STATUS_FIFO_ERROR		0x80
#define TL16C550_LINE_CTS				0x10
#define TL16C550_LINE_DSR				0x20
#define TL16C550_LINE_RI				0x40
#define TL16C550_LINE_DCD				0x80

#define TL16C550_BIT_TICKS				16
#define TL16C550_BIT_MIDDLE				7
#define TL16C550_SEND_WAIT				8	//From a character being written to its start, the datasheet's least.
#define TL16C550_TIMEOUT				4	//Characters.
#define TL16C550_LAST_TRIGGER			14


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STL16C550FIFO::Empty(void)
{
	uiFirst = 0;
	uiCount = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// There must be room.
//
//////////////////////////////////////////////////////////////////////////
void STL16C550FIFO::Add(uint8 uiByte, uint8 uiErrors)
{
	uint8	uiIndex;

	uiIndex = (uint8)((uiFirst + uiCount) % TL16C550_FIFO);
	auiBytes[uiIndex] = uiByte;
	auiErrors[uiIndex] = uiErrors;
	uiCount++;
}


//////////////////////////////////////////////////////////////////////////
//
// Zero if there's nothing in it.
//
//////////////////////////////////////////////////////////////////////////
uint8 STL16C550FIFO::Take(void)
{
	uint8	uiByte;

	if (uiCount == 0)
	{
		return 0;
	}
	uiByte = auiBytes[uiFirst];
	uiFirst = (uint8)((uiFirst + 1) % TL16C550_FIFO);
	uiCount--;
	return uiByte;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 STL16C550FIFO::GetFirstErrors(void) const { return (uiCount == 0) ? 0 : auiErrors[uiFirst]; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool STL16C550FIFO::HasErrors(void) const
{
	uint8	i;

	for (i = 0; i < uiCount; i++)
	{
		if (auiErrors[(uiFirst + i) % TL16C550_FIFO] != 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// As a master reset leaves it.  The divisor and the scratch register keep what
// they had.
//
//////////////////////////////////////////////////////////////////////////
void STL16C550State::Reset(void)
{
	uiEnables = 0;
	uiFIFOControl = 0;
	uiLineControl = 0;
	uiModemControl = 0;
	uiLineErrors = 0;
	uiModemChanges = 0;
	bTransmitInterrupt = false;
	sSend.Empty();
	sReceive.Empty();
	uiBaudCount = 0;
	uiSendWait = 0;
	uiSendTicks = 0;
	uiSendTick = 0;
	uiSendFrame = 1;
	bReceiving = false;
	bLineIdle = false;
	uiReceiveTick = 0;
	uiReceiveFrame = 0;
	uiQuietTicks = 0;
	bHoldOff = false;
	bReading = false;
	bWriting = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps pPins.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins)
{
	size	i;

	PreInit();

	for (i = UAR_ClockOut; i < UAR_Count; i++)
	{
		pPins->SetOutputDelay(i, (i <= UAR_BaudOut) ? TL16C550_CLOCK_DELAY : TL16C550_OUTPUT_DELAY);
	}
	pPins->SetOutputDelay(UAR_DriverDisable, TL16C550_DATA_OFF);
	CIntegratedCircuit::Init(pcContainingSubcircuitSimulation, szName, pPins);
	memset(&msState, 0, sizeof(msState));
	ResetState();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::Class(void)
{
	CIntegratedCircuit::Class();
	U_Unknown(STL16C550State, msState);
	U_Unknown(CClockEdge, mcClock);
	U_Unknown(CClockEdge, mcReceiverClock);
}


//////////////////////////////////////////////////////////////////////////
//
// The roles of its pins (see ETL16C550Role), into asRoles.
//
//////////////////////////////////////////////////////////////////////////
size CTL16C550Chip::GetRoles(SGroupPinRole* asRoles)
{
	const char*	aszNames[UAR_Count] = { "A", "ADS", "CS0", "CS1", "CS2", "RD1", "RD2", "WR1", "WR2", "MR", "CTS", "DSR", "RI", "DCD", "SIN", "XIN", "RCLK",
											"D", "XOUT", "BAUDOUT", "SOUT", "RTS", "DTR", "OUT1", "OUT2", "INTRPT", "TXRDY", "RXRDY", "DDIS" };
	size		i;

	for (i = 0; i < UAR_Count; i++)
	{
		asRoles[i].Init(aszNames[i], 1, (i > UAR_Data) ? PT_Output : PT_Input, false);
	}
	asRoles[UAR_Address].uiBits = 3;
	asRoles[UAR_Data].uiBits = 8;
	asRoles[UAR_Data].eType = PT_Bidirectional;
	return UAR_Count;
}


//////////////////////////////////////////////////////////////////////////
//
// Reset, but for what only power up sets.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::ResetState(void)
{
	msState.Reset();
	msState.uiDivisor = (uint16)PowerUpBits(16);
	msState.uiScratch = (uint8)PowerUpBits(8);
	msState.uiModemLines = 0;
	msState.uiAddress = 0;
	msState.bSelected = false;
	msState.uiRegister = 0;
	mcClock.Init();
	mcReceiverClock.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// What the modem lines are to begin with isn't a change of them.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::SimulationStarted(CTimeline* pcTimeline)
{
	ReadModemLines(pcTimeline);
	msState.uiModemChanges = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::IsLooped(void) const { return (msState.uiModemControl & TL16C550_MODEM_LOOP) != 0; }
bool CTL16C550Chip::AreFIFOsOn(void) const { return (msState.uiFIFOControl & TL16C550_FIFO_ENABLE) != 0; }
uint8 CTL16C550Chip::GetDepth(void) const { return AreFIFOsOn() ? TL16C550_FIFO : 1; }
uint8 CTL16C550Chip::GetDataMask(void) const { return (uint8)(0xff >> (3 - (msState.uiLineControl & TL16C550_LINE_LENGTH))); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CTL16C550Chip::GetTrigger(void) const
{
	static const uint8	auiTriggers[4] = { 1, 4, 8, TL16C550_LAST_TRIGGER };

	return AreFIFOsOn() ? auiTriggers[msState.uiFIFOControl >> 6] : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A character's start bit, data and parity, not its stop bits.
//
//////////////////////////////////////////////////////////////////////////
size CTL16C550Chip::GetFrameBits(void) const
{
	return 6 + (msState.uiLineControl & TL16C550_LINE_LENGTH) + (((msState.uiLineControl & TL16C550_LINE_PARITY) != 0) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// With its stop bits: one, or two, or one and a half after five bits of data.
//
//////////////////////////////////////////////////////////////////////////
uint16 CTL16C550Chip::GetFrameTicks(void) const
{
	uint16	uiStop;

	uiStop = TL16C550_BIT_TICKS;
	if ((msState.uiLineControl & TL16C550_LINE_STOP) != 0)
	{
		uiStop = ((msState.uiLineControl & TL16C550_LINE_LENGTH) == 0) ? TL16C550_BIT_TICKS * 3 / 2 : TL16C550_BIT_TICKS * 2;
	}
	return (uint16)(GetFrameBits() * TL16C550_BIT_TICKS + uiStop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::GetParity(uint8 uiByte) const
{
	bool	bEven;
	bool	bOdd;

	bEven = (msState.uiLineControl & TL16C550_LINE_EVEN) != 0;
	if ((msState.uiLineControl & TL16C550_LINE_STICK) != 0)
	{
		return !bEven;
	}
	bOdd = false;
	for (; uiByte != 0; uiByte &= (uint8)(uiByte - 1))
	{
		bOdd = !bOdd;
	}
	return bOdd == bEven;
}


//////////////////////////////////////////////////////////////////////////
//
// Characters have waited in the FIFO, none coming and none being read, for as
// long as four take.
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::IsTimedOut(void) const
{
	return AreFIFOsOn() && (msState.sReceive.uiCount != 0) && (msState.uiQuietTicks >= TL16C550_TIMEOUT * GetFrameTicks());
}


//////////////////////////////////////////////////////////////////////////
//
// The highest that is enabled and waiting.
//
//////////////////////////////////////////////////////////////////////////
uint8 CTL16C550Chip::GetInterrupt(void)
{
	if (((msState.uiEnables & TL16C550_ENABLE_LINE) != 0) && (msState.uiLineErrors != 0))
	{
		return TL16C550_INTERRUPT_LINE;
	}
	if ((msState.uiEnables & TL16C550_ENABLE_RECEIVED) != 0)
	{
		if (msState.sReceive.uiCount >= GetTrigger())
		{
			return TL16C550_INTERRUPT_RECEIVED;
		}
		if (IsTimedOut())
		{
			return TL16C550_INTERRUPT_TIMEOUT;
		}
	}
	if (((msState.uiEnables & TL16C550_ENABLE_TRANSMIT) != 0) && msState.bTransmitInterrupt)
	{
		return TL16C550_INTERRUPT_TRANSMIT;
	}
	if (((msState.uiEnables & TL16C550_ENABLE_MODEM) != 0) && (msState.uiModemChanges != 0))
	{
		return TL16C550_INTERRUPT_MODEM;
	}
	return TL16C550_INTERRUPT_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CTL16C550Chip::GetLineStatus(void) const
{
	uint8	uiStatus;

	uiStatus = msState.uiLineErrors;
	uiStatus |= (msState.sReceive.uiCount != 0) ? TL16C550_STATUS_READY : 0;
	uiStatus |= (msState.sSend.uiCount == 0) ? TL16C550_STATUS_BUFFER_EMPTY : 0;
	uiStatus |= ((msState.sSend.uiCount == 0) && (msState.uiSendTicks == 0)) ? TL16C550_STATUS_SENT : 0;
	uiStatus |= (AreFIFOsOn() && msState.sReceive.HasErrors()) ? TL16C550_STATUS_FIFO_ERROR : 0;
	return uiStatus;
}


//////////////////////////////////////////////////////////////////////////
//
// They are active low, and one nothing drives is off.  Looped back they are
// its own outputs.  The ring indicator only counts as changed when it goes off.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::ReadModemLines(CTimeline* pcTimeline)
{
	static const struct { ETL16C550Role eRole; uint8 uiLine; uint8 uiControl; }	asLines[4] =
	{
		{ UAR_ClearToSend, TL16C550_LINE_CTS, TL16C550_MODEM_RTS },
		{ UAR_DataSetReady, TL16C550_LINE_DSR, TL16C550_MODEM_DTR },
		{ UAR_RingIndicator, TL16C550_LINE_RI, TL16C550_MODEM_OUT1 },
		{ UAR_CarrierDetect, TL16C550_LINE_DCD, TL16C550_MODEM_OUT2 },
	};
	uint8	uiLines;
	uint8	uiChanged;
	bool	bOn;
	size	i;

	uiLines = 0;
	for (i = 0; i < 4; i++)
	{
		bOn = IsLooped() ? ((msState.uiModemControl & asLines[i].uiControl) != 0) : GetGroupPins()->IsLow(pcTimeline, asLines[i].eRole, 0);
		uiLines |= bOn ? asLines[i].uiLine : 0;
	}
	uiChanged = uiLines ^ msState.uiModemLines;
	if ((uiLines & TL16C550_LINE_RI) != 0)
	{
		uiChanged &= ~TL16C550_LINE_RI;
	}
	msState.uiModemLines = uiLines;
	msState.uiModemChanges |= uiChanged >> 4;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort)
{
	size	uiRole;
	size	uiGroup;
	size	uiBit;

	if (!GetGroupPins()->FindPin(pcPort, &uiRole, &uiGroup, &uiBit) || (uiRole == UAR_Data) || (uiRole == UAR_SerialIn))
	{
		return;
	}
	if (uiRole == UAR_ClockIn)
	{
		if (mcClock.Changes(pcPort->Read(pcTimeline)))
		{
			ClockChanged(pcTimeline, mcClock.IsHigh());
		}
		return;
	}
	if (uiRole == UAR_ReceiverClock)
	{
		if (mcReceiverClock.Rises(pcPort->Read(pcTimeline)) && !GetGroupPins()->IsHigh(pcTimeline, UAR_Reset, 0))
		{
			ReceiveTick(pcTimeline);
			DriveOutputs(pcTimeline);
		}
		return;
	}

	if (uiRole == UAR_Reset)
	{
		if (GetGroupPins()->IsHigh(pcTimeline, UAR_Reset, 0))
		{
			msState.Reset();
			ReadModemLines(pcTimeline);
			msState.uiModemChanges = 0;
		}
	}
	else if ((uiRole >= UAR_ClearToSend) && (uiRole <= UAR_CarrierDetect))
	{
		ReadModemLines(pcTimeline);
	}
	else
	{
		BusChanged(pcTimeline);
	}
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Its address and chip selects are held while the strobe is high, one nothing
// drives being so.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::BusChanged(CTimeline* pcTimeline)
{
	CGroupPins*	pcPins;
	bool		bKnown;
	bool		bReading;
	bool		bWriting;

	pcPins = GetGroupPins();
	bReading = pcPins->IsLow(pcTimeline, UAR_Read1, 0) || pcPins->IsHigh(pcTimeline, UAR_Read2, 0);
	bWriting = pcPins->IsLow(pcTimeline, UAR_Write1, 0) || pcPins->IsHigh(pcTimeline, UAR_Write2, 0);
	if (msState.bWriting && !(bWriting && msState.bSelected))
	{
		WriteRegister(msState.uiRegister, (uint8)pcPins->ReadHeldBits(pcTimeline, UAR_Data, 0, 0));
		ReadModemLines(pcTimeline);
	}
	if (msState.bReading && !(bReading && msState.bSelected))
	{
		EndRead(msState.uiRegister);
	}

	if (pcPins->IsLow(pcTimeline, UAR_AddressStrobe, 0))
	{
		msState.uiAddress = (uint8)pcPins->ReadBits(pcTimeline, UAR_Address, 0, &bKnown);
		msState.bSelected = bKnown && pcPins->IsHigh(pcTimeline, UAR_Select0, 0) && pcPins->IsHigh(pcTimeline, UAR_Select1, 0) && pcPins->IsLow(pcTimeline, UAR_Select2, 0);
	}
	bWriting &= msState.bSelected && !pcPins->IsHigh(pcTimeline, UAR_Reset, 0);
	bReading &= msState.bSelected;
	if (bReading || bWriting)
	{
		msState.uiRegister = msState.uiAddress;
	}
	msState.bWriting = bWriting;
	DriveData(pcTimeline, bReading);
}


//////////////////////////////////////////////////////////////////////////
//
// A read keeps driving what the register then holds.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::DriveData(CTimeline* pcTimeline, bool bReading)
{
	if (bReading)
	{
		GetGroupPins()->SetOutputDelay(UAR_Data, TL16C550_DATA_DELAY);
		GetGroupPins()->WriteBits(pcTimeline, UAR_Data, 0, ReadRegister(msState.uiRegister));
	}
	else if (msState.bReading)
	{
		GetGroupPins()->SetOutputDelay(UAR_Data, TL16C550_DATA_OFF);
		GetGroupPins()->WriteImpedance(pcTimeline, UAR_Data, 0);
	}
	msState.bReading = bReading;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CTL16C550Chip::ReadRegister(uint8 uiRegister)
{
	bool	bDivisor;

	bDivisor = (msState.uiLineControl & TL16C550_LINE_DIVISOR) != 0;
	switch (uiRegister)
	{
	case UAG_Buffer:			return bDivisor ? (uint8)msState.uiDivisor : msState.sReceive.auiBytes[msState.sReceive.uiFirst];
	case UAG_InterruptEnables:	return bDivisor ? (uint8)(msState.uiDivisor >> 8) : msState.uiEnables;
	case UAG_InterruptIdentity:	return GetInterrupt() | (AreFIFOsOn() ? TL16C550_INTERRUPT_FIFOS : 0);
	case UAG_LineControl:		return msState.uiLineControl;
	case UAG_ModemControl:		return msState.uiModemControl;
	case UAG_LineStatus:		return GetLineStatus();
	case UAG_ModemStatus:		return msState.uiModemLines | msState.uiModemChanges;
	default:					return msState.uiScratch;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::EndRead(uint8 uiRegister)
{
	switch (uiRegister)
	{
	case UAG_Buffer:
		if ((msState.uiLineControl & TL16C550_LINE_DIVISOR) == 0)
		{
			ReceivedTaken();
		}
		break;

	case UAG_InterruptIdentity:
		if (GetInterrupt() == TL16C550_INTERRUPT_TRANSMIT)
		{
			msState.bTransmitInterrupt = false;
		}
		break;

	case UAG_LineStatus:	msState.uiLineErrors = 0;	break;
	case UAG_ModemStatus:	msState.uiModemChanges = 0;	break;
	default:				break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The errors of the next one now show.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::ReceivedTaken(void)
{
	msState.sReceive.Take();
	msState.uiQuietTicks = 0;
	msState.uiLineErrors |= msState.sReceive.GetFirstErrors();
	if ((msState.sReceive.uiCount == 0) || (GetTrigger() == TL16C550_LAST_TRIGGER))
	{
		msState.bHoldOff = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writing either half of the divisor starts the baud rate's cycle again.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::WriteRegister(uint8 uiRegister, uint8 uiValue)
{
	bool	bDivisor;

	bDivisor = (msState.uiLineControl & TL16C550_LINE_DIVISOR) != 0;
	switch (uiRegister)
	{
	case UAG_Buffer:
		if (bDivisor)
		{
			msState.uiDivisor = (uint16)((msState.uiDivisor & 0xff00) | uiValue);
			msState.uiBaudCount = 0;
		}
		else
		{
			if ((msState.sSend.uiCount == 0) && (msState.uiSendTicks == 0))
			{
				msState.uiSendWait = TL16C550_SEND_WAIT;
			}
			if (msState.sSend.uiCount >= GetDepth())
			{
				msState.sSend.uiCount--;  //What was last written is lost.
			}
			msState.sSend.Add(uiValue, 0);
			msState.bTransmitInterrupt = false;
		}
		break;

	case UAG_InterruptEnables:
		if (bDivisor)
		{
			msState.uiDivisor = (uint16)((msState.uiDivisor & 0x00ff) | (uiValue << 8));
			msState.uiBaudCount = 0;
		}
		else
		{
			WriteEnables(uiValue);
		}
		break;

	case UAG_FIFOControl:	WriteFIFOControl(uiValue);											break;
	case UAG_LineControl:	msState.uiLineControl = uiValue;									break;
	case UAG_ModemControl:	msState.uiModemControl = uiValue & TL16C550_MODEM_KEPT;				break;
	case UAG_Scratch:		msState.uiScratch = uiValue;										break;
	default:				break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Turning the transmitter's interrupt on while its buffer is empty makes one.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::WriteEnables(uint8 uiValue)
{
	if (((uiValue & ~msState.uiEnables & TL16C550_ENABLE_TRANSMIT) != 0) && (msState.sSend.uiCount == 0))
	{
		msState.bTransmitInterrupt = true;
	}
	msState.uiEnables = uiValue & 0x0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Turning the FIFOs on or off empties them.  Without them on its other bits
// aren't kept.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::WriteFIFOControl(uint8 uiValue)
{
	bool	bSwitched;

	bSwitched = ((uiValue ^ msState.uiFIFOControl) & TL16C550_FIFO_ENABLE) != 0;
	msState.uiFIFOControl = ((uiValue & TL16C550_FIFO_ENABLE) != 0) ? (uiValue & TL16C550_FIFO_KEPT) : 0;
	if (bSwitched || ((uiValue & TL16C550_FIFO_CLEAR_RECEIVE) != 0))
	{
		msState.sReceive.Empty();
		msState.bHoldOff = false;
	}
	if (bSwitched || ((uiValue & TL16C550_FIFO_CLEAR_SEND) != 0))
	{
		msState.bTransmitInterrupt |= (msState.sSend.uiCount != 0);
		msState.sSend.Empty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// BAUDOUT is its clock for a divisor of one, and otherwise low for the first
// two of the divisor's cycles, or for one of two.
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::IsBaudOutHigh(void)
{
	if (msState.uiDivisor == 1)
	{
		return mcClock.IsHigh();
	}
	return msState.uiBaudCount >= ((msState.uiDivisor == 2) ? 1u : 2u);
}


//////////////////////////////////////////////////////////////////////////
//
// A divisor of zero counts as 65536.  The transmitter goes on a tick as each
// of the baud rate's cycles begins.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::ClockChanged(CTimeline* pcTimeline, bool bHigh)
{
	Drive(pcTimeline, UAR_ClockOut, !bHigh);
	if (bHigh && !GetGroupPins()->IsHigh(pcTimeline, UAR_Reset, 0))
	{
		msState.uiBaudCount++;
		if (msState.uiBaudCount >= ((msState.uiDivisor == 0) ? 0x10000u : msState.uiDivisor))
		{
			msState.uiBaudCount = 0;
			SendTick(pcTimeline);
			DriveOutputs(pcTimeline);
		}
	}
	Drive(pcTimeline, UAR_BaudOut, IsBaudOutHigh());
}


//////////////////////////////////////////////////////////////////////////
//
// The next character starts as the last ends, unless CTS is holding it off.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::SendTick(CTimeline* pcTimeline)
{
	bool	bHeld;

	if (msState.uiSendTicks != 0)
	{
		msState.uiSendTick++;
		if (msState.uiSendTick < msState.uiSendTicks)
		{
			return;
		}
		msState.uiSendTicks = 0;
	}
	bHeld = ((msState.uiModemControl & TL16C550_MODEM_AUTO) != 0) && ((msState.uiModemLines & TL16C550_LINE_CTS) == 0);
	if (msState.uiSendWait != 0)
	{
		msState.uiSendWait--;
	}
	else if ((msState.sSend.uiCount != 0) && !bHeld)
	{
		StartSending();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::StartSending(void)
{
	uint8	uiByte;
	size	uiData;

	uiByte = msState.sSend.Take() & GetDataMask();
	uiData = 5 + (msState.uiLineControl & TL16C550_LINE_LENGTH);
	msState.uiSendFrame = (uint16)((0xffff << (uiData + 1)) | (uiByte << 1));
	if (((msState.uiLineControl & TL16C550_LINE_PARITY) != 0) && !GetParity(uiByte))
	{
		msState.uiSendFrame &= ~(1 << (uiData + 1));
	}
	msState.uiSendTicks = GetFrameTicks();
	msState.uiSendTick = 0;
	msState.bTransmitInterrupt |= (msState.sSend.uiCount == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::IsLineOutHigh(void) const
{
	if ((msState.uiLineControl & TL16C550_LINE_BREAK) != 0)
	{
		return false;
	}
	return (msState.uiSendTicks == 0) || (((msState.uiSendFrame >> (msState.uiSendTick / TL16C550_BIT_TICKS)) & 1) != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A line nothing drives is as if it's high.  The start bit is looked at again
// in its middle, and each bit after it there.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::ReceiveTick(CTimeline* pcTimeline)
{
	bool	bHigh;
	size	uiBit;

	bHigh = IsLooped() ? IsLineOutHigh() : !GetGroupPins()->IsLow(pcTimeline, UAR_SerialIn, 0);
	if (msState.uiQuietTicks != 0xffff)
	{
		msState.uiQuietTicks++;
	}
	if (!msState.bReceiving)
	{
		msState.bReceiving = msState.bLineIdle && !bHigh;
		msState.bLineIdle = bHigh;
		msState.uiReceiveTick = 0;
		msState.uiReceiveFrame = 0;
		return;
	}

	msState.uiReceiveTick++;
	if ((msState.uiReceiveTick % TL16C550_BIT_TICKS) != TL16C550_BIT_MIDDLE)
	{
		return;
	}
	uiBit = msState.uiReceiveTick / TL16C550_BIT_TICKS;
	if ((uiBit == 0) && bHigh)
	{
		msState.bReceiving = false;
		msState.bLineIdle = true;
	}
	else if (uiBit == GetFrameBits())
	{
		EndReceive(bHigh);
	}
	else
	{
		msState.uiReceiveFrame |= bHigh ? (1 << uiBit) : 0;
		if ((uiBit == 1) && (GetTrigger() == TL16C550_LAST_TRIGGER) && (msState.sReceive.uiCount >= TL16C550_FIFO - 1))
		{
			msState.bHoldOff = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of the stop bit.  A break is a character and its stop bit all
// low, and the next waits for the line to go high.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::EndReceive(bool bStopHigh)
{
	uint8	uiByte;
	uint8	uiErrors;
	bool	bParity;

	msState.bReceiving = false;
	msState.bLineIdle = bStopHigh;
	uiByte = (uint8)(msState.uiReceiveFrame >> 1) & GetDataMask();
	bParity = ((msState.uiReceiveFrame >> (GetFrameBits() - 1)) & 1) != 0;
	uiErrors = bStopHigh ? 0 : TL16C550_STATUS_FRAMING;
	if (((msState.uiLineControl & TL16C550_LINE_PARITY) != 0) && (bParity != GetParity(uiByte)))
	{
		uiErrors |= TL16C550_STATUS_PARITY;
	}
	if (!bStopHigh && (msState.uiReceiveFrame == 0))
	{
		uiErrors |= TL16C550_STATUS_BREAK;
	}
	AddReceived(uiByte, uiErrors);
}


//////////////////////////////////////////////////////////////////////////
//
// One that comes with no room is lost, or without the FIFOs takes the place of
// the one there.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::AddReceived(uint8 uiByte, uint8 uiErrors)
{
	msState.uiQuietTicks = 0;
	if (msState.sReceive.uiCount >= GetDepth())
	{
		msState.uiLineErrors |= TL16C550_STATUS_OVERRUN;
		if (AreFIFOsOn())
		{
			return;
		}
		msState.sReceive.Take();
	}
	msState.sReceive.Add(uiByte, uiErrors);
	if (msState.sReceive.uiCount == 1)
	{
		msState.uiLineErrors |= uiErrors;
	}
	if ((msState.sReceive.uiCount >= GetTrigger()) && (GetTrigger() != TL16C550_LAST_TRIGGER))
	{
		msState.bHoldOff = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only if it isn't being driven so already.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::Drive(CTimeline* pcTimeline, ETL16C550Role eRole, bool bHigh)
{
	CLogicPort*	pcPort;

	pcPort = GetGroupPins()->GetPin(eRole, 0);
	if (pcPort->GetWritten() != (bHigh ? PW_High : PW_Low))
	{
		pcPort->WriteBool(pcTimeline, bHigh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything but its data and its clocks, what has changed of it.  The outputs
// that are active low are off while it's looped back.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::DriveOutputs(CTimeline* pcTimeline)
{
	uint8	uiModem;
	bool	bRequest;
	bool	bSendReady;
	bool	bReceiveReady;

	uiModem = IsLooped() ? 0 : msState.uiModemControl;
	bRequest = ((uiModem & TL16C550_MODEM_RTS) != 0) && !(((uiModem & TL16C550_MODEM_AUTO) != 0) && msState.bHoldOff);
	if ((msState.uiFIFOControl & TL16C550_FIFO_MODE_1) != 0)
	{
		bSendReady = msState.sSend.uiCount < TL16C550_FIFO;
		bReceiveReady = (msState.sReceive.uiCount >= GetTrigger()) || IsTimedOut();
	}
	else
	{
		bSendReady = msState.sSend.uiCount == 0;
		bReceiveReady = msState.sReceive.uiCount != 0;
	}

	Drive(pcTimeline, UAR_SerialOut, IsLooped() || IsLineOutHigh());
	Drive(pcTimeline, UAR_RequestToSend, !bRequest);
	Drive(pcTimeline, UAR_DataTerminalReady, (uiModem & TL16C550_MODEM_DTR) == 0);
	Drive(pcTimeline, UAR_Out1, (uiModem & TL16C550_MODEM_OUT1) == 0);
	Drive(pcTimeline, UAR_Out2, (uiModem & TL16C550_MODEM_OUT2) == 0);
	Drive(pcTimeline, UAR_Interrupt, GetInterrupt() != TL16C550_INTERRUPT_NONE);
	Drive(pcTimeline, UAR_TransmitReady, !bSendReady);
	Drive(pcTimeline, UAR_ReceiveReady, !bReceiveReady);
	Drive(pcTimeline, UAR_DriverDisable, !msState.bReading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::WriteOutputs(CTimeline* pcTimeline)
{
	GetGroupPins()->WriteImpedance(pcTimeline, UAR_Data, 0);
	Drive(pcTimeline, UAR_ClockOut, !mcClock.IsHigh());
	Drive(pcTimeline, UAR_BaudOut, IsBaudOutHigh());
	DriveOutputs(pcTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// How each of its read and write pins ends what it does, one of four.
//
//////////////////////////////////////////////////////////////////////////
static void GetTL16C550Strobe(CGroupPins* pcPins, size uiStrobe, SChipInputTake* psEnd)
{
	psEnd->Init(pcPins->GetPin(UAR_Read1 + uiStrobe, 0), (uiStrobe % 2) == 0);
	psEnd->OnlyWhile(pcPins->GetPin(UAR_Select2, 0), false);
	psEnd->OnlyWhile(pcPins->GetPin(UAR_Select0, 0), true);
	psEnd->OnlyWhile(pcPins->GetPin(UAR_Select1, 0), true);
}


//////////////////////////////////////////////////////////////////////////
//
// Its serial and modem lines may change at any time.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::GetChipInputs(CChipInputs* pcInputs)
{
	CGroupPins*		pcPins;
	SChipInputTake	sTake;
	size			i;

	pcPins = GetGroupPins();
	pcInputs->AddControls(pcPins, UAR_AddressStrobe, UAR_Reset);
	pcInputs->AddControls(pcPins, UAR_ClockIn, UAR_ReceiverClock);
	for (i = 0; i < 4; i++)
	{
		GetTL16C550Strobe(pcPins, i, &sTake);
		pcInputs->AddTaken(pcPins, UAR_Address, 0, &sTake);
		if (i >= 2)
		{
			pcInputs->AddTaken(pcPins, UAR_Data, 0, &sTake);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The address's and chip selects' hold after a read or a write, and their setup
// before one, are only needed while the address strobe is low, as boards keep
// it.
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes)
{
	CGroupPins*		pcPins;
	SChipInputTake	sEnd;
	SChipInputTake	sBegin;
	bool			bRead;
	size			i;

	pcPins = GetGroupPins();
	pcInputs->AddClock(pcPins->GetPin(UAR_ClockIn, 0), TL16C550_CLOCK_PULSE, TL16C550_CLOCK_PULSE);
	pcInputs->AddPulse(pcPins->GetPin(UAR_Reset, 0), true, TL16C550_RESET_PULSE);
	pcInputs->AddPulse(pcPins->GetPin(UAR_AddressStrobe, 0), false, TL16C550_STROBE);
	sEnd.Init(pcPins->GetPin(UAR_AddressStrobe, 0), true);
	pcInputs->AddTimes(pcPins, UAR_Address, 0, &sEnd, TL16C550_STROBE_SETUP, 0.0);
	pcInputs->AddTimes(pcPins, UAR_Select2, 0, &sEnd, TL16C550_STROBE_SETUP, 0.0);

	for (i = 0; i < 4; i++)
	{
		bRead = (i < 2);
		GetTL16C550Strobe(pcPins, i, &sEnd);
		pcInputs->AddPulse(&sEnd, TL16C550_PULSE);
		pcInputs->AddTimes(pcPins, UAR_Address, 0, &sEnd, PART_NO_TIME, bRead ? TL16C550_READ_ADDRESS_HOLD : TL16C550_WRITE_HOLD);
		sBegin = sEnd;
		sBegin.bRising = !sEnd.bRising;
		pcInputs->AddTimes(pcPins, UAR_Address, 0, &sBegin, TL16C550_SELECT_SETUP, PART_NO_TIME);
		if (!bRead)
		{
			pcInputs->AddTimes(pcPins, UAR_Data, 0, &sEnd, TL16C550_DATA_SETUP, TL16C550_DATA_HOLD);
		}
		sEnd.uiConditions = 0;
		sBegin.uiConditions = 0;
		pcInputs->AddTime(pcPins->GetPin(UAR_Select2, 0), TV_High, &sEnd, PART_NO_TIME, bRead ? TL16C550_READ_SELECT_HOLD : TL16C550_WRITE_HOLD);
		pcInputs->AddTime(pcPins->GetPin(UAR_Select2, 0), TV_Low, &sBegin, TL16C550_SELECT_SETUP, PART_NO_TIME);
	}
}


#define TL16C550_FIELD(Member, Name, Type)	STATE_XML_FIELD(STL16C550State, Member, Name, Type)

static const SStateXMLField gasTL16C550StateFields[] =
{
	TL16C550_FIELD(uiEnables, "ier", SXFT_Unsigned),
	TL16C550_FIELD(uiFIFOControl, "fcr", SXFT_Unsigned),
	TL16C550_FIELD(uiLineControl, "lcr", SXFT_Unsigned),
	TL16C550_FIELD(uiModemControl, "mcr", SXFT_Unsigned),
	TL16C550_FIELD(uiScratch, "scr", SXFT_Unsigned),
	TL16C550_FIELD(uiDivisor, "divisor", SXFT_Unsigned),
	TL16C550_FIELD(uiLineErrors, "lineErrors", SXFT_Unsigned),
	TL16C550_FIELD(uiModemLines, "modemLines", SXFT_Unsigned),
	TL16C550_FIELD(uiModemChanges, "modemChanges", SXFT_Unsigned),
	TL16C550_FIELD(bTransmitInterrupt, "transmitInterrupt", SXFT_Bool),
	TL16C550_FIELD(sSend.auiBytes, "send", SXFT_Bytes),
	TL16C550_FIELD(sSend.uiFirst, "sendFirst", SXFT_Unsigned),
	TL16C550_FIELD(sSend.uiCount, "sendCount", SXFT_Unsigned),
	TL16C550_FIELD(sReceive.auiBytes, "receive", SXFT_Bytes),
	TL16C550_FIELD(sReceive.auiErrors, "receiveErrors", SXFT_Bytes),
	TL16C550_FIELD(sReceive.uiFirst, "receiveFirst", SXFT_Unsigned),
	TL16C550_FIELD(sReceive.uiCount, "receiveCount", SXFT_Unsigned),
	TL16C550_FIELD(uiBaudCount, "baudCount", SXFT_Unsigned),
	TL16C550_FIELD(uiSendWait, "sendWait", SXFT_Unsigned),
	TL16C550_FIELD(uiSendTicks, "sendTicks", SXFT_Unsigned),
	TL16C550_FIELD(uiSendTick, "sendTick", SXFT_Unsigned),
	TL16C550_FIELD(uiSendFrame, "sendFrame", SXFT_Unsigned),
	TL16C550_FIELD(bReceiving, "receiving", SXFT_Bool),
	TL16C550_FIELD(bLineIdle, "lineIdle", SXFT_Bool),
	TL16C550_FIELD(uiReceiveTick, "receiveTick", SXFT_Unsigned),
	TL16C550_FIELD(uiReceiveFrame, "receiveFrame", SXFT_Unsigned),
	TL16C550_FIELD(uiQuietTicks, "quietTicks", SXFT_Unsigned),
	TL16C550_FIELD(bHoldOff, "holdOff", SXFT_Bool),
	TL16C550_FIELD(uiAddress, "address", SXFT_Unsigned),
	TL16C550_FIELD(bSelected, "selected", SXFT_Bool),
	TL16C550_FIELD(bReading, "reading", SXFT_Bool),
	TL16C550_FIELD(bWriting, "writing", SXFT_Bool),
	TL16C550_FIELD(uiRegister, "register", SXFT_Unsigned),
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTL16C550Chip::SaveXML(CXMLWriter* pcWriter)
{
	SaveStateXMLFields(pcWriter, gasTL16C550StateFields, sizeof(gasTL16C550StateFields) / sizeof(SStateXMLField), &msState);
	mcClock.SaveXML(pcWriter, "clock");
	mcReceiverClock.SaveXML(pcWriter, "receiverClock");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTL16C550Chip::LoadXML(CMarkupTag* pcTag)
{
	bool	bResult;

	bResult = LoadStateXMLFields(pcTag, gasTL16C550StateFields, sizeof(gasTL16C550StateFields) / sizeof(SStateXMLField), &msState);
	msState.sSend.uiFirst %= TL16C550_FIFO;
	msState.sReceive.uiFirst %= TL16C550_FIFO;
	return bResult && (msState.sSend.uiCount <= TL16C550_FIFO) && (msState.sReceive.uiCount <= TL16C550_FIFO) && mcClock.LoadXML(pcTag, "clock") &&
			mcReceiverClock.LoadXML(pcTag, "receiverClock");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTL16C550Chip::GetType(void) { return TL16C550_TYPE; }
const char* CTL16C550Chip::GetStateXMLName(void) const { return "TL16C550State"; }
CGroupPins* CTL16C550Chip::GetGroupPins(void) { return (CGroupPins*)&mpPins; }
STL16C550State* CTL16C550Chip::GetState(void) { return &msState; }

