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
#ifndef __UP_DOWN_COUNTER_H__
#define __UP_DOWN_COUNTER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"
#include "ClockEdge.h"
#include "KnownBits.h"


#define UP_DOWN_COUNTER_TYPE	"Up Down Counter"


//The pins of an up and down counter, in order.
enum EUpDownCounterRole
{
	UDR_Data,
	UDR_UpClock,
	UDR_DownClock,
	UDR_Reset,
	UDR_Load,
	UDR_Output,
	UDR_Carry,
	UDR_Borrow,
	UDR_Count,
};


//A counter with a clock for each direction, as a 74HCT193: "CPU" rising counts up and "CPD" rising counts down, each only
//while the other is high.  "MR" high clears it, and otherwise "PL" low sets it to its data "D0" up, both at once and for as
//long as they last.  Its outputs "Q0" up always drive.  Active low "TCU" is low while it's at its greatest and CPU is low,
//and "TCD" while it's at zero and CPD is low, so that they are the clocks of a counter of the bits above.
//
//The count is what it remembers.  Unknown at power up (EPowerUpState) it stays so however it's clocked, until it is
//cleared or loaded.  Its pins are a CGroupPins of GetRoles' roles.
class CUpDownCounter : public CIntegratedCircuit
{
CONSTRUCTABLE(CUpDownCounter);
protected:
	SKnownBits	msCount;
	SKnownBits	msTerminal;  //What TCU and TCD are driven to.
	CClockEdge	mcUp;
	CClockEdge	mcDown;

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
			uint32			GetCount(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits);

protected:
			uint32			GetMask(void);
			void			ReadCount(CTimeline* pcTimeline, bool bUp, bool bDown, SKnownBits* psCount);
			void			ReadTerminal(CTimeline* pcTimeline, SKnownBits* psTerminal);
};


#endif // __UP_DOWN_COUNTER_H__

