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
#ifndef __TL16C550_CHIP_H__
#define __TL16C550_CHIP_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"


#define TL16C550_TYPE		"TL16C550D"
#define TL16C550_FIFO		16


//The pins of a TL16C550D, in order.
enum ETL16C550Role
{
	UAR_Address,
	UAR_AddressStrobe,
	UAR_Select0,
	UAR_Select1,
	UAR_Select2,
	UAR_Read1,
	UAR_Read2,
	UAR_Write1,
	UAR_Write2,
	UAR_Reset,
	UAR_ClearToSend,
	UAR_DataSetReady,
	UAR_RingIndicator,
	UAR_CarrierDetect,
	UAR_SerialIn,
	UAR_ClockIn,
	UAR_ReceiverClock,
	UAR_Data,
	UAR_ClockOut,
	UAR_BaudOut,
	UAR_SerialOut,
	UAR_RequestToSend,
	UAR_DataTerminalReady,
	UAR_Out1,
	UAR_Out2,
	UAR_Interrupt,
	UAR_TransmitReady,
	UAR_ReceiveReady,
	UAR_DriverDisable,
	UAR_Count,
};


//A TL16C550D's registers.  The divisor latch is at the first two while its access bit is set.
enum ETL16C550Register
{
	UAG_Buffer,
	UAG_InterruptEnables,
	UAG_InterruptIdentity,
	UAG_LineControl,
	UAG_ModemControl,
	UAG_LineStatus,
	UAG_ModemStatus,
	UAG_Scratch,
	UAG_FIFOControl = UAG_InterruptIdentity,
};


//Characters in the order they came.  Received ones have the line status's error bits with them.
struct STL16C550FIFO
{
	uint8	auiBytes[TL16C550_FIFO];
	uint8	auiErrors[TL16C550_FIFO];
	uint8	uiFirst;
	uint8	uiCount;

	void	Empty(void);
	void	Add(uint8 uiByte, uint8 uiErrors);
	uint8	Take(void);
	uint8	GetFirstErrors(void) const;
	bool	HasErrors(void) const;
};


//What a TL16C550D remembers.
struct STL16C550State
{
	uint8			uiEnables;
	uint8			uiFIFOControl;
	uint8			uiLineControl;
	uint8			uiModemControl;
	uint8			uiScratch;
	uint16			uiDivisor;
	uint8			uiLineErrors;		//The line status's, until it's read,
	uint8			uiModemLines;		//the modem status's upper bits as they were last,
	uint8			uiModemChanges;		//and its lower ones, until it's read.
	bool			bTransmitInterrupt;	//The transmitter's buffer has emptied since that was last seen.

	STL16C550FIFO	sSend;
	STL16C550FIFO	sReceive;

	uint32			uiBaudCount;		//Of the clock's cycles, in the one of the baud rate's.
	uint16			uiSendWait;			//The sixteenths of a bit until the next character starts,
	uint16			uiSendTicks;		//and those left of the one being sent, zero for none.
	uint16			uiSendTick;
	uint16			uiSendFrame;		//Its bits, the start bit the lowest.

	bool			bReceiving;
	bool			bLineIdle;			//It has been high since the last character, so may start another.
	uint16			uiReceiveTick;
	uint16			uiReceiveFrame;
	uint16			uiQuietTicks;		//Since a character came or was read.
	bool			bHoldOff;			//The receiver's FIFO is full enough that RTS is off.

	uint8			uiAddress;			//As the address strobe last let them in.
	bool			bSelected;
	bool			bReading;
	bool			bWriting;
	uint8			uiRegister;			//What it's reading or writing.

	void			Reset(void);
};


//A TL16C550D asynchronous communications element: a UART with sixteen character FIFOs, on a bus of "A0" to "A2" and "D0" to
//"D7", with its divisor latch, modem lines, automatic flow control and loop back.
//
//"XIN" is its clock, and "BAUDOUT" that divided by its divisor, sixteen cycles a bit, which the transmitter runs from.
//The receiver runs from "RCLK", which boards join to BAUDOUT.  Each level of "SIN" is taken in the middle of its bit.  Its
//crystal oscillator isn't simulated: "XOUT" is only XIN inverted.
//
//While active low "ADS" is low the address and the chip selects go through.  Selected, it drives the data while "RD1" is low or
//"RD2" high, and takes a write as "WR1" rises or "WR2" falls.  What a read clears it clears as that ends.  Its times are its
//datasheet's.  Its pins are a CGroupPins of GetRoles' roles.
class CTL16C550Chip : public CIntegratedCircuit
{
CONSTRUCTABLE(CTL16C550Chip);
protected:
	STL16C550State	msState;
	CClockEdge		mcClock;
	CClockEdge		mcReceiverClock;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			STL16C550State*	GetState(void);

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			void			BusChanged(CTimeline* pcTimeline);
			void			DriveData(CTimeline* pcTimeline, bool bReading);
			uint8			ReadRegister(uint8 uiRegister);
			void			EndRead(uint8 uiRegister);
			void			WriteRegister(uint8 uiRegister, uint8 uiValue);
			void			WriteFIFOControl(uint8 uiValue);
			void			WriteEnables(uint8 uiValue);

			void			ClockChanged(CTimeline* pcTimeline, bool bHigh);
			bool			IsBaudOutHigh(void);
			void			SendTick(CTimeline* pcTimeline);
			void			StartSending(void);
			bool			IsLineOutHigh(void) const;
			void			ReceiveTick(CTimeline* pcTimeline);
			void			EndReceive(bool bStopHigh);
			void			AddReceived(uint8 uiByte, uint8 uiErrors);
			void			ReceivedTaken(void);

			uint8			GetInterrupt(void);
			uint8			GetLineStatus(void) const;
			void			ReadModemLines(CTimeline* pcTimeline);
			uint8			GetDepth(void) const;
			uint8			GetTrigger(void) const;
			size			GetFrameBits(void) const;
			uint16			GetFrameTicks(void) const;
			uint8			GetDataMask(void) const;
			bool			GetParity(uint8 uiByte) const;
			bool			IsTimedOut(void) const;
			bool			IsLooped(void) const;
			bool			AreFIFOsOn(void) const;

			void			Drive(CTimeline* pcTimeline, ETL16C550Role eRole, bool bHigh);
			void			DriveOutputs(CTimeline* pcTimeline);
};


#endif // __TL16C550_CHIP_H__

