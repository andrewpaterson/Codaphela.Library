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
#ifndef __ASM_CHUNKS_H__
#define __ASM_CHUNKS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"


//Text and magic in the toolchain's chunk files (the line table, the debug records): a string as CChars::WriteString
//writes it, and a magic string followed by its format's version.  An object's are its toolchain's own (the 65's are
//Asm65Object.cpp's, which the HCP65 kernal compiles).
bool	AsmWriteText(CFileWriter* pcWriter, const char* szText);
bool	AsmReadText(CFileReader* pcReader, CChars* psz);
bool	AsmWriteMagic(CFileWriter* pcWriter, const char* szMagic, int32 iVersion);
bool	AsmReadMagic(CFileReader* pcReader, const char* szMagic, int32 iVersion);


#endif // __ASM_CHUNKS_H__

