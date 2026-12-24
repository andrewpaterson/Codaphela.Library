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
#ifndef __COUNTER_H__
#define __COUNTER_H__
#include "IntegratedCircuit.h"
#include "CounterPins.h"
#include "ClockEdge.h"


#define COUNTER_TYPE	"Counter"


//Logicim's Counter, like a 74161: the active low reset clears it and the active low load takes the data, both at once
//rather than on the clock; otherwise, with both enables high, a rising clock counts, wrapping to zero after the
//terminal value.  Terminal count is high at the terminal value while enable terminal is high.  The count starts at
//zero and the outputs are driven from it when the chip starts (see CIntegratedCircuit::WriteOutputs), and again
//whenever they change; Logicim's only drives them when they change, so they're undriven until the count first
//changes.  The count and whether terminal count is high are what it remembers; ResetState sets the count as the
//simulation's power-up state says (EPowerUpState): zero, random, or not known (unset), the outputs then at VCC/2 until
//it is reset, loaded or counts.
//
//A counter with bSynchronousLoad is a real 74161's: load takes the data on a rising clock, not at once (reset still
//clears it at once).  With bSynchronousReset too, as a 74163's, reset clears it on a rising clock, before load.
class CCounter : public CIntegratedCircuit
{
CONSTRUCTABLE(CCounter);
protected:
	size		muiBitWidth;
	uint32		muiTerminalValue;
	uint32		muiCount;
	bool		mbTerminal;
	bool		mbUnset;  //Not known since power up.
	bool		mbSynchronousLoad;
	bool		mbSynchronousReset;
	CClockEdge	mcClock;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CCounterPins> pPins, size uiBitWidth, uint32 uiTerminalValue, bool bSynchronousLoad = false, bool bSynchronousReset = false);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline);
	virtual void			WriteOutputs(CTimeline* pcTimeline);
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void			GetChipInputs(CChipInputs* pcInputs);
	virtual void			GetChipTimes(CChipInputs* pcInputs, const SPartTimes* psTimes) override;
	virtual const char*		GetType(void);
	virtual const char*		GetStateXMLName(void) const;
	virtual void			SaveXML(CXMLWriter* pcWriter);
	virtual bool			LoadXML(CMarkupTag* pcTag);
	virtual void			ResetState(void);
			void			AppendCounterValueHex(CChars* psz);
			CCounterPins*	GetCounterPins(void);
			uint32			GetCount(void) const;
			void			SetCount(uint32 uiCount);
			bool			IsTerminal(void) const;
			void			SetTerminal(bool bTerminal);
			bool			IsSynchronousLoad(void) const;
			bool			IsSynchronousReset(void) const;
};


#endif // __COUNTER_H__

