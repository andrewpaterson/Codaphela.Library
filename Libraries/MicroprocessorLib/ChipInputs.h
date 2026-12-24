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


typedef CArrayTemplate<SChipInput>	CArrayChipInput;


//How a chip uses its inputs (see CIntegratedCircuit::GetInputs): its controls, whose level always matters to it (a clock,
//an enable, a reset), and the inputs it takes in.  An input that is neither only goes through to the outputs, as a gate's.
class CChipInputs
{
protected:
	CArrayLogicPortPtr	mapcControls;
	CArrayChipInput		masTaken;

public:
	void				Init(void);
	void				Kill(void);

	void				AddControl(CLogicPort* pcPort);
	void				AddControls(CGroupPins* pcPins, size uiFirstRole, size uiLastRole);
	void				AddTaken(CLogicPort* pcPort, SChipInputTake* psTake);
	void				AddTaken(CArrayLogicPortPtr* papcPorts, SChipInputTake* psTake);
	void				AddTaken(CGroupPins* pcPins, size uiRole, size uiGroup, SChipInputTake* psTake);

	size				NumControls(void) const;
	CLogicPort*			GetControl(size uiIndex);
	size				NumTaken(void) const;
	SChipInput*			GetTaken(size uiIndex);
};


#endif // __CHIP_INPUTS_H__

