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
#ifndef __KICAD_SCHEM_PROPERTY_H__
#define __KICAD_SCHEM_PROPERTY_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Float64Vec2.h"
#include "KicadSchemPoint.h"


//A named field of a symbol or sheet: (property "Reference" "U1" (at x y angle) ...).
class CKicadSchemProperty
{
protected:
	CChars				mszName;
	CChars				mszValue;
	SFloat64Vec2		msPosition;
	float64				mfAngle;
	bool				mbHidden;

public:
	void				Init(const char* szName, const char* szValue);
	void				Kill(void);

	void				SetValue(const char* szValue);
	void				SetPosition(SFloat64Vec2* psPosition, float64 fAngle);
	void				SetHidden(bool bHidden);

	const char*			GetName(void) const;
	const char*			GetValue(void) const;
	SFloat64Vec2*		GetPosition(void);
	float64				GetAngle(void) const;
	bool				IsHidden(void) const;
};


#endif // __KICAD_SCHEM_PROPERTY_H__

