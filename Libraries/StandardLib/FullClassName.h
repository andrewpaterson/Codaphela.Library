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
//field's description holds it, so pointing a field at another class changes its class's description.  The object class
//templates, CArray, CIndex and CSet, each have a specialisation naming their argument; another class template needs
//one of its own.  Not one for any template, through a template template parameter: the HCP65 compiler never chooses
//such a specialisation, and would give the template's name alone.
template<class T>
struct SFullClassName
{
	static void	Append(CChars* psz);
};


//A class template T's name, then its argument M in full.
template<class T, class M>
struct SFullClassNameOfTemplate
{
	static void	Append(CChars* psz);
};


template<class M>
class CArray;
template<class M>
class CIndex;
template<class M>
class CSet;


template<class M>
struct SFullClassName<CArray<M>>
{
	static void	Append(CChars* psz) { SFullClassNameOfTemplate<CArray<M>, M>::Append(psz); }
};


template<class M>
struct SFullClassName<CIndex<M>>
{
	static void	Append(CChars* psz) { SFullClassNameOfTemplate<CIndex<M>, M>::Append(psz); }
};


template<class M>
struct SFullClassName<CSet<M>>
{
	static void	Append(CChars* psz) { SFullClassNameOfTemplate<CSet<M>, M>::Append(psz); }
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
template<class T, class M>
void SFullClassNameOfTemplate<T, M>::Append(CChars* psz)
{
	psz->Append(T::StaticClassName());
	psz->Append('<');
	SFullClassName<M>::Append(psz);
	psz->Append('>');
}


#endif // __FULL_CLASS_NAME_H__

