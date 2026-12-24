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
#ifndef __LINE_TRANSCEIVER_H__
#define __LINE_TRANSCEIVER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define LINE_TRANSCEIVER_TYPE	"RS-232 Transceiver"


//The pins of a MAX232E, in order.
enum ELineTransceiverRole
{
	LTR_DriverIn,
	LTR_ReceiverIn,
	LTR_DriverOut,
	LTR_ReceiverOut,
	LTR_Count,
};


//A MAX232E: two drivers, logic in ("1TIN", "2TIN") and RS-232 out ("1TOUT", "2TOUT"), and two receivers, RS-232 in ("1RIN",
//"2RIN") and logic out ("1ROUT", "2ROUT").  All four invert: a line at -7V is a 1 and at 7V a 0.
//
//Its receivers take any line above 1.7V as a 0 and below 1.2V as a 1, the datasheet's typical thresholds, and their 5k to
//ground makes an open line a 1.  A driver's line takes about 1.4us from one level to the other.  The charge pumps that make
//its two voltages, and their capacitors, aren't simulated.  Its pins are a CGroupPins of GetRoles' roles, a group for each
//driver and receiver.
class CLineTransceiver : public CIntegratedCircuit
{
CONSTRUCTABLE(CLineTransceiver);
public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
			void			Class(void) override;

	virtual void			SimulationStarted(CTimeline* pcTimeline) override;
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort) override;
	virtual const char*		GetType(void) override;

			CGroupPins*		GetGroupPins(void);

	static	size			GetRoles(SGroupPinRole* asRoles);
};


#endif // __LINE_TRANSCEIVER_H__

