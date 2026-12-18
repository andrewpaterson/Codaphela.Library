/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __DEPENDENT_READ_POINTER_H__
#define __DEPENDENT_READ_POINTER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/IndexedGeneral.h"


class CBaseObject;
class CEmbeddedObject;
class CDependentReadPointer
{
public:
	CEmbeddedObject**	mppcPointedFrom;
	CBaseObject*		mpcContaining;
	OIndex				moiPointedTo;  //This pointer refers to the OLD index (ie: the one in the file not in the database).
	uint16				muiNumEmbedded;  //Should the object pointed to need to be created hollow then muiNumEmbedded is the number of embedded (hollow) objects within the hollow containing object.
	uint16				muiEmbeddedIndex;  //which embedded object (if not zero) contains this pointer.

	void	Init(CEmbeddedObject**	ppcPointedFrom, CBaseObject* pcContaining, OIndex oiPointedTo, uint16 uiNumEmbedded, uint16 uiEmbeddedIndex);
};


typedef CArrayTemplate<CDependentReadPointer>	CArrayDependentReadPointer;


#endif // __DEPENDENT_READ_POINTER_H__

