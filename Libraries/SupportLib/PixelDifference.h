/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PIXEL_DIFFERENCE_H__
#define __PIXEL_DIFFERENCE_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "Int32Rect.h"


//Compares iWidth by iHeight pixels of uiPixelBytes each in two buffers whose rows start uiFirstRowBytes and
//uiSecondRowBytes apart (the buffers can be different widths).  Returns how many pixels differ, and in pcDiffers the
//rectangle around them, if any do.
lsize FindPixelDifference(const uint8* puiFirst, lsize uiFirstRowBytes, const uint8* puiSecond, lsize uiSecondRowBytes, size uiPixelBytes, int32 iWidth, int32 iHeight, CInt32Rect* pcDiffers);

//Appends what FindPixelDifference found, for a log: "12 pixels from [3, 4] to [8, 9]".
void AppendPixelDifference(CChars* pszDest, lsize uiPixels, CInt32Rect* pcDiffers);


#endif // __PIXEL_DIFFERENCE_H__

