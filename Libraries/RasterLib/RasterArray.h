/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RASTER_ARRAY_H__
#define __RASTER_ARRAY_H__
#include "BaseLib/PrimitiveTypes.h"


//////////////////////////////////////////////////////////////////////////
//
// Resizes an array, and says whether it's the size asked for: an array's
// Resize doesn't say when there isn't the memory, and leaves it as it was.
// A count that isn't a size's (a file's, where size is 32 bits or 16) is
// refused too.
//
//////////////////////////////////////////////////////////////////////////
template<class ARRAY>
bool RasterResize(ARRAY* pcArray, uint64 uiNumElements)
{
	if ((uint64)(size)uiNumElements != uiNumElements)
	{
		return false;
	}
	pcArray->Resize((size)uiNumElements);
	return pcArray->NumElements() == (size)uiNumElements;
}


#endif // __RASTER_ARRAY_H__

