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
#ifndef __MAP_INT_TEMPLATE_H__
#define __MAP_INT_TEMPLATE_H__
#include "MapPrimitiveTemplate.h"
#include "IntegerHelper.h"


//A sorted map from an int key to a D, the keys compared as numbers.
template<class D>
class CMapIntTemplate : public CMapPrimitiveTemplate<int, D>
{
public:
	void	Init(bool bOverwrite = true);
	void	Init(CMallocator* pcMalloc, bool bOverwrite = true);

	bool	Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class D>
void CMapIntTemplate<D>::Init(bool bOverwrite)
{
	Init(&gcSystemAllocator, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class D>
void CMapIntTemplate<D>::Init(CMallocator* pcMalloc, bool bOverwrite)
{
	CMapTemplateTemplate<int, D>::Init(pcMalloc, &CompareInt, bOverwrite);
};


//////////////////////////////////////////////////////////////////////////
//
// A map Write wrote, its keys compared as Init has them compared.
//
//////////////////////////////////////////////////////////////////////////
template<class D>
bool CMapIntTemplate<D>::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	return CMapTemplateTemplate<int, D>::Read(pcFileReader, &CompareInt, pcMallocLife);
}


#endif // __MAP_INT_TEMPLATE_H__

