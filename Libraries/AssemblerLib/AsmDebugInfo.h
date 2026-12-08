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
#ifndef __ASM_DEBUG_INFO_H__
#define __ASM_DEBUG_INFO_H__
#include "AsmLineTable.h"
#include "AsmDebugRecords.h"


#define ASM_DEBUG_INFO_EXTENSION	".debug"	//The file beside the program it is for: OS.SYS.debug.


//What a debugger knows of a linked program: its line table (address to source line, and its functions'
//fingerprints) and its records (functions' frames and variables, globals, types).  The linker makes it
//(for the 65, Assembler65Lib's CAsm65Linker::GetDebugInfo); a build writes it beside the program (WriteFile) and a
//debugger reads it (ReadFile).  A module's is moved from its link's addresses to where it is loaded (Move).
//Design page: Docs/compiler/design/assemblerlib.md
class CAsmDebugInfo
{
protected:
	CAsmLineTable		mcLines;
	CAsmDebugRecords	mcRecords;

public:
	void				Init(void);
	void				Kill(void);
	void				Clear(void);

	CAsmLineTable*		GetLines(void);
	CAsmDebugRecords*	GetRecords(void);
	void				Move(int64 iOffset);

	bool				Write(CAbstractFile* pcFile);
	bool				Read(CAbstractFile* pcFile);
	bool				WriteFile(const char* szFilename);
	bool				ReadFile(const char* szFilename);
};


#endif // __ASM_DEBUG_INFO_H__
