#ifndef __SWITCH_DEBOUNCER_H__
#define __SWITCH_DEBOUNCER_H__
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
#include "IntegratedCircuit.h"
#include "SwitchDebouncerPins.h"


#define SWITCH_DEBOUNCER_TYPE				"Switch Debouncer"
#define SWITCH_DEBOUNCER_TIME				50000000  //Nanoseconds: 50ms, a MAX6816's typical.
#define SWITCH_DEBOUNCER_LOCKOUT_VOLTAGE	1.9f


//A switch debouncer, a MAX6816: its output is its input once that has been the same for the debounce time.  A change
//undone before then never reaches it.  While its VCC is under its lockout voltage the output follows the input at once, so
//it comes up as the switch is.  The debounce time can be set shorter than the datasheet's, as a reset supervisor's reset
//time can (CResetSupervisor).  What it puts out is what it remembers.
class CSwitchDebouncer : public CIntegratedCircuit
{
CONSTRUCTABLE(CSwitchDebouncer);
protected:
	int64	miDebounceTime;
	bool	mbOut;

public:
			void					Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CSwitchDebouncerPins> pPins);
			void					Class(void) override;

	virtual void					ResetState(void);
	virtual void					SimulationStarted(CTimeline* pcTimeline);
	virtual void					WriteOutputs(CTimeline* pcTimeline);
	virtual void					VccChanged(CTimeline* pcTimeline, float32 fOldVcc);
	virtual void					InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void					ExecuteTick(CTimeline* pcTimeline);
	virtual const char*				GetType(void);
	virtual const char*				GetStateXMLName(void) const;
	virtual void					SaveXML(CXMLWriter* pcWriter);
	virtual bool					LoadXML(CMarkupTag* pcTag);

			void					SetDebounceTime(int64 iDebounceTime);
			int64					GetDebounceTime(void) const;
			CSwitchDebouncerPins*	GetSwitchDebouncerPins(void);

protected:
			void					Follow(CTimeline* pcTimeline);
};

#endif // __SWITCH_DEBOUNCER_H__

