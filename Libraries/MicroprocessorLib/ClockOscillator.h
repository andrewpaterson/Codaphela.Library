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
#ifndef __CLOCK_OSCILLATOR_H__
#define __CLOCK_OSCILLATOR_H__
#include "IntegratedCircuit.h"
#include "ClockOscillatorPins.h"


#define CLOCK_OSCILLATOR_TYPE	"Clock"


//The frequencies one can have, in hertz.
#define CLOCK_OSCILLATOR_MIN_FREQUENCY	1.0
#define CLOCK_OSCILLATOR_MAX_FREQUENCY	999000000000.0


//Logicim's ClockOscillator: while powered its output toggles every half cycle, starting low, so the first tick, the
//initialisation time after the simulation starts, drives it high.  The initialisation time is half a cycle unless
//given.  A full tick is counted each time the output goes high.  Its power coming starts it from the beginning, as
//any chip, and its power going stops it (CIntegratedCircuit::PowerChanged).  The output's level and the count of full ticks are what it remembers; they're set
//back by ResetState.
//
//One with an enable pin (see CClockOscillatorPins) doesn't drive its outputs while the pin is low.  It ticks on, and
//drives the level it has got to when the pin goes high again.  An enable nothing drives is high, as an oscillator
//pulls it up inside.
class CClockOscillator : public CIntegratedCircuit
{
CONSTRUCTABLE(CClockOscillator);
protected:
	int64	miHalfCycleTime;
	int64	miInitialisationTime;
	int64	miFullTicks;
	bool	mbHigh;

public:
			void					Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CClockOscillatorPins> pPins, float32 fFrequency);
			void					Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CClockOscillatorPins> pPins, float32 fFrequency, int64 iInitialisationTime);
			void					Class(void) override;

	virtual void					SimulationStarted(CTimeline* pcTimeline);
	virtual void					InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void					ExecuteTick(CTimeline* pcTimeline);
	virtual const char*				GetType(void);
	virtual const char*				GetStateXMLName(void) const;
	virtual void					SaveXML(CXMLWriter* pcWriter);
	virtual bool					LoadXML(CMarkupTag* pcTag);
	virtual void					ResetState(void);

			float32					GetInternalVoltage(int64 iTime);
			int64					GetFullTicks(void) const;
			void					SetFullTicks(int64 iFullTicks);
			bool					IsHigh(void) const;
			void					SetHigh(bool bHigh);
			void					SetFrequency(float32 fFrequency);
			int64					GetHalfCycleTime(void) const;
			CClockOscillatorPins*	GetClockOscillatorPins(void);

protected:
			void					CreateTickEvent(CTimeline* pcTimeline, int64 iDelay);
			bool					IsEnabled(CTimeline* pcTimeline);
			void					WriteLevel(CTimeline* pcTimeline);
};


#endif // __CLOCK_OSCILLATOR_H__

