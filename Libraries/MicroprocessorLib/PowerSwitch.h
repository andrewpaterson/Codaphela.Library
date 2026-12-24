#ifndef __POWER_SWITCH_H__
#define __POWER_SWITCH_H__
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
#include "PowerSwitchPins.h"


#define POWER_SWITCH_TYPE		"Power Switch"
#define POWER_SWITCH_THRESHOLD	2.7f
#define POWER_SWITCH_TIME		80000  //Nanoseconds, a BV1LB150FJ's most to turn on or off.


//A low side switch, a BV1LB150FJ: a transistor that joins its drain to its source, usually ground, while its input is high.
//It has no supply, and an input that nothing drives is held low by its own pull-down.  Its input is high from the most its
//threshold can be, 2.7V, and it turns on or off its switching time after the input has changed, or not at all if the input
//has changed back by then.
class CPowerSwitch : public CIntegratedCircuit
{
CONSTRUCTABLE(CPowerSwitch);
protected:
	int64	miSwitchTime;
	bool	mbOn;

public:
			void				Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CPowerSwitchPins> pPins);
			void				Class(void) override;

	virtual void				ResetState(void);
	virtual void				SimulationStarted(CTimeline* pcTimeline);
	virtual void				InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void				ExecuteTick(CTimeline* pcTimeline);
	virtual bool				NeedsPower(void) const;
	virtual bool				IsSwitch(void) const;
	virtual const char*			GetType(void);
	virtual const char*			GetStateXMLName(void) const;
	virtual void				SaveXML(CXMLWriter* pcWriter);
	virtual bool				LoadXML(CMarkupTag* pcTag);

			bool				IsOn(void) const;
			CPowerSwitchPins*	GetPowerSwitchPins(void);

protected:
			void				Join(void);
			bool				IsInputHigh(void);
};

#endif // __POWER_SWITCH_H__

