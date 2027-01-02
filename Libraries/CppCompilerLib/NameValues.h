/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __NAME_VALUES_H__
#define __NAME_VALUES_H__
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"


//Names, each with a number, in the order they were added: one block of bytes, written to a file and read back as it is.
//They are only gone through from the first (Next); to look one up use a CHashMapString.
class CNameValues
{
protected:
	CArrayUint8	mauiBytes;		//Each one's number, its name and the name's zero.
	size		muiNames;

public:
	void		Init(void);
	void		Kill(void);
	void		ReInit(void);

	void		Add(const char* szName, uint64 ulliValue = 0);
	const char*	Next(size* puiPosition, uint64* pulliValue = NULL);
	size		NumNames(void) const;
	bool		Equals(CNameValues* pcOther);

	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);
};


#endif // __NAME_VALUES_H__
