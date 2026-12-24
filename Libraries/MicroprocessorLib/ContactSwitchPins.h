#ifndef __CONTACT_SWITCH_PINS_H__
#define __CONTACT_SWITCH_PINS_H__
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
#include "Port.h"
#include "Pins.h"


//A CContactSwitch's pins, two for each contact: "1A" and "1B" up, or "A" and "B" of one alone.  They aren't logic ports, as
//they have no levels.
class CContactSwitchPins : public CPins
{
CONSTRUCTABLE(CContactSwitchPins);
protected:
	CArrayPortPtr	mapcA;
	CArrayPortPtr	mapcB;

public:
			void	Init(size uiContacts);
			void	Class(void) override;
			void	Free(void) override;

			size	NumContacts(void) const;
			CPort*	GetA(size uiContact);
			CPort*	GetB(size uiContact);

protected:
			void	AddPins(CArrayPortPtr* papcPorts, size uiContacts, const char* szSide);
};


#endif // __CONTACT_SWITCH_PINS_H__

