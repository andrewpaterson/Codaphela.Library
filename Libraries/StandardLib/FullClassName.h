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
GNU General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FULL_CLASS_NAME_H__
#define __FULL_CLASS_NAME_H__
#include "BaseLib/Chars.h"


//A class's name with its template arguments, each in full: CArray<CFoo> for CArray<CFoo>, which StaticClassName gives
//as CArray alone.  Made of the classes' StaticClassNames, so it's the same in every build and compiler; a pointer
//field's description holds it, so pointing a field at another class changes its class's description.  A template whose arguments aren't all classes with a
//StaticClassName (a number, an int) needs a specialisation of its own.
template<class T>
struct SFullClassName
{
	static void	Append(CChars* psz);
};


template<class... A>
struct SFullClassNameArguments;


template<>
struct SFullClassNameArguments<>
{
	static void	Append(CChars* psz, bool bFirst) {}
};


template<class F, class... R>
struct SFullClassNameArguments<F, R...>
{
	static void	Append(CChars* psz, bool bFirst);
};


//C, not T: the HCP65 compiler takes a T<A...> in the member's body for the primary template's T.
template<template<class...> class C, class... A>
struct SFullClassName<C<A...>>
{
	static void	Append(CChars* psz);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class T>
void SFullClassName<T>::Append(CChars* psz)
{
	psz->Append(T::StaticClassName());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class F, class... R>
void SFullClassNameArguments<F, R...>::Append(CChars* psz, bool bFirst)
{
	if (!bFirst)
	{
		psz->Append(", ");
	}
	SFullClassName<F>::Append(psz);
	SFullClassNameArguments<R...>::Append(psz, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<template<class...> class C, class... A>
void SFullClassName<C<A...>>::Append(CChars* psz)
{
	psz->Append(C<A...>::StaticClassName());
	psz->Append('<');
	SFullClassNameArguments<A...>::Append(psz, true);
	psz->Append('>');
}


#endif // __FULL_CLASS_NAME_H__

