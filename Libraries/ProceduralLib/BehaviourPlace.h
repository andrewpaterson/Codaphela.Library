/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __BEHAVIOUR_PLACE_H__
#define __BEHAVIOUR_PLACE_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/PrimitiveTypes.h"


#define BEHAVIOUR_NONE	0xffff			//No task, no area, nobody.
#define ITEM_NONE		0xffffffffUL	//No item, no holder of items, no offer.


//Somewhere someone or something can be.  What's in it is the world's own (CBehaviourWorld): nothing before that looks into
//one, and only asks whether two are the same and how far one is from the other.
struct SPlace
{
	uint16	uiLow;
	uint16	uiHigh;

	void	Init(uint16 uiSetLow, uint16 uiSetHigh);
	bool	Is(SPlace sOther) const;
};

DATA_OF_FIXED_WIDTH(SPlace, 4);


inline void SPlace::Init(uint16 uiSetLow, uint16 uiSetHigh) { uiLow = uiSetLow; uiHigh = uiSetHigh; }
inline bool SPlace::Is(SPlace sOther) const { return (uiLow == sOther.uiLow) && (uiHigh == sOther.uiHigh); }


#endif // __BEHAVIOUR_PLACE_H__

