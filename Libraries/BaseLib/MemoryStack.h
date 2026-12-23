/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __MEMORY_STACK_H__
#define __MEMORY_STACK_H__
#include "StackMark.h"


//One block of memory handed out a piece after another and given back whole.
class CMemoryStack
{
protected:
	void*	mpvMemory;
	lsize	miMemorySize;
	lsize	miUsedMemory;
	size	miElements;

public:
	void		Init(lsize iSize);
	void*		Allocate(lsize iSize);  //Same as Init, but immediately allocates memory.
	void		Clear(void);
	void		Kill(void);

	void*		Add(lsize iSize);
	void		Remove(void);
	void		Remove(size iNumToRemove);  //This is the number of elements to remove, not the amount of memory to remove.

	SStackMark	Mark(void);
	void		Rollback(SStackMark* psMark);

	lsize		GetTotalMemory(void) const;
	lsize		GetUsedMemory(void) const;
	lsize		GetRemainingMemory(void) const;
	void*		GetData(void) const;
	size		NumElements(void) const;
};


#endif // __MEMORY_STACK_H__

