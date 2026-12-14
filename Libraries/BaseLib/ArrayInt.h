#ifndef __ARRAY_INT_H__
#define __ARRAY_INT_H__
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
#include "ArrayTemplatePrimitive.h"


//An array of int (CArrayTemplatePrimitive): sorts and searches with no compare function of your own.
class CArrayInt : public CArrayTemplatePrimitive<int>
{
public:
	size	FindUnusedInSorted(void);
	void	Dump(void);
};


//Ints that can pass 64KB with a 16 bit size (one per face of a mesh).
typedef CArrayLargeTemplatePrimitive<int>	CArrayLargeInt;


#endif // __ARRAY_INT_H__

