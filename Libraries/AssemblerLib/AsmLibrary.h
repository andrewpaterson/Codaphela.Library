/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ASM_LIBRARY_H__
#define __ASM_LIBRARY_H__
#include "BaseLib/PrimitiveTypes.h"
#include "AsmObject.h"


//Objects linked as a library: the linker takes only those another object needs (CAsmLinker::AddLibrary).  The
//toolchain makes one (CCPPTarget::NewLibrary), and it makes the objects it holds.
class CAsmLibrary
{
public:
	virtual void		Init(const char* szName) =0;
	virtual void		Kill(void) =0;

	virtual CAsmObject*	AddObject(const char* szName) =0;	//A new, empty object, the library's last.
	virtual CAsmObject*	GetObject(size uiIndex) =0;
};

#endif // __ASM_LIBRARY_H__

