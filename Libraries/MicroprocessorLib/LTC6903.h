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
#ifndef __LTC6903_H__
#define __LTC6903_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"


#define LTC6903_TYPE	"LTC6903"


//The pins of an LTC6903, in order.
enum ELTC6903Role
{
	LTCR_SerialData,
	LTCR_SerialClock,
	LTCR_SerialEnable,
	LTCR_OutputEnable,
	LTCR_Clock,
	LTCR_ClockInverse,
	LTCR_Count,
};


//An LTC6903, an oscillator whose frequency, 1kHz to 68MHz, is set over its serial pins: "SDI", "SCK" and active low
//"SEN" in, "OE" in, and "CLK" and "CLKB", its opposite, out.
//
//While SEN is low each rising edge of SCK takes a bit from SDI, the register's highest first, and every eighth puts
//those eight in the register: the first eight in its high byte, the next in its low, and no more until SEN has been
//high.  The register is OCT (4 bits), DAC (10) and CNF (2) from its top.  The frequency is 2^OCT * 2078Hz /
//(2 - DAC / 1024).  CNF is which outputs run, both, only CLKB, only CLK, or neither with the oscillator stopped.  An
//output that isn't running is low, as both are while OE isn't high.  The register is zero from power up: both outputs at
//1.039kHz.
//
//A new frequency starts at once with a new half cycle, where a real one takes up to 100us to settle.  The register, what
//has been shifted in and the oscillator's level are what it remembers.  Its pins are a CGroupPins of GetRoles' roles.
class CLTC6903 : public CIntegratedCircuit
{
CONSTRUCTABLE(CLTC6903);
protected:
	uint32		muiRegister;
	uint32		muiShift;
	uint32		muiShifted;  //Bits since SEN went low.
	bool		mbHigh;
	CClockEdge	mcSerialClock;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			WriteOutputs(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual void			ExecuteTick(CTimeline* pcTimeline) override;
	virtual void			GetChipInputs(CChipInputs* pcInputs) override;
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void) override;
	virtual const char*		GetStateXMLName(void) const override;
	virtual void			SaveXML(CXMLWriter* pcWriter) override;
	virtual bool			LoadXML(CMarkupTag* pcTag) override;
	virtual void			ResetState(void) override;

			CGroupPins*		GetGroupPins(void);
			uint32			GetRegister(void) const;
			float64			GetFrequency(void) const;
			bool			IsRunning(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			void			ShiftIn(CTimeline* pcTimeline);
			void			SetRegister(CTimeline* pcTimeline, uint32 uiRegister);
			void			ScheduleHalfCycle(CTimeline* pcTimeline);
};


#endif // __LTC6903_H__

