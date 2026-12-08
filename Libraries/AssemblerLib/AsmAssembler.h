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
#ifndef __ASM_ASSEMBLER_H__
#define __ASM_ASSEMBLER_H__
#include "AsmSource.h"
#include "AsmObject.h"


//A toolchain's assembler: a source in, an object out (Assembler65Lib's CAsm65C64Assembler and CAsmW65C816Assembler
//are the 65's).  The toolchain makes one (CCPPTarget::NewAssembler); CCPPTarget::Assemble uses it.
class CAsmAssembler
{
public:
	virtual void		Init(void) =0;
	virtual void		Kill(void) =0;

	virtual void		SetDirectory(const char* szDirectory) =0;	//Where the files the source names are.
	virtual void		SetSourceFile(const char* szFile) =0;		//The source's own file: its lines become the object's.
	virtual bool		AssembleObject(CAsmSource* pcSource, CAsmObject* pcObject) =0;
	virtual const char*	GetErrors(void) const =0;
};

#endif // __ASM_ASSEMBLER_H__

