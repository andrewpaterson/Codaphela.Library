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
#ifndef __W65C22_CHIP_H__
#define __W65C22_CHIP_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"


#define W65C22_TYPE		"W65C22S"


//The pins of a W65C22S, in order.
enum EW65C22Role
{
	VIR_Clock,
	VIR_Reset,
	VIR_Select,
	VIR_SelectInverse,
	VIR_ReadWrite,
	VIR_Register,
	VIR_ControlA1,
	VIR_ControlA2,
	VIR_ControlB1,
	VIR_ControlB2,
	VIR_PortA,
	VIR_PortB,
	VIR_Data,
	VIR_Interrupt,
	VIR_Count,
};


//A W65C22S's registers.
enum EW65C22Register
{
	VIG_ORB,
	VIG_ORA,
	VIG_DDRB,
	VIG_DDRA,
	VIG_T1CounterLow,
	VIG_T1CounterHigh,
	VIG_T1LatchLow,
	VIG_T1LatchHigh,
	VIG_T2CounterLow,
	VIG_T2CounterHigh,
	VIG_Shift,
	VIG_AuxiliaryControl,
	VIG_PeripheralControl,
	VIG_InterruptFlags,
	VIG_InterruptEnables,
	VIG_ORANoHandshake,
	VIG_Count,
};


//The lines whose edges it sees.
enum EW65C22Line
{
	VIL_ControlA1,
	VIL_ControlA2,
	VIL_ControlB1,
	VIL_ControlB2,
	VIL_Clock,
	VIL_Count,
};


//What a W65C22S remembers.
struct SW65C22State
{
	uint8	uiORA;
	uint8	uiORB;
	uint8	uiDDRA;
	uint8	uiDDRB;
	uint8	uiLatchedA;		//Port A as CA1 latched it,
	uint8	uiLatchedB;		//and port B as CB1 did.
	uint8	uiHeldA;		//The levels their pins, which hold them, were last at.
	uint8	uiHeldB;
	uint8	uiAuxiliary;
	uint8	uiPeripheral;
	uint8	uiFlags;
	uint8	uiEnables;

	uint16	uiT1Latch;
	uint16	uiT1Counter;
	bool	bT1Load;		//The latch goes into the counter on the next cycle.
	bool	bT1Armed;		//One shot, it hasn't timed out since it was written.
	bool	bT1Due;			//It timed out as this cycle began, which shows as PHI2 rises.
	bool	bT1Output;		//PB7, when it's T1's.

	uint8	uiT2LatchLow;
	uint16	uiT2Counter;
	bool	bT2Armed;
	bool	bT2Due;
	bool	bPulseLevel;	//PB6 as the last cycle saw it.

	uint8	uiShift;
	uint8	uiShiftBits;	//Since it was read or written.
	bool	bShifting;		//Its own clock is running.
	uint16	uiShiftCycles;	//To that clock's next edge.
	bool	bShiftClock;
	bool	bShiftData;		//The last bit shifted out.

	bool	bCA2High;		//As a handshake or a pulse leaves it.
	bool	bCB2High;
	bool	bCA2Pulse;		//Its pulse is under way.
	bool	bCB2Pulse;

	bool	bReading;		//What this cycle, as PHI2 rose, is for.
	bool	bWriting;
	uint8	uiRegister;

	void	Reset(void);
};


//A W65C22S versatile interface adapter: two 8 bit ports, "PA" and "PB", with their control lines "CA1", "CA2", "CB1" and "CB2",
//two timers and a shift register, on a 65C02's bus.
//
//As "PHI2" rises "CS1" high and "CS2B" low select it, and "RS0" to "RS3" and "RWB" are taken.  A read drives "D0" to "D7" until
//PHI2 falls; a write is taken as it falls, and a read's effects on the flags and the handshakes happen then.  "IRQB" always
//drives, low while a flag that's enabled is set.
//
//A timer written with N counts from N the cycle after, and N + 1.5 cycles after the write its flag is set.  Continuous, T1
//then loads its latch again, a time out each N + 2 cycles.  The shift register's own clock, on CB1, changes each cycle or each
//N + 2 cycles, N being T2's low latch.  "RESB" low clears its registers, but for the timers and the shift register.
//
//Its ports' and control lines' pins hold the level they were last driven to.  Its times are its datasheet's at the supply it
//has.  Its pins are a CGroupPins of GetRoles' roles.
class CW65C22Chip : public CIntegratedCircuit
{
CONSTRUCTABLE(CW65C22Chip);
protected:
	SW65C22State	msState;
	CClockEdge		macLines[VIL_Count];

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
			SW65C22State*	GetState(void);

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			bool			IsInReset(CTimeline* pcTimeline);
			void			ReadPorts(CTimeline* pcTimeline);
			bool			TakeLine(CTimeline* pcTimeline, CLogicPort* pcPort, EW65C22Line eLine, bool* pbHigh);

			void			BeginCycle(CTimeline* pcTimeline);
			void			EndCycle(CTimeline* pcTimeline);
			uint8			ReadRegister(uint8 uiRegister);
			void			EndRead(uint8 uiRegister);
			void			WriteRegister(uint8 uiRegister, uint8 uiValue);
			void			WriteAuxiliary(uint8 uiValue);
			void			AccessPortA(void);
			void			AccessPortB(bool bWrite);
			void			CountT1(void);
			void			CountT2(void);

			void			ControlA1Changed(bool bHigh);
			void			ControlB1Changed(bool bHigh);

			void			StartShift(void);
			uint16			GetShiftCycles(void) const;
			void			CountShift(CTimeline* pcTimeline);
			void			ShiftOut(void);
			void			ShiftIn(CTimeline* pcTimeline);
			void			ShiftedBit(void);

			uint8			GetCA2Mode(void) const;
			uint8			GetCB2Mode(void) const;
			uint8			GetShiftMode(void) const;
			bool			IsShiftClockOut(void) const;
			bool			IsT1Output(void) const;
			bool			IsInterrupting(void) const;

			void			SetPortDelays(CTimeline* pcTimeline);
			void			Drive(CTimeline* pcTimeline, CLogicPort* pcPort, bool bDrive, bool bHigh);
			void			DriveOutputs(CTimeline* pcTimeline);
};


#endif // __W65C22_CHIP_H__

