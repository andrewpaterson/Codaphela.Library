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
#ifndef __ASM_DEBUG_PROCESSOR_H__
#define __ASM_DEBUG_PROCESSOR_H__
#include "BaseLib/PrimitiveTypes.h"


#define ASM_DEBUG_REGISTERS		8		//The most registers a processor has for a debugger.
#define ASM_DEBUG_S				0		//Each processor's first register is its stack pointer.
#define ASM_DEBUG_NO_PROCESSOR	0		//Records for no processor (yet): CAsmDebugProcessor::GetNumber is never it.


//A processor as debug records name it: the number the records keep for it, its name, its registers (the stack
//pointer first, ASM_DEBUG_S), their names and how many bytes each is saved as, and the kinds of entry its functions
//have (how a function is got to: what a stack walker finds above the stack pointer as it starts).  AssemblerLib knows
//no processor: a toolchain describes its own (Assembler65Lib's CAsm65DebugProcessor, for the W65C816 and the 65C64),
//gives the description to the records it writes (CAsmDebugRecords::SetProcessor), and gives whoever reads records the
//description for their number.
class CAsmDebugProcessor
{
public:
	virtual uint8		GetNumber(void) const =0;
	virtual const char*	GetName(void) const =0;						//As an emulator names it ("W65C816").
	virtual size		NumRegisters(void) const =0;				//At most ASM_DEBUG_REGISTERS.
	virtual const char*	GetRegisterName(size uiRegister) const =0;	//As the debug directives write it; NULL past the last.
	virtual uint8		GetRegisterBytes(size uiRegister) const =0;	//As it is saved; 0 past the last.
	virtual size		NumEntries(void) const =0;
	virtual const char*	GetEntryName(size uiEntry) const =0;		//As the debug directives write it; NULL past the last.
};


#endif // __ASM_DEBUG_PROCESSOR_H__

