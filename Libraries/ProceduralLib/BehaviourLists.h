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
#ifndef __BEHAVIOUR_LISTS_H__
#define __BEHAVIOUR_LISTS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BehaviourPlace.h"


//Numbers shared out among lists, each in one of them, and each list in the order of its numbers.  A new one is the lowest
//that's free.  Whoever has the lists keeps the first of each, ITEM_NONE for one with nothing in it, and what the numbers
//are of.
//Design page: Docs/libraries/procedurallib/behaviour.md
class CNumberLists
{
protected:
	CArrayTemplate<uint32>	mauiNext;		//The next in the same list, for each.  One that's free is its own next.
	uint32					muiLeast;		//No lower number is free.

public:
	void	Init(uint32 uiNumbers);
	void	Kill(void);

	uint32	FindFree(void);
	void	Insert(uint32* puiFirst, uint32 uiNumber);
	void	TakeOut(uint32* puiFirst, uint32 uiNumber);
	void	Free(uint32* puiFirst, uint32 uiNumber);

	bool	IsUsed(uint32 uiNumber);
	uint32	GetNext(uint32 uiNumber);
	uint32	GetEnd(void);
};


#endif // __BEHAVIOUR_LISTS_H__

