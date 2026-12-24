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
#ifndef __BUS_SWITCH_H__
#define __BUS_SWITCH_H__
#include "BaseLib/ArrayTemplate.h"
#include "IntegratedCircuit.h"
#include "GroupPins.h"


#define BUS_SWITCH_TYPE				"Bus Switch"
#define BUS_SWITCH_MAX_SELECT_BITS	4
#define BUS_SWITCH_OFF				-1


//The pins of a bus switch, in order.  Without an enable the select is in its place.
enum EBusSwitchRole
{
	BSR_A,
	BSR_B,
	BSR_Enable,
	BSR_Select,
};


//Which of its A pins each of a group's B pins is joined to, or is about to be.
struct SBusSwitchGroup
{
	int64	iOn;  //A select's value, 0 with no select, or BUS_SWITCH_OFF.
	int64	iNext;
	int64	iNextTime;
};


typedef CArrayTemplate<SBusSwitchGroup>	CArrayBusSwitchGroup;


//Groups of switches, field effect transistors, that join their pins' traces while they are on: what drives either side
//drives the other (CPort::Join), and there is no direction and no delay between them (a real one's is the 0.25ns its
//resistance takes to charge what it drives).  Without a select each group joins its "A0" up to its "B0" up, as a
//74CBT3244; with one, a multiplexer, it joins its one "Y" to the "I" its select chooses, as a 74CBT3257 (four groups of
//two) and a PI3B3251 (one of eight).  A group's enable is active low or high (bHighEnables, an LSF0204's), and one shared
//by every group is a shared role.  A group whose enable or select nothing drives is off.
//
//Its family's high voltage out is the most it passes, a volt or so below its gates' supply, and a switch holds one side
//to the other only below that.  A translator (bTranslator), an LSF0204 whose VCC is its low side's reference, lets go
//from its high voltage in: a side driven high leaves the other to its pull-up, above the most it passes.
//
//Turning on, off and from one input to another take its family's enable, disable and propagation times, whose hold and
//slew are here one delay, the datasheet's.  Its pins are a CGroupPins of GetRoles' roles.
class CBusSwitch : public CIntegratedCircuit
{
CONSTRUCTABLE(CBusSwitch);
protected:
	CArrayBusSwitchGroup	masGroups;
	bool					mbSelect;
	bool					mbHighEnables;
	bool					mbTranslator;
	float32					mfPassVoltage;
	float32					mfHoldVoltage;

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CGroupPins> pPins, bool bSelect, bool bHighEnables = false, bool bTranslator = false);
			void			Class(void) override;
			void			Free(void) override;

	virtual void			ExecuteTick(CTimeline* pcTimeline);
	virtual void			ResetState(void);
	virtual void			SimulationStarted(CTimeline* pcTimeline);
	virtual void			WriteOutputs(CTimeline* pcTimeline);
	virtual void			VccChanged(CTimeline* pcTimeline, float32 fOldVcc);
	virtual void			PowerGone(CTimeline* pcTimeline);
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual void			GetChipInputs(CChipInputs* pcInputs);
	virtual bool			IsSwitch(void) const;
	virtual const char*		GetType(void);
	virtual const char*		GetStateXMLName(void) const;
	virtual void			SaveXML(CXMLWriter* pcWriter);
	virtual bool			LoadXML(CMarkupTag* pcTag);

			CGroupPins*		GetGroupPins(void);
			int				GetOn(size uiGroup);
			float32			GetPassVoltage(void) const;

	static	size			GetRoles(SGroupPinRole* asRoles, size uiBits, size uiSelectBits, bool bGroupEnables);

protected:
			void			SetVoltages(CTimeline* pcTimeline);
			int64			ReadGroup(CTimeline* pcTimeline, size uiGroup);
			bool			GetSwitchTime(CTimeline* pcTimeline, int64 iFrom, int64 iTo, int64* piDelay);
			void			ReadGroups(CTimeline* pcTimeline);
			void			SwitchGroup(CTimeline* pcTimeline, size uiGroup, int64 iTo);
			CLogicPort*		GetAPin(size uiGroup, int64 iOn, size uiBit);
			void			JoinGroup(size uiGroup, size uiBit);
};


#endif // __BUS_SWITCH_H__

