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
#ifndef __PROGRAMMABLE_LOGIC_H__
#define __PROGRAMMABLE_LOGIC_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "KnownBits.h"
#include "ClockEdge.h"


#define PROGRAMMABLE_LOGIC_TYPE		"16V8"
#define PROGRAMMABLE_LOGIC_FUSES	2194
#define PROGRAMMABLE_LOGIC_CELLS	8
#define PROGRAMMABLE_LOGIC_TERMS	8  //Of each cell.


class CJedecFile;


//The pins of a 16V8, in order.
enum EProgrammableLogicRole
{
	PLR_Input,
	PLR_Cell,
	PLR_Count,
};


//What a 16V8's cells are, which two of its fuses choose for them all.
enum EProgrammableLogicMode
{
	PLM_Simple,		//Outputs that always drive, or inputs.
	PLM_Complex,	//Outputs with an enable term each.
	PLM_Registered,	//Registers on a clock with an enable pin, or outputs with an enable term each.
};


//A 16V8, an ATF16V8BQL-15: eight cells, each the or of up to eight products of the inputs and of the cells' own pins, inverted
//or not, and then a register or not, as its fuses say.  Its inputs are "IN0" to "IN9", pins 1 to 9 and 11, and its cells "IO0"
//to "IO7", pins 12 to 19.  With registers IN0 is their clock and active low IN9 their outputs' enable.
//
//Its fuses are a JEDEC file's (SetProgram).  With none it drives nothing.  A product of an input that isn't known isn't known
//either unless another input makes it low, and a cell that isn't known is driven so.  Its registers are low as its power comes,
//so their pins are high.  They, its clock's level and what it drives are what it remembers.  Its pins are a CGroupPins of
//GetRoles' roles.
class CProgrammableLogic : public CIntegratedCircuit
{
CONSTRUCTABLE(CProgrammableLogic);
protected:
	bool					mbProgrammed;
	EProgrammableLogicMode	meMode;
	uint32					mauiTerms[PROGRAMMABLE_LOGIC_CELLS * PROGRAMMABLE_LOGIC_TERMS];  //The literals each is the product of.
	uint64					muiUsedTerms;
	uint8					muiHighCells;  //Those that aren't inverted.  A cell's bit here is its fuses' order, 0 for pin 19.
	uint8					muiFreeCells;  //Those with no register (registered), or that only read (simple).

	SKnownBits				msRegisters;  //By their pin's bit, as are the outputs and what drives.
	SKnownBits				msOutputs;
	uint32					muiDriven;
	CClockEdge				mcClock;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;
			bool			SetProgram(CJedecFile* pcProgram);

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
			bool			IsProgrammed(void) const;
			EProgrammableLogicMode	GetMode(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles);

protected:
			bool			IsRegistered(size uiCell) const;
			bool			HasEnableTerm(size uiCell) const;
			void			ReadLiterals(CTimeline* pcTimeline, SKnownBits* psLiterals);
			void			ReadTerm(size uiTerm, const SKnownBits* psLiterals, SKnownBits* psBit) const;
			void			ReadCell(size uiCell, const SKnownBits* psLiterals, SKnownBits* psBit) const;
			void			ReadEnable(CTimeline* pcTimeline, size uiCell, const SKnownBits* psLiterals, SKnownBits* psBit);
			void			Clock(CTimeline* pcTimeline);
			void			ReadOutputs(CTimeline* pcTimeline, SKnownBits* psOutputs, uint32* puiDriven);
			void			Drive(CTimeline* pcTimeline, uint32 uiWhich, float64 fDelay);
			void			Update(CTimeline* pcTimeline, bool bClocked);
};


#endif // __PROGRAMMABLE_LOGIC_H__

