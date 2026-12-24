#ifndef __DATA_ON_DISK_H__
#define __DATA_ON_DISK_H__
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
#include "PrimitiveTypes.h"


//How a struct of plain data is written in a file that every build reads.  A FileSize of 0, a type nothing below has been
//said of, is one that hasn't been checked: it may be another size, or laid out differently, in another build.
template<class T>
struct SDataOnDisk
{
	enum
	{
		FileSize = 0,  //The bytes of one on every build,
		NumSizes = 0,  //and if it is made of nothing but sizes, how many: each is eight bytes in the file.
	};
};


//After a struct's declaration, in the same header: its members are all of fixed width with any padding a named member, so
//its bytes in memory, BYTES of them on every build, are its bytes in a file.  A build where it's another size doesn't
//compile.
#define DATA_OF_FIXED_WIDTH(TYPE, BYTES) \
template<> struct SDataOnDisk<TYPE>\
{\
	static_assert(sizeof(TYPE) == (BYTES), #TYPE " is saved as it is in memory, so it must be the same size on every build.");\
	enum { FileSize = (BYTES), NumSizes = 0 };\
}


//The same of a struct with nothing in it but SIZES sizes.
#define DATA_OF_SIZES(TYPE, SIZES) \
template<> struct SDataOnDisk<TYPE>\
{\
	static_assert(sizeof(TYPE) == ((SIZES) * sizeof(size)), #TYPE " is saved as sizes, so it must hold nothing else.");\
	enum { FileSize = ((SIZES) * 8), NumSizes = (SIZES) };\
}


#endif // __DATA_ON_DISK_H__

