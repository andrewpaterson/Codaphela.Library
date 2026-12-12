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

#ifndef __IMAGE_RESAMPLE_BOX_H__
#define __IMAGE_RESAMPLE_BOX_H__
#include "Image.h"


//A box filter: each dest pixel is the average of the source pixels its area covers, a source pixel weighted by how
//much of it is inside.  Shrinking by a whole number, 2048 to 256 say, is the plain average of each block, so every
//source pixel counts once.  Rows then columns, in float64 (integer channels rounded to the nearest).  False if a
//channel can't be resampled (CImageResampleChannel::CanResample).
bool ResampleBox(Ptr<CImage> pSource, Ptr<CImage> pDest);


#endif // __IMAGE_RESAMPLE_BOX_H__
