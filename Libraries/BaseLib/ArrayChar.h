#ifndef __ARRAY_CHAR_H__
#define __ARRAY_CHAR_H__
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


//What CArrayChar and CArrayLargeChar add to their arrays: AddList for char.
template<class PRIMITIVE>
class CArrayCharBase : public PRIMITIVE
{
public:
	void	AddList(char cStop, ...);
};


//ArrayChar.cpp instantiates them; no other unit compiles their functions.
extern template class CArrayCharBase<CArrayTemplatePrimitive<char> >;
extern template class CArrayCharBase<CArrayLargeTemplatePrimitive<char> >;


//An array of char counted in size: the characters of a CChars.
class CArrayChar : public CArrayCharBase<CArrayTemplatePrimitive<char> > {};
//An array of char counted in lsize: the characters of a CLargeChars.
class CArrayLargeChar : public CArrayCharBase<CArrayLargeTemplatePrimitive<char> > {};


#endif // __ARRAY_CHAR_H__

