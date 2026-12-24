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
#ifndef __BUS_TRANSCEIVER_H__
#define __BUS_TRANSCEIVER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define BUS_TRANSCEIVER_TYPE		"Bus Transceiver"


//The pins of a bus transceiver, in order.
enum EBusTransceiverRole
{
	BTR_A,
	BTR_B,
	BTR_Direction,
	BTR_OutputEnable,
};


//Groups of three state transceivers between two buses, as a 74LVC245 (one group of eight) and a 74ALVC164245 (two) are:
//"A0" up and "B0" up both ways, "DIR" and the active low "OE".  While output enable is low, a high direction drives
//each B bit from its A bit and a low one each A bit from its B bit; the other side doesn't drive, nor do both sides
//otherwise (an undriven enable or direction isn't asserted).  One without an output enable, a 74LVC2T45, always drives
//one side.  An undriven bit stops the bit it drives driving.  Its pins are a CGroupPins of GetRoles' roles.
//
//One that translates between two supplies, a 74LVC4245, has its B side powered from its second VCC
//(CGroupPins::UseSecondVcc); its A side and its controls are powered from its first.
class CBusTransceiver : public CIntegratedCircuit
{
CONSTRUCTABLE(CBusTransceiver);
public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);

	virtual void			SimulationStarted(CTimeline* pcTimeline);
	virtual void			WriteOutputs(CTimeline* pcTimeline);
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void			GetChipInputs(CChipInputs* pcInputs);
	virtual const char*		GetType(void);

			CGroupPins*		GetGroupPins(void);

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits, bool bOutputEnable = true);

protected:
			bool			IsEnabled(CTimeline* pcTimeline, size uiGroup);
			void			WriteGroupOutputs(CTimeline* pcTimeline, size uiGroup);
			void			Drive(CTimeline* pcTimeline, size uiFrom, size uiTo, size uiGroup, size uiBit);
};


#endif // __BUS_TRANSCEIVER_H__

