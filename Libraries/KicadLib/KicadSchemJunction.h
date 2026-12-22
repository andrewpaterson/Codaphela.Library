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
#ifndef __KICAD_SCHEM_JUNCTION_H__
#define __KICAD_SCHEM_JUNCTION_H__
#include "BaseLib/Float64Vec2.h"
#include "KicadSchemPoint.h"


//(junction (at x y) (diameter 0) ...) joins every wire passing through or ending at its position.
class CKicadSchemJunction
{
protected:
	SFloat64Vec2		msPosition;
	float64				mfDiameter;

public:
	void				Init(SFloat64Vec2* psPosition, float64 fDiameter);
	void				Kill(void);

	SFloat64Vec2*		GetPosition(void);
	float64				GetDiameter(void) const;
};


#endif // __KICAD_SCHEM_JUNCTION_H__

