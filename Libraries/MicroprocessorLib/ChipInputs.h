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
#ifndef __CHIP_INPUTS_H__
#define __CHIP_INPUTS_H__
#include "LogicPort.h"


#define CHIP_INPUT_CONDITIONS	3


class CGroupPins;
class CLogicPortBus;


//When a chip takes an input in: as its clock goes one way, and only while other pins are at a level, as a counter takes its
//data as the clock rises while its load is low.
struct SChipInputTake
{
	CLogicPort*		pcClock;
	bool			bRising;
	size			uiConditions;
	CLogicPort*		apcConditions[CHIP_INPUT_CONDITIONS];
	bool			abHigh[CHIP_INPUT_CONDITIONS];

	void	Init(CLogicPort* pcTheClock, bool bTheRising);
	void	OnlyWhile(CLogicPort* pcPort, bool bHigh);
};


//An input a chip takes in, and when.
struct SChipInput
{
	CLogicPort*		pcPort;
	SChipInputTake	sTake;
};


//How close to its clock an input may change: no less than iSetup before it's taken in, nor than iHold after.  A steady one
//mayn't change for as long as the clock has been at its other level with the conditions met either, as an SRAM's address
//while it's written.
struct SChipInputTime
{
	CLogicPort*		pcPort;
	ETraceValue		eTo;  //The level it changes to, TV_Undriven for either.
	SChipInputTake	sTake;
	int64			iSetup;  //-1 if it isn't known,
	int64			iHold;  //and so is this.
	bool			bSteady;
};


//The least time a chip needs a pulse to last.  It ends as the clock goes sEnd's way, and began once the clock was at its other
//level with the conditions met.
struct SChipPulse
{
	SChipInputTake	sEnd;
	CLogicPort*		pcWhileLow;  //It needs that only while this is low as well, NULL for always.
	int64			iLeast;
};


typedef CArrayTemplate<SChipInput>		CArrayChipInput;
typedef CArrayTemplate<SChipInputTime>	CArrayChipInputTime;
typedef CArrayTemplate<SChipPulse>		CArrayChipPulse;


//How a chip uses its inputs (see CIntegratedCircuit::GetChipInputs): its controls, whose level always matters to it (a clock,
//an enable, a reset), and the inputs it takes in.  An input that is neither only goes through to the outputs, as a gate's.
//How long they must be there for is told of apart (see CIntegratedCircuit::GetChipTimes), in nanoseconds, below zero for a
//time that isn't known.
class CChipInputs
{
protected:
	CArrayLogicPortPtr	mapcControls;
	CArrayChipInput		masTaken;
	CArrayChipInputTime	masTimes;
	CArrayChipPulse		masPulses;

public:
	void				Init(void);
	void				Kill(void);

	void				AddControl(CLogicPort* pcPort);
	void				AddControls(CGroupPins* pcPins, size uiFirstRole, size uiLastRole);
	void				AddTaken(CLogicPort* pcPort, SChipInputTake* psTake);
	void				AddTaken(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake);
	void				AddTaken(CLogicPortBus* pcBus, SChipInputTake* psTake);
	//noinspection DataClump: how every CGroupPins' pins are named, by GetPin too.
	void				AddTaken(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake);

	SChipInputTime*		AddTime(CLogicPort* pcPort, ETraceValue eTo, SChipInputTake* psTake, float64 fSetup, float64 fHold);
	void				AddTimes(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake, float64 fSetup, float64 fHold);
	void				AddTimes(CLogicPortBus* pcBus, SChipInputTake* psTake, float64 fSetup, float64 fHold);
	void				AddTimes(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake, float64 fSetup, float64 fHold);
	void				AddSteady(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake, float64 fSetup, float64 fHold);
	void				AddPulse(CLogicPort* pcPort, bool bHigh, float64 fLeast);
	void				AddClock(CLogicPort* pcPort, float64 fHigh, float64 fLow);
	void				AddReset(CLogicPort* pcPort, bool bActive, SChipInputTake* psTake, float64 fPulse, float64 fRecovery);
	void				AddPulse(SChipInputTake* psEnd, float64 fLeast, CLogicPort* pcWhileLow = NULL);

	size				NumControls(void) const;
	CLogicPort*			GetControl(size uiIndex);
	size				NumTaken(void) const;
	SChipInput*			GetTaken(size uiIndex);
	size				NumTimes(void) const;
	SChipInputTime*		GetTime(size uiIndex);
	size				NumPulses(void) const;
	SChipPulse*			GetPulse(size uiIndex);
};


#endif // __CHIP_INPUTS_H__

