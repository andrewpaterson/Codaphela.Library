#ifndef __SWITCH_DEBOUNCER_PINS_H__
#define __SWITCH_DEBOUNCER_PINS_H__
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
#include "LogicPort.h"
#include "Pins.h"


#define SWITCH_DEBOUNCER_PIN_IN		"IN"
#define SWITCH_DEBOUNCER_PIN_OUT	"OUT"
#define SWITCH_DEBOUNCER_PULL_UP	63000.0f


//The pins of a CSwitchDebouncer: the switch, with an internal pull-up (a MAX6816's is 63k), and the output.
class CSwitchDebouncerPins : public CPins
{
CONSTRUCTABLE(CSwitchDebouncerPins);
protected:
	CLogicPort*		mpcIn;
	CLogicPort*		mpcOut;

public:
			void			Init(CVoltageConfigurationSource* pcVoltageConfiguration);
			void			Class(void) override;

			CLogicPort*		GetIn(void) const;
			CLogicPort*		GetOut(void) const;
};

#endif // __SWITCH_DEBOUNCER_PINS_H__

