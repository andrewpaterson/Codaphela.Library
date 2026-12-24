#ifndef __CONTACT_SWITCH_H__
#define __CONTACT_SWITCH_H__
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
#include "ContactSwitchPins.h"


#define CONTACT_SWITCH_TYPE				"Switch"
#define CONTACT_SWITCH_MAX_CONTACTS		16


//A mechanical switch: a push button, a power switch or the contacts of a DIP switch.  Each contact joins its A pin to its
//B pin while it is closed (CPort::Join), whatever their voltages, with no direction, no delay and no bounce.  It has no
//power, and nothing in the circuit works it: SetClosed does.
class CContactSwitch : public CIntegratedCircuit
{
CONSTRUCTABLE(CContactSwitch);
protected:
	uint32		muiClosed;  //A bit for each contact, the first the lowest.
	uint32		muiDrawn;  //As it is when it's reset.

public:
			void			Init(CSubcircuitSimulation* pcContainingSubcircuitSimulation, const char* szName, Ptr<CContactSwitchPins> pPins, uint32 uiClosed);
			void			Class(void) override;

	virtual void			ResetState(void);
	virtual void			SimulationStarted(CTimeline* pcTimeline);
	virtual void			InputTransition(CTimeline* pcTimeline, CLogicPort* pcPort);
	virtual bool			NeedsPower(void) const;
	virtual bool			IsSwitch(void) const;
	virtual const char*		GetType(void);
	virtual const char*		GetStateXMLName(void) const;
	virtual void			SaveXML(CXMLWriter* pcWriter);
	virtual bool			LoadXML(CMarkupTag* pcTag);

			void			SetClosed(CTimeline* pcTimeline, uint32 uiClosed);
			uint32			GetClosed(void) const;
			uint32			GetDrawn(void) const;
			size			NumContacts(void);

			CContactSwitchPins*	GetContactSwitchPins(void);

protected:
			void			JoinContact(size uiContact);
};


#endif // __CONTACT_SWITCH_H__

