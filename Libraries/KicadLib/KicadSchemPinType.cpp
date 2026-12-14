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
#include "BaseLib/StringHelper.h"
#include "KicadSchemPinType.h"


char* gaszKicadSchemPinTypeNames[] = { "unknown", "input", "output", "bidirectional", "tri_state", "passive", "free", "unspecified", "power_in", "power_out", "open_collector", "open_emitter", "no_connect" };
char* gaszKicadSchemLabelShapeNames[] = { "none", "input", "output", "bidirectional", "tri_state", "passive", "unknown" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EKicadSchemPinType ParseKicadSchemPinType(const char* szType)
{
	size	uiType;

	uiType = FindStringInList(szType, gaszKicadSchemPinTypeNames, KSPT_NoConnect + 1);  //"unknown" is KSPT_Unknown too.
	if (uiType == ARRAY_ELEMENT_NOT_FOUND)
	{
		return KSPT_Unknown;
	}
	return (EKicadSchemPinType)uiType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EKicadSchemLabelShape ParseKicadSchemLabelShape(const char* szShape)
{
	size	uiShape;

	uiShape = FindStringInList(szShape, &gaszKicadSchemLabelShapeNames[KSLS_Input], KSLS_Passive - KSLS_Input + 1);  //"none" is KSLS_Unknown too.
	if (uiShape == ARRAY_ELEMENT_NOT_FOUND)
	{
		return KSLS_Unknown;
	}
	return (EKicadSchemLabelShape)(KSLS_Input + uiShape);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* KicadSchemPinTypeName(EKicadSchemPinType eType)
{
	return gaszKicadSchemPinTypeNames[eType];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* KicadSchemLabelShapeName(EKicadSchemLabelShape eShape)
{
	return gaszKicadSchemLabelShapeNames[eShape];
}

