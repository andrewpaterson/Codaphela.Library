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
#ifndef __INDEXED_GENERAL_H__
#define __INDEXED_GENERAL_H__
#include "PrimitiveTypes.h"
#include "ArrayTemplatePrimitive.h"


class CMapBlock;
class CArrayChars;


typedef int64 OIndex;
//Lists of indices (all the objects in a codabase, a transaction's changes) can pass 64KB with a 16 bit size.
typedef CArrayLargeTemplatePrimitive<OIndex>	CArrayOIndex;


#define INVALID_O_INDEX	((OIndex)-1)
#define NULL_O_INDEX	((OIndex)0)
#define FIRST_O_INDEX	((OIndex)1)
#define MAX_O_INDEX		((OIndex)MAX_INT64)

//A removed record's tombstone, in a layer of a CLayeredConnection, has the index ~oi: below INVALID_O_INDEX, so no record's.
//A layer that has any holds the marker too, the tombstone of an index kept from records for it.
#define TOMBSTONE_O_INDEX(oi)		(~(oi))
#define TOMBSTONES_RESERVED_O_INDEX	(MAX_O_INDEX - 2)
#define TOMBSTONES_MARKER_O_INDEX	TOMBSTONE_O_INDEX(TOMBSTONES_RESERVED_O_INDEX)

bool	IsValidIndex(OIndex oi);
char*	IndexToString(OIndex oi);
void	AddMapIndices(CMapBlock* pcMap, CArrayOIndex* paoi);
void	AddMapNames(CMapBlock* pcMap, CArrayChars* paszNames);
bool	AppendName(CChars* pszDest, const char* szName, size uiLength);


#endif // __INDEXED_GENERAL_H__

