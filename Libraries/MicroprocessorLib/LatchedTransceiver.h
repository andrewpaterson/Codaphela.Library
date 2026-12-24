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
#ifndef __LATCHED_TRANSCEIVER_H__
#define __LATCHED_TRANSCEIVER_H__
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define LATCHED_TRANSCEIVER_TYPE	"Latched Transceiver"


//The pins of a latched transceiver, in order.
enum ELatchedTransceiverRole
{
	LTR_A,
	LTR_B,
	LTR_ChipEnable,				//"CEAB", "CEBA": a role for each way, A to B first.
	LTR_LatchEnable = LTR_ChipEnable + 2,
	LTR_OutputEnable = LTR_LatchEnable + 2,
	LTR_NumRoles = LTR_OutputEnable + 2,
};


//The ways data goes through a latched transceiver.
enum ELatchedTransceiverWay
{
	LTW_AToB,
	LTW_BToA,
	LTW_NumWays,
};


//Two latches back to back between two buses, as a 74LVC543 is: "A0" up and "B0" up both ways, and for each way its own
//active low chip, latch and output enables ("CEAB", "LEAB" and "OEAB" from A to B, "CEBA", "LEBA" and "OEBA" from B to
//A).  While a way's chip and latch enables are low its latch follows its side's bits, and it holds them when either
//goes high; while its chip and output enables are low the other side is driven with what's held, and otherwise isn't
//driven by it (an undriven enable isn't asserted).  A bit that isn't high or low isn't taken.  What each latch holds is
//what it remembers, from the simulation's power-up state (EPowerUpState), its outputs at VCC/2 while it isn't known.
//Its pins are a CGroupPins of GetRoles' roles, one group.
class CLatchedTransceiver : public CIntegratedCircuit
{
CONSTRUCTABLE(CLatchedTransceiver);
protected:
	uint32	mauiValues[LTW_NumWays];
	bool	mabUnset[LTW_NumWays];  //Not known since power up.

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins);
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

			CGroupPins*		GetGroupPins(void);
			uint32			GetValue(ELatchedTransceiverWay eWay) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits);

protected:
			bool			IsAsserted(CTimeline* pcTimeline, size uiEnable, size uiWay);
			void			TakeData(CTimeline* pcTimeline, size uiWay);
			void			WriteWay(CTimeline* pcTimeline, size uiWay);
};


#endif // __LATCHED_TRANSCEIVER_H__

