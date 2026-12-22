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
#ifndef __REUSE_ALLOCATOR_H__
#define __REUSE_ALLOCATOR_H__
#include "Mallocator.h"


//One buffer's allocator: it keeps the block it gave out for the next use.
//Facility: Memory kept from use to use
class CReuseAllocator : public CMallocator
{
CONSTRUCTABLE(CReuseAllocator)
protected:
	void*		mpvBlock;
	lsize		muiBlockSize;
	lsize		muiKeepLimit;
	bool		mbInUse;

public:
	void		Init(lsize uiKeepLimit);
	void		Kill(void) override;

	void*		Malloc(lsize uiSize) override;
	void*		Realloc(void* pv, lsize uiSize) override;
	bool		Free(void* pv) override;

	bool		IsLocal(void) const override;
	size		SizeOffset(void) override;

	const char*	ShortName(void) override;

	lsize		BlockSize(void);

protected:
	void		FreeBlock(void);
};


#endif // __REUSE_ALLOCATOR_H__
