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
#ifndef __MAP_PTR_PTR_H__
#define __MAP_PTR_PTR_H__
#include "MapTemplateTemplate.h"


//A sorted map from pointer to pointer, ordered by address unless Init says.
class CMapPtrPtr : public CMapTemplateTemplate<void*, void*>
{
public:
	void	Init(void);
	void	Init(CMallocator* pcMalloc);
	void	Init(CMallocator* pcMalloc, DataCompare fKeyCompare);

	void*	Get(void* pvKey);

	bool	Put(void* pvKey, void* pvData);

	bool	Remove(void* pvKey);

	bool	StartIteration(SMapIterator* psIterator, void** ppvKey, void** ppvValue);
	bool	Iterate(SMapIterator* psIterator, void** ppvKey, void** ppvValue);
};


#endif // __MAP_PTR_PTR_H__

