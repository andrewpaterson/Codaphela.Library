#ifndef __POWER_SWITCH_PINS_H__
#define __POWER_SWITCH_PINS_H__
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
#include "AnalogInPort.h"
#include "Pins.h"


#define POWER_SWITCH_PIN_IN			"IN"
#define POWER_SWITCH_PIN_DRAIN		"DRAIN"
#define POWER_SWITCH_PIN_SOURCE		"SOURCE"


//The pins of a CPowerSwitch.  Its input is read by its voltage, as it has no supply for a level to be of.
class CPowerSwitchPins : public CPins
{
CONSTRUCTABLE(CPowerSwitchPins);
protected:
	CAnalogInPort*	mpcIn;
	CPort*			mpcDrain;
	CPort*			mpcSource;

public:
			void			Init(void);
			void			Class(void) override;

			CAnalogInPort*	GetIn(void) const;
			CPort*			GetDrain(void) const;
			CPort*			GetSource(void) const;
};

#endif // __POWER_SWITCH_PINS_H__

