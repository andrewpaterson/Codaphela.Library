/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela KicadLib

Codaphela KicadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela KicadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela KicadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __KICAD_SCHEM_WIRE_H__
#define __KICAD_SCHEM_WIRE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Float64Vec2.h"
#include "KicadSchemPoint.h"


//A straight wire or bus segment: (wire (pts (xy x1 y1) (xy x2 y2)) ...).  A wire is joined to what touches it
//anywhere along it (Contains): another wire's end, a pin, a label or a junction.  Two wires that only cross are not
//joined (see CKicadSchemNetlist).
class CKicadSchemWire
{
protected:
	SFloat64Vec2		msStart;
	SFloat64Vec2		msEnd;
	bool				mbBus;
	CChars				mszUuid;

public:
	void				Init(SFloat64Vec2* psStart, SFloat64Vec2* psEnd, bool bBus);
	void				Kill(void);

	void				SetUuid(const char* szUuid);

	SFloat64Vec2*		GetStart(void);
	SFloat64Vec2*		GetEnd(void);
	bool				IsBus(void) const;
	const char*			GetUuid(void) const;
	bool				IsEnd(SFloat64Vec2* psPoint);
	bool				Contains(SFloat64Vec2* psPoint);
};


#endif // __KICAD_SCHEM_WIRE_H__

