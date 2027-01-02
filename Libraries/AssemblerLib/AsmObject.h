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
#ifndef __ASM_OBJECT_H__
#define __ASM_OBJECT_H__
#include "BaseLib/ArrayUint8.h"


//An assembled unit: what a toolchain's assembler writes (CAsmAssembler::AssembleObject) and its linker reads
//(CAsmLinker::AddObject).  Its sections, symbols and format are the toolchain's (Assembler65Lib's CAsm65Object is the
//65's); the compiler only names one, empties it to assemble its unit again, asks whether it defines a symbol, and keeps
//its bytes for the next build, in a file it is then linked from.  A library makes the objects it holds (CAsmLibrary::AddObject).
class CAsmObject
{
public:
	virtual void		Init(const char* szName) =0;
	virtual void		Kill(void) =0;

	virtual const char*	GetName(void) const =0;
	virtual bool		DefinesSymbol(const char* szName) =0;	//A symbol of that name placed in one of its sections.

	virtual bool		WriteBytes(CArrayUint8* pacDest) =0;			//The object as the toolchain writes one to a file, in place of pacDest's...
	virtual bool		ReadBytes(void* pvBytes, size uiLength) =0;		//...and read back, into one that is empty (Init).
	virtual bool		UseFile(const char* szFilename) =0;				//The object is the one in the file, which the linker reads what it needs of.  False if it isn't one: then it is empty.
};

#endif // __ASM_OBJECT_H__

