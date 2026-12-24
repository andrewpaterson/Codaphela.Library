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
#ifndef __RIPPLE_COUNTER_H__
#define __RIPPLE_COUNTER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"
#include "KnownBits.h"


#define RIPPLE_COUNTER_TYPE			"Ripple Counter"
#define RIPPLE_COUNTER_MAX_BITS		24
#define RIPPLE_COUNTER_STAGE_TIME	8.0  //Nanoseconds from a bit falling to the next one changing: a 74HCT4040's at 5V.


//The pins of a ripple counter, in order.
enum ERippleCounterRole
{
	RCR_Clock,
	RCR_Reset,
	RCR_Output,
	RCR_Count,
};


//A counter whose bits clock each other, as a 74HCT4040: "CP" falling changes "Q0", and each output falling changes the next
//a little later (RIPPLE_COUNTER_STAGE_TIME).  So the count passes through others on its way: from 7, 6, 4 and 0 and then 8,
//and a gate that decodes it sees them.  "MR" high clears it at once, and holds it.
//
//The count and which bits are about to change are what it remembers.  Unknown at power up (EPowerUpState) it stays so
//until it is cleared.  Its pins are a CGroupPins of GetRoles' roles.
class CRippleCounter : public CIntegratedCircuit
{
CONSTRUCTABLE(CRippleCounter);
protected:
	SKnownBits	msCount;
	CClockEdge	mcClock;
	int64		maiChangeTimes[RIPPLE_COUNTER_MAX_BITS];  //When each bit changes, or -1.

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
			uint32			GetCount(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits);

protected:
			void			ClearChanges(void);
			void			ChangeBit(CTimeline* pcTimeline, size uiBit);
};


#endif // __RIPPLE_COUNTER_H__

